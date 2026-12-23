// EnvWeaponFire.cpp
//
// Copyright (c) Turtle Rock Studios, Inc.

#include "cbase.h"
#include "terrorshared.h"
#include "weapons/terrorweapon.h"
#include "filters.h"
#include "terrorammodef.h"
#include "te_effect_dispatch.h"
#include "functorutils.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"


//--------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------
//
//	CEnvWeaponfire env_weaponfire
//
//--------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------

#define	ENVWEAPONFIRE_MASK_SHOT ((MASK_SOLID|CONTENTS_DEBRIS)&~CONTENTS_GRATE)


class CEnvWeaponfire;

class CEnvWeaponfireTargetScan
{
public:
	CEnvWeaponfireTargetScan( CEnvWeaponfire *me );

	bool operator() ( CBaseCombatCharacter *them );

	CEnvWeaponfire *m_me;
	CBaseCombatCharacter *m_target;
};


class CEnvWeaponfire : public CPointEntity
{
public:
	DECLARE_CLASS( CEnvWeaponfire, CPointEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CEnvWeaponfire( void );

	virtual void Spawn( void );
	virtual void Activate( void );


	void InputEnable( inputdata_t &inputdata );
	void InputDisable( inputdata_t &inputdata );

	void WeaponfireThink( void );

	bool IsValidTarget( CBaseEntity *pTarget );

	// Always transmit to clients so they know where to move the view to
	virtual int UpdateTransmitState();

private:
	// we're not supporting all weapon types, just these
	const static int ENV_WEAPONFIRE_ASSAULT_RIFLE	= 1;
	const static int ENV_WEAPONFIRE_HUNTING_RIFLE	= 2;
	const static int ENV_WEAPONFIRE_AUTO_SHOTGUN	= 3;

	bool EstablishTarget( void ); 

	void FireShot( void );
	Vector TraceShot( const Vector &vecShootDirection );
	void ResetBurst( void );


	bool m_bDisabled;
	bool m_bIgnorePlayers;
	int m_iEnemyTeam;				
	float m_flTargetArc;			// degrees
	float m_flTargetRange;			// inches
	CNetworkVar( int, m_iWeaponType);				// ENV_WEAPONFIRE_FOO above
	float m_flDamageMod;
	string_t m_iFilterName;


	EHANDLE m_hTarget;

	QAngle m_angOriginalAngles;
	Vector m_vecOriginalDir;

	CSWeaponID m_eWeaponID;
	int m_iAmmoIndex;

	int m_iShotsInBurst;
	CNetworkVar( int, m_iShotsTaken );

	CNetworkVector( m_vecShotDest );


	CHandle<class CBaseFilter>	m_hFilter;
};


BEGIN_DATADESC( CEnvWeaponfire )

	DEFINE_KEYFIELD( m_bDisabled,		FIELD_BOOLEAN,	"StartDisabled" ),
	DEFINE_KEYFIELD( m_bIgnorePlayers,	FIELD_BOOLEAN,	"IgnorePlayers" ),
	DEFINE_KEYFIELD( m_iWeaponType,		FIELD_INTEGER,	"WeaponType" ),
	DEFINE_KEYFIELD( m_flTargetArc,		FIELD_FLOAT,	"TargetArc" ),
	DEFINE_KEYFIELD( m_flTargetRange,	FIELD_FLOAT,	"TargetRange" ),
	DEFINE_KEYFIELD( m_flDamageMod,		FIELD_FLOAT,	"DamageMod" ),
	DEFINE_KEYFIELD( m_iFilterName,		FIELD_STRING,	"filtername" ),
	DEFINE_KEYFIELD( m_iEnemyTeam,		FIELD_INTEGER,	"TargetTeam" ),


	// Function Pointers
	DEFINE_THINKFUNC( WeaponfireThink ),

	// Inputs
	DEFINE_INPUTFUNC(FIELD_VOID, "Enable", InputEnable),
	DEFINE_INPUTFUNC(FIELD_VOID, "Disable", InputDisable),

END_DATADESC()

LINK_ENTITY_TO_CLASS( env_weaponfire, CEnvWeaponfire );


IMPLEMENT_SERVERCLASS_ST(CEnvWeaponfire, DT_EnvWeaponfire)
	SendPropInt(	SENDINFO( m_iWeaponType ),	3,	SPROP_UNSIGNED ),
	SendPropInt(	SENDINFO( m_iShotsTaken ),	4,	SPROP_UNSIGNED ),
	SendPropVector(	SENDINFO(m_vecShotDest),	-1,	SPROP_COORD),
END_SEND_TABLE()

//--------------------------------------------------------------------------------------------------------
CEnvWeaponfire::CEnvWeaponfire( void )
{
	m_bDisabled = false;
	m_bIgnorePlayers = false;
	m_flTargetArc = 40.0f;
	m_flTargetRange = 3600.0f;
	m_iEnemyTeam = TEAM_ZOMBIE;
	m_iWeaponType = ENV_WEAPONFIRE_ASSAULT_RIFLE;
	m_iShotsInBurst = 1;
	m_iShotsTaken = 0;
	m_flDamageMod = 1.0f;
	m_iFilterName = NULL_STRING;
}


//--------------------------------------------------------------------------------------------------------
void CEnvWeaponfire::Spawn( void )
{ 
	BaseClass::Spawn();

	SetSolid( SOLID_NONE );
	AddEffects( EF_NODRAW );

	m_flTargetArc = clamp( m_flTargetArc, 1.0f, 179.0f ); // make sure these aren't nutty

	// Note that this doesn't handle cases where the entity is rotated by its parent.... 
	m_angOriginalAngles = GetAbsAngles();
	AngleVectors( m_angOriginalAngles, &m_vecOriginalDir );

	if ( m_iWeaponType == ENV_WEAPONFIRE_ASSAULT_RIFLE )
	{
		m_eWeaponID = WEAPON_RIFLE;
		m_iAmmoIndex = GetAmmoDef()->Index( AMMO_TYPE_ASSAULTRIFLE );
	}
	else if ( m_iWeaponType == ENV_WEAPONFIRE_HUNTING_RIFLE )
	{
		m_eWeaponID = WEAPON_HUNTING_RIFLE;
		m_iAmmoIndex = GetAmmoDef()->Index( AMMO_TYPE_HUNTINGRIFLE );
	}
	else if ( m_iWeaponType == ENV_WEAPONFIRE_AUTO_SHOTGUN )
	{
		m_eWeaponID = WEAPON_AUTOSHOTGUN;
		m_iAmmoIndex = GetAmmoDef()->Index( AMMO_TYPE_AUTOSHOTGUN );
	}
	else
	{
		Warning( "env_weaponfire %s has unknown weapon type %d\n", STRING(GetEntityName()), m_iWeaponType.Get() );
		m_iWeaponType = ENV_WEAPONFIRE_ASSAULT_RIFLE;
		m_eWeaponID = WEAPON_RIFLE;
		m_iAmmoIndex = GetAmmoDef()->Index( AMMO_TYPE_ASSAULTRIFLE );
	}

	DispatchUpdateTransmitState();
}

//--------------------------------------------------------------------------------------------------------
int CEnvWeaponfire::UpdateTransmitState( void )
{
	if ( m_bDisabled )
	{
		return SetTransmitState( FL_EDICT_DONTSEND );
	}
	else
	{
		return SetTransmitState( FL_EDICT_ALWAYS );
	}
}


//--------------------------------------------------------------------------------------------------------
void CEnvWeaponfire::Activate( void )
{ 
	BaseClass::Activate();

	if ( !m_bDisabled )
	{
		SetThink( &CEnvWeaponfire::WeaponfireThink );
		SetNextThink( gpGlobals->curtime + RandomFloat(0.5f, 1.0f) );
	}

	// Get a handle to my filter entity if there is one
	if (m_iFilterName != NULL_STRING)
	{
		m_hFilter = dynamic_cast<CBaseFilter *>(gEntList.FindEntityByName( NULL, m_iFilterName ));
	}
}


void CEnvWeaponfire::InputEnable( inputdata_t &inputdata )
{
	m_bDisabled = false;
	SetThink( &CEnvWeaponfire::WeaponfireThink );
	SetNextThink( gpGlobals->curtime + RandomFloat(0.0f, 0.5f) );
	DispatchUpdateTransmitState();
}

void CEnvWeaponfire::InputDisable( inputdata_t &inputdata )
{
	m_bDisabled = true;
	SetThink( NULL );
	SetNextThink( TICK_NEVER_THINK );
	DispatchUpdateTransmitState();
}

bool CEnvWeaponfire::IsValidTarget( CBaseEntity *pTarget )
{
	// no way josé
	if ( NULL == pTarget )
		return false;

	// don't shoot the dead
	if ( !pTarget->IsAlive() )
		return false;

	// don't shoot at ghosts
	CTerrorPlayer *pPlayer = ToTerrorPlayer( pTarget );
	if ( pPlayer && pPlayer->IsGhost() )
		return false;

	// See if we should ignore players 
	if ( m_bIgnorePlayers && pPlayer && !pPlayer->IsFakeClient() )
		return false;

	// check team
	if ( pTarget->GetTeamNumber() != m_iEnemyTeam && TEAM_ANY != m_iEnemyTeam )
		return false;

	const Vector vecPos = GetAbsOrigin();
	const Vector vecTarget = pTarget->WorldSpaceCenter();
	const Vector vecDiff = vecTarget - vecPos;
	const float flDist = VectorLength(vecDiff);


	// check distance
	if ( flDist > m_flTargetRange )
		return false;


	// check firing arc
	const Vector vecDir = vecDiff / flDist;
	const float flDot = DotProduct(vecDir, m_vecOriginalDir);
	const float flAngle = RAD2DEG( acosf( flDot ) );
	if ( flAngle > m_flTargetArc )
		return false;


	// check our logic filter(s), if we have any
	if ( NULL != m_hFilter && !m_hFilter->PassesFilter( this, pTarget ) )
	{
		return false;
	}

	// check line trace / LOS
	trace_t trace;
	UTIL_TraceLine( vecPos, vecTarget, ENVWEAPONFIRE_MASK_SHOT, this, COLLISION_GROUP_NONE, &trace );
	if ( trace.DidHit() && trace.m_pEnt != pTarget )
		return false;


	return true;
}

bool CEnvWeaponfire::EstablishTarget( void )
{
	if ( IsValidTarget(m_hTarget) )
	{
		return true;
	}

	// If our current target isn't valid, clear it
	m_hTarget = NULL;

	// If we don't have a target, try to find one. 
	CEnvWeaponfireTargetScan scan( this );
	ForEachActor( scan );
	m_hTarget.Set(scan.m_target);

	return m_hTarget != NULL;
}

void CEnvWeaponfire::WeaponfireThink( void )
{
	// Make sure we have a valid target. 
	if ( !EstablishTarget() )
	{
		// If we don't, then wait to look for another one for a moment 
		SetNextThink( gpGlobals->curtime + RandomFloat(0.25f, 0.5f) );
		m_iShotsTaken = 0;
		return;
	}


	++m_iShotsTaken;
	FireShot();
	
	
	const CTerrorWeaponInfo *pInfo = CTerrorWeaponInfo::GetWeaponInfo( m_eWeaponID );
	const float flCycleTime = pInfo->m_flCycleTime;

	if ( m_iShotsTaken >= m_iShotsInBurst )
	{
		// small pause between bursts
		ResetBurst();
		SetNextThink( gpGlobals->curtime + RandomFloat( 2*flCycleTime, 1.0f ) );
	}
	else if ( IsValidTarget(m_hTarget) )
	{		
		// If we haven't killed our target, keep shooting as fast as we can
		SetNextThink( gpGlobals->curtime + flCycleTime );
	}
	else
	{
		// No target, so pause for a moment to find another.... 
		SetNextThink( gpGlobals->curtime + RandomFloat(0.25f, 0.5f) );
	}

}

void CEnvWeaponfire::ResetBurst( void )
{
	m_iShotsTaken = 0;

	if ( m_iWeaponType == ENV_WEAPONFIRE_ASSAULT_RIFLE )
	{
		m_iShotsInBurst = RandomInt( 3, 6 );
	}
	else if ( m_iWeaponType == ENV_WEAPONFIRE_HUNTING_RIFLE )
	{
		m_iShotsInBurst = RandomInt( 1, 2 );
	}
	else if ( m_iWeaponType == ENV_WEAPONFIRE_AUTO_SHOTGUN )
	{
		m_iShotsInBurst  = RandomInt( 1, 3 );
	}
	else
	{
		m_iShotsInBurst = 1;
	}
}


Vector CEnvWeaponfire::TraceShot( const Vector &vecShootDirection )
{
	const CTerrorWeaponInfo *pInfo = CTerrorWeaponInfo::GetWeaponInfo( m_eWeaponID );

	const float flDamage = ((float)pInfo->m_iDamage) * m_flDamageMod;
	const float flRange = pInfo->m_flRange;
	const Vector vecPos = GetAbsOrigin();


	Vector vecDest = vecPos + vecShootDirection * flRange;


	// Find our endpos
	trace_t trace;
	UTIL_TraceLine( vecPos, vecDest, ENVWEAPONFIRE_MASK_SHOT, this, COLLISION_GROUP_NONE, &trace );

	if ( false )
	{
		NDebugOverlay::Line( trace.startpos, trace.endpos, 255, 0, 0, false, 0.1f );
	}

	if( trace.DidHit() )
	{
//		DoImpactEffect( trace, DMG_BULLET | DMG_DISMEMBER );
		vecDest = trace.endpos;
	}

	
	// If we hit an entity, make sure it is a valid enemy before applying damage
	if ( trace.m_pEnt )
	{
		if ( m_iEnemyTeam != TEAM_ANY && trace.m_pEnt->GetTeamNumber() != m_iEnemyTeam )
		{
			trace.m_pEnt = NULL;
		}
		else if ( m_hFilter && !m_hFilter->PassesFilter( this, trace.m_pEnt ) )
		{
			trace.m_pEnt = NULL;
		}
	}


	// Do damage
	// Break grates etc on effect shots
	if ( trace.m_pEnt )
	{
		ClearMultiDamage();

		float scale = 1.0f;

		CTakeDamageInfo info( this, this, flDamage, DMG_BULLET | DMG_DISMEMBER );
		CalculateMeleeDamageForce( &info, vecShootDirection, trace.endpos, scale );
		info.SetAmmoType( m_iAmmoIndex );

		trace.m_pEnt->DispatchTraceAttack( info, vecShootDirection, &trace );

		TraceAttackToTriggers( info, trace.startpos, trace.endpos, vecShootDirection );

		ApplyMultiDamage();
	}


//	UTIL_Tracer( vecPos, vecDest, 0, TRACER_DONT_USE_ATTACHMENT, 5000, true );

	return vecDest;
}


void CEnvWeaponfire::FireShot( void )
{
	const CTerrorWeaponInfo *pInfo = CTerrorWeaponInfo::GetWeaponInfo( m_eWeaponID );
	//const char *szShootSound = pInfo->aShootSounds[SINGLE];
	const QAngle pelletScatter = pInfo->GetPelletScatter();

	const Vector vecPos = GetAbsOrigin();
	const Vector vecTargetPos = RandomInt(0, 4) ? m_hTarget->BodyTarget(vecPos, true) : m_hTarget->HeadTarget(vecPos);
	const Vector vecDiff = vecTargetPos - vecPos;
	const float flDist = VectorLength( vecDiff );
	const Vector vecForward = vecDiff / flDist;

	QAngle bulletAngles;
	VectorAngles( vecForward, bulletAngles );

	
	const int iMaxBullets = pInfo->m_iBullets;

	// Calculate our pitch scale for pellet scatter
	float pitchScale = 1.0f;
	if ( pelletScatter[YAW] != 0.0f && pelletScatter[PITCH] != 0.0f )
	{
		pitchScale = pelletScatter[PITCH] / pelletScatter[YAW];
	}

	// fake some weapon kick
	if ( iMaxBullets == 1 )
	{
		const float flSpread = pInfo->GetSpreadPerShot() * m_iShotsTaken;
		bulletAngles[YAW] += RandomFloat( -flSpread, flSpread );
		bulletAngles[PITCH] += RandomFloat( -flSpread, flSpread );
	}

	QAngle actualAngles;
	float spreadAmount = 0.0f, spreadDir = 0.0f;
	float sinSpread = 0.0f, cosSpread = 0.0f;
	Vector vecShootDirection;

	bool bFirstBullet = true;
	for ( int i = 0; i < iMaxBullets; i++ )
	{
		actualAngles = bulletAngles;		

		// for shotguns, add in some pellet spread.
		// first pellet in group is accurate
		if ( !bFirstBullet && iMaxBullets > 1 )	
		{
			// Calculate our pellet scatter based on yaw scale
			spreadAmount = RandomFloat( -pelletScatter[YAW], pelletScatter[YAW] );
			spreadDir = RandomFloat( 0.0f, 180.0f ) * 2.0f * M_PI / 180.0f;

			SinCos( spreadDir, &sinSpread, &cosSpread );
			actualAngles[PITCH] += spreadAmount * sinSpread * pitchScale;
			actualAngles[YAW] += spreadAmount * cosSpread;
		}

		
		AngleVectors( actualAngles, &vecShootDirection );
		const Vector vecHit = TraceShot( vecShootDirection );
		
		if ( bFirstBullet )
		{
			m_vecShotDest = vecHit;
			bFirstBullet = false;
		}

	}

	//UTIL_MuzzleFlash( vecPos, bulletAngles, 1, MUZZLEFLASH_TYPE_DEFAULT );
	//EmitSound( szShootSound );	
}




CEnvWeaponfireTargetScan::CEnvWeaponfireTargetScan( CEnvWeaponfire *me ) : m_me(me), m_target(NULL)
{

}

bool CEnvWeaponfireTargetScan::operator() ( CBaseCombatCharacter *them )
{
	if ( !m_me->IsValidTarget(them) )
		return true;

	m_target = them;
	return false;
}


