#include "cbase.h"
#include "asw_weapon_ability_hornet_barrage.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_marine.h"
#include "c_asw_pet.h"
#include "c_asw_alien.h"
#include "asw_input.h"
#include "prediction.h"
#else
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_pet.h"
#include "asw_alien.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"
#include "asw_rocket.h"
#include "asw_gamerules.h"
#endif
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_Hornet_Barrage, DT_ASW_Weapon_Ability_Hornet_Barrage )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_Hornet_Barrage, DT_ASW_Weapon_Ability_Hornet_Barrage )
#ifdef CLIENT_DLL
	RecvPropFloat( RECVINFO( m_flNextLaunchTime ) ),
	RecvPropFloat( RECVINFO( m_flFireInterval ) ),
	RecvPropInt( RECVINFO( m_iRocketsToFire ) ),
#else
	SendPropFloat( SENDINFO( m_flNextLaunchTime ) ),
	SendPropFloat( SENDINFO( m_flFireInterval ) ),	
	SendPropInt( SENDINFO( m_iRocketsToFire ), 8 ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_Hornet_Barrage )
	DEFINE_PRED_FIELD_TOL( m_flNextLaunchTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE, TD_MSECTOLERANCE ),			
	DEFINE_PRED_FIELD( m_iRocketsToFire, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( asw_weapon_ability_hornet_barrage, CASW_Weapon_Ability_Hornet_Barrage );

#ifndef CLIENT_DLL
//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_Hornet_Barrage )

END_DATADESC()

#endif /* not client */

CASW_Weapon_Ability_Hornet_Barrage::CASW_Weapon_Ability_Hornet_Barrage()
{

}

void CASW_Weapon_Ability_Hornet_Barrage::PrimaryAttack()
{	
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return;

	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

	if ( m_iRocketsToFire.Get() > 0 )
		return;	

	CASW_Skill_Details* pSkill = GetSkillDetails();
	if ( !pSkill )
		return;

	m_iRocketsToFire = pSkill->GetValue( CASW_Skill_Details::Amount, GetSkillPoints() );
	m_flFireInterval = pSkill->GetValue( CASW_Skill_Details::Interval, GetSkillPoints() );
	m_flNextLaunchTime = gpGlobals->curtime;
		
	ActivateAbilitySound();

	GetMarine()->RemoveSuitPower( GetAbilityCost() );
	GetMarine()->EndCastSelectedSuitAbility();

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
}

void CASW_Weapon_Ability_Hornet_Barrage::ItemPostFrame( void )
{
	BaseClass::ItemPostFrame();

	if ( GetRocketsToFire() > 0 && GetNextLaunchTime() <= gpGlobals->curtime )
	{
		FireRocket();
	}
}

void CASW_Weapon_Ability_Hornet_Barrage::FireRocket()
{
	CASW_Player *pPlayer = GetCommander();
	CASW_Marine *pMarine = GetMarine();
	if ( !pPlayer || !pMarine || pMarine->GetHealth() <= 0 )
	{
		m_iRocketsToFire = 0;
		return;
	}

	WeaponSound(SINGLE);

	// tell the marine to tell its weapon to draw the muzzle flash
	pMarine->DoMuzzleFlash();

	pMarine->DoAnimationEvent( PLAYERANIMEVENT_FIRE_GUN_PRIMARY );

	Vector vecSrc	 = pMarine->Weapon_ShootPosition( );
	Vector vecDir = pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187

	m_iRocketsToFire = m_iRocketsToFire.Get() - 1;
	m_flNextLaunchTime = gpGlobals->curtime + m_flFireInterval.Get();

#ifndef CLIENT_DLL
	CASW_Skill_Details* pSkill = GetSkillDetails();
	if ( !pSkill )
		return;

	float fGrenadeDamage = pSkill->GetValue( CASW_Skill_Details::Damage, GetSkillPoints() );

	QAngle vecRocketAngle;
	VectorAngles( vecDir, vecRocketAngle );
	vecRocketAngle[ YAW ] += random->RandomFloat( -35, 35 );
	pMarine->InitDamageAttributeEffects( this );
	CASW_Rocket *pRocket = CASW_Rocket::Create( fGrenadeDamage, vecSrc, vecRocketAngle, pMarine );
	pRocket->m_iAttributeEffects = pMarine->m_iDamageAttributeEffects;

	if ( ASWGameRules() )
	{
		ASWGameRules()->m_fLastFireTime = gpGlobals->curtime;
	}
#endif
}

#ifndef CLIENT_DLL
void CASW_Weapon_Ability_Hornet_Barrage::HaltPersistentActivity()
{
	m_iRocketsToFire = 0;
}
#endif