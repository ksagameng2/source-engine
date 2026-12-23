//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "cs_shareddefs.h"


CCSClassInfo g_ClassInfos[] =
{
	{ "None" },

	{ "Phoenix Connection" },
	{ "L337 KREW" },
	{ "Arctic Avengers" },
	{ "Guerilla Warfare" },

	{ "Seal Team 6" },
	{ "GSG-9" },
	{ "SAS" },
	{ "GIGN" }
};

const CCSClassInfo* GetCSClassInfo( int i )
{
	Assert( i >= 0 && i < ARRAYSIZE( g_ClassInfos ) );
	return &g_ClassInfos[i];
}


// Construct some arrays of player model strings, so we can statically initialize CUtlVectors for general usage
const char *CTPlayerModelStrings[] =
{
	"models/player/ct_urban.mdl",
	"models/player/ct_gsg9.mdl",
	"models/player/ct_sas.mdl",
	"models/player/ct_gign.mdl",
};
const char *TerroristPlayerModelStrings[] =
{
	"models/player/t_phoenix.mdl",
	"models/player/t_leet.mdl",
	"models/player/t_arctic.mdl",
	"models/player/t_guerilla.mdl",
};
CUtlVectorInitialized< const char * > CTPlayerModels( CTPlayerModelStrings, ARRAYSIZE( CTPlayerModelStrings ) );
CUtlVectorInitialized< const char * > TerroristPlayerModels( TerroristPlayerModelStrings, ARRAYSIZE( TerroristPlayerModelStrings ) );


// TODO: remove all unique calls to TF game, make generic
// Everything below this line
//-----------------------------------------------------------------------------
// Loadouts
//-----------------------------------------------------------------------------
const char *g_szWeaponTypeSubstrings[CS_WPN_TYPE_COUNT] =
{
	"PRIMARY",
	"SECONDARY",
	"MELEE",
	"GRENADE",
	"BUILDING",
	"PDA",
	"ITEM1",
	"ITEM2",
};

const char *g_szLoadoutStrings[LOADOUT_POSITION_COUNT] = 
{
	"primary",		// LOADOUT_POSITION_PRIMARY = 0,
	"secondary",	// LOADOUT_POSITION_SECONDARY,
	"melee",		// LOADOUT_POSITION_MELEE,
	"grenade",		// LOADOUT_POSITION_GRENADE,	// Obsolete
	"building",		// LOADOUT_POSITION_BUILDING,
	"pda",			// LOADOUT_POSITION_PDA,
	"pda2",			// LOADOUT_POSITION_PDA2
};

int g_aWeaponDamageTypes[] =
{
	DMG_GENERIC,							//CS_WEAPON_NONE = 0,
	//// Melee
	DMG_SLASH,								//CS_WEAPON_KNIFE,
	//// Pistols
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_DEAGLE,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_ELITE,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_FIVESEVEN,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_GLOCK,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_P228,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_USP,
	//// SMGs
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_MAC10,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_MP5,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_P90,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_TMP,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_UMP45,
	//// Rifles
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_AK47,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_AUG,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_FAMAS,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_GALIL,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_M4A1,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_SG552,
	//// Shotguns
	DMG_BUCKSHOT | DMG_USEDISTANCEMOD,		//CS_WEAPON_M3,
	DMG_BUCKSHOT | DMG_USEDISTANCEMOD,		//CS_WEAPON_XM1014,
	//// Snipers
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_AWP,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_G3SG1,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_SCOUT,
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_SG550,
	//// Machine guns
	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_M249,
	//// Grenades
	DMG_GENERIC,							//CS_WEAPON_GRENADE_FLASH,
	DMG_BLAST | DMG_HALF_FALLOFF,			//CS_WEAPON_GRENADE_FRAG,
	DMG_GENERIC,							//CS_WEAPON_GRENADE_SMOKE,

	//// Other
	DMG_GENERIC,							//CS_WEAPON_C4,

	// Equipment
	DMG_GENERIC,							//CS_WEAPON_SHIELDGUN,	// BOTPORT: Is this still needed?

	DMG_GENERIC,							//CS_WEAPON_KEVLAR,
	DMG_GENERIC,							//CS_WEAPON_ASSAULTSUIT,
	DMG_GENERIC,							//CS_WEAPON_NVG,

	DMG_BULLET | DMG_USE_HITLOCATIONS,		//CS_WEAPON_SMG,

	// CSTODO: make the item system no rely on TF specific code
	// This is a special entry that must match with CS_WEAPON_COUNT
	// to protect against updating the weapon list without updating this list
	TF_DMG_SENTINEL_VALUE
};

const char *g_szProjectileNames[] =
{
/*  CSTODO: convert bullet types
#define BULLET_PLAYER_50AE		"BULLET_PLAYER_50AE"
#define BULLET_PLAYER_762MM		"BULLET_PLAYER_762MM"
#define BULLET_PLAYER_556MM		"BULLET_PLAYER_556MM"
#define BULLET_PLAYER_556MM_BOX	"BULLET_PLAYER_556MM_BOX"
#define BULLET_PLAYER_338MAG	"BULLET_PLAYER_338MAG"
#define BULLET_PLAYER_9MM		"BULLET_PLAYER_9MM"
#define BULLET_PLAYER_BUCKSHOT	"BULLET_PLAYER_BUCKSHOT"
#define BULLET_PLAYER_45ACP		"BULLET_PLAYER_45ACP"
#define BULLET_PLAYER_357SIG	"BULLET_PLAYER_357SIG"
#define BULLET_PLAYER_57MM		"BULLET_PLAYER_57MM"
#define AMMO_TYPE_HEGRENADE		"AMMO_TYPE_HEGRENADE"
#define AMMO_TYPE_FLASHBANG		"AMMO_TYPE_FLASHBANG"
#define AMMO_TYPE_SMOKEGRENADE	"AMMO_TYPE_SMOKEGRENADE"
*/
	"",								//CS_WEAPON_NONE = 0,
	//// Pistols
	"projectile_bullet",			//CS_WEAPON_DEAGLE,
	"projectile_bullet",			//CS_WEAPON_ELITE,
	"projectile_bullet",			//CS_WEAPON_FIVESEVEN,
	"projectile_bullet",			//CS_WEAPON_GLOCK,
	"projectile_bullet",			//CS_WEAPON_P228,
	"projectile_bullet",			//CS_WEAPON_USP,
	//// SMGs
	"projectile_bullet",			//CS_WEAPON_MAC10,
	"projectile_bullet",			//CS_WEAPON_MP5,
	"projectile_bullet",			//CS_WEAPON_P90,
	"projectile_bullet",			//CS_WEAPON_TMP,
	"projectile_bullet",			//CS_WEAPON_UMP45,
	//// Rifles
	"projectile_bullet",			//CS_WEAPON_AK47,
	"projectile_bullet",			//CS_WEAPON_AUG,
	"projectile_bullet",			//CS_WEAPON_FAMAS,
	"projectile_bullet",			//CS_WEAPON_GALIL,
	"projectile_bullet",			//CS_WEAPON_M4A1,
	"projectile_bullet",			//CS_WEAPON_SG552,
	//// Shotguns
	"projectile_bullet",			//CS_WEAPON_M3,
	"projectile_bullet",			//CS_WEAPON_XM1014,
	//// Snipers
	"projectile_bullet",			//CS_WEAPON_AWP,
	"projectile_bullet",			//CS_WEAPON_G3SG1,
	"projectile_bullet",			//CS_WEAPON_SCOUT,
	"projectile_bullet",			//CS_WEAPON_SG550,
	//// Machine guns
	"projectile_bullet",			//CS_WEAPON_M249,
	//// Grenades
	"projectile_grenade",			//CS_WEAPON_GRENADE_FLASH,
	"projectile_grenade",			//CS_WEAPON_GRENADE_FRAG,
	"projectile_grenade",			//CS_WEAPON_GRENADE_SMOKE,

	"projectile_bullet",			//CS_WEAPON_SMG,
};

// these map to the projectiles named in g_szProjectileNames
int g_iProjectileWeapons[] = 
{
	CS_WEAPON_NONE,
	// Pistols
	CS_WEAPON_DEAGLE,
	CS_WEAPON_ELITE,
	CS_WEAPON_FIVESEVEN,
	CS_WEAPON_GLOCK,
	CS_WEAPON_P228,
	CS_WEAPON_USP,
	// SMGs
	CS_WEAPON_MAC10,
	CS_WEAPON_MP5,
	CS_WEAPON_P90,
	CS_WEAPON_TMP,
	CS_WEAPON_UMP45,
	// Rifles
	CS_WEAPON_AK47,
	CS_WEAPON_AUG,
	CS_WEAPON_FAMAS,
	CS_WEAPON_GALIL,
	CS_WEAPON_M4A1,
	CS_WEAPON_SG552,
	// Shotguns
	CS_WEAPON_M3,
	CS_WEAPON_XM1014,
	// Snipers
	CS_WEAPON_AWP,
	CS_WEAPON_G3SG1,
	CS_WEAPON_SCOUT,
	CS_WEAPON_SG550,
	// Machine guns
	CS_WEAPON_M249,
	// Grenades
	CS_WEAPON_GRENADE_FLASH,
	CS_WEAPON_GRENADE_FRAG,
	CS_WEAPON_GRENADE_SMOKE,

	CS_WEAPON_SMG // test weapon, remove when finished integrating weapons

	/////////////
	//CS_WEAPON_NONE,
	//CS_WEAPON_PISTOL,
	//CS_WEAPON_ROCKETLAUNCHER,
	//CS_WEAPON_PIPEBOMBLAUNCHER,
	//CS_WEAPON_GRENADELAUNCHER,
	//CS_WEAPON_SYRINGEGUN_MEDIC
	//CS_WEAPON_GRENADE
};

//-----------------------------------------------------------------------------
//PREITEMHACK
//-----------------------------------------------------------------------------
// Until we have the steam backend, we just store the player's ability 
// to use the unlockable weapons based on the achievements.
const char *g_pszAchievementsForUnlockables[NUM_UNLOCKABLE_WEAPONS] =
{
	"TF_MEDIC_ACHIEVE_PROGRESS1",	// UNLOCKWPN_MEDIC_1,
	"TF_MEDIC_ACHIEVE_PROGRESS2",	// UNLOCKWPN_MEDIC_2,	
	"TF_MEDIC_ACHIEVE_PROGRESS3",	// UNLOCKWPN_MEDIC_3,	
};
const char *g_pszUnlockableWeaponItemNames[NUM_UNLOCKABLE_WEAPONS] =
{
	"Unique Achievement SyringeGun",	// UNLOCKWPN_MEDIC_1,
	"Unique Achievement Medigun",		// UNLOCKWPN_MEDIC_2,
	"Unique Achievement Bonesaw",		// UNLOCKWPN_MEDIC_2,	
};