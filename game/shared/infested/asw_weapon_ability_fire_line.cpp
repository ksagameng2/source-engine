#include "cbase.h"
#include "asw_weapon_ability_fire_line.h"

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
#include "asw_alien.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"
#include "asw_firewall_piece.h"
#include "ndebugoverlay.h"
#endif
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_Fire_Line, DT_ASW_Weapon_Ability_Fire_Line )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_Fire_Line, DT_ASW_Weapon_Ability_Fire_Line )
#ifdef CLIENT_DLL
// recvprops
#else
// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_Fire_Line )

END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_ability_fire_line, CASW_Weapon_Ability_Fire_Line );

#ifndef CLIENT_DLL

ConVar asw_fire_line_spread_interval( "asw_fire_line_spread_interval", "0.025", FCVAR_CHEAT, "Time between fires spreading for the fire line ability" );

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_Fire_Line )

END_DATADESC()

#endif /* not client */

CASW_Weapon_Ability_Fire_Line::CASW_Weapon_Ability_Fire_Line()
{

}

void CASW_Weapon_Ability_Fire_Line::PrimaryAttack()
{	
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return;

	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

#ifdef GAME_DLL
	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return;

	CASW_Firewall_Piece* pFirewall = (CASW_Firewall_Piece *)CreateEntityByName( "asw_firewall_piece" );	
	if ( !pFirewall )
		return;
	QAngle ang;
	ang = pMarine->ASWEyeAngles();
	Vector forward;
	AngleVectors( ang, &forward );
	ang[ YAW ] -= 90;

	pFirewall->SetAbsAngles( ang );
	pFirewall->SetOwnerEntity( pMarine );
	Vector vecPos = pMarine->GetAbsOrigin() + forward * 50.0f;
	pFirewall->SetAbsOrigin( vecPos );	
#ifdef GAME_DLL
	//NDebugOverlay::Line( vecPos, pMarine->GetAbsOrigin(), 255, 255, 0, true, 10.0f );
#endif

	pFirewall->SetSideFire( 0, (int) pSkill->GetValue( CASW_Skill_Details::Length, GetSkillPoints() ) );
	pFirewall->SetSpreadInterval( asw_fire_line_spread_interval.GetFloat() );
	pFirewall->SetDuration( 1.50f );


	pFirewall->Spawn();
	pFirewall->SetAbsVelocity( vec3_origin );

	ActivateAbilitySound();

	GetMarine()->RemoveSuitPower( GetAbilityCost() );
	GetMarine()->EndCastSelectedSuitAbility();
#endif

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
}