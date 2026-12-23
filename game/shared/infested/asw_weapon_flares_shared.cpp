#include "cbase.h"
#include "asw_weapon_flares_shared.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_weapon.h"
#include "c_asw_marine.h"
#include "prediction.h"
#else
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_weapon.h"
#include "npcevent.h"
#include "shot_manipulator.h"
#include "asw_flare_projectile.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Flares, DT_ASW_Weapon_Flares )

BEGIN_NETWORK_TABLE( CASW_Weapon_Flares, DT_ASW_Weapon_Flares )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Flares )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_flares, CASW_Weapon_Flares );
PRECACHE_WEAPON_REGISTER(asw_weapon_flares);

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Flares )
	DEFINE_FIELD( m_flSoonestPrimaryAttack, FIELD_TIME ),
END_DATADESC()

ConVar asw_flare_throw_speed("asw_flare_throw_speed", "50.0f", FCVAR_CHEAT, "Velocity of thrown flares");

#endif /* not client */

ConVar asw_flare_launch_delay("asw_flare_launch_delay", "0.15f", FCVAR_REPLICATED, "Delay before flares are thrown");
ConVar asw_flare_refire_time("asw_flare_refire_time", "1.0f", FCVAR_REPLICATED, "Time between starting a new flare throw");
#define ASW_FLARES_FASTEST_REFIRE_TIME		asw_flare_refire_time.GetFloat()

CASW_Weapon_Flares::CASW_Weapon_Flares()
{
	m_flLastFireTime = 0;
	m_flSoonestPrimaryAttack = 0;
}


CASW_Weapon_Flares::~CASW_Weapon_Flares()
{
}

#define FLARE_PROJECTILE_AIR_VELOCITY	400

void CASW_Weapon_Flares::PrimaryAttack( void )
{	
	// Only the player fires this way so we can cast
	CASW_Player *pPlayer = GetCommander();

	if (!pPlayer)
		return;

	CASW_Marine *pMarine = GetMarine();
	bool bThisActive = (pMarine && pMarine->GetActiveWeapon() == this);

// flares have become a special ability of the special weapons guy, don't delete them when they are empty
/*
	// flare weapon is lost when all flares are gone
	if ( UsesClipsForAmmo1() && !m_iClip1 ) 
	{
		//Reload();
#ifndef CLIENT_DLL
		DestroyHeldItem();
#endif
		return;
	}
*/
	if (pMarine && gpGlobals->curtime > m_flDelayedFire)
	{
		
#ifdef CLIENT_DLL
		if ( !prediction->InPrediction() || prediction->IsFirstTimePredicted() )
		{
			pMarine->DoAnimationEvent( PLAYERANIMEVENT_THROW_GRENADE );
		}
#else
		pMarine->DoAnimationEvent( PLAYERANIMEVENT_THROW_GRENADE );
#endif

		// start our delayed attack
		m_bShotDelayed = true;
		m_flDelayedFire = gpGlobals->curtime + asw_flare_launch_delay.GetFloat();
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = GetFireRate();
		// make sure our primary weapon can't fire while we do the throw anim
		if (!bThisActive && pMarine->GetActiveASWWeapon())
		{
			// if we're offhand activating, make sure our primary weapon can't fire until we're done
			pMarine->GetActiveASWWeapon()->m_flNextPrimaryAttack = m_flNextPrimaryAttack  + asw_flare_launch_delay.GetFloat();
			pMarine->GetActiveASWWeapon()->m_bIsFiring = false;
		}
	}
}

void CASW_Weapon_Flares::DelayedAttack()
{
	m_bShotDelayed = false;
	
	CASW_Player *pPlayer = GetCommander();

	if (!pPlayer)
		return;

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )		// firing from a marine
		return;

	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return;
	
	// sets the animation on the marine holding this weapon
	//pMarine->SetAnimation( PLAYER_ATTACK1 );
#ifndef CLIENT_DLL
	Vector	vecSrc		= pMarine->Weapon_ShootPosition( );
	QAngle angAiming = pPlayer->EyeAnglesWithCursorRoll();
	float dist = tan(DEG2RAD(90 - angAiming.z)) * asw_flare_throw_speed.GetFloat();
	Vector	vecAiming	= pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187

	
	AngularImpulse rotSpeed(0,0,720);
	//Msg("dist = %f\n", dist);
	Vector newVel = vecAiming * dist * 1.3f;
	newVel.z = 350;

	if (dist < 170)	// don't throw so high if it's a short throw
	{
		newVel = vecAiming * dist * 2.0f;
		newVel.z = 170;
	}
	
	if ( pMarine->GetWaterLevel() != 3 )
	{
		// check the flare fits where we want to spawn it
		Ray_t ray;
		trace_t pm;
		ray.Init( pMarine->WorldSpaceCenter(), vecSrc, -Vector(4,4,4), Vector(4,4,4) );
		UTIL_TraceRay( ray, MASK_SOLID, pMarine, ASW_COLLISION_GROUP_GRENADES, &pm );
		if (pm.fraction < 1.0f)
			vecSrc = pm.endpos;
		
		CASW_Flare_Projectile *pFlare = CASW_Flare_Projectile::Flare_Projectile_Create( vecSrc, QAngle(90,0,0),
				newVel, rotSpeed, pMarine );
		if ( pFlare )
		{
			float flDuration = pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() );
	
			{
				CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pMarine, flDuration, mod_flare_duration );
			}

			pFlare->SetDuration( gpGlobals->curtime + flDuration );
		}
	}

#endif  //ifndef CLIENT_DLL

	pMarine->RemoveSuitPower( GetAbilityCost() );
	pMarine->EndCastSelectedSuitAbility();

	m_flSoonestPrimaryAttack = gpGlobals->curtime + ASW_FLARES_FASTEST_REFIRE_TIME;

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
	
	m_flLastFireTime = gpGlobals->curtime;
}

void CASW_Weapon_Flares::Precache()
{
	PrecacheModel( "swarm/sprites/whiteglow1.vmt" );
	PrecacheModel( "swarm/sprites/greylaser1.vmt" );

	BaseClass::Precache();	

#ifndef CLIENT_DLL
	UTIL_PrecacheOther( "asw_flare_projectile" );
#endif
}
/*
// flares don't reload
bool CASW_Weapon_Flares::Reload()
{
	return false;
}
*/
void CASW_Weapon_Flares::ItemPostFrame( void )
{
	BaseClass::ItemPostFrame();

	// obey the refire rate
	/*
	if ( m_bInReload )
		return;
	
	CBasePlayer *pOwner = GetCommander();

	if ( pOwner == NULL )
		return;

	//Allow a refire as fast as the player can click
	if ( ( ( pOwner->m_nButtons & IN_ATTACK ) == false ) && ( m_flSoonestPrimaryAttack < gpGlobals->curtime ) )
	{
		m_flNextPrimaryAttack = gpGlobals->curtime - 0.1f;
	}
	*/
}


int CASW_Weapon_Flares::ASW_SelectWeaponActivity(int idealActivity)
{
	// we just use the normal 'no weapon' anims for this
	return idealActivity;
}