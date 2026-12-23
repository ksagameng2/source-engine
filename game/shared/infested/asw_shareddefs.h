#ifndef ASW_SHAREDDEFS_H
#define ASW_SHAREDDEFS_H
#ifdef _WIN32
#pragma once
#endif

#include "const.h"

#define ASW_MAX_MARINE_LEVEL 100
#define ASW_MAX_CREATURE_LEVEL 100

#define ASW_MIN_TUMBLERS_FAST_HACK 5		// how many tumblers a computer hack must have to qualify for the fast medal and the tracking timer bar
#define ASW_MAX_ENTRIES_PER_TUMBLER 9
#define ASW_MIN_ENTRIES_PER_TUMBLER 5

#define ASW_MINIMAP_WIDTH 140.0f	// this should NOT be wrapped in YRES()
#define ASW_HEALTHBAR_WIDTH 12		// this should be wrapped in YRES()

#define USABLE_VISIBILITY_RANGE 500.0f

#define ASW_MISSION_LOCATION_DIFFICULTY_MAX 5
#define ASW_MISSION_LOCATION_REWARDS_MAX 2

#define ENGINEERING_AURA_RADIUS 160

#define ASW_MAX_PLAYERS 6			// currently limiting the game to 6 players, more than that feels chaotic

#define ASW_MAX_READY_PLAYERS 8		// max number of slots for ready players in the game resource

#define ASW_MAX_MARINE_RESOURCES ASW_MAX_PLAYERS
#define ASW_MAX_OBJECTIVES 25

enum MissionCompleteSequence_t
{
	MISSION_COMPLETE_SEQUENCE_NONE = 0,
	MISSION_COMPLETE_SEQUENCE_COMPLETED,
	MISSION_COMPLETE_SEQUENCE_NEW,
	MISSION_COMPLETE_SEQUENCE_UPDATE,

	MISSION_COMPLETE_SEQUENCE_TOTAL
};

#define ASW_PLAYER_MAX_USE_ENTS 3

#define ASW_PLAYER_VIEW_OFFSET	Vector( 0, 0, 53.5 )
#define ASW_MARINE_GUN_OFFSET_X		25.0f
#define ASW_MARINE_GUN_OFFSET_Y		4.0f
#define ASW_MARINE_GUN_OFFSET_Z		55.0f

#define PUSHAWAY_THINK_INTERVAL		(1.0f / 20.0f)

// Re-use the vehicle crosshair hidehud bit for our remote turrets
#define HIDEHUD_REMOTE_TURRET		( HIDEHUD_VEHICLE_CROSSHAIR )	// player is using a remote turret

// Re-use base damage bits
#define DMG_INFEST					(DMG_AIRBOAT)		// damage from parasite infestation
#define DMG_BLURPOISON				(DMG_POISON)		// damage from buzzers, blurs the player's view

#define DMG_GIB_CORPSE				( DMG_CRUSH | DMG_FALL | DMG_BLAST | DMG_SONIC | DMG_CLUB | DMG_INFEST )

// hack options
enum
{
	ASW_HACK_OPTION_ICON_0 = 0,
	ASW_HACK_OPTION_ICON_1,		// computers can display up to 6 customised icons
	ASW_HACK_OPTION_ICON_2,
	ASW_HACK_OPTION_ICON_3,
	ASW_HACK_OPTION_ICON_4,
	ASW_HACK_OPTION_ICON_5,
	ASW_HACK_OPTION_ICON_6,
	ASW_HACK_OPTION_OVERRIDE		// special option to launch the override hacking puzzle
};

// # of equip and inventory slots
#define ASW_EQUIPPED_SLOTS 2
#define ASW_EQUIPPED_SLOTS_PER_ROW 2
#define ASW_BELT_SLOTS 4
#define ASW_BELT_SLOTS_PER_ROW 4
#define ASW_ABILITY_SLOTS 5

// maximum number of entity key/values that will be networked when editing entities
#define ASW_MAX_EDIT_PROPERTIES 32
#define ASW_MAX_EDIT_PROPERTY_LENGTH 255

// attributes
#define ASW_MAX_ATTRIBUTES_ON_ITEM 10

// equip
inline int GetStartInventoryEquipSlot( void );
inline int GetEndInventoryEquipSlot( void );
inline int GetInventoryEquipSlots( void );

// belt
inline int GetStartInventoryBeltSlot( void );
inline int GetEndInventoryBeltSlot( void );
inline int GetInventoryBeltSlots( void );

// suit upgrades
inline int GetStartInventorySuitUpgradeSlot( void );
inline int GetEndInventorySuitUpgradeSlot( void );
inline int GetInventorySuitUpgradeSlots( void );

// abilities upgrades (non-persistent)
inline int GetStartAbilitySlot( void );
inline int GetEndAbilitySlot( void );
inline int GetAbilitySlots( void );

enum SuitSlotOffset_t
{
	SLOT_OFFSET_HELMET = 0,
	SLOT_OFFSET_ACCESSORY = 1,
	SLOT_OFFSET_BACK,
	SLOT_OFFSET_SHOULDERS,
	SLOT_OFFSET_ARMS,
	SLOT_OFFSET_TORSO,
	SLOT_OFFSET_LEGS,
	SLOT_OFFSET_FEET,

	ASW_SUIT_UPGRADE_SLOTS,
};

SuitSlotOffset_t GetSuitSlotOffset( const char *szItemType );
const char *GetItemTypeForSuitSlot( SuitSlotOffset_t slot );

// inventory slots for default suit pieces.  These are always given to the marine and are only drawn if he has no upgrade equipped in that location.
inline int GetLevelZeroHelmetSlot( void );
inline int GetLevelZeroLegsSlot( void );
inline int GetLevelZeroShouldersSlot( void );

// how many slots are in the ammo bag
#define ASW_AMMO_BAG_SLOTS 7

#define ASW_MAX_MELEE_ATTACKS 64
#define ASW_MAX_PREDICTED_MELEE_EVENTS 16

#define MELEE_BUTTON IN_USE

enum ASW_Melee_Movement_t
{
	MELEE_MOVEMENT_ANIMATION_ONLY,
	MELEE_MOVEMENT_FALLING_ONLY,
	MELEE_MOVEMENT_FULL,
};

// use icon priorities
#define ASW_USE_PRIORITY_PICKUP 5
#define ASW_USE_PRIORITY_USE_AREA 4

#define ASW_MARINE_USE_RADIUS 100.0f

#define ASW_MAX_STORED_CRITS 5
enum {
	ASW_ATT_DMG_NONE = 0,
	ASW_ATT_DMG_CRIT,
	ASW_ATT_DMG_FIRE,
	ASW_ATT_DMG_EXPLODE,
	ASW_ATT_DMG_CHEM,
	ASW_ATT_DMG_ELECTRIC,
	ASW_ATT_DMG_FREEZE,
	ASW_ATT_DMG_MAX
};

#define ASW_MARINE_HEALPERTICK_MAX 4
#define ASW_MARINE_HEALTICK_RATE 0.33f

#define ASW_SUITPOWER_RECHARGE_DELAY 30.0f

#define ASW_FLARE_AUTOAIM_DOT 0.4f

// movement uses this axis to decide where the marine should go from his forward/sidemove
#define ASW_MOVEMENT_AXIS QAngle(0,90,0)

#define ASW_SCANNER_MAX_BLIPS 32

// asw light indices
enum
{
	//LIGHT_INDEX_TE_DYNAMIC = 0x10000000,
	//LIGHT_INDEX_PLAYER_BRIGHT = 0x20000000,
	//LIGHT_INDEX_MUZZLEFLASH = 0x40000000,
	ASW_LIGHT_INDEX_FLASHLIGHT = 0x60000000,
	ASW_LIGHT_INDEX_FIRES = 0x64000000,
};

#define	SWARM_DRONE_MODEL	"models/aliens/drone/drone.mdl"
#define	SWARM_DRONE_MODEL_OLD	"models/swarm/drone/Drone.mdl"
#define	SWARM_SHIELDBUG_MODEL	"models/swarm/Shieldbug/Shieldbug.mdl"

#define ASW_BLIP_SPEECH_INTERVAL 10.0f

// asw profiling
#define VPROF_BUDGETGROUP_ASW_CLIENT			_T("Swarm Client")

// how many marine profiles there are (used by the campaign save system)
// SKILL_TODO: remove this and whatever's using it.
#define ASW_NUM_MARINE_PROFILES 9

// !!NOTE!! - these numbers are hardcoded into engine's Host_cmd.cpp too :(
#define ASW_MAX_PLAYERS_PER_SAVE 10
#define ASW_MAX_MISSIONS_PER_CAMPAIGN 32
#define ASW_CURRENT_SAVE_VERSION 1

// must follow from last HUD_ entry in shareddefs.h
#define ASW_HUD_PRINTTALKANDCONSOLE 5

enum ASW_Orders
{
	ASW_ORDER_HOLD_POSITION,
	ASW_ORDER_FOLLOW,
	ASW_ORDER_MOVE_TO,
};

// Money
enum MoneyPurchase_t
{
	MONEY_PURCHASE_ARMOR,
	MONEY_PURCHASE_WEAPON,
	MONEY_PURCHASE_AMMO,

	MONEY_PURCHASE_TOTAL
};

// impulse commands used to send hack tumbler commands
#define ASW_IMPULSE_REVERSE_TUMBLER_1 150
#define ASW_IMPULSE_REVERSE_TUMBLER_2 151
#define ASW_IMPULSE_REVERSE_TUMBLER_3 152
#define ASW_IMPULSE_REVERSE_TUMBLER_4 153
#define ASW_IMPULSE_REVERSE_TUMBLER_5 154
#define ASW_IMPULSE_REVERSE_TUMBLER_6 155
#define ASW_IMPULSE_REVERSE_TUMBLER_7 156
#define ASW_IMPULSE_REVERSE_TUMBLER_8 157

// max number of tumblers in the computer hack
#define ASW_HACK_COMPUTER_MAX_TUMBLERS 8

// egg gib flags
#define EGG_FLAG_TOP			0x0001
#define EGG_FLAG_MIDDLE			0x0002
#define EGG_FLAG_BOTTOM			0x0004

// DamageCustom flags for CTakeDamageInfo
#define DAMAGE_FLAG_WEAKSPOT			0x0001
#define DAMAGE_FLAG_CRITICAL			0x0002

// door healths and break fractions
#define ASW_DOOR_REINFORCED_HEALTH 1440
#define ASW_DOOR_NORMAL_HEALTH 1080
#define ASW_DOOR_PARTIAL_DENT_HEALTH 0.66f
#define ASW_DOOR_COMPLETE_DENT_HEALTH 0.33f

enum {
	ASW_VOTE_NONE = 0,
	ASW_VOTE_SINGLE_MISSION,
};

#define ASW_GIBFLAG_ON_FIRE 0x001

#define ASW_NUM_FIRE_EMITTERS 4

enum
{
	HL2COLLISION_GROUP_HOUNDEYE = LAST_SHARED_COLLISION_GROUP,
	HL2COLLISION_GROUP_HEADCRAB,
	HL2COLLISION_GROUP_ANTLION,

	// HOUNDEYE = grubs
	ASW_COLLISION_GROUP_MARINE_POSITION_PREDICTION,	// asw
	ASW_COLLISION_GROUP_SHOTGUN_PELLET,				// asw	
	ASW_COLLISION_GROUP_EGG,						// asw (alien eggs)	
	ASW_COLLISION_GROUP_BIG_ALIEN,					// asw (shieldbug, queen)
	ASW_COLLISION_GROUP_BUZZER,
	ASW_COLLISION_GROUP_BODY_SNATCHER,				// asw (shieldbug, queen)
	ASW_COLLISION_GROUP_GRENADES,					// doesn't collide with marines
	ASW_COLLISION_GROUP_NPC_GRENADES,				// doesn't collide with npcs
	ASW_COLLISION_GROUP_BLOB_TINY,
	ASW_COLLISION_GROUP_ALIEN_MISSILE,				// collides with non-alien NPCs
	ASW_COLLISION_GROUP_PLAYER_MISSILE,				// collides with aliens, not players

	ASW_COLLISION_GROUP_BLOCK_ALIENS,				// asw
	ASW_COLLISION_GROUP_IGNORE_NPCS,				// asw (fire walls spreading, collides with everything but aliens, marines) NOTE: Has to be after any NPC collision groups	
	ASW_COLLISION_GROUP_PASSABLE,					// asw (stuff you can walk through) NOTE: Has to be LAST!	

	HL2COLLISION_GROUP_COMBINE_BALL_NPC,
};


#define	ASW_MOVEMENT_WALK_SPEED 150
#define	ASW_MOVEMENT_NORM_SPEED 190

#define HL2COLLISION_GROUP_FIRST_NPC HL2COLLISION_GROUP_HOUNDEYE
#define HL2COLLISION_GROUP_LAST_NPC HL2COLLISION_GROUP_ANTLION

bool IsAlienCollisionGroup(	int iCollisionGroup );
bool IsAlienClass( Class_T npc_class );

#ifdef GAME_DLL

// interface for entities that want to be notified when difficulty level changes
class IDifficultyListener
{
public:
	virtual void OnDifficultyChanged( int iDifficulty ) = 0;

	// These automatically call Register/UnregisterDifficultyListener
	IDifficultyListener();
	virtual ~IDifficultyListener();
};

// interface for entities that want to be notified when the number of alive marines changes
class INumAliveMarinesListener
{
public:
	virtual void OnNumAliveMarinesChanged( int nNumAliveMarines ) = 0;

	// These automatically call Register/Unregister
	INumAliveMarinesListener();
	virtual ~INumAliveMarinesListener();
};

#else

// interface for entities that want to show health bars
DECLARE_AUTO_LIST( IHealthTrackedAutoList );

abstract_class IHealthTracked : public IHealthTrackedAutoList
{
public:
	IHealthTracked( bool bAutoAdd = true ) : IHealthTrackedAutoList( bAutoAdd ) {}
	virtual void PaintHealthBar( class CASWHud3DMarineNames *pSurface ) = 0;
};

#endif

//ASWTODO: generalive persistent_item_system so it works with more games than TF
// TODO: remove all unique calls to TF game, make generic
// Everything below this line
// ITEMTODO: generalize
#define TF_CLASS_UNDEFINED		0
#define TF_CLASS_COUNT			4
#define TF_FIRST_NORMAL_CLASS	1

//-----------------------------------------------------------------------------
//PREITEMHACK
//-----------------------------------------------------------------------------
// Until we have the steam backend, we just store the player's ability 
// to use the unlockable weapons based on the achievements.
enum unlockablewpns_t
{
	UNLOCKWPN_DUMMY,
	NUM_UNLOCKABLE_WEAPONS,
};

extern const char *g_pszAchievementsForUnlockables[NUM_UNLOCKABLE_WEAPONS];
extern const char *g_pszUnlockableWeaponItemNames[NUM_UNLOCKABLE_WEAPONS];

extern bool ClassHasUnlockableWeapons( int iClass );

//-----------------------------------------------------------------------------
// Alien projectiles
//-----------------------------------------------------------------------------

class CASW_AlienShot
{
public:
	CASW_AlienShot()
	{
		m_flSize = 0.0f;
		m_flDamage_direct = 0.0f;
		m_flDamage_splash = 0.0f;
		m_flSeek_strength = 0.0f;
		m_flGravity = 0.0f;
		m_flFuse = 0.0f;
		m_flBounce = 0.0f;
		m_bShootable = false;
	}

public:
	CUtlString	m_strName;
	float		m_flSize;
	float		m_flDamage_direct;
	float		m_flDamage_splash;		//FIXME: not implemented yet
	float		m_flSeek_strength;		//FIXME: not implemented yet
	float		m_flGravity;
	float		m_flFuse;
	float		m_flBounce;
	bool		m_bShootable;
	CUtlString	m_strModel;
	CUtlString	m_strSound_spawn;
	CUtlString	m_strSound_hitNPC;
	CUtlString	m_strSound_hitWorld;
	CUtlString	m_strParticles_trail;
	CUtlString	m_strParticles_hit;
};

class CASW_AlienVolleyRound
{
public:
	CASW_AlienVolleyRound()
	{
		m_flTime = 0.0f;
		m_flStartAngle = 0.0f;
		m_flEndAngle = 0.0f;
		m_nNumShots = 0;
		m_flShotDelay = 0.0f;
		m_flSpeed = 0.0f;
		m_flHorizontalOffset = 0.0f;
	}

public:
	float		m_flTime;
	int			m_nShot_type;
	float		m_flStartAngle;
	float		m_flEndAngle;
	int			m_nNumShots;
	float		m_flShotDelay;
	float		m_flSpeed;
	float		m_flHorizontalOffset;
};

class CASW_AlienVolley
{
public:
	CUtlString	m_strName;
	CUtlVector<CASW_AlienVolleyRound>	m_rounds;
};

//-----------------------------------------------------------------------------
// Weapon Types
//-----------------------------------------------------------------------------
enum
{
	ASW_WPN_TYPE_PRIMARY = 0,
	ASW_WPN_TYPE_EXTRA,

	ASW_WPN_TYPE_COUNT,
};

extern const char *g_szLoadoutStrings[LOADOUT_POSITION_COUNT];
extern const char *g_szWeaponTypeSubstrings[ASW_WPN_TYPE_COUNT];

enum ASW_Marine_Class
{
	MARINE_CLASS_UNDEFINED = -1,
	MARINE_CLASS_NCO = 0,
	MARINE_CLASS_SPECIAL_WEAPONS,
	MARINE_CLASS_MEDIC,
	MARINE_CLASS_TECH,

	NUM_MARINE_CLASSES
};

enum ASW_Jump_Jet_t
{
	JJ_NONE = 0,
	JJ_CHARGE = 1,
	JJ_JUMP_JETS = 2,
	JJ_BLINK = 3,
	JJ_HOVER,
	JJ_POUNCE,
};

enum ENPCQuality_t
{
	NPC_QUALITY_NONE  = -1,
	NPC_QUALITY_ANY   = 0,
	NPC_QUALITY_NORMAL = 1,
	NPC_QUALITY_CHAMPION,
	NPC_QUALITY_ELITE,
	NPC_QUALITY_UNIQUE,
};
ENPCQuality_t NPCQualityFromString( const char *szQuality );

const char* GetMarineClassString( ASW_Marine_Class marineClass );

#define ASW_MONEY_WAGER_MIN 600

enum ASW_Drop_Source_t
{
	ASW_DS_NONE,
	ASW_DS_START_EQUIPMENT,
	ASW_DS_CRATE,
	ASW_DS_ALIEN,
	ASW_DS_GAMBLING,
	ASW_DS_STORE,
	ASW_DS_CRATE_MULTI,
	ASW_DS_CRATE_TEAM,
	ASW_DS_EGG,
};

extern void CalculateRandomItemChances( int iWager, float &flAmmoChance, float &flWeaponChance, float &flArmorChance );

// Motives.
enum ASWMotive_t
{			
	ASW_MOTIVE_NONE = 0,
	ASW_MOTIVE_HIBERNATE,
	ASW_MOTIVE_SPREAD_HIBERNATE,
	ASW_MOTIVE_MOVE_TO,
	ASW_MOTIVE_MOVE_TO_IGNORE_MARINES,
	ASW_MOTIVE_MOVE_TO_NEAREST_MARINE,
};

struct SpawnerParams_t
{
	string_t iszPopulationGroup;
	int nMaxLiveAliens;
	int nNumAliens;
	int nGroupSpawnCount;
	bool bInfiniteAliens;
	float flSpawnInterval;
	float flSpawnIntervalJitter;
	float flNearDistance;
	float flProtectDistance;
	int nAlienClassNum;
	ASWMotive_t nMotive;	
	string_t iszAlienOrderTargetName;
	string_t iszAlienName;
	bool bLongRangeNPC;
	ENPCQuality_t nAlienQuality;
	string_t iszSpawnGroup;
};

#define DEFINE_SPAWNER_KEYFIELD( _spawnerParams ) \
	DEFINE_KEYFIELD( _spawnerParams.iszPopulationGroup,			FIELD_STRING,	"PopulationGroup" ),		\
	DEFINE_KEYFIELD( _spawnerParams.nMaxLiveAliens,				FIELD_INTEGER,	"MaxLiveAliens" ),			\
	DEFINE_KEYFIELD( _spawnerParams.nNumAliens,					FIELD_INTEGER,	"NumAliens" ),				\
	DEFINE_KEYFIELD( _spawnerParams.nGroupSpawnCount,			FIELD_INTEGER,	"GroupSpawnCount" ),		\
	DEFINE_KEYFIELD( _spawnerParams.bInfiniteAliens,			FIELD_BOOLEAN,	"InfiniteAliens" ),			\
	DEFINE_KEYFIELD( _spawnerParams.flSpawnInterval,			FIELD_FLOAT,	"SpawnInterval" ),			\
	DEFINE_KEYFIELD( _spawnerParams.flSpawnIntervalJitter,		FIELD_FLOAT,	"SpawnIntervalJitter" ),	\
	DEFINE_KEYFIELD( _spawnerParams.flNearDistance,				FIELD_FLOAT,	"NearDistance" ),			\
	DEFINE_KEYFIELD( _spawnerParams.flProtectDistance,			FIELD_FLOAT,	"ProtectDistance" ),		\
	DEFINE_KEYFIELD( _spawnerParams.nAlienClassNum,				FIELD_INTEGER,	"AlienClass" ),				\
	DEFINE_KEYFIELD( _spawnerParams.nMotive,					FIELD_INTEGER,	"AlienOrders" ),			\
	DEFINE_KEYFIELD( _spawnerParams.iszAlienOrderTargetName,	FIELD_STRING,	"AlienOrderTargetName" ),	\
	DEFINE_KEYFIELD( _spawnerParams.iszAlienName,				FIELD_STRING,	"AlienNameTag" ),			\
	DEFINE_KEYFIELD( _spawnerParams.bLongRangeNPC,				FIELD_BOOLEAN,  "LongRange" ),				\
	DEFINE_KEYFIELD( _spawnerParams.nAlienQuality,				FIELD_INTEGER,  "AlienQuality" ),			\
	DEFINE_KEYFIELD( _spawnerParams.iszSpawnGroup,				FIELD_STRING,	"SpawnGroup" )

string_t GetAlienClassName( int nAlientClassNum );


// For CLASSIFY
enum
{
	// Alien Swarm AI
	// Be sure to add appropriate checks in IsAlienClass() in asw_shareddefs.cpp
	//		and s_alienClasses in asw_gamerules.cpp

	//   CLASS_BLOB     = tiny blob

	CLASS_ASW_DRONE = LAST_SHARED_ENTITY_CLASS,
	CLASS_ASW_SHIELDBUG,
	CLASS_ASW_PARASITE,
	CLASS_ASW_UNKNOWN,
	CLASS_ASW_HARVESTER,
	CLASS_ASW_GRUB,
	CLASS_ASW_ZOMBIE,
	CLASS_ASW_HYDRA,
	CLASS_ASW_BLOB,
	CLASS_ASW_SENTRY_GUN,
	CLASS_ASW_BUTTON_PANEL,
	CLASS_ASW_DOOR,
	CLASS_ASW_MARINE,
	CLASS_ASW_COLONIST,
	CLASS_ASW_TECH_FLYING_PET,
	CLASS_ASW_HOUNDEYE,
	CLASS_ASW_BOOMER,
	CLASS_ASW_BOOMERMINI,
	CLASS_ASW_MEATBUG,
	CLASS_ASW_QUEEN,

	CLASS_ASW_SHAMAN,
	CLASS_ASW_EGG,
	CLASS_ASW_RUNNER,
	CLASS_ASW_MORTAR_BUG,
	CLASS_ASW_RANGER,
	CLASS_ASW_FLOCK,
	CLASS_ASW_SPAWNER,
	CLASS_ASW_ANTLION,
	CLASS_ASW_HEADCRAB,
	CLASS_ASW_ANTLION_GUARD,
	CLASS_ASW_COMBINE,

	CLASS_ASW_FRIENDLY_ALIEN,

	LAST_ASW_ENTITY_CLASS,
};

enum TargetSlot_t
{
	TARGET_SLOT_NONE = -1,
	TARGET_SLOT_MELEE = 0,
	TARGET_SLOT_RANGED,

	NUM_TARGET_SLOT_TYPES,
};
const char* TargetSlotString( TargetSlot_t nTargetSlotType );

// max number of enemies of a particular TargetSlot_t that can be targeting a marine at once
#define MAX_TARGET_SLOTS	5

enum CASW_Flock_Leader_State
{
	ASW_FL_CHASING = 0,
	ASW_FL_CHARGING,
	ASW_FL_FLEEING,

	NUM_FLOCK_LEADER_STATES,
};

#pragma region(Inline Functions)
extern ConVar asw_use_item_identification;

// equip
inline int GetStartInventoryEquipSlot() { return 0; }

inline int GetEndInventoryEquipSlot() 
{ 
	return GetInventoryEquipSlots() - 1; 
}

inline int GetInventoryEquipSlots() 
{ 
	//if ( asw_use_item_identification.GetBool() )
	//	return ASW_EQUIPPED_SLOTS + 1; 

	return ASW_EQUIPPED_SLOTS; 
}

// belt
inline int GetStartInventoryBeltSlot() 
{ 
	return GetInventoryEquipSlots(); 
}

inline int GetEndInventoryBeltSlot() 
{ 
	return GetInventoryEquipSlots() + GetInventoryBeltSlots()  - 1; 
}

inline int GetInventoryBeltSlots() 
{ 
	if ( asw_use_item_identification.GetBool() )
		return ASW_BELT_SLOTS + 2; 

	return ASW_BELT_SLOTS; 
}

// suit upgrades
inline int GetStartInventorySuitUpgradeSlot() 
{ 
	return GetInventoryEquipSlots() + GetInventoryBeltSlots(); 
}

inline int GetEndInventorySuitUpgradeSlot() 
{ 
	return GetInventoryEquipSlots() + GetInventoryBeltSlots() + GetInventorySuitUpgradeSlots() - 1; 
}

inline int GetInventorySuitUpgradeSlots() 
{ 
	return ASW_SUIT_UPGRADE_SLOTS; 
}

// level zero helmets, these go after the suit upgrades

inline int GetLevelZeroHelmetSlot( void )
{
	return GetInventoryEquipSlots() + GetInventoryBeltSlots() + GetInventorySuitUpgradeSlots();
}

inline int GetLevelZeroLegsSlot( void )
{
	return GetInventoryEquipSlots() + GetInventoryBeltSlots() + GetInventorySuitUpgradeSlots() + 1;
}

inline int GetLevelZeroShouldersSlot( void )
{
	return GetInventoryEquipSlots() + GetInventoryBeltSlots() + GetInventorySuitUpgradeSlots() + 2;
}

// ability slots, these go at the end of the inventory
inline int GetStartAbilitySlot( void )
{
	return MAX_WEAPONS - GetAbilitySlots();
}

inline int GetEndAbilitySlot( void )
{
	return MAX_WEAPONS - 1;
}

inline int GetAbilitySlots( void )
{
	return ASW_ABILITY_SLOTS;
}
#pragma endregion

#endif // ASW_SHAREDDEFS_H
