#include "cbase.h"
#include "asw_shareddefs.h"
#include "asw_gamerules.h"

ConVar asw_use_item_identification("asw_use_item_identification", "1", FCVAR_REPLICATED, "Whether to use the item identification method or not during a mission");

ConVar asw_marine_health_base( "asw_marine_health_base", "60", FCVAR_CHEAT | FCVAR_REPLICATED, "Health of marine at level 1" );
ConVar asw_marine_health_growth( "asw_marine_health_growth", "0.15", FCVAR_CHEAT | FCVAR_REPLICATED, "% change in marine health per level" );

#ifdef GAME_DLL
ConVar asw_crate_health_base( "asw_crate_health_base", "15", FCVAR_CHEAT, "Health of marine at level 1" );
ConVar asw_barrel_health_base( "asw_barrel_health_base", "3", FCVAR_CHEAT, "Health of marine at level 1" );
ConVar asw_egg_health_base( "asw_egg_health_base", "40", FCVAR_CHEAT, "Health of marine at level 1" );

ConVar asw_door_health_growth( "asw_door_health_growth", "0.15", FCVAR_CHEAT, "% change in health per level" );
ConVar asw_crate_health_growth( "asw_crate_health_growth", "0.15", FCVAR_CHEAT, "% change in health per level" );
ConVar asw_barrel_health_growth( "asw_barrel_health_growth", "0.15", FCVAR_CHEAT, "% change in health per level" );
ConVar asw_egg_health_growth( "asw_egg_health_growth", "0.15", FCVAR_CHEAT, "% change in health per level" );
ConVar asw_func_breakable_health_growth( "asw_func_breakable_health_growth", "0.15", FCVAR_CHEAT, "% change in health per level" );

ConVar asw_difficulty_alien_health_step( "asw_difficulty_alien_health_step", "0.15", FCVAR_CHEAT, "How much alien health is changed per mission difficulty level" );
ConVar asw_difficulty_alien_damage_step( "asw_difficulty_alien_damage_step", "0.15", FCVAR_CHEAT, "How much alien damage is changed per mission difficulty level" );

ConVar asw_damage_reduction_per_level_below( "asw_damage_reduction_per_level_below", "0.15", FCVAR_CHEAT, "Percentage damage reduction applied when hurting aliens that are above your marine level" );
ConVar asw_damage_bonus_per_level_above( "asw_damage_bonus_per_level_above", "0.05", FCVAR_CHEAT, "Percentage damage bonus applied when hurting aliens that are below your marine level" );
#endif

ConVar asw_hl_models( "asw_hl_models", "0", FCVAR_REPLICATED, "Use half life models" );

//-----------------------------------------------------------------------------
//PREITEMHACK
//-----------------------------------------------------------------------------
// Until we have the steam backend, we just store the player's ability 
// to use the unlockable weapons based on the achievements.
const char *g_pszAchievementsForUnlockables[NUM_UNLOCKABLE_WEAPONS] =
{
	"DUMMY",	// UNLOCKWPN_DUMMY,
};
const char *g_pszUnlockableWeaponItemNames[NUM_UNLOCKABLE_WEAPONS] =
{
	"Dummy",	// UNLOCKWPN_DUMMY,
};

const char *g_szLoadoutStrings[LOADOUT_POSITION_COUNT] = 
{
	"primary",		// LOADOUT_POSITION_PRIMARY = 0,
	"extra",		// LOADOUT_POSITION_EXTRA,
};

const char *g_szWeaponTypeSubstrings[ASW_WPN_TYPE_COUNT] =
{
	"PRIMARY",
	"EXTRA",
};

bool ClassHasUnlockableWeapons( int iClass )
{
	return false;
}

void CalculateRandomItemChances( int iWager, float &flAmmoChance, float &flWeaponChance, float &flArmorChance )
{
	float flWagerInterp = ( iWager - ASW_MONEY_WAGER_MIN ) / static_cast<float>( /*ASW_MONEY_WAGER_MAX*/4000 - ASW_MONEY_WAGER_MIN );

	// 75 <-> 15 <-> 05
	flAmmoChance = ( flWagerInterp < 0.5f ) ? ( 0.75f - flWagerInterp * 2.0f * 0.6f ) : ( 0.15f - ( flWagerInterp - 0.5f ) * 2.0f * 0.1f );

	// 05 <-> 15 <-> 75
	flArmorChance= ( flWagerInterp < 0.5f ) ? ( 0.05f + flWagerInterp * 2.0f * 0.1f ) : ( 0.15f + ( flWagerInterp - 0.5f ) * 2.0f * 0.6f );

	// 20 <-> 70 <-> 20
	flWeaponChance =  1.0f - ( flAmmoChance + flArmorChance );
}

const char* GetMarineClassString( ASW_Marine_Class marineClass )
{
	switch( marineClass )
	{
	case MARINE_CLASS_NCO: return "#asw_short_officer";
	case MARINE_CLASS_SPECIAL_WEAPONS: return "#asw_short_weaponspecialist";
	case MARINE_CLASS_MEDIC: return "#asw_short_medic";
	case MARINE_CLASS_TECH: return "#asw_short_tech";
	}
	return "";
}

bool IsAlienCollisionGroup(	int iCollisionGroup )
{
	return iCollisionGroup == HL2COLLISION_GROUP_HOUNDEYE ||
		iCollisionGroup == HL2COLLISION_GROUP_HEADCRAB ||
		iCollisionGroup == HL2COLLISION_GROUP_ANTLION ||
		iCollisionGroup == ASW_COLLISION_GROUP_BIG_ALIEN ||
		iCollisionGroup == ASW_COLLISION_GROUP_BUZZER ||
		iCollisionGroup == ASW_COLLISION_GROUP_BODY_SNATCHER ||
		iCollisionGroup == ASW_COLLISION_GROUP_BLOB_TINY ||
		iCollisionGroup == COLLISION_GROUP_NPC;
}

bool IsAlienClass( Class_T npc_class )
{
	return ( npc_class == CLASS_ASW_DRONE ||
		npc_class == CLASS_ASW_SHIELDBUG ||
		npc_class == CLASS_ASW_PARASITE ||
		npc_class == CLASS_ASW_HARVESTER ||
		npc_class == CLASS_ASW_GRUB ||
		npc_class == CLASS_ASW_ZOMBIE ||
		npc_class == CLASS_ASW_HYDRA ||
		npc_class == CLASS_BLOB ||
		npc_class == CLASS_ASW_SHAMAN ||
		npc_class == CLASS_ASW_EGG ||
		npc_class == CLASS_ASW_RANGER ||
		npc_class == CLASS_ASW_BOOMER ||
		npc_class == CLASS_ASW_BOOMERMINI ||
		npc_class == CLASS_ASW_MEATBUG ||
		npc_class == CLASS_ASW_RUNNER ||
		npc_class == CLASS_ASW_FLOCK ||
		npc_class == CLASS_ASW_HOUNDEYE ||
		npc_class == CLASS_ASW_ANTLION ||
		npc_class == CLASS_ASW_HEADCRAB ||
		npc_class == CLASS_ASW_ANTLION_GUARD ||
		npc_class == CLASS_ASW_COMBINE
		);
}

ENPCQuality_t NPCQualityFromString( const char *szQuality )
{
	if ( !Q_stricmp( szQuality, "Normal" ) )		return NPC_QUALITY_NORMAL;
	else if ( !Q_stricmp( szQuality, "Champion" ) )	return NPC_QUALITY_CHAMPION;
	else if ( !Q_stricmp( szQuality, "Elite" ) )	return NPC_QUALITY_ELITE;
	else if ( !Q_stricmp( szQuality, "Unique" ) )	return NPC_QUALITY_UNIQUE;
	else if ( !Q_stricmp( szQuality, "None" ) )		return NPC_QUALITY_NONE;

	return NPC_QUALITY_ANY;
}

SuitSlotOffset_t GetSuitSlotOffset( const char *szItemType )
{
	if ( !Q_stricmp( szItemType, "helmet" ) )		return SLOT_OFFSET_HELMET;
	else if ( !Q_stricmp( szItemType, "accessory" ) )	return SLOT_OFFSET_ACCESSORY;
	else if ( !Q_stricmp( szItemType, "shoulders" ) )	return SLOT_OFFSET_SHOULDERS;
	else if ( !Q_stricmp( szItemType, "backunit" ) )	return SLOT_OFFSET_BACK;
	else if ( !Q_stricmp( szItemType, "legs" ) )	return SLOT_OFFSET_LEGS;
	else if ( !Q_stricmp( szItemType, "arms" ) )		return SLOT_OFFSET_ARMS;
	else if ( !Q_stricmp( szItemType, "torso" ) )		return SLOT_OFFSET_TORSO;
	else if ( !Q_stricmp( szItemType, "feet" ) )		return SLOT_OFFSET_FEET;

	return SLOT_OFFSET_HELMET;
}

const char *GetItemTypeForSuitSlot( SuitSlotOffset_t slot )
{
	switch( slot )
	{
		case SLOT_OFFSET_HELMET: return "helmet";
		case SLOT_OFFSET_ACCESSORY: return "accessory";
		case SLOT_OFFSET_SHOULDERS: return "shoulders";
		case SLOT_OFFSET_BACK: return "backunit";
		case SLOT_OFFSET_LEGS: return "legs";
		case SLOT_OFFSET_ARMS: return "arms";
		case SLOT_OFFSET_TORSO: return "torso";
		case SLOT_OFFSET_FEET: return "feet";
	}
	return NULL;
}

//
// must match order in infested.fgd
//
string_t GetAlienClassName( int nAlientClassNum )
{
	switch ( nAlientClassNum )
	{
		case 25: return MAKE_STRING("asw_combine");
		case 24: return MAKE_STRING("asw_antlion_guard");
		case 23: return MAKE_STRING("asw_headcrab_poison");
		case 22: return MAKE_STRING("asw_headcrab_fast");
		case 21: return MAKE_STRING("asw_headcrab");
		case 20: return MAKE_STRING("asw_antlion");
		case 19: return MAKE_STRING("asw_ranger");
		case 18: return MAKE_STRING("asw_mortar_bug");
		case 17: return MAKE_STRING("asw_runner");
		case 16: return MAKE_STRING("asw_shaman");
		case 15: return MAKE_STRING("asw_blob_tiny");
		case 14: return MAKE_STRING("asw_hydra");
		case 13: return MAKE_STRING("asw_houndeye");
		case 12: return MAKE_STRING("asw_meatbug_large");
		case 11: return MAKE_STRING("asw_boomer_fast");
		case 10: return MAKE_STRING("asw_boomer");
		case 9: return MAKE_STRING("asw_meatbug_fast");
		case 8: return MAKE_STRING("asw_meatbug");
		case 7: return MAKE_STRING("asw_simple_drone");
		case 6: return MAKE_STRING("asw_harvester");
		case 5: return MAKE_STRING("asw_drone_jumper");
		case 4: return MAKE_STRING("asw_grub");
		case 3: return MAKE_STRING("asw_shieldbug");
		case 2: return MAKE_STRING("asw_parasite");
		case 1: return MAKE_STRING("UNKNOWN");
		case 0:
		default: return MAKE_STRING("asw_drone");
	}
}


#ifdef GAME_DLL

IDifficultyListener::IDifficultyListener()
{
	if ( ASWGameRules() )
	{
		ASWGameRules()->RegisterDifficultyListener( this );
	}
}

IDifficultyListener::~IDifficultyListener()
{
	if ( ASWGameRules() )
	{
		ASWGameRules()->UnregisterDifficultyListener( this );
	}
}

INumAliveMarinesListener::INumAliveMarinesListener()
{
	if ( ASWGameRules() )
	{
		ASWGameRules()->RegisterNumAliveMarinesListener( this );
	}
}

INumAliveMarinesListener::~INumAliveMarinesListener()
{
	if ( ASWGameRules() )
	{
		ASWGameRules()->UnregisterNumAliveMarinesListener( this );
	}
}

#else

IMPLEMENT_AUTO_LIST( IHealthTrackedAutoList );

#endif

const char* TargetSlotString( TargetSlot_t nTargetSlotType )
{
	switch( nTargetSlotType )
	{
		case TARGET_SLOT_NONE: return "TARGET_SLOT_NONE"; break;
		case TARGET_SLOT_MELEE: return "TARGET_SLOT_MELEE"; break;
		case TARGET_SLOT_RANGED: return "TARGET_SLOT_RANGED"; break;
	}
	return "Unknown";
}
