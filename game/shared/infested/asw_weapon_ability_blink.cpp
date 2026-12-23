#include "cbase.h"
#include "asw_weapon_ability_blink.h"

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
#include "engine/IVDebugOverlay.h"
#endif
#include "asw_marine_skills.h"
#include "asw_weapon_effectvolume_shared.h"
#include "asw_marine_gamemovement.h"
#include "asw_melee_system.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_Blink, DT_ASW_Weapon_Ability_Blink )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_Blink, DT_ASW_Weapon_Ability_Blink )
#ifdef CLIENT_DLL
// recvprops
#else
// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_Blink )

END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_ability_blink, CASW_Weapon_Ability_Blink );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_Blink )

END_DATADESC()

#endif /* not client */

CASW_Weapon_Ability_Blink::CASW_Weapon_Ability_Blink()
{

}

ConVar asw_blink_range( "asw_blink_range", "2000", FCVAR_REPLICATED | FCVAR_CHEAT );
ConVar asw_blink_time( "asw_blink_time", "0.6", FCVAR_REPLICATED | FCVAR_CHEAT );	// 1.32

AbilityDeny_t CASW_Weapon_Ability_Blink::CanCastAbility( void )
{
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return ABILITY_DENY_UNDEFINED;

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return ABILITY_DENY_UNDEFINED;

	if ( pMarine->m_iJumpJetting != JJ_NONE )
		return ABILITY_DENY_ALREADY_ACTIVE;

	Vector vecStart = pPlayer->GetCrosshairTracePos() + Vector( 0, 0, 30 );
	Vector vecEnd = pPlayer->GetCrosshairTracePos() - Vector( 0, 0, 30 );
	trace_t tr;
	UTIL_TraceHull( vecStart, vecEnd, pMarine->WorldAlignMins(), pMarine->WorldAlignMaxs(), MASK_PLAYERSOLID_BRUSHONLY, pMarine, COLLISION_GROUP_PLAYER_MOVEMENT, &tr );
	if ( tr.startsolid || tr.allsolid )
		return ABILITY_DENY_DESTINATION_BLOCKED;

	if ( pMarine->GetAbsOrigin().DistTo( tr.endpos ) > asw_blink_range.GetFloat() )
		return ABILITY_DENY_OUT_OF_RANGE;

	m_vecAbilityDestination = tr.endpos;
	return ABILITY_ALLOWED;
}

void CASW_Weapon_Ability_Blink::PrimaryAttack()
{	
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine || !m_pMeleeAttack || !ASWMeleeSystem() || !ASWGameMovement() )
		return;

	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

//#ifdef GAME_DLL
	Vector vecPos = pPlayer->GetCrosshairTracePos();

	Vector vecForward = vecPos - pMarine->GetAbsOrigin();
	vecForward.NormalizeInPlace();

	CASW_Skill_Details* pSkill = GetSkillDetails();
	if ( !pSkill )
		return;
	
	pMarine->m_iJumpJetting = JJ_BLINK;
	pMarine->m_vecJumpJetStart = pMarine->GetAbsOrigin();
	pMarine->m_vecJumpJetEnd = m_vecAbilityDestination;
	pMarine->m_flJumpJetStartTime = gpGlobals->curtime;
	pMarine->m_flJumpJetEndTime = gpGlobals->curtime + asw_blink_time.GetFloat();

	ActivateAbilitySound();
	ASWMeleeSystem()->StartMeleeAttack( m_pMeleeAttack, pMarine, ASWGameMovement()->GetMoveData() );
	pMarine->RemoveSuitPower( GetAbilityCost() );
	pMarine->EndCastSelectedSuitAbility();

#ifdef GAME_DLL
	// create a small stun volume at the start
	CASW_Weapon_EffectVolume *pEffect = (CASW_Weapon_EffectVolume*) CreateEntityByName("asw_weapon_effect_volume");
	if ( pEffect )
	{
		pEffect->SetAbsOrigin( pMarine->GetAbsOrigin() );
		pEffect->SetOwnerEntity( pMarine );
		pEffect->SetOwnerWeapon( NULL );
		pEffect->SetEffectFlag( ASW_WEV_ELECTRIC_BIG );
		pEffect->SetDuration( pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() ) );
		pEffect->Spawn();
	}
#endif
	
	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();

//#endif
	// ==========
/*
	Vector vecStart = pPlayer->GetCrosshairTracePos() + Vector( 0, 0, 30 );
	Vector vecEnd = pPlayer->GetCrosshairTracePos() - Vector( 0, 0, 30 );
	trace_t tr;
	UTIL_TraceHull( vecStart, vecEnd, pMarine->WorldAlignMins(), pMarine->WorldAlignMaxs(), MASK_PLAYERSOLID_BRUSHONLY, pMarine, COLLISION_GROUP_PLAYER_MOVEMENT, &tr );
	if ( tr.startsolid || tr.allsolid || pMarine->GetAbsOrigin().DistTo( tr.endpos ) > asw_blink_range.GetFloat() )
	{
		DenyAbilitySound();
		return;
	}

	ActivateAbilitySound();

#ifdef GAME_DLL
	// create a small stun volume at either end
	CASW_Weapon_EffectVolume *pEffect = (CASW_Weapon_EffectVolume*) CreateEntityByName("asw_weapon_effect_volume");
	if ( pEffect )
	{
		pEffect->SetAbsOrigin( pMarine->GetAbsOrigin() );
		pEffect->SetOwnerEntity( pMarine );
		pEffect->SetOwnerWeapon( NULL );
		pEffect->SetEffectFlag( ASW_WEV_ELECTRICITY );
		pEffect->SetEffectFlag( ASW_WEV_STUMBLE );
		pEffect->SetDuration( pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() ) );
		pEffect->Spawn();
	}
#endif

	pMarine->Teleport( &tr.endpos, &pMarine->GetAbsAngles(), &vec3_origin );

#ifdef GAME_DLL
	pEffect = (CASW_Weapon_EffectVolume*) CreateEntityByName("asw_weapon_effect_volume");
	if ( pEffect )
	{
		pEffect->SetAbsOrigin( tr.endpos );
		pEffect->SetOwnerEntity( pMarine );
		pEffect->SetOwnerWeapon( NULL );
		pEffect->SetEffectFlag( ASW_WEV_ELECTRICITY );
		pEffect->SetEffectFlag( ASW_WEV_STUMBLE );
		pEffect->SetDuration( pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() ) );
		pEffect->Spawn();
	}
#endif

	GetMarine()->RemoveSuitPower( GetAbilityCost() );
	GetMarine()->EndCastSelectedSuitAbility();
#endif
	*/
}
