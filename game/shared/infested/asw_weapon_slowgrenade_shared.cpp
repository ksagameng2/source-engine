#include "cbase.h"

#include "asw_weapon_slowgrenade_shared.h"
#include "asw_marine_skills.h"
#ifdef CLIENT_DLL
	#include "prediction.h"
	#include "c_asw_aoegrenade_projectile.h"
#else
	#include "asw_alien.h"
	#include "asw_gamerules.h"
	#include "asw_triggers.h"
	#include "asw_aoegrenade_projectile.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"



//////////////////////////
// SLOW GRENADE PROJECTILE
//////////////////////////

#ifdef CLIENT_DLL

class C_ASW_SlowGrenade_Projectile : public C_ASW_AOEGrenade_Projectile
{
public:
	DECLARE_CLASS( C_ASW_SlowGrenade_Projectile, C_ASW_AOEGrenade_Projectile );
	DECLARE_CLIENTCLASS();

	virtual Color GetGrenadeColor( void );
	virtual const char* GetLoopSoundName( void ) { return "ASW_MedGrenade.BuffLoop"; }
	virtual const char* GetStartSoundName( void ) { return "ASW_MedGrenade.StartBuff"; }
	virtual const char* GetActivateSoundName( void ) { return "ASW_MedGrenade.GrenadeActivate"; }
	virtual const char* GetPingEffectName( void ) { return "slowgrenade_pulse"; }
	virtual const char* GetArcEffectName( void ) { return "slowgrenade_attach_arc"; }
	virtual const char* GetArcAttachmentName( void ) { return NULL; }
};


//Precahce the effects
PRECACHE_REGISTER_BEGIN( GLOBAL, ASWPrecacheEffectSlowGrenades )
	PRECACHE( MATERIAL, "swarm/effects/blueflare" )
	PRECACHE( MATERIAL, "effects/yellowflare" )
	PRECACHE( MATERIAL, "effects/yellowflare_noz" )
PRECACHE_REGISTER_END()

IMPLEMENT_CLIENTCLASS_DT( C_ASW_SlowGrenade_Projectile, DT_ASW_SlowGrenade_Projectile, CASW_SlowGrenade_Projectile )
END_RECV_TABLE()


ConVar asw_slowgrenade( "asw_slowgrenade", "16 100 100", 0, "Color of grenades" );


Color C_ASW_SlowGrenade_Projectile::GetGrenadeColor( void )
{
	return asw_slowgrenade.GetColor();
}

#else

#define SLOWGREN_MODEL "models/weapons/buffgrenade/buffgrenade.mdl"

class CASW_SlowGrenade_Projectile : public CASW_AOEGrenade_Projectile
{
	DECLARE_CLASS( CASW_SlowGrenade_Projectile, CASW_AOEGrenade_Projectile );

	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:

	CASW_SlowGrenade_Projectile();

	void Precache( void );

	static CASW_AOEGrenade_Projectile* Grenade_Projectile_Create( const Vector &position, const QAngle &angles, const Vector &velocity,
		const AngularImpulse &angVelocity, CBaseEntity *pOwner, float flRadius, float flDuration );

	virtual float GetGrenadeGravity( void );
	virtual bool ShouldTouchEntity( CBaseEntity *pEntity );
	virtual void StartAOE( CBaseEntity *pEntity );
	virtual bool StopAOE( CBaseEntity *pEntity );
};


LINK_ENTITY_TO_CLASS( asw_slowgrenade_projectile, CASW_SlowGrenade_Projectile );

BEGIN_DATADESC( CASW_SlowGrenade_Projectile )
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CASW_SlowGrenade_Projectile, DT_ASW_SlowGrenade_Projectile )
END_SEND_TABLE()


ConVar asw_slowgrenade_gravity( "asw_slowgrenade_gravity", "1000", FCVAR_CHEAT, "Gravity of slowgrenades" );


CASW_SlowGrenade_Projectile::CASW_SlowGrenade_Projectile()
{
	SetModelName( MAKE_STRING( SLOWGREN_MODEL ) );

	//m_flHealPerSecond = 5.0f;
}

void CASW_SlowGrenade_Projectile::Precache( void )
{
	PrecacheScriptSound( "ASW_BuffGrenade.IgniteBuffGrenade" );
	PrecacheScriptSound( "ASW_BuffGrenade.BuffGrenadeLoop" );
	PrecacheScriptSound( "ASW_BuffGrenade.Touch" );

	PrecacheModel( "swarm/sprites/whiteglow1.vmt" );
	PrecacheModel( "swarm/sprites/greylaser1.vmt" );

	BaseClass::Precache();
}

float CASW_SlowGrenade_Projectile::GetGrenadeGravity( void )
{
	return asw_slowgrenade_gravity.GetFloat();
}

bool CASW_SlowGrenade_Projectile::ShouldTouchEntity( CBaseEntity *pEntity )
{
	CASW_Alien *pAlien = dynamic_cast< CASW_Alien* >( pEntity );
	if ( pAlien )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Add the buff to this target
//-----------------------------------------------------------------------------
void CASW_SlowGrenade_Projectile::StartAOE( CBaseEntity *pEntity )
{
	BaseClass::StartAOE( pEntity );

	CASW_Alien *pAlien = dynamic_cast< CASW_Alien* >( pEntity );
	if ( !pAlien )
	{
		return;
	}

	pAlien->BuffManager()->AddBuff( "Slow", m_flTimeBurnOut - gpGlobals->curtime, this );
}

//-----------------------------------------------------------------------------
// Purpose: Stop healing this target
//-----------------------------------------------------------------------------
bool CASW_SlowGrenade_Projectile::StopAOE( CBaseEntity *pEntity )
{
	bool bFound = BaseClass::StopAOE( pEntity );

	CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>( pEntity );
	if ( !pAlien )
	{
		return bFound;
	}

	if ( bFound )
	{
		if ( pAlien->BuffManager() )
		{
			pAlien->BuffManager()->RemoveBuff( "Slow" );
		}
		else
		{
			AssertMsg1( false, "Alien %s has no BuffManager!\n", GetDebugName()  );
		}
	}

	return bFound;
}

CASW_AOEGrenade_Projectile* CASW_SlowGrenade_Projectile::Grenade_Projectile_Create( const Vector &position, const QAngle &angles, const Vector &velocity,
																							const AngularImpulse &angVelocity, CBaseEntity *pOwner,
																							float flRadius, float flDuration )
{
	CASW_SlowGrenade_Projectile *pGrenade = (CASW_SlowGrenade_Projectile *)CreateEntityByName( "asw_slowgrenade_projectile" );
	pGrenade->m_flRadius = flRadius;
	pGrenade->m_flDuration = flDuration;
	pGrenade->SetAbsAngles( angles );
	pGrenade->Spawn();
	pGrenade->SetOwnerEntity( pOwner );
	UTIL_SetOrigin( pGrenade, position );
	pGrenade->SetAbsVelocity( velocity );

	return pGrenade;
}

#endif


//////////////////////
// SLOW GRENADE WEAPON
//////////////////////

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_SlowGrenade, DT_ASW_Weapon_HealGrenade )

BEGIN_NETWORK_TABLE( CASW_Weapon_SlowGrenade, DT_ASW_Weapon_SlowGrenade )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_SlowGrenade )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_slowgrenade, CASW_Weapon_SlowGrenade );
PRECACHE_WEAPON_REGISTER( asw_weapon_slowgrenade );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_SlowGrenade )
	DEFINE_FIELD( m_flSoonestPrimaryAttack, FIELD_TIME ),
END_DATADESC()

#endif /* not client */

ConVar asw_slowgrenade_refire_time( "asw_slowgrenade_refire_time", "1.0f", FCVAR_REPLICATED, "Time between starting a new slowgrenade throw" );


void CASW_Weapon_SlowGrenade::Precache()
{
	PrecacheModel( "swarm/sprites/whiteglow1.vmt" );
	PrecacheModel( "swarm/sprites/greylaser1.vmt" );

	BaseClass::Precache();	

#ifndef CLIENT_DLL
	UTIL_PrecacheOther( "asw_slowgrenade_projectile" );
#endif
}


#ifndef CLIENT_DLL
CASW_AOEGrenade_Projectile* CASW_Weapon_SlowGrenade::CreateProjectile( const Vector &vecSrc, const QAngle &angles, const Vector &vecVel, 
																		const AngularImpulse &rotSpeed, CBaseEntity *pOwner )
{
	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return NULL;

	return CASW_SlowGrenade_Projectile::Grenade_Projectile_Create( vecSrc, angles, vecVel, rotSpeed, pOwner,
		pSkill->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() ),
		pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() ) );
}

#endif


float CASW_Weapon_SlowGrenade::GetRefireTime( void )
{
	return asw_slowgrenade_refire_time.GetFloat();
}