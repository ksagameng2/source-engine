#include "cbase.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
	#include "c_asw_player.h"
	#include "c_asw_weapon.h"
	#include "c_asw_marine.h"
	#include "c_asw_game_resource.h"
	#include "c_asw_marine_resource.h"
	#include "asw_marine_profile.h"
	#include "asw_hud_crosshair.h"
	#include "asw_input.h"
#else
	#include "asw_marine.h"
	#include "asw_player.h"
	#include "asw_weapon.h"
	#include "asw_marine_resource.h"
	#include "npcevent.h"
	#include "asw_sentry_base.h"
	#include "asw_gamerules.h"
	#include "asw_marine_speech.h"
	#include "asw_triggers.h"
	#include "asw_marine_profile.h"
#endif
#include "asw_weapon_medical_satchel_shared.h"
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define MEDSATCHEL_HEAL_AMOUNT 30
#define MAX_HEAL_DISTANCE 200
#define MAX_HEAL_DISTANCE_SERVER 300
#define THROW_INTERVAL 1.0				// interval between heal applications

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Medical_Satchel, DT_ASW_Weapon_Medical_Satchel )

BEGIN_NETWORK_TABLE( CASW_Weapon_Medical_Satchel, DT_ASW_Weapon_Medical_Satchel )

END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Medical_Satchel )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_medical_satchel, CASW_Weapon_Medical_Satchel );
PRECACHE_WEAPON_REGISTER( asw_weapon_medical_satchel );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Medical_Satchel )
	
END_DATADESC()

ConVar asw_marine_special_heal_chatter_chance("asw_marine_special_heal_chatter_chance", "0.05", 0, "Chance of medic saying a special healing line.  Wounded special chance is this times 5.");

#endif /* not client */

CASW_Weapon_Medical_Satchel::CASW_Weapon_Medical_Satchel()
{

}


CASW_Weapon_Medical_Satchel::~CASW_Weapon_Medical_Satchel()
{

}

void CASW_Weapon_Medical_Satchel::PrimaryAttack( void )
{
	CASW_Player *pPlayer = GetCommander();
	if ( pPlayer )
	{
		// if mouse over entity is a marine
		CASW_Marine *pTargetMarine = dynamic_cast<CASW_Marine*>( pPlayer->GetHighlightEntity() );
		if ( pTargetMarine )
		{
			GiveHealthTo( pTargetMarine );
		}
	}
}

int CASW_Weapon_Medical_Satchel::GetHealAmount()
{
	CASW_Marine *pMarine = GetMarine();
	if (!pMarine)
		return 0;

	// medics no longer have this skill
	// TODO: reenable medic's heal bonus skill and figure out the correct way to display it
	//float flHealAmount = MarineSkills()->GetSkillBasedValueByMarine(pMarine, ASW_MARINE_SKILL_HEALING, ASW_MARINE_SUBSKILL_HEALING_HPS);

	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return 0;

	float flHealAmount = pSkill->GetValue( CASW_Skill_Details::Health, GetSkillPoints() );

	CALL_ATTRIB_HOOK_FLOAT( flHealAmount, mod_heal_bonus );

	return flHealAmount;
}

void CASW_Weapon_Medical_Satchel::GiveHealthTo(CASW_Marine *pTarget)
{
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

	if ( !pTarget || pTarget != pPlayer->GetHighlightEntity() )
		return;

	if ( CanCastAbility() != ABILITY_ALLOWED )
		return;

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return;
	
	//pMarine->DoAnimationEvent(PLAYERANIMEVENT_HEAL);
	WeaponSound(SINGLE);
	
	pMarine->RemoveSuitPower( GetAbilityCost() );
	pMarine->EndCastSelectedSuitAbility();
	//m_iClip1 -= 1;

#ifdef GAME_DLL
	bool bMedic = pMarine->GetMarineProfile() && pMarine->GetMarineProfile()->GetMarineClass() == MARINE_CLASS_MEDIC;

	int iHealAmount = GetHealAmount();
	float flHealRateScale = 1.0f;
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pMarine, flHealRateScale, mod_heal_speed );
	pTarget->AddSlowHeal( iHealAmount, flHealRateScale, pMarine );

	if ( ASWGameRules()->GetInfoHeal() )
	{
		ASWGameRules()->GetInfoHeal()->OnMarineHealed( GetMarine(), pTarget, this );
	}
	
	if ( bMedic )
	{
		if (pTarget->IsInfested())
		{
			float fCurePercent = GetInfestationCureAmount();
			// cure infestation
			if ( fCurePercent > 0 && fCurePercent < 100 )
			{
				pTarget->CureInfestation(pMarine, fCurePercent);
			}
		}

		bool bSkipChatter = true; //pTarget->IsInfested();
		/*int iTotalMeds = GetTotalMeds();
		if (m_iClip1 <= 0)
		{
			if (iTotalMeds <= 0)
			{
				pMarine->GetMarineSpeech()->Chatter(CHATTER_MEDS_NONE);
				bSkipChatter = true;
			}

			//DestroyIfEmpty( false, true );	// out of medical charges, remove this item
		}
		else if (iTotalMeds <= 1)
		{
			if (pMarine->GetMarineSpeech()->Chatter(CHATTER_MEDS_LOW))
				bSkipChatter = true;
		}*/
		if (!bSkipChatter)
		{
			// try and do a special chatter?
			bool bSkipChatter = false;
			if (pMarine->GetMarineSpeech()->AllowCalmConversations(CONV_HEALING_CRASH))
			{
				if (!pTarget->m_bDoneWoundedRebuke && pTarget->GetMarineResource() && pTarget->GetMarineResource()->m_bTakenWoundDamage)
				{
					// marine has been wounded and this is our first heal after the fact - good chance of the medic saying something
					if (random->RandomFloat() < asw_marine_special_heal_chatter_chance.GetFloat() * 3)
					{
						if (CASW_MarineSpeech::StartConversation(CONV_SERIOUS_INJURY, pMarine, pTarget))
						{
							bSkipChatter = true;
							pTarget->m_bDoneWoundedRebuke = true;
						}
					}
				}

				// if we didn't complaint about a serious injury, check for doing a different kind of conv
				float fRand = random->RandomFloat();
				if (!bSkipChatter && fRand < asw_marine_special_heal_chatter_chance.GetFloat())
				{
					if (pTarget->GetMarineProfile() && pTarget->GetMarineProfile()->GetVoiceType() == ASW_VOICE_CRASH
						&& pMarine->GetMarineProfile() && pMarine->GetMarineProfile()->GetVoiceType() == ASW_VOICE_BASTILLE)	// bastille healing crash
					{
						if (random->RandomFloat() < 0.5f)
						{
							if (CASW_MarineSpeech::StartConversation(CONV_HEALING_CRASH, pMarine, pTarget))
								bSkipChatter = true;						
						}
						else
						{
							if (CASW_MarineSpeech::StartConversation(CONV_MEDIC_COMPLAIN, pMarine, pTarget))
								bSkipChatter = true;
						}
					}
					else
					{
						if (CASW_MarineSpeech::StartConversation(CONV_MEDIC_COMPLAIN, pMarine, pTarget))
							bSkipChatter = true;
					}
				}
			}
			if (!bSkipChatter)
				pMarine->GetMarineSpeech()->Chatter(CHATTER_HEALING);
		}
	}	
#endif
}

AbilityDeny_t CASW_Weapon_Medical_Satchel::CanCastAbility( void )
{
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return ABILITY_DENY_UNDEFINED;

	CASW_Marine *pTarget = dynamic_cast<CASW_Marine*>( pPlayer->GetHighlightEntity() );
	if ( !pTarget )
		return ABILITY_DENY_UNDEFINED;

	if ( pTarget->GetHealth() >= pTarget->GetMaxHealth() )		// already on full health
		return ABILITY_DENY_UNDEFINED;

	if ( pTarget->GetHealth() <= 0 )		// target is dead!
		return ABILITY_DENY_UNDEFINED;

	if ( pTarget->m_bSlowHeal )			// already healing
		return ABILITY_DENY_UNDEFINED;

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return ABILITY_DENY_UNDEFINED;

	if ( pMarine->GetFlags() & FL_FROZEN )	// don't allow this if the marine is frozen
		return ABILITY_DENY_UNDEFINED;

	return BaseClass::CanCastAbility();
}

#ifdef CLIENT_DLL
	// if the player has his mouse over another marine, highlight it, cos he's the one we can give health to
	void CASW_Weapon_Medical_Satchel::MouseOverEntity(C_BaseEntity *pEnt, Vector vecCrosshairAimingPos)
	{
		C_ASW_Marine* pOtherMarine = dynamic_cast<C_ASW_Marine*>(pEnt);
		CASW_Player *pOwner = GetCommander();
		CASW_Marine *pMarine = GetMarine();
		if (!pOwner || !pMarine)
			return;

		CASWHudCrosshair *pCrosshair = GET_HUDELEMENT( CASWHudCrosshair );
		if ( !pCrosshair )
			return;

		pCrosshair->SetShowGiveHealth( CASWHudCrosshair::SHOW_HEALTH );

		float fOtherHealth = 1.0f;
		if (pOtherMarine && pOtherMarine->GetMarineResource())
			fOtherHealth = pOtherMarine->GetMarineResource()->GetHealthPercent();
		if (!pOtherMarine)
		{
			C_ASW_Game_Resource *pGameResource = ASWGameResource();
			if (pGameResource)
			{
				// find marine closest to world cursor
				const float fMustBeThisClose = 70;
				const C_ASW_Game_Resource::CMarineToCrosshairInfo::tuple_t &info = pGameResource->GetMarineCrosshairCache()->GetClosestMarine();
				if ( info.m_fDistToCursor <= fMustBeThisClose )
				{
					pOtherMarine = info.m_hMarine.Get();
				}
			}
		}

		// if the marine our cursor is over is near enough, highlight him
		if (pOtherMarine)
		{
			float dist = (pMarine->GetAbsOrigin() - pOtherMarine->GetAbsOrigin()).Length2D();
			if (dist < MAX_HEAL_DISTANCE)
			{
				ASWInput()->SetHighlightEntity( pOtherMarine );
				if (fOtherHealth < 1.0f && m_iClip1 > 0)		// if he needs healing, show the give health cursor
				{
					pCrosshair->SetShowGiveHealth( CASWHudCrosshair::SHOW_HEALTH_LIT );
				}
			}
		}		
	}
#else
	bool CASW_Weapon_Medical_Satchel::MedSatchelEmpty()
	{
		return (m_iClip1 <=0 && m_iClip2 <= 0);
	}
	
	float CASW_Weapon_Medical_Satchel::GetInfestationCureAmount()
	{
		CASW_Marine *pMarine = GetMarine();
		if (!pMarine)
			return 0.0f;		

		float flCureAmount = 100.0f; //MarineSkills()->GetSkillBasedValueByMarine(pMarine, ASW_MARINE_SKILL_XENOWOUNDS) / 100.0f;

		CALL_ATTRIB_HOOK_FLOAT( flCureAmount, mod_xenowound_bonus );

		return flCureAmount;
	}

	int CASW_Weapon_Medical_Satchel::GetTotalMeds()
	{
		CASW_Marine *pMarine = GetMarine();
		if (!pMarine)
			return 0;

		int iMeds = 0;
		CASW_Weapon_Medical_Satchel* pSatchel = dynamic_cast<CASW_Weapon_Medical_Satchel*>(pMarine->GetWeapon(0));
		if (pSatchel)
		{
			iMeds += pSatchel->Clip1();
		}

		pSatchel = dynamic_cast<CASW_Weapon_Medical_Satchel*>(pMarine->GetWeapon(1));
		if (pSatchel)
		{
			iMeds += pSatchel->Clip1();
		}
		return iMeds;
	}
#endif