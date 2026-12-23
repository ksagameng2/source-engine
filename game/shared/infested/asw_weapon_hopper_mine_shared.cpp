#include "cbase.h"

#include "asw_weapon_hopper_mine_shared.h"
#include "asw_marine_skills.h"
#include "asw_util_shared.h"
#include "particle_parse.h"
#ifdef CLIENT_DLL
	#include <vgui/isurface.h>
	#include "prediction.h"
	#include "c_asw_marine.h"
#else
	#include "asw_player.h"
	#include "asw_marine.h"
	#include "asw_marine_speech.h"
	#include "asw_gamerules.h"
	#include "asw_triggers.h"
	#include "soundenvelope.h"
	#include "ai_senses.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//////////////////////
// HOP MINE WEAPON
//////////////////////

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_HopperMine, DT_ASW_Weapon_HopperMine )

BEGIN_NETWORK_TABLE( CASW_Weapon_HopperMine, DT_ASW_Weapon_HopperMine )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_HopperMine )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_hopper_mine, CASW_Weapon_HopperMine );
PRECACHE_WEAPON_REGISTER( asw_weapon_hopper_mine );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_HopperMine )
	//DEFINE_FIELD( m_flSoonestPrimaryAttack, FIELD_TIME ),
END_DATADESC()

ConVar asw_hopper_mine_throw_speed( "asw_hopper_mine_throw_speed", "50.0f", FCVAR_CHEAT, "Velocity of thrown hopper_mine" );

#endif /* not client */

ConVar asw_hopper_mine_refire_time( "asw_hopper_mine_refire_time", "1.0f", FCVAR_REPLICATED, "Time between starting a new hopper_mine throw" );


void CASW_Weapon_HopperMine::Precache()
{
	BaseClass::Precache();	

#ifndef CLIENT_DLL
	UTIL_PrecacheOther( "asw_hopper_mine_object" );
#endif
}


#ifndef CLIENT_DLL
void CASW_Weapon_HopperMine::PrimaryAttack( void )
{	
	DropHopMine();
	ActivateAbilitySound();
}

void CASW_Weapon_HopperMine::DropHopMine( void )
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
		Vector vecSrc = pMarine->GetAbsOrigin() + Vector( 0, 0, 16 );
		QAngle angAiming = pPlayer->EyeAnglesWithCursorRoll();
		//float dist = tan(DEG2RAD(90 - angAiming.z)) * GetThrowSpeed();
		float dist = 200;
		Vector vecAiming = pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187


		AngularImpulse rotSpeed(0,0,720);
		//Msg("dist = %f\n", dist);
		Vector newVel = vecAiming * dist;
		newVel.z = 8;

		if ( pMarine->GetWaterLevel() != 3 )
		{
			// check the suitability_aoe fits where we want to spawn it
			Ray_t ray;
			trace_t pm;
			ray.Init( pMarine->WorldSpaceCenter(), vecSrc, -Vector(4,4,4), Vector(4,4,4) );
			UTIL_TraceRay( ray, MASK_SOLID, pMarine, ASW_COLLISION_GROUP_GRENADES, &pm );
			if (pm.fraction < 1.0f)
				vecSrc = pm.endpos;

			/*
			// only allow one type of sentry to be active at any given time
			if ( m_hCurrentActiveHopperMine.Get() )
			{
				CASW_HopperMine *pHopMine = dynamic_cast<CASW_HopperMine_*>( m_hCurrentActiveHopperMine.Get() );
				if ( pHopMine )
				{
					pHopMine->Suicide();
					m_hCurrentActiveHopperMine = NULL;
				}
			}
			*/

			CASW_HopperMine *pNewHopMine = CreateProjectile( vecSrc, QAngle(0,0,0), newVel, rotSpeed, pMarine );
			m_hCurrentActiveHopperMine = pNewHopMine;
		}

#endif

		// decrement ammo
		pMarine->RemoveSuitPower( GetAbilityCost() );
		pMarine->EndCastSelectedSuitAbility();
	}

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
}

CASW_HopperMine* CASW_Weapon_HopperMine::CreateProjectile( const Vector &vecSrc, const QAngle &angles, const Vector &vecVel, 
																		const AngularImpulse &rotSpeed, CBaseEntity *pOwner )
{
	CASW_Skill_Details* pSkill = GetSkillDetails();
	if ( !pSkill )
		return NULL;

	float flRadius = pSkill->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() );
	float flDamage = pSkill->GetValue( CASW_Skill_Details::Damage, GetSkillPoints() );

	//return CASW_HopperMine_Object::HopperMine_Create( vecSrc, angles, vecVel, rotSpeed, pOwner );

	CASW_HopperMine *pObject = (CASW_HopperMine *)CreateEntityByName( "asw_hopper_mine" );
	//pObject->SetAbsAngles( angles );
	pObject->Teleport( &vecSrc, &angles, NULL );
	DispatchSpawn(pObject);
	//pObject->Spawn();
	pObject->SetRadius( flRadius );
	pObject->SetDamage( flDamage );
	//pObject->SetOwnerEntity( pOwner );
	//Msg("making pBuffGrenade with velocity %f,%f,%f\n", velocity.x, velocity.y, velocity.z);
	//UTIL_SetOrigin( pObject, vecSrc );
	pObject->SetAbsVelocity( vecVel );

	return pObject;
}

float CASW_Weapon_HopperMine::GetThrowSpeed( void )
{
	return asw_hopper_mine_throw_speed.GetFloat();
}
#endif
