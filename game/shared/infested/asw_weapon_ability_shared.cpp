#include "cbase.h"
#include "asw_weapon_ability_shared.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
	#include "c_asw_weapon.h"
	#include "prediction.h"
	#include "c_asw_marine.h"
	#include "c_asw_player.h"
	#include "c_asw_pet.h"
	#include "c_asw_alien.h"
	#include "asw_marine_profile.h"
	#include "asw_input.h"
#else
	#include "asw_pet.h"
	#include "asw_weapon.h"
	#include "asw_alien.h"
	#include "asw_marine.h"
	#include "asw_player.h"
	#include "asw_marine_profile.h"
#endif
#include "asw_marine_gamemovement.h"
#include "asw_melee_system.h"
#include "asw_persistent_items.h"
#include "asw_marine_skills.h"
#include "asw_weapon_parse.h"
#include "igameevents.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability, DT_ASW_Weapon_Ability )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability, DT_ASW_Weapon_Ability )
#ifdef CLIENT_DLL
	RecvPropInt		( RECVINFO( m_iSkillIndex ) ),
	RecvPropInt		( RECVINFO( m_iMarineClass ) ),
#else
	SendPropInt		( SENDINFO( m_iSkillIndex ) ),
	SendPropInt		( SENDINFO( m_iMarineClass ) ),	
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Ability )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_ability, CASW_Weapon_Ability );

ConVar asw_free_power( "asw_free_power", "0", FCVAR_REPLICATED | FCVAR_CHEAT, "Abilities don't use up power" );
ConVar asw_cooldown_override( "asw_cooldown_override", "-1.0f", FCVAR_REPLICATED | FCVAR_CHEAT, "Override cooldown on all abilities, if set to a non-negative value.  Value is ignored if less than 0." );
ConVar asw_jump_jet_time( "asw_jump_jet_time", "1.32", FCVAR_REPLICATED );
ConVar asw_jump_jet_range( "asw_jump_jet_range", "2000", FCVAR_REPLICATED );
ConVar asw_charge_speed( "asw_charge_speed", "800", FCVAR_REPLICATED );
ConVar asw_charge_range( "asw_charge_range", "600", FCVAR_REPLICATED );
ConVar asw_prefer_instant_use( "asw_prefer_instant_use", "0", FCVAR_REPLICATED, "Make abilities which are instant use on the gamepad also instant use on the keyboard+mouse." );

#ifndef CLIENT_DLL

	//---------------------------------------------------------
	// Save/Restore
	//---------------------------------------------------------
	BEGIN_DATADESC( CASW_Weapon_Ability )

	END_DATADESC()

#endif /* not client */

CASW_Weapon_Ability::CASW_Weapon_Ability()
{
	m_pMeleeAttack = NULL;
	m_bMeleeRequiresGround = false;
	m_bHighlightEnemies = false;
	m_bHighlightAllies = false;
	m_iTargetingDistance = 0;
	m_bInstantUse = false;
	m_bInstantUseOnGamepad = false;
	m_bRadialTargetingMode = false;
	m_flForwardTargetingBias = 0.0f;
	m_vecAbilityDestination = Vector(0, 0, 0);
}

void CASW_Weapon_Ability::GetButtons(bool& bAttack1, bool& bOldAttack1, bool& bAttack2, bool& bOldAttack2, bool& bReload, bool& bOldReload )
{
	BaseClass::GetButtons(bAttack1, bOldAttack1, bAttack2, bOldAttack2, bReload, bOldReload);

	CASW_Marine *pMarine = GetMarine();
	if ( pMarine && !pMarine->IsControllingTurret() && !(pMarine->GetFlags() & FL_FROZEN)
		&& !( gpGlobals->curtime < pMarine->GetStopTime() )
		&& pMarine->IsInhabited() && pMarine->GetCommander()
		&& !pMarine->GetCurrentMeleeAttack() )
	{
		bAttack1 = !!(pMarine->GetCommander()->m_nButtons & IN_ATTACK);
	}

	// The IN_CURRENT_ABILITY button behaves differently from the IN_ABILITY1 - IN_ABILITY5 buttons for non-instant-use skills
	// (you hold it down to target and release to activate).  For instant use skills it behaves the same.
	if ( pMarine->m_bFiredFromGamepad && 
		 !( pMarine->GetCommander()->m_nButtons & IN_CURRENT_ABILITY ) && 
		 pMarine->IsCastingSuitAbility() && 
		 !pMarine->GetCurrentMeleeAttack() )
	{
		bAttack1 = true;
	}
}

// returns how many skill points the marine has spent in this ability
int CASW_Weapon_Ability::GetAbilityLevel()
{
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine || !pMarine->GetMarineProfile() )
		return 0;

	return pMarine->GetMarineProfile()->GetMarineSkill( GetSkillIndex() );
}

// check player or marine commander's buttons for firing/reload/etc
void CASW_Weapon_Ability::ItemPostFrame( void )
{
	CASW_Marine* pMarine = GetMarine();
	if ( !pMarine )
		return;

	if ( gpGlobals->curtime >= m_flNextPrimaryAttack )
	{
		m_bIsFiring = false;
	}

	if ( pMarine->GetSelectedSuitAbility() != this || !pMarine->IsCastingSuitAbility() )
		return;

	bool bAttack1, bOldAttack1, bAttack2, bOldAttack2, bReload, bOldReload;
	GetButtons(bAttack1, bOldAttack1, bAttack2, bOldAttack2, bReload, bOldReload );

	if ( m_bShotDelayed && gpGlobals->curtime > m_flDelayedFire )
	{
		DelayedAttack();
	}

	//Track the duration of the fire
	//FIXME: Check for IN_ATTACK2 as well?
	//FIXME: What if we're calling ItemBusyFrame?
	m_fFireDuration = bAttack1 ? ( m_fFireDuration + gpGlobals->frametime ) : 0.0f;

	if ( bAttack1 && (m_flNextPrimaryAttack <= gpGlobals->curtime) )
	{
		//Msg( "SUIT POWER == %d\n", pMarine->GetSuitPower() );
		// Clip empty? Or out of ammo on a no-clip weapon?

		AbilityDeny_t activate = CanActivateAbility();
		if ( activate != ABILITY_ALLOWED )
		{
			if ( m_flNextEmptySoundTime < gpGlobals->curtime )
			{
				DenyAbilitySound( activate );
				m_flNextEmptySoundTime = gpGlobals->curtime + 0.5;
			}
			
			if ( pMarine->m_bFiredFromGamepad )
			{
				pMarine->EndCastSelectedSuitAbility();
			}			
		}
		else if (pMarine->GetWaterLevel() == 3 && m_bFiresUnderwater == false)
		{
			// This weapon doesn't fire underwater
			WeaponSound(EMPTY);
			m_flNextPrimaryAttack = gpGlobals->curtime + 0.2;
			return;
		}
		else
		{
			AbilityDeny_t deny = CanCastAbility();
			if ( deny != ABILITY_ALLOWED )
			{
				DenyAbilitySound( deny );
				if ( pMarine->m_bFiredFromGamepad )
				{
					pMarine->EndCastSelectedSuitAbility();
				}
				return;
			}

			// If the firing button was just pressed, reset the firing time
			if ( bAttack1 )
			{
				m_flNextPrimaryAttack = gpGlobals->curtime;
			}
			PrimaryAttack();
		}
	}
}

AbilityDeny_t CASW_Weapon_Ability::CanActivateAbility()
{
	CASW_Marine* pMarine = GetMarine();
	if ( !pMarine )
		return ABILITY_DENY_UNDEFINED;

	if ( pMarine->m_bKnockedOut )
		return ABILITY_DENY_UNDEFINED;

	if ( pMarine->IsIncap() )
		return ABILITY_DENY_UNDEFINED;

	// Cooldown not yet reached
	if ( m_flNextPrimaryAttack > gpGlobals->curtime )
		return ABILITY_DENY_COOLDOWN;

	// Don't allow when in the middle of a jump jet movement
 	if ( pMarine->m_iJumpJetting != JJ_NONE )
 		return ABILITY_DENY_ALREADY_ACTIVE;

	if ( asw_free_power.GetBool() )
	{
		return ABILITY_ALLOWED;
	}
	
	if ( pMarine->GetSuitPower() >= GetAbilityCost() )
	{
		return ABILITY_ALLOWED;
	}
	
	return ABILITY_DENY_NOT_ENOUGH_POWER;
}

AbilityDeny_t CASW_Weapon_Ability::CanCastAbility( void )
{
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return ABILITY_DENY_UNDEFINED;

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return ABILITY_DENY_UNDEFINED;

	if ( pMarine->m_bKnockedOut )
		return ABILITY_DENY_KNOCKED_OUT;

	if ( m_bHighlightAllies == true )
	{
		CASW_Marine *pTargetMarine = dynamic_cast<CASW_Marine*>( pPlayer->GetHighlightEntity() );
		CASW_Pet *pPet = dynamic_cast< CASW_Pet* >( pPlayer->GetHighlightEntity() );
		if ( pTargetMarine || pPet )
		{
			// check if we're close enough
			Vector diff = pMarine->GetAbsOrigin() - pPlayer->GetHighlightEntity()->GetAbsOrigin();
			if ( diff.Length() < m_iTargetingDistance )	// add a bit of leeway to account for lag
			{
				return ABILITY_ALLOWED;
			}
			else
			{
				return ABILITY_DENY_OUT_OF_RANGE;
			}
		}
	}
	else if ( m_bHighlightEnemies == true )
	{
		CASW_Alien *pAlien = dynamic_cast< CASW_Alien* >( pPlayer->GetHighlightEntity() );
		if ( pAlien )
			return ABILITY_ALLOWED;
	}
	else if ( m_pMeleeAttack && (!m_bMeleeRequiresGround || pMarine->GetGroundEntity()) )
	{			
		// jump jets
		if ( !Q_stricmp( m_pMeleeAttack->m_szAttackName, "JumpJet" ) && pMarine->m_iJumpJetting == JJ_NONE )
		{
			if ( !pMarine->GetGroundEntity() )
				return ABILITY_DENY_IN_AIR;

			Vector vecStart = pPlayer->GetCrosshairTracePos() + Vector( 0, 0, 30 );
			Vector vecEnd = pPlayer->GetCrosshairTracePos() - Vector( 0, 0, 30 );
			trace_t tr;
			UTIL_TraceHull( vecStart, vecEnd, pMarine->WorldAlignMins(), pMarine->WorldAlignMaxs(), MASK_PLAYERSOLID_BRUSHONLY, pMarine, COLLISION_GROUP_PLAYER_MOVEMENT, &tr );
			if ( tr.startsolid || tr.allsolid )
				return ABILITY_DENY_DESTINATION_BLOCKED;

			if ( pMarine->GetAbsOrigin().DistTo( tr.endpos ) < asw_jump_jet_range.GetFloat() )
			{
				m_vecAbilityDestination = tr.endpos;
				return ABILITY_ALLOWED;
			}
			else
			{
				return ABILITY_DENY_OUT_OF_RANGE;
			}
		}
		else if ( !Q_stricmp( m_pMeleeAttack->m_szAttackName, "Charge" ) && pMarine->m_iJumpJetting == JJ_NONE )
		{
			if ( !pMarine->GetGroundEntity() )
				return ABILITY_DENY_IN_AIR;

			Vector vecStart = pMarine->WorldSpaceCenter();
			Vector vecEnd;
			Vector vecForward;
			float flChargeRange = asw_charge_range.GetFloat();

			if ( pMarine->m_bFiredFromGamepad )
			{
				AngleVectors( pPlayer->EyeAngles(), &vecForward );

				// force hook aiming to be horizontal
				vecForward.z = 0;
				vecForward.NormalizeInPlace();

				vecEnd = vecStart + vecForward * flChargeRange + Vector( 0, 0, 50 );
			}
			else
			{
				vecEnd = pPlayer->GetCrosshairTracePos() + Vector( 0, 0, 50 );
			}

			trace_t tr;
			UTIL_TraceLine( vecStart, vecEnd, MASK_PLAYERSOLID, pMarine, COLLISION_GROUP_PLAYER_MOVEMENT, &tr );
			if ( tr.startsolid || tr.allsolid )
				return ABILITY_DENY_DESTINATION_BLOCKED;

			bool bValidDestination = false;
			Vector desiredEnd = tr.endpos;
			int nNumIterations = 0;
			int nMaxIterations = 1;

			// Only retry endpoint placement if fired frome gamepad
			if ( pMarine->m_bFiredFromGamepad )
			{
				nMaxIterations = MIN( 10, tr.fraction * flChargeRange / 10.0f );
			}

			while ( !bValidDestination && nNumIterations < nMaxIterations )
			{
 				vecStart = desiredEnd + Vector( 0, 0, 30 );
				vecEnd = desiredEnd - Vector( 0, 0, 50 );

 				UTIL_TraceHull( vecStart, vecEnd, pMarine->WorldAlignMins(), pMarine->WorldAlignMaxs(), MASK_PLAYERSOLID_BRUSHONLY, pMarine, COLLISION_GROUP_PLAYER_MOVEMENT, &tr );
 				if ( tr.startsolid || tr.allsolid )
				{
					++ nNumIterations;
					desiredEnd -= vecForward * 10.0f;
				}
				else
				{
					bValidDestination = true;
				}
			}

			if ( !bValidDestination )
			{
				return ABILITY_DENY_DESTINATION_BLOCKED;
			}

			float flDist = pMarine->GetAbsOrigin().DistTo( tr.endpos );
			if ( !pMarine->m_bFiredFromGamepad )
			{
				if ( flDist >= flChargeRange )
				{
					return ABILITY_DENY_OUT_OF_RANGE;
				}
			}

			m_vecAbilityDestination = tr.endpos;
			return ABILITY_ALLOWED;
		}
		else if ( !Q_stricmp( m_pMeleeAttack->m_szAttackName, "Hover" ) && pMarine->m_iJumpJetting == JJ_NONE )
		{
			if ( !pMarine->GetGroundEntity() )
				return ABILITY_DENY_IN_AIR;

			return ABILITY_ALLOWED;
		}
		else
		{
			return ABILITY_ALLOWED;
		}
	}
	else
	{
		return ABILITY_ALLOWED;
	}

	return ABILITY_DENY_UNDEFINED;
}

void CASW_Weapon_Ability::PrimaryAttack( void )
{
	CheckMeleeAttack( true, true );
}

bool CASW_Weapon_Ability::IsInstantUse()
{
	CASW_Marine *pMarine = GetMarine();
	return ( m_bInstantUse || ( m_bInstantUseOnGamepad && pMarine->m_bFiredFromGamepad ) || ( m_bInstantUseOnGamepad && asw_prefer_instant_use.GetBool() ) );
}

void CASW_Weapon_Ability::OnAbilityCast()
{
	CASW_Marine *pMarine = GetMarine();
	if ( IsInstantUse() )
	{
		// Make sure we're not in the middle of a jumpjet movement
		if ( pMarine->m_iJumpJetting == JJ_NONE && m_flNextPrimaryAttack <= gpGlobals->curtime)
		{
			m_flNextPrimaryAttack = gpGlobals->curtime;
			PrimaryAttack();
			CASW_Marine *pMarine = GetMarine();
			if ( pMarine )
			{
				pMarine->EndCastSelectedSuitAbility();
			}
		}
	}
	else
	{
		if ( pMarine )
		{
			IGameEvent * event = gameeventmanager->CreateEvent( "ability_activated" );
			if ( event )
			{
				CASW_Player *pPlayer = pMarine->GetCommander();
				event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
				event->SetString( "abilityname", GetSkillDetails()->m_szDisplayName );
				gameeventmanager->FireEvent( event );
			}
		}
	}
}

void CASW_Weapon_Ability::CheckMeleeAttack( bool bConsumeSuitPower, bool bPlaySound )
{
	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return;

	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;
	
	if ( CanCastAbility() != ABILITY_ALLOWED )
		return;

	CASW_Marine *pMarine = GetMarine();
	if ( m_pMeleeAttack && pMarine && ASWMeleeSystem() && ASWGameMovement() )
	{			
		// TODO: Skill levels affecting standard melee damage?
		//int iDamage = pSkill->GetValue( CASW_Marine_Skills::Damage, GetSkillPoints() );
		//float flLength = pSkill->GetValue( CASW_Marine_Skills::Length, GetSkillPoints() );
		//float flTraceHullSize = pSkill->GetValue( "TraceHullSize", GetSkillPoints() );

		// jump jets
		if ( !Q_stricmp( m_pMeleeAttack->m_szAttackName, "JumpJet" ) )
		{
			pMarine->m_iJumpJetting = JJ_JUMP_JETS;
			pMarine->m_vecJumpJetStart = pMarine->GetAbsOrigin();
			pMarine->m_vecJumpJetEnd = m_vecAbilityDestination;
			pMarine->m_flJumpJetStartTime = gpGlobals->curtime;
			pMarine->m_flJumpJetEndTime = gpGlobals->curtime + asw_jump_jet_time.GetFloat();
#ifdef CLIENT_DLL
			// store the alien we're jumping directly at
			// NOTE: Messing with ASWInput here is bad and will break with reprediction. Fix!
			C_BaseEntity *pEnt = ASWInput()->GetMouseOverEntity();
			ASWInput()->SetSkillDestEnt( pEnt );
			if ( pEnt )
			{
				Msg( "Set direct jump to %d\n", pEnt->entindex() );
			}
#endif
		}
		else if ( !Q_stricmp( m_pMeleeAttack->m_szAttackName, "Charge" ) )
		{
			pMarine->m_iJumpJetting = JJ_CHARGE;
			pMarine->m_vecJumpJetStart = pMarine->GetAbsOrigin();
			pMarine->m_vecJumpJetEnd = m_vecAbilityDestination;
			pMarine->m_flJumpJetStartTime = gpGlobals->curtime;
			float flDist = pMarine->GetAbsOrigin().DistTo( m_vecAbilityDestination );
			pMarine->m_flJumpJetEndTime = gpGlobals->curtime + flDist / asw_charge_speed.GetFloat();
		}
		else if ( !Q_stricmp( m_pMeleeAttack->m_szAttackName, "Hover" ) )
		{
			pMarine->m_iJumpJetting = JJ_HOVER;
			pMarine->m_flJumpJetStartTime = gpGlobals->curtime;
			pMarine->m_flJumpJetEndTime = gpGlobals->curtime + pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() );
			pMarine->m_flHoverSpeedScale = pSkill->GetValue( "SpeedScale", GetSkillPoints() );
		}

		if ( bPlaySound )
		{
			ActivateAbilitySound();
		}
		ASWMeleeSystem()->StartMeleeAttack( m_pMeleeAttack, pMarine, ASWGameMovement()->GetMoveData() );
		if ( bConsumeSuitPower )
		{
			pMarine->RemoveSuitPower( GetAbilityCost() );
		}
		m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
		pMarine->EndCastSelectedSuitAbility();
	}
}

void CASW_Weapon_Ability::ActivateAbilitySound()
{
	CASW_Skill_Details* pDetails = GetSkillDetails();
	if ( pDetails && pDetails->m_szActivateSound && GetMarine() )
	{
		CPASAttenuationFilter filter( this, pDetails->m_szActivateSound );
		if ( IsPredicted() && CBaseEntity::GetPredictionPlayer() )
		{
			filter.UsePredictionRules();
		}
		EmitSound( filter, entindex(), pDetails->m_szActivateSound );
	}
}

void CASW_Weapon_Ability::DenyAbilitySound( AbilityDeny_t denyType )
{
	switch( denyType )
	{
		case ABILITY_DENY_NOT_ENOUGH_POWER:  EmitSound( "ASW_Ability.noMana" ); break;
		case ABILITY_DENY_OUT_OF_RANGE:  EmitSound( "ASW_Ability.OutOfRange" ); break;
		case ABILITY_DENY_DESTINATION_BLOCKED:	EmitSound( "ASW_Ability.DestinationBlocked" ); break;
		case ABILITY_DENY_COOLDOWN: EmitSound( "ASW_Ability.DenyCooldown" ); break;
		default:  EmitSound( "ASW_Ability.Deny" ); break;
	}
}

void CASW_Weapon_Ability::InitAbilityData()
{
	CASW_Skill_Details* pDetails = GetSkillDetails();
	if ( pDetails )
	{	
		m_bHighlightEnemies = pDetails->m_pKV->GetBool( "HighlightEnemies" );
		m_bHighlightAllies = pDetails->m_pKV->GetBool( "HighlightAllies" );
		m_iTargetingDistance = pDetails->m_pKV->GetInt( "TargetingDistance" );
		m_bInstantUse = pDetails->m_pKV->GetBool( "InstantUse", false );
		m_bInstantUseOnGamepad = pDetails->m_pKV->GetBool( "InstantUseOnGamepad", false );
		m_bRadialTargetingMode = pDetails->m_pKV->GetBool( "RadialTargeting", false );
		m_flForwardTargetingBias = pDetails->m_pKV->GetFloat( "ForwardTargetingBias", 0.0f );

		if ( pDetails->m_pKV->FindKey( "MeleeAttack" ) )
		{
			m_pMeleeAttack		= ASWMeleeSystem()->GetMeleeAttackByName( pDetails->m_pKV->GetString( "MeleeAttack" ) );
			m_bMeleeRequiresGround = pDetails->m_pKV->GetBool( "MeleeRequiresGround" );
		}
	}
}

CASW_Skill_Details* CASW_Weapon_Ability::GetSkillDetails()
{
	return MarineSkills()->GetSkillDetails( (ASW_Marine_Class) m_iMarineClass.Get(), GetSkillIndex() );
}

int CASW_Weapon_Ability::GetAbilityCost( void )
{
	if ( asw_free_power.GetBool() )
		return 0;

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine || !pMarine->GetMarineProfile() )
		return 0;

	CASW_Skill_Details *pSkill = MarineSkills()->GetSkillDetails( pMarine->GetMarineProfile()->GetMarineClass(), GetSkillIndex() );
	if ( !pSkill )
		return false;

	return pSkill->GetValue( CASW_Skill_Details::PowerCost, GetSkillPoints() );
}

int CASW_Weapon_Ability::GetSkillPoints()
{
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return 0;
	CASW_Marine_Profile *pProfile = pMarine->GetMarineProfile();
	if ( !pProfile )
		return 0;

	return pProfile->GetMarineSkill( GetSkillIndex() );
}

float CASW_Weapon_Ability::GetFireRate()
{
	float flOverride = asw_cooldown_override.GetFloat();
	if ( flOverride >= 0 ) return flOverride;

	CASW_Skill_Details* pSkill = GetSkillDetails();
	if ( pSkill )
	{
		return pSkill->GetValue( CASW_Skill_Details::Cooldown, GetSkillPoints() );
	}
	return 0.1f;
}

#ifdef GAME_DLL

void CASW_Weapon_Ability::SetSkill( ASW_Marine_Class marineClass, int iSkillIndex )
{
	m_iSkillIndex = iSkillIndex;
	m_iMarineClass = (int) marineClass;

	InitAbilityData();
}

#else

void CASW_Weapon_Ability::OnDataChanged( DataUpdateType_t type )
{	
	BaseClass::OnDataChanged( type );

	if ( type == DATA_UPDATE_CREATED )
	{
		InitAbilityData();
	}
}

// check for directly targeting allies/enemies under the mouse cursor
void CASW_Weapon_Ability::MouseOverEntity( C_BaseEntity *pEnt, Vector vecCrosshairAimingPos )
{
	if ( !pEnt || !pEnt->IsNPC() || !( m_bHighlightAllies || m_bHighlightEnemies) )
		return;

	if ( m_bHighlightAllies )
	{
		C_ASW_Marine *pOtherMarine = dynamic_cast< C_ASW_Marine* >( pEnt );
		if ( pOtherMarine )
		{
			ASWInput()->SetHighlightEntity( pOtherMarine );
			return;
		}

		C_ASW_Pet *pPet = dynamic_cast< C_ASW_Pet* >( pEnt );
		if ( pPet )
		{
			ASWInput()->SetHighlightEntity( pPet );
			return;
		}
	}

	if ( m_bHighlightEnemies )
	{
		C_ASW_Alien *pAlien = dynamic_cast< C_ASW_Alien* >( pEnt );
		if ( pAlien && !pAlien->IsDormant() && pAlien->GetHealth() > 0 )
		{
			ASWInput()->SetHighlightEntity( pAlien );
			return;
		}
	}
}
#endif
