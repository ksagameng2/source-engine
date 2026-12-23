#include "cbase.h"

#ifdef CLIENT_DLL
	#include "c_asw_marine.h"
	#include "c_asw_marine_resource.h"
	#include "c_asw_game_resource.h"
	#define CASW_Marine C_ASW_Marine
	#define CASW_Marine_Resource C_ASW_Marine_Resource
	#define CASW_Game_Resource C_ASW_Game_Resource
#else
	#include "asw_marine.h"
	#include "asw_marine_resource.h"
	#include "asw_game_resource.h"
#endif
#include "asw_marine_skills.h"
#include "asw_marine_profile.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// base convars
ConVar asw_skill_leadership_accuracy_chance_base("asw_skill_leadership_accuracy_chance_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_leadership_damage_resist_base("asw_skill_leadership_damage_resist_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_vindicator_dmg_base("asw_skill_vindicator_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_vindicator_pellets_base("asw_skill_vindicator_pellets_base", "0", FCVAR_REPLICATED );

ConVar asw_skill_autogun_base("asw_skill_autogun_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_piercing_base("asw_skill_piercing_base", "0", FCVAR_REPLICATED );

ConVar asw_skill_healing_charges_base("asw_skill_healing_charges_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_self_healing_charges_base("asw_skill_self_healing_charges_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_healing_medkit_hps_base("asw_skill_healing_medkit_hps_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_healing_hps_base("asw_skill_healing_hps_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_healing_grenade_base("asw_skill_healing_grenade_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_healing_gun_charges_base("asw_skill_healing_gun_charges_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_healing_gun_base("asw_skill_healing_gun_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_xenowounds_base("asw_skill_xenowounds_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_drugs_base("asw_skill_drugs_base", "0", FCVAR_REPLICATED );

ConVar asw_skill_hacking_speed_base("asw_skill_hacking_speed_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_scanner_base("asw_skill_scanner_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_engineering_welding_base("asw_skill_engineering_welding_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_engineering_sentry_base("asw_skill_engineering_sentry_base", "0", FCVAR_REPLICATED );

ConVar asw_skill_grenades_radius_base("asw_skill_grenades_radius_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_dmg_base("asw_skill_grenades_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_incendiary_dmg_base("asw_skill_grenades_incendiary_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_cluster_dmg_base("asw_skill_grenades_cluster_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_clusters_base("asw_skill_grenades_clusters_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_flechette_dmg_base("asw_skill_grenades_flechette_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_hornet_dmg_base("asw_skill_grenades_hornet_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_hornet_count_base("asw_skill_grenades_hornet_count_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_hornet_interval_base("asw_skill_grenades_hornet_interval_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_freeze_radius_base("asw_skill_grenades_freeze_radius_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_freeze_duration_base("asw_skill_grenades_freeze_duration_base", "0", FCVAR_REPLICATED );

ConVar asw_skill_health_base("asw_skill_health_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_melee_dmg_base("asw_skill_melee_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_melee_force_base("asw_skill_melee_force_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_melee_speed_base("asw_skill_melee_speed_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_reloading_base("asw_skill_reloading_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_agility_movespeed_base("asw_skill_agility_movespeed_base", "0", FCVAR_REPLICATED );

// step convars
ConVar asw_skill_leadership_accuracy_chance_step("asw_skill_leadership_accuracy_chance_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_leadership_damage_resist_step("asw_skill_leadership_damage_resist_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_vindicator_dmg_step("asw_skill_vindicator_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_vindicator_pellets_step("asw_skill_vindicator_pellets_step", "0", FCVAR_REPLICATED );

ConVar asw_skill_autogun_step("asw_skill_autogun_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_piercing_step("asw_skill_piercing_step", "0", FCVAR_REPLICATED );

ConVar asw_skill_healing_charges_step("asw_skill_healing_charges_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_self_healing_charges_step("asw_skill_self_healing_charges_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_healing_hps_step("asw_skill_healing_hps_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_healing_grenade_step("asw_skill_healing_grenade_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_healing_gun_charges_step("asw_skill_healing_gun_charges_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_healing_gun_step("asw_skill_healing_gun_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_healing_medkit_hps_step("asw_skill_healing_medkit_hps_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_xenowounds_step("asw_skill_xenowounds_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_drugs_step("asw_skill_drugs_step", "0", FCVAR_REPLICATED );

ConVar asw_skill_hacking_speed_step("asw_skill_hacking_speed_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_scanner_step("asw_skill_scanner_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_engineering_welding_step("asw_skill_engineering_welding_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_engineering_sentry_step("asw_skill_engineering_sentry_step", "0", FCVAR_REPLICATED );

ConVar asw_skill_grenades_radius_step("asw_skill_grenades_radius_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_dmg_step("asw_skill_grenades_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_incendiary_dmg_step("asw_skill_grenades_incendiary_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_cluster_dmg_step("asw_skill_grenades_cluster_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_clusters_step("asw_skill_grenades_clusters_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_flechette_dmg_step("asw_skill_grenades_flechette_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_hornet_dmg_step("asw_skill_grenades_hornet_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_hornet_count_step("asw_skill_grenades_hornet_count_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_hornet_interval_step("asw_skill_grenades_hornet_interval_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_freeze_radius_step("asw_skill_grenades_freeze_radius_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_grenades_freeze_duration_step("asw_skill_grenades_freeze_duration_step", "0", FCVAR_REPLICATED );

ConVar asw_skill_health_step("asw_skill_health_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_melee_dmg_step("asw_skill_melee_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_melee_force_step("asw_skill_melee_force_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_melee_speed_step("asw_skill_melee_speed_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_reloading_step("asw_skill_reloading_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_agility_movespeed_step("asw_skill_agility_movespeed_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_agility_reload_step("asw_skill_agility_reload_step", "0", FCVAR_REPLICATED );

ConVar asw_skill_mines_fires_base("asw_skill_mines_fires_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_mines_fires_step("asw_skill_mines_fires_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_mines_duration_base("asw_skill_mines_duration_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_mines_duration_step("asw_skill_mines_duration_step", "0", FCVAR_REPLICATED );

// accuracy convars
ConVar asw_skill_accuracy_rifle_dmg_base("asw_skill_accuracy_rifle_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_rifle_dmg_step("asw_skill_accuracy_rifle_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_prifle_dmg_base("asw_skill_accuracy_prifle_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_prifle_dmg_step("asw_skill_accuracy_prifle_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_shotgun_dmg_base("asw_skill_accuracy_shotgun_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_shotgun_dmg_step("asw_skill_accuracy_shotgun_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_railgun_dmg_base("asw_skill_accuracy_railgun_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_railgun_dmg_step("asw_skill_accuracy_railgun_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_flamer_dmg_base("asw_skill_accuracy_flamer_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_flamer_dmg_step("asw_skill_accuracy_flamer_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_pistol_dmg_base("asw_skill_accuracy_pistol_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_pistol_dmg_step("asw_skill_accuracy_pistol_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_pdw_dmg_base("asw_skill_accuracy_pdw_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_pdw_dmg_step("asw_skill_accuracy_pdw_dmg_step", "0", FCVAR_REPLICATED );
ConVar asw_skill_muzzle_flash_base("asw_skill_muzzle_flash_base", "1.0", FCVAR_REPLICATED );
ConVar asw_skill_muzzle_flash_step("asw_skill_muzzle_flash_step", "0.2", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_sniper_rifle_dmg_base("asw_skill_accuracy_sniper_rifle_dmg_base", "0", FCVAR_REPLICATED );
ConVar asw_skill_accuracy_sniper_rifle_dmg_step("asw_skill_accuracy_sniper_rifle_dmg_step", "0", FCVAR_REPLICATED );

namespace
{
	float MuzzleFlashScale(int iSkillPoints)
	{
		return asw_skill_muzzle_flash_base.GetFloat() + (asw_skill_muzzle_flash_step.GetFloat() * (float)iSkillPoints);
	}
};

CASW_Marine_Skills::CASW_Marine_Skills()
{
#ifndef CLIENT_DLL
	m_hLastSkillMarine = NULL;
#endif
}

// accessor functions to get at any game variables that are based on a skill
float CASW_Marine_Skills::GetSkillBasedValueByMarine(CASW_Marine *pMarine, int iSkillIndex, int iSubSkill)
{
	if (!pMarine || !pMarine->GetMarineProfile())
		return 0;
	return GetSkillBasedValue(pMarine->GetMarineProfile(), iSkillIndex, iSubSkill);
}

float CASW_Marine_Skills::GetSkillBasedValueByMarineResource(CASW_Marine_Resource *pMarineResource, int iSkillIndex, int iSubSkill)
{
	if (!pMarineResource)
		return 0;

	return GetSkillBasedValue(pMarineResource->GetProfile(), iSkillIndex, iSubSkill);
}

float CASW_Marine_Skills::GetSkillBasedValue( CASW_Marine_Profile *pProfile, int iSkillIndex, int iSubSkill, int iSkillPoints)
{
	if ( !ASWGameResource() || !MarineProfileList() || !pProfile )
		return 0;

	int iProfileIndex = pProfile->m_ProfileIndex;
	if (iProfileIndex < 0 || iProfileIndex >=MarineProfileList()->m_NumProfiles)
		return 0;

	if (iSkillPoints == -1)
	{
		// get the skill points from the ASWGameResource
		iSkillPoints = ASWGameResource()->GetMarineSkill(iProfileIndex, iSkillIndex);
	}

	if (iSkillIndex < 3)
	{
		if (pProfile->GetMarineClass() == MARINE_CLASS_NCO)
		{
			switch (iSkillIndex)
			{
			case ASW_MARINE_SKILL_LEADERSHIP:
				if (iSubSkill == ASW_MARINE_SUBSKILL_LEADERSHIP_ACCURACY_CHANCE)			
					return asw_skill_leadership_accuracy_chance_base.GetFloat() + asw_skill_leadership_accuracy_chance_step.GetFloat() * iSkillPoints;
				else	// ASW_MARINE_SUBSKILL_LEADERSHIP_DAMAGE_RESIST
					return asw_skill_leadership_damage_resist_base.GetFloat() + asw_skill_leadership_damage_resist_step.GetFloat() * iSkillPoints;
				break;								
			case ASW_MARINE_SKILL_VINDICATOR:
				if (iSubSkill == ASW_MARINE_SUBSKILL_VINDICATOR_DAMAGE)
					return asw_skill_vindicator_dmg_base.GetFloat() + asw_skill_vindicator_dmg_step.GetFloat() * iSkillPoints;
				else if (iSubSkill == ASW_MARINE_SUBSKILL_VINDICATOR_PELLETS)
					return asw_skill_vindicator_pellets_base.GetFloat() + asw_skill_vindicator_pellets_step.GetFloat() * iSkillPoints;
				else // ASW_MARINE_SUBSKILL_VINDICATOR_MUZZLE
					return MuzzleFlashScale(iSkillPoints);
				break;
			case ASW_MARINE_SKILL_MINES:
				if (iSubSkill == ASW_MARINE_SUBSKILL_MINES_FIRES)
					return asw_skill_mines_fires_base.GetFloat() + asw_skill_mines_fires_step.GetFloat() * iSkillPoints;
				else
					return asw_skill_mines_duration_base.GetFloat() + asw_skill_mines_duration_step.GetFloat() * iSkillPoints;
					
				break;
				default: break;
			}
		}
		else if (pProfile->GetMarineClass() == MARINE_CLASS_SPECIAL_WEAPONS)
		{
			switch (iSkillIndex)
			{
			case ASW_MARINE_SKILL_AUTOGUN:
				if (iSubSkill == ASW_MARINE_SUBSKILL_AUTOGUN_DMG)
					return asw_skill_autogun_base.GetFloat() + asw_skill_autogun_step.GetFloat() * iSkillPoints;
				else // ASW_MARINE_SUBSKILL_AUTOGUN_MUZZLE
					return MuzzleFlashScale(iSkillPoints);
				break;
			case ASW_MARINE_SKILL_STOPPING_POWER:
				return iSkillPoints;
				break;
			case ASW_MARINE_SKILL_PIERCING:
				return asw_skill_piercing_base.GetFloat() + asw_skill_piercing_step.GetFloat() * iSkillPoints;
				break;
			default: break;
			}
		}
		else if (pProfile->GetMarineClass() == MARINE_CLASS_MEDIC)
		{
			switch (iSkillIndex)
			{
			case ASW_MARINE_SKILL_HEALING:
				switch( iSubSkill )
				{
					case ASW_MARINE_SUBSKILL_HEALING_CHARGES: return asw_skill_healing_charges_base.GetFloat() + asw_skill_healing_charges_step.GetFloat() * iSkillPoints; break;
					case ASW_MARINE_SUBSKILL_SELF_HEALING_CHARGES: return asw_skill_self_healing_charges_base.GetFloat() + asw_skill_self_healing_charges_step.GetFloat() * iSkillPoints; break;
					case ASW_MARINE_SUBSKILL_HEALING_HPS: return asw_skill_healing_hps_base.GetFloat() + asw_skill_healing_hps_step.GetFloat() * iSkillPoints; break;
					case ASW_MARINE_SUBSKILL_HEAL_GRENADE_HEAL_AMOUNT: return asw_skill_healing_grenade_base.GetFloat() + asw_skill_healing_grenade_step.GetFloat() * iSkillPoints; break;
					case ASW_MARINE_SUBSKILL_HEAL_GUN_CHARGES: return asw_skill_healing_gun_charges_base.GetFloat() + asw_skill_healing_gun_charges_step.GetFloat() * iSkillPoints; break;
					case ASW_MARINE_SUBSKILL_HEAL_GUN_HEAL_AMOUNT: return asw_skill_healing_gun_base.GetFloat() + asw_skill_healing_gun_step.GetFloat() * iSkillPoints; break;					
					default: return asw_skill_healing_medkit_hps_base.GetFloat() + asw_skill_healing_medkit_hps_step.GetFloat() * iSkillPoints; break;
				}
				break;
			case ASW_MARINE_SKILL_XENOWOUNDS:
				return asw_skill_xenowounds_base.GetFloat() + asw_skill_xenowounds_step.GetFloat() * iSkillPoints;
				break;
			case ASW_MARINE_SKILL_DRUGS:
				return asw_skill_drugs_base.GetFloat() + asw_skill_drugs_step.GetFloat() * iSkillPoints;
				break;
			default: break;
			}
		}
		else if (pProfile->GetMarineClass() == MARINE_CLASS_TECH)
		{
			switch (iSkillIndex)
			{
			case ASW_MARINE_SKILL_HACKING:
				if (iSubSkill == ASW_MARINE_SUBSKILL_HACKING_TUMBLER_COUNT_REDUCTION)
				{
					if (iSkillPoints >= 3)
						return 1;
					return 0;
				}
				else if (iSubSkill == ASW_MARINE_SUBSKILL_HACKING_ENTRIES_PER_TUMBLER_REDUCTION)
				{
					if (iSkillPoints >= 2)
						return 2;
					else if (iSkillPoints >= 4)
						return 4;
					return 0;
				}				
				//else if (iSubSkill == ASW_MARINE_SUBSKILL_HACKING_SPEED_SCALE)
				return asw_skill_hacking_speed_base.GetFloat() + asw_skill_hacking_speed_step.GetFloat() * iSkillPoints;
				break;
			case ASW_MARINE_SKILL_SCANNER:
				return asw_skill_scanner_base.GetFloat() + asw_skill_scanner_step.GetFloat() * iSkillPoints;
				break;
			case ASW_MARINE_SKILL_ENGINEERING:
				if (iSubSkill == ASW_MARINE_SUBSKILL_ENGINEERING_WELDING)			
					return asw_skill_engineering_welding_base.GetFloat() + asw_skill_engineering_welding_step.GetFloat() * iSkillPoints;
				else
					return asw_skill_engineering_sentry_base.GetFloat() + asw_skill_engineering_sentry_step.GetFloat() * iSkillPoints;
				break;
			default: break;
			}
		}
	}
	else
	{
		switch (iSkillIndex)
		{
		case ASW_MARINE_SKILL_ACCURACY:
			switch (iSubSkill)
			{
				case ASW_MARINE_SUBSKILL_ACCURACY_MUZZLE: return MuzzleFlashScale(iSkillPoints); break;
				case ASW_MARINE_SUBSKILL_ACCURACY_PRIFLE_DMG: return asw_skill_accuracy_prifle_dmg_base.GetFloat() + asw_skill_accuracy_prifle_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_ACCURACY_SHOTGUN_DMG: return asw_skill_accuracy_shotgun_dmg_base.GetFloat() + asw_skill_accuracy_shotgun_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_ACCURACY_RAILGUN_DMG: return asw_skill_accuracy_railgun_dmg_base.GetFloat() + asw_skill_accuracy_railgun_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_ACCURACY_FLAMER_DMG: return asw_skill_accuracy_flamer_dmg_base.GetFloat() + asw_skill_accuracy_flamer_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_ACCURACY_PISTOL_DMG: return asw_skill_accuracy_pistol_dmg_base.GetFloat() + asw_skill_accuracy_pistol_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_ACCURACY_PDW_DMG: return asw_skill_accuracy_pdw_dmg_base.GetFloat() + asw_skill_accuracy_pdw_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_ACCURACY_SNIPER_RIFLE_DMG:  return asw_skill_accuracy_sniper_rifle_dmg_base.GetFloat() + asw_skill_accuracy_sniper_rifle_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_ACCURACY_RIFLE_DMG:
				default: return asw_skill_accuracy_rifle_dmg_base.GetFloat() + asw_skill_accuracy_rifle_dmg_step.GetFloat() * iSkillPoints; break;
			}			
			break;
		case ASW_MARINE_SKILL_GRENADES:
			switch ( iSubSkill )
			{
				case ASW_MARINE_SUBSKILL_GRENADE_RADIUS: return asw_skill_grenades_radius_base.GetFloat() + asw_skill_grenades_radius_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_GRENADE_CLUSTERS: return asw_skill_grenades_clusters_base.GetFloat() + asw_skill_grenades_clusters_step.GetFloat() * iSkillPoints;	break;
				case ASW_MARINE_SUBSKILL_GRENADE_INCENDIARY_DMG: return asw_skill_grenades_incendiary_dmg_base.GetFloat() + asw_skill_grenades_incendiary_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_GRENADE_CLUSTER_DMG: return asw_skill_grenades_cluster_dmg_base.GetFloat() + asw_skill_grenades_cluster_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_GRENADE_FLECHETTE_DMG: return asw_skill_grenades_flechette_dmg_base.GetFloat() + asw_skill_grenades_flechette_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_GRENADE_HORNET_DMG: return asw_skill_grenades_hornet_dmg_base.GetFloat() + asw_skill_grenades_hornet_dmg_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_GRENADE_HORNET_COUNT: return asw_skill_grenades_hornet_count_base.GetFloat() + asw_skill_grenades_hornet_count_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_GRENADE_HORNET_INTERVAL: return asw_skill_grenades_hornet_interval_base.GetFloat() + asw_skill_grenades_hornet_interval_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_GRENADE_FREEZE_RADIUS: return asw_skill_grenades_freeze_radius_base.GetFloat() + asw_skill_grenades_freeze_radius_step.GetFloat() * iSkillPoints; break;
				case ASW_MARINE_SUBSKILL_GRENADE_FREEZE_DURATION: return asw_skill_grenades_freeze_duration_base.GetFloat() + asw_skill_grenades_freeze_duration_step.GetFloat() * iSkillPoints; break;
				default: return asw_skill_grenades_dmg_base.GetFloat() + asw_skill_grenades_dmg_step.GetFloat() * iSkillPoints; break;
			}
			break;
		case ASW_MARINE_SKILL_HEALTH:
			return asw_skill_health_base.GetFloat() + asw_skill_health_step.GetFloat() * iSkillPoints;
			break;
		case ASW_MARINE_SKILL_MELEE:
			if (iSubSkill == ASW_MARINE_SUBSKILL_MELEE_DMG)
				return 15 + random->RandomInt(0, asw_skill_melee_dmg_base.GetFloat() + asw_skill_melee_dmg_step.GetFloat() * iSkillPoints);
			else if (iSubSkill == ASW_MARINE_SUBSKILL_MELEE_FLINCH)
			{
				// return a different length flinch (tiny, small, large) based on our skill points
				if (iSkillPoints <= 1)
					return 0;
				else if (iSkillPoints <= 3)
					return 1;
				else
					return 2;
			}
			else if (iSubSkill == ASW_MARINE_SUBSKILL_MELEE_SPEED)
			{
				return asw_skill_melee_speed_base.GetFloat() + asw_skill_melee_speed_step.GetFloat() * iSkillPoints;
			}
			else
				return asw_skill_melee_force_base.GetFloat() + asw_skill_melee_force_step.GetFloat() * iSkillPoints;
			break;
		case ASW_MARINE_SKILL_RELOADING:
			if (iSubSkill == ASW_MARINE_SUBSKILL_RELOADING_SPEED_SCALE)
				return asw_skill_reloading_base.GetFloat() + asw_skill_reloading_step.GetFloat() * iSkillPoints;
			else	// ASW_MARINE_SUBSKILL_RELOADING_SOUND
				return iSkillPoints;
			break;
		case ASW_MARINE_SKILL_AGILITY:
			return asw_skill_agility_movespeed_base.GetFloat() + asw_skill_agility_movespeed_step.GetFloat() * iSkillPoints;
			break;
		default:
			Assert( "Unknown marine skill or subskill" );
			return 0;
			break;
		}
	}
	Assert( "Unknown marine skill or subskill" );
	return 0;
}

float CASW_Marine_Skills::GetBestSkillValue(bool bSapper, bool bSpecialWeapons, bool bFirstAid, bool bTech, int iSkillIndex, int iSubSkill)
{
	if ( !ASWGameResource() || !MarineProfileList() )
		return 0;

	float fBestSkill = -1;
	CASW_Game_Resource *pGameResource = ASWGameResource();

	// find the live marine with the highest value for this skill
	for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
	{
		CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
		if (pMR && pMR->GetHealthPercent() > 0 && pMR->IsAlive() && pMR->GetProfile())
		{
			// check he's the right class
			if (bSapper && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_NCO)
				continue;
			if (bSpecialWeapons && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_SPECIAL_WEAPONS)
				continue;
			if (bFirstAid && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_MEDIC)
				continue;
			if (bTech && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_TECH)
				continue;

			float skill = GetSkillBasedValueByMarineResource(pMR, iSkillIndex, iSubSkill);
			if (skill > fBestSkill)
				fBestSkill = skill;
		}
	}
	return fBestSkill;
}

float CASW_Marine_Skills::GetHighestSkillValueNearby(const Vector &pos, float MaxDistance, bool bSapper, bool bSpecialWeapons, bool bFirstAid, bool bTech, int iSkillIndex, int iSubSkill)
{
#ifndef CLIENT_DLL
	m_hLastSkillMarine = NULL;
#endif
	if ( !ASWGameResource() || !MarineProfileList() )
		return 0;

	float fBestSkill = -1;
	CASW_Game_Resource *pGameResource = ASWGameResource();

	// find the live marine with the highest value for this skill
	for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
	{
		CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
		if (pMR && pMR->GetHealthPercent() > 0 && pMR->IsAlive() && pMR->GetProfile() && pMR->GetMarineEntity())
		{
			// check he's the right class
			if (bSapper && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_NCO)
				continue;
			if (bSpecialWeapons && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_SPECIAL_WEAPONS)
				continue;
			if (bFirstAid && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_MEDIC)
				continue;
			if (bTech && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_TECH)
				continue;

			// check he's near enough
			float dist = pMR->GetMarineEntity()->GetAbsOrigin().DistTo(pos);
			if (dist > MaxDistance)
				continue;

			float skill = GetSkillBasedValueByMarineResource(pMR, iSkillIndex, iSubSkill);
			if (skill > fBestSkill)
			{
				fBestSkill = skill;
#ifndef CLIENT_DLL
				m_hLastSkillMarine = pMR->GetMarineEntity();
#endif
			}
		}
	}
	return fBestSkill;
}

float CASW_Marine_Skills::GetLowestSkillValueNearby(const Vector &pos, float MaxDistance, bool bSapper, bool bSpecialWeapons, bool bFirstAid, bool bTech, int iSkillIndex, int iSubSkill)
{
#ifndef CLIENT_DLL
	m_hLastSkillMarine = NULL;
#endif
	if ( !ASWGameResource() || !MarineProfileList() )
		return 0;

	float fBestSkill = -1;
	CASW_Game_Resource *pGameResource = ASWGameResource();

	// find the live marine with the highest value for this skill
	for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
	{
		CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
		if (pMR && pMR->GetHealthPercent() > 0 && pMR->IsAlive() && pMR->GetProfile() && pMR->GetMarineEntity())
		{
			// check he's the right class
			if (bSapper && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_NCO)
				continue;
			if (bSpecialWeapons && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_SPECIAL_WEAPONS)
				continue;
			if (bFirstAid && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_MEDIC)
				continue;
			if (bTech && pMR->GetProfile()->GetMarineClass() != MARINE_CLASS_TECH)
				continue;

			// check he's near enough
			float dist = pMR->GetMarineEntity()->GetAbsOrigin().DistTo(pos);
			if (dist > MaxDistance)
				continue;

			float skill = GetSkillBasedValueByMarineResource(pMR, iSkillIndex, iSubSkill);
			if (fBestSkill == -1 || skill < fBestSkill)
			{
#ifndef CLIENT_DLL
				m_hLastSkillMarine = pMR->GetMarineEntity();
#endif
				fBestSkill = skill;
			}
		}
	}
	return fBestSkill;
}

#ifdef CLIENT_DLL
const char* CASW_Marine_Skills::GetSkillImage( ASW_Marine_Class nMarineClass, int nSkillIndex )
{
	static char szImageName[ 128 ];
	szImageName[0] = 0;

	if ( nSkillIndex < 3 )
	{		
		// class specific
		if ( nMarineClass == MARINE_CLASS_NCO )
		{
			if (nSkillIndex == 0) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Leadership"); }
			else if (nSkillIndex == 1) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Vindicator"); }
			else if (nSkillIndex == 2) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/SkillIncendiary"); }
		}
		else if ( nMarineClass == MARINE_CLASS_SPECIAL_WEAPONS )
		{
			if (nSkillIndex == 0) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Autogun"); }
			else if (nSkillIndex == 1) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Secondary"); }
			else if (nSkillIndex == 2) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Piercing"); }
		}
		else if ( nMarineClass == MARINE_CLASS_MEDIC )
		{
			if (nSkillIndex == 0) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Healing"); }
			else if (nSkillIndex == 1) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Xenowound"); }
			else if (nSkillIndex == 2) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Drugs"); }
		}
		else if ( nMarineClass == MARINE_CLASS_TECH )
		{
			if (nSkillIndex == 0) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Hacking"); }
			else if (nSkillIndex == 1) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Scanner"); }
			else if (nSkillIndex == 2) { Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Engineering"); }
		}
	}
	else
	{
		// fixed:
		switch ( nSkillIndex )
		{
		case 3: Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Accuracy"); break;
		case 4: Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Grenade"); break;
		case 5: Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Health"); break;
		case 6: Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Melee"); break;
		case 7: Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/SkillReload"); break;
		case 8: Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Agility"); break;
		case 9: Q_snprintf( szImageName, sizeof( szImageName ), "%s", "swarm/SkillButtons/Spare"); break;
		}
	}
	return szImageName;
}

const char* CASW_Marine_Skills::GetSkillName( ASW_Marine_Class nMarineClass, int nSkillIndex )
{	
	if ( nSkillIndex < 3 )
	{
		// class specific
		if ( nMarineClass == MARINE_CLASS_NCO)
		{
			if ( nSkillIndex == 0) return "#asw_leadership";
			else if ( nSkillIndex == 1) return "#asw_vindicator";
			else if ( nSkillIndex == 2) return "#asw_incendiarym";
		}
		else if ( nMarineClass == MARINE_CLASS_SPECIAL_WEAPONS)
		{
			if ( nSkillIndex == 0) return "#asw_autogunsk";
			else if ( nSkillIndex == 1) return "#asw_stopping";
			else if ( nSkillIndex == 2) return "#asw_piercingbullets";
		}
		else if ( nMarineClass == MARINE_CLASS_MEDIC)
		{
			if ( nSkillIndex == 0) return "#asw_healing";
			else if ( nSkillIndex == 1) return "#asw_xenowound";
			else if ( nSkillIndex == 2) return "#asw_combatdrugs";
		}
		else if ( nMarineClass == MARINE_CLASS_TECH)
		{
			if ( nSkillIndex == 0) return "#asw_hacking";
			else if ( nSkillIndex == 1) return "#asw_scanner";
			else if ( nSkillIndex == 2) return "#asw_engineering";
		}
	}
	else
	{
		// fixed:
		switch ( nSkillIndex )
		{
		case 3: return "#asw_accuracy"; break;
		case 4: return "#asw_grenades"; break;
		case 5: return "#asw_health"; break;
		case 6: return "#asw_melee"; break;
		case 7: return "#asw_reloading"; break;
		case 8: return "#asw_agility"; break;
		case 9: return "#asw_points"; break;
		default: return ""; break;
		}
	}
	return "";
}
#endif

int CASW_Marine_Skills::GetMaxSkillPoints( ASW_Marine_Class nMarineClass, int nSkillIndex )
{
	int nMaxSkillPoints = 0;

	if ( nSkillIndex < 3 )
	{		
		// class specific
		if ( nMarineClass == MARINE_CLASS_NCO )
		{
			if (nSkillIndex == 0) { nMaxSkillPoints = 5; }
			else if (nSkillIndex == 1) { nMaxSkillPoints = 5; }
			else if (nSkillIndex == 2) { nMaxSkillPoints = 5; }
		}
		else if ( nMarineClass == MARINE_CLASS_SPECIAL_WEAPONS )
		{
			if (nSkillIndex == 0) { nMaxSkillPoints = 5; }
			else if (nSkillIndex == 1) { nMaxSkillPoints = 5; }
			else if (nSkillIndex == 2) { nMaxSkillPoints = 5; }
		}
		else if ( nMarineClass == MARINE_CLASS_MEDIC )
		{
			if (nSkillIndex == 0) { nMaxSkillPoints = 5; }
			else if (nSkillIndex == 1) { nMaxSkillPoints = 3; }
			else if (nSkillIndex == 2) { nMaxSkillPoints = 5; }
		}
		else if ( nMarineClass == MARINE_CLASS_TECH )
		{
			if (nSkillIndex == 0) { nMaxSkillPoints = 5; }
			else if (nSkillIndex == 1) { nMaxSkillPoints = 3; }
			else if (nSkillIndex == 2) { nMaxSkillPoints = 3; }
		}
	}
	else
	{
		// fixed:
		switch ( nSkillIndex )
		{
		case 3: nMaxSkillPoints = 5; break;
		case 4: nMaxSkillPoints = 5; break;
		case 5: nMaxSkillPoints = 5; break;
		case 6: nMaxSkillPoints = 5; break;
		case 7: nMaxSkillPoints = 5; break;
		case 8: nMaxSkillPoints = 5; break;
		case 9: nMaxSkillPoints = 0; break;
		}
	}

	return nMaxSkillPoints;
}



// global instance
CASW_Marine_Skills g_MarineSkills;
CASW_Marine_Skills* MarineSkills()
{
	return &g_MarineSkills;
}