#include "cbase.h"
#include "asw_weapon_ability_aoe_shared.h"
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
	#include "asw_buffgrenade_projectile.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_AOE, DT_ASW_Weapon_Ability_AOE )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_AOE, DT_ASW_Weapon_Ability_AOE )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_AOE )
	
END_PREDICTION_DATA()

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_AOE )
	DEFINE_FIELD( m_flLastFireTime, FIELD_TIME ),
	DEFINE_FIELD( m_flSoonestPrimaryAttack, FIELD_TIME ),
END_DATADESC()

#endif /* not client */


void CASW_Weapon_Ability_AOE::PrimaryAttack( void )
{	
	ShootGrenade();
}

void CASW_Weapon_Ability_AOE::ShootGrenade( void )
{
	m_bShotDelayed = false;
	
	CASW_Player *pPlayer = GetCommander();

	if (!pPlayer)
		return;

	CASW_Marine *pMarine = GetMarine();
	if (pMarine)		// firing from a marine
	{
		// sets the animation on the marine holding this weapon
		//pMarine->SetAnimation( PLAYER_ATTACK1 );
#ifndef CLIENT_DLL
		Vector vecSrc = pMarine->Weapon_ShootPosition();
		QAngle angAiming = pPlayer->EyeAnglesWithCursorRoll();
		float dist = tan(DEG2RAD(90 - angAiming.z)) * GetThrowSpeed();
		Vector vecAiming = pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187

		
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
			// check the suitability_aoe fits where we want to spawn it
			Ray_t ray;
			trace_t pm;
			ray.Init( pMarine->WorldSpaceCenter(), vecSrc, -Vector(4,4,4), Vector(4,4,4) );
			UTIL_TraceRay( ray, MASK_SOLID, pMarine, ASW_COLLISION_GROUP_GRENADES, &pm );
			if (pm.fraction < 1.0f)
				vecSrc = pm.endpos;
			
			CASW_AOEGrenade_Projectile *pGrenade = CreateProjectile( vecSrc, QAngle(0,0,0), newVel, rotSpeed, pMarine );

			// here's where we set the buff amount
			if ( pGrenade )
			{
				float flDuration = pGrenade->GetDuration();
				
				CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pMarine, flDuration, mod_buff_duration );
				
				pGrenade->SetDuration( flDuration );
			}
		}

#endif

		// decrement ammo
		pMarine->RemoveSuitPower( GetAbilityCost() );
		pMarine->EndCastSelectedSuitAbility();
	}

	m_flSoonestPrimaryAttack = gpGlobals->curtime + GetRefireTime();
	
	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
	
	m_flLastFireTime = gpGlobals->curtime;
}

#ifndef CLIENT_DLL
CASW_AOEGrenade_Projectile* CASW_Weapon_Ability_AOE::CreateProjectile( const Vector &vecSrc, const QAngle &angles, const Vector &vecVel, 
																		  const AngularImpulse &rotSpeed, CBaseEntity *pOwner )
{
	return NULL;
}
#endif

void CASW_Weapon_Ability_AOE::ItemPostFrame( void )
{
	BaseClass::ItemPostFrame();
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
