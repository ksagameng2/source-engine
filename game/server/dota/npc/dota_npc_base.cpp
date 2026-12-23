#include "cbase.h"
#include "dota_npc_base.h"
#include "ai_senses.h"
#include "ai_pathfinder.h"
#include "ai_route.h"
#include "vscript_server.h"
#include "eventqueue.h"
#include "dota_projectile_follow.h"
#include "filesystem.h"
#include "dota_utils.h"
#include "ai_memory.h"
#include "coordsize.h"
#include "dota_team.h"
#include "point_template.h"
#include "dota_player.h"
#include "dota_base_ability.h"
#include "ai_tacticalservices.h"
#include "dota_npc_pathfinder.h"
#include "dota_npc_hero.h"
#include "dota_modifier_manager.h"
#include "dota_binary_object_system.h"
#include "dota_tree.h"
#include "ai_moveprobe.h"
#include "dota_fog_of_war.h"
#include "dota_item.h"
#include "dota_gridnav.h"
#include "dota_npc_shop.h"
#include "dota_gamerules.h"

#include "bot/behavior/dota_behavior_global.h"

#define DOTA_NPC_POSITION_UPDATE_TIME 1.0f
#define DOTA_NPC_POSITION_UPDATE_DISTANCE 50 * 50

#define DOTA_NPC_REGENERATION_THINK_TIME 1.0f
#define DOTA_NPC_STATS_REGEN_THINK_CONTEXT "DOTA_NPC_STATS_REGEN_THINK_CONTEXT"

#define DOTA_NPC_THINK_TIME 0.1f
#define DOTA_NPC_THINK_CONTEXT "DOTA_NPC_THINK_CONTEXT"

void PrecacheParticleFileAndSystems( const char *pParticleSystemFile );
void PrecacheGameSoundsFile( const char *pSoundFile );

float g_flDOTAHullSizes[] = 
{ 
	8, //DOTA_HULL_SIZE_SMALL
	16, //DOTA_HULL_SIZE_REGULAR
	24  //DOTA_HULL_SIZE_HERO
};

ConVar dota_unit_debug_attack_range( "dota_unit_debug_attack_range", "0", FCVAR_CHEAT, "Shows the attack range for selected units (Red circle)" );
ConVar dota_unit_debug_acquisition_range( "dota_unit_debug_acquisition_range", "0", FCVAR_CHEAT, "Shows the acquisition range for selected units (Green circle)" );
ConVar dota_unit_debug_attack( "dota_unit_debug_attack", "0", FCVAR_CHEAT );
ConVar dota_unit_debug_vision_range( "dota_unit_debug_vision_range", "0", FCVAR_CHEAT, "Shows the vision range for selected units (Teal circle)" );

CDOTA_UnitCombatClass g_DOTAUnitCombatClasses[DOTA_NPC_COMBAT_CLASS_LAST][DOTA_NPC_COMBAT_CLASS_LAST];

void ResetCombatTypeProficiency( void )
{
	memset( g_DOTAUnitCombatClasses, 0, sizeof( g_DOTAUnitCombatClasses ) );
}

void DefineCombatTypeProficiency( int iUnit1, int iUnit2, float flDamageMod )
{
	g_DOTAUnitCombatClasses[iUnit1][iUnit2].m_flDamageModifier = flDamageMod / 100.0f;
}	

float GetUnitCombatProficiency( int iAttacker, int iVictim )
{
	return g_DOTAUnitCombatClasses[iAttacker][iVictim].m_flDamageModifier;
}


LINK_ENTITY_TO_CLASS( npc_dota_base, CDOTA_BaseNPC );

BEGIN_ENT_SCRIPTDESC( CDOTA_BaseNPC, CBaseAnimating, "npc_dota_base" )
	/*DEFINE_SCRIPTFUNC( ApplyDamage, "" )
	DEFINE_SCRIPTFUNC( ApplyDamageInflictor, "" )
	DEFINE_SCRIPTFUNC( GetMana, "" )
	DEFINE_SCRIPTFUNC( GetMaxMana, "" )
	DEFINE_SCRIPTFUNC( ReduceMana, "" )
	DEFINE_SCRIPTFUNC( IncreaseMana, "" )
	DEFINE_SCRIPTFUNC( IsRangedAttacker, "" )
	DEFINE_SCRIPTFUNC( IsHero, "" )
	DEFINE_SCRIPTFUNC( GetTeamNumber, "" )
	DEFINE_SCRIPTFUNC( SetMana, "" )
	DEFINE_SCRIPTFUNC( SetHealth, "" )
	DEFINE_SCRIPTFUNC( GetHealth, "" )
	DEFINE_SCRIPTFUNC( GetMaxHealth, "" )
	DEFINE_SCRIPTFUNC( Heal, "" )
	DEFINE_SCRIPTFUNC( ModifyMagicalArmorValue, "" )
	DEFINE_SCRIPTFUNC( ForceKill, "" )
	DEFINE_SCRIPTFUNC( GetBaseDamageMin, "" )
	DEFINE_SCRIPTFUNC( GetBaseDamageMax, "" )
	DEFINE_SCRIPTFUNC( IsInvisible, "" )
	DEFINE_SCRIPTFUNC( IsInvulnerable, "" )
	DEFINE_SCRIPTFUNC( IsMagicImmune, "" )
	DEFINE_SCRIPTFUNC( HasItemInInventory, "" )
	DEFINE_SCRIPTFUNC( SetDayTimeVisionRange, "" );
	DEFINE_SCRIPTFUNC_NAMED( BoundingRadius2D, "BoundingRadius2D", "Gets the 2D bounding radius of the NPC" )
	DEFINE_SCRIPTFUNC_NAMED( GetScriptModifierManager, "ModifierManager", "Applies a modifier to this NPC" )
	DEFINE_SCRIPTFUNC_NAMED( GetScriptEnemy, "GetEnemyEntity", "Gets the current enemy for this NPC" )
	DEFINE_SCRIPTFUNC_NAMED( SetScriptEnemy, "SetEnemyEntity", "Sets the current enemy for this NPC" )
	DEFINE_SCRIPTFUNC_NAMED( AddNewModifier, "ApplyModifier", "Creates a new modifier" )
	DEFINE_SCRIPTFUNC_NAMED( RemoveModifierByName, "RemoveModifier", "Removed a modifier by name" )
	DEFINE_SCRIPTFUNC( FindModifierByName, "Find a particular modifier using its name" )
	DEFINE_SCRIPTFUNC_NAMED( ScriptSetModel, "SetModelAndAnimation", "Sets the model and animation" )
	DEFINE_SCRIPTFUNC_NAMED( ScriptSetAnimation, "SetAnimation", "Sets the model and animation" )
	DEFINE_SCRIPTFUNC_NAMED( ScriptCreateRagdollProp, "CreateRagdollProp", "Create Ragdoll prop" );
	DEFINE_SCRIPTFUNC_NAMED( ScriptCreateRagdollPropAttached, "CreateRagdollPropAttached", "Create Ragdoll prop with attachment info" );
	DEFINE_SCRIPTFUNC_NAMED( ScriptSetHidden, "SetHidden", "Sets whether a unit is EF_NODRAW or not" );
	DEFINE_SCRIPTFUNC_NAMED( ScriptAddGesture, "AddGesture", "Adds a gesture");
	DEFINE_SCRIPTFUNC_NAMED( ScriptAddGestureWeighted, "AddGestureWeighted", "Adds a gesture");
	DEFINE_SCRIPTFUNC_NAMED( ScriptAddGestureByName, "AddGestureByName", "Adds a gesture");
	DEFINE_SCRIPTFUNC_NAMED( ScriptRemoveGesture, "RemoveGesture", "Removes a gesture");

	DEFINE_SCRIPTFUNC( MakeVisibleToEnemyTeam, "" );*/
END_SCRIPTDESC()

BEGIN_DATADESC( CDOTA_BaseNPC )
	// General.
	DEFINE_KEYFIELD_NOT_SAVED( m_iszSoundSet,					FIELD_STRING,	"SoundSet" ),
	// Abilities.
	DEFINE_KEYFIELD_NOT_SAVED( m_iszAbilityList[0],				FIELD_STRING,	"Ability1" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszAbilityList[1],				FIELD_STRING,	"Ability2" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszAbilityList[2],				FIELD_STRING,	"Ability3" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszAbilityList[3],				FIELD_STRING,	"Ability4" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszAbilityList[4],				FIELD_STRING,	"Ability5" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszAbilityList[5],				FIELD_STRING,	"Ability6" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszAbilityList[6],				FIELD_STRING,	"Ability7" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszAbilityList[7],				FIELD_STRING,	"Ability8" ),
	// Armor.
	DEFINE_KEYFIELD_NOT_SAVED( m_flPhysicalArmorValue,			FIELD_FLOAT,	"ArmorPhysical" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flMagicalArmorValue,			FIELD_FLOAT,	"ArmorMagical" ),
	// Attack.
	DEFINE_KEYFIELD_NOT_SAVED( m_iAttackCapabilities,			FIELD_INTEGER,	"AttackCapabilities" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iBaseDamageMin,				FIELD_INTEGER,	"AttackDamageMin" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iBaseDamageMax,				FIELD_INTEGER,	"AttackDamageMax" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iAttackDamageType,				FIELD_INTEGER,	"AttackDamageType" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flBaseAttackTime,				FIELD_FLOAT,	"AttackRate" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flAttackAnimationPoint,		FIELD_FLOAT,	"AttackAnimationPoint" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iAcquisitionRange,				FIELD_INTEGER,	"AttackAcquisitionRange" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iAttackRange,					FIELD_INTEGER,	"AttackRange" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszAutoAttackRangedParticle,	FIELD_STRING,	"ProjectileModel" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iProjectileMoveSpeed,			FIELD_INTEGER,	"ProjectileSpeed" ),
	// Bounty.
	DEFINE_KEYFIELD_NOT_SAVED( m_iXPBounty,						FIELD_INTEGER,	"BountyXP" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iGoldBountyMin,				FIELD_INTEGER,	"BountyGoldMin" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iGoldBountyMax,				FIELD_INTEGER,	"BountyGoldMax" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iGoldBountyMidasMin,			FIELD_INTEGER,	"BountyGoldMidasMin" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iGoldBountyMidasMax,			FIELD_INTEGER,	"BountyGoldMidasMax" ),
	// Bounds.
	DEFINE_KEYFIELD_NOT_SAVED( m_iHullSize,						FIELD_INTEGER,	"BoundsHullName" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_vClickMins,					FIELD_VECTOR,	"BoundsMin" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_vClickMaxs,					FIELD_VECTOR,	"BoundsMax" ),
	// Movement.
	DEFINE_KEYFIELD_NOT_SAVED( m_iMoveCapabilities,				FIELD_INTEGER,	"MovementCapabilities" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iMoveSpeed,					FIELD_INTEGER,	"MovementSpeed" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flTurnRate,					FIELD_FLOAT,	"MovementTurnRate" ),
	// Status.
	DEFINE_KEYFIELD_NOT_SAVED( m_iStartingMaxHealth,            FIELD_INTEGER,	"StatusHealth" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flHealthRegen,					FIELD_FLOAT,	"StatusHealthRegen" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iStartingMaxMana,				FIELD_INTEGER,	"StatusMana" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flManaRegen,					FIELD_FLOAT,	"StatusManaRegen" ),
	// Team.
	DEFINE_KEYFIELD_NOT_SAVED( m_iTeamName,						FIELD_INTEGER,	"TeamName" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iCombatClass,					FIELD_INTEGER,	"TeamCombatClass" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iUnitRelationshipClass,		FIELD_INTEGER,	"TeamRelationshipClass" ),
	// Vision.
	DEFINE_KEYFIELD_NOT_SAVED( m_iDayTimeVisionRange,			FIELD_INTEGER,	"VisionDaytimeRange" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iNightTimeVisionRange,			FIELD_INTEGER,	"VisionNighttimeRange" ),

	DEFINE_KEYFIELD_NOT_SAVED( m_iszParticleFile,				FIELD_STRING,	"ParticleFile" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszGameSoundsFile,				FIELD_STRING,	"GameSoundsFile" ),
END_DATADESC()

BEGIN_NETWORK_TABLE( CDOTA_BaseNPC, DT_DOTA_BaseNPC )
	SendPropInt( SENDINFO( m_iIsControllableByPlayer ), -1, SPROP_UNSIGNED ),	
	SendPropBool( SENDINFO( m_bIsHero ) ),
	SendPropBool( SENDINFO( m_bIsPhantom ) ),
	//SendPropInt		(SENDINFO(m_iHealth), 16, SPROP_CHANGES_OFTEN ),	
	SendPropFloat( SENDINFO(m_flHealthThinkRegen), -1, SPROP_NOSCALE),
	SendPropInt	(SENDINFO(m_iMaxHealth), 16, SPROP_UNSIGNED ),	
	SendPropInt	( SENDINFO( m_iDayTimeVisionRange ), 16, SPROP_UNSIGNED ),	
	SendPropFloat( SENDINFO(m_flMana), -1, SPROP_NOSCALE),
	SendPropFloat( SENDINFO(m_flMaxMana), -1, SPROP_NOSCALE),
	SendPropFloat( SENDINFO(m_flManaThinkRegen), -1, SPROP_NOSCALE),
	SendPropFloat( SENDINFO(m_flInvisibilityLevel), -1, SPROP_NOSCALE),
	SendPropArray3( SENDINFO_ARRAY3(m_hAbilities), SendPropEHandle( SENDINFO_ARRAY(m_hAbilities) ) ),	
	SendPropStringT( SENDINFO( m_iszUnitName ) ),
	SendPropStringT( SENDINFO( m_iszSoundSet ) ),
	SendPropInt( SENDINFO( m_iDamageMin ), 11, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iDamageMax ), 11, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iDamageBonus ), 11, SPROP_UNSIGNED ),
	SendPropFloat( SENDINFO(m_flFinalArmorValue), -1, SPROP_NOSCALE),
	SendPropInt( SENDINFO( m_lifeState ), 3, SPROP_UNSIGNED ),
	SendPropVector( SENDINFO(m_vClickMins), 0, SPROP_NOSCALE),
	SendPropVector( SENDINFO(m_vClickMaxs), 0, SPROP_NOSCALE),
	SendPropDataTable( SENDINFO_DT( m_ModifierManager ), &REFERENCE_SEND_TABLE(DT_DOTA_ModifierManager) ),
	SendPropDataTable( SENDINFO_DT( m_Inventory ), &REFERENCE_SEND_TABLE( DT_DOTA_UnitInventory ) ),
	SendPropInt( SENDINFO( m_nUnitState ), MODIFIER_STATE_LAST, SPROP_UNSIGNED | SPROP_CHANGES_OFTEN ),
	SendPropFloat( SENDINFO( m_anglediff ) ),
	SendPropInt( SENDINFO( m_iTaggedAsVisibleByTeam ), DOTA_TEAM_COUNT, SPROP_UNSIGNED | SPROP_CHANGES_OFTEN ),
	//SendPropExclude( "DT_ServerAnimationData" , "m_flCycle" ),
	//SendPropExclude( "DT_AnimTimeMustBeFirst" , "m_flAnimTime" ),
	SendPropExclude( "DT_BaseAnimating", "m_flPoseParameter" ),
END_SEND_TABLE()

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_BaseNPC, DT_DOTA_BaseNPC )

IMPLEMENT_INTENTION_INTERFACE( CDOTA_BaseNPC, CDOTABehavior );

//-----------------------------------------------------------------------------
// Purpose: Simple class to create a filter for a single player ( unreliable )
//-----------------------------------------------------------------------------
class CMinimapFilter : public CRecipientFilter
{
public:
	CMinimapFilter( CDOTA_BaseNPC *pBaseNPC )
	{
		pNPC = pBaseNPC;
	}

	void AddMiniMapPlayers( void )
	{
		int i;
		for ( i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
			if ( !pPlayer )
			{
				continue;
			}

			if ( pPlayer->GetTeam()->ShouldTransmitToPlayer( pPlayer, pNPC ) == FL_EDICT_PVSCHECK )
			{
				AddRecipient( pPlayer );
			}
		}
	}

private:

	CDOTA_BaseNPC *pNPC;
};


//-----------------------------------------------------------------------------
// Purpose: Simple class to create a filter for a single player ( unreliable )
//-----------------------------------------------------------------------------
class CTeamFilter : public CRecipientFilter
{
public:

	CTeamFilter( CDOTA_BaseNPC *pNPC )
	{
		if ( pNPC->CanBeSeenByTeam( DOTA_TEAM_BADGUYS ) )
			AddTeam( DOTA_TEAM_BADGUYS );

		if ( pNPC->CanBeSeenByTeam( DOTA_TEAM_GOODGUYS ) )
			AddTeam( DOTA_TEAM_GOODGUYS );

		if ( pNPC->CanBeSeenByTeam( DOTA_TEAM_NEUTRALS ) )
			AddTeam( DOTA_TEAM_NEUTRALS );
	}


	void AddTeam( int iTeam )
	{
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
			if ( pPlayer == NULL )
				continue;

			if ( pPlayer->GetTeamNumber() == iTeam )
			{
				AddRecipient( pPlayer );
			}
		}
	}
};




CDOTA_BaseNPC::CDOTA_BaseNPC()
{
	m_iIsControllableByPlayer = 0;

	ALLOCATE_INTENTION_INTERFACE( CDOTA_BaseNPC );

	m_locomotor = new CDOTALocomotor( this );
	m_body = new CDOTABody( this );
	m_vision = new CDOTAVision( this );

	m_bFirstSpawn = false;

	m_pObstructionRecord = NULL;
	m_nObstructionProperties = DOTA_OBSTRUCTION_PROPERTY_NPC;
	m_anglediff = 0;

	m_iCurShop = DOTA_SHOP_NONE;

	m_bAttacking = false;
	m_bSelfAlert = false;

	m_iTaggedAsVisibleByTeam = 1 << TEAM_SPECTATOR;

	ClearAbilities();
}

CDOTA_BaseNPC::~CDOTA_BaseNPC()
{
	DEALLOCATE_INTENTION_INTERFACE;

	delete m_body;
	delete m_locomotor;
	delete m_vision;

	if ( m_hCanAttack )
	{
		m_ScriptScope.ReleaseFunction( m_hCanAttack );
	}

	if ( m_hOnDeath )
	{
		m_ScriptScope.ReleaseFunction( m_hOnDeath );
	}

	if ( g_GridNav.IsLoaded() && m_pObstructionRecord != NULL )
	{
		g_GridNav.m_ObstructionManager.RemoveObjectObstruction( this );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Precaches all resources this monster needs.
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::Precache( void )
{
	LoadScriptKeyValues();

	bool allowPrecache = CBaseEntity::IsPrecacheAllowed();
	CBaseEntity::SetAllowPrecache( true );

	BaseClass::Precache();

	PrecacheModel( STRING( GetModelName() ) );

	if ( m_iszAutoAttackRangedParticle != NULL_STRING )
	{
		PrecacheParticleSystem( STRING( m_iszAutoAttackRangedParticle ) );
	}

	ScriptVariant_t varThinkRetVal;
	CallScriptFunction( "PrecacheResources", &varThinkRetVal );

	if ( m_iszParticleFile != NULL_STRING )
	{
		PrecacheParticleFileAndSystems( STRING( m_iszParticleFile ) );
	}

	if ( m_iszGameSoundsFile != NULL_STRING )
	{
		PrecacheGameSoundsFile( STRING( m_iszGameSoundsFile ) );
	}

	CBaseEntity::SetAllowPrecache( allowPrecache );

	PrecacheScriptSound( "General.Attack" );
	PrecacheScriptSound( "Bow.Attack" );
	PrecacheScriptSound( "Melee.Attack" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::RunVScripts()
{
	ValidateScriptScope();

	BaseClass::RunVScripts();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::Spawn( void )
{
	m_bIsPhantom = false;

	m_lifeState = LIFE_ALIVE;

	if ( m_iszUnitName.Get() == NULL_STRING && m_iszVScripts != NULL_STRING )
	{
		// Strip out the unit name.
		char szUnitName[MAX_PATH];
		const char *pszFullName = STRING( m_iszVScripts );
		
		if ( ExtractUnitName( pszFullName, szUnitName ) )
		{
			SetUnitName( szUnitName );
		}
		else
		{
			SetUnitName( pszFullName );
		}

		m_iszVScripts = NULL_STRING;
	}

	if ( m_bFirstSpawn == false )
	{
		LoadUnitsFile();
		InitialSpawn();
	}
	
	BaseClass::Spawn();

	VPhysicsInitShadow( false, false );
	
	SetModel( STRING( GetModelName() ) );

	SetHullType( (Hull_t)m_iHullSize );

	// even though DOTA is 2D, we still need reasonable min/max Z values for other tech (ie: NextBot) to function (ie: trace hulls, collisions, etc)
	SetCollisionBounds( Vector( -g_flDOTAHullSizes[m_iHullSize], -g_flDOTAHullSizes[m_iHullSize], 0 ), Vector( g_flDOTAHullSizes[m_iHullSize], g_flDOTAHullSizes[m_iHullSize], 72 ) );

	RemoveEffects( EF_NODRAW );
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_CUSTOM );

	SetCollisionGroup( COLLISION_GROUP_NPC );

	SetViewOffset( Vector(0, 0, CollisionProp()->OBBSize().z ) );		// Position of the eyes relative to NPC's origin.

	SetBloodColor( BLOOD_COLOR_GREEN );

	m_flFieldOfView = VIEW_FIELD_NARROW;

	m_bInHostileMove = false;
	m_bInAttackMove = false;
	m_bIsHero = IsHero();

	m_flPositionUpdateTime = gpGlobals->curtime;
	m_vLastPositionSent = GetAbsOrigin();
	
	SetContextThink( &CDOTA_BaseNPC::StatsRegenerationThink, gpGlobals->curtime + DOTA_NPC_REGENERATION_THINK_TIME, DOTA_NPC_STATS_REGEN_THINK_CONTEXT );
	SetContextThink( &CDOTA_BaseNPC::UnitThink, gpGlobals->curtime + DOTA_NPC_THINK_TIME, DOTA_NPC_THINK_CONTEXT );

	if ( m_vClickMins.Get() == vec3_origin && m_vClickMaxs.Get() == vec3_origin )
	{
		const model_t *mod = GetModel();
		if ( mod )
		{
			Vector mins, maxs;
			modelinfo->GetModelBounds( mod, mins, maxs );
			m_vClickMins = mins;
			m_vClickMaxs = maxs;
		}
	}
	
	CollisionProp()->SetSurroundingBoundsType( USE_SPECIFIED_BOUNDS, &m_vClickMins.Get(), &m_vClickMaxs.Get() );

	m_bHold = false;
	m_bIgnoreMoveCommands = false;

	m_bAttacking = false;
	m_bSelfAlert = false;

	SetUnitAction( DOTA_UNIT_ACTION_IDLE );

	m_nObstructionProperties = DOTA_OBSTRUCTION_PROPERTY_NPC;

	m_bSentToClients = false;

	m_iNPCHealth = m_iHealth;

	SetNumAnimOverlays( DOTA_UNIT_NUM_OVERLAYS );
}

void CDOTA_BaseNPC::InitialSpawn( void )
{	
	Precache();

	if ( m_iName.Get() == NULL_STRING )
	{
		SetName( m_iszScriptId ); 
	}
	else
	{
		SetName( m_iName ); 
	}

	m_FoWViewID = FOW_ID_NEW_VIEWER;

	m_ModifierManager.SetParent( this );
	m_Inventory.SetParent( this );

	m_hCanAttack = m_ScriptScope.LookupFunction( "CanAttack" );
	m_hOnDeath = m_ScriptScope.LookupFunction( "OnDeath" );
	m_hOnTakeDamage = m_ScriptScope.LookupFunction( "OnTakeDamage" );

	SetStartingValues();

	EntityMessageBegin( this, true );
		WRITE_BYTE( DOTA_NPC_CREATE );
		WRITE_SHORT( m_iHealth ); 
	MessageEnd();

	m_bFirstSpawn = true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
inline CDOTA_ModifierManager *CDOTA_BaseNPC::GetModifierManager( void )
{
	return &m_ModifierManager;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_UnitInventory *CDOTA_BaseNPC::GetInventory( void )
{
	return &m_Inventory;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC::BoundingRadius2D( void )
{
	return CollisionProp()->BoundingRadius2D();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::SetUnitAction( int action )
{
	// If we are changing actions notify the unit
	if ( action != m_nUnitAction )
	{
		LeavingUnitAction( m_nUnitAction );
		EnteringUnitAction( action );
	}

	m_nUnitAction = action;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::LeavingUnitAction( int action )
{
	switch( action )
	{
	case DOTA_UNIT_ACTION_DROPPING_ITEM:
	case DOTA_UNIT_ACTION_PICKING_ITEM:
		{
			SetDropItem( NULL );
			break;
		}
	default:
		{
			break;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::EnteringUnitAction( int action )
{
	switch( action )
	{
	case DOTA_UNIT_ACTION_IDLE:
		{
			SetTarget( NULL );
			SetCurrentActiveAbility( NULL );
			break;
		}
	case DOTA_UNIT_ACTION_DROPPING_ITEM:
	case DOTA_UNIT_ACTION_PICKING_ITEM:
		{
			SetCurrentActiveAbility( NULL );
			SetTarget( NULL );
			break;
		}
	default:
		{
			break;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsAllowedToMove( void )
{
	if ( m_bHold == true )
		return false;

	if ( InState( MODIFIER_STATE_ROOTED ) || InState( MODIFIER_STATE_STUNNED ) )//|| GetLocomotionInterface()->IsOnGround()==false )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsAllowedToAttack( void )
{
	if ( InState( MODIFIER_STATE_NO_ATTACK ) || InState( MODIFIER_STATE_STUNNED ) )//|| GetLocomotionInterface()->IsOnGround()==false )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsAllowedToBeAttacked( void )
{
	if ( InState( MODIFIER_STATE_NO_ATTACKED ) )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsAllowedToCast( void )
{
	if ( m_lifeState != LIFE_ALIVE )
		return false;

	if ( InState( MODIFIER_STATE_SILENCED ) || InState( MODIFIER_STATE_STUNNED ) )//|| GetLocomotionInterface()->IsOnGround()==false )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsAllowedToReceiveOrders( void )
{
	if ( m_lifeState != LIFE_ALIVE )
		return false;

	if ( InState( MODIFIER_STATE_NO_ORDERS ) || InState( MODIFIER_STATE_STUNNED ) )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsInvisible( void )
{
	return ( m_lifeState == LIFE_ALIVE ) && InState( MODIFIER_STATE_INVISIBLE );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsInvulnerable( void )
{
	return ( m_lifeState == LIFE_ALIVE ) && InState( MODIFIER_STATE_INVULNERABLE );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsMagicImmune( void )
{
	return ( m_lifeState == LIFE_ALIVE ) && InState( MODIFIER_STATE_MAGIC_IMMUNE );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool  CDOTA_BaseNPC::IsPhased( void )
{
	return ( m_lifeState == LIFE_ALIVE ) && InState( MODIFIER_STATE_NO_UNIT_COLLISION );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::HasItemInInventory( const char *pItemName )
{
	return ( GetInventory()->FindItemInInventory( pItemName, true, false, false ) != NULL );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
HSCRIPT	CDOTA_BaseNPC::GetScriptEnemy( void )
{
	return ToHScript( GetEnemy() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::SetScriptEnemy( HSCRIPT hEnemy )
{
	SetTarget( ToDOTABaseNPC( ToEnt( hEnemy ) ) );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::LoadScriptKeyValues( void )
{
	ScriptInstallPreSpawnHook();

	if ( m_ScriptScope.IsInitialized() )
	{
		ScriptVariant_t result;
		m_ScriptScope.Call( "__ExecutePreSpawn", &result, ToHScript( this ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CDOTA_BaseNPC::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_FULLCHECK );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC::GetHullRadius( void )
{
	if ( m_iHullSize != DOTA_HULL_SIZE_TOWER )
		return g_flDOTAHullSizes[ m_iHullSize ];

	Vector mins, maxs;
	modelinfo->GetModelBounds( GetModel(), mins, maxs );
	return ( maxs.x - mins.x ) * 0.5f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::GiveMana( float flMana )
{
	m_flMana = MIN( m_flMana + flMana, GetMaxMana() ); 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::SpendMana( float flManaSpent )
{
	m_flMana = MAX( m_flMana - flManaSpent, 0 ); 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC::GetThreatRange( void )
{
	return MAX( GetAttackRange(), 300.0f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsInRangeOfFountain()
{
	return DOTAGameRules()->IsInRangeOfFountain( this );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsInRangeOfShop( DOTA_SHOP_TYPE iShopType )
{
	return DOTAGameRules()->IsInRangeOfShop( this, iShopType );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBaseEntity *CDOTA_BaseNPC::GetFountain()
{
	return DOTAGameRules()->GetFountain( GetOwnerEntity()->GetTeamNumber() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::StatsRegenerationThink( void )
{
	m_flHealthThinkRegen = GetHealthRegen();

	m_flHealthRegenCounter += m_flHealthThinkRegen;

	int iHealthRegen = floor( m_flHealthRegenCounter );

	if ( iHealthRegen > 0 )
	{
		SetHealth ( MIN( GetMaxHealth(), GetHealth() + iHealthRegen ) );
		m_flHealthRegenCounter -= iHealthRegen;
	}

	m_flManaThinkRegen = (m_flManaRegen + GetStatsBasedManaRegen() ) * GetPercentageBasedManaRegen() + GetConstantBasedManaRegen();

	GiveMana( m_flManaThinkRegen );

	SetContextThink( &CDOTA_BaseNPC::StatsRegenerationThink, gpGlobals->curtime + DOTA_NPC_REGENERATION_THINK_TIME, DOTA_NPC_STATS_REGEN_THINK_CONTEXT );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::TagAsSeenByTeam( int iTeam )
{
	bool bVisibilityChanged = !(m_iTaggedAsVisibleByTeam & ( 1 << iTeam ) );

	m_iTaggedAsVisibleByTeam |= ( 1 << iTeam );

	if ( bVisibilityChanged )
	{
		GetModifierManager()->SendBuffsToClients();
		SendHealthMessage();
	}
}

void CDOTA_BaseNPC::RemoveSeenByTeamTag( int iTeam )
{
	m_iTaggedAsVisibleByTeam &= ~( 1 << iTeam );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::SendHealthMessage()
{
	m_iNPCHealth = m_iHealth;

	CTeamFilter filter( this );

	//Msg( "Sending health message %d to %s, GOODGUYS: %c, BADGUYS: %c\n", m_iHealth, GetDebugName(), CanBeSeenByTeam( DOTA_TEAM_GOODGUYS ) ?  'Y' : 'N', CanBeSeenByTeam( DOTA_TEAM_BADGUYS ) ? 'Y' : 'N' );

	UserMessageBegin( filter , "UpdateHealth" );
	WRITE_EHANDLE( this );
	WRITE_WORD( m_iHealth );
	MessageEnd();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::SetHealth( int amt )
{
	bool bHealthChanged = ( m_iHealth != amt );

	m_iHealth = MAX( 0, amt );
	m_iHealth = MIN( GetMaxHealth(), amt );

	if ( bHealthChanged )
	{
		SendHealthMessage();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC::HealthFraction() const
{
	if (GetMaxHealth() == 0)
		return 1.0f;

	float flFraction = (float)GetHealth() / (float)GetMaxHealth();
	flFraction = clamp( flFraction, 0.0f, 1.0f );
	return flFraction;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTABaseAbility *CDOTA_BaseNPC::GetCurrentActiveAbility( void )
{
	return dynamic_cast< CDOTABaseAbility *> ( m_hActiveAbility.Get() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::SetCurrentActiveAbility( CBaseEntity* pEntity )
{ 
	m_hActiveAbility = pEntity; 

	if ( pEntity == NULL )
	{
		SetCursorCastTarget( NULL );
		SetCursorCastPosition( vec3_origin );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::CastAbilityOnTarget( CBaseEntity* pEntity, CDOTABaseAbility *pAbility )
{
	if ( IsAllowedToCast() == false )
		return;

	if ( IsAllowedToReceiveOrders() == false )
		return;

	m_bHold = false;

	m_hTarget = pEntity;

	SetCursorCastTarget( pEntity );
	SetCurrentActiveAbility( pAbility );

	OnCastAbilityOnTarget( pAbility, pEntity );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::CastAbilityOnPosition( Vector vPosition, CDOTABaseAbility *pAbility )
{
	if ( IsAllowedToCast() == false )
		return;

	if ( IsAllowedToReceiveOrders() == false )
		return;

	// Toggle abilities activate/deactivate instantly, and are allowed to activate/deactivate even if we have a currently active ability
	if ( pAbility->GetBehavior() & DOTA_ABILITY_BEHAVIOR_TOGGLE )
	{
		pAbility->CastAbility();
		return;
	}

	m_bHold = false;

	SetCurrentActiveAbility( pAbility );
	SetCursorCastPosition( vPosition );

	OnCastAbilityOnPosition( pAbility, vPosition );
	
	m_hTarget = NULL;
	m_bInHostileMove = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::SetDestinationPosition( Vector vDest, CDOTA_BaseNPC *pNPC, bool bHostileMove, bool bAttackTarget )
{
	if ( IsAllowedToReceiveOrders() == false )
		return;

	//Already attacking this unit.
	if ( pNPC && m_hTarget == pNPC && bAttackTarget == m_bInAttackMove )
		return;

	m_bHold = false; 
	m_hTarget = pNPC;
	m_bInHostileMove = bHostileMove;
	m_bInAttackMove = bAttackTarget;

	SetUnitAction( DOTA_UNIT_ACTION_IDLE );

	if ( pNPC )
	{
		if ( bAttackTarget )
		{
			OnCommandAttack( pNPC );

			if ( IsHero() && pNPC->IsHero() && GetTeamNumber() != pNPC->GetTeamNumber() )
			{
				AngerNearbyUnits();
			}
		}
		else
		{
			OnCommandApproach( pNPC );
		}
	}
	else
	{
		OnCommandApproach( vDest );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::DropItemAtPosition( Vector vDest, CBaseEntity *pItem )
{
	if ( IsAllowedToReceiveOrders() == false )
		return;

	m_bHold = false; 
	m_hTarget = NULL;
	m_bInHostileMove = false;

	SetUnitAction( DOTA_UNIT_ACTION_DROPPING_ITEM );
	SetDropItem( pItem );

	OnCommandApproach( vDest );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::PickupDroppedItem( CBaseEntity *pItem )
{
	if ( IsAllowedToReceiveOrders() == false )
		return;

	m_bHold = false; 
	m_hTarget = NULL;
	m_bInHostileMove = false;

	SetUnitAction( DOTA_UNIT_ACTION_PICKING_ITEM );
	SetDropItem( pItem );

	OnCommandApproach( pItem->GetAbsOrigin() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------

void CDOTA_BaseNPC::SellItem( CDOTA_Item *pItem )
{
	if ( !IsAllowedToReceiveOrders() )
		return;

	if ( !IsInRangeOfFountain() )
		return;

	m_Inventory.SellItem( pItem );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::SetQueuedOrders( CUnitOrders &orders )
{
	m_QueuedOrders = orders;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::ClearQueuedOrders( void )
{
	m_QueuedOrders.m_nOrderType = DOTA_UNIT_ORDER_NONE;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::GatherStates( void )
{
	for ( int i = 0; i < MODIFIER_STATE_LAST; i++ )
	{
		if ( GetModifierManager()->CheckState( (modifierstate)i ) )
		{
			AddState( i );
		}
		else
		{
			RemoveState( i );
		}
	}
}

void CDOTA_BaseNPC::UnitThink( void )
{
	VPROF_BUDGET( "CDOTA_BaseNPC::UnitThink", "DOTA::AI" );

	if ( m_iNPCHealth != m_iHealth )
	{
		Msg( "m_iHealth has been changed but not via SetHealth()!\n" );
		SendHealthMessage();
	}

	GetModifierManager()->Think();

	m_flInvisibilityLevel = GetModifierManager()->GetModifier_Constant_Highest( MODIFIER_PROPERTY_INVISIBILITY_LEVEL );

	SetContextThink( &CDOTA_BaseNPC::UnitThink, gpGlobals->curtime + DOTA_NPC_THINK_TIME, DOTA_NPC_THINK_CONTEXT );

	HSCRIPT hTable = g_pScriptVM->CreateScope( "Stats" );

	g_pScriptVM->SetValue( hTable, "attacker", ToHScript( this ) );
	g_pScriptVM->SetValue( hTable, "target", ToHScript( this ) );

	//Msg( "Attack DMG MIN: %d - Attack DMG MAX: %d - Attack DMG Bonus: %d\n", pHero->GetBaseDamageMin(), pHero->GetBaseDamageMax(),  );
	m_iDamageMin = GetBaseDamageMin();
	m_iDamageMax = GetBaseDamageMax();

	m_iDamageBonus = floor( (m_iDamageMin + m_iDamageMax) * 0.5 ) * ( GetModifierManager()->GetModifier_Percentage_Additive( MODIFIER_PROPERTY_BASEDAMAGEOUTGOING_PERCENTAGE ) - 1.0f );
	m_iDamageBonus += GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE );

	g_pScriptVM->ReleaseScope( hTable );

	m_flFinalArmorValue = GetPhysicalArmorValue();

	GatherStates();

	DOTA_SHOP_TYPE iCurShop = DOTA_SHOP_NONE;	
	if ( IsInRangeOfShop( DOTA_SHOP_HOME ) ) iCurShop = DOTA_SHOP_HOME;
	if ( IsInRangeOfShop( DOTA_SHOP_SIDE ) ) iCurShop = DOTA_SHOP_SIDE;
	if ( IsInRangeOfShop( DOTA_SHOP_SECRET ) ) iCurShop = DOTA_SHOP_SECRET;

	if ( iCurShop != m_iCurShop )
	{
		GetInventory()->OnShopChange( m_iCurShop, iCurShop );
		m_iCurShop = iCurShop;
	}
}

float CDOTA_BaseNPC::GetMoveSpeedModifier( const float flBaseSpeed )
{
	if ( IsAllowedToMove() == false )
		return 0.0f;

	float flConstantSpeed = GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_MOVESPEED_BONUS_CONSTANT );
	float flPercentSpeed = GetModifierManager()->GetModifier_Percentage_Additive( MODIFIER_PROPERTY_MOVESPEED_BONUS_PERCENTAGE );
	float flSpecialBoots = GetModifierManager()->GetModifier_Constant_Highest( MODIFIER_PROPERTY_MOVESPEED_BONUS_UNIQUE );

	float flAbsoluteSpeed = GetModifierManager()->GetModifier_Constant_Highest( MODIFIER_PROPERTY_MOVESPEED_ABSOLUTE );
	if ( flAbsoluteSpeed > 0.0f )
	{
		return flAbsoluteSpeed;
	}

	return (flBaseSpeed + flConstantSpeed + flSpecialBoots) * flPercentSpeed;
}

float CDOTA_BaseNPC::GetIdealSpeed( )
{
	return GetMoveSpeedModifier( m_iMoveSpeed );
}

float CDOTA_BaseNPC::GetTurnRate( void )
{
	return m_flTurnRate;
}

void CDOTA_BaseNPC::DeathComplete( void )
{
	g_DOTAFogOfWarSystem.RemoveNPC( this );

	//UTIL_Remove( this );
	SetNextThink( gpGlobals->curtime + 2.0f );
	//If we're here, then we can vanish safely
	SetThink( &CBaseEntity::SUB_FadeOut );
}

bool CDOTA_BaseNPC::CanAttack( CDOTA_BaseNPC *pEnemyNPC )	
{ 
	if ( 
		pEnemyNPC == NULL ||
		( GetTeamNumber() == pEnemyNPC->GetTeamNumber() && ( !IsHero() || pEnemyNPC->IsHero() || pEnemyNPC->HealthFraction() > 0.5f ) ) || // Denied creeps can be on allied team
		!pEnemyNPC->IsAlive() ||
		pEnemyNPC->IsPhantom() ||
		pEnemyNPC->IsInvisible() ||
		pEnemyNPC->InState( MODIFIER_STATE_INVULNERABLE ) || 
		!pEnemyNPC->IsAllowedToBeAttacked() ||
		!IsAllowedToAttack() ||
		!CanUnitBeSeenByMyTeam( pEnemyNPC ) ||
		!pEnemyNPC->ShouldBeTargeted()
			)
	{
		return false;
	}

	// If we're invisible (or becoming invisible), don't select a new enemy
	float fInvisibilityLevel = GetModifierManager()->GetModifier_Constant_Highest( MODIFIER_PROPERTY_INVISIBILITY_LEVEL );
	if ( m_hTarget != pEnemyNPC && fInvisibilityLevel > 0.0f )
		return false;

	if ( m_hCanAttack )
	{
		ScriptVariant_t test;
		m_ScriptScope.Call( m_hCanAttack, &test, ToHScript( pEnemyNPC ) );
		return test.Get<bool>();
	}

	return true;
}

Vector CDOTA_BaseNPC::GetCursorCastPosition( void )
{
 	if ( GetCursorCastTarget() )
 	{
 		return GetCursorCastTarget()->GetAbsOrigin();
 	}

	return m_vCursorLocation;
}

ConVar dota_min_haste( "dota_min_haste", "0.0", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar dota_max_haste( "dota_max_haste", "2.5", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar dota_haste_factor( "dota_haste_factor", "1.0", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );

float CDOTA_BaseNPC::GetHasteFactor()
{
	// Returns a value that indicates how much faster they are.  2.0 is twice as fast, 0.5 is half as fast, etc.

	// Noramlize the haste value and then ease in both the start and end 
	float fNormalizedHaste = 1.0f;

	if ( IsHero() )
	{
		fNormalizedHaste = RemapValClamped( GetAttackSpeedModifier(), dota_min_haste.GetFloat(), dota_max_haste.GetFloat(), 0.0f, 1.0f );
		//fNormalizedHaste = ( fNormalizedHaste * fNormalizedHaste ) - ( fNormalizedHaste * fNormalizedHaste * fNormalizedHaste );

		fNormalizedHaste *= dota_haste_factor.GetFloat();
		fNormalizedHaste += 1.0f;
	}

	return fNormalizedHaste;
}

float CDOTA_BaseNPC::GetCastPoint( bool bAttack )
{
	if ( GetCurrentActiveAbility() && bAttack == false )
	{
		return GetCurrentActiveAbility()->GetCastPoint();
	}

	return m_flAttackAnimationPoint / GetHasteFactor();
}

void CDOTA_BaseNPC::PerformAttack( CDOTA_AttackRecord *pRecord )
{
 	if ( AttackReady() == false )
		return;

	AttackNoEarlierThan( GetTotalSecondsPerAttack() - GetCastPoint( true ) );

	if ( m_debugOverlays & OVERLAY_NPC_SELECTED_BIT && dota_unit_debug_attack.GetBool() )
	{
		Msg( "UNIT: Time between Attacks: %f\n", gpGlobals->curtime - m_flLastAttackTime );
	}

	m_flLastAttackTime = gpGlobals->curtime;
	
	KeyValues *pKV = new KeyValues( "StartAttack" );

	pKV->SetPtr( "unit", this );
	pKV->SetPtr( "target", GetEnemy() );

	FireModifierEvent( MODIFIER_EVENT_ON_ATTACK, pKV );
	
	// Notify an orb effect to do its thing
	if ( pRecord->m_iFailType == DOTA_ATTACK_RECORD_FAIL_NO )
	{
		FireSingleModifierEvent( MODIFIER_EVENT_ON_ORB_EFFECT, pKV );
	}

	pKV->deleteThis();

	if ( pRecord->m_bRangedAttack == false )
	{
		HurtTarget( pRecord );
	}
	else
	{
		if ( GetEnemy() )
		{
			pRecord->CreateRangedProjectile( m_iszAutoAttackRangedParticle, m_iProjectileMoveSpeed );
		}
	}
}

float CDOTA_BaseNPC::GetBaseAttackRateFactor( void )
{
	return m_flBaseAttackTime;
}

float CDOTA_BaseNPC::GetAttackSpeedModifier( void )
{
	return GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_ATTACKSPEED_BONUS_CONSTANT ) / 100.0f ;
}

float CDOTA_BaseNPC::GetBaseAttackPerSeconds( void )
{
	return 1.0f / GetBaseAttackRateFactor();
}

float CDOTA_BaseNPC::GetTotalAttackPerSeconds( void )
{
	return ( 1.0f + GetAttackSpeedModifier() ) / GetBaseAttackRateFactor();
}

float CDOTA_BaseNPC::GetTotalSecondsPerAttack( void )
{
	return 1.0f / GetTotalAttackPerSeconds();
}

void CDOTA_BaseNPC::ApplyDamage( CBaseEntity *pTarget, int iDamage, int iDamageType )
{
	ApplyDamageInflictor( pTarget, iDamage, iDamageType, this );
}

void CDOTA_BaseNPC::ApplyDamageInflictor( CBaseEntity *pTarget, int iDamage, int iDamageType, CBaseEntity *pInflictor )
{
	CDOTA_AttackRecord *pRecord = GetAttackRecordsManager()->AddNewAttackRecord();

	pRecord->m_hSource = this;
	pRecord->m_hInflictor = ( pInflictor == NULL ) ? this : pInflictor;
	pRecord->m_hTarget = pTarget;
	pRecord->m_iDamage = iDamage;
	pRecord->m_iDamageType = iDamageType;
	pRecord->m_bAttack = false;
	pRecord->m_iDamageCategory = DOTA_DAMAGE_CATEGORY_SPELL;

	if ( iDamageType==DAMAGE_TYPE_MAGICAL )
		pRecord->m_iDamageMagical=iDamage;
	if ( iDamageType==DAMAGE_TYPE_PHYSICAL )
		pRecord->m_iDamagePhysical=iDamage;
	if ( iDamageType==DAMAGE_TYPE_PURE )
		pRecord->m_iDamagePure=iDamage;

	ProcessAttackFrame( pRecord );

	HurtTarget( pRecord );

}

void CDOTA_BaseNPC::HurtTarget( CDOTA_AttackRecord *pRecord )
{
	CDOTA_BaseNPC *pVictim = ToDOTABaseNPC( pRecord->m_hTarget );

	if ( pVictim == NULL )
		return;
	
	if ( pRecord->m_iFailType != DOTA_ATTACK_RECORD_FAIL_NO )
		return;

	if ( pRecord->m_iDamageCategory == DOTA_DAMAGE_CATEGORY_ATTACK )
	{
		KeyValues *pKV = new KeyValues( "OnTakeDamage" );
		
		pKV->SetPtr( "unit", pVictim);
		pKV->SetPtr( "attacker", this );
	
		FireModifierEvent( MODIFIER_EVENT_ON_ATTACKED, pKV );

		pKV->deleteThis();
	}

	Vector vecForceDir = (pVictim->GetAbsOrigin() - GetAbsOrigin());
	CTakeDamageInfo info( pRecord->m_hInflictor, pRecord->m_hSource, pRecord->m_iDamage, DMG_GENERIC );
	CalculateMeleeDamageForce( &info, vecForceDir, pVictim->GetAbsOrigin() );
	pVictim->TakeDamage( info );
}

void CDOTA_BaseNPC::ModifyMagicalArmorValue( float flArmor )
{
	m_flMagicalArmorValue += flArmor;
}

float CDOTA_BaseNPC::GetArmorForDamageType( int iDamageType )
{
	if ( iDamageType == DAMAGE_TYPE_PHYSICAL )
		return GetPhysicalArmorValue();
	else if ( iDamageType == DAMAGE_TYPE_MAGICAL )
		return GetMagicalArmorValue();

	return 0.0f;
}

void CDOTA_BaseNPC::Heal( int iAmount )
{
	SetHealth( GetHealth() + iAmount );
}

void CDOTA_BaseNPC::ReduceMana( float flAmount )
{
	m_flMana = MAX( 0, m_flMana - flAmount );
}

void CDOTA_BaseNPC::IncreaseMana( float flAmount )
{
	m_flMana = MIN( GetMaxMana(), m_flMana + flAmount );
}

int CDOTA_BaseNPC::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	KeyValues *pKV = new KeyValues( "OnTakeDamage" );

	pKV->SetPtr( "unit", this );
	
	if( info.GetInflictor() )
		pKV->SetPtr( "inflictor", info.GetInflictor() );

	if ( info.GetAttacker() )
		pKV->SetPtr( "attacker", info.GetAttacker() );
	
	pKV->SetInt( "damage", info.GetDamage() );
	
	FireModifierEvent( MODIFIER_EVENT_ON_TAKEDAMAGE, pKV );

	// Inform abilities
	for ( int i = 0; i < DOTA_DEFAULT_MAX_NUMBER_ABILITIES; i++ )
	{
		if ( m_hAbilities[i] )
		{
			m_hAbilities[i]->OnTakeDamage( info );
		}
	}

	// Inform items
	for ( int i = 0; i< DOTA_ITEM_INVENTORY_SIZE; i++ ) 
	{
		CDOTA_Item *pItem = m_Inventory.GetItemInSlot( i );
		if ( pItem )
		{
			pItem->OnTakeDamage( info );
		}
	}

	pKV->deleteThis();

	return BaseClass::OnTakeDamage_Alive( info );
}


ConVar dota_unit_draw_paths( "dota_unit_draw_paths", "0", FCVAR_CHEAT );

bool CDOTA_BaseNPC::ShouldDrawPath()
{
	return dota_unit_draw_paths.GetBool() && ( m_debugOverlays & OVERLAY_NPC_SELECTED_BIT ) != 0;
}


void CDOTA_BaseNPC::ScriptSetModel( const char *szModelName, int iActivity )
{
	SetModel( szModelName );
	GetBodyInterface()->StartAnimation( (Activity)iActivity, true );
}

ConVar dota_unit_anger_radius( "dota_unit_anger_radius", "500", FCVAR_CHEAT );
ConVar dota_unit_anger_duration( "dota_unit_anger_duration", "2", FCVAR_CHEAT );

void CDOTA_BaseNPC::AngerNearbyUnits( )
{
	CUtlVector< CDOTA_BaseNPC* > npcs;
	g_GridNav.GetNPCsInRange( GetAbsOrigin(), dota_unit_anger_radius.GetFloat(), npcs );

	for ( int i = 0; i < npcs.Count(); ++i )
	{
		CDOTA_BaseNPC* pNPC = npcs[ i ];

		if ( !pNPC->CanAttack( this ) )
			continue;

		pNPC->m_AngerTimer.Start( dota_unit_anger_duration.GetFloat() );
		pNPC->m_hAngerTarget = this;
	}
}

ConVar dota_unit_alert_radius( "dota_unit_alert_radius", "500", FCVAR_CHEAT );

void CDOTA_BaseNPC::AlertNearbyUnits( CDOTA_BaseNPC *pAttacker )
{
	CUtlVector< CDOTA_BaseNPC* > npcs;
	g_GridNav.GetNPCsInRange( GetAbsOrigin(), dota_unit_alert_radius.GetFloat(), npcs );

	for ( int i = 0; i < npcs.Count(); ++i )
	{
		CDOTA_BaseNPC* pNPC = npcs[ i ];

		if ( pNPC->GetTeamNumber() != GetTeamNumber() )
			continue;

		if ( !pNPC->CanAttack( pAttacker ) )
			continue;

		CDOTA_BaseNPC* pNPCTarget = pNPC->GetTarget();
		if ( pNPCTarget && pNPC->IsEnemyPriorityGreater( pNPCTarget, pAttacker ) )
			continue;

		pNPC->m_AlertTimer.Start( 2.f );
		pNPC->m_hAlertTarget = pAttacker;
		pNPC->m_bSelfAlert = ( pNPC == this );
	}
}

void CDOTA_BaseNPC::ApplyRangedDamageCallback( CDOTA_AttackRecord *pRecord )
{
	HurtTarget( pRecord );
}

float GetArmorReductionForDamageType( CDOTA_BaseNPC *pTarget, int iDamageType )
{
	float flArmor = pTarget->GetArmorForDamageType( iDamageType );

	if ( flArmor >= 0 )
		return ( flArmor * DOTA_DEFAULT_ARMOR_CONSTANT ) / ( 1 + DOTA_DEFAULT_ARMOR_CONSTANT * flArmor );

	return 2 - pow(1-DOTA_DEFAULT_ARMOR_CONSTANT,-1*flArmor);
}

// 
void CDOTA_BaseNPC::ProcessAttackFrame( CDOTA_AttackRecord *record )
{
	VPROF_BUDGET( "CDOTA_BaseNPC::ProcessAttackFrame", "DOTA" );

	float flAttackDamage_Physical = record->m_iDamagePhysical;
	float flAttackDamage_Magical = record->m_iDamageMagical;
	float flAttackDamage_Composite = 0;
	float flAttackDamage_Pure = record->m_iDamagePure;
	float flAttackDamage_Total = 0;

	float flCleaveDamage = 0;
	
	CDOTA_BaseNPC *pTarget = ToDOTABaseNPC( record->m_hTarget );

	if ( pTarget == NULL )
		return;

	// Prepare variables for use by scripts
	/*HSCRIPT hTable = g_pScriptVM->CreateScope( "ProcessAttackFrame" );
	g_pScriptVM->SetValue( hTable, "attacker", ToHScript( this ) );
	g_pScriptVM->SetValue( hTable, "target", ToHScript( pTarget ) );
	*/

	KeyValues *pKV = new KeyValues( "ProcessAttackFrame" );

	pKV->SetPtr( "attacker", this );
	pKV->SetPtr( "target", pTarget );

	if ( record->m_iDamageCategory == DOTA_DAMAGE_CATEGORY_ATTACK )
	{
		///////////////////////////
		// Attacker Calculations //
		///////////////////////////
		
		// Base Damage, this is what is shown in the non-colored damage on the UI.
		flAttackDamage_Physical = RandomInt( GetBaseDamageMin(), GetBaseDamageMax() );

		// Percentage bonus based on base damage. Command Aura uses this. This is shown as the bonus damage in your attack UI.
		flAttackDamage_Physical *= GetModifierManager()->GetModifier_Percentage_Additive( MODIFIER_PROPERTY_BASEDAMAGEOUTGOING_PERCENTAGE );

		// Static bonus damage. Seen on items like blades of attack. This is shown as the bonus damage in your attack UI.
		flAttackDamage_Physical += GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE );

		// This is reserved for proc events that just conditionally and temporarily provide bonus damage. This is not shown in UI as it lives for just a frame. 
		flAttackDamage_Physical += GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_PHYSICAL );
		flAttackDamage_Magical += GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_MAGICAL );
		flAttackDamage_Composite += GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_COMPOSITE );
		flAttackDamage_Pure += GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_PURE );


		// This is for stuff like Quelling Blade of Focus Fire
		flAttackDamage_Physical *=  GetModifierManager()->GetModifier_Percentage_Additive( MODIFIER_PROPERTY_DAMAGEOUTGOING_PERCENTAGE, pKV );

		// Critical Strikes
		float flCritialStrike = GetModifierManager()->GetModifier_Percentage_Highest( MODIFIER_PROPERTY_PREATTACK_CRITICALSTRIKE );
		flAttackDamage_Physical *= flCritialStrike;
		if ( flCritialStrike > 1 )
		{
			// Send Critical Event Message 
			CBroadcastRecipientFilter filter;
			SendEventMessage( &filter, MESSAGE_TYPE_CRITICAL, WorldSpaceCenter(), flAttackDamage_Physical );
			record->m_animation = ACT_DOTA_ATTACK_EVENT;
		}

		// Save damage to use for cleave later on
		flCleaveDamage = flAttackDamage_Physical;
	}

	///////////////////////////
	// Defender Calculations //
	///////////////////////////

	// Reduce damage by a constant amount. Used for Vanguard, Stout Shield and Poor Man's Shield.
	flAttackDamage_Physical -= pTarget->GetModifierManager()->GetModifier_Constant_Highest( MODIFIER_PROPERTY_PHYSICAL_CONSTANT_BLOCK, pKV );


	if ( record->m_iDamageCategory == DOTA_DAMAGE_CATEGORY_ATTACK )
	{
		// Process Combat Type 
		float flProfiency = GetUnitCombatProficiency( GetCombatClass(), pTarget->GetCombatClass() );
		flAttackDamage_Physical *= flProfiency;
		flAttackDamage_Magical *= flProfiency;
		flAttackDamage_Composite *= flProfiency;
		flAttackDamage_Pure *= flProfiency;
	}

	// Reduce damage by armor
	flAttackDamage_Physical *= 1-GetArmorReductionForDamageType( pTarget, DAMAGE_TYPE_PHYSICAL);
	flAttackDamage_Magical *= 1-GetArmorReductionForDamageType( pTarget, DAMAGE_TYPE_MAGICAL);
	flAttackDamage_Composite *= ( 1 - GetArmorReductionForDamageType( pTarget, DAMAGE_TYPE_PHYSICAL)) * ( 1 - GetArmorReductionForDamageType( pTarget, DAMAGE_TYPE_MAGICAL ) );

	if ( record->m_iDamageCategory == DOTA_DAMAGE_CATEGORY_SPELL )
	{
		flAttackDamage_Magical *= GetModifierManager()->GetModifier_Percentage_Additive( MODIFIER_PROPERTY_INCOMING_SPELL_DAMAGE_PERCENTAGE, pKV );
	}

	flAttackDamage_Total = flAttackDamage_Physical + flAttackDamage_Magical + flAttackDamage_Composite + flAttackDamage_Pure;

	// Update the damage field for script access
	pKV->SetFloat( "damage", flAttackDamage_Physical );

	// Modify total damage taken by a percentage
	flAttackDamage_Total *= GetModifierManager()->GetModifier_Percentage_Additive( MODIFIER_PROPERTY_INCOMING_DAMAGE_PERCENTAGE, pKV );


	// 1- Apply Damage
	// 2- Proc Events
	// 3- Lifesteal
	// 4- Cleave

	if ( record->m_iDamageCategory == DOTA_DAMAGE_CATEGORY_ATTACK )
	{
		// Firing off followup events 
		GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_POST_ATTACK, pKV ); 
	}
	
	record->m_iDamage = flAttackDamage_Total;
	
	pKV->deleteThis();
}

// Start of attack animation
// Query Heroes [Check for stuff like evasion]
// 
// Create attack record
// 
// 

CDOTA_AttackRecord *CDOTA_BaseNPC::CreateAttackRecord( CBaseEntity *pTarget )
{
	CDOTA_BaseNPC *pTargetNPC = ToDOTABaseNPC( pTarget );

	if ( pTargetNPC == NULL )
		return NULL;

	CDOTA_AttackRecord *pRecord = GetAttackRecordsManager()->AddNewAttackRecord();
	pRecord->m_hSource = this;
	pRecord->m_hInflictor = this;
	pRecord->m_hTarget = pTarget;

//	bool bTerrainMiss = false;
//	bool bSourceMiss = false;

	//Check to see if the target evaded this attack.
	bool bEvaded = RandomFloat( 0, 100 ) <= pTargetNPC->GetModifierManager()->GetModifier_Constant_Highest( MODIFIER_PROPERTY_EVASION_CONSTANT );

	if ( bEvaded == true )
	{
		pRecord->m_iFailType = DOTA_ATTACK_RECORD_FAIL_TARGET_EVADED;
	}

	if ( pTargetNPC->InState( MODIFIER_STATE_INVULNERABLE )  )
	{
		pRecord->m_iFailType = DOTA_ATTACK_RECORD_FAIL_TARGET_INVULNERABLE;
	}

	pRecord->m_iDamageType = m_iAttackDamageType;
	pRecord->m_iDamage = GetAttackDamage();
	pRecord->m_bAttack = true;
	pRecord->m_bRangedAttack = IsRangedAttacker();
	
	ProcessAttackFrame( pRecord );

	return pRecord;
}

int CDOTA_BaseNPC::GetAttackDamage( void )
{
	return RandomInt( GetBaseDamageMin(), GetBaseDamageMax() );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::ShouldBeTargeted( void )
{
	// Check if any of our buffs should make us not be automatically targeted
	for ( int i = 0; i < GetModifierManager()->GetBuffCount(); i ++ )
	{
		CDOTA_Buff *pBuff = GetModifierManager()->GetBuffByIndex( i );

		ScriptVariant_t returnvalue;
		if ( pBuff )
		{
			// If any buff says we shouldn't be targeted, don't target
			if ( pBuff->ShouldTargetParent() == false )
				return false;
		}
	}

	return true;
}

void CDOTA_BaseNPC::ForceKill( void )
{
	CTakeDamageInfo info;

	info.SetDamage( m_iHealth * 2 );
	info.SetAttacker( this );
	info.SetInflictor( this );
	info.SetDamageType( DMG_GENERIC );
	
	TakeDamage( info );
}

int CDOTA_BaseNPC::OnTakeDamage( const CTakeDamageInfo &info )
{
	int iRet = BaseClass::OnTakeDamage( info );

	SetHealth( GetHealth() );

	return iRet;
}

void CDOTA_BaseNPC::Event_Killed( const CTakeDamageInfo &info )
{
	g_DOTAFogOfWarSystem.RemoveNPC( this );

	AddObstructionProperty( DOTA_OBSTRUCTION_PROPERTY_DEAD );

	if ( CanBecomeRagdoll() == false )
	{
		UTIL_SetSize(this, vec3_origin, vec3_origin );
		RemoveSolidFlags( FSOLID_NOT_SOLID );
	}

	if ( !(info.GetDamageCustom() & DOTA_DMG_REINCARNATE ) )
	{
		bool bIsHandOfMidas = false;
		if ( info.GetInflictor() )
		{
			CDOTABaseAbility *pAbility = dynamic_cast< CDOTABaseAbility * >( info.GetInflictor() );
			if ( pAbility && ( Q_stricmp( pAbility->GetAbilityName(), "item_hand_of_midas" ) == 0 ) )
			{
				bIsHandOfMidas = true;
			}
		}


		g_HeroList.DistributeRewardsForKill( this, ToDOTABaseNPC( info.GetAttacker() ), bIsHandOfMidas );
	}
	
	//Get rid of all buffs.
	GetModifierManager()->RemoveAllModifiers( DOTA_BUFF_REMOVE_ALL, true );

	SetContextThink( NULL, 0, DOTA_NPC_STATS_REGEN_THINK_CONTEXT );

	if ( m_hOnDeath )
	{
		ScriptVariant_t test;
		m_ScriptScope.Call( m_hOnDeath, &test, ToHScript( info.GetAttacker() ) );		
	}

	BaseClass::Event_Killed( info );

	VPhysicsDestroyObject();
}

//-----------------------------------------------------------------------------
// Purpose: Draw any debug text overlays
// Output : Current text offset from the top
//-----------------------------------------------------------------------------
int CDOTA_BaseNPC::DrawDebugTextOverlays(void) 
{
	int text_offset = BaseClass::DrawDebugTextOverlays();

	if (m_debugOverlays & OVERLAY_TEXT_BIT) 
	{
		char tempstr[512];
		int r = 255;
		int g = 255;
		int b = 255;
		
		if ( GetTeam() )
		{
			Q_snprintf(tempstr, sizeof(tempstr),"Team: %s", GetTeam()->GetName() );
			EntityText( text_offset, tempstr, 0,r,g,b);
		}
		text_offset++;	

		Q_snprintf(tempstr, sizeof(tempstr),"Health %d/%d\n", GetHealth(), GetMaxHealth() );
		EntityText( text_offset, tempstr, 0,r,0,0);	
		text_offset++;

		Q_snprintf(tempstr, sizeof(tempstr),"Mana %.2f/%.2f\n", GetMana(), GetMaxMana() );
		EntityText( text_offset, tempstr, 0,75,75,255);	
		text_offset++;

		Q_snprintf(tempstr, sizeof(tempstr),"HP Regen: %f - MP Regen: %f\n", GetHealthRegen(), (GetManaRegen() + GetStatsBasedManaRegen() ) * GetPercentageBasedManaRegen() + GetConstantBasedManaRegen());
		EntityText( text_offset, tempstr, 0,r,g,b);	
		text_offset++;

		Q_snprintf(tempstr, sizeof(tempstr),"Physical Armor: %f - Magical Armor: %f\n", GetPhysicalArmorValue(), GetMagicalArmorValue());
		EntityText( text_offset, tempstr, 0,r,g,b);	
		text_offset++;

		Q_snprintf(tempstr, sizeof(tempstr),"Move Speed: %f - Attack Per Second: %f\n", GetIdealSpeed(), GetTotalAttackPerSeconds());
		EntityText( text_offset, tempstr, 0,r,g,b);	
		text_offset++;
		
		Q_snprintf(tempstr, sizeof(tempstr),"Attack DMG MIN: %d - Attack DMG MAX: %d - Attack DMG Bonus: %f\n", GetBaseDamageMin(), GetBaseDamageMax(), GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE ) );
		EntityText( text_offset, tempstr, 0,r,g,b);	
		text_offset++;

		Q_snprintf(tempstr, sizeof(tempstr), "MODIFIERS (%d):\n",GetModifierManager()->GetBuffCount() );
		EntityText( text_offset, tempstr, 0, 125,255,255);	
		text_offset++;

		for ( int k = 0; k < GetModifierManager()->GetBuffCount(); k++ )
		{
			CDOTA_Buff *pBuff = GetModifierManager()->GetBuffByIndex( k );

			if ( pBuff )
			{
				Q_snprintf(tempstr, sizeof(tempstr),"%s\n", pBuff->GetName() );
				EntityText( text_offset, tempstr, 0, 125,255,255);	
				text_offset++;
			}
		}

		if ( dota_unit_debug_attack_range.GetBool() )
		{
			NDebugOverlay::Circle( GetAbsOrigin() + Vector( 0, 0, 1.0f ), QAngle( -90.0f, 0, 0 ), GetAttackRange(), 255, 0, 0, 0, true, 0.25f );
		}

		if ( dota_unit_debug_acquisition_range.GetBool() )
		{
			NDebugOverlay::Circle( GetAbsOrigin() + Vector( 0, 0, 1.0f ), QAngle( -90.0f, 0, 0 ), GetAcquisitionRange(), 0, 255, 0, 0, true, 0.25f );
		}

		if ( dota_unit_debug_vision_range.GetBool() )
		{
			NDebugOverlay::Circle( GetAbsOrigin() + Vector( 0, 0, 1.0f ), QAngle( -90.0f, 0, 0 ), GetDayTimeVisionRange(), 0, 255, 255, 0, true, 0.25f );
		}

		NDebugOverlay::Circle( GetAbsOrigin() + Vector( 0, 0, 1.0f ), QAngle( -90.0f, 0, 0 ), GetHullRadius(), 0, 0, 255, 0, false, 0.25f );
	}

	if (m_debugOverlays & OVERLAY_NPC_KILL_BIT) 
	{
		ForceKill();
		m_debugOverlays &= ~OVERLAY_NPC_KILL_BIT;
	}

	return text_offset;
}

void CDOTA_BaseNPC::UpdateMiniMapState( void )
{
	VPROF_BUDGET( "CDOTA_BaseNPC::UpdateMiniMapState", "DOTA" );

	float flDistance = (GetAbsOrigin() - m_vLastPositionSent).Length2DSqr();
	bool bShouldSend = m_flPositionUpdateTime <= gpGlobals->curtime || flDistance >= DOTA_NPC_POSITION_UPDATE_DISTANCE;
	float flSendTime = DOTA_NPC_POSITION_UPDATE_TIME;

	if ( IsHero() )
	{
		flSendTime = DOTA_NPC_POSITION_UPDATE_TIME * 0.5f;
	}
	
	if ( bShouldSend == true || IsAlive() == false )
	{
		CMinimapFilter filter( this );
		filter.AddMiniMapPlayers();

		UserMessageBegin( filter, "UpdateEntityPosition" );
			WRITE_BYTE( entindex() ); // player index as entity
			WRITE_SBITLONG( GetAbsOrigin().x/4, COORD_INTEGER_BITS-1 );
			WRITE_SBITLONG( GetAbsOrigin().y/4, COORD_INTEGER_BITS-1 );
			WRITE_BYTE( IsAlive() );
			WRITE_BYTE( IsHero() );
			WRITE_BYTE( GetTeamNumber() );
		MessageEnd();

		m_flPositionUpdateTime = gpGlobals->curtime + flSendTime;

		m_vLastPositionSent = GetAbsOrigin();
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::CreateAbilities( void )
{
	int nEmptySlot = 0;

	// Go through all the ability strings and find the appropriate ability entity.
	for ( int iAbility = 0; iAbility < DOTA_DEFAULT_MAX_NUMBER_ABILITIES; ++iAbility )
	{
		// Do we have an ability?
		if ( m_iszAbilityList[iAbility] == NULL_STRING )
			continue;

		if ( FindAbilityByName( STRING( m_iszAbilityList[iAbility] ) ) == NULL )
		{
			CDOTABaseAbility *pAbility = DOTA_CreateAbility( STRING( m_iszAbilityList[iAbility] ), this );
			if ( pAbility )
			{
				Assert( nEmptySlot < DOTA_DEFAULT_MAX_NUMBER_ABILITIES );
				m_hAbilities.Set( nEmptySlot, pAbility );
				pAbility->SetAbilityIndex( iAbility );
				++nEmptySlot;
			}
		}
	}
}

CDOTABaseAbility *CDOTA_BaseNPC::FindAbilityByName( const char *pAbilityName )
{
	for ( int i = 0; i < DOTA_DEFAULT_MAX_NUMBER_ABILITIES; i++ )
	{
		CDOTABaseAbility *pAbility = dynamic_cast<CDOTABaseAbility *>(m_hAbilities[i].Get());

		if( pAbility )
		{
			if ( Q_stristr( pAbilityName, pAbility->GetAbilityName() ) )
			{
				return pAbility;
			}
		}
	}

	return NULL;
}

CDOTABaseAbility *CDOTA_BaseNPC::GetAbilityByIndex( int iIndex )
{
	return dynamic_cast<CDOTABaseAbility*>( m_hAbilities[iIndex].Get() );
}

float CDOTA_BaseNPC::GetPhysicalArmorValue( void )
{
	return m_flPhysicalArmorValue + GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_PHYSICAL_ARMOR_BONUS );
}

float CDOTA_BaseNPC::GetMagicalArmorValue( void )
{
	return m_flMagicalArmorValue + GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_MAGICAL_ARMOR_BONUS );
}
float CDOTA_BaseNPC::GetConstantBasedManaRegen( void )
{
	float fConstantRegen = GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_MANA_REGEN_CONSTANT );
	float fPercentageRegen = GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_MANA_REGEN_TOTAL_PERCENTAGE ) / 100.0f;

	return fConstantRegen + ( fPercentageRegen * GetMaxMana() );
}

float CDOTA_BaseNPC::GetHealthRegen()
{
	float fConstantRegen = GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_HEALTH_REGEN_CONSTANT );
	float fPercentageRegen = GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_HEALTH_REGEN_PERCENTAGE ) / 100.0f;

	return m_flHealthRegen + fConstantRegen + ( fPercentageRegen * GetMaxHealth() );
}

float CDOTA_BaseNPC::GetPercentageBasedManaRegen( void )
{
	return GetModifierManager()->GetModifier_Percentage_Additive( MODIFIER_PROPERTY_MANA_REGEN_PERCENTAGE );
}


//-----------------------------------------------------------------------------------------------------
float CDOTA_BaseNPC::GetRangeToUnit( CDOTA_BaseNPC *pNPC )
{
	return (pNPC->GetAbsOrigin() - GetAbsOrigin()).Length2D() - pNPC->GetHullRadius();
}

//-----------------------------------------------------------------------------------------------------
bool CDOTA_BaseNPC::IsEntityInRange( CBaseEntity *pEntity, float flRange )
{
	CDOTA_BaseNPC *pNPC = ToDOTABaseNPC( pEntity );
	if ( pNPC )
	{
		return GetRangeToUnit( pNPC ) <= flRange;
	}
	else
	{
		return ( pEntity->GetAbsOrigin() - GetAbsOrigin() ).Length2D() <= flRange;
	}
}


bool CDOTA_BaseNPC::IsEnemyPriorityEqual( CDOTA_BaseNPC *pNPC1, CDOTA_BaseNPC *pNPC2 )
{
	Assert( pNPC1 && pNPC2 );

	const int nMyRel = GetUnitRelationshipClass();
	const int nRel1 = pNPC1->GetUnitRelationshipClass();
	const int nRel2 = pNPC2->GetUnitRelationshipClass();

	const bool bIsTower = ( nMyRel == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER );

	if ( nRel1 == nRel2 && !bIsTower )
		return true;

	if ( nMyRel == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_SIEGE )
	{
		if ( nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER ||
			nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_HERO ||
			nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_LOW_PRIORITY ||
			nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER ||
			nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_HERO ||
			nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_LOW_PRIORITY )
		{
			return false;
		}

		return true;
	}

	if ( nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_SIEGE ||
		nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER ||
		nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_LOW_PRIORITY ||
		nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_SIEGE ||
		nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER ||
		nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_LOW_PRIORITY )
	{
		return false;
	}

	if ( !bIsTower )
		return true;

	return pNPC1->IsAttacking( this ) == pNPC2->IsAttacking( this );
}


// Does pNPC1 have a higher enemy priority than pNPC2?
bool CDOTA_BaseNPC::IsEnemyPriorityGreater( CDOTA_BaseNPC *pNPC1, CDOTA_BaseNPC *pNPC2 )
{
	Assert( pNPC1 && pNPC2 );

	const int nMyRel = GetUnitRelationshipClass();
	const int nRel1 = pNPC1->GetUnitRelationshipClass();
	const int nRel2 = pNPC2->GetUnitRelationshipClass();

	const bool bIsTower = ( nMyRel == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER );

	if ( nRel1 == nRel2 && !bIsTower )
		return false;

	if ( nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_LOW_PRIORITY )
		return false;

	if ( nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_LOW_PRIORITY )
		return true;

	if ( nMyRel == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_SIEGE )
	{
		if ( nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_HERO )
			return false;

		if ( nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_HERO )
			return true;

		if ( nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER )
			return false;

		if ( nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER )
			return true;

		return false;
	}

	if ( nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER )
		return false;

	if ( nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER )
		return true;

	if ( nRel1 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_SIEGE )
		return false;

	if ( nRel2 == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_SIEGE )
		return true;

	if ( !bIsTower )
		return false;

	return pNPC1->IsAttacking( this ) && !pNPC2->IsAttacking( this );
}


bool CDOTA_BaseNPC::IsEnemyTopPriority( CDOTA_BaseNPC* pEnemy )
{
	Assert( pEnemy );

	const int nMyRel = GetUnitRelationshipClass();
	const int nHisRel = pEnemy->GetUnitRelationshipClass();

	if ( nMyRel == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_SIEGE )
	{
		return nHisRel == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER;
	}

	const bool bIsTower = ( nMyRel == DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER );

	return nHisRel != DOTA_NPC_UNIT_RELATIONSHIP_TYPE_SIEGE &&
		nHisRel != DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER &&
		nHisRel != DOTA_NPC_UNIT_RELATIONSHIP_TYPE_LOW_PRIORITY &&
		( !bIsTower || pEnemy->IsAttacking( this ) );
}


//-----------------------------------------------------------------------------------------------------
CDOTA_BaseNPC *CDOTA_BaseNPC::GetBestEnemy( float flRange )
{
	VPROF_BUDGET( "CDOTA_BaseNPC::GetBestEnemy", "DOTA" );

	if ( m_bHold || !IsAllowedToAttack() )
		return NULL;	

	CUtlVector< CDOTA_BaseNPC* > npcs;
	g_GridNav.GetNPCsInRange( GetAbsOrigin(), flRange, npcs );

	CDOTA_BaseNPC *pBestNPC = NULL;
	float flRangeOfBest = flRange;

	for ( int i = 0; i < npcs.Count(); ++i )
	{
		CDOTA_BaseNPC* npc = npcs[ i ];

		// GetBestEnemy will not select friendly units to deny.
		if ( GetTeamNumber() == npc->GetTeamNumber() )
			continue;

		if ( !CanAttack( npc ) )
			continue;

		const float flRangeToNPC = GetRangeToUnit( npc );

		if( pBestNPC )
		{
			if ( IsEnemyPriorityGreater( pBestNPC, npc ) ) // This npc has lower priority, disregard
				continue;

			if ( IsEnemyPriorityEqual( npc, pBestNPC ) && flRangeToNPC >= flRangeOfBest ) // Is this npc same priority and further away?
				continue;
		}

		pBestNPC = npc;
		flRangeOfBest = flRangeToNPC;						
	}

	return pBestNPC;
}


//-----------------------------------------------------------------------------------------------------
// return true if this bot is debugging any of the given types
bool CDOTA_BaseNPC::IsDebugging( unsigned int type ) const
{
	bool value = BaseClass::IsDebugging( type );

	if ( m_debugOverlays & OVERLAY_NPC_SELECTED_BIT )
	{
		return value;
	}

	return false;

}

//-----------------------------------------------------------------------------
// Purpose: Add a new buff to the modifier
//-----------------------------------------------------------------------------
CDOTA_Buff *CDOTA_BaseNPC::AddNewModifier( CBaseEntity *pCaster, CBaseEntity *pAbility, const char *pszScriptName, KeyValues *pKV )
{
	return GetModifierManager()->AddNewModifier( pCaster, pAbility, pszScriptName, pKV );
}

//-----------------------------------------------------------------------------
// Purpose: Removes a modifier by name
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::RemoveModifierByName( const char *pszScriptName )
{
	GetModifierManager()->RemoveModifierByName( pszScriptName );
}

//-----------------------------------------------------------------------------
// Purpose: Finds a modifier by name
//-----------------------------------------------------------------------------
CDOTA_Buff *CDOTA_BaseNPC::FindModifierByName( const char *pszScriptName )
{
	return GetModifierManager()->FindModifierByName( pszScriptName );
}

//-----------------------------------------------------------------------------
// Purpose: Adds a condition
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::AddState( int nState )
{
	Assert( nState >= 0 && nState < MODIFIER_STATE_LAST );

	int iPrevState = m_nUnitState;
	m_nUnitState |= (1<<nState);

	if ( iPrevState != m_nUnitState )
	{
		KeyValues *pKV = new KeyValues( "OnStateChanged" );

		pKV->SetPtr( "unit", this );
		pKV->SetInt( "state_on", nState );

		FireModifierEvent( MODIFIER_EVENT_ON_STATE_CHANGED, pKV );

		pKV->deleteThis();
	}

	//OnConditionAdded( nCond );
}

//-----------------------------------------------------------------------------
// Purpose: Forcibly remove a condition
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::RemoveState( int nState )
{
	Assert( nState >= 0 && nState < MODIFIER_STATE_LAST );

	int iPrevState = m_nUnitState;
	m_nUnitState &= ~(1<<nState);

	if ( iPrevState != m_nUnitState )
	{
		KeyValues *pKV = new KeyValues( "OnStateChanged" );

		pKV->SetPtr( "unit", this );
		pKV->SetInt( "state_off", nState );

		FireModifierEvent( MODIFIER_EVENT_ON_STATE_CHANGED, pKV );

		pKV->deleteThis();
	}

	//OnConditionRemoved( nCond );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::InState( int nState )
{
	Assert( nState >= 0 && nState < MODIFIER_STATE_LAST );

	return ( ( m_nUnitState & (1<<nState) ) != 0 );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::SetHold( void )
{
	SetDestinationPosition( GetAbsOrigin(), NULL, false );

	m_bHold = true;
	SetTarget( NULL );
}

bool CDOTA_BaseNPC::CanUnitBeSeenByMyTeam( CDOTA_BaseNPC *pNPC )
{
	return g_DOTAFogOfWarSystem.CanBeSeenByTeam( pNPC, GetTeamNumber() );
}

bool CDOTA_BaseNPC::CanBeSeenByTeam( int iTeam )
{
	if ( iTeam == GetTeamNumber() )
		return true;

	return ( GetTeamVisibilityTag() & ( 1 << iTeam ) ) == ( 1 << iTeam );
}


static bool g_bIsAIOrdering = false;

void DOTA_ReportInvalidOrder( int nOrderID )
{
	if ( !developer.GetBool() ) // Only log invalid order messages for developers
		return;

	if ( !g_bIsAIOrdering )
	{
		Msg( "Server received invalid order (%d). %s\n", nOrderID, g_DOTAInvalidOrderText[ nOrderID ] );
	}
	else
	{
		Msg( "AI executed invalid order (%d). %s\n", nOrderID, g_DOTAInvalidOrderText[ nOrderID ] );
	}
}

// An nPlayerIndex of -1 indicates no need to validate the player
void DOTA_ExecuteOrders( CUnitOrders &orders, int nPlayerIndex )
{
	g_bIsAIOrdering = ( nPlayerIndex == -1 );

	// Get ability if specified
	CDOTABaseAbility *pAbility = NULL;
	if ( orders.m_nAbilityIndex > 0 )
	{
		pAbility = dynamic_cast< CDOTABaseAbility* >( UTIL_EntityByIndex( orders.m_nAbilityIndex ) );
		if ( pAbility == NULL )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_BAD_ABILITY_ENTITY );
			return;
		}
	}

	// Certain orders require an ability
	switch ( orders.m_nOrderType )
	{
	case DOTA_UNIT_ORDER_CAST_POSITION:
	case DOTA_UNIT_ORDER_TRAIN_ABILITY:
	case DOTA_UNIT_ORDER_DROP_ITEM:
	case DOTA_UNIT_ORDER_MOVE_ITEM:
	case DOTA_UNIT_ORDER_SELL_ITEM:
	case DOTA_UNIT_ORDER_CAST_TARGET:
	case DOTA_UNIT_ORDER_CAST_NO_TARGET:
		if ( pAbility == NULL )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_ABILITY_REQUIRED );
			return;
		}
	}

	// Test for a valid tree if ability must target one
	CDOTA_Tree *pTargetTree = NULL;
	if ( pAbility && pAbility->GetUnitTargetType() == DOTA_UNIT_TARGET_TREE )
	{
		int nNumBinaryObjects = g_CDOTA_BinaryObjectSystem.GetNumBinaryObjects();
		if ( orders.m_nTargetIndex < 0 || orders.m_nTargetIndex >= nNumBinaryObjects )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_TARGET_TREE_INDEX_OUT_OF_RANGE );
			return;

		}

		CDOTA_BinaryObject *pBinaryObject = g_CDOTA_BinaryObjectSystem.GetBinaryObject( orders.m_nTargetIndex );
		Assert( dynamic_cast< CDOTA_Tree* >( pBinaryObject ) ); // Trees are currently the only binary objects in dota.
		pTargetTree = static_cast< CDOTA_Tree* >( pBinaryObject );
	}

	// Certain orders require a target NPC
	CDOTA_BaseNPC *pTargetNPC = NULL;		
	switch ( orders.m_nOrderType )
	{
	case DOTA_UNIT_ORDER_CAST_TARGET:
		if ( pTargetTree ) // Don't need a target NPC if we already have a tree target
			break;
	case DOTA_UNIT_ORDER_MOVE_TO_TARGET:
	case DOTA_UNIT_ORDER_ATTACK_TARGET:
		if ( orders.m_nTargetIndex < 0 || orders.m_nTargetIndex >= MAX_EDICTS )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_TARGET_ENTITY_INDEX_OUT_OF_RANGE );
			return;
		}
		pTargetNPC = ToDOTABaseNPC( UTIL_EntityByIndex( orders.m_nTargetIndex ) );
		if ( !pTargetNPC )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_NPC_TARGET_REQUIRED );
			return;
		}
	}

	// Certain orders require an item ability
	CDOTA_Item *pItem = NULL;
	switch ( orders.m_nOrderType )
	{
	case DOTA_UNIT_ORDER_DROP_ITEM:
	case DOTA_UNIT_ORDER_MOVE_ITEM:
	case DOTA_UNIT_ORDER_SELL_ITEM:
		pItem = dynamic_cast< CDOTA_Item* >( pAbility );
		if ( !pItem )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_ABILITY_NOT_AN_ITEM );
			return;
		}
	}

	// Certain orders require the ability to have enough mana and be off cooldown
	switch ( orders.m_nOrderType )
	{
	case DOTA_UNIT_ORDER_CAST_POSITION:
		// Toggling an ability off ignores manacost/cooldown
		if ( pAbility->GetBehavior() & DOTA_ABILITY_BEHAVIOR_TOGGLE && pAbility->GetToggleState() )
			break;
	case DOTA_UNIT_ORDER_CAST_TARGET:
	case DOTA_UNIT_ORDER_CAST_NO_TARGET:
		if ( !pAbility->IsOwnersManaEnough() )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_NOT_ENOUGH_MANA );
			return;
		}
		if ( !pAbility->IsCooldownReady() )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_COOLDOWN_NOT_EXPIRED );
			return;
		}
	}

	// If casting, make sure the ability is castable
	switch (orders.m_nOrderType )
	{
	case DOTA_UNIT_ORDER_CAST_POSITION:
	case DOTA_UNIT_ORDER_CAST_TARGET:
	case DOTA_UNIT_ORDER_CAST_NO_TARGET:
		if ( pAbility->GetBehavior() & DOTA_ABILITY_BEHAVIOR_PASSIVE )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_CANT_CAST_PASSIVE_ABILITY );
			return;
		}
		if ( pAbility->GetLevel() == 0 && !pAbility->IsItem() )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_ABILITY_NOT_LEARNED );
			return;
		}
	}

	// The network code (ReadBitVec3Coord) assures us that the incoming position has valid floats.
	Assert( orders.m_vPosition.IsValid() );

	// Iterate the units
	for ( int i = 0; i < orders.m_nUnits.Count(); i++ )
	{
		CDOTA_BaseNPC *pUnit = ToDOTABaseNPC( UTIL_EntityByIndex( orders.m_nUnits[i]) );
		
		// Ensure a unit was found
		if ( pUnit == NULL )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_UNIT_IS_NOT_NPC );
			continue;
		}

		// Ensure this unit can be controlled by the player
		if ( !g_bIsAIOrdering && !pUnit->IsControllableByPlayer( nPlayerIndex ) )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_NOT_CONTROLLABLE_BY_PLAYER );
			continue;
		}

		// Ensure any specified ability is owned by the unit
		if ( pAbility && pAbility->GetOwnerEntity() != pUnit )
		{
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_ABILITY_NOT_OWNED_BY_UNIT );
			continue;
		}

		// Certain orders cannot be executed while we are in the middle of an ability's action phase.
		if ( pUnit->m_bIgnoreMoveCommands )
		{
			switch( orders.m_nOrderType )
			{
			case DOTA_UNIT_ORDER_CAST_NO_TARGET:
				if ( ( pAbility->GetBehavior() & DOTA_ABILITY_BEHAVIOR_TOGGLE ) != 0 ) // Toggled abilities can be used during the action phase
					break;
			case DOTA_UNIT_ORDER_MOVE_TO_POSITION:
			case DOTA_UNIT_ORDER_MOVE_TO_TARGET:
			case DOTA_UNIT_ORDER_ATTACK_MOVE:
			case DOTA_UNIT_ORDER_ATTACK_TARGET:
			case DOTA_UNIT_ORDER_CAST_POSITION:
			case DOTA_UNIT_ORDER_CAST_TARGET:
			case DOTA_UNIT_ORDER_DROP_ITEM:
			case DOTA_UNIT_ORDER_PICKUP_ITEM:
				pUnit->SetQueuedOrders( orders );
				continue;
			};
		}

		switch( orders.m_nOrderType )
		{

		case DOTA_UNIT_ORDER_MOVE_TO_POSITION:
			pUnit->SetDestinationPosition( orders.m_vPosition, NULL, false );
			break;

		case DOTA_UNIT_ORDER_MOVE_TO_TARGET:
			pUnit->SetDestinationPosition( orders.m_vPosition, pTargetNPC, true );
			break;

		case DOTA_UNIT_ORDER_ATTACK_MOVE:
			pUnit->SetDestinationPosition( orders.m_vPosition, NULL, true );
			break;

		case DOTA_UNIT_ORDER_ATTACK_TARGET:
			pUnit->SetDestinationPosition( orders.m_vPosition, pTargetNPC, false, true );
			break;

		case DOTA_UNIT_ORDER_CAST_POSITION:
			pUnit->CastAbilityOnPosition( orders.m_vPosition, pAbility );
			break;

		case DOTA_UNIT_ORDER_CAST_TARGET:
			if ( pTargetTree )
			{
				pUnit->CastAbilityOnTarget( pTargetTree, pAbility );
			}
			else // Casting on an NPC
			{
				pUnit->CastAbilityOnTarget( pTargetNPC, pAbility );
			}
			break;

		case DOTA_UNIT_ORDER_CAST_NO_TARGET:
			{
				Vector vCastPos = pUnit->GetAbsOrigin() + pUnit->ScriptGetForward() * pUnit->GetHullRadius();

				pUnit->CastAbilityOnPosition( vCastPos, pAbility );
			}
			break;

		case DOTA_UNIT_ORDER_HOLD_POSITION:
			pUnit->SetHold();
			break;

		case DOTA_UNIT_ORDER_TRAIN_ABILITY:
			{
				if ( !pAbility->CanAbilityBeUpgraded() )
				{
					DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_ABILITY_CANT_BE_UPGRADED );
					continue;
				}

				CDOTA_BaseNPC_Hero *pHero = ToDOTABaseNPCHero( pUnit );
				Assert( pHero ); // Since ability can be upgraded, it must be owned by a hero

				if ( pHero->GetAbilityPoints() <= 0 )
				{
					DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_NO_POINTS_FOR_ABILITY_UPGRADE );
					continue;
				}

				pHero->UpgradeAbility( pAbility );
			}
			break;

		case DOTA_UNIT_ORDER_DROP_ITEM:
			pUnit->DropItemAtPosition( orders.m_vPosition, pItem );
			break;

		case DOTA_UNIT_ORDER_PICKUP_ITEM:
			{
				if ( orders.m_nTargetIndex < 0 || orders.m_nTargetIndex >= MAX_EDICTS )
				{
					DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_TARGET_ENTITY_INDEX_OUT_OF_RANGE );
					return;
				}

				CDOTA_Item_Physical *pPhysicalItem = dynamic_cast< CDOTA_Item_Physical* >( UTIL_EntityByIndex( orders.m_nTargetIndex ) );
				if ( !pPhysicalItem )
				{
					DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_PHYSICAL_ITEM_TARGET_REQUIRED );
					continue;
				}
				pUnit->PickupDroppedItem( pPhysicalItem );
			}
			break;

		case DOTA_UNIT_ORDER_SELL_ITEM:
			pUnit->SellItem( pItem );
			break;

		case DOTA_UNIT_ORDER_MOVE_ITEM:
			pUnit->GetInventory()->MoveItem( pItem, orders.m_nTargetIndex );
			break;

		default:
			DOTA_ReportInvalidOrder( DOTA_INVALID_ORDER_UNRECOGNIZED_ORDER );
		}
	}
}

extern bool ParseKeyvalue( void *pObject, typedescription_t *pFields, int iNumFields, const char *szKeyName, const char *szValue );

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC::LoadUnitsFile()
{
//	if ( IsHero() )
		//return false;

	// Create a key values buffer and load the heroes file.
	KeyValues *pKV = DOTAGameRules()->GetUnitsKeyValues();
	if ( !pKV )
		return false;

	// Debug.
	DevMsg( 2, "Loading unit...%s\n", GetUnitName() );

	// Get the file version.
	int nVersion = pKV->GetInt( "Version", 0 );

	// Load the base hero data.
//	LoadNPCData( nVersion, pKV->FindKey( "npc_dota_units_base" ), NULL );

	if ( GetUnitName() != NULL)
	{
		CDotaDict *pDict = NULL;
		LoadNPCData( nVersion, pKV->FindKey( GetUnitName() ), pDict );
	}

	// Successful.
	DevMsg( 2, "...done!\n" );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : nVersion - 
//			*pKV - 
//			*pDict - 
// Output : Returns true on success, false on failure
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::LoadNPCData( int nVersion, KeyValues *pKV, CDotaDict *pDict )
{
	// Add keys and values to the variables found in the data description.
	for ( KeyValues *pKeyValue = pKV->GetFirstSubKey(); pKeyValue != NULL; pKeyValue = pKeyValue->GetNextKey() )
	{
		// Get the data description.
		for ( datamap_t *pDataMap = GetDataDescMap(); pDataMap != NULL; pDataMap = pDataMap->baseMap )
		{
			if ( ParseKeyvalue( this, pDataMap->dataDesc, pDataMap->dataNumFields, pKeyValue->GetName(), pKeyValue->GetString() ) )
			{
				DevMsg( 2, "Key: %s Value: %s\n", pKeyValue->GetName(), pKeyValue->GetString() );
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC::ClearAbilities()
{
	for ( int iAbility = 0; iAbility < DOTA_DEFAULT_MAX_NUMBER_ABILITIES; ++iAbility )
	{
		m_iszAbilityList[iAbility] = NULL_STRING;
	}
}

//-----------------------------------------------------------------------------

CRagdollProp *CDOTA_BaseNPC::CreateRagdollProp()
{
	CTakeDamageInfo	info;
	info.SetDamageType( DMG_GENERIC );
	info.SetDamageForce( Vector( 0, 0 , 0) );
	info.SetDamagePosition( WorldSpaceCenter() );

	CRagdollProp *pRagdollProp = (CRagdollProp*) CreateServerRagdoll( this, 0, info, COLLISION_GROUP_NONE );
	if ( pRagdollProp )
	{
		pRagdollProp->DisableAutoFade();
		pRagdollProp->SetThink( NULL );
		pRagdollProp->SetUnragdoll( this );
	}			
	
	return pRagdollProp;
}

HSCRIPT CDOTA_BaseNPC::ScriptCreateRagdollProp()
{
	return ToHScript( CreateRagdollProp() );
}

//-----------------------------------------------------------------------------

CRagdollProp *CDOTA_BaseNPC::CreateRagdollPropAttached( CBaseAnimating *pAttachToEntity, int iAttachToEntityBone, int iRagdollBone )
{
	CTakeDamageInfo	info;
	info.SetDamageType( DMG_GENERIC );
	info.SetDamageForce( Vector( 0, 0 , 0) );
	info.SetDamagePosition( WorldSpaceCenter() );

	CRagdollProp *pProp = NULL;

	IPhysicsObject *pPhysObj = pAttachToEntity->VPhysicsGetObject();
	if ( pPhysObj )
	{
		//pProp = (CRagdollProp*) CreateServerRagdollAttached( this, vec3_origin, -1, COLLISION_GROUP_NONE, VPhysicsGetObject(), this, 0, GetAbsOrigin(), 0, vec3_origin );
		//pProp = (CRagdollProp*) CreateServerRagdollAttached( this, vec3_origin, -1, COLLISION_GROUP_NONE, pPhysObj, pAttachToEntity, 0, pAttachToEntity->GetAbsOrigin(), 0, vec3_origin );
		pProp = (CRagdollProp*) CreateServerRagdollAttached( this, vec3_origin, -1, COLLISION_GROUP_NONE, pPhysObj, pAttachToEntity, iAttachToEntityBone, pAttachToEntity->GetAbsOrigin(), iRagdollBone, vec3_origin );
		if ( pProp )
		{
			pProp->DisableAutoFade();
			pProp->SetThink( NULL );
			pProp->SetUnragdoll( this );
		}			
	}

	return pProp;
}

HSCRIPT CDOTA_BaseNPC::ScriptCreateRagdollPropAttached( HSCRIPT hAttachToEntity, int iAttachToEntityBone, int iRagdollBone )
{
	return ToHScript( CreateRagdollPropAttached( (CBaseAnimating *)ToEnt( hAttachToEntity ), iAttachToEntityBone, iRagdollBone ) );
}

//-----------------------------------------------------------------------------

void CDOTA_BaseNPC::ScriptSetHidden( bool bHidden )
{
	if ( bHidden )
	{
		SetEffects( EF_NODRAW );
	}
	else
	{
		RemoveEffects( EF_NODRAW );
	}
}
void CDOTA_BaseNPC::ScriptSetAnimation( int iActivity )
{
	GetBodyInterface()->StartAnimation( (Activity) iActivity );
}

void CDOTA_BaseNPC::ScriptAddGesture( int iActivity )
{
	RestartGesture( (Activity)iActivity );
}

void CDOTA_BaseNPC::ScriptAddGestureByName( const char *pName)
{
	RestartGesture( (Activity)ActivityList_IndexForName( pName ) );
}

void CDOTA_BaseNPC::ScriptAddGestureWeighted( int iActivity, float fWeight )
{
	int idx = AddGesture( (Activity)iActivity );
	SetLayerWeight( idx, fWeight );
}

void CDOTA_BaseNPC::ScriptRemoveGesture( int iActivity )
{
	RemoveGesture( (Activity)iActivity );
}

int GetEnemyTeam( int iTeam )
{
	if ( iTeam == DOTA_TEAM_GOODGUYS )
		return DOTA_TEAM_BADGUYS;

	return DOTA_TEAM_GOODGUYS;
}

void CDOTA_BaseNPC::MakeVisibleToEnemyTeam( float flDuration )
{
	int iTeam = GetEnemyTeam( GetTeamNumber() );

	g_DOTAFogOfWarSystem.AddTempViewer( iTeam, GetAbsOrigin(), MAX( 10.0f, BoundingRadius2D() ), flDuration );
}

void CDOTA_BaseNPC::GainedModifier( CDOTA_Buff *pBuff )
{
	g_DOTAActiveModifiers.AddModifierToList( GetModifierManager() );
}

void CDOTA_BaseNPC::LostModifier( CDOTA_Buff *pBuff )
{
	if ( GetModifierManager()->GetBuffCount() == 0 )
	{
		g_DOTAActiveModifiers.RemoveModifierFromList( GetModifierManager() );
	}
}

int CDOTA_BaseNPC::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	if ( m_bSentToClients == false )
	{
		m_bSentToClients = true;
		return FL_EDICT_ALWAYS;
	}

	return BaseClass::ShouldTransmit( pInfo );
}