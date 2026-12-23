//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose:		M1 Garand, based on HL .357 - hand gun
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "NPCEvent.h"
#include "basehlcombatweapon.h"
#include "basecombatcharacter.h"
#include "AI_BaseNPC.h"
#include "player.h"
#include "gamerules.h"
#include "in_buttons.h"
#include "soundent.h"
#include "game.h"
#include "vstdlib/random.h"
#include "engine/IEngineSound.h"
#include "te_effect_dispatch.h"
#include "gamestats.h"
#include "usermessages.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// CWeaponGarand
//-----------------------------------------------------------------------------

class CWeaponGarand : public CBaseHLCombatWeapon
{
	DECLARE_CLASS( CWeaponGarand, CBaseHLCombatWeapon );
public:

	CWeaponGarand( void );

	void	PrimaryAttack( void );
	void	SecondaryAttack( void );
	void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator );
	bool	Reload( void );
	Vector  ComputeSpread();
	float   ComputeRecoil();
	void    ItemPreFrame();

	float	WeaponAutoAimScale()	{ return 0.6f; }

	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

private:

	void DoSecondaryAttack( void );
	int m_nShotsFired;
	float m_flLastShotFired;
};

LINK_ENTITY_TO_CLASS( weapon_garand, CWeaponGarand );

PRECACHE_WEAPON_REGISTER( weapon_garand );

IMPLEMENT_SERVERCLASS_ST( CWeaponGarand, DT_WeaponGarand )
END_SEND_TABLE()

BEGIN_DATADESC( CWeaponGarand )
END_DATADESC()

#define BLUDGEON_HULL_DIM		16

static const Vector g_bludgeonMins(-BLUDGEON_HULL_DIM,-BLUDGEON_HULL_DIM,-BLUDGEON_HULL_DIM);
static const Vector g_bludgeonMaxs(BLUDGEON_HULL_DIM,BLUDGEON_HULL_DIM,BLUDGEON_HULL_DIM);

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CWeaponGarand::CWeaponGarand( void )
{
	m_bReloadsSingly	= false;
	m_bFiresUnderwater	= false;
	m_nShotsFired = 0;
	m_flLastShotFired = 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CWeaponGarand::Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
{

	switch( pEvent->event )
	{
		case EVENT_WEAPON_MELEE_HIT:
			{
				DoSecondaryAttack();
			}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CWeaponGarand::PrimaryAttack( void )
{
	// Only the player fires this way so we can cast
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
 
	if ( !pPlayer )
	{
		return;
	}

	if ( m_iClip1 <= 0 )
	{
		if ( !m_bFireOnEmpty )
		{
			Reload();
		}
		else
		{
			WeaponSound( EMPTY );
			m_flNextPrimaryAttack = 0.3;
		}

		return;
	}

	m_iPrimaryAttacks++;
	gamestats->Event_WeaponFired( pPlayer, true, GetClassname() );
	
	//-------------------------------------
	// Dino DDay Changes
	//-------------------------------------
	//CBasePlayer *pl = UTIL_GetLocalPlayer();
	//pl->IncrementArmorValue(GUTS_GARAND_FIRE, GUTS_MAX);
	//-------------------------------------

	WeaponSound( SINGLE );
	pPlayer->DoMuzzleFlash();

	if ( m_iClip1 == 1 )
	{
		SendWeaponAnim( ACT_VM_PRIMARYATTACK );
	}
	else
	{
		SendWeaponAnim( ACT_VM_PRIMARYATTACK );
	}

	pPlayer->SetAnimation( PLAYER_ATTACK1 );

	m_flNextPrimaryAttack = gpGlobals->curtime + 0.3;
	m_flNextSecondaryAttack = gpGlobals->curtime + 0.3;

	m_iClip1--;

	FireBulletsInfo_t info;
	info.m_iShots = 1;
	info.m_vecSrc = pPlayer->Weapon_ShootPosition( );
	info.m_vecDirShooting = pPlayer->GetAutoaimVector( AUTOAIM_SCALE_DEFAULT );

	info.m_vecSpread = ComputeSpread();

	info.m_flDistance = MAX_TRACE_LENGTH;
	info.m_iAmmoType = m_iPrimaryAmmoType;
	info.m_iTracerFreq = 0;

	//Vector vecSrc		= pPlayer->Weapon_ShootPosition();
	//Vector vecAiming	= pPlayer->GetAutoaimVector( AUTOAIM_SCALE_DEFAULT );

	pPlayer->FireBullets( info );//( 1, vecSrc, vecAiming, vec3_origin, MAX_TRACE_LENGTH, m_iPrimaryAmmoType, 0 );

	m_nShotsFired++;
	m_flLastShotFired = gpGlobals->curtime;
	
	pPlayer->SetMuzzleFlashTime( gpGlobals->curtime + 0.5 );

	//Disorient the player
	QAngle angles = pPlayer->GetLocalAngles();

	angles.x += random->RandomInt( -1, 1 );
	angles.y += random->RandomInt( -1, 1 );
	angles.z = 0;

	pPlayer->SnapEyeAngles( angles );

	pPlayer->ViewPunch( QAngle( -3, random->RandomFloat( 0, 1 ), 0 ) );

	CSoundEnt::InsertSound( SOUND_COMBAT, GetAbsOrigin(), 600, 0.2, GetOwner() );

	if ( !m_iClip1 && pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) <= 0 )
	{
		// HEV suit - indicate out of ammo condition
		pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 ); 
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CWeaponGarand::SecondaryAttack( void )
{

	SendWeaponAnim( ACT_VM_SECONDARYATTACK );

	//Setup our next attack times
	//m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
	m_flNextSecondaryAttack = gpGlobals->curtime + SequenceDuration();
	
}

void CWeaponGarand::DoSecondaryAttack( void )
{
	trace_t traceHit;

	// Try a ray
	CBasePlayer *pOwner = ToBasePlayer( GetOwner() );
	if ( !pOwner )
		return;

	Vector swingStart = pOwner->Weapon_ShootPosition( );
	Vector forward;

	forward = pOwner->GetAutoaimVector( AUTOAIM_SCALE_DEFAULT, 75.0f );

	Vector swingEnd = swingStart + forward * 75.0f;
	UTIL_TraceLine( swingStart, swingEnd, MASK_SHOT_HULL, pOwner, COLLISION_GROUP_NONE, &traceHit );
	Activity nHitActivity = ACT_VM_HITCENTER;

	// Like bullets, bludgeon traces have to trace against triggers.
	CTakeDamageInfo triggerInfo( GetOwner(), GetOwner(), 10.0f, DMG_CLUB );
	triggerInfo.SetDamagePosition( traceHit.startpos );
	triggerInfo.SetDamageForce( forward );
	TraceAttackToTriggers( triggerInfo, traceHit.startpos, traceHit.endpos, forward );

	if ( traceHit.fraction == 1.0 )
	{
		float bludgeonHullRadius = 1.732f * BLUDGEON_HULL_DIM;  // hull is +/- 16, so use cuberoot of 2 to determine how big the hull is from center to the corner point

		// Back off by hull "radius"
		swingEnd -= forward * bludgeonHullRadius;

		UTIL_TraceHull( swingStart, swingEnd, g_bludgeonMins, g_bludgeonMaxs, MASK_SHOT_HULL, pOwner, COLLISION_GROUP_NONE, &traceHit );
		if ( traceHit.fraction < 1.0 && traceHit.m_pEnt )
		{
			Vector vecToTarget = traceHit.m_pEnt->GetAbsOrigin() - swingStart;
			VectorNormalize( vecToTarget );

			float dot = vecToTarget.Dot( forward );

			// YWB:  Make sure they are sort of facing the guy at least...
			if ( dot < 0.70721f )
			{
				// Force amiss
				traceHit.fraction = 1.0f;
			}
			else
			{
				nHitActivity = ACT_VM_HITCENTER; //ChooseIntersectionPointAndActivity( traceHit, g_bludgeonMins, g_bludgeonMaxs, pOwner );
			}
		}
	}

	// -------------------------
	//	Miss
	// -------------------------
	if ( traceHit.fraction == 1.0f )
	{
		/*nHitActivity = bIsSecondary ? ACT_VM_MISSCENTER2 : ACT_VM_MISSCENTER;

		// We want to test the first swing again
		Vector testEnd = swingStart + forward * GetRange();
		
		// See if we happened to hit water
		ImpactWater( swingStart, testEnd );*/
	}
	else
	{
		CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	
		//Do view kick
		AddViewKick();

		//Make sound for the AI
		CSoundEnt::InsertSound( SOUND_BULLET_IMPACT, traceHit.endpos, 400, 0.2f, pPlayer );

		CBaseEntity	*pHitEntity = traceHit.m_pEnt;

		//Apply damage to a hit target
		if ( pHitEntity != NULL )
		{
			Vector hitDirection;
			pPlayer->EyeVectors( &hitDirection, NULL, NULL );
			VectorNormalize( hitDirection );

			CTakeDamageInfo info( GetOwner(), GetOwner(), 10.0f, DMG_CLUB );

			if( pPlayer && pHitEntity->IsNPC() )
			{
				// If bonking an NPC, adjust damage.
				info.AdjustPlayerDamageInflictedForSkillLevel();
			}

			CalculateMeleeDamageForce( &info, hitDirection, traceHit.endpos );

			pHitEntity->DispatchTraceAttack( info, hitDirection, &traceHit ); 
			ApplyMultiDamage();

			// Now hit all triggers along the ray that... 
			TraceAttackToTriggers( info, traceHit.startpos, traceHit.endpos, hitDirection );

			/*if ( ToBaseCombatCharacter( pHitEntity ) )
			{
				gamestats->Event_WeaponHit( pPlayer, !bIsSecondary, GetClassname(), info );
			}*/
		}

		//FIXME: need new decals
		UTIL_ImpactTrace( &traceHit, DMG_CLUB );
	}
}
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CWeaponGarand::Reload( void )
{
	if ( m_iClip1 != 0 )
	{
		return false;
	}
	return DefaultReload( GetMaxClip1(), GetMaxClip2(), ACT_VM_RELOAD );
}

//-----------------------------------------------------------------------------
// Purpose: Determine how accurate we should be based on motion and posture
// Input  : 
//-----------------------------------------------------------------------------
Vector CWeaponGarand::ComputeSpread()
{
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	//Fires more accurately if player is crouched
	if ( pPlayer->GetFlags() & FL_DUCKING )
	{
		return VECTOR_CONE_1DEGREES;  //Very accurate when crouching
	}
	
	if (pPlayer->m_nButtons & IN_FORWARD )
	{
		return VECTOR_CONE_5DEGREES; //Not terribly accurate when running forward
	}

	if ( pPlayer->m_nButtons & (IN_MOVELEFT|IN_MOVERIGHT) )
	{
		return VECTOR_CONE_7DEGREES;  //Pretty inaccurate when strafing
	}
		
	if (pPlayer->m_nButtons & IN_BACK )
	{
		return VECTOR_CONE_8DEGREES;  //Woefully inaccurate when running backwards
	}
	
	//if all else fails we must not be moving so we're pretty accurate
	return VECTOR_CONE_1DEGREES;
}

//-----------------------------------------------------------------------------
// Purpose: Handle logic for crosshair adjustment when holding this weapon
// Input  : 
//-----------------------------------------------------------------------------
void CWeaponGarand::ItemPreFrame()
{
	//Test movement to obtain the crosshair accuracy the hud should display
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	float offset = 0.0f;
	if ( pPlayer->m_nButtons & IN_FORWARD )
		{
			offset = 1.5;
		}
		else
		{
			if (pPlayer->m_nButtons & (IN_MOVELEFT|IN_MOVERIGHT))
			{
				offset = 2.0;
			}
			else
			{
				if ( pPlayer->m_nButtons & IN_BACK )
				{
					offset = 3.0;
				}
			}
		}

	if ( gpGlobals->curtime - m_flLastShotFired >= 0.5 )
	{
		m_flLastShotFired = 0;
		m_nShotsFired = 0;  //Reset the counters if we've not fired in the last half-second
	}

	float recoilPct = ComputeRecoil();  //Use this to pass a value to the client for crosshair adjustment
	offset += recoilPct;
	
	//Then send a message to the client
	CSingleUserRecipientFilter filter (pPlayer);
	filter.MakeReliable();
	if ( usermessages->LookupUserMessage( "Recoil" ) != -1 )
	{
		UserMessageBegin( filter, "Recoil" );
			WRITE_FLOAT( offset );
		MessageEnd();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle logic for crosshair adjustment when holding this weapon
// Input  : 
//-----------------------------------------------------------------------------
float CWeaponGarand::ComputeRecoil()
{
	switch ( m_nShotsFired )
	{
	case ( 0 ):
		return 0.0;
	case ( 1 ):
		return 0.05;
	case( 2 ):
		return 0.1;
	case( 3 ):
		return 0.15;
	case( 4 ):
		return 0.2;
	case( 5 ):
		return 0.25;
	case( 6 ):
		return 0.3;
	case( 7 ):
		return 0.35;
	case( 8 ):
		return 0.4;
	case( 9 ):
		return 0.45;
	default:
		return 0.5;
	}
}
