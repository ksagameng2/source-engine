#include "cbase.h"
#include "asw_weapon_ability_freeze_grenade.h"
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
#include "asw_grenade_cluster.h"
#include "asw_marine_speech.h"
#include "asw_gamerules.h"
#endif
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ASW_FLARES_FASTEST_REFIRE_TIME		0.1f

// weapon_grenades has turned into a grenade launcher
// until we make a real grenade launcher class, make the delay be nothing so it fires immediately
extern ConVar asw_grenade_throw_delay;

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_Freeze_Grenade, DT_ASW_Weapon_Ability_Freeze_Grenade )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_Freeze_Grenade, DT_ASW_Weapon_Ability_Freeze_Grenade )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_Freeze_Grenade )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_ability_freeze_grenade, CASW_Weapon_Ability_Freeze_Grenade );
PRECACHE_WEAPON_REGISTER( asw_weapon_ability_freeze_grenade );

#ifndef CLIENT_DLL
extern ConVar asw_debug_marine_damage;
//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_Freeze_Grenade )
	DEFINE_FIELD( m_flSoonestPrimaryAttack, FIELD_TIME ),	
END_DATADESC()

#endif /* not client */

CASW_Weapon_Ability_Freeze_Grenade::CASW_Weapon_Ability_Freeze_Grenade()
{
	m_flSoonestPrimaryAttack = gpGlobals->curtime;
}


CASW_Weapon_Ability_Freeze_Grenade::~CASW_Weapon_Ability_Freeze_Grenade()
{

}

const float CASW_Weapon_Ability_Freeze_Grenade::sm_fGrenadeDamage = 80.0f;

void CASW_Weapon_Ability_Freeze_Grenade::PrimaryAttack( void )
{
	CASW_Player *pPlayer = GetCommander();

	if ( !pPlayer )
		return;

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return;

#ifndef CLIENT_DLL		
	pMarine->GetMarineSpeech()->Chatter(CHATTER_GRENADE);

	Vector	vecSrc		= pMarine->Weapon_ShootPosition( );
	QAngle angAiming = pPlayer->EyeAnglesWithCursorRoll();
	float dist = tan(DEG2RAD(90 - angAiming.z)) * 32.0f;
	Vector	vecAiming	= pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187

	
	AngularImpulse rotSpeed(0,0,720);
	Vector newVel = vecAiming * dist * 2.9f;
	newVel.z = 260;

	if (dist < 128)	// don't throw so high if it's a short throw
	{
		newVel = vecAiming * dist * 3.5f;
		newVel.z = 180;
	}

	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return;
	
	if ( pMarine->GetWaterLevel() != 3 )
	{
		const float &fGrenadeDamage = sm_fGrenadeDamage;
		const float &fGrenadeRadius = pSkill->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() );
		int iClusters = 0;
		if (asw_debug_marine_damage.GetBool())
		{
			Msg("Grenade damage = %f radius = %f clusters = %d\n", fGrenadeDamage, fGrenadeRadius, iClusters);
		}		

		// check the grenade fits where we want to spawn it
		Ray_t ray;
		trace_t pm;
		ray.Init( pMarine->WorldSpaceCenter(), vecSrc, -Vector(4,4,4), Vector(4,4,4) );
		UTIL_TraceRay( ray, MASK_SOLID, pMarine, ASW_COLLISION_GROUP_GRENADES, &pm );
		if ( pm.fraction < 1.0f )
			vecSrc = pm.endpos;

		if ( ASWGameRules() )
			ASWGameRules()->m_fLastFireTime = gpGlobals->curtime;

		if ( pMarine )
		{
			pMarine->InitDamageAttributeEffects( this );
		}
		CASW_Grenade_Cluster *pGrenade = CASW_Grenade_Cluster::Cluster_Grenade_Create( 
			fGrenadeDamage,
			fGrenadeRadius,
			iClusters,
			vecSrc, pMarine->EyeAngles(), newVel, AngularImpulse(0,0,0), pMarine, ASW_GRENADE_FREEZE );
		if ( pMarine )
		{
			pGrenade->m_iAttributeEffects = pMarine->m_iDamageAttributeEffects;
		}
	}
#endif
	WeaponSound( SINGLE );

	GetMarine()->RemoveSuitPower( GetAbilityCost() );
	GetMarine()->EndCastSelectedSuitAbility();

	m_flSoonestPrimaryAttack = gpGlobals->curtime + ASW_FLARES_FASTEST_REFIRE_TIME;

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
}