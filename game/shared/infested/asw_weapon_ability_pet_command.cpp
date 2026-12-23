#include "cbase.h"
#include "asw_weapon_ability_pet_command.h"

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
#endif
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_Pet_Command, DT_ASW_Weapon_Ability_Pet_Command )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_Pet_Command, DT_ASW_Weapon_Ability_Pet_Command )
#ifdef CLIENT_DLL
// recvprops
#else
// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_Pet_Command )

END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_ability_pet_command, CASW_Weapon_Ability_Pet_Command );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_Pet_Command )

END_DATADESC()

#endif /* not client */

CASW_Weapon_Ability_Pet_Command::CASW_Weapon_Ability_Pet_Command()
{
	m_pszCommand = NULL;
	m_pszOptions = NULL;
}

void CASW_Weapon_Ability_Pet_Command::PrimaryAttack()
{	
	CASW_Marine *pMarine = GetMarine();
	if ( !m_pszCommand || !pMarine )
		return;

	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return;

#ifdef GAME_DLL
	if ( !Q_stricmp( m_pszCommand, "Summon" ) && m_pszOptions )
	{
		DestroyPet();

		CASW_Marine_Profile *pProfile = pMarine->GetMarineProfile();
		if ( !pProfile )
			return;
		CASW_Pet *pPet = dynamic_cast< CASW_Pet* >( CreateEntityByName( m_pszOptions ) );
		if ( !pPet )
		{
			Warning( "Bad pet class: %s\n", m_pszOptions );
			return;
		}
		
		pPet->SetFireInterval( pSkill->GetValue( CASW_Skill_Details::Interval, GetSkillPoints() ) );
		pPet->SetFireDamage( pSkill->GetValue( CASW_Skill_Details::Damage, GetSkillPoints() ) );
		pPet->SetAbsOrigin( pMarine->GetAbsOrigin() + Vector( 0, 0, 200 ) );
		DispatchParticleEffect( "res_circ_converge", PATTACH_ABSORIGIN_FOLLOW, pPet );
		pPet->Spawn();
		pPet->Activate();
		pPet->SetOwnerEntity( pMarine );
		pMarine->SetPet( pPet );

		CPASAttenuationFilter filter( pPet, "ASW_Sentry.Deploy" );
		if ( IsPredicted() && CBaseEntity::GetPredictionPlayer() )
		{
			filter.UsePredictionRules();
		}
		pPet->EmitSound( filter, pPet->entindex(), "ASW_Sentry.Deploy" );

		pMarine->RemoveSuitPower( GetAbilityCost() );
		pMarine->EndCastSelectedSuitAbility();
	}
	else if ( pMarine->GetPet() )
	{
		if ( pMarine->GetPet()->PetCommand( m_pszCommand, m_pszOptions, pSkill, GetSkillPoints(), pPlayer->GetHighlightEntity(), pPlayer->GetCrosshairTracePos() ) )
		{
			pMarine->RemoveSuitPower( GetAbilityCost() );
			pMarine->EndCastSelectedSuitAbility();
		}
	}
#endif

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
}

void CASW_Weapon_Ability_Pet_Command::InitAbilityData()
{
	BaseClass::InitAbilityData();

	CASW_Skill_Details* pSkill = GetSkillDetails();
	if ( pSkill )
	{
		m_pszCommand = pSkill->m_pKV->GetString( "Command" );
		m_pszOptions = pSkill->m_pKV->GetString( "Options" );
	}
}

#ifdef GAME_DLL
void CASW_Weapon_Ability_Pet_Command::HaltPersistentActivity() 
{
	DestroyPet();
}


void CASW_Weapon_Ability_Pet_Command::DestroyPet()
{
	CASW_Marine *pMarine = GetMarine();
	if ( pMarine && pMarine->GetPet() )
	{
		CBaseEntity *pHelpHelpImBeingSupressed = (CBaseEntity*) te->GetSuppressHost();
		te->SetSuppressHost( NULL );

		// destroy current pet
		CTakeDamageInfo dummyInfo( pMarine, pMarine, Vector( 0, 0, 0 ), pMarine->GetAbsOrigin(), 1, DMG_BULLET );
		pMarine->GetPet()->DeathSound( dummyInfo );
		pMarine->GetPet()->Gib();

		te->SetSuppressHost( pHelpHelpImBeingSupressed );
	}
}
#endif // GAME_DLL