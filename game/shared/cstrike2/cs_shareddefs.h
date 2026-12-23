//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Shared CS definitions.
//
//=============================================================================//

#ifndef CS_SHAREDDEFS_H
#define CS_SHAREDDEFS_H
#ifdef _WIN32
#pragma once
#endif



/*======================*/
//      Menu stuff      //
/*======================*/

#include <game/client/iviewport.h>

// CS-specific viewport panels
#define PANEL_CLASS_CT				"class_ct"
#define PANEL_CLASS_TER				"class_ter"

// Buy sub menus
#define MENU_PISTOL					"menu_pistol"
#define MENU_SHOTGUN				"menu_shotgun"
#define MENU_RIFLE					"menu_rifle"
#define MENU_SMG					"menu_smg"
#define MENU_MACHINEGUN				"menu_mg"
#define MENU_EQUIPMENT				"menu_equip"


#define MAX_HOSTAGES				12
#define MAX_HOSTAGE_RESCUES			4


template< class T >
class CUtlVectorInitialized : public CUtlVector< T >
{
public:
	CUtlVectorInitialized( T* pMemory, int numElements ) : CUtlVector< T >( pMemory, numElements )
	{
		SetSize( numElements );
	}
};

extern CUtlVectorInitialized< const char * > CTPlayerModels;
extern CUtlVectorInitialized< const char * > TerroristPlayerModels;


// These go in CCSPlayer::m_iAddonBits and get sent to the client so it can create
// grenade models hanging off players.
#define ADDON_FLASHBANG_1		0x001
#define ADDON_FLASHBANG_2		0x002
#define ADDON_HE_GRENADE		0x004
#define ADDON_SMOKE_GRENADE		0x008
#define ADDON_C4				0x010
#define ADDON_DEFUSEKIT			0x020
#define ADDON_PRIMARY			0x040
#define ADDON_PISTOL			0x080
#define ADDON_PISTOL2			0x100
#define NUM_ADDON_BITS			9


// Indices of each weapon slot.
#define WEAPON_SLOT_RIFLE		0	// (primary slot)
#define WEAPON_SLOT_PISTOL		1	// (secondary slot)
#define WEAPON_SLOT_KNIFE		2
#define WEAPON_SLOT_GRENADES	3
#define WEAPON_SLOT_C4			4

#define WEAPON_SLOT_FIRST		0
#define WEAPON_SLOT_LAST		4


// CS Team IDs.
#define TEAM_TERRORIST			2
#define	TEAM_CT					3
#define TEAM_MAXCOUNT			4	// update this if we ever add teams (unlikely)

#define PLAYER_SPEED_FROZEN				1
#define PLAYER_SPEED_SLOWED				80
#define PLAYER_SPEED_RUN				220	 // the unmodified player moving forward speed
#define PLAYER_SPEED_WALK				100
#define PLAYER_SPRINT_COEFFICIENT		2.0f // when sprinting, move at this times the held weapon's max speed.
#define PLAYER_ZOOMED_COEFFICIENT		0.5f // when iron sighted, move at this times the held weapon's max speed.
#define PLAYER_SPEED_SPRINT				320


#define PLAYER_STAMINA_MAX					100.0
#define PLAYER_STAMINA_COST_JUMP			10.0
#define PLAYER_JUMP_RECOVER_TIME			2.0 // seconds
#define PLAYER_STAMINA_COST_FALL			20.0
#define PLAYER_STAMINA_COST_SPRINT			40.0 // per second
#define PLAYER_STAMINA_RECOVER_DUCKING		10.0 // per second
#define PLAYER_STAMINA_RECOVER_NOTMOVING	20.0 // per second
#define PLAYER_STAMINA_RECOVER_RUN			2.0 // per second


#define INITIAL_SPRINT_STAMINA_PENALTY 10
#define LOW_STAMINA_THRESHOLD	35

//--------------
// CSPort Specific damage flags
//--------------
#define DMG_HEADSHOT		(DMG_LASTGENERICFLAG<<1)


// The various states the player can be in during the join game process.
enum CSPlayerState
{
	// Happily running around in the game.
	// You can't move though if CSGameRules()->IsFreezePeriod() returns true.
	// This state can jump to a bunch of other states like STATE_PICKINGCLASS or STATE_DEATH_ANIM.
	STATE_ACTIVE=0,
	
	// This is the state you're in when you first enter the server.
	// It's switching between intro cameras every few seconds, and there's a level info 
	// screen up.
	STATE_WELCOME,			// Show the level intro screen.
	
	// During these states, you can either be a new player waiting to join, or
	// you can be a live player in the game who wants to change teams.
	// Either way, you can't move while choosing team or class (or while any menu is up).
	STATE_PICKINGTEAM,			// Choosing team.
	STATE_PICKINGCLASS,			// Choosing class.
	
	STATE_DEATH_ANIM,			// Playing death anim, waiting for that to finish.
	STATE_DEATH_WAIT_FOR_KEY,	// Done playing death anim. Waiting for keypress to go into observer mode.
	STATE_OBSERVER_MODE,		// Noclipping around, watching players, etc.
	NUM_PLAYER_STATES
};

#define PUSHAWAY_THINK_INTERVAL		(1.0f / 20.0f)


enum
{
	CS_CLASS_NONE=0,

	// Terrorist classes (keep in sync with FIRST_T_CLASS/LAST_T_CLASS).
	CS_CLASS_PHOENIX_CONNNECTION,
	CS_CLASS_L337_KREW,
	CS_CLASS_ARCTIC_AVENGERS,
	CS_CLASS_GUERILLA_WARFARE,

	// CT classes (keep in sync with FIRST_CT_CLASS/LAST_CT_CLASS).
	CS_CLASS_SEAL_TEAM_6,
	CS_CLASS_GSG_9,
	CS_CLASS_SAS,
	CS_CLASS_GIGN,

	CS_NUM_CLASSES
};


// Keep these in sync with CSClasses.
#define FIRST_T_CLASS	CS_CLASS_PHOENIX_CONNNECTION
#define LAST_T_CLASS	CS_CLASS_GUERILLA_WARFARE

#define FIRST_CT_CLASS	CS_CLASS_SEAL_TEAM_6
#define LAST_CT_CLASS	CS_CLASS_GIGN

#define CS_MUZZLEFLASH_NONE -1
#define CS_MUZZLEFLASH_NORM	0
#define CS_MUZZLEFLASH_X	1

class CCSClassInfo
{
public:
	char		*m_pClassName;
};

const CCSClassInfo* GetCSClassInfo( int i );

#define CS_WEAPON_PRIMARY_MODE		0
#define CS_WEAPON_SECONDARY_MODE	1

//CSTODO: generalive persistent_item_system so it works with more games than TF
// TODO: remove all unique calls to TF game, make generic
// Everything below this line
// ITEMTODO: generalize
#define TF_CLASS_UNDEFINED		CS_CLASS_NONE
#define TF_CLASS_COUNT			2
#define TF_FIRST_NORMAL_CLASS	( CS_CLASS_NONE + 1 )

//-----------------------------------------------------------------------------
// Weapon Types
//-----------------------------------------------------------------------------
enum
{
	//CSWEP
	CS_WPN_TYPE_UNKNOWN = 0,
	CS_WPN_TYPE_SMG,
	CS_WPN_TYPE_SHOTGUN,
	CS_WPN_TYPE_MACHINEGUN,
	CS_WPN_TYPE_RIFLE,
	CS_WPN_TYPE_SNIPER_RIFLE,
	CS_WPN_TYPE_PISTOL,
	CS_WPN_TYPE_MELEE,
	CS_WPN_TYPE_GRENADE,
	CS_WPN_TYPE_BOMB,

	CS_WPN_TYPE_COUNT,
};

enum
{
	CS_WEAPON_NONE = 0,
	// Melee
	CS_WEAPON_KNIFE,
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

	// Other
	CS_WEAPON_C4,

	// Equipment
	CS_WEAPON_SHIELDGUN,	// BOTPORT: Is this still needed?

	CS_WEAPON_KEVLAR,
	CS_WEAPON_ASSAULTSUIT,
	CS_WEAPON_NVG,

	CS_WEAPON_SMG, //test weapon

	CS_WEAPON_COUNT
};

enum
{
	CS_PROJECTILE_NONE,
	CS_PROJECTILE_BULLET,
	CS_PROJECTILE_ROCKET,
	CS_PROJECTILE_PIPEBOMB,
	CS_PROJECTILE_PIPEBOMB_REMOTE,
	CS_PROJECTILE_SYRINGE,

	CS_NUM_PROJECTILES
};

extern const char *g_szProjectileNames[];

//--------------
// TF Specific damage flags
//--------------
//#define DMG_UNUSED					(DMG_LASTGENERICFLAG<<2)
// We can't add anymore dmg flags, because we'd be over the 32 bit limit.
// So lets re-use some of the old dmg flags in TF
#define DMG_USE_HITLOCATIONS	(DMG_AIRBOAT)
#define DMG_HALF_FALLOFF		(DMG_RADIATION)
#define DMG_CRITICAL			(DMG_ACID)
#define DMG_RADIUS_MAX			(DMG_ENERGYBEAM)
#define DMG_IGNITE				(DMG_PLASMA)
#define DMG_USEDISTANCEMOD		(DMG_SLOWBURN)		// NEED TO REMOVE CALTROPS
#define DMG_NOCLOSEDISTANCEMOD	(DMG_POISON)
// ITEMTODO: generalize
#define TF_DMG_SENTINEL_VALUE	0xFFFFFFFF

// This can only ever be used on a TakeHealth call, since it re-uses a dmg flag that means something else
#define DMG_IGNORE_MAXHEALTH	(DMG_BULLET)

extern const char *g_szLoadoutStrings[LOADOUT_POSITION_COUNT];
extern const char *g_szWeaponTypeSubstrings[CS_WPN_TYPE_COUNT];

extern int g_aWeaponDamageTypes[];

// Special Damage types
enum
{
	CS_DMG_CUSTOM_NONE = 0,
	CS_DMG_CUSTOM_HEADSHOT,
	CS_DMG_CUSTOM_SUICIDE,
};

//-----------------------------------------------------------------------------
//PREITEMHACK
//-----------------------------------------------------------------------------
// Until we have the steam backend, we just store the player's ability 
// to use the unlockable weapons based on the achievements.
enum unlockablewpns_t
{
	UNLOCKWPN_MEDIC_1,
	UNLOCKWPN_MEDIC_2,
	UNLOCKWPN_MEDIC_3,

	NUM_UNLOCKABLE_WEAPONS,
};

extern const char *g_pszAchievementsForUnlockables[NUM_UNLOCKABLE_WEAPONS];
extern const char *g_pszUnlockableWeaponItemNames[NUM_UNLOCKABLE_WEAPONS];

#endif // CS_SHAREDDEFS_H
