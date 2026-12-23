#include "cbase.h"
#include "asw_weapon_ability_airstrike.h"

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
#include "asw_airstrike.h"
#include "engine/IVDebugOverlay.h"
#endif
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_Airstrike, DT_ASW_Weapon_Ability_Airstrike )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_Airstrike, DT_ASW_Weapon_Ability_Airstrike )
#ifdef CLIENT_DLL
// recvprops
#else
// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_Airstrike )

END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_ability_airstrike, CASW_Weapon_Ability_Airstrike );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_Airstrike )

END_DATADESC()

#endif /* not client */

CASW_Weapon_Ability_Airstrike::CASW_Weapon_Ability_Airstrike()
{

}

void CASW_Weapon_Ability_Airstrike::PrimaryAttack()
{	
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return;

	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

#ifdef GAME_DLL
	Vector vecPos = pPlayer->GetCrosshairTracePos();

	Vector vecForward = vecPos - pMarine->GetAbsOrigin();
	vecForward.NormalizeInPlace();

	CASW_Skill_Details* pSkill = GetSkillDetails();
	if ( !pSkill )
		return;

	ActivateAbilitySound();

	CASW_Airstrike::CreateAirstrike( vecPos, vecForward, pMarine,
		pSkill->GetValue( CASW_Skill_Details::Amount, GetSkillPoints() ),
		pSkill->GetValue( CASW_Skill_Details::Delay, GetSkillPoints() ),
		pSkill->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() ),
		pSkill->GetValue( CASW_Skill_Details::Interval, GetSkillPoints() ),
		pSkill->GetValue( CASW_Skill_Details::Damage, GetSkillPoints() )
		);

	GetMarine()->RemoveSuitPower( GetAbilityCost() );
	GetMarine()->EndCastSelectedSuitAbility();
#endif

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
}
