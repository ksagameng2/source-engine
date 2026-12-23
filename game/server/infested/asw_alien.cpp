#include "cbase.h"
#include "asw_alien.h"
#include "asw_ai_senses.h"
#include "asw_game_resource.h"
#include "asw_gamerules.h"
#include "asw_mission_manager.h"
#include "asw_marine_resource.h"
#include "asw_marine.h"
#include "asw_trace_filter_melee.h"
#include "asw_spawner.h"
#include "ai_waypoint.h"
#include "ai_moveprobe.h"
#include "asw_fx_shared.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"
#include "EntityFlame.h"
#include "asw_util_shared.h"
#include "asw_burning.h"
#include "asw_door.h"
#include "asw_gamestats.h"
#include "asw_director.h"
#include "asw_physics_prop_statue.h"
#include "asw_steam_items.h"
#include "asw_npc_group.h"
#include "asw_alien_names.h"
#include "te_effect_dispatch.h"
#include "point_template.h"
#include "asw_loot_manager.h"
#include "asw_weapon.h"
#include "asw_player.h"
#include "asw_ai_behavior.h"
#include "ai_memory.h"
#include "asw_melee_system.h"
#include "asw_ai_behavior_combat_stun.h"
#include "asw_ai_behavior_sleep.h"
#include "asw_npc_data.h"
#include "global_event_log.h"
#include "asw_game_resource.h"
#include "asw_ai_behavior_protect.h"
#include "asw_ai_behavior_flinch.h"
#include "asw_missile_round_shared.h"
#include "particle_parse.h"
#include "particles/particles.h"
#include "te_effect_dispatch.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar ai_show_hull_attacks;
extern ConVar ai_efficiency_override;
extern ConVar ai_frametime_limit;
extern ConVar ai_use_think_optimizations;
extern ConVar ai_use_efficiency;
extern ConVar showhitlocation;
extern ConVar asw_stun_grenade_time;
extern ConVar asw_drone_zig_zagging;
extern ConVar asw_draw_awake_ai;
extern ConVar asw_money;
extern ConVar asw_director_horde_chance;
extern ConVar asw_difficulty_alien_damage_step;
extern ConVar asw_debug_alien_damage;
extern ConVar asw_horde_debug;
ConVar asw_debug_npcs( "asw_debug_npcs", "0", FCVAR_NONE, "Enables debug overlays for various NPCs when built in debug mode" );


// asw - how much extra damage to do to burning aliens
ConVar asw_fire_alien_damage_scale("asw_fire_alien_damage_scale", "3.0", FCVAR_CHEAT );
ConVar asw_alien_speed_scale_easy("asw_alien_speed_scale_easy", "1.0");
ConVar asw_alien_speed_scale_normal("asw_alien_speed_scale_normal", "1.0");
ConVar asw_alien_speed_scale_hard("asw_alien_speed_scale_hard", "1.0");
ConVar asw_alien_speed_scale_insane("asw_alien_speed_scale_insane", "1.1");
ConVar asw_alien_hurt_speed("asw_alien_hurt_speed", "0.5", FCVAR_CHEAT, "Fraction of speed to use when the alien is hurt after being shot");
ConVar asw_drop_money("asw_drop_money", "1", FCVAR_CHEAT, "Do aliens drop money?");
ConVar asw_drone_hurl_chance( "asw_drone_hurl_chance", "0.66666666666666", FCVAR_NONE, "Chance that an alien killed by explosives will hurl towards the camera." );
ConVar asw_drone_hurl_interval( "asw_drone_hurl_interval", "10", FCVAR_NONE, "Minimum number of seconds that must pass between alien bodies flung at camera." );
ConVar asw_npc_bounds_check( "asw_npc_bounds_check", "0", FCVAR_NONE, "Reports npc bounds that go below the floor" );

// soft alien collision
ConVar asw_springcol( "asw_springcol", "1", FCVAR_CHEAT, "Use soft alien collision" );
ConVar asw_springcol_push_cap( "asw_springcol_push_cap", "33.0", FCVAR_CHEAT, "Cap on the total push vector" );
ConVar asw_springcol_core( "asw_springcol_core", "0.33", FCVAR_CHEAT, "Fraction of the alien's pushaway radius that is a solid capped core" );
ConVar asw_springcol_radius( "asw_springcol_radius", "50.0", FCVAR_CHEAT, "Radius of the alien's pushaway cylinder" );
ConVar asw_springcol_force_scale( "asw_springcol_force_scale", "3.0", FCVAR_CHEAT, "Multiplier for each individual push force" );
ConVar asw_springcol_debug( "asw_springcol_debug", "0", FCVAR_CHEAT, "Display the direction of the pushaway vector. Set to entity index or -1 to show all." );

// Threat configuration
ConVar asw_ai_threat_switch_debounce( "asw_ai_threat_switch_debounce", "0.75", FCVAR_CHEAT, "Don't switch threat targets more than once in this time" );
ConVar asw_ai_threat_debug( "asw_ai_threat_debug", "0", FCVAR_CHEAT, "Threat debugging information" );
ConVar asw_ai_threat( "asw_ai_threat", "1", FCVAR_CHEAT, "Enable new threat system" );
ConVar asw_ai_threat_spread_radius( "asw_ai_threat_spread_radius", "128.0f", FCVAR_CHEAT, "Threat will spread in this range around damaged targets" );
ConVar asw_ai_threat_sense_radius( "asw_ai_threat_sense_radius", "192.0", FCVAR_CHEAT, "Radius around which aliens will sense for threatening behavior");
static const float ASW_AI_THREAT_SENSE_INTERVAL = 1.0f;

static const float ASW_AI_THREAT_BASE = 10.0f; // A base amount of threat, enough to prioritize a target over other targets that aren't doing anything
static const float ASW_AI_THREAT_BASE_PREFER = 20.0f; // A higher base amount of threat, to prioritize interesting targets (e.g. marines charging up an attack)

int CASW_Alien::sm_nCombatStunBuffID = INVALID_BUFF_ID - 1;
float CASW_Alien::sm_flLastHurlTime = 0;

int AE_WEAK_FRONT;
int AE_WEAK_FRONT_END;
int AE_WEAK_BEHIND;
int AE_WEAK_BEHIND_END;

LINK_ENTITY_TO_CLASS( asw_alien, CASW_Alien );

IMPLEMENT_SERVERCLASS_ST(CASW_Alien, DT_ASW_Alien)
	// test
	//SendPropExclude( "DT_ServerAnimationData" , "m_flCycle" ),
	SendPropBool( SENDINFO(m_bElectroStunned) ),// not using ElectroStunned
	SendPropBool( SENDINFO(m_bElectroShockSmall) ),
	SendPropBool( SENDINFO(m_bElectroShockBig) ),
	SendPropBool( SENDINFO(m_bOnFire) ),
	SendPropBool( SENDINFO(m_bScreaming) ),
	SendPropInt( SENDINFO(m_nDeathStyle), CASW_Alien::kDEATHSTYLE_NUM_TRANSMIT_BITS , SPROP_UNSIGNED ),
	SendPropInt( SENDINFO(m_iAlienQuality) ),
	SendPropInt( SENDINFO(m_iHealth), 16 ),			// Todo: Look into making this unsigned.
	SendPropInt( SENDINFO(m_iMaxHealth), 16 ),
	SendPropInt( SENDINFO( m_iAlienNameIndex ) ),
	SendPropInt( SENDINFO( m_iLevel ) ),
	SendPropEHandle( SENDINFO( m_hLastDamageInflictor ) ),
	SendPropBool( SENDINFO( m_bWeakFront ) ),
	SendPropBool( SENDINFO( m_bWeakBehind ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Alien )
	DEFINE_KEYFIELD( m_bVisibleWhenAsleep, FIELD_BOOLEAN, "visiblewhenasleep" ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"BreakWaitForScript", InputBreakWaitForScript ),
	DEFINE_FIELD(m_bElectroStunned, FIELD_BOOLEAN),//not using ElectroStunned
	
	DEFINE_FIELD(m_bElectroShockSmall, FIELD_BOOLEAN),
	DEFINE_FIELD(m_flElectroShockSmallTime, FIELD_TIME),
	DEFINE_FIELD(m_bElectroShockBig, FIELD_BOOLEAN),
	DEFINE_FIELD(m_flElectroShockBigTime, FIELD_TIME),
	
	//DEFINE_FIELD(m_bPerformingZigZag, FIELD_BOOLEAN),	// don't store this, let the zig zag be cleared each time	
	//DEFINE_FIELD(m_bRunAtChasingPathEnds, FIELD_BOOLEAN), // no need to store currently, it's always true form constructor
	DEFINE_FIELD(m_flSlowFactor, FIELD_FLOAT),
	DEFINE_FIELD(m_fNextPainSound, FIELD_FLOAT),
	DEFINE_FIELD(m_fHurtSlowMoveTime, FIELD_TIME),

	//								m_ActBusyBehavior (auto saved by AI)	
	DEFINE_FIELD( m_bFromSpawner, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hSpawner, FIELD_EHANDLE ),
	DEFINE_FIELD( m_fLastSleepCheckTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_bOnFire, FIELD_BOOLEAN ),	
	DEFINE_FIELD( m_iNumASWOrderRetries, FIELD_INTEGER ),
	DEFINE_FIELD( m_bTargetPainted, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flTargetPaintDamageScale, FIELD_FLOAT ),
	DEFINE_FIELD( m_flHealthDegenerationAccumulator, FIELD_FLOAT ),
	DEFINE_FIELD( m_flHealthDegenerationTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flLastThinkTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_bDamagedByMarine, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_nSpawnType, FIELD_INTEGER ),
	DEFINE_FIELD( m_bWeakFront, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bWeakBehind, FIELD_BOOLEAN ),

	// soft alien collision
	DEFINE_FIELD( m_vecLastPushAwayOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecLastPush, FIELD_VECTOR ),
	DEFINE_FIELD( m_bPushed, FIELD_BOOLEAN ),

	// VScript - General Keyfields.
	DEFINE_KEYFIELD( m_nSpeedWalk,	FIELD_INTEGER, "SpeedWalk" ),
	DEFINE_KEYFIELD( m_nSpeedRun,	FIELD_INTEGER, "SpeedRun" ),
	DEFINE_KEYFIELD( m_nExperience, FIELD_INTEGER, "Experience" ),
	DEFINE_KEYFIELD( m_nSpawnPoints, FIELD_INTEGER, "SpawnPoints" ),
	DEFINE_KEYFIELD( m_iLevel,		FIELD_INTEGER, "Level" ),
	DEFINE_KEYFIELD( m_nTargetSlotType,	FIELD_INTEGER, "TargetSlotType" ),

	// Spawn
	DEFINE_KEYFIELD( m_iStartBurrowed, FIELD_INTEGER, "startburrowed" ),

	// VScript - Visual Keyfields.
	DEFINE_KEYFIELD( m_nBodyPart, FIELD_INTEGER, "ModelBodyPart" ),	
	
	// VScript - Capabilties.
	DEFINE_KEYFIELD( m_fScriptCapabilities, FIELD_INTEGER, "Capabilities" ),

	// VScript - Sounds.
	DEFINE_KEYFIELD( m_PainSound,		FIELD_SOUNDNAME, "PainSound" ),
	DEFINE_KEYFIELD( m_PainSoundCrit,	FIELD_SOUNDNAME, "PainSoundCrit" ),
	DEFINE_KEYFIELD( m_DeathSound,		FIELD_SOUNDNAME, "DeathSound" ),
	DEFINE_KEYFIELD( m_DeathSoundCrit,	FIELD_SOUNDNAME, "DeathSoundCrit" ),
	//m_Key_MessageSound
	
END_DATADESC()

BEGIN_ENT_SCRIPTDESC( CASW_Alien, CBaseAnimating, "asw_alien" )
DEFINE_SCRIPTFUNC_NAMED( FromScript_GetSkill, "GetSkill", "Get player's skill." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_GetDifficulty, "GetDifficulty", "Get mission difficulty." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_GetStartingMarines, "GetStartingMarines", "Get number of marines that entered this mission." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_GetAlienQuality, "GetAlienQuality", "Gets quality level of this NPC." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_AddBehavior, "AddBehavior", "Adds a behavior to the AI System." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_UpdateBehaviorParameter, "SetBehaviorParameter", "Sets a behavior parameter." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_AddAnimEvent, "AddAnimEvent", "Registers an anim event." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_AddBehaviorEvent, "AddBehaviorEvent", "Adds a behavior event with an anim event." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_AddBehaviorParam, "AddBehaviorParam", "Adds a behavior parameter with a default value." )
DEFINE_SCRIPTFUNC_NAMED( GetLevel, "GetLevel", "Gets the monster level for this NPC." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_GetPercent, "GetPercent", "Returns a random percentage." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_AddShotType, "AddShotType", "Adds a shot definition to the AI." )
DEFINE_SCRIPTFUNC_NAMED( FromScript_AddVolleyType, "AddVolleyType", "Adds a volley definition to the AI." )

END_SCRIPTDESC();

#define ASW_ALIEN_SLEEP_CHECK_INTERVAL 1.0f

int ACT_MELEE_ATTACK1_HIT;
int ACT_MELEE_ATTACK2_HIT;


CASW_Alien::CASW_Alien( void ) :
	m_AnimEventToBehaviorEvent( DefLessFunc( const unsigned short ) ),
	m_BehaviorParms( DefLessFunc( const CUtlSymbol ) ),
	m_ThreatMap( ASW_MAX_PLAYERS, ASW_MAX_PLAYERS )
{
	m_bRunAtChasingPathEnds = true;	
	m_bPerformingZigZag = false;
	m_fNextPainSound = 0;

	m_bElectroShockSmall = false;
	m_flElectroShockSmallTime = 0;
	m_bElectroShockBig = false;
	m_flElectroShockBigTime = 0;

	m_fHurtSlowMoveTime = 0;
	m_hSpawner = NULL;
	m_pCombatArena = NULL;
	m_fLastSleepCheckTime = 0;
	m_bVisibleWhenAsleep = false;
	m_fLastMarineCanSeeTime = -100;
	m_bLastMarineCanSee = false;
	m_nDeathStyle = kDIE_TUMBLEGIB;
	m_pNPCGroup = NULL;
	m_SightRange = ASW_SIGHT_RANGE_INVALID;
	m_flMultDamage = 1.0;
	m_flMultSpeed = 1.0;
	m_flMultExp = 1.0;
	m_flMultAttackRate = 1.0;
	m_iAlienNameIndex = 0;
	m_flBaseThawRate = 0.5;
	m_flFreezeResistance = 0.0f;
	m_vecLastPush.Init();
	m_bScreaming = false;
	m_iStartBurrowed = 0;
	m_nInView = 0;
	m_SwarmNPCInstance = NULL;
	m_bCreateVPhysics = false;

	m_nVolleyType = -1;
	m_flRangeAttackStartTime = 0.0f;
	m_flRangeAttackLastUpdateTime = 0.0f;
	m_vecRangeAttackTargetPosition.Init();
		
	m_HandleAnimEventFunction = INVALID_HSCRIPT;

	m_flCombatStunDuration = 0.0f;
	m_flCombatStunEndTime = 0.0f;

	m_flNextSenseThreatTime = 0.0f;

	m_nHasCombatStunBehavior = -1;

	m_flNextThreatSwitchTime = 0.0f;

	m_pPreviousBehavior = NULL;
	m_bBehaviorParameterChanged = false;
	m_pProtectBehavior = NULL;

	SetDefLessFunc( m_ThreatMap );

	SetMotive( ASW_MOTIVE_NONE, vec3_origin );
}

void CASW_Alien::PostConstructor( const char *szClassname )
{
	// Pass along to parent.
	BaseClass::PostConstructor( szClassname );

	// Add the alien to the global npc list.
	ASWDirector()->AddNPCToList( this );	
}

CASW_Alien::~CASW_Alien()
{
	// Remove the alien from the global npc list.
	ASWDirector()->RemoveNPCFromList( this );	

	for( int i = 0; i < m_Behaviors.Count(); i++ )
	{
		if ( m_Behaviors[ i ]->IsAllocated() )
		{
			delete m_Behaviors[ i ];
			m_Behaviors.Remove( i );
			i--;
		}
	}

	if ( m_SwarmNPCInstance )
	{
		delete m_SwarmNPCInstance;
		m_SwarmNPCInstance = NULL;
	}

	if ( m_HandleAnimEventFunction != INVALID_HSCRIPT )
	{
		m_ScriptScope.ReleaseFunction( m_HandleAnimEventFunction );
		m_HandleAnimEventFunction = INVALID_HSCRIPT;
	}
}

void CASW_Alien::SetAlienQuality( ENPCQuality_t quality )
{
	if ( m_iAlienQuality == quality )
		return;

	m_iAlienQuality = quality;
	switch ( GetAlienQuality() )
	{
		case NPC_QUALITY_ELITE:
		{		
			m_iAlienNameIndex = RandomInt( 0, ASWAlienNames()->GetNumAlienNames() - 1 ) + 1;
			m_flMultDamage = ELITE_DAMAGE;
			m_flMultSpeed = ELITE_SPEED;
			m_flMultExp = ELITE_EXPERIENCE;
			m_flMultAttackRate = ELITE_ATTACK_RATE;
			m_flFreezeResistance = ELITE_FREEZE_RESIST;
			//SetRenderColor( 128, 255,  128 );
			break;
		}
		case NPC_QUALITY_CHAMPION:
		{
			m_iAlienQuality = NPC_QUALITY_CHAMPION;
			m_iAlienNameIndex = RandomInt( 0, ASWAlienNames()->GetNumAlienNames() - 1 ) + 1;
			m_flMultDamage = CHAMPION_DAMAGE;
			m_flMultSpeed = CHAMPION_SPEED;
			m_flMultExp = CHAMPION_EXPERIENCE;
			m_flMultAttackRate = CHAMPION_ATTACK_RATE;
			m_flFreezeResistance = CHAMPION_FREEZE_RESIST;
			//SetRenderColor( 128, 128, 255 );
			break;
		}
	}

	// setup health with the new values
	if ( m_ScriptScope.IsInitialized() )
	{
		HSCRIPT hScript = m_ScriptScope.LookupFunction( "ApplyQuality" );
		if ( hScript )
		{
			g_pScriptVM->Call( hScript, m_ScriptScope );
		}
	}
	else
	{
		Warning( "Alien %s without script!\n", GetClassname() );
	}
}

void CASW_Alien::UpdateOnRemove()
{
	BaseClass::UpdateOnRemove();

	// remove us from enemy's target slots
	SetEnemy( NULL );

	if ( m_pNPCGroup )
	{
		m_pNPCGroup->OnNPCDeleted( this );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Alien::RunVScripts()
{
	ValidateScriptScope();
	CASW_Alien::LinkEnumsToScope( m_ScriptScope );
	SetScriptTier();

	BaseClass::RunVScripts();
}

//-----------------------------------------------------------------------------
// Purpose:  Finds the appropriate tier for this alien on this mission and passes the data to our script files
//-----------------------------------------------------------------------------
void CASW_Alien::SetScriptTier()
{
	CASW_NPC_Tier_Table *pTable = ASWNPCData()->GetTierTable( GetClassname() );
	if ( pTable && ASWGameRules() )
	{
		CASW_NPC_Tier *pTier = pTable->GetTierForDifficulty( ASWGameRules()->GetMissionDifficulty() );
		if ( pTier )
		{
			g_pScriptVM->SetValue( m_ScriptScope, "Tier", pTier->m_ScriptTable );
		}
		else
		{
			Warning( "Failed to get tier from table for alien %s\n", GetClassname() );
			g_pScriptVM->SetValue( m_ScriptScope, "Tier", "NULL" );
		}
	}
	else
	{
		Warning( "Failed to get tier table for alien %s\n", GetClassname() );
		g_pScriptVM->SetValue( m_ScriptScope, "Tier", "NULL" );
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Alien::Spawn()
{	
	if ( asw_debug_npcs.GetBool() )
	{
		static int count = 0;
		count++;
		if ( count <= 1 )
		{
			m_debugOverlays |= OVERLAY_NPC_ROUTE_BIT | OVERLAY_BBOX_BIT | OVERLAY_PIVOT_BIT | OVERLAY_TASK_TEXT_BIT | OVERLAY_TEXT_BIT;
		}
	}

	// Initialize the AI.
	InitAI();

	m_pEvent = GlobalEventLog.CreateEvent( GetClassname(), true, GlobalEventLog.GetGlobalEvent( CGlobalEventLog::GLOBAL_EVENT_NPCS ) );
	GlobalEventLog.AddKeyValue( m_pEvent, true, "entindex", "%d", entindex() );

	// Script Handling
	m_HandleAnimEventFunction = m_ScriptScope.LookupFunction( "HandleAnimEvent" );

	ScriptVariant_t FunctionReturn;
	CallScriptFunction( "SetupAI", &FunctionReturn );

	// get pointers to behaviors
	GetBehavior( &m_pProtectBehavior );
	GetBehavior( &m_pFlinchBehavior );

	// join the aliens team
	ChangeFaction( FACTION_ALIENS );

	// Precache.
	Precache();

	SetHullSizeNormal();

	// Base spawn.
	BaseClass::Spawn();

	// By default NPCs are always solid and cannot be stood upon.
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );

	// By default NPCs are in the general NPC collision group.
	SetCollisionGroup( COLLISION_GROUP_NPC );

	// Set the initial navigation type based on MOVETYPE_*.
	if ( GetMoveType() == MOVETYPE_FLY || GetMoveType() == MOVETYPE_FLYGRAVITY )
	{
		SetNavType( NAV_FLY );
	}
	else
	{
		SetNavType( NAV_GROUND );
	}

	// Set the initial NPC state.
	m_NPCState	= NPC_STATE_NONE;
	m_vecLastPushAwayOrigin = GetAbsOrigin();

	// Setup capabilities.
	CapabilitiesAdd( m_fScriptCapabilities );

	if ( m_SquadName != NULL_STRING )
	{
		CapabilitiesAdd( bits_CAP_SQUAD );																			 
	}

	if ( HasSpawnFlags( SF_ANTLION_USE_GROUNDCHECKS ) == false )
	{
		CapabilitiesAdd( bits_CAP_SKIP_NAV_GROUND_CHECK );
	}
	
	// for now, all monsters are equal level to the difficulty of the mission
	//m_iLevel = ASWGameRules()->GetMissionDifficulty();

	if ( m_ScriptScope.IsInitialized() )
	{
		// Set the model's visual data.	
		SetModel( m_ModelName.ToCStr() );
		SetBodygroup( m_nBody, m_nBodyPart );			

		if ( asw_npc_bounds_check.GetBool() && CollisionProp()->OBBMins().z < 0.0f )
		{
			Warning( "Alien %s has a bounding box which could clip through the floor ( %g, %g, %g ) - ( %g, %g, %g )\n", GetClassname(), 
				CollisionProp()->OBBMins().x, CollisionProp()->OBBMins().y, CollisionProp()->OBBMins().z,
				CollisionProp()->OBBMaxs().x, CollisionProp()->OBBMaxs().y, CollisionProp()->OBBMaxs().z );
		}
	}
	else
	{
		Warning( "Alien %s without script!\n", GetClassname() );
	}
	SetAlienQuality( NPC_QUALITY_NORMAL );

	BuffManager()->InitializeAttributes( this );

	NPCInit();
	m_flDistTooFar = 9999999.0f;	

	// Get the spawn flags and set the sight ranges.
	InitSightRange();

	// Spread out sensing seeds a bit to avoid testing all at once
	m_flNextSenseThreatTime = gpGlobals->curtime + (ASW_AI_THREAT_SENSE_INTERVAL / 5.0f) * (entindex() % 5);
}

void CASW_Alien::Precache()
{
	// Load the script system key values.
	RunVScripts();
	RunPrecacheScripts();

	LoadScriptKeyValues();

	BaseClass::Precache();

	// We have a script.
	if ( m_ScriptScope.IsInitialized() )
	{
		PrecacheModel( m_ModelName.ToCStr() );

		//pre-cache any models used by particle gib effects
		int modelIndex = modelinfo->GetModelIndex( m_ModelName.ToCStr() );
		const model_t *model = modelinfo->GetModel( modelIndex );
		if ( model )
		{
			KeyValues *modelKeyValues = new KeyValues( "" );
			if ( modelKeyValues->LoadFromBuffer( m_ModelName.ToCStr(), modelinfo->GetModelKeyValueText( model ) ) )
			{

				KeyValues *pkvMeshParticleEffect = modelKeyValues->FindKey( "MeshParticles" );
				if ( pkvMeshParticleEffect )
				{

					for ( KeyValues *pSingleEffect = pkvMeshParticleEffect->GetFirstSubKey(); pSingleEffect; pSingleEffect = pSingleEffect->GetNextKey() )
					{
						const char *pszModelName = pSingleEffect->GetString( "modelName", "" );
						if( pszModelName )
						{
							PrecacheModel( pszModelName );
						}
					}
				}
			}
			modelKeyValues->deleteThis();
		}

		// Sounds
		if ( m_PainSound != NULL_STRING )
			PrecacheScriptSound( m_PainSound.ToCStr() );

		if ( m_PainSoundCrit != NULL_STRING )
			PrecacheScriptSound( m_PainSoundCrit.ToCStr() );

		if ( m_DeathSound != NULL_STRING )
			PrecacheScriptSound( m_DeathSound.ToCStr() );

		if ( m_DeathSoundCrit != NULL_STRING )
			PrecacheScriptSound( m_DeathSoundCrit.ToCStr() );
	}

	PrecacheParticleSystem( "drone_death" );	// death
	PrecacheParticleSystem( "drone_shot" );		// shot	
	PrecacheParticleSystem( "drone_shot_exit" );		// shot	
	PrecacheParticleSystem( "ScreamingEffect" );	

	PrecacheScriptSound( "ASW_Alien.Penetrate_Flesh" );
}


bool CASW_Alien::CreateVPhysics() 
{ 
	if ( !m_bCreateVPhysics )
		return false;

	return BaseClass::CreateVPhysics(); 
}

//-----------------------------------------------------------------------------
// Purpose: Enumerated types exposed to the scripting system.
//-----------------------------------------------------------------------------
void CASW_Alien::LinkEnumsToScope( CScriptScope &hScope )
{
	// Blood Color.
	VScriptAddEnumToScope( hScope, DONT_BLEED );
	VScriptAddEnumToScope( hScope, BLOOD_COLOR_RED );
	VScriptAddEnumToScope( hScope, BLOOD_COLOR_YELLOW );
	VScriptAddEnumToScope( hScope, BLOOD_COLOR_GREEN );
	VScriptAddEnumToScope( hScope, BLOOD_COLOR_BLOB );
	VScriptAddEnumToScope( hScope, BLOOD_COLOR_BLOB_FROZEN );
	VScriptAddEnumToScope( hScope, BLOOD_COLOR_BRIGHTGREEN );

	// Movement Type.
	VScriptAddEnumToScope( hScope, MOVETYPE_NONE );
	VScriptAddEnumToScope( hScope, MOVETYPE_WALK );
	VScriptAddEnumToScope( hScope, MOVETYPE_STEP );
	VScriptAddEnumToScope( hScope, MOVETYPE_FLY );
	VScriptAddEnumToScope( hScope, MOVETYPE_FLYGRAVITY );
	VScriptAddEnumToScope( hScope, MOVETYPE_CUSTOM );

	// Hull Type.
	VScriptAddEnumToScope( hScope, HULL_HUMAN );
	VScriptAddEnumToScope( hScope, HULL_SMALL_CENTERED );
	VScriptAddEnumToScope( hScope, HULL_WIDE_HUMAN );
	VScriptAddEnumToScope( hScope, HULL_TINY );
	VScriptAddEnumToScope( hScope, HULL_WIDE_SHORT );
	VScriptAddEnumToScope( hScope, HULL_MEDIUM );
	VScriptAddEnumToScope( hScope, HULL_TINY_CENTERED );
	VScriptAddEnumToScope( hScope, HULL_LARGE );
	VScriptAddEnumToScope( hScope, HULL_LARGE_CENTERED );
	VScriptAddEnumToScope( hScope, HULL_MEDIUM_TALL );
	VScriptAddEnumToScope( hScope, HULL_TINY_FLUID );
	VScriptAddEnumToScope( hScope, HULL_MEDIUMBIG );

	// Capabilities.
	VScriptAddEnumToScope( hScope, bits_CAP_MOVE_GROUND );
	VScriptAddEnumToScope( hScope, bits_CAP_MOVE_JUMP );
	VScriptAddEnumToScope( hScope, bits_CAP_MOVE_FLY );
	VScriptAddEnumToScope( hScope, bits_CAP_MOVE_CLIMB );
	VScriptAddEnumToScope( hScope, bits_CAP_MOVE_CRAWL );
	VScriptAddEnumToScope( hScope, bits_CAP_MOVE_SWIM );
	VScriptAddEnumToScope( hScope, bits_CAP_MOVE_SHOOT );
	VScriptAddEnumToScope( hScope, bits_CAP_SKIP_NAV_GROUND_CHECK );
	VScriptAddEnumToScope( hScope, bits_CAP_USE );
	VScriptAddEnumToScope( hScope, bits_CAP_NO_LOCAL_NAV_CRAWL );
	VScriptAddEnumToScope( hScope, bits_CAP_AUTO_DOORS );
	VScriptAddEnumToScope( hScope, bits_CAP_OPEN_DOORS );
	VScriptAddEnumToScope( hScope, bits_CAP_TURN_HEAD );
	VScriptAddEnumToScope( hScope, bits_CAP_WEAPON_RANGE_ATTACK1 );
	VScriptAddEnumToScope( hScope, bits_CAP_WEAPON_RANGE_ATTACK2 );
	VScriptAddEnumToScope( hScope, bits_CAP_WEAPON_MELEE_ATTACK1 );
	VScriptAddEnumToScope( hScope, bits_CAP_WEAPON_MELEE_ATTACK2 );
	VScriptAddEnumToScope( hScope, bits_CAP_INNATE_RANGE_ATTACK1 );
	VScriptAddEnumToScope( hScope, bits_CAP_INNATE_RANGE_ATTACK2 );
	VScriptAddEnumToScope( hScope, bits_CAP_INNATE_MELEE_ATTACK1 );
	VScriptAddEnumToScope( hScope, bits_CAP_INNATE_MELEE_ATTACK2 );
	VScriptAddEnumToScope( hScope, bits_CAP_USE_WEAPONS );
	VScriptAddEnumToScope( hScope, bits_CAP_ANIMATEDFACE );
	VScriptAddEnumToScope( hScope, bits_CAP_USE_SHOT_REGULATOR );
	VScriptAddEnumToScope( hScope, bits_CAP_FRIENDLY_DMG_IMMUNE );
	VScriptAddEnumToScope( hScope, bits_CAP_SQUAD );
	VScriptAddEnumToScope( hScope, bits_CAP_DUCK );
	VScriptAddEnumToScope( hScope, bits_CAP_NO_HIT_PLAYER );
	VScriptAddEnumToScope( hScope, bits_CAP_AIM_GUN );
	VScriptAddEnumToScope( hScope, bits_CAP_NO_HIT_SQUADMATES );
	VScriptAddEnumToScope( hScope, bits_CAP_SIMPLE_RADIUS_DAMAGE );
	// Common predefined capability groups...
	VScriptAddEnumToScope( hScope, bits_CAP_DOORS_GROUP );
	VScriptAddEnumToScope( hScope, bits_CAP_RANGE_ATTACK_GROUP );
	VScriptAddEnumToScope( hScope, bits_CAP_MELEE_ATTACK_GROUP );
	VScriptAddEnumToScope( hScope, bits_CAP_MOVE_GROUP );

	// Collision rules.
	VScriptAddEnumToScope( hScope, COLLISION_GROUP_NPC );
	VScriptAddEnumToScope( hScope, HL2COLLISION_GROUP_HOUNDEYE );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_MARINE_POSITION_PREDICTION );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_SHOTGUN_PELLET );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_EGG );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_BLOCK_ALIENS );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_BIG_ALIEN );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_BUZZER );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_BODY_SNATCHER );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_GRENADES );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_NPC_GRENADES );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_BLOB_TINY );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_IGNORE_NPCS );
	VScriptAddEnumToScope( hScope, ASW_COLLISION_GROUP_PASSABLE );
	VScriptAddEnumToScope( hScope, HL2COLLISION_GROUP_COMBINE_BALL_NPC );
	VScriptAddEnumToScope( hScope, HL2COLLISION_GROUP_ANTLION );
	VScriptAddEnumToScope( hScope, HL2COLLISION_GROUP_HEADCRAB );

	// Behavior Events
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_START_HEAL );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_FINISH_HEAL );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_MORTAR_FIRE );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_MELEE1_HULL_ATTACK );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_MELEE1_SPHERE_ATTACK );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_FLICK );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_TOOK_DAMAGE );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_DEFLECTED_DAMAGE );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_EXPLODE );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_AWAKEN );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_SLEEP );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_POUNCE );
	VScriptAddEnumToScope( hScope, BEHAVIOR_EVENT_JUMP );

	// Quality
	VScriptAddEnumToScope( hScope, NPC_QUALITY_NONE );	
	VScriptAddEnumToScope( hScope, NPC_QUALITY_ANY );	
	VScriptAddEnumToScope( hScope, NPC_QUALITY_NORMAL );	
	VScriptAddEnumToScope( hScope, NPC_QUALITY_CHAMPION );	
	VScriptAddEnumToScope( hScope, NPC_QUALITY_ELITE );	
	VScriptAddEnumToScope( hScope, NPC_QUALITY_UNIQUE );

	// Target slot type
	VScriptAddEnumToScope( hScope, TARGET_SLOT_MELEE );	
	VScriptAddEnumToScope( hScope, TARGET_SLOT_RANGED );
}


//-----------------------------------------------------------------------------
// Purpose: Load the script file, if one exists, for the given npc(alien).
//-----------------------------------------------------------------------------
void CASW_Alien::LoadScriptKeyValues( void )
{
	ScriptInstallPreSpawnHook();

	if ( m_ScriptScope.IsInitialized() )
	{
		CASW_Alien::LinkEnumsToScope( m_ScriptScope );
		SetScriptTier();

		ScriptVariant_t result;
		m_ScriptScope.Call( "__ExecutePreSpawn", &result, ToHScript( this ) );
	}
}

// Updates our memory about the enemies we Swarm Sensed
// todo: add various swarm sense conditions?
void CASW_Alien::OnSwarmSensed(int iDistance)
{
	AISightIter_t iter;
	CBaseEntity *pSenseEnt;

	pSenseEnt = GetASWSenses()->GetFirstSwarmSenseEntity( &iter );

	while( pSenseEnt )
	{
		if ( pSenseEnt->IsPlayer() )
		{
			// if we see a client, remember that (mostly for scripted AI)
			//SetCondition(COND_SEE_PLAYER);
		}

		Disposition_t relation = IRelationType( pSenseEnt );

		// the looker will want to consider this entity
		// don't check anything else about an entity that can't be seen, or an entity that you don't care about.
		if ( relation != D_NU )
		{
			if ( pSenseEnt == GetEnemy() )
			{
				// we know this ent is visible, so if it also happens to be our enemy, store that now.
				//SetCondition(COND_SEE_ENEMY);
			}

			// don't add the Enemy's relationship to the conditions. We only want to worry about conditions when
			// we see npcs other than the Enemy.
			switch ( relation )
			{
			case D_HT:
				{
					int priority = IRelationPriority( pSenseEnt );
					if (priority < 0)
					{
						//SetCondition(COND_SEE_DISLIKE);
					}
					else if (priority > 10)
					{
						//SetCondition(COND_SEE_NEMESIS);
					}
					else
					{
						//SetCondition(COND_SEE_HATE);
					}
					UpdateEnemyMemory(pSenseEnt,pSenseEnt->GetAbsOrigin());
					break;

				}
			case D_FR:
				UpdateEnemyMemory(pSenseEnt,pSenseEnt->GetAbsOrigin());
				//SetCondition(COND_SEE_FEAR);
				break;
			case D_LI:
			case D_NU:
				break;
			default:
				DevWarning( 2, "%s can't assess %s\n", GetClassname(), pSenseEnt->GetClassname() );
				break;
			}
		}

		pSenseEnt = GetASWSenses()->GetNextSwarmSenseEntity( &iter );
	}
}

// create our custom senses class
CAI_Senses* CASW_Alien::CreateSenses()
{
	CAI_Senses *pSenses = new CASW_AI_Senses;
	pSenses->SetOuter( this );
	return pSenses;
}

CASW_AI_Senses* CASW_Alien::GetASWSenses()
{
	return dynamic_cast<CASW_AI_Senses*>(GetSenses());
}


bool CASW_Alien::QuerySeeEntity( CBaseEntity *pEntity, bool bOnlyHateOrFearIfNPC )
{
	if (!BaseClass::QuerySeeEntity( pEntity, bOnlyHateOrFearIfNPC )) 
		return false;

	if ( pEntity && pEntity->Classify() == CLASS_FLARE )
	{
		return GetAbsOrigin().DistToSqr( pEntity->GetAbsOrigin() ) < 90000.0f;	// only see flares within 300 units
	}
	// ignore ko'd marines
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine *>(pEntity);
	return pMarine ? !pMarine->m_bKnockedOut : true;
}


// wake the alien up when a marine gets nearby
void CASW_Alien::UpdateSleepState(bool bInPVS)
{
	if ( GetSleepState() > AISS_AWAKE )		// alien is asleep, check for marines getting near to wake us up
	{
		// wake up if we have a script to run
		if (m_hCine != NULL && GetSleepState() > AISS_AWAKE )
			Wake();

		bInPVS = MarineCanSee(384, 0.1f);
		if ( bInPVS )
			SetCondition( COND_IN_PVS );
		else
			ClearCondition( COND_IN_PVS );

		if ( GetSleepState() > AISS_AWAKE && GetSleepState() != AISS_WAITING_FOR_INPUT )
		{
			if (bInPVS)
			{
				if (asw_draw_awake_ai.GetBool())
					NDebugOverlay::EntityText(entindex(), 1, "WAKING", 60, 255,255,0,255);
				Wake();				
			}
		}

		if ( GetSleepState() == AISS_AWAKE && m_pNPCGroup )
		{
			m_pNPCGroup->OnAwake( this );
		}
	}
	else	// alien is awake, check for going back to ZZZ again :)
	{		
		bool bHasOrders = !IsMotive( ASW_MOTIVE_NONE );
					
		// Don't let an NPC sleep if they're running a script!
		if( !ShouldAlwaysThink() && !bHasOrders && !IsInAScript() && m_NPCState != NPC_STATE_SCRIPT )
		{			
			if( m_fLastSleepCheckTime < gpGlobals->curtime + ASW_ALIEN_SLEEP_CHECK_INTERVAL )
			{
				//if (!GetEnemy() && !MarineNearby(1024.0f) )
				if (!GetEnemy() && !MarineCanSee(384, 2.0f) )
				{
					SetSleepState( AISS_WAITING_FOR_PVS );

					if ( m_pNPCGroup )
					{
						m_pNPCGroup->OnAsleep( this );
					}

					if (asw_draw_awake_ai.GetBool())
						NDebugOverlay::EntityText(entindex(), 1, "SLEEPING", 600, 255,255,0,255);

					InitSightRange();
					Sleep();
					if (m_bVisibleWhenAsleep)
						RemoveEffects( EF_NODRAW );
				}
				m_fLastSleepCheckTime = gpGlobals->curtime;
			}
		}
	}
}

void CASW_Alien::SetDistSwarmSense( float flDistSense )
{
	if (!GetASWSenses())
		return;
	GetASWSenses()->SetDistSwarmSense( flDistSense );
}

void CASW_Alien::NPCInit()
{
	BaseClass::NPCInit();

	InitSightRange();

	CASW_GameStats.Event_AlienSpawned( this );
	
	m_LagCompensation.Init(this);

	SetCollisionBounds( GetHullMins(), GetHullMaxs() );

	if ( m_iStartBurrowed )
		SendBehaviorEvent( NULL, BEHAVIOR_EVENT_SLEEP, 0, true );	
}

void CASW_Alien::InitSightRange()
{
	if ( HasSpawnFlags( SF_NPC_LONG_RANGE ) )
	{
		SetSightRange( ASW_SIGHT_RANGE_LONG );
	}
	else if ( HasSpawnFlags( SF_NPC_SHORT_RANGE ) )
	{
		SetSightRange( ASW_SIGHT_RANGE_SHORT );
	}
	else
	{
		SetSightRange( ASW_SIGHT_RANGE_DEFAULT );
	}
}

void CASW_Alien::CallBehaviorThink()
{
	CAI_ASW_Behavior *pCurrent = GetPrimaryASWBehavior();
	if ( pCurrent )
	{
		pCurrent->BehaviorThink();
	}
}

void CASW_Alien::PrescheduleThink()
{
	BaseClass::PrescheduleThink();

	// if we have a new enemy, upgrade our sight range, so we don't lose him so easily while chasing
	if ( m_SightRange < ASW_SIGHT_RANGE_LONG && HasCondition( COND_NEW_ENEMY ) )
	{
		if ( m_SightRange == ASW_SIGHT_RANGE_SHORT )
		{
			WakeUpNeighbours();
			SendBehaviorEvent( NULL, BEHAVIOR_EVENT_AWAKEN, 0, true );
		}
		SetSightRange( ASW_SIGHT_RANGE_EXTRA_LONG );
	}

	// If we're targetting a marine, but don't have any threat at all built up, add some initial "sight" aggro 
	if ( m_ThreatMap.Count() == 0 && GetEnemy() && GetEnemy()->Classify() == CLASS_ASW_MARINE )
	{
		CASW_Marine *pMarine = static_cast<CASW_Marine*>(GetEnemy());
		AddThreat( pMarine, 10 );
	}
}

void CASW_Alien::NPCThink( void )
{
	BaseClass::NPCThink();

	if ( m_SwarmNPCInstance == NULL && asw_springcol.GetBool() && CanBePushedAway() )
	{
		PerformPushaway();
	}

	float flDeltaTime = gpGlobals->curtime - m_flLastThinkTime;

	// stop electro stunning if we're slowed
	if (m_bElectroStunned && m_fHurtSlowMoveTime < gpGlobals->curtime)
		m_bElectroStunned = false;

	if (m_bElectroShockSmall && m_flElectroShockSmallTime < gpGlobals->curtime)
		m_bElectroShockSmall = false;

	if (m_bElectroShockBig && m_flElectroShockBigTime < gpGlobals->curtime)
		m_bElectroShockBig = false;

	if (gpGlobals->maxClients > 1)
		m_LagCompensation.StorePositionHistory();

	// apply any health degeneration
	float flHealthDegenerationPerSecond = 0.0f;

	CALL_ATTRIB_HOOK_FLOAT( flHealthDegenerationPerSecond, mod_health_degeneration );

	m_flHealthDegenerationAccumulator += flHealthDegenerationPerSecond * flDeltaTime;
	if ( m_flHealthDegenerationAccumulator > 0 )		
	{
		m_flHealthDegenerationTime += flDeltaTime;
		if ( m_flHealthDegenerationTime > 0.8f )		// only apply health degeneration periodically, so we don't cause pain sound/effects in a continuous stream
		{
			CTakeDamageInfo info( NULL, NULL, Vector(0,0,0), GetAbsOrigin(), m_flHealthDegenerationAccumulator, DMG_INFEST );
			TakeDamage( info );
			m_flHealthDegenerationAccumulator = 0;
			m_flHealthDegenerationTime = 0;
		}
	}

	BuffManager()->Update( flDeltaTime );

	// Update our thaw rate to increase as we melt
	//m_flFrozenThawRate = m_flBaseThawRate * (1.5f - m_flFrozen);
	if ( gpGlobals->curtime > (m_flFrozenTime + ASW_ALIEN_FROZEN_TIME) )
	{
		m_flFrozenThawRate = m_flBaseThawRate * (1.5f - m_flFrozen);
	}
	else
	{
		m_flFrozenThawRate = 0.0f;
	}

	SenseThreat();

	// Update range attack
	if ( m_nVolleyType >= 0 )
		UpdateRangedAttack();

	m_flLastThinkTime = gpGlobals->curtime;

	if ( m_pEvent )
	{
		GlobalEventLog.AddKeyValue( m_pEvent, true, "origin", "%g %g %g", GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z );
		GlobalEventLog.AddKeyValue( m_pEvent, true, "angle", "%g %g %g", GetAbsAngles().x, GetAbsAngles().y, GetAbsAngles().z );
	}
}

bool CASW_Alien::MarineNearby(float radius, bool bCheck3D)
{
	// find the closest marine
	CASW_Game_Resource *pGameResource = ASWGameResource();
	if (!pGameResource)
		return false;
	
	for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
	{
		CASW_Marine_Resource* pMarineResource = pGameResource->GetMarineResource(i);
		if (!pMarineResource)
			continue;

		CASW_Marine* pMarine = pMarineResource->GetMarineEntity();
		if (!pMarine)
			continue;
		
		Vector diff = pMarine->GetAbsOrigin() - GetAbsOrigin();
		float dist = bCheck3D ? diff.Length() : diff.Length2D();

		if (dist < radius)
		{
			return true;
		}
	}
	return false;
}

CBaseEntity *CASW_Alien::CheckTraceHullAttack( float flDist, const Vector &mins, const Vector &maxs, float flDamage, int iDmgType, float forceScale, bool bDamageAnyNPC )
{
	// If only a length is given assume we want to trace in our facing direction
	Vector forward;
	AngleVectors( GetAbsAngles(), &forward );
	Vector vStart = GetAbsOrigin();

	// The ideal place to start the trace is in the center of the attacker's bounding box.
	// however, we need to make sure there's enough clearance. Some of the smaller monsters aren't 
	// as big as the hull we try to trace with. (SJB)
	float flVerticalOffset = WorldAlignSize().z * 0.5;

	if( flVerticalOffset < maxs.z )
	{
		// There isn't enough room to trace this hull, it's going to drag the ground.
		// so make the vertical offset just enough to clear the ground.
		flVerticalOffset = maxs.z + 1.0;
	}

	vStart.z += flVerticalOffset;
	Vector vEnd = vStart + (forward * flDist );
	return CheckTraceHullAttack( vStart, vEnd, mins, maxs, flDamage, iDmgType, forceScale, bDamageAnyNPC );
}


//-----------------------------------------------------------------------------
// Purpose: A 360 degree attack on players centered at the NPCs origin.
// Input  : flRadius - 
//			nDamage - 
//			nDmgType - 
//			flForceScale - 
// Output : Returns true on successful hit of at least one target 
//-----------------------------------------------------------------------------
bool CASW_Alien::CheckSphereAttack( float flRadius, int nDamage, int nDmgType, float flForceScale, CUtlVector<CBaseEntity*> &aEntityList )
{
	if ( !ASWGameResource() )
		return false;

	// Get the center.
	Vector vecOrigin = GetAbsOrigin();
	float flRadiusSqr = ( flRadius * flRadius );

	if ( asw_debug_alien_damage.GetBool() )
	{
		NDebugOverlay::Sphere( vecOrigin, flRadius, 255, 255, 0, false, 1.0f );
	}

	// Setup damage.
	CTakeDamageInfo damageInfo( this, this, nDamage, nDmgType );

	const int MASK_RADIUS_DAMAGE = MASK_SHOT&(~CONTENTS_HITBOX);
	trace_t trace;

	// Find all the players within the given radius.
	int iMarineResources = ASWGameResource()->GetMaxMarineResources();
	for ( int iMarine = 0; iMarine < iMarineResources; iMarine++ )	
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( iMarine );
		if ( !pMR )
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if ( !pMarine )
			continue;

		Vector vecMarineOrigin = pMarine->GetAbsOrigin();
		Vector vecSegment = vecOrigin - vecMarineOrigin;
		if ( flRadiusSqr > vecSegment.LengthSqr() )
		{
			// Attack direction.
			VectorNormalize( vecSegment );

			// Calculate the damage force.
			CalculateMeleeDamageForce( &damageInfo, vecSegment, vecOrigin, flForceScale );

			// Make sure the player can be hit.
			UTIL_TraceLine( vecOrigin, vecMarineOrigin, MASK_RADIUS_DAMAGE, this, COLLISION_GROUP_NONE, &trace );
			if ( trace.m_pEnt == pMarine )
			{
				// Damage!
				pMarine->DispatchTraceAttack( damageInfo, vecSegment, &trace );
				ApplyMultiDamage();
				aEntityList.AddToTail( static_cast<CBaseEntity*>( pMarine ) );
			}
		}
	}

	// Did we hit anything?
	return ( aEntityList.Count() != 0 );
}


//-----------------------------------------------------------------------------
// Freezes this NPC in place for a period of time.
//-----------------------------------------------------------------------------
void CASW_Alien::Freeze( float flFreezeAmount, CBaseEntity *pFreezer, Ray_t *pFreezeRay ) 
{
	// FIXME
	// TODO: this shouldn't get called as ShouldBecomeStatue returns false now
	
	if ( flFreezeAmount < 0.0f )
	{
		SetCondition(COND_NPC_FREEZE);
		SetMoveType(MOVETYPE_NONE);
		SetGravity(0);
		SetLocalAngularVelocity(vec3_angle);
		SetAbsVelocity( vec3_origin );
	}
	else
	{	
		// resist both overall amount and rate
		if ( GetFrozenAmount() < (1.0f - m_flFreezeResistance) )
		{
			BaseClass::Freeze( flFreezeAmount * (1.0f - m_flFreezeResistance), pFreezer, pFreezeRay );

			// If we freeze over 50%, stay frozen for a while
			if ( GetFrozenAmount() > 0.5f )
			{
				BaseClass::Freeze( 1.0, pFreezer, pFreezeRay );
				m_flFrozenTime = gpGlobals->curtime;
				m_flFrozenThawRate = 0.0f;
			}
		}
	}
}

bool CASW_Alien::ShouldBecomeStatue()
{
	// FIXME
	// TODO: in the parent class, we call Freeze() which checks this function
	// if the freeze amount is > 1.0, the parent class crates a standard statue
	// we need it to call an ASW statue for our project instead
	return false;
}

//------------------------------------------------------------------------------
// Purpose :	start and end trace position, amount 
//				of damage to do, and damage type. Returns a pointer to
//				the damaged entity in case the NPC wishes to do
//				other stuff to the victim (punchangle, etc)
//
//				Used for many contact-range melee attacks. Bites, claws, etc.
// Input   :
// Output  :
//------------------------------------------------------------------------------
// asw note: same as CBaseCombatCharacter version, but we use our custom melee trace filter so the victim can bleed
CBaseEntity *CASW_Alien::CheckTraceHullAttack( const Vector &vStart, const Vector &vEnd, const Vector &mins, const Vector &maxs, float flDamage, int iDmgType, float flForceScale, bool bDamageAnyNPC )
{
	// Handy debuging tool to visualize HullAttack trace
	if ( ai_show_hull_attacks.GetBool() )
	{
		float length	 = (vEnd - vStart ).Length();
		Vector direction = (vEnd - vStart );
		VectorNormalize( direction );
		Vector hullMaxs = maxs;
		hullMaxs.x = length + hullMaxs.x;
		NDebugOverlay::BoxDirection(vStart, mins, hullMaxs, direction, 100,255,255,20,1.0);
		NDebugOverlay::BoxDirection(vStart, mins, maxs, direction, 255,0,0,20,1.0);
	}

	CTakeDamageInfo	dmgInfo( this, this, flDamage, DMG_SLASH );
	
	CASW_Trace_Filter_Melee traceFilter( this, COLLISION_GROUP_NONE, this, bDamageAnyNPC );

	Ray_t ray;
	ray.Init( vStart, vEnd, mins, maxs );

	trace_t tr;
	enginetrace->TraceRay( ray, MASK_SHOT_HULL, &traceFilter, &tr );

	Vector vecAttackerCenter = WorldSpaceCenter();

	for ( int i = 0; i < traceFilter.m_nNumHits; i++ )
	{
		trace_t *tr = &traceFilter.m_HitTraces[i];
		CBaseEntity *pHitEntity = tr->m_pEnt;

		Vector attackDir = pHitEntity->WorldSpaceCenter() - vecAttackerCenter;
		VectorNormalize( attackDir );
		CalculateMeleeDamageForce( &dmgInfo, attackDir, vecAttackerCenter, flForceScale );
		tr->m_pEnt->DispatchTraceAttack( dmgInfo, tr->endpos - vecAttackerCenter, tr );
#ifdef GAME_DLL
		ApplyMultiDamage();
#endif
	}

	CBaseEntity *pEntity = traceFilter.m_pHit;

	return pEntity;
}


// give our aliens 360 degree vision
bool CASW_Alien::FInViewCone( const Vector &vecSpot )
{
	return true;
}

// player (and player controlled marines) always avoid drones
bool CASW_Alien::ShouldPlayerAvoid( void )
{
	return true;
}

extern ConVar asw_damage_reduction_per_level_below;
extern ConVar asw_damage_bonus_per_level_above;

int CASW_Alien::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	CTakeDamageInfo newInfo( info );
	int result = 0;	

	if ( m_bWeakBehind || m_bWeakFront )
	{
		Vector		vRightNPC, vForwardNPC;
		AngleVectors( GetAbsAngles(), &vForwardNPC, &vRightNPC, NULL );

		float		flResult = vForwardNPC.Dot( info.GetDamageForce().Normalized() );
		if ( m_bWeakBehind && flResult > 0.4f )		// double damage if shot behind
		{
			newInfo.ScaleDamage( 2.0f );
		}
		else if ( m_bWeakFront && flResult < -0.4f )
		{
			newInfo.ScaleDamage( 2.0f );
		}
	}

	// if alien isn't retreating, then when he's hurt we make sure he can see a long way
	CAI_ASW_Behavior *pCurrent = GetPrimaryASWBehavior();
	if ( !pCurrent || pCurrent->Classify() != BEHAVIOR_CLASS_PROTECT )
	{
		if ( m_SightRange == ASW_SIGHT_RANGE_SHORT )
		{
			WakeUpNeighbours();
			SendBehaviorEvent( newInfo.GetInflictor(), BEHAVIOR_EVENT_AWAKEN, 0, true );
		}
		SetSightRange( ASW_SIGHT_RANGE_EXTRA_LONG );
	}

	// scale burning damage up
	if (dynamic_cast<CASW_Burning*>(newInfo.GetInflictor()))
	{
		newInfo.ScaleDamage(asw_fire_alien_damage_scale.GetFloat());
		if (asw_debug_alien_damage.GetBool())
		{
			Msg("%d %s hurt by %f dmg (scaled up by asw_fire_alien_damage_scale)\n", entindex(), GetClassname(), newInfo.GetDamage());
		}
	}
	else
	{
		if ( IsTargetPainted() )
		{
			newInfo.ScaleDamage( m_flTargetPaintDamageScale );
		}
		if (asw_debug_alien_damage.GetBool())
		{
			Msg("%d %s hurt by %f dmg\n", entindex(), GetClassname(), newInfo.GetDamage());
		}
	}

	if ( newInfo.GetAttacker() && newInfo.GetAttacker()->Classify() == CLASS_ASW_MARINE )
	{
		if ( !m_bDamagedByMarine )
		{
			m_bDamagedByMarine = true;

			// Aliens not create from egg spawners should try to call a horde
			if ( !m_bFromSpawner )
			{
				if ( asw_horde_debug.GetBool() )
				{
					Msg( "%f:%s Alien first damage. bTrySpawningHorde=%d\n", gpGlobals->curtime, GetClassname() );
				}

				if ( RandomFloat() < asw_director_horde_chance.GetFloat() )
				{
					ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_REQUEST_HORDE, RandomInt( 5, 10 ), (int)newInfo.GetAttacker() );
				}
			}
		}
	}
	
#if 0
	// do level relative damage scaling
	if ( newInfo.GetAttacker() && newInfo.GetAttacker()->Classify() == CLASS_ASW_MARINE )
	{
		CASW_Marine *pMarine = static_cast< CASW_Marine* >( newInfo.GetAttacker() );
		CASW_Marine_Profile *pProfile = pMarine->GetMarineProfile();
		if ( pProfile )
		{
			int iLevelDiff = pProfile->GetLevel() - GetLevel();
			iLevelDiff = clamp( iLevelDiff, -50, 5 );		// cap bonus at +5 levels

			if ( iLevelDiff > 0 )		// marine is higher level than the alien, give a bonus
			{
				float flDamageScale = 1.0f + asw_damage_bonus_per_level_above.GetFloat() * iLevelDiff;
				if (asw_debug_alien_damage.GetBool())
				{
					Msg( "  Applying a damage scale of %f due to marine being %d levels above the alien\n", flDamageScale, iLevelDiff );
				}
				newInfo.ScaleDamage( flDamageScale );
			}
			else if ( iLevelDiff < 0 )
			{
				float flDamageScale = 1.0f + asw_damage_reduction_per_level_below.GetFloat() * iLevelDiff;
				flDamageScale = clamp( flDamageScale, 0.05f, 1.0f );
				if (asw_debug_alien_damage.GetBool())
				{
					Msg( "  Applying a damage scale of %f due to marine being %d levels below the alien\n", flDamageScale, -iLevelDiff );
				}
				newInfo.ScaleDamage( flDamageScale );
			}
		}
	}
#endif

	result = BaseClass::OnTakeDamage_Alive( newInfo );

	// if we take fire damage, catch on fire
	// don't ignore when taking burn damage any more
	// to ignite an entity you have to specifically call ASW_Ignite on the entity now
	//if (result > 0 &&
	//	( ( newInfo.GetDamageType() & DMG_BURN ) )
	//	)
	//{
	//	ASW_Ignite(10.0f, 0, info.GetAttacker());
	//}

	// make the alien move slower for 0.5 seconds
	//if (info.GetDamageType() & DMG_SHOCK)
	//{
	//	ElectroStun( asw_stun_grenade_time.GetFloat() );		
	//
	//	m_fNoDamageDecal = true;
	//}
	//else
	//{
		if (m_fHurtSlowMoveTime < gpGlobals->curtime + 0.5f)
			m_fHurtSlowMoveTime = gpGlobals->curtime + 0.5f;
	//}

	// broadcast explosive damage numbers to everyone nearby
	// TODO: This should really be broadcasting all damage that isn't predicted (currently that's RadiusDamage, but we can't tell if we're in radius damage yet)
	if ( result > 0 && newInfo.GetDamageType() & DMG_BLAST )
	{
		CPASFilter filter( GetAbsOrigin() );
		UserMessageBegin( filter, "ASWDamageNumber" );
		WRITE_SHORT( (int) newInfo.GetDamage() );
		WRITE_SHORT( (int) newInfo.GetDamageCustom() );
		WRITE_SHORT( entindex() ); 
		WRITE_FLOAT( newInfo.GetDamagePosition().x );
		WRITE_FLOAT( newInfo.GetDamagePosition().y );
		WRITE_FLOAT( newInfo.GetDamagePosition().z );
		MessageEnd();
	}

	AddThreatFromDamage( newInfo );

	BuffManager()->OnOuterTakeDamage( newInfo );

	if ( m_RecentDamage.Count() == ASW_NUM_RECENT_DAMAGE )
	{
		m_RecentDamage.RemoveAtHead();
	}
	m_RecentDamage.Insert( newInfo );

	if ( m_pFlinchBehavior )
	{
		m_pFlinchBehavior->OnOuterTakeDamage( newInfo );
	}

	return result;
}

// =========================================
// Sounds
// =========================================

void CASW_Alien::PainSound( const CTakeDamageInfo &info )
{
	if ( gpGlobals->curtime > m_fNextPainSound )
	{
		if ( info.GetDamageCustom() & DAMAGE_FLAG_WEAKSPOT || info.GetDamageCustom() & DAMAGE_FLAG_CRITICAL )
		{
			if ( m_PainSoundCrit != NULL_STRING )
				EmitSound( m_PainSoundCrit.ToCStr() );	
		}
		else
		{
			if ( m_PainSound != NULL_STRING )
				EmitSound( m_PainSound.ToCStr() );	
		}

		m_fNextPainSound = gpGlobals->curtime + RandomFloat( 0.75f, 1.35f );
	}
}

void CASW_Alien::DeathSound( const CTakeDamageInfo &info )
{
	if ( info.GetDamageCustom() & DAMAGE_FLAG_WEAKSPOT || info.GetDamageCustom() & DAMAGE_FLAG_CRITICAL )
	{
		if ( m_DeathSoundCrit != NULL_STRING )
			EmitSound( m_DeathSoundCrit.ToCStr() );	
	}
	else
	{
		if ( m_DeathSound != NULL_STRING )
			EmitSound( m_DeathSound.ToCStr() );	
	}

	//EmitSound( "ASW_Drone.GibSplat" );
}

// ===================
// schedule/task stuff
// ====================

void CASW_Alien::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
// 	case TASK_PLAY_SEQUENCE:
// 		{
// 			// clear font weakness when we start a new sequence
// 			// TODO: Generalize this better
// 			m_bWeakFront = false;
// 			BaseClass::RunTask( pTask );
// 		}
// 		break;
	case TASK_ASW_ORDER_RETRY_WAIT:	
		//Msg("TASK_ASW_ORDER_RETRY_WAIT %d tries. doorblocked=%d\n", m_iNumASWOrderRetries, m_bBlockedByOpeningDoor);		
		m_iNumASWOrderRetries++;
		if (m_iNumASWOrderRetries > 5)
		{
			TaskFail("Failed to find route to order target\n");			
		}
		else
		{			
			SetWait(MIN(float(m_iNumASWOrderRetries) / 2.0f, 12.0f));	// wait a bit longer in between each try
		}		
		break;
	case TASK_ASW_REPORT_BLOCKING_ENT:
		Msg("Last blocking ent was %d:%s\n",
			GetNavigator()->GetBlockingEntity(),
			GetNavigator()->GetBlockingEntity() ? GetNavigator()->GetBlockingEntity()->GetClassname() : "Unknown");
		TaskComplete();
		break;
	case TASK_ASW_ALIEN_ZIGZAG:
		m_bPerformingZigZag = false;
		break;
	// override the default TASK_GET_PATH_TO_ENEMY to make our alien run at the end of the path
	case TASK_GET_PATH_TO_ENEMY:
		{
			if (IsUnreachable(GetEnemy()))
			{
				TaskFail(FAIL_NO_ROUTE);
				return;
			}

			CBaseEntity *pEnemy = GetEnemy();

			if ( pEnemy == NULL )
			{
				TaskFail(FAIL_NO_ENEMY);
				return;
			}
						
			if ( GetNavigator()->SetGoal( GOALTYPE_ENEMY ) )
			{
				if (m_bRunAtChasingPathEnds)
				{
					//Msg("Setting arrival speed to %f\n", GetIdealSpeed());
					//GetNavigator()->SetArrivalSpeed(GetIdealSpeed()); // asw test
					GetNavigator()->SetArrivalSpeed(300.0f); // asw test
				}
				TaskComplete();
			}
			else
			{
				// no way to get there =( 
				DevWarning( 2, "GetPathToEnemy failed!!\n" );
				RememberUnreachable(GetEnemy());
				TaskFail(FAIL_NO_ROUTE);
			}
			return;
		}
	case TASK_GET_PATH_TO_ENEMY_LKP:
		{
			CBaseEntity *pEnemy = GetEnemy();
			if (!pEnemy || IsUnreachable(pEnemy))
			{
				TaskFail(FAIL_NO_ROUTE);
				return;
			}
			AI_NavGoal_t goal( GetEnemyLKP() );

			TranslateNavGoal( pEnemy, goal.dest );

			if ( GetNavigator()->SetGoal( goal, AIN_CLEAR_TARGET ) )
			{
				if (m_bRunAtChasingPathEnds)
				{
					//Msg("Setting arrival speed to %f\n", GetIdealSpeed());
					//GetNavigator()->SetArrivalSpeed(GetIdealSpeed()); // asw test
					GetNavigator()->SetArrivalSpeed(300.0f); // asw test
				}
				TaskComplete();
			}
			else
			{
				// no way to get there =(
				DevWarning( 2, "GetPathToEnemyLKP failed!!\n" );
				RememberUnreachable(GetEnemy());
				TaskFail(FAIL_NO_ROUTE);
			}
			break;
		}
	case TASK_ASW_SPREAD_THEN_HIBERNATE:
		{
			// This task really uses 2 parameters, so we have to extract
			// them from a single integer. To send both parameters, the
			// formula is MIN_DIST * 10000 + MAX_DIST
			{
				int iMinDist, iMaxDist;

				iMinDist = 90;
				iMaxDist = 200;

				// try to find a simple vector goal
				if ( GetNavigator()->SetWanderGoal( iMinDist, iMaxDist ) )
					TaskComplete();
				else
				{
					// if we couldn't go for a full path
					if ( GetNavigator()->SetRandomGoal( 150.0f ) )
						TaskComplete();
					else
						TaskFail(FAIL_NO_REACHABLE_NODE);
				}
			}
		}
		break;
	case TASK_ASW_BUILD_PATH_TO_ORDER:
		{
			CBaseEntity *pGoalEnt = GetMotive()->m_hObject;	
			GetMotive()->ClearDebugFlags( ASW_MOTIVE_FLAGS_DEBUG_FAILEDTOMOVE );
			if (pGoalEnt)
			{
				// if our target is a path corner, do normal AI following of that route
				bool bIsFlying = (GetMoveType() == MOVETYPE_FLY) || (GetMoveType() == MOVETYPE_FLYGRAVITY);
				if (pGoalEnt->ClassMatches("path_corner"))
				{
					SetGoalEnt(pGoalEnt);
					
					AI_NavGoal_t goal( GOALTYPE_PATHCORNER, pGoalEnt->GetAbsOrigin(),
					   bIsFlying ? ACT_FLY : ACT_WALK,
					   AIN_DEF_TOLERANCE, AIN_YAW_TO_DEST);

					SetState( NPC_STATE_IDLE );
					if ( !GetNavigator()->SetGoal( goal ) )
					{
						DevWarning( 2, "Can't Create Route!\n" );
						GetMotive()->SetDebugFlags( ASW_MOTIVE_FLAGS_DEBUG_FAILEDTOMOVE );
					}				
					else
					{
						TaskComplete();
					}
				}
				else
				{
					// HACKHACK: Call through TranslateNavGoal to fixup this goal position
					// UNDONE: Remove this and have NPCs that need this functionality fix up paths in the 
					// movement system instead of when they are specified.
					AI_NavGoal_t goal(pGoalEnt->GetAbsOrigin(), bIsFlying ? ACT_FLY : ACT_WALK, AIN_DEF_TOLERANCE, AIN_YAW_TO_DEST);
					TranslateNavGoal( pGoalEnt, goal.dest );
					
					if (!GetNavigator()->SetGoal( goal ))
					{
						DevWarning( 2, "Can't Create Route!\n" );
						GetMotive()->SetDebugFlags( ASW_MOTIVE_FLAGS_DEBUG_FAILEDTOMOVE );
					}	
					else
					{
						TaskComplete();
					}
				}
			}
			if (!pGoalEnt || GetMotive()->HasDebugFlags( ASW_MOTIVE_FLAGS_DEBUG_FAILEDTOMOVE ) )
			{
				if (pTask->flTaskData <= 0)		// check the taskdata to see if we should do a short spread movement when failing to build a path
				{
					// random nearby position
					if ( GetNavigator()->SetWanderGoal( 90, 200 ) )
					{
						TaskComplete();
					}
					else
					{
						// if we couldn't go for a full path
						if ( GetNavigator()->SetRandomGoal( 150.0f ) )
						{
							TaskComplete();
						}
						TaskFail(FAIL_NO_ROUTE);
					}
				}
				else
				{
					TaskFail(FAIL_NO_ROUTE);
				}
			}
		}
		break;

	case TASK_ASW_SWARM_WAIT:
		break;

	case TASK_ASW_SWARM_PATH:
		{
			Vector		vNextLocation;
			Activity	WhichActivity;

			if ( !m_SwarmNPCInstance || m_SwarmNPCInstance->GetNextLocation( vNextLocation, WhichActivity ) == false )
			{
				delete m_SwarmNPCInstance;
				m_SwarmNPCInstance = NULL;
				SetIdealState(NPC_STATE_COMBAT);

				TaskComplete();
				ClearSchedule( "Swarm Path Completed" );
				break;
			}


			AI_NavGoal_t goal( GOALTYPE_LOCATION, vNextLocation, WhichActivity, 50.0f, AIN_YAW_TO_DEST | AIN_LOCAL_SUCCEEED_ON_WITHIN_TOLERANCE | AIN_UNLIMITED_DISTANCE, AIN_DEF_TARGET );
			bool bResult = GetNavigator()->SetGoal( goal, AIN_NO_PATH_TASK_FAIL | AIN_UNLIMITED_DISTANCE | AIN_LOCAL_SUCCEEED_ON_WITHIN_TOLERANCE );

			if ( bResult == false )
			{
//				Msg("Failed!!!!\n");
			}

			SetActivity(WhichActivity);
			GetNavigator()->SetArrivalSpeed( GetIdealSpeed() );
			GetNavigator()->SetArrivalActivity( WhichActivity );
			GetNavigator()->SetMovementActivity( WhichActivity );
		}
		break;
	case TASK_ASW_COMBAT_STUN:
		{
			m_flCombatStunEndTime = gpGlobals->curtime + m_flCombatStunDuration;
			break;
		}

	default:
		{
			BaseClass::StartTask(pTask);
			break;
		}
	}
}

void CASW_Alien::RunTask(const Task_t *pTask)
{
	switch (pTask->iTask)
	{
	case TASK_ASW_ORDER_RETRY_WAIT:
		{
			if ( IsWaitFinished() )
			{
				TaskComplete();
			}
			break;
		}
	case TASK_ASW_ALIEN_ZIGZAG:
		{

			if (GetNavigator()->GetGoalType() == GOALTYPE_NONE)
			{
				m_bPerformingZigZag = false;
				TaskComplete();
				GetNavigator()->StopMoving();		// Stop moving
			}
			else if (!GetNavigator()->IsGoalActive())
			{
				SetIdealActivity( GetStoppedActivity() );
			}
			else if (ValidateNavGoal())
			{
				SetIdealActivity( GetNavigator()->GetMovementActivity() );

				// if we've just spotted our enemy, recompute our path, to try and get a single local path to add a zigzag to
				/*
				if (HasCondition( COND_SEE_ENEMY ) && !m_bLastSeeEnemy)
				{
					if ( !GetNavigator()->RefindPathToGoal( false ) )
					{	
						TaskFail( FAIL_NO_ROUTE );
						return;
					}
				}
				m_bLastSeeEnemy = HasCondition( COND_SEE_ENEMY );

				if (GetNavigator()->CurWaypointIsGoal())
				{
					m_bPerformingZigZag = false;
					AddZigZagToPath();
				}*/
			}
			break;
		}

	case TASK_ASW_SWARM_WAIT:
		{
			if ( IsWaitFinished() )
			{
				TaskComplete();
			}
			break;
		}

	case TASK_ASW_SWARM_PATH:
		{
			float flSpeed = ( GetNavigator()->GetArrivalSpeed() * TICK_INTERVAL ) * 2.0f;

			if ( GetNavigator()->GetPathDistanceToGoal() < flSpeed )
			{
				TaskComplete();
			}
			if ( GetNavigator()->GetGoalType() == GOALTYPE_NONE )
			{
				TaskComplete();
			}
			break;
		}
	case TASK_ASW_COMBAT_STUN:
		{
			if ( gpGlobals->curtime > m_flCombatStunEndTime )
			{
				TaskComplete();
			}
		
			break;
		}
	default:
		{
			BaseClass::RunTask( pTask );
		}
	}
}


#define ZIG_ZAG_SIZE 1500	// was 3600

// don't change our chase goal while we're on a zigzag detour
bool CASW_Alien::ShouldUpdateEnemyPos()
{
	if (GetTask() && GetTask()->iTask == TASK_ASW_ALIEN_ZIGZAG
		//&& (GetNavigator()->GetCurWaypointFlags() & bits_WP_TO_DETOUR) )
		&& m_bPerformingZigZag)
		return false;

	// don't repath if we're heading to a point that shouldn't be simplified
	if (asw_drone_zig_zagging.GetBool() && GetNavigator()->GetCurWaypointFlags() & bits_WP_DONT_SIMPLIFY)
	{
		return false;
	}

	//Msg("updating enemy pos %f\n", gpGlobals->curtime);
	return true;
}



float CASW_Alien::GetGoalRepathTolerance( CBaseEntity *pGoalEnt, GoalType_t type, const Vector &curGoal, const Vector &curTargetPos )
{
	if (!ShouldUpdateEnemyPos())
		return 10000.0f;	// allow huge tolerance to prevent repath

	//return BaseClass::GetGoalRepathTolerance(pGoalEnt, type, curGoal, curTargetPos);
	float distToGoal = ( GetAbsOrigin() - curTargetPos ).Length() - GetNavigator()->GetArrivalDistance();
	float distMoved1Sec = GetSmoothedVelocity().Length();
	float result = 120;  // FIXME: why 120?

	if (distToGoal <= 100)
		return GetMotor()->MinStoppingDist(0.0f);
	
	if (distMoved1Sec > 0.0)
	{
		float t = distToGoal / distMoved1Sec;

		result = clamp( 120 * t, 0, 120 );
		// Msg("t %.2f : d %.0f  (%.0f)\n", t, result, distMoved1Sec );
	}
		
	if ( !pGoalEnt->IsPlayer() )
		result *= 1.20;
		
	return result;
}

void CASW_Alien::AddZigZagToPath(void) 
{
	// If already on a detour don't add a zigzag
	if (GetNavigator()->GetCurWaypointFlags() & bits_WP_TO_DETOUR)
	{
		return;
	}
	
	// If enemy isn't facing me or occluded, don't add a zigzag
	//if (HasCondition(COND_ENEMY_OCCLUDED) || !HasCondition ( COND_ENEMY_FACING_ME ))
	//{
		//return;
	//}

	Vector waypointPos = GetNavigator()->GetCurWaypointPos();
	Vector waypointDir = (waypointPos - GetAbsOrigin());

	// If the distance to the next node is greater than ZIG_ZAG_SIZE
	// then add a random zig/zag to the path
	if (waypointDir.LengthSqr() > ZIG_ZAG_SIZE)
	{
		// Pick a random distance for the zigzag (less that sqrt(ZIG_ZAG_SIZE)		
		float fZigZigDistance = random->RandomFloat( 100, 200 ); //30, 60 );
		int iZigZagSide = random->RandomInt(0,1);
		
		
		Msg("adding a zig zag of %f units\n", fZigZigDistance);		

		// Get me a vector orthogonal to the direction of motion
		VectorNormalize( waypointDir );
		Vector vDirUp(0,0,1);
		Vector vDir;
		CrossProduct( waypointDir, vDirUp, vDir);

		// Pick a random direction (left/right) for the zigzag
		if (iZigZagSide)
		{
			vDir = -1 * vDir;
		}

		// Get zigzag position in direction of target waypoint
		Vector zigZagPos = GetAbsOrigin() + waypointDir * 200;

		// Now offset 
		zigZagPos = zigZagPos + (vDir * fZigZigDistance);

		// Now make sure that we can still get to the zigzag position and the waypoint
		AIMoveTrace_t moveTrace1, moveTrace2;
		GetMoveProbe()->MoveLimit( NAV_GROUND, GetAbsOrigin(), zigZagPos, MASK_NPCSOLID, NULL, &moveTrace1);
		GetMoveProbe()->MoveLimit( NAV_GROUND, zigZagPos, waypointPos, MASK_NPCSOLID, NULL, &moveTrace2);
		if ( !IsMoveBlocked( moveTrace1 ) && !IsMoveBlocked( moveTrace2 ) )
		{
			m_bPerformingZigZag = true;
			GetNavigator()->PrependWaypoint( zigZagPos, NAV_GROUND, bits_WP_TO_DETOUR );
		}
	}
}

int CASW_Alien::TranslateSchedule( int scheduleType )
{
	if (scheduleType == SCHED_CHASE_ENEMY)
		return SCHED_ASW_ALIEN_CHASE_ENEMY;

	int i = BaseClass::TranslateSchedule(scheduleType);

	if ( i == SCHED_MELEE_ATTACK1 )
	{
		if ( ShouldStopBeforeMeleeAttack() )
		{
			return SCHED_ASW_ALIEN_SLOW_MELEE_ATTACK1;
		}
		return SCHED_ASW_ALIEN_MELEE_ATTACK1;
	}

	return i;
}


//-----------------------------------------------------------------------------
// Purpose: returns true if we can use this guy as an enemy
// Input  : *pEnemy - the potential enemy to be checked
// Output : returns true if we can use this guy as an enemy
//-----------------------------------------------------------------------------
bool CASW_Alien::IsValidEnemy( CBaseEntity *pEnemy )
{
	if ( pEnemy->Classify() == CLASS_ASW_MARINE )
	{
		CASW_Marine *pMarine = assert_cast< CASW_Marine * >( pEnemy );

		return !pMarine->IsIncap();
	}

	return BaseClass::IsValidEnemy( pEnemy );
}


// pushes aliens out of each other
void CASW_Alien::PerformPushaway()
{
	VPROF("CASW_Alien::PerformPushaway");
	SetupPushawayVector();

	AIMoveTrace_t moveTrace;
	unsigned testFlags = AITGM_IGNORE_FLOOR;
	GetMoveProbe()->TestGroundMove( GetLocalOrigin(), GetAbsOrigin() + m_vecLastPush, GetAITraceMask(), testFlags, &moveTrace );
	UTIL_SetOrigin( this, moveTrace.vEndPosition, true );

	// if we're close to stopping, zero our velocity
	if ( GetMotor()->GetCurSpeed() < 1.0f )
	{
		GetMotor()->SetMoveVel( Vector( 0,0,0 ) );
	}
	// if we were pushed, slow us down a bit
	else if ( m_bPushed )
	{
		float scale_vel = 1.0f - ( m_vecLastPush.Length2D() / asw_springcol_push_cap.GetFloat() );
		GetMotor()->SetMoveVel( GetMotor()->GetCurVel() * scale_vel );
	}
}


void CASW_Alien::SetupPushawayVector()
{
	CASW_Alien *pOtherAlien;
	Vector vecPush;
	vecPush.Init();
	bool m_bPushed = false;
	float flSpringColRadius = asw_springcol_radius.GetFloat();
	// go through all aliens
	int iAliens = ASWDirector()->GetNPCListCount();
	for ( int i = 0; i < iAliens; i++ )
	{
		pOtherAlien = ASWDirector()->GetNPCFromList( i );
		if ( pOtherAlien != this )
		{
			Vector diff_flat = m_vecLastPushAwayOrigin - pOtherAlien->GetAbsOrigin();
			diff_flat.z = 0;
			float dist = diff_flat.Length();
			VectorNormalize( diff_flat );
			// TODO: Customize springcolradius per alien type
			if ( dist < flSpringColRadius )		// if alien is too close, add a force from him to our push vector
			{
				dist -= flSpringColRadius * asw_springcol_core.GetFloat();
				if (dist < 1)
					dist = 1;
				float push_amount = flSpringColRadius / dist;
				vecPush += push_amount * diff_flat * asw_springcol_force_scale.GetFloat();
				m_bPushed = true;
			}
		}
	}

	// cap the push vector
	float over_length = vecPush.Length() / asw_springcol_push_cap.GetFloat();
	if (over_length > 1)
		vecPush /= over_length;

	// push out of players with equal force to total push from other drones
	int iMaxMarines = ASWGameResource()->GetMaxMarineResources();
	for ( int i = 0; i < iMaxMarines; i++ )
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( i );
		if ( !pMR )
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if ( !pMarine )
			continue;

		if ( pMarine->GetAttachedEntity() == this )
			continue;

		Vector diff_flat = m_vecLastPushAwayOrigin - pMarine->GetAbsOrigin();
		diff_flat.z = 0;
		float dist = diff_flat.Length();
		VectorNormalize( diff_flat );
		if ( dist < flSpringColRadius )		// if drone is too close, add a force from him to our push vector
		{
			dist -= flSpringColRadius * asw_springcol_core.GetFloat();
			if ( dist < 1 )
			{
				dist = 1;
			}
			float push_amount = flSpringColRadius / dist;
			vecPush += push_amount * diff_flat * asw_springcol_force_scale.GetFloat();
			m_bPushed = true;
		}
	}
	// cap the push vector
	over_length = vecPush.Length() / asw_springcol_push_cap.GetFloat();
	if ( over_length > 1 )
	{
		vecPush /= over_length;
	}

	// smooth the push vector
	m_vecLastPush = (m_vecLastPush * 2.0f + vecPush) / 3.0f;
	//Msg("%d Pushaway vector size %f\n", entindex(), m_vecLastPush.Length2D());
	if ( asw_springcol_debug.GetInt() == -1 ||
		asw_springcol_debug.GetInt() == entindex() )
	{
		float flYaw = UTIL_VecToYaw( m_vecLastPush );
		NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), flYaw, 64, 8, 255, 255, 0, 0, true, 0.1f );
	}
	m_vecLastPushAwayOrigin = GetAbsOrigin();
}

bool CASW_Alien::CanBePushedAway()
{
	// don't push away aliens that have low sight ('asleep')
	return !IsCurSchedule( CAI_ASW_SleepBehavior::SCHED_SLEEP_UNBURROW ) && ( m_SightRange != ASW_SIGHT_RANGE_SHORT );
}


AI_BEGIN_CUSTOM_NPC( asw_alien, CASW_Alien )
	DECLARE_CONDITION( COND_ASW_BEGIN_COMBAT_STUN )
	DECLARE_CONDITION( COND_PROTECT_TOO_FAR )
	DECLARE_CONDITION( COND_ASW_FLINCH )

	DECLARE_TASK(TASK_ASW_ALIEN_ZIGZAG)
	DECLARE_TASK(TASK_ASW_SPREAD_THEN_HIBERNATE)
	DECLARE_TASK(TASK_ASW_BUILD_PATH_TO_ORDER)
	DECLARE_TASK(TASK_ASW_ORDER_RETRY_WAIT)
	DECLARE_TASK(TASK_ASW_REPORT_BLOCKING_ENT)
	DECLARE_TASK(TASK_ASW_SWARM_WAIT)
	DECLARE_TASK(TASK_ASW_SWARM_PATH)
	DECLARE_TASK(TASK_ASW_COMBAT_STUN)
	DECLARE_ACTIVITY( ACT_MELEE_ATTACK1_HIT )
	DECLARE_ACTIVITY( ACT_MELEE_ATTACK2_HIT )

	DECLARE_ANIMEVENT( AE_WEAK_FRONT )
	DECLARE_ANIMEVENT( AE_WEAK_FRONT_END )
	DECLARE_ANIMEVENT( AE_WEAK_BEHIND )
	DECLARE_ANIMEVENT( AE_WEAK_BEHIND_END )

	//=========================================================
	// > SCHED_ASW_ALIEN_CHASE_ENEMY
	//=========================================================
	DEFINE_SCHEDULE
	(
		SCHED_ASW_ALIEN_CHASE_ENEMY,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_CHASE_ENEMY_FAILED"
		//"		TASK_SET_TOLERANCE_DISTANCE		24"
		"		TASK_GET_PATH_TO_ENEMY			300"
		"		TASK_RUN_PATH					0"
		//"		TASK_ASW_ALIEN_ZIGZAG			0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_TASK_FAILED"
		"		COND_HEAR_DANGER"
	)

	// Same as base melee attack1, minus the TASK_STOP_MOVING
	DEFINE_SCHEDULE
	(
		SCHED_ASW_ALIEN_MELEE_ATTACK1,

		"	Tasks"

		"		TASK_FACE_ENEMY			0"
		"		TASK_ANNOUNCE_ATTACK	1"	// 1 = primary attack
		"		TASK_MELEE_ATTACK1		1"
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_OCCLUDED"
	);

	DEFINE_SCHEDULE
		(
		SCHED_ASW_ALIEN_SLOW_MELEE_ATTACK1,

		"	Tasks"

		"		TASK_STOP_MOVING		1"
		"		TASK_WAIT				0.1"
		"		TASK_FACE_ENEMY			0"
		"		TASK_ANNOUNCE_ATTACK	1"	// 1 = primary attack
		"		TASK_MELEE_ATTACK1		1"
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_OCCLUDED"
		);

	

	DEFINE_SCHEDULE
	(
		SCHED_ASW_SPREAD_THEN_HIBERNATE,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_ASW_SPREAD_THEN_HIBERNATE	0"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"		TASK_SET_SCHEDULE				SCHEDULE:SCHED_IDLE_STAND"
		"	"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ASW_ORDER_MOVE,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_ASW_RETRY_ORDERS"
		"		TASK_ASW_BUILD_PATH_TO_ORDER	0"
		"		TASK_WALK_PATH			9999"
		"		TASK_WAIT_FOR_MOVEMENT	0"		// 0 is spread if fail to build path
		"		TASK_WAIT_PVS			0"
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"	// in deference to scripted schedule where the enemy was slammed, thus no COND_NEW_ENEMY
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_SMELL"
		"		COND_PROVOKED"
		"		COND_HEAR_COMBAT"
		"		COND_HEAR_BULLET_IMPACT"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ASW_RETRY_ORDERS,

		"	Tasks"
		//"		TASK_ASW_REPORT_BLOCKING_ENT	0"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_ASW_SPREAD_THEN_HIBERNATE"
		"		TASK_ASW_ORDER_RETRY_WAIT		1"	// this will fail the schedule if we've retried too many times
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_ASW_RETRY_ORDERS"
		"		TASK_ASW_BUILD_PATH_TO_ORDER	1"		// 1 is no spread if fail to build path
		"		TASK_WALK_PATH			9999"
		"		TASK_WAIT_FOR_MOVEMENT	0"		// 0 is spread if fail to build path
		"		TASK_WAIT_PVS			0"
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"	// in deference to scripted schedule where the enemy was slammed, thus no COND_NEW_ENEMY
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_SMELL"
		"		COND_PROVOKED"
		"		COND_HEAR_COMBAT"
		"		COND_HEAR_BULLET_IMPACT"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ASW_COMBAT_STUN,
		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_SET_ACTIVITY			ACTIVITY:ACT_BIG_FLINCH"
		"		TASK_ASW_COMBAT_STUN		0"
		""
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ASW_SWARM_PATH,

		"	Tasks"
		"		TASK_ASW_SWARM_WAIT			0"
		"		TASK_ASW_SWARM_PATH			0"
		"		TASK_SET_SCHEDULE			SCHEDULE:SCHED_ASW_SWARM_PATH"
		""
		"	Interrupts"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_PHYSICS_DAMAGE"
		"		COND_REPEATED_DAMAGE"
	)
	

AI_END_CUSTOM_NPC()



int CASW_Alien::SelectMotive()
{
	int schedule = 0;
	// check if we have any alien orders to follow
	switch ( GetMotive()->m_nMotive )
	{
	case ASW_MOTIVE_MOVE_TO_IGNORE_MARINES:
		{
			IgnoreMarines( true );
			schedule = SCHED_ASW_ORDER_MOVE;			
		}
		break;
	case ASW_MOTIVE_SPREAD_HIBERNATE:
	case ASW_MOTIVE_MOVE_TO:
		{
			IgnoreMarines( false );
			schedule = SCHED_ASW_ORDER_MOVE;			
		}
		break;
	case ASW_MOTIVE_MOVE_TO_NEAREST_MARINE:
		{
			float marine_distance;
			// refresh our order target, in case the one passed in by the orders is no longer the nearest
			GetMotive()->m_hObject = UTIL_ASW_NearestMarine( GetAbsOrigin(), marine_distance );
			IgnoreMarines( false );
			schedule = SCHED_ASW_ORDER_MOVE;			
		}
		break;
	case ASW_MOTIVE_HIBERNATE:
		{
			IgnoreMarines( false );
			schedule = SCHED_IDLE_STAND;
			SetMotive( ASW_MOTIVE_NONE, vec3_origin, NULL );
		}
		break;
	case ASW_MOTIVE_NONE:	
	default:
		{
			// nothing
		}
	}
	return schedule;
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
int CASW_Alien::SelectScriptSchedule()
{
	if ( m_SwarmNPCInstance )
	{
		if ( m_ScheduleState.bScheduleWasInterrupted && IsCurSchedule( SCHED_ASW_SWARM_PATH, false ) )
		{
			delete m_SwarmNPCInstance;
			m_SwarmNPCInstance = NULL;
			SetIdealState( NPC_STATE_COMBAT );
			SetState( NPC_STATE_COMBAT );

			return SelectSchedule();
		}
		else
		{
			return SCHED_ASW_SWARM_PATH;
		}
	}

	return BaseClass::SelectScriptSchedule();
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
int CASW_Alien::SelectSchedule( void )
{
	// see if our alien orders want to schedule something
	int order_schedule = SelectMotive();
	if (order_schedule > 0)
	{
		//Msg("SelectSchedule picked alien orders\n");
		return order_schedule;
	}

	if ( !BehaviorSelectSchedule() )
	{
	}

	return BaseClass::SelectSchedule();
}

ConVar asw_drone_death_force_pitch( "asw_drone_death_force_pitch", "-10", FCVAR_CHEAT, "Tilt the angle of death forces on alien ragdolls" );
ConVar asw_drone_death_force( "asw_drone_death_force", "5", FCVAR_CHEAT, "Scale for alien death forces" );

Vector CASW_Alien::CalcDeathForceVector( const CTakeDamageInfo &info )
{
	if ( !( info.GetDamageType() & DMG_BLAST || info.GetDamageType() & DMG_BURN ) )
	{
		// normalize force for non-explosive weapons, as they each have different fire rates/forces
		// TODO: Tilt force vector upwards a bit

		float flDesiredForceScale = asw_drone_death_force.GetFloat() * 10000.0f;
		float flMassScale = 1.0f;
		if ( VPhysicsGetObject() )
		{
			flMassScale = 1.0f / ( VPhysicsGetObject()->GetMass() * 300.0f );		// using drone's mass as a baseline
		}

		CBaseEntity *pForce = info.GetInflictor();
		if ( !pForce )
		{
			pForce = info.GetAttacker();
		}
		Vector forceVector = vec3_origin;

		if ( pForce )
		{
			forceVector = GetAbsOrigin() - pForce->GetAbsOrigin();
			forceVector.NormalizeInPlace();

			return forceVector * flDesiredForceScale * flMassScale;
		}
		else
		{
			forceVector.x = random->RandomFloat( -1.0f, 1.0f );
			forceVector.y = random->RandomFloat( -1.0f, 1.0f );
			forceVector.z = 0.0;
			return forceVector * flDesiredForceScale * flMassScale;
		}
	}
	return BaseClass::CalcDeathForceVector( info );
}

void CASW_Alien::Event_Killed( const CTakeDamageInfo &info )
{
	// remove ourselves from enemy target slot.
	SetEnemy( NULL );

	if (asw_debug_alien_damage.GetBool())
		Msg("%f alien killed\n", gpGlobals->curtime);

	if (ASWGameRules())
	{
		ASWGameRules()->AlienKilled(this, info);
	}
	if ( m_pNPCGroup )
	{
		m_pNPCGroup->OnNPCKilled( this );
	}

	CASW_GameStats.Event_AlienKilled( this, info );

	if (m_hSpawner.Get())
		m_hSpawner->AlienKilled(this);

	//bool bRagdollCreated = Dissolve( NULL, gpGlobals->curtime, false, ENTITY_DISSOLVE_ELECTRICAL );

	bool bFrozen = false;
	if ( m_flFrozen >= 0.1f )
	{
		bFrozen = true;
		CreateASWServerStatue( this, COLLISION_GROUP_NONE );
		BaseClass::Event_Killed( CTakeDamageInfo( info.GetAttacker(), info.GetAttacker(), info.GetDamage(), DMG_GENERIC | DMG_REMOVENORAGDOLL | DMG_PREVENT_PHYSICS_FORCE ) );
		RemoveDeferred();
		BuffManager()->OnOuterEvent_Killed( info );
		return;
	}
	else
	{
		BaseClass::Event_Killed(info);
	}

	if ( !bFrozen && !ShouldGib(info) )
	{
		const unsigned int nDamageTypesThatCauseHurling = 
			DMG_VEHICLE | DMG_BLAST  | DMG_SONIC | 
			DMG_PHYSGUN | DMG_PLASMA | DMG_BLAST_SURFACE ;
		SetCollisionGroup(ASW_COLLISION_GROUP_PASSABLE);	// don't block marines by dead bodies
		if ( (info.GetDamageType()	&  nDamageTypesThatCauseHurling)							&&
			  gpGlobals->curtime	>  sm_flLastHurlTime + asw_drone_hurl_interval.GetFloat()	&&
			  random->RandomFloat()	<= asw_drone_hurl_chance.GetFloat() )
		{
			m_nDeathStyle = kDIE_HURL;
			sm_flLastHurlTime = gpGlobals->curtime;
		}
	}

	DropLoot( info );

	BuffManager()->OnOuterEvent_Killed( info );
}

void CASW_Alien::DropLoot( const CTakeDamageInfo &info )
{
	ASWLootManager()->SpawnLoot( this, info );
}

void CASW_Alien::StartBurrowed( int iBurrowType ) 
{
	if ( CanStartBurrowed() ) 
	{
		m_iStartBurrowed = iBurrowType; 
		if ( m_iStartBurrowed )
		{
			AddEffects( EF_NODRAW );
			AddEffects( EF_NOSHADOW );
			AddFlag( FL_NOTARGET );
			AddSpawnFlags( SF_NPC_GAG );

			AddSolidFlags( FSOLID_NOT_SOLID );
			m_takedamage = DAMAGE_NO;

			SetActivity( ACT_ALIEN_BURROW_IDLE );
			// TODO: Support different burrow idles (wall, floor, etc.)
		}
	}
}

void CASW_Alien::InputBreakWaitForScript(inputdata_t &inputdata)
{
	if (IsCurSchedule( SCHED_WAIT_FOR_SCRIPT ))
	{
		SetSchedule(SCHED_IDLE_STAND);
	}
}

void CASW_Alien::GatherConditions()
{
	BaseClass::GatherConditions();

	// Not sure what this is about, so leaving it for now??
	if ( HasCondition( COND_NEW_ENEMY ) && !IsMotive( ASW_MOTIVE_MOVE_TO_IGNORE_MARINES ) )	// if we're not ignoring marines, finish our orders once we spot an enemy
	{
		SetMotive( ASW_MOTIVE_NONE, vec3_origin, NULL );
	}

	if ( m_bBehaviorParameterChanged )
	{
		SetCondition( COND_BEHAVIOR_PARAMETERS_CHANGED );
		m_bBehaviorParameterChanged = false;
	}
}

// if we arrive at our destination, clear our orders
void CASW_Alien::OnMovementComplete()
{
	if ( ShouldClearOrdersOnMovementComplete() )
	{
		SetMotive( ASW_MOTIVE_NONE, vec3_origin, NULL );
	}

	BaseClass::OnMovementComplete();
}

bool CASW_Alien::ShouldClearOrdersOnMovementComplete()
{
	if ( !IsMotive( ASW_MOTIVE_NONE ) )
	{
		if ( IsMotive( ASW_MOTIVE_SPREAD_HIBERNATE ) && GetMotive()->HasDebugFlags( ASW_MOTIVE_FLAGS_DEBUG_FAILEDTOMOVE ) )
		{
			// should try to repath?
			// or go to a schedule where we wait X seconds, then try to repath?
		}
		// check if we finished trying to chase a marine, but don't have an enemy yet
		//		this means the marine probably moved somewhere else and we need to chase after him again
		if ( IsMotive( ASW_MOTIVE_MOVE_TO_NEAREST_MARINE ) && !GetEnemy())
		{
			float marine_distance;
			CBaseEntity *pMarine = UTIL_ASW_NearestMarine(GetAbsOrigin(), marine_distance);
			if (pMarine)
			{
				// don't clear orders, this'll make the alien's selectschedule do the marine chase again
				return false;
			}
		}
	}

	return true;
};

void CASW_Alien::IgnoreMarines(bool bIgnoreMarines)
{
	static int g_GeneralConditions[] = 
	{
		COND_CAN_MELEE_ATTACK1,
		COND_CAN_MELEE_ATTACK2,
		COND_CAN_RANGE_ATTACK1,
		COND_CAN_RANGE_ATTACK2,
		COND_ENEMY_DEAD,
		COND_HEAR_BULLET_IMPACT,
		COND_HEAR_COMBAT,
		COND_HEAR_DANGER,
		COND_HEAR_PHYSICS_DANGER,
		COND_NEW_ENEMY,
		COND_PROVOKED,
		COND_SEE_ENEMY,
		COND_SEE_FEAR,
		COND_SMELL,
	};

	static int g_DamageConditions[] = 
	{
		COND_HEAVY_DAMAGE,
		COND_LIGHT_DAMAGE,
		COND_RECEIVED_ORDERS,
	};

	ClearIgnoreConditions( g_GeneralConditions, ARRAYSIZE(g_GeneralConditions) );
	ClearIgnoreConditions( g_DamageConditions, ARRAYSIZE(g_DamageConditions) );

	if (bIgnoreMarines)
	{
		SetIgnoreConditions( g_GeneralConditions, ARRAYSIZE(g_GeneralConditions) );
		SetIgnoreConditions( g_DamageConditions, ARRAYSIZE(g_DamageConditions) );	
		GetMotive()->SetFlags( ASW_MOTIVE_FLAGS_IGNORE_ENEMIES );
	}
}

// we're blocking a fellow alien from spawning, let's move a short distance
void CASW_Alien::MoveAside()
{
	if (!GetEnemy() && !IsMoving())
	{
		// random nearby position
		if ( !GetNavigator()->SetWanderGoal( 90, 200 ) )
		{
			if ( !GetNavigator()->SetRandomGoal( 150.0f ) )
			{
				return;	// couldn't find a wander spot
			}
		}
		//SetSchedule(SCHED_IDLE_WALK);
	}
}

void CASW_Alien::ASW_Ignite( float flFlameLifetime, float flBurnDamage, CBaseEntity *pAttacker )
{
	if (AllowedToIgnite())
	{
		if( IsOnFire() )
			return;

		AddFlag( FL_ONFIRE );
		m_bOnFire = true;
		if (ASWBurning())
			ASWBurning()->BurnEntity( this, pAttacker, flFlameLifetime, 1.0f, flBurnDamage );

		m_OnIgnite.FireOutput( this, this );
	}
}

void CASW_Alien::Extinguish()
{
	m_bOnFire = false;
	if (ASWBurning())
		ASWBurning()->Extinguish(this);
	RemoveFlag( FL_ONFIRE );
}

bool CASW_Alien::IsMeleeAttacking()
{
	return (GetTask() && (GetTask()->iTask == TASK_MELEE_ATTACK1));
}

void CASW_Alien::MeleeAttack( float distance, float damage, QAngle &viewPunch, Vector &shove )
{
}

bool CASW_Alien::Knockback( Vector vecThrowVel )
{
	/*
	Vector end = GetAbsOrigin() + vecForce;	// todo: divide by mass, etc
	trace_t tr;
	UTIL_TraceEntity( this, GetAbsOrigin(), end, MASK_NPCSOLID, &tr );
	if (tr.allsolid)
		return false;

	if( tr.fraction > 0 )
	{	
		SetAbsOrigin(tr.endpos);
		return true;
	}
	return false;*/
	//Vector newVel = GetAbsVelocity();

	// throw alien away
	SetAbsVelocity( vecThrowVel );
	SetGroundEntity( NULL );	

	return true;
}

void CASW_Alien::UpdateEfficiency( bool bInPVS )
{
	// Sleeping NPCs always dormant
	if ( GetSleepState() != AISS_AWAKE )
	{
		SetEfficiency( AIE_DORMANT );
		return;
	}

	m_bInChoreo = ( GetState() == NPC_STATE_SCRIPT || IsCurSchedule( SCHED_SCENE_GENERIC, false ) );

#ifndef _RETAIL
	if ( !(ai_use_think_optimizations.GetBool() && ai_use_efficiency.GetBool()) )
	{
		SetEfficiency( AIE_NORMAL );
		SetMoveEfficiency( AIME_NORMAL );
		return;
	}
#endif		

	bool bInVisibilityPVS = ( UTIL_FindClientInVisibilityPVS( edict() ) != NULL );

	//if ( bInPVS && MarineNearby(1024) ) 
	if ( bInPVS && MarineCanSee(384, 1.0f) ) 
	{
		SetMoveEfficiency( AIME_NORMAL );
	}
	else
	{
		SetMoveEfficiency( AIME_EFFICIENT );
	}

	//---------------------------------

	if ( !IsRetail() && ai_efficiency_override.GetInt() > AIE_NORMAL && ai_efficiency_override.GetInt() <= AIE_DORMANT )
	{
		SetEfficiency( (AI_Efficiency_t)ai_efficiency_override.GetInt() );
		return;
	}

	// Some conditions will always force normal
	if ( gpGlobals->curtime - GetLastAttackTime() < .15 )
	{
		SetEfficiency( AIE_NORMAL );
		return;
	}

	bool bFramerateOk = ( gpGlobals->frametime < ai_frametime_limit.GetFloat() );

	if ( IsForceGatherConditionsSet() || 
		 gpGlobals->curtime - GetLastAttackTime() < .2 ||
		 gpGlobals->curtime - m_flLastDamageTime < .2 ||
		 ( GetState() < NPC_STATE_IDLE || GetState() > NPC_STATE_SCRIPT ) ||
		 ( ( bInPVS || bInVisibilityPVS ) && 
		   ( ( GetTask() && !TaskIsRunning() ) ||
			 GetTaskInterrupt() > 0 ||
			 m_bInChoreo ) ) )
	{
		SetEfficiency( ( bFramerateOk ) ? AIE_NORMAL : AIE_EFFICIENT );
		return;
	}

	SetEfficiency( ( bFramerateOk ) ? AIE_EFFICIENT : AIE_VERY_EFFICIENT );
}

void CASW_Alien::OnRestore()
{
	BaseClass::OnRestore();
	m_LagCompensation.Init(this);
}

// checks if a marine can see us
//  caches the results and won't recheck unless the specified interval has passed since the last check
bool CASW_Alien::MarineCanSee(int padding, float interval)
{
	if (gpGlobals->curtime >= m_fLastMarineCanSeeTime + interval)
	{
		bool bCorpseCanSee = false;
		m_bLastMarineCanSee = (UTIL_ASW_AnyMarineCanSee(GetAbsOrigin(), padding, bCorpseCanSee) != NULL) || bCorpseCanSee;
		m_fLastMarineCanSeeTime = gpGlobals->curtime;
	}
	return m_bLastMarineCanSee;
}

void CASW_Alien::OnDifficultyChanged( int iDifficulty )
{
	if ( m_ScriptScope.IsInitialized() )
	{
		HSCRIPT hScript = m_ScriptScope.LookupFunction( "ApplyQuality" );
		if ( hScript )
		{
			g_pScriptVM->Call( hScript, m_ScriptScope );
		}
	}
	else
	{
		Warning( "Alien %s without script!\n", GetClassname() );
	}
}



void CASW_Alien::Ignite( float flFlameLifetime, bool bNPCOnly, float flSize, bool bCalledByLevelDesigner )
{
	return;	// use ASW_Ignite instead
}

bool CASW_Alien::ShouldMoveSlow() const
{
	// by default, aliens don't slow down when shot (see the Drone for an example of one that does)
	return false;
}

bool CASW_Alien::ModifyAutoMovement( Vector &vecNewPos )
{
	// melee auto movement on the drones seems way too fast
	float fFactor = 1.0f;
	if (ShouldMoveSlow())
	{
		fFactor *= asw_alien_hurt_speed.GetFloat() * 0.1f;
		Vector vecRelPos = vecNewPos - GetAbsOrigin();
		vecRelPos *= fFactor;
		vecNewPos = GetAbsOrigin() + vecRelPos;
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Get the ideal movement speed of the NPC.
//-----------------------------------------------------------------------------
float CASW_Alien::GetIdealSpeed() const
{
	// If we have a script - use it.
	CScriptScope *pScope = const_cast<CScriptScope*>( &m_ScriptScope );	
	if ( pScope->IsInitialized() )
	{
		// Hack to get rid of const needed to use the BaseAnimating calls.
		CASW_Alien *pNPC = const_cast<CASW_Alien*>( this );

		// Initial speed and playback rate.
		float flAnimationSpeed = BaseClass::GetIdealSpeed();
		float flNPCSpeed = flAnimationSpeed;
		float flRate = 1.0f;

		// Quick and dirty to get it in.
		int iSequence = pNPC->GetSequence();
		Activity iActivity = pNPC->GetSequenceActivity( iSequence );
		if ( iActivity == ACT_RUN )
		{
			flNPCSpeed = m_nSpeedRun * pNPC->GetMovementSpeedModifier();
		}
		else if ( iActivity == ACT_WALK )
		{
			flNPCSpeed = m_nSpeedWalk * pNPC->GetMovementSpeedModifier();
		}

		// if the alien is hurt, move slower	
		if ( ShouldMoveSlow() )
		{
			flNPCSpeed *= asw_alien_hurt_speed.GetFloat() * m_flMultSpeed;
		}

		// Return walk for walk and everything that isn't a run currently.
		if ( flAnimationSpeed > FLT_EPSILON && flAnimationSpeed < flNPCSpeed )
		{
			flRate = flNPCSpeed / flAnimationSpeed;
		}

		// Set the playback rate and adjust speed.
		Assert( IsFinite( flRate ) );
		pNPC->SetPlaybackRate( flRate );

		return flNPCSpeed;
	}
	else
	{
		// if the alien is hurt, move slower	
		if (ShouldMoveSlow())
			return BaseClass::GetIdealSpeed() * asw_alien_hurt_speed.GetFloat() * m_flMultSpeed;

		return BaseClass::GetIdealSpeed() * m_flMultSpeed;
	}
}

void CASW_Alien::ElectroStun( float flStunTime )
{
	if (m_fHurtSlowMoveTime < gpGlobals->curtime + flStunTime)
		m_fHurtSlowMoveTime = gpGlobals->curtime + flStunTime;

	m_bElectroStunned = true;

	// can't jump after being elecrostunned
	CapabilitiesRemove( bits_CAP_MOVE_JUMP );
}

void CASW_Alien::ElectroShockSmall( void )
{
	float flStunTime = 0.5;
	if (m_fHurtSlowMoveTime < gpGlobals->curtime + flStunTime)
		m_fHurtSlowMoveTime = gpGlobals->curtime + flStunTime;

	if (m_flElectroShockSmallTime < gpGlobals->curtime + flStunTime)
		m_flElectroShockSmallTime = gpGlobals->curtime + flStunTime;

	m_bElectroShockSmall = true;

	// can't jump after being elecrostunned
	//CapabilitiesRemove( bits_CAP_MOVE_JUMP );
}

// this shock causes a stumble and a bigger slow move time
void CASW_Alien::ElectroShockBig( Vector vecForce, Vector vecPos )
{
	float flStunTime = 1.5;
	if (m_fHurtSlowMoveTime < gpGlobals->curtime + flStunTime)
		m_fHurtSlowMoveTime = gpGlobals->curtime + flStunTime;

	if (m_flElectroShockBigTime < gpGlobals->curtime + flStunTime)
		m_flElectroShockBigTime = gpGlobals->curtime + flStunTime;

	m_bElectroShockBig = true;

	Knockback( vecForce );
	ForceFlinch( vecPos );

	// can't jump after being elecrostunned
	//CapabilitiesRemove( bits_CAP_MOVE_JUMP );
}

void CASW_Alien::SetSightRange( ASW_Sight_Range range )
{
	m_SightRange = range;
	switch( m_SightRange )
	{
	case ASW_SIGHT_RANGE_SHORT: 
		{
			SetDistSwarmSense( 256.0f );
			SetDistLook( 256.0f );		
			m_flDistTooFar = 256.0f;		// seems this is used as an early out for checking attack conditions or not, also for LOS?
		}
		break;
	case ASW_SIGHT_RANGE_DEFAULT: 
		{
			SetDistSwarmSense( 576.0f);
			SetDistLook( 768.0f );		
			m_flDistTooFar = 1500.0f;
		}
		break;
	case ASW_SIGHT_RANGE_LONG: 
		{
			SetDistSwarmSense( 1152.0f );
			SetDistLook( 1536.0f );
			m_flDistTooFar = 2000.0f;
		}
		break;
	case ASW_SIGHT_RANGE_EXTRA_LONG:
		{
			SetDistSwarmSense( 1200.0f );
			SetDistLook( 1768.0f );
			m_flDistTooFar = 2200.0f;
		}
		break;
	case ASW_SIGHT_RANGE_INVALID:
		{
			Msg( "Warning: Invalid sight range on %s\n", GetClassname() );
		}
		break;
	}
}

#define ASW_WAKE_NEIGHBOURS_RANGE 384.0f

void CASW_Alien::WakeUpNeighbours()
{
	CASW_Alien *npc = gEntList.NextEntByClass( (CASW_Alien *)NULL );
	while ( npc )
	{
		if ( npc->GetHealth() > 0 && npc->GetSightRange() == ASW_SIGHT_RANGE_SHORT )
		{
			if ( GetAbsOrigin().DistTo( npc->GetAbsOrigin() ) < ASW_WAKE_NEIGHBOURS_RANGE )
			{
				CAI_ASW_Behavior *pCurrent = npc->GetPrimaryASWBehavior();
				if ( !pCurrent || pCurrent->Classify() != BEHAVIOR_CLASS_PROTECT )
				{
					npc->SetSightRange( ASW_SIGHT_RANGE_LONG );
					npc->SendBehaviorEvent( NULL, BEHAVIOR_EVENT_AWAKEN, 0, true );
				}
			}
		}
		npc = gEntList.NextEntByClass(npc);
	}
}

void CASW_Alien::ForceFlinch( const Vector &vecSrc )
{	
	SetCondition( COND_HEAVY_DAMAGE );
}

// TODO: Turn this into a buff and fix stacking/overlapping
void CASW_Alien::SetTargetPainted( bool bPainted, float flDamageScale )
{
	m_bTargetPainted = bPainted;
	if ( !bPainted )
	{
		m_flTargetPaintDamageScale = 0.0f;
	}
	else
	{
		m_flTargetPaintDamageScale = MAX( flDamageScale, m_flTargetPaintDamageScale );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Function called by script to determine player skill.
//-----------------------------------------------------------------------------
int CASW_Alien::FromScript_GetSkill()
{
	// Skill level is 1-4, 1 = Easy, 2 = Normal, 3 = Hard, 4 = Insane.
	int nSkillLevel = ASWGameRules()->GetSkillLevel();
	Assert ( nSkillLevel >= 1 && nSkillLevel <= 4 );
	return nSkillLevel;
}

//-----------------------------------------------------------------------------
// Purpose: Function called by script to determine mission difficulty.
//-----------------------------------------------------------------------------
int CASW_Alien::FromScript_GetDifficulty()
{
	// Mission level is 2-10, 1 = Easy and 10 = Insane.
	int nMissionDifficulty = ASWGameRules()->GetMissionDifficulty();
	return nMissionDifficulty;
}

//-----------------------------------------------------------------------------
// Purpose: Function called by script to determine number of marines in this mission
//-----------------------------------------------------------------------------
int CASW_Alien::FromScript_GetStartingMarines()
{
	return ASWGameResource() ? ASWGameResource()->GetStartingMarineCount() : 1;
}

//-----------------------------------------------------------------------------
// Purpose: Function called by script to get alien quality
//-----------------------------------------------------------------------------
int CASW_Alien::FromScript_GetAlienQuality()
{
	return (int) GetAlienQuality();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
float CASW_Alien::FromScript_GetPercent()
{
	return RandomFloat( 0.0f, 100.0f );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Alien::GetFloatFromScriptTable( HSCRIPT hTable, const char *pszVarName, float &flValue )
{
	bool bResult;
	ScriptVariant_t	ValueVariant;

	bResult = g_pScriptVM->GetValue( hTable, pszVarName, &ValueVariant );
	if ( ValueVariant.m_type == FIELD_FLOAT )
	{
		flValue = ValueVariant;
	}
	else if ( ValueVariant.m_type == FIELD_INTEGER )
	{
		flValue = ( float )( ( int )ValueVariant );
	}
	else
	{
		bResult = false;
	}
	g_pScriptVM->ReleaseValue( ValueVariant );

	return bResult;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Alien::GetIntFromScriptTable( HSCRIPT hTable, const char *pszVarName, int &nValue )
{
	bool bResult;
	ScriptVariant_t	ValueVariant;

	bResult = g_pScriptVM->GetValue( hTable, pszVarName, &ValueVariant );
	if ( ValueVariant.m_type == FIELD_INTEGER )
	{
		nValue = ValueVariant;
	}
	else if ( ValueVariant.m_type == FIELD_FLOAT )
	{
		nValue = ( int )( ( float )ValueVariant );
	}
	else
	{
		bResult = false;
	}
	g_pScriptVM->ReleaseValue( ValueVariant );

	return bResult;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Alien::GetBoolFromScriptTable( HSCRIPT hTable, const char *pszVarName, bool &bValue )
{
	bool bResult;
	ScriptVariant_t	ValueVariant;

	bResult = g_pScriptVM->GetValue( hTable, pszVarName, &ValueVariant );
	if ( ValueVariant.m_type == FIELD_BOOLEAN )
	{
		bValue = ValueVariant;
	}
	else
	{
		bResult = false;
	}

	g_pScriptVM->ReleaseValue( ValueVariant );

	return bResult;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Alien::GetStringFromScriptTable( HSCRIPT hTable, const char *pszVarName, CUtlString &sValue )
{
	bool bResult;
	ScriptVariant_t	ValueVariant;

	bResult = g_pScriptVM->GetValue( hTable, pszVarName, &ValueVariant );
	if ( ValueVariant.m_type == FIELD_CSTRING )
	{
		sValue = ValueVariant;
	}
	else
	{
		bResult = false;
	}

	g_pScriptVM->ReleaseValue( ValueVariant );

	return bResult;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Alien::FromScript_AddShotType( const char *pszShotName, HSCRIPT hTable )
{
	CASW_AlienShot *pShot = GetShot( pszShotName );
	if ( !pShot )
	{
		int nIndex = m_shots.AddToTail();
		pShot = &m_shots[ nIndex ];
	}

	pShot->m_strName = pszShotName;
	GetFloatFromScriptTable( hTable, "size", pShot->m_flSize );
	GetFloatFromScriptTable( hTable, "damage_direct", pShot->m_flDamage_direct );
	GetFloatFromScriptTable( hTable, "damage_splash", pShot->m_flDamage_splash );
	GetFloatFromScriptTable( hTable, "seek_strength", pShot->m_flSeek_strength );
	GetFloatFromScriptTable( hTable, "gravity", pShot->m_flGravity );
	GetFloatFromScriptTable( hTable, "fuse", pShot->m_flFuse );
	GetFloatFromScriptTable( hTable, "bounce", pShot->m_flBounce );
	GetBoolFromScriptTable( hTable, "shootable", pShot->m_bShootable );
	GetStringFromScriptTable( hTable, "model", pShot->m_strModel );
	GetStringFromScriptTable( hTable, "sound_spawn", pShot->m_strSound_spawn );
	GetStringFromScriptTable( hTable, "sound_hitNPC", pShot->m_strSound_hitNPC );
	GetStringFromScriptTable( hTable, "sound_hitWorld", pShot->m_strSound_hitWorld );
	GetStringFromScriptTable( hTable, "particles_trail", pShot->m_strParticles_trail );
	GetStringFromScriptTable( hTable, "particles_hit", pShot->m_strParticles_hit );

	// Precache resources
	if ( !pShot->m_strModel.IsEmpty() )
		PrecacheModel( pShot->m_strModel );

	if ( !pShot->m_strSound_spawn.IsEmpty() )
		PrecacheScriptSound( pShot->m_strSound_spawn );

	if ( !pShot->m_strSound_hitNPC.IsEmpty() )
		PrecacheScriptSound( pShot->m_strSound_hitNPC );

	if ( !pShot->m_strSound_hitWorld.IsEmpty() )
		PrecacheScriptSound( pShot->m_strSound_hitWorld );

	if ( !pShot->m_strParticles_trail.IsEmpty() )
		PrecacheParticleSystem( pShot->m_strParticles_trail );

	if ( !pShot->m_strParticles_hit.IsEmpty() )
		PrecacheParticleSystem( pShot->m_strParticles_hit );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Alien::FromScript_AddVolleyType( const char *pszVolleyName, HSCRIPT hTable )
{
	CASW_AlienVolley *pVolley = GetVolley( pszVolleyName );
	if ( !pVolley )
	{
		int nIndex = m_volleys.AddToTail();
		pVolley = &m_volleys[ nIndex ];
	}

	pVolley->m_strName = pszVolleyName;

	ScriptVariant_t	KeyVariant;
	ScriptVariant_t	ValueVariant;

	int nInterator = 0;
	int nNumIndices = g_pScriptVM->GetNumTableEntries( hTable );
	for( int i = 0; i < nNumIndices; i++ )
	{
		nInterator = g_pScriptVM->GetKeyValue( hTable, nInterator, &KeyVariant, &ValueVariant );

		if ( ValueVariant.m_type == FIELD_HSCRIPT )
		{
			HSCRIPT hVolleyRound = ValueVariant;
			CUtlString sShotType;
			int nIndex = pVolley->m_rounds.AddToTail();
			GetFloatFromScriptTable( hVolleyRound, "time", pVolley->m_rounds[ nIndex ].m_flTime );
			GetStringFromScriptTable( hVolleyRound, "shot_type", sShotType );
			pVolley->m_rounds[ nIndex ].m_nShot_type = GetShotIndex( sShotType );
			GetFloatFromScriptTable( hVolleyRound, "start_angle", pVolley->m_rounds[ nIndex ].m_flStartAngle );
			GetFloatFromScriptTable( hVolleyRound, "end_angle", pVolley->m_rounds[ nIndex ].m_flEndAngle );
			GetIntFromScriptTable( hVolleyRound, "num_shots", pVolley->m_rounds[ nIndex ].m_nNumShots );
			GetFloatFromScriptTable( hVolleyRound, "shot_delay", pVolley->m_rounds[ nIndex ].m_flShotDelay );
			GetFloatFromScriptTable( hVolleyRound, "speed", pVolley->m_rounds[ nIndex ].m_flSpeed );
			GetFloatFromScriptTable( hVolleyRound, "offset_x", pVolley->m_rounds[ nIndex ].m_flHorizontalOffset );	
		}

		g_pScriptVM->ReleaseValue( KeyVariant );
		g_pScriptVM->ReleaseValue( ValueVariant );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_AlienVolley *CASW_Alien::GetVolley( const char *pszVolleyName )
{
	for( int nIndex = 0; nIndex < m_volleys.Count(); nIndex++ )
	{
		if ( m_volleys[ nIndex ].m_strName == pszVolleyName )
		{
			return &m_volleys[ nIndex ];
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CASW_Alien::GetVolleyIndex( const char *pszVolleyName )
{
	for( int nIndex = 0; nIndex < m_volleys.Count(); nIndex++ )
	{
		if ( m_volleys[ nIndex ].m_strName == pszVolleyName )
		{
			return nIndex;
		}
	}
	return -1;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_AlienShot *CASW_Alien::GetShot( const char *pszShotName )
{
	for( int nIndex = 0; nIndex < m_shots.Count(); nIndex++ )
	{
		if ( m_shots[ nIndex ].m_strName == pszShotName )
		{
			return &m_shots[ nIndex ];
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CASW_Alien::GetShotIndex( const char *pszShotName )
{
	for( int nIndex = 0; nIndex < m_shots.Count(); nIndex++ )
	{
		if ( m_shots[ nIndex ].m_strName == pszShotName )
		{
			return nIndex;
		}
	}
	return -1;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Alien::CalcMissileVelocity( const Vector &vTargetPos, Vector &vVelocity, float flSpeed, float flAngle )
{
	float flRadians = DEG2RAD( flAngle );
	Vector vForward = ( vTargetPos - GetAbsOrigin() );
	vForward.NormalizeInPlace();
	Vector vRight = vForward.Cross( Vector( 0, 0, 1 ) );
	Vector vDir = vForward * cos( flRadians ) + vRight * sin( flRadians );

	vVelocity = vDir * flSpeed;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Alien::UpdateRangedAttack() 
{
	if ( m_nVolleyType < 0 )
		return;

	Vector vecSpawn = GetAbsOrigin() + Vector( 0.0f, 0.0f, 15.0f );
	QAngle vecAngles = QAngle( 0.0f, 0.0f, 0.0f );
	int iAttachment = LookupAttachment( "mouth" );
	if ( iAttachment > 0 )
		GetAttachment( iAttachment, vecSpawn, vecAngles );	

	Vector vForward = ( m_vecRangeAttackTargetPosition- GetAbsOrigin() );
	vForward.NormalizeInPlace();
	Vector vRight = vForward.Cross( Vector( 0, 0, 1 ) );

	int nNumFinished = 0;
	CASW_AlienVolley *pVolley = &m_volleys[ m_nVolleyType ];
	for( int nRound = 0; nRound < pVolley->m_rounds.Count(); nRound++ )
	{
		CASW_AlienVolleyRound &round = pVolley->m_rounds[ nRound ];
		if ( round.m_nShot_type < 0 )
		{
			nNumFinished++;
			continue;
		}

		// has round started yet?
		if ( m_flRangeAttackStartTime + round.m_flTime > gpGlobals->curtime )
			continue;

		// is round finished?
		float flEndTime = m_flRangeAttackStartTime + round.m_flTime + round.m_nNumShots * round.m_flShotDelay;
		if ( ( flEndTime < gpGlobals->curtime ) && ( flEndTime < m_flRangeAttackLastUpdateTime ) )
		{
			nNumFinished++;
			continue;
		}

		for( int i = 0; i < round.m_nNumShots; i++ )
		{
			float flShotTime = m_flRangeAttackStartTime + round.m_flTime + i * round.m_flShotDelay;
			if ( ( flShotTime > m_flRangeAttackLastUpdateTime ) && ( flShotTime <= gpGlobals->curtime ) )
			{
				Vector vVelocity;
				CASW_AlienShot &shot = m_shots[ round.m_nShot_type ];
				float flPercent = ( round.m_nNumShots > 1 ) ? ( ( float )i / ( float )( round.m_nNumShots - 1 ) ) : 0.0f;
				float flRadians = DEG2RAD( Lerp( flPercent, round.m_flStartAngle, round.m_flEndAngle ) );
				Vector vDir = vForward * cos( flRadians ) + vRight * sin( flRadians );
				vVelocity = vDir * round.m_flSpeed;
				Vector vStart = vecSpawn + vRight * round.m_flHorizontalOffset;
				CASW_Missile_Round::Missile_Round_Create( shot, vStart, vecAngles, vVelocity, this );
			}
		}
	}

	if ( nNumFinished >= pVolley->m_rounds.Count() )
	{
		m_nVolleyType = -1;
		return;
	}

	m_flRangeAttackLastUpdateTime = gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Alien::LaunchMissile( const char *pszVolleyName, Vector &vTargetPosition )
{
	m_nVolleyType = GetVolleyIndex( pszVolleyName );
	if ( m_nVolleyType < 0 )
	{
		//FIXME: add warning
		return;
	}

	m_flRangeAttackStartTime = gpGlobals->curtime;
	m_flRangeAttackLastUpdateTime = -1.0f;
	m_vecRangeAttackTargetPosition = vTargetPosition;
	UpdateRangedAttack();
}

//------------------------------------------------------------------------------
// Purpose:	script function to add a new behavior and set key/value parm pairs
// Input  : pBehaviorName - the name of the behavior
//			hTable - a table of key/value pairs that are the parms for this behavior
//------------------------------------------------------------------------------
void CASW_Alien::FromScript_AddBehavior( const char *pBehaviorName, HSCRIPT hTable )
{
	VPROF("CASW_Alien::FromScript_AddBehavior");
	ScriptVariant_t	KeyVariant, ValueVariant;
	CAI_BehaviorBase *pBehavior = CAI_BehaviorBase::m_BehaviorClasses.CreateInstance( pBehaviorName );
	if ( pBehavior )
	{
		CAI_ASW_Behavior *pNewBehavior = static_cast< CAI_ASW_Behavior * >( pBehavior ); 

		pNewBehavior->SetAllocated();
		AddBehavior( pNewBehavior );

		int nInterator = 0;
		int index =	g_pScriptVM->GetNumTableEntries( hTable );
		for( int i = 0; i < index; i++ )
		{
			nInterator = g_pScriptVM->GetKeyValue( hTable, nInterator, &KeyVariant, &ValueVariant );

			pNewBehavior->KeyValue( KeyVariant.m_pszString, ValueVariant.m_pszString );

			g_pScriptVM->ReleaseValue( KeyVariant );
			g_pScriptVM->ReleaseValue( ValueVariant );
		}

		pNewBehavior->Init();
	}
	else
	{
		DevWarning( "FromScript_AddBehavior: unknown behavior %s\n", pBehaviorName );
		return;
	}
}


//------------------------------------------------------------------------------
// Purpose: script function to update an existing behavior's parms
// Input  : pBehaviorName - name of an existing behavior
//			pBehaviorParameter - the name of the parameter to update
//			pBehaviorValue - the value to set the parameter to
//------------------------------------------------------------------------------
void CASW_Alien::FromScript_UpdateBehaviorParameter( const char *pBehaviorName, const char *pBehaviorParameter, const char *pBehaviorValue )
{
	VPROF("CASW_Alien::FromScript_UpdateBehaviorParameter");
	int nIndex = m_Behaviors.InvalidIndex();

	for( int i = 0; i < m_Behaviors.Count(); i++ )
	{
		if ( V_stricmp( m_Behaviors[ i ]->GetClassNameV(), pBehaviorName ) == 0 )
		{
			nIndex = i;
			break;
		}
	}
	
	if ( nIndex == m_Behaviors.InvalidIndex() )
	{
		DevWarning( "FromScript_SetBehaviorParameter: unknown behavior %s\n", pBehaviorName );
		return;
	}

	m_Behaviors[ nIndex ]->KeyValue( pBehaviorParameter, pBehaviorValue );
}


int CASW_Alien::FromScript_AddAnimEvent( const char *pszAnimEventName )
{
	Animevent nResult = EventList_RegisterPrivateEvent( pszAnimEventName );
	CAI_BaseNPC::AddEventToSR( pszAnimEventName, nResult );

	return nResult;
}


void CASW_Alien::FromScript_AddBehaviorEvent( const char *pszAnimEventName, int nBehaviorEvent ) 
{
	int nIndex = EventList_IndexForName( pszAnimEventName );
	if ( nIndex == -1 )
	{
		return;
	}

	m_AnimEventToBehaviorEvent.Insert( nIndex, nBehaviorEvent );
}


void CASW_Alien::FromScript_AddBehaviorParam( const char *pszParmName, int nDefaultValue )
{
	AddBehaviorParam( pszParmName, nDefaultValue );
}


float CASW_Alien::GetMovementSpeedModifier()
{
	// slow aliens down when frozen
	return ( 1.0f - MIN( 1.0f, GetFrozenAmount() + GetSlowFactor() ) );
}

float CASW_Alien::MaxYawSpeed()
{
	// This default should not really be used...
	return GetMovementSpeedModifier() * 64.0f;
}

bool CASW_Alien::IsHeavyDamage( const CTakeDamageInfo &info )
{
	return BaseClass::IsHeavyDamage( info );
}


void CASW_Alien::AddBehaviorParam( const char *pszParmName, int nDefaultValue )
{
	CUtlSymbol	ParmName = CAI_ASW_Behavior::GetSymbol( pszParmName );

	m_BehaviorParms.Insert( ParmName, nDefaultValue );
}


int CASW_Alien::GetBehaviorParam( CUtlSymbol ParmName )
{
	int nIndex = m_BehaviorParms.Find( ParmName );

	if ( m_BehaviorParms.IsValidIndex( nIndex ) == true )
	{
		return m_BehaviorParms.Element( nIndex );
	}

	return 0;
}


void CASW_Alien::SetBehaviorParam( CUtlSymbol ParmName, int nValue )
{
	if ( ParmName.IsValid() == false )
	{
		return;
	}

	int nIndex = m_BehaviorParms.Find( ParmName );
	if ( m_BehaviorParms.IsValidIndex( nIndex ) == true )
	{
		if ( m_BehaviorParms.Element( nIndex ) != nValue )
		{
			m_BehaviorParms.Element( nIndex ) = nValue;
			m_bBehaviorParameterChanged = true;
		}
	}
	else
	{
		Assert( 0 );
	}
}


void CASW_Alien::OnChangeRunningBehavior( CAI_BehaviorBase *pOldBehavior, CAI_BehaviorBase *pNewBehavior )
{
	BaseClass::OnChangeRunningBehavior( pOldBehavior, pNewBehavior );

	m_pPreviousBehavior = m_pPreviousBehavior;
}


bool CASW_Alien::HandleScriptedAnimEvent( animevent_t *pEvent )
{
	if ( m_HandleAnimEventFunction != INVALID_HSCRIPT )
	{
		const char *pszEventName = EventList_NameForIndex( pEvent->event );
		ScriptVariant_t FunctionReturn;

		m_ScriptScope.Call( m_HandleAnimEventFunction, &FunctionReturn, pszEventName );

		return FunctionReturn.m_bool;
	}

	return false;
}


bool CASW_Alien::HandleBehaviorAnimEvent( animevent_t *pEvent )
{
	CAI_ASW_Behavior	*pBehavior = GetPrimaryASWBehavior();
	if ( !pBehavior )
		return false;

	int nIndex = m_AnimEventToBehaviorEvent.Find( pEvent->event );
	if ( m_AnimEventToBehaviorEvent.IsValidIndex( nIndex ) == false )
	{	// no translation from anim event to behavior event
		return false;
	}

	pBehavior->HandleBehaviorEvent( this, ( BehaviorEvent_t )m_AnimEventToBehaviorEvent.Element( nIndex ), 0 );

	return true;
}


void CASW_Alien::SendBehaviorEvent( CBaseEntity *pInflictor, BehaviorEvent_t Event, int nParm, bool bToAllBehaviors )
{
	if ( bToAllBehaviors )
	{
		for ( int i = 0; i < m_Behaviors.Count(); i++)
		{
			CAI_ASW_Behavior	*pBehavior = static_cast < CAI_ASW_Behavior * >(  m_Behaviors[ i ] );

			pBehavior->HandleBehaviorEvent( pInflictor, Event, nParm );
		}
	}
	else
	{
		CAI_ASW_Behavior	*pBehavior = GetPrimaryASWBehavior();
		if ( pBehavior == NULL )
		{	// we have probably died, try sending this to the last behavior
			pBehavior = static_cast < CAI_ASW_Behavior * >( m_pPreviousBehavior );
		}

		if ( pBehavior != NULL )
		{
			pBehavior->HandleBehaviorEvent( pInflictor, Event, nParm );
		}
		else
		{
			// some how the boomer is coming back with having no primary behavior, which I don't understand.
			// if you see this assert fire, please let RJ know.
			Assert( 0 ); 
		}
	}
}


int CASW_Alien::DrawDebugTextOverlays()
{
	int text_offset = 0;

	text_offset = BaseClass::DrawDebugTextOverlays();

	if (m_debugOverlays & OVERLAY_TEXT_BIT)
	{
		char tempstr[512];

		// threat
		if ( asw_ai_threat.GetBool() )
		{
			for ( int i = m_ThreatMap.FirstInorder(); i != m_ThreatMap.InvalidIndex(); i = m_ThreatMap.NextInorder(i) )
			{
				CASW_Marine *pMarine = m_ThreatMap.Key( i );
				Q_snprintf( tempstr, sizeof(tempstr), "Threat %d:%s: %f", pMarine ? pMarine->entindex() : -1, (pMarine && pMarine->GetCommander()) ? pMarine->GetCommander()->GetPlayerName() : "(unknown)", m_ThreatMap[ i ] );			
				EntityText( text_offset++, tempstr, 0 );
			}
		}

		if ( HasSpawnFlags( SF_NPC_LONG_RANGE ) )
		{
			EntityText( text_offset++, "SF_NPC_LONG_RANGE", 0 );
		}
		if ( HasSpawnFlags( SF_NPC_SHORT_RANGE ) )
		{
			EntityText( text_offset++, "SF_NPC_SHORT_RANGE", 0 );
		}
		Q_snprintf( tempstr, sizeof(tempstr), "Dist look: %f", GetSenses()->GetDistLook() );
		EntityText( text_offset++, tempstr, 0 );

		if ( m_SightRange == ASW_SIGHT_RANGE_LONG )
		{
			EntityText( text_offset++, "m_SightRange: ASW_SIGHT_RANGE_LONG", 0 );
		}
		else if ( m_SightRange == ASW_SIGHT_RANGE_SHORT )
		{
			EntityText( text_offset++, "m_SightRange: ASW_SIGHT_RANGE_SHORT", 0 );
		}
		else if ( m_SightRange == ASW_SIGHT_RANGE_DEFAULT )
		{
			EntityText( text_offset++, "m_SightRange: ASW_SIGHT_RANGE_DEFAULT", 0 );
		}
		else if ( m_SightRange == ASW_SIGHT_RANGE_EXTRA_LONG )
		{
			EntityText( text_offset++, "m_SightRange: ASW_SIGHT_RANGE_EXTRA_LONG", 0 );
		}
		else
		{
			EntityText( text_offset++, "m_SightRange: ASW_SIGHT_RANGE_INVALID", 0 );
		}
	}

	return text_offset;
}

void CASW_Alien::AddThreatFromDamage( const CTakeDamageInfo &info )
{
	CASW_Marine* pMarine = dynamic_cast<CASW_Marine*>( info.GetAttacker() );
	
	if ( pMarine )
	{
		pMarine->HurtAlien( this, info );

		float flThreat = info.GetDamage();

		// Increase threat from certain sources
		if ( (info.GetDamageType() & DMG_CLUB) || (info.GetDamageType() & DMG_BURN) || (info.GetDamageType() & DMG_BLAST) )
		{
			flThreat *= 1.75; 
		}

		int nThreatIndex = AddThreat( pMarine, flThreat );

		if ( nThreatIndex == -1 )
		{
			return;
		}
	
		// Spread threat around 
		CBaseEntity *pNearby[16];
		float flRadius = asw_ai_threat_spread_radius.GetFloat();
		int nCount = UTIL_EntitiesInSphere( pNearby, 16, GetAbsOrigin(), flRadius, FL_NPC );

		for ( int i = 0; i < nCount; i++ )
		{
			if ( !IsAlienClass( pNearby[i]->Classify() ) )
			{
				continue;
			}
			
			if ( pNearby[i] == this )
			{
				continue;
			}

			// todo: visibility check here?
			CASW_Alien *pAlien = static_cast<CASW_Alien*>( pNearby[i] );
			pAlien->AddThreat( pMarine, flThreat );
		}
	}
}

int CASW_Alien::GetHighestThreatIndex()
{
	int nHighestThreat = m_ThreatMap.FirstInorder();
	for ( int i = m_ThreatMap.FirstInorder(); i != m_ThreatMap.InvalidIndex(); i = m_ThreatMap.NextInorder( i ) )
	{
		if ( m_ThreatMap[ i ] > m_ThreatMap[ nHighestThreat ] )
		{
			nHighestThreat = i;
		}
	}
	return nHighestThreat;
}

int CASW_Alien::AddThreat( CASW_Marine *pMarine, float flThreat, bool bDelayThreat /* = true */ )
{
	// Give buffs a chance to modify how much threat we're adding
	BuffManager()->OnOuterAddThreat( pMarine, &flThreat );

	int nInitialHighestThreat = GetHighestThreatIndex();

	int nThreatIndex = m_ThreatMap.Find( pMarine );
	if ( nThreatIndex == m_ThreatMap.InvalidIndex() )
	{
		nThreatIndex = m_ThreatMap.Insert( pMarine, flThreat );
	}
	else
	{
		m_ThreatMap[ nThreatIndex ] += flThreat;
	}

	UpdateThreatRelationship( nThreatIndex );
	int nNewHighestThreat = GetHighestThreatIndex();
	
	// Delay switching targets if we recently switched threat targets
	// If the target contributing threat is not the current enemy, check to see if we're going to be switching targets
	if ( bDelayThreat )
	{
		if ( (nNewHighestThreat != nInitialHighestThreat) && pMarine != GetEnemy() )
		{
			// If pMarine is the new king of threat, set a debounce on his enemy struct so we don't immediately switch
			if ( (nNewHighestThreat == nThreatIndex) && GetEnemies() )
			{
				AI_EnemyInfo_t *pEnemy = GetEnemies()->Find( pMarine );

				if ( pEnemy )
				{
					// Reset the valid time on the enemy 
					if ( gpGlobals->curtime < m_flNextThreatSwitchTime )
					{
						pEnemy->timeValidEnemy = m_flNextThreatSwitchTime;
					}
					else
					{
						m_flNextThreatSwitchTime = gpGlobals->curtime + asw_ai_threat_switch_debounce.GetFloat();
					}
				}
			}
		}	
	}

	return nThreatIndex;
}

void CASW_Alien::UpdateThreatRelationship( int nThreatIndex )
{
	CBaseEntity *pThreatEnt = m_ThreatMap.Key( nThreatIndex );
	// For now don't process threat logic for entities we don't hate, e.g. (shaman fear)
	if ( IRelationType( pThreatEnt ) != D_HT )
	{
		return;
	}

	if ( !asw_ai_threat.GetBool() )
	{
		return;
	}

	AddEntityRelationship( pThreatEnt, D_HT, (int)m_ThreatMap[ nThreatIndex ] );
}

static const char *THREAT_BUFF_NAME = "Threat";
static const char *STUN_BUFF_NAME = "Combat Stun";
extern ConVar asw_stumble_lift;
void CASW_Alien::OnBuffAdded( CASW_Buff* pBuff )
{
	if ( !Q_stricmp( pBuff->GetBuffName(), THREAT_BUFF_NAME ) )
	{
		if ( pBuff->GetBuffSource()->Classify() == CLASS_ASW_MARINE )
		{
			CASW_Marine *pMarine = static_cast<CASW_Marine*>(pBuff->GetBuffSource());

			ClearThreat( pMarine );

			AddThreat( pMarine, ASW_AI_THREAT_BASE, false );
		}
	}
	else if ( !Q_stricmp( pBuff->GetBuffName(), STUN_BUFF_NAME ) )
	{
		if ( pBuff->GetBuffSource()->Classify() == CLASS_ASW_MARINE && GetAlienQuality() <= NPC_QUALITY_CHAMPION )
		{
			CASW_Marine *pMarine = static_cast<CASW_Marine*>(pBuff->GetBuffSource());
			float flKnockbackAmount = pBuff->GetSkillDetails()->GetValue( "combat_stun_knockback", pBuff->GetSkillPoints() );

			if ( flKnockbackAmount > 0 )
			{
				Vector vecKnockback = GetAbsOrigin() - pMarine->GetAbsOrigin();
				VectorNormalize( vecKnockback );
				vecKnockback *= flKnockbackAmount;
				Knockback( vecKnockback + Vector( 0, 0, asw_stumble_lift.GetFloat() ) );
			}

			// Non-behavior NPCs (e.g. drone) use this condition to stun, others will pick it up in the combat stun behavior	
			if ( NumBehaviors() == 0 )
			{
				m_flCombatStunDuration = pBuff->GetSkillDetails()->GetValue( CASW_Skill_Details::Duration, pBuff->GetSkillPoints() );
				SetSchedule( SCHED_ASW_COMBAT_STUN );
			}
			else
			{
				// Set this condition to interrupt attacks and trigger the combat_stun behavior
				SetCondition( COND_ASW_BEGIN_COMBAT_STUN );	
			}		
		}
	}
}

// CASW_Alien::CacheIds()
// Cache off some indices so we don't have to dynamic_cast<> all over the place
void CASW_Alien::CacheIds()
{
	if ( sm_nCombatStunBuffID == -1 )
	{
		sm_nCombatStunBuffID = BuffData()->FindBuffID( STUN_BUFF_NAME );
		if ( sm_nCombatStunBuffID == INVALID_BUFF_ID )
		{
			ASW_AI_WAR( "Can't find stun buff name \"%s\" when trying to cache buff lookups", STUN_BUFF_NAME );
		}
	}

	if ( m_nHasCombatStunBehavior == -1 )
	{
		CAI_ASW_CombatStunBehavior *pBehavior;

		// Check for combat stun behavior, or, if we're not using behaviors, we'll fall back to the combat stun schedule in CASW_Alien
		if ( GetBehavior( &pBehavior ) || NumBehaviors() == 0 )
		{
			m_nHasCombatStunBehavior = 1;
		}
		else
		{
			m_nHasCombatStunBehavior = 0;
		}
	}
}

bool CASW_Alien::CanAddBuff( int nBuffID )
{
	CacheIds();

	// Only allow the stun buff if we support the combat stun behavior
	if ( sm_nCombatStunBuffID == nBuffID )
	{
		if ( m_nHasCombatStunBehavior )
		{
			return true;
		}
		else
		{
			return false;
		}
	}
	return true;
}

void CASW_Alien::SenseThreat()
{
	VPROF("CASW_Alien::SenseThreat()");

	if ( gpGlobals->curtime < m_flNextSenseThreatTime )
	{
		return;
	}

	// Spread threat around 
	CBaseEntity *pNearby[16];
	float flRadius = asw_ai_threat_sense_radius.GetFloat();
	int nCount = UTIL_EntitiesInSphere( pNearby, 16, GetAbsOrigin(), flRadius, FL_NPC );
	CBaseEntity *pCurrentEnemy = GetEnemy();

	for ( int i = 0; i < nCount; i++ )
	{
		if ( pNearby[i]->Classify() != CLASS_ASW_MARINE )
		{
			continue;
		}
		
		if ( pNearby[i] == pCurrentEnemy )
		{
			continue;
		}

		// todo: visibility check here?
		CASW_Marine *pMarine = static_cast<CASW_Marine*>( pNearby[i] );
		float flThreat = 0.0f;
		if ( pMarine->GetCurrentMeleeAttack() && pMarine->GetCurrentMeleeAttack()->m_AttackType == ASW_MA_CHARGE )
		{
			flThreat += ASW_AI_THREAT_BASE_PREFER;
		}

		ASW_Marine_Class MarineClass = pMarine->GetMarineProfile()->GetMarineClass();

		if ( MarineClass == MARINE_CLASS_NCO && RandomInt( 0, 10 ) > 5 )
		{
			// This melee guy looks threatening...
			flThreat += ASW_AI_THREAT_BASE_PREFER;
		}
		
		if ( flThreat > 0.0f )
		{
			AddThreat( pMarine, flThreat );
		}
	}	

	m_flNextSenseThreatTime = gpGlobals->curtime + ASW_AI_THREAT_SENSE_INTERVAL;
}

void CASW_Alien::ClearThreat( CASW_Marine *pException )
{
	for ( int i = m_ThreatMap.FirstInorder(); i != m_ThreatMap.InvalidIndex(); i = m_ThreatMap.NextInorder( i ) )
	{
		if ( m_ThreatMap.Key(i) != pException )
		{
			m_ThreatMap[ i ] = 0.0f;
		}
		UpdateThreatRelationship( i );
	}
}

void CASW_Alien::BuildScheduleTestBits()
{
	CAI_ASW_CombatStunBehavior *pBehavior = NULL;

	// Check for combat stun behavior, or, if we're not using behaviors, we'll fall back to the combat stun schedule in CASW_Alien
	if ( GetBehavior( &pBehavior ) && pBehavior != m_pPrimaryBehavior )
	{
		SetCustomInterruptCondition( COND_ASW_BEGIN_COMBAT_STUN );
	}

	SetCustomInterruptCondition( COND_BEHAVIOR_PARAMETERS_CHANGED );

	if ( m_pFlinchBehavior )
	{
		SetCustomInterruptCondition( COND_ASW_FLINCH );
	}

	if ( m_pProtectBehavior )
	{
		SetCustomInterruptCondition( COND_PROTECT_TOO_FAR );
	}

	BaseClass::BuildScheduleTestBits();
}

void CASW_Alien::OnEnemyChanged( CBaseEntity *pOldEnemy, CBaseEntity *pNewEnemy )
{
	BaseClass::OnEnemyChanged( pOldEnemy, pNewEnemy );

	// TODO: Make this work on our BaseNPC2 rather than on marines specifically, so aliens will use target slots on civilians, other creatures, etc.
	if ( pOldEnemy && pOldEnemy->Classify() == CLASS_ASW_MARINE )
	{
		CASW_Marine *pOldMarine = static_cast<CASW_Marine*>( pOldEnemy );
		pOldMarine->FreeTargetSlot( this, GetTargetSlotType() );
	}
	if ( pNewEnemy && pNewEnemy->Classify() == CLASS_ASW_MARINE )
	{
		CASW_Marine *pNewMarine = static_cast<CASW_Marine*>( pNewEnemy );
		pNewMarine->OccupyTargetSlot( this, GetTargetSlotType() );
	}
}

#ifndef _RETAIL
extern ConVar ai_debug_enemies;
#define DbgEnemyMsg if ( !ai_debug_enemies.GetBool() ) ; else DevMsg
#else
#define DbgEnemyMsg if ( 0 ) ; else DevMsg
#endif

//-----------------------------------------------------------------------------
// Purpose: Picks best enemy from my list of enemies
//			Prefers reachable enemies over enemies that are unreachable,
//			regardless of priority.  For enemies that are both reachable or
//			unreachable picks by priority.  If priority is the same, picks
//			by distance.
// Input  :
// Output :
//-----------------------------------------------------------------------------

CBaseEntity *CASW_Alien::BestEnemy( void )
{
	AI_PROFILE_SCOPE( CASW_Alien_BestEnemy );
	// TODO - may want to consider distance, attack types, back turned, etc.

	CBaseEntity*	pBestEnemy			= NULL;
	int				iBestDistSq			= MAX_COORD_RANGE * MAX_COORD_RANGE;// so first visible entity will become the closest.
	int				iBestPriority		= -1000;
	bool			bBestUnreachable	= true;			  // Forces initial check
	bool			bBestFreeTargetSlot	= false;			  // Forces initial check
	ThreeState_t	fBestSeen			= TRS_NONE;
	ThreeState_t	fBestVisible		= TRS_NONE;
	int				iDistSq;
	bool			bUnreachable		= false;
	bool			bFreeTargetSlot		= true;

	AIEnemiesIter_t iter;

	DbgEnemyMsg( this, "BestEnemy() {\n" );

	// don't acquire enemies if we're retreating to our protect spot
	CAI_ASW_Behavior *pCurrent = GetPrimaryASWBehavior();
	if ( pCurrent && pCurrent->Classify() == BEHAVIOR_CLASS_PROTECT )
		return NULL;

	for( AI_EnemyInfo_t *pEMemory = GetEnemies()->GetFirst(&iter); pEMemory != NULL; pEMemory = GetEnemies()->GetNext(&iter) )
	{
		CBaseEntity *pEnemy = pEMemory->hEnemy;

		if (!pEnemy || !pEnemy->IsAlive())
		{
			if ( pEnemy )
				DbgEnemyMsg( this, "    %s rejected: dead\n", pEnemy->GetDebugName() );
			continue;
		}

		if ( (pEnemy->GetFlags() & FL_NOTARGET) )
		{
			DbgEnemyMsg( this, "    %s rejected: no target\n", pEnemy->GetDebugName() );
			continue;
		}

		if ( m_bIgnoreUnseenEnemies )
		{
			const float TIME_CONSIDER_ENEMY_UNSEEN = .4;
			if ( pEMemory->timeLastSeen < gpGlobals->curtime - TIME_CONSIDER_ENEMY_UNSEEN )
			{
				DbgEnemyMsg( this, "    %s rejected: not seen and set to ignore unseen enemies\n", pEnemy->GetDebugName() );
				continue;
			}
		}

		// UNDONE: Move relationship checks into IsValidEnemy?
		Disposition_t relation = IRelationType( pEnemy );
		if ( (relation != D_HT && relation != D_FR)  )
		{
			DbgEnemyMsg( this, "    %s rejected: no hate/fear\n", pEnemy->GetDebugName() );
			continue;
		}

		if ( GetAcceptableTimeSeenEnemy() > 0.0 && pEMemory->timeLastSeen < GetAcceptableTimeSeenEnemy() )
		{
			DbgEnemyMsg( this, "    %s rejected: old\n", pEnemy->GetDebugName() );
			continue;
		}

		if ( pEMemory->timeValidEnemy > gpGlobals->curtime )
		{
			DbgEnemyMsg( this, "    %s rejected: not yet valid\n", pEnemy->GetDebugName() );
			continue;
		}

		// Skip enemies that have eluded me to prevent infinite loops
		if ( pEMemory->bEludedMe )
		{
			DbgEnemyMsg( this, "    %s rejected: eluded\n", pEnemy->GetDebugName() );
			continue;
		}

		// Skip enemies I fear that I've never seen. (usually seen through an enemy finder)
		if ( relation == D_FR && !pEMemory->bUnforgettable && pEMemory->timeFirstSeen == AI_INVALID_TIME )
		{
			DbgEnemyMsg( this, "    %s rejected: feared, but never seen\n", pEnemy->GetDebugName() );
			continue;
		}

		if ( !IsValidEnemy( pEnemy ) )
		{
			DbgEnemyMsg( this, "    %s rejected: not valid\n", pEnemy->GetDebugName() );
			continue;
		}

		// Don't target a marine if he doesn't have a target slot for us
		// TODO: Make this work on BaseNPC2s instead of marines
		// TODO: If enemy has all target slots filled, still potentially select them as an enemy, but just move into a prepare distance
		if ( pEnemy != GetEnemy() && pEnemy->Classify() == CLASS_ASW_MARINE )
		{
			CASW_Marine *pMarine = static_cast<CASW_Marine*>( pEnemy );
			bFreeTargetSlot = ( pMarine->CanOccupyTargetSlot( this, GetTargetSlotType() ) );
		}

		// establish the reachability of this enemy
		bUnreachable = IsUnreachable(pEnemy);

		// If best is reachable and current is unreachable, skip the unreachable enemy regardless of priority
		if (!bBestUnreachable && bUnreachable)
		{
			DbgEnemyMsg( this, "    %s rejected: unreachable\n", pEnemy->GetDebugName() );
			continue;
		}

		int iPriority = IRelationPriority ( pEnemy );

		//  If best is unreachable and current is reachable, always pick the current regardless of priority
		if (bBestUnreachable && !bUnreachable)
		{
			DbgEnemyMsg( this, "    %s accepted (1)\n", pEnemy->GetDebugName() );
			if ( pBestEnemy )
				DbgEnemyMsg( this, "    (%s displaced)\n", pBestEnemy->GetDebugName() );

			iBestPriority	 = iPriority;
			iBestDistSq		 = (pEnemy->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr();
			pBestEnemy		 = pEnemy;
			bBestUnreachable = bUnreachable;
			bBestFreeTargetSlot = bFreeTargetSlot;
			fBestSeen		 = TRS_NONE;
			fBestVisible	 = TRS_NONE;
		}
		else if (!bBestFreeTargetSlot && bFreeTargetSlot)
		{
			DbgEnemyMsg( this, "    %s accepted (1)\n", pEnemy->GetDebugName() );
			if ( pBestEnemy )
				DbgEnemyMsg( this, "    (%s displaced)\n", pBestEnemy->GetDebugName() );

			iBestPriority	 = iPriority;
			iBestDistSq		 = (pEnemy->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr();
			pBestEnemy		 = pEnemy;
			bBestUnreachable = bUnreachable;
			bBestFreeTargetSlot = bFreeTargetSlot;
			fBestSeen		 = TRS_NONE;
			fBestVisible	 = TRS_NONE;
		}
		
		// If both are unreachable or both are reachable or both do/don't have a free target slot, choose enemy based on priority and distance
		else if ( IRelationPriority( pEnemy ) > iBestPriority )
		{
			DbgEnemyMsg( this, "    %s accepted\n", pEnemy->GetDebugName() );
			if ( pBestEnemy )
				DbgEnemyMsg( this, "    (%s displaced due to priority, %d > %d )\n", pBestEnemy->GetDebugName(), IRelationPriority( pEnemy ), iBestPriority );
			// this entity is disliked MORE than the entity that we
			// currently think is the best visible enemy. No need to do
			// a distance check, just get mad at this one for now.
			iBestPriority	 = iPriority;
			iBestDistSq		 = ( pEnemy->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr();
			pBestEnemy		 = pEnemy;
			bBestUnreachable = bUnreachable;
			bBestFreeTargetSlot = bFreeTargetSlot;
			fBestSeen		 = TRS_NONE;
			fBestVisible	 = TRS_NONE;
		}
		else if ( IRelationPriority( pEnemy ) == iBestPriority )
		{
			// this entity is disliked just as much as the entity that
			// we currently think is the best visible enemy, so we only
			// get mad at it if it is closer.
			iDistSq = ( pEnemy->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr();

			bool bAcceptCurrent = false;
			bool bCloser = ( ( iBestDistSq - iDistSq ) > EnemyDistTolerance() );
			ThreeState_t fCurSeen	 = TRS_NONE;
			ThreeState_t fCurVisible = TRS_NONE;

			// The following code is constructed in such a verbose manner to 
			// ensure the expensive calls only occur if absolutely needed

			// If current is farther, and best has previously been confirmed as seen or visible, move on
			if ( !bCloser)
			{
				if ( fBestSeen == TRS_TRUE || fBestVisible == TRS_TRUE )
				{
					DbgEnemyMsg( this, "    %s rejected: current is closer and seen\n", pEnemy->GetDebugName() );
					continue;
				}
			}

			// If current is closer, and best has previously been confirmed as not seen and not visible, take it
			if ( bCloser)
			{
				if ( fBestSeen == TRS_FALSE && fBestVisible == TRS_FALSE )
				{
					bAcceptCurrent = true;
				}
			}

			if ( !bAcceptCurrent )
			{
				// If current is closer, and seen, take it
				if ( bCloser )
				{
					fCurSeen = ( GetSenses()->DidSeeEntity( pEnemy ) ) ? TRS_TRUE : TRS_FALSE;

					bAcceptCurrent = ( fCurSeen == TRS_TRUE );
				}
			}

			if ( !bAcceptCurrent )
			{
				// If current is farther, and best is seen, move on
				if ( !bCloser )
				{
					if ( fBestSeen == TRS_NONE )
					{
						fBestSeen = ( GetSenses()->DidSeeEntity( pBestEnemy ) ) ? TRS_TRUE : TRS_FALSE;
					}

					if ( fBestSeen == TRS_TRUE )
					{
						DbgEnemyMsg( this, "    %s rejected: current is closer and seen\n", pEnemy->GetDebugName() );
						continue;
					}
				}

				// At this point, need to start performing expensive tests
				if ( bCloser && fBestVisible == TRS_NONE )
				{
					// Perform shortest FVisible
					fCurVisible = ( ( EnemyDistance( pEnemy ) < GetSenses()->GetDistLook() ) && FVisible( pEnemy ) ) ? TRS_TRUE : TRS_FALSE;

					bAcceptCurrent = ( fCurVisible == TRS_TRUE );
				}

				// Alas, must do the most expensive comparison
				if ( !bAcceptCurrent )
				{
					if ( fBestSeen == TRS_NONE )
					{
						fBestSeen = ( GetSenses()->DidSeeEntity( pBestEnemy ) ) ? TRS_TRUE : TRS_FALSE;
					}

					if ( fBestVisible == TRS_NONE )
					{
						fBestVisible = ( ( EnemyDistance( pBestEnemy ) < GetSenses()->GetDistLook() ) && FVisible( pBestEnemy ) ) ? TRS_TRUE : TRS_FALSE;
					}

					if ( fCurSeen == TRS_NONE )
					{
						fCurSeen = ( GetSenses()->DidSeeEntity( pEnemy ) ) ? TRS_TRUE : TRS_FALSE;
					}

					if ( fCurVisible == TRS_NONE )
					{
						fCurVisible = ( ( EnemyDistance( pEnemy ) < GetSenses()->GetDistLook() ) && FVisible( pEnemy ) ) ? TRS_TRUE : TRS_FALSE;
					}

					bool bBestSeenOrVisible = ( fBestSeen == TRS_TRUE || fBestVisible == TRS_TRUE );
					bool bCurSeenOrVisible = ( fCurSeen == TRS_TRUE || fCurVisible == TRS_TRUE );

					if ( !bCloser)
					{
						if ( bBestSeenOrVisible )
						{
							DbgEnemyMsg( this, "    %s rejected: current is closer and seen\n", pEnemy->GetDebugName() );
							continue;
						}
						else if ( !bCurSeenOrVisible )
						{
							DbgEnemyMsg( this, "    %s rejected: current is closer and neither is seen\n", pEnemy->GetDebugName() );
							continue;
						}
					}
					else // Closer
					{
						if ( !bCurSeenOrVisible && bBestSeenOrVisible )
						{
							DbgEnemyMsg( this, "    %s rejected: current is father but seen\n", pEnemy->GetDebugName() );
							continue;
						}
					}
				}
			}

			DbgEnemyMsg( this, "    %s accepted\n", pEnemy->GetDebugName() );
			if ( pBestEnemy )
				DbgEnemyMsg( this, "    (%s displaced due to distance/visibility)\n", pBestEnemy->GetDebugName() );
			fBestSeen		 = fCurSeen;
			fBestVisible	 = fCurVisible;
			iBestDistSq		 = iDistSq;
			iBestPriority	 = iPriority;
			pBestEnemy		 = pEnemy;
			bBestUnreachable = bUnreachable;
			bBestFreeTargetSlot = bFreeTargetSlot;
		}
		else
			DbgEnemyMsg( this, "    %s rejected: lower priority\n", pEnemy->GetDebugName() );
	}

	DbgEnemyMsg( this, "} == %s\n", pBestEnemy->GetDebugName() );

	return pBestEnemy;
}

bool CASW_Alien::CanYieldTargetSlot( CASW_Marine *pTarget, CASW_Alien *pNewAttacker )
{
	if ( !pTarget || !pNewAttacker )
		return false;
	
	CAI_ASW_Behavior *pBehavior = GetPrimaryASWBehavior();
	if ( pBehavior && !pBehavior->CanYieldTargetSlot() )
		return false;

	// yield if other alien is closer
	float flMyDist = GetAbsOrigin().DistToSqr( pTarget->GetAbsOrigin() );
	float flNewAttackerDist = pNewAttacker->GetAbsOrigin().DistToSqr( pTarget->GetAbsOrigin() );
	return flNewAttackerDist < flMyDist;
}

void CASW_Alien::SetSpawner( CASW_Spawner *spawner )
{
	if ( spawner )
	{
		if ( m_pProtectBehavior && spawner->m_SpawnerParams.flProtectDistance != -1.0f )
		{
			m_pProtectBehavior->SetProtectPosition( spawner->GetAbsOrigin() );
			m_pProtectBehavior->SetProtectDistance( spawner->m_SpawnerParams.flProtectDistance );
		}
		m_pCombatArena = spawner->GetCombatArena();
	}

	m_hSpawner = spawner;

	if ( spawner )
	{
		m_bFromSpawner = true;
	}
}

void CASW_Alien::StartTouch( CBaseEntity *pOther )
{
	BaseClass::StartTouch(pOther);

	CAI_ASW_Behavior *pCurrent = GetPrimaryASWBehavior();
	if ( pCurrent )
	{
		pCurrent->StartTouch( pOther );
	}
}

CAI_ASW_Behavior* CASW_Alien::GetPrimaryASWBehavior()
{
	return assert_cast<CAI_ASW_Behavior*>( GetPrimaryBehavior() );
}

void CASW_Alien::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->event == AE_WEAK_FRONT )
	{
		m_bWeakFront = true;
		return;
	}

	if ( pEvent->event == AE_WEAK_FRONT_END )
	{
		m_bWeakFront = false;
		return;
	}

	if ( pEvent->event == AE_WEAK_BEHIND )
	{
		m_bWeakBehind = true;
		return;
	}

	if ( pEvent->event == AE_WEAK_BEHIND_END )
	{
		m_bWeakBehind = true;
		return;
	}
	BaseClass::HandleAnimEvent( pEvent );
}
