// Our Swarm Drone - the basic angry fighting alien

#include "cbase.h"
#include "ai_hint.h"
#include "ai_squad.h"
#include "ai_moveprobe.h"
#include "ai_route.h"
#include "npcevent.h"
#include "gib.h"
#include "entitylist.h"
#include "ndebugoverlay.h"
#include "antlion_dust.h"
#include "engine/IEngineSound.h"
#include "globalstate.h"
#include "movevars_shared.h"
#include "te_effect_dispatch.h"
#include "vehicle_base.h"
#include "mapentities.h"
#include "antlion_maker.h"
#include "decals.h"
#include "asw_drone_advanced.h"
#include "asw_player.h"
#include "asw_fx_shared.h"
#include "asw_door.h"
#include "asw_door_padding.h"
#include "asw_drone_navigator.h"
#include "asw_drone_movement.h"
#include "asw_util_shared.h"
#include "asw_gamerules.h"
#include "asw_marine.h"
#include "asw_marine_resource.h"
#include "asw_game_resource.h"
#include "asw_weapon.h"
#include "asw_marine_speech.h"
#include "ammodef.h"
#include "asw_director.h"
#include "func_break.h"
#include "asw_spawner.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar asw_drone_melee_range("asw_drone_melee_range", "60.0", FCVAR_CHEAT, "Range of the drone's melee attack");
ConVar asw_drone_start_melee_range("asw_drone_start_melee_range", "70.0", FCVAR_CHEAT, "Range at which the drone starts his melee attack");	// was 100

ConVar asw_drone_leap_range_min( "asw_drone_leap_range_min", "200.0", FCVAR_CHEAT, "Min distance from target before drone does leap attack" );
ConVar asw_drone_leap_range_max( "asw_drone_leap_range_max", "300.0", FCVAR_CHEAT, "Max distance from target before drone does leap attack" );
ConVar asw_drone_leap_distance( "asw_drone_leap_distance", "300.0", FCVAR_CHEAT, "Distance drone leaps for leap attack" );
ConVar asw_drone_hop_distance( "asw_drone_hop_distance", "100.0", FCVAR_CHEAT, "Dist for short dodge hop" );
ConVar asw_drone_hop_interval( "asw_drone_hop_interval", "1.5", FCVAR_CHEAT, "Min time between drone hops" );
ConVar asw_drone_hop( "asw_drone_hop", "1", FCVAR_CHEAT, "Drones hop when they take damage" );

//#define	SWARM_DRONE_MODEL	"models/swarm/marine/marinetest.mdl"
#define ASW_DRONE_MELEE1_START_ATTACK_RANGE asw_drone_start_melee_range.GetFloat()
//#define ASW_DRONE_MELEE1_START_ATTACK_RANGE 300.0f	// temp
#define ASW_DRONE_MELEE1_RANGE asw_drone_melee_range.GetFloat()

#define ASW_DRONE_MELEE2_RANGE_MIN asw_drone_leap_range_min.GetFloat()
#define ASW_DRONE_MELEE2_RANGE_MAX asw_drone_leap_range_max.GetFloat()

extern ConVar ai_sequence_debug;
extern ConVar asw_debug_alien_damage;
extern ConVar asw_alien_hurt_speed;
extern ConVar asw_springcol;
extern int AE_ASW_ALIEN_START_JUMP;

ConVar sk_asw_drone_damage( "sk_asw_drone_damage", "4.0", FCVAR_CHEAT, "Damage per swipe from the Drone");		// was 15
ConVar sk_asw_drone_leap_damage( "sk_asw_drone_leap_damage", "15.0", FCVAR_CHEAT, "Damage per leap from the Drone");

ConVar asw_drone_speedboost( "asw_drone_speedboost", "1.0",FCVAR_CHEAT , "boost speed for the alien drones" );
// 0.32 is speedboost equal to movement when movement speedboost is 1.0
ConVar asw_drone_override_speedboost( "asw_drone_override_speedboost", "0.32",FCVAR_CHEAT , "boost speed for the alien drones when in override mode" );
// note: UNUSED - drone doesn't do automovement during melee, he does override move
ConVar asw_drone_auto_speed_scale("asw_drone_auto_speed_scale", "1.0", FCVAR_CHEAT, "Speed scale for the drones");
ConVar asw_drone_health("asw_drone_health", "60", FCVAR_CHEAT, "How much health the Swarm drones have");		// was 40

// these settings make the drones quite undodgeable and more lethal
//ConVar asw_drone_yaw_speed("asw_drone_yaw_speed", "32.0", FCVAR_CHEAT, "How fast the swarm drone can turn");
//ConVar asw_drone_yaw_speed_attacking("asw_drone_yaw_speed_attacking", "16.0", FCVAR_CHEAT, "How fast the swarm drone can turn while doing a melee attack");
// these settings mean you can dodge aside when a drone starts attacking - makes for better gameplay?
ConVar asw_drone_yaw_speed("asw_drone_yaw_speed", "32.0", FCVAR_CHEAT, "How fast the swarm drone can turn");
ConVar asw_drone_yaw_speed_attackprep("asw_drone_yaw_speed_attackprep", "64.0", FCVAR_CHEAT, "How fast the swarm drone can turn while starting his melee attack");
ConVar asw_drone_yaw_speed_attacking("asw_drone_yaw_speed_attacking", "8.0", FCVAR_CHEAT, "How fast the swarm drone can turn while doing a melee attack");
ConVar asw_drone_acceleration("asw_drone_acceleration", "5", FCVAR_CHEAT, "How fast the swarm drone accelerates, as a multiplier on his ideal speed");
ConVar asw_drone_smooth_speed("asw_drone_smooth_speed", "200", FCVAR_CHEAT, "How fast the swarm drone smooths his current velocity into the ideal, when using overidden movement");
ConVar asw_drone_override_move("asw_drone_override_move", "0", FCVAR_CHEAT, "Enable to make Swarm drones use custom override movement to chase their enemy");
ConVar asw_drone_override_attack("asw_drone_override_attack", "0", FCVAR_CHEAT, "Enable to make Swarm drones use custom override movement to attack their enemy");
ConVar asw_drone_friction("asw_drone_friction", "0.1", FCVAR_CHEAT, "Velocity loss due to friction");
ConVar asw_drone_show_facing("asw_drone_show_facing", "0", FCVAR_CHEAT, "Show which way the drone is facing");
ConVar asw_drone_gib_chance("asw_drone_gib_chance", "0.0", FCVAR_CHEAT, "Chance of drone gibbing instead of ragdoll");
ConVar asw_drone_show_override("asw_drone_show_override", "0", FCVAR_CHEAT, "Show a yellow arrow if drone is using override movement");
ConVar asw_drone_attacks("asw_drone_attacks", "1", FCVAR_CHEAT, "Whether the drones attack or not");
ConVar asw_debug_drone("asw_debug_drone", "0", FCVAR_CHEAT, "Enable drone debug messages");
ConVar asw_drone_door_distance("asw_drone_door_distance", "60", FCVAR_CHEAT, "How near to the door a drone needs to be to bash it");
ConVar asw_drone_door_distance_min("asw_drone_door_distance_min", "40", FCVAR_CHEAT, "Nearest a drone can be to a door when attacking");
ConVar asw_marine_view_cone_cost("asw_marine_view_cone_cost", "5", FCVAR_CHEAT, "Extra pathing cost if a node is visible to a marine");
ConVar asw_drone_zig_zag_length("asw_drone_zig_zag_length", "144", FCVAR_CHEAT, "Length of drone zig zagging");
ConVar asw_drone_zig_zagging("asw_drone_zig_zagging", "0", FCVAR_CHEAT, "If set, aliens will try to zig zag up to their enemy instead of approaching directly");
ConVar asw_drone_melee_force("asw_drone_melee_force", "1.67", FCVAR_CHEAT, "Force of the drone's melee attack");
ConVar asw_drone_touch_damage( "asw_drone_touch_damage", "0",FCVAR_CHEAT , "Damage caused by drones on touch" );
ConVar asw_drone_all_jumper( "asw_drone_all_jumper", "0", FCVAR_CHEAT, "All drones become drone jumpers" );
ConVar asw_drone_screamer_chance( "asw_drone_screamer_chance", "10", FCVAR_CHEAT, "Percentage chance a startup drone will be a screamer per active player." );
ConVar asw_drone_pounce_interval( "asw_drone_pounce_interval", "0.0", FCVAR_CHEAT, "Min time between pounces" );	// was 6.0
extern ConVar asw_drone_weak_from_behind;

float CASW_Drone_Advanced::s_fNextTooCloseChatterTime = 0;

// drone anim events
int AE_DRONE_WALK_FOOTSTEP;
int AE_DRONE_FOOTSTEP_SOFT;
int AE_DRONE_FOOTSTEP_HEAVY;
int AE_ALIEN_MELEE_HIT1;
int AE_ALIEN_MELEE_HIT2;
int AE_DRONE_MELEE1_SOUND;
int AE_DRONE_MELEE2_SOUND;
int AE_DRONE_MOUTH_BLEED;
int AE_DRONE_ALERT_SOUND;
int AE_DRONE_BURROW_OUT;
int AE_DRONE_SHADOW_ON;
int AE_DRONE_JUMPATTACK;
int AE_DRONE_HOP;

int ACT_DRONE_RUN_ATTACKING;
int ACT_DRONE_WALLPOUND;
int ACT_DRONE_BURROW_IDLE_WALL008;
int ACT_DRONE_BURROW_IDLE_WALL064;
int ACT_DRONE_BURROW_IDLE_WALL124;
int ACT_DRONE_BURROW_IDLE_WALL160;
int ACT_DRONE_BURROW_WALL008;
int ACT_DRONE_BURROW_WALL064;
int ACT_DRONE_BURROW_WALL124;
int ACT_DRONE_BURROW_WALL160;
int ACT_DRONE_TINY_FLINCH;
int ACT_DRONE_STAGGER_BACK_FLINCH;
int ACT_DRONE_STAGGER_BACKFAR_FLINCH;
int ACT_DRONE_LEFT_FLINCH;
int ACT_DRONE_RIGHT_FLINCH;
int ACT_DRONE_FEEDING;
int ACT_DRONE_STANDING_MELEE;
int ACT_DRONE_POUNCE;
int ACT_DRONE_POUNCE2;
int ACT_DRONE_HOP;

enum
{
	COND_DRONE_BLOCKED_BY_DOOR = CASW_Drone_Advanced::LAST_ASW_ALIEN_JUMPER_CONDITION,
	COND_DRONE_DOOR_OPENED,
	COND_DRONE_LOS,		// drone has soft line of sight to his enemy
	COND_DRONE_GAINED_LOS,		// drone didn't have soft los last think, but does now
	COND_DRONE_LOST_LOS,	// drone had soft line of sight last think, but has lost it this think
	COND_DRONE_HURT_HOP,
	LAST_ASW_DRONE_CONDITION,
};

enum
{
	SCHED_DRONE_BASH_DOOR = LAST_ASW_ALIEN_JUMPER_SHARED_SCHEDULE,
	SCHED_DRONE_CHASE_ENEMY,
	SCHED_DRONE_OVERRIDE_MOVE,
	SCHED_DRONE_WAIT_FOR_CLEAR_UNBORROW,
	SCHED_DRONE_BURROW_WAIT,
	SCHED_DRONE_BURROW_OUT,
	SCHED_DRONE_DOOR_WAIT,
	SCHED_DRONE_BASH_CLOSE_DOOR,
	SCHED_DRONE_CIRCLE_ENEMY,
	SCHED_DRONE_CIRCLE_ENEMY_FAILED,
	SCHED_DRONE_STANDOFF,
	SCHED_DRONE_FEEDING,
	SCHED_DRONE_BASH_BREAKABLE,
	SCHED_DRONE_POUNCE,
	SCHED_DRONE_HOP,
	LAST_ASW_DRONE_SHARED_SCHEDULE,
};

static CASW_Drone_Movement g_DroneGameMovement;
CASW_Drone_Movement *g_pDroneMovement = &g_DroneGameMovement;

CASW_Drone_Advanced::CASW_Drone_Advanced( void )
	: m_DurationDoorBash( 2)
{
	m_bScreamer = false;
}

CASW_Drone_Advanced::~CASW_Drone_Advanced()
{	
}

LINK_ENTITY_TO_CLASS( asw_drone_advanced, CASW_Drone_Advanced );
LINK_ENTITY_TO_CLASS( asw_drone_jumper, CASW_Drone_Advanced );

BEGIN_DATADESC( CASW_Drone_Advanced )
	DEFINE_KEYFIELD( m_iStartBurrowed,		FIELD_INTEGER,	"startburrowed" ),
	DEFINE_FIELD( m_hBlockingDoor, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hBlockingBreakable, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flDoorBashYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecSavedVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( m_flSavedSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_fLastLostLOSTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecLastGoodPosition, FIELD_VECTOR ),
	DEFINE_FIELD( m_bPerformingOverride, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bJumper, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flBurrowTime, FIELD_TIME ),
	DEFINE_EMBEDDED( m_DurationDoorBash ),
	DEFINE_FIELD( m_bFailedOverrideMove, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fFailedOverrideTime, FIELD_TIME ),
	DEFINE_FIELD( m_bUsingSmallDoorBashHull, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iDoorPos, FIELD_INTEGER ),
	DEFINE_FIELD( m_bLastSoftLOS, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fLastTouchHurtTime, FIELD_TIME ),
	DEFINE_FIELD( m_bDoneAlienCloseChatter, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_vecEnemyStandoffPosition, FIELD_VECTOR ),
	DEFINE_FIELD( m_bHasAttacked, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flPounceTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextHopTime, FIELD_TIME ),
	DEFINE_FIELD( m_bMidPounce, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flIgnoreWorldCollisionTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextNPCThink, FIELD_TIME ),

	DEFINE_THINKFUNC( LeapThink ),
	DEFINE_ENTITYFUNC( LeapTouch ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CASW_Drone_Advanced, DT_ASW_Drone_Advanced )
	SendPropExclude( "DT_BaseAnimating", "m_flPoseParameter" ),


	//SendPropExclude( "DT_BaseAnimating", "m_flPlaybackRate" ),	
	//SendPropExclude( "DT_BaseAnimating", "m_nSequence" ),
	//SendPropExclude( "DT_BaseAnimating", "m_nNewSequenceParity" ),
	//SendPropExclude( "DT_BaseAnimating", "m_nResetEventsParity" ),
	//SendPropExclude( "DT_BaseEntity", "m_angRotation" ),
	//SendPropExclude( "DT_BaseAnimatingOverlay", "overlay_vars" ),
	
	// cs_playeranimstate and clientside animation takes care of these on the client
	//SendPropExclude( "DT_ServerAnimationData" , "m_flCycle" ),	
	//SendPropExclude( "DT_AnimTimeMustBeFirst" , "m_flAnimTime" ),

	/*
	SendPropExclude( "DT_AI_BaseNPC", "m_bPerformAvoidance" ),
	SendPropExclude( "DT_AI_BaseNPC", "m_bIsMoving" ),
	SendPropExclude( "DT_AI_BaseNPC", "m_bSpeedModActive" ),
	SendPropExclude( "DT_AI_BaseNPC", "m_iSpeedModRadius" ),
	SendPropExclude( "DT_AI_BaseNPC", "m_iSpeedModSpeed" ),
	SendPropExclude( "DT_AI_BaseNPC", "m_bFadeCorpse" ),
	SendPropExclude( "DT_BCCLocalPlayerExclusive", "m_flNextAttack" ),
	SendPropExclude( "DT_BCCLocalPlayerExclusive", "m_hMyWeapons" ),
	SendPropExclude( "DT_BaseCombatCharacter", "m_hActiveWeapon" ),
	SendPropExclude( "DT_BaseFlex", "m_flexWeight" ),
	SendPropExclude( "DT_BaseFlex", "m_blinktoggle" ),
	SendPropExclude( "DT_BaseFlex", "m_viewtarget" ),
	SendPropExclude( "DT_BaseFlex", "m_vecViewOffset" ),

	SendPropExclude( "DT_InfoLightingRelative", "m_hLightingLandmark " ),
	SendPropExclude( "DT_BaseAnimating", "m_nMuzzleFlashParity" ),
	SendPropExclude( "DT_BaseAnimating", "m_flModelWidthScale" ),
	SendPropExclude( "DT_BaseAnimating", "m_hLightingOrigin" ),
	SendPropExclude( "DT_BaseAnimating", "m_hLightingOriginRelative" ),
	SendPropExclude( "DT_BaseAnimating", "m_fadeMinDist" ),
	SendPropExclude( "DT_BaseAnimating", "m_fadeMaxDist" ),
	SendPropExclude( "DT_BaseAnimating", "m_flFadeScale" ),

	SendPropExclude( "DT_PredictableId", "m_PredictableID" ),
	SendPropExclude( "DT_PredictableId", "m_bIsPlayerSimulated" ),
	SendPropExclude( "DT_BaseEntity", "m_iTeamNum" ),
	*/
	
END_SEND_TABLE()

BEGIN_ENT_SCRIPTDESC( CASW_Drone_Advanced, CASW_Alien, "asw_drone" )
DEFINE_SCRIPTFUNC_NAMED( FromScript_IsScreamer, "IsScreamer", "Returns whether or not a drone is a screamer." )
END_SCRIPTDESC();


CAI_Navigator *CASW_Drone_Advanced::CreateNavigator()
{
	//return BaseClass::CreateNavigator();
	return new CASW_Drone_Navigator( this );
}

ConVar asw_drone_old_model( "asw_drone_old_model", "0", FCVAR_CHEAT, "Use old drone model" );

void CASW_Drone_Advanced::Spawn( void )
{
	m_nDeathStyle = RandomFloat() < asw_drone_gib_chance.GetFloat() ? kDIE_INSTAGIB : kDIE_TUMBLEGIB;

//	SetBodygroup( 0, RandomInt(0,5));
		
	// tint the model
	color32 c_droneColors[] = 
	{
		{ 243, 233, 213, 255 },		
		{ 241, 240, 214, 255 },    
		{ 235, 244, 210, 255 },		
		{ 255, 255, 215, 255 },		
		{ 255, 247, 200, 255 },
		{ 200, 198, 165, 255 },
	};

	int index = random->RandomInt( 0, ( sizeof ( c_droneColors ) / sizeof ( c_droneColors[0] ) ) - 1  );
	m_clrRender.Set( c_droneColors[ index ] );

	BaseClass::Spawn();

	m_FlinchActivity = ACT_INVALID;			//DRONETODO

	if ( FClassnameIs(this, "asw_drone_jumper") || asw_drone_all_jumper.GetBool() )		//DRONETODO
	{
		m_bJumper = true;
	}
	else
	{
		// for non-jumpers, let them jump for normal navigation, but don't let them jump as part of their combat schedules
		m_bJumper = false;
		//m_bDisableJump = true;
		//CapabilitiesRemove( bits_CAP_MOVE_JUMP );
	}	

	UTIL_SetSize(this, Vector(-17,-17,0), Vector(17,17,69));

#if 0
	if (m_bJumper)
		m_nSkin = 2;	// make sure the drone has wings showing and is green (use 3 for black + wings)
	else
		m_nSkin = 1;
#endif


	NPCInit();
	m_flDistTooFar = 9999999.0f;		// DRONETODO
	
	//See if we're supposed to start burrowed
	if ( m_iStartBurrowed > 0 )
	{
		AddEffects( EF_NODRAW );
		AddEffects( EF_NOSHADOW );
		AddFlag( FL_NOTARGET );
		m_spawnflags |= SF_NPC_GAG;
		
		AddSolidFlags( FSOLID_NOT_SOLID );
		m_takedamage	= DAMAGE_NO;

		SetState( NPC_STATE_IDLE );
		SetActivity( GetBurrowIdleActivity() );
		SetSchedule( SCHED_DRONE_BURROW_WAIT );
	}

	m_fFailedOverrideTime = -100.0f;
	m_iDoorPos = 0;
	m_bUsingSmallDoorBashHull = false;

	SetPoseParameter( "idle_move", 0 );

	AddBehavior( &m_ProtectBehavior );
	m_ProtectBehavior.Init();
}

Activity CASW_Drone_Advanced::GetBurrowIdleActivity()
{
	switch ( m_iStartBurrowed )
	{
	case 1:	return (Activity) ACT_ALIEN_BURROW_IDLE;
	case 2:	return (Activity) ACT_DRONE_BURROW_IDLE_WALL008;
	case 3:	return (Activity) ACT_DRONE_BURROW_IDLE_WALL064;
	case 4:	return (Activity) ACT_DRONE_BURROW_IDLE_WALL124;
	case 5:	return (Activity) ACT_DRONE_BURROW_IDLE_WALL160;
	}
	return (Activity) ACT_ALIEN_BURROW_IDLE;
}

Activity CASW_Drone_Advanced::GetBurrowOutActivity()
{
	switch ( m_iStartBurrowed )
	{
	case 1:	return (Activity) ACT_ALIEN_BURROW_OUT;
	case 2:	return (Activity) ACT_DRONE_BURROW_WALL008;
	case 3:	return (Activity) ACT_DRONE_BURROW_WALL064;
	case 4:	return (Activity) ACT_DRONE_BURROW_WALL124;
	case 5:	return (Activity) ACT_DRONE_BURROW_WALL160;
	}
	return (Activity) ACT_ALIEN_BURROW_OUT;
}


void CASW_Drone_Advanced::Precache( void )
{
//	PrecacheModel( SWARM_DRONE_MODEL );
//	PrecacheModel( SWARM_DRONE_MODEL_OLD );

	// stuff from the antlion (temp)
	/*
	PrecacheModel( "models/gibs/antlion_gib_large_1.mdl" );
	PrecacheModel( "models/gibs/antlion_gib_large_2.mdl" );
	PrecacheModel( "models/gibs/antlion_gib_large_3.mdl" );

	PrecacheModel( "models/gibs/antlion_gib_medium_1.mdl" );
	PrecacheModel( "models/gibs/antlion_gib_medium_2.mdl" );
	PrecacheModel( "models/gibs/antlion_gib_medium_3.mdl" );

	PrecacheModel( "models/gibs/antlion_gib_small_1.mdl" );
	PrecacheModel( "models/gibs/antlion_gib_small_2.mdl" );
	PrecacheModel( "models/gibs/antlion_gib_small_3.mdl" );
	*/

	PrecacheScriptSound( "ASW_Drone.FootstepSoft" );

	PrecacheScriptSound( "ASW_Drone.Land" );
	PrecacheScriptSound( "ASW_Drone.Pain" );
	PrecacheScriptSound( "ASW_Drone.Alert" );
	PrecacheScriptSound( "ASW_Drone.Death" );
	PrecacheScriptSound( "ASW_Drone.Attack" );
	PrecacheScriptSound( "ASW_Drone.Swipe" );

	PrecacheScriptSound( "ASW_Drone.GibSplat" );
	PrecacheScriptSound( "ASW_Drone.GibSplatLight" );
	PrecacheScriptSound( "ASW_Drone.GibSplatQuiet" );
	

	PrecacheModel( "models/aliens/drone_gibs/droneGib1.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib2.mdl" );
	//PrecacheModel( "models/aliens/drone_gibs/droneGib3.mdl" );
	//PrecacheModel( "models/aliens/drone_gibs/droneGib4.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib5.mdl" );
	//PrecacheModel( "models/aliens/drone_gibs/droneGib6.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib7.mdl" );
	//PrecacheModel( "models/aliens/drone_gibs/droneGib8.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib9.mdl" );
	//PrecacheModel( "models/aliens/drone_gibs/droneGib10.mdl" );
	//PrecacheModel( "models/aliens/drone_gibs/droneGib11.mdl" );
	//PrecacheModel( "models/aliens/drone_gibs/droneGib12.mdl" );
	//PrecacheModel( "models/aliens/drone_gibs/droneGib13.mdl" );
	//PrecacheModel( "models/aliens/drone_gibs/droneGib14.mdl" );
	//PrecacheModel( "models/aliens/drone_gibs/droneGib15.mdl" );
	BaseClass::Precache();
}

void CASW_Drone_Advanced::AlertSound()
{
	EmitSound("ASW_Drone.Alert");
}

//-----------------------------------------------------------------------------
// Purpose: A scalar to apply to base (walk/run) speeds.
//-----------------------------------------------------------------------------
float CASW_Drone_Advanced::GetMovementSpeedModifier()
{
	// TODO: Make this a script define!!
	if (IsPerformingOverrideMove())
	{
		return ASW_CONCAT_SPEED_ADD( asw_drone_override_speedboost.GetFloat() );
	}

// Save, we may want to add this back in when we get sub-classing into squirrel.
	float flBoost = 1.0f;
	switch (ASWGameRules()->GetSkillLevel())
	{
		case 4: flBoost *= asw_alien_speed_scale_insane.GetFloat(); break;
		case 3: flBoost *= asw_alien_speed_scale_hard.GetFloat(); break;
		case 2: flBoost *= asw_alien_speed_scale_normal.GetFloat(); break;
		default: flBoost *= asw_alien_speed_scale_easy.GetFloat(); break;
	}

	return BaseClass::GetMovementSpeedModifier() * flBoost;
}


float CASW_Drone_Advanced::GetIdealAccel( ) const
{
	// return ideal max velocity change over 1 second.
	// tuned for run-walk range of humans
	//return GetIdealSpeed() + 50;

	// our drone goes FASTER
	return GetIdealSpeed() * asw_drone_acceleration.GetFloat();
}

float CASW_Drone_Advanced::MaxYawSpeed( void )
{
	// TODO: Move slow movement into a common place (GetMovementSpeedModifier()?)
	float fSlowScale = ShouldMoveSlow() ? 0.5f : 1.0f;
	
	// get any other speed modifiers we have
	fSlowScale = ASW_CONCAT_SPEED_MUL( fSlowScale );

	if (GetActivity() == ACT_MELEE_ATTACK1)	// slow turning when actually swiping
		return asw_drone_yaw_speed_attacking.GetFloat() * fSlowScale;

	if ( IsCurSchedule( SCHED_ASW_ALIEN_MELEE_ATTACK1 ) || IsCurSchedule( SCHED_ASW_ALIEN_SLOW_MELEE_ATTACK1 ) )	// faster turning while trying to face our enemy
		return asw_drone_yaw_speed_attackprep.GetFloat() * fSlowScale;

	return asw_drone_yaw_speed.GetFloat() * fSlowScale;
}

// allow the NPC to modify automovement
bool CASW_Drone_Advanced::ModifyAutoMovement( Vector &vecNewPos )
{
	// melee auto movement on the drones seems way too fast
	float fFactor = asw_drone_auto_speed_scale.GetFloat();
	if ( ShouldMoveSlow() ) //&& !IsCurSchedule( SCHED_ASW_FLINCH ) )
	{
		fFactor *= asw_alien_hurt_speed.GetFloat() * 0.1f;
	}
	Vector vecRelPos = vecNewPos - GetAbsOrigin();
	vecRelPos *= fFactor;
	vecNewPos = GetAbsOrigin() + vecRelPos;
	return true;
}

bool CASW_Drone_Advanced::ShouldMoveSlow() const
{
	return ( gpGlobals->curtime < m_fHurtSlowMoveTime );
}

bool CASW_Drone_Advanced::OverrideMove( float flInterval )
{	
	if ( m_lifeState == LIFE_ALIVE && ( m_NPCState != NPC_STATE_SCRIPT))
	{		
		//Msg("Current task =%d override=%d\n", (int) GetTask(), TASK_DRONE_WAIT_FOR_OVERRIDE_MOVE);
		//if (GetNavigator() && GetNavigator()->GetGoalType() == GOALTYPE_ENEMY && GetEnemy())
		if (asw_drone_override_move.GetBool() && IsPerformingOverrideMove() && !FailedOverrideMove())
		{
			// try to move us, set the failed flag if we don't move far enough, so the more reliable pathed movement can take over
			m_bFailedOverrideMove = !MoveExecute_Alive( flInterval );
			if (m_bFailedOverrideMove)
			{
				m_fFailedOverrideTime = gpGlobals->curtime;
				TaskFail(FAIL_NO_ROUTE_BLOCKED);
			}
			return true;
		}		
		else if (asw_drone_override_attack.GetBool() && IsMeleeAttacking())
		{			
			MoveExecute_Alive( flInterval );
			return true;
		}
	}
	m_vecSavedVelocity = GetAbsVelocity();
	m_flSavedSpeed = m_vecSavedVelocity.Length2D();
	//SetPoseParameter( "idle_move", 0 );
	m_bFailedOverrideMove = false;

	return false;
}

bool CASW_Drone_Advanced::IsPerformingOverrideMove() const
{
	return m_bPerformingOverride;	
}

#define ASW_FAILED_OVERRIDE_MOVE_TIME 5.0f
bool CASW_Drone_Advanced::FailedOverrideMove() const 
{
	if ((gpGlobals->curtime - m_fFailedOverrideTime) < ASW_FAILED_OVERRIDE_MOVE_TIME)
		return true;
	//return m_bFailedOverrideMove;
	return false;
}

bool CASW_Drone_Advanced::IsMoving( void ) 
{ 
	return BaseClass::IsMoving() || IsPerformingOverrideMove();
}

#define ASW_FAILED_MOVE_FRACTION 0.1f
bool CASW_Drone_Advanced::MoveExecute_Alive(float flInterval)
{
	if (!GetEnemy())
		return false;		// if we don't have a target, we shouldn't be doing override move!
	// remove any blended layers from pathed movement
	RemoveAllGestures();

	// save our falling velocity, then remove it from our calcs
	float fZMovement = m_vecSavedVelocity.z;
	m_vecSavedVelocity.z = 0;

	// turn us to face our enemy
	Vector dir = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
	VectorNormalize(dir);
	float flTargetYaw = UTIL_VecToYaw(dir);
	if (GetGroundEntity() && GetGroundEntity()->Classify() == CLASS_ASW_MARINE)	// if we're standing on a marine's head, just move forward
		flTargetYaw = GetAbsAngles().y;
	GetMotor()->SetIdealYawAndUpdate(flTargetYaw);
	
	// rotate our movement vector a bit too, to stop the slideyness
	float fMovementYaw = VecToYaw(m_vecSavedVelocity);
	float fNewYaw = ASW_ClampYaw(MaxYawSpeed() * 5, fMovementYaw, flTargetYaw, flInterval);
	//Msg("current = %f target = %f new = %f\n", fMovementYaw, flTargetYaw, fNewYaw);
	//NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), fMovementYaw, 64, 16, 0, 0, 255, 0, true, 0.1f );
	//NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), fNewYaw, 64, 16, 128, 128, 255, 0, true, 0.1f );
	//NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), flTargetYaw, 64, 16, 255, 0, 0, 0, true, 0.1f );
	//Vector temp = m_vecSavedVelocity;
	//VectorYawRotate(temp, -UTIL_AngleDiff(fNewYaw, fMovementYaw), m_vecSavedVelocity);

	// find our ideal(max) speed at full run
	//SetPoseParameter( "idle_move", 0 );	
	float fIdealSpeed = GetIdealSpeed();
	if (fIdealSpeed <= 0)
	{
#ifdef INFESTED_DLL
		if (ai_sequence_debug.GetBool() == true && (m_debugOverlays & OVERLAY_NPC_SELECTED_BIT))
		{
			DevMsg("MoveExecute_Alive calling SetActivity(ACT_RUN)");
		}
#endif
		SetActivity(ACT_RUN);
		fIdealSpeed = GetIdealSpeed();
	}

	// speed up/down depending on facing
	float fYawDifference = abs(UTIL_AngleDiff(fNewYaw, flTargetYaw));
	//Msg("yawdiff = %f ", fYawDifference);
	float accn = 1;
	if (fYawDifference > 45)
	{
		accn = -1;
	}
	else if (fYawDifference > 15)
	{
		accn = 0;
	}
	float fSpeed = m_vecSavedVelocity.Length();
	float fAfterSpeed = clamp(fSpeed + accn * GetIdealAccel() * flInterval, 0, fIdealSpeed);	
	//Msg("savedbefore = %f ", m_vecSavedVelocity.Length());
	//if (fSpeed <= 0)
	//{
		//AngleVectors(QAngle(0,fNewYaw,0), &m_vecSavedVelocity);
	//}
	//else
	//{
		//VectorNormalize(m_vecSavedVelocity);
	//}
	//m_vecSavedVelocity *= fAfterSpeed;
	//Msg("speed = %f after = %f savedsize = %f\n", fSpeed, fAfterSpeed, m_vecSavedVelocity.Length());
	m_vecSavedVelocity = UTIL_YawToVector(fNewYaw) * fAfterSpeed;

	// friction
	//float fLength = m_vecSavedVelocity.Length();
	//float fFrictionInterval = MIN((flInterval / 0.1f), 5);
	//float fFriction = asw_drone_friction.GetFloat() * fFrictionInterval;
	//m_vecSavedVelocity -= m_vecSavedVelocity * fFriction;

	//Msg("Accn = %f ", accn_factor);

	// accelerate in the direction of our target
	//m_vecSavedVelocity += dir * GetIdealAccel() * flInterval;
		
	// accelerate to our ideal speed
	/*
	if (m_flSavedSpeed < fIdealSpeed)
	{
		m_flSavedSpeed = MIN(fIdealSpeed, m_flSavedSpeed + (GetIdealAccel() * flInterval));
	}
	else if (m_flSavedSpeed > fIdealSpeed)
	{
		m_flSavedSpeed = MAX(fIdealSpeed, m_flSavedSpeed - (GetIdealAccel() * flInterval));
	}
	*/
	// cap velocity at our ideal
	/*
	float fLength = m_vecSavedVelocity.Length();
	//Msg("Speed = %f ", fLength2D);
	if (fIdealSpeed <= 0)
	{
		m_vecSavedVelocity.Init();
	}
	else 
	{
		
		if (fLength > fIdealSpeed)
		{
			float fSlowDown = fIdealSpeed / fLength;
			m_vecSavedVelocity *= fSlowDown;
			//Msg("Slowdown = %f", fSlowDown);
		}
	}
	*/
	//Msg("\n");
	
	/*
	// set our move direction to the way we're facing
	QAngle angFacing = GetLocalAngles();
	angFacing[ROLL] = 0;
	angFacing[PITCH] = 0;
	AngleVectors(angFacing, &dir);

	Vector vecIdealVelocity = dir * m_flSavedSpeed;
	m_vecSavedVelocity = vecIdealVelocity;
	*/
	
	// smooth current vel to ideal
	/*
	Vector vecVelDiff = vecIdealVelocity - m_vecSavedVelocity;
	for (int i=0;i<3;i++)
	{
		float fAmountToMove = abs(vecVelDiff[i]) / 10.0f;
		fAmountToMove *= gpGlobals->frametime * asw_drone_smooth_speed.GetFloat();
		if (vecIdealVelocity[i] > m_vecSavedVelocity[i])
		{
			m_vecSavedVelocity[i] = MIN(m_vecSavedVelocity[i] + fAmountToMove, vecIdealVelocity[i]);
		}
		else if (vecIdealVelocity[i] < m_vecSavedVelocity[i])
		{
			m_vecSavedVelocity[i] = MAX(m_vecSavedVelocity[i] - fAmountToMove, vecIdealVelocity[i]);
		}
	}*/

	Vector vecRequestedMovement = m_vecSavedVelocity;

	// check for alien pushaway forces
	m_bPushed = false;
	if ( asw_springcol.GetBool() && !IsPerformingOverrideMove() && CanBePushedAway() )
	{
		SetupPushawayVector();
		vecRequestedMovement += m_vecLastPush;

		// cap it again
		float fLength = vecRequestedMovement.Length();
		//Msg("Speed = %f ", fLength2D);
		if (fIdealSpeed <= 0)
		{
			vecRequestedMovement.Init();
		}
		else 
		{
			if (fLength > fIdealSpeed)
			{
				float fSlowDown = fIdealSpeed / fLength;
				vecRequestedMovement *= fSlowDown;
				//Msg("Slowdown = %f", fSlowDown);
			}
		}
	}
	
	// do the movement
	Vector vecOriginalPos = GetAbsOrigin();	
	vecRequestedMovement.z = fZMovement;
	m_vecSavedVelocity.z = fZMovement;
	bool bFailedToMove = false;
	if (GetTask() && (GetTask()->iTask == TASK_MELEE_ATTACK1))		// do a non plane sliding movement for attacking
	{
		if ( WalkMove( vecRequestedMovement * flInterval, MASK_NPCSOLID ) == false )
		{
			//Attempt a half-step
			if ( WalkMove( (vecRequestedMovement*0.5f) * flInterval,  MASK_NPCSOLID) == false )
			{
				
			}
			else
			{

			}
		}
	}
	else		// do sliding movement for normal chasing
	{	
		CMoveData MoveData;
		MoveData.m_vecVelocity = vecRequestedMovement;
		MoveData.SetAbsOrigin( GetAbsOrigin() );
		Vector oldPos = GetAbsOrigin();
		g_pDroneMovement->ProcessMovement(this, &MoveData, flInterval);
		UTIL_SetOrigin(this, MoveData.GetAbsOrigin());						
		Vector movediff = GetAbsOrigin() - oldPos;
		float fRequestedMovementLength = (vecRequestedMovement.Length() * flInterval);
		float fFractionMoved = 0;
		if (fRequestedMovementLength > 0)
		{
			fFractionMoved = movediff.Length() / fRequestedMovementLength;
			if (fFractionMoved <= ASW_FAILED_MOVE_FRACTION)
			{
				// todo: don't set this if the thing blocking us was another drone?
				bFailedToMove = true;
				if (asw_debug_drone.GetBool())
					Msg("Drone failed to move (%f/%f) fraction: %f abs=%f,%f,%f\n", 
						fFractionMoved * fRequestedMovementLength, fRequestedMovementLength, fFractionMoved,
						vecRequestedMovement.x, vecRequestedMovement.y, vecRequestedMovement.z);
			}
		}		
	}

	// find out how much we actually moved
	Vector vecMoveDifference = GetAbsOrigin() - vecOriginalPos;	
	vecRequestedMovement = vecMoveDifference / flInterval;

	// set our saved speed to the actual direction moved, and speed too if it's lower
	float fOriginalRequestSpeed = m_vecSavedVelocity.Length();
	m_vecSavedVelocity = vecRequestedMovement;
	float fNewSpeed = m_vecSavedVelocity.Length();
	if (fNewSpeed > fOriginalRequestSpeed)
		m_vecSavedVelocity *= (fOriginalRequestSpeed/fNewSpeed);	
	m_vecSavedVelocity.z = vecMoveDifference.z;

	//if (m_bPushed)
	//{
		//float scale_vel = 1.0f - (m_vecLastPush.Length2D() / asw_springcol_push_cap.GetFloat());
		//m_vecSavedVelocity *= scale_vel;
	//}

	// make sure our motor knows we're travelling at this speed, so override movement smoothly disengages
	SetAbsVelocity(m_vecSavedVelocity);
	GetMotor()->SetMoveVel(m_vecSavedVelocity);

	if (CheckStuck() && m_vecLastGoodPosition != vec3_origin)
	{
		SetAbsOrigin(m_vecLastGoodPosition);
	}
	return !bFailedToMove;
}


void CASW_Drone_Advanced::NPCThink()
{
	//if (HasCondition(COND_NPC_FREEZE))
		//Msg("Drone is frozen\n!");
	//else
		//Msg("Drone is unfrozen\n");
	if (!CheckStuck())
	{
		m_vecLastGoodPosition = GetAbsOrigin();
	}
	
	//CASW_Player *pPlayer;
	//for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	//{
		//pPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex( i ));
		//if (pPlayer)
			//pPlayer->MoveMarineToPredictedPosition();
	//}
	
	m_bPerformingOverride = (GetTask() && 
		( (GetTask()->iTask == TASK_DRONE_WAIT_FOR_OVERRIDE_MOVE) || 
		  (GetTask()->iTask == TASK_MELEE_ATTACK1)	   ) );

	BaseClass::NPCThink();

	m_bPerformingOverride = (GetTask() && 
		( (GetTask()->iTask == TASK_DRONE_WAIT_FOR_OVERRIDE_MOVE) || 
		  (GetTask()->iTask == TASK_MELEE_ATTACK1)	   ) );

	
	//for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	//{
		//pPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex( i ));
		//if (pPlayer)
	///		pPlayer->RestoreMarinePosition();
	//}
	
	if (asw_drone_show_override.GetBool())
	{
		float flYaw = GetAbsAngles().y;		
		if (IsPerformingOverrideMove())
			NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), flYaw, 64, 16, 255, 255, 0, 0, true, 0.1f );
		else
			NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), flYaw, 64, 16, 0, 0, 255, 0, true, 0.1f );

	}
	else if (asw_drone_show_facing.GetBool())
	{
		float flYaw = GetAbsAngles().y;
		NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), flYaw, 64, 16, 128, 128, 255, 0, true, 0.1f );
	}

	float fSpeed = GetAbsVelocity().Length();
	static float fPathingSpeed = 0;
	static float fOverrideSpeed = 0;	
	if (IsPerformingOverrideMove() && GetActivity() == ACT_RUN && GetGroundEntity() && GetAbsVelocity().z == 0)
	{
		if (fSpeed > fOverrideSpeed)
		{
			fOverrideSpeed = fSpeed;
			//Msg("High override = %f High pathing = %f\n", fOverrideSpeed, fPathingSpeed);
		}
	}
	else
	{
		if (fSpeed > fPathingSpeed && fSpeed<400)
		{
			fPathingSpeed = fSpeed;
			//Msg("High override = %f High pathing = %f\n", fOverrideSpeed, fPathingSpeed);
		}
	}
}

bool CASW_Drone_Advanced::CanBePushedAway()
{
	// if doing stationary, well telegraphed melee attacks then don't get pushed away during them
	bool bMeleeAttack = ( IsCurSchedule( SCHED_ASW_ALIEN_MELEE_ATTACK1, false ) || IsCurSchedule( SCHED_ASW_ALIEN_SLOW_MELEE_ATTACK1, false ) 
			|| IsCurSchedule( SCHED_DRONE_POUNCE ) );
	
	if ( !asw_drone_override_attack.GetBool() && bMeleeAttack )
	{
		return false;
	}

	return !( IsCurSchedule( SCHED_DRONE_BURROW_WAIT, false ) || IsCurSchedule( SCHED_DRONE_WAIT_FOR_CLEAR_UNBORROW, false )
		|| IsCurSchedule( SCHED_DRONE_BURROW_OUT, false ) || IsCurSchedule( SCHED_DRONE_FEEDING, false ) );
}

int CASW_Drone_Advanced::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	CTakeDamageInfo newInfo( info );

	if ( asw_drone_weak_from_behind.GetBool() )
	{
		Vector		vRightNPC, vForwardNPC;
		AngleVectors( GetAbsAngles(), &vForwardNPC, &vRightNPC, NULL );

		//Vector vForwardEnemy = GetAbsOrigin() - info.GetDamagePosition();
		//vForwardEnemy.z = 0.0f;
		//vForwardEnemy.NormalizeInPlace();
			
		float		flResult = vForwardNPC.Dot( info.GetDamageForce().Normalized() );
		if ( flResult > 0.4f )		// double damage if shot behind
		{
			newInfo.ScaleDamage( 2.0f );

			int iDamCustom = info.GetDamageCustom();
			iDamCustom |= DAMAGE_FLAG_WEAKSPOT;
			newInfo.SetDamageCustom( iDamCustom );
		}
	}

	return BaseClass::OnTakeDamage_Alive( newInfo );
}

//DRONETODO
int CASW_Drone_Advanced::MeleeAttack1Conditions( float flDot, float flDist )
{
	float		flPrDist, flPrDot;
	Vector		vecPrPos;
	Vector2D	vec2DPrDir;
	
	//Get our likely position in one half second
	//UTIL_PredictedPosition( GetEnemy(), 0.5f, &vecPrPos );
	if (!GetEnemy())
		return COND_TOO_FAR_TO_ATTACK;
	vecPrPos = GetEnemy()->GetAbsOrigin();

	//Get the predicted distance and direction
	flPrDist	= ( vecPrPos - GetAbsOrigin() ).Length();
	vec2DPrDir	= ( vecPrPos - GetAbsOrigin() ).AsVector2D();

	Vector vecBodyDir = BodyDirection2D();

	Vector2D vec2DBodyDir = vecBodyDir.AsVector2D();
	
	flPrDot	= DotProduct2D ( vec2DPrDir, vec2DBodyDir );

	if (!asw_drone_attacks.GetBool())
		return COND_TOO_FAR_TO_ATTACK;

	// have to get close to attack if stunned
	float fAttackRange = m_bElectroStunned ? ASW_DRONE_MELEE1_START_ATTACK_RANGE * 0.7f : ASW_DRONE_MELEE1_START_ATTACK_RANGE;
	if ( flPrDist > fAttackRange )
		return COND_TOO_FAR_TO_ATTACK;

	if ( flPrDot < 0 )	// try generous way
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_MELEE_ATTACK1;
}

//DRONETODO
int CASW_Drone_Advanced::MeleeAttack2Conditions( float flDot, float flDist )
{
	// See if it's too soon to pounce again
	if ( m_flPounceTime > gpGlobals->curtime )
		return 0;

	float		flPrDist, flPrDot;
	Vector		vecPrPos;
	Vector2D	vec2DPrDir;

	//Get our likely position in one half second
	UTIL_PredictedPosition( GetEnemy(), 0.25f, &vecPrPos );

	//Get the predicted distance and direction
	flPrDist	= ( vecPrPos - GetAbsOrigin() ).Length();
	vec2DPrDir	= ( vecPrPos - GetAbsOrigin() ).AsVector2D();

	Vector vecBodyDir = BodyDirection2D();

	Vector2D vec2DBodyDir = vecBodyDir.AsVector2D();

	flPrDot	= DotProduct2D ( vec2DPrDir, vec2DBodyDir );

	if ( flPrDist > ASW_DRONE_MELEE2_RANGE_MAX )
	{
		//m_flPounceTime = gpGlobals->curtime + 0.2f;
		return COND_TOO_FAR_TO_ATTACK;
	}
	else if ( flPrDist < ASW_DRONE_MELEE2_RANGE_MIN )
	{
		//m_flPounceTime = gpGlobals->curtime + 0.2f;
		return COND_TOO_CLOSE_TO_ATTACK;
	}

	trace_t	tr;
	AI_TraceHull( WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), -Vector(8,8,8), Vector(8,8,8), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction < 1.0f )
		return 0;

	//if ( IsMoving() )
		//m_bLeapAttack = true;
	//else
		//m_bLeapAttack = false;

	return COND_CAN_MELEE_ATTACK2;
}

void CASW_Drone_Advanced::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->event == AE_DRONE_JUMPATTACK )
	{
		// Ignore if we're in mid air
		//if ( m_bMidPounce )
			//return;

		CBaseEntity *pEnemy = GetEnemy();

		if ( pEnemy )
		{
// 			if ( m_bCommittedToJump )
// 			{
// 				JumpAttack( false, m_vecCommittedJumpPos );
// 			}
// 			else
			{
				// Jump at my enemy's eyes.
				//JumpAttack( false, pEnemy->EyePosition() );

				// jump straight ahead
				Vector vecForward;
				AngleVectors( EyeAngles(), &vecForward );
				vecForward.z = 0;
				vecForward.NormalizeInPlace();
				PounceAttack( false, GetAbsOrigin() + vecForward * asw_drone_leap_distance.GetFloat() );
			}

			//m_bCommittedToJump = false;

		}
		else
		{
			// Jump hop, don't care where.
			PounceAttack( true );
		}

		return;
	}

	if ( pEvent->event == AE_DRONE_HOP )
	{
		m_flNextHopTime = gpGlobals->curtime + asw_drone_hop_interval.GetFloat();
		// TODO: pick a side with room, or abort
		// jump to a random side
		QAngle angJumpDir = EyeAngles();
		angJumpDir[ YAW ] += RandomFloat() > 0.5f ? 45 : -45;
		Vector vecJumpDir;
		AngleVectors( angJumpDir, &vecJumpDir );
		vecJumpDir.z = 0;
		vecJumpDir.NormalizeInPlace();
		PounceAttack( false, GetAbsOrigin() + vecJumpDir * asw_drone_hop_distance.GetFloat(), 16.0f, 0.0f );
		return;
	}

	if ( pEvent->event == AE_DRONE_WALK_FOOTSTEP )
	{
		//EmitSound( "NPC_Antlion.Footstep", pEvent->eventtime );
		return;
	}

	if ( pEvent->event == AE_DRONE_FOOTSTEP_SOFT )
	{
		//EmitSound( "NPC_Antlion.FootstepSoft", pEvent->eventtime );
		return;
	}

	if ( pEvent->event == AE_DRONE_FOOTSTEP_HEAVY )
	{
		//EmitSound( "NPC_Antlion.FootstepHeavy", pEvent->eventtime );
		return;
	}

	if ( pEvent->event == AE_ALIEN_MELEE_HIT1 )
	{
		float flDamage = ASWGameRules()->ModifyDamageByLevel( sk_asw_drone_damage.GetFloat(), GetLevel() );
		CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_melee_damage );
		CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_melee_damage_scale );
		flDamage = MAX( flDamage, 1.0f );

		MeleeAttack( ASW_DRONE_MELEE1_RANGE, flDamage, QAngle( 20.0f, 0.0f, -12.0f ), Vector( -250.0f, 1.0f, 1.0f ) );
		return;
	}

	if ( pEvent->event == AE_ALIEN_MELEE_HIT2 )
	{
		float flDamage = ASWGameRules()->ModifyDamageByLevel( sk_asw_drone_damage.GetFloat(), GetLevel() );
		CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_melee_damage );
		CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_melee_damage_scale );
		flDamage = MAX( flDamage, 1.0f );

		MeleeAttack( ASW_DRONE_MELEE1_RANGE, flDamage, QAngle( 20.0f, 0.0f, 0.0f ), Vector( -350.0f, 1.0f, 1.0f ) );
		return;
	}	
	
	if ( pEvent->event == AE_DRONE_MELEE1_SOUND )
	{
		EmitSound( "ASW_Drone.Attack" );
		return;
	}
	
	if ( pEvent->event == AE_DRONE_MELEE2_SOUND )
	{
		EmitSound( "ASW_Drone.Attack" );
		return;
	}

	if ( pEvent->event == AE_DRONE_MOUTH_BLEED )
	{
		Vector vecOrigin, vecDir;
		if (GetAttachment( LookupAttachment("mouth") , vecOrigin, &vecDir ))
			UTIL_ASW_BloodDrips( vecOrigin+vecDir*3, vecDir, BLOOD_COLOR_RED, 6 );
		return;
	}

	if ( pEvent->event == AE_DRONE_ALERT_SOUND )
	{
		EmitSound( "ASW_Drone.Alert" );
		return;
	}

	if ( pEvent->event == AE_DRONE_BURROW_OUT )
	{
		//EmitSound( "NPC_Antlion.BurrowOut" );

		//Shake the screen
		//UTIL_ScreenShake( GetAbsOrigin(), 0.5f, 80.0f, 1.0f, 256.0f, SHAKE_START );

		//Throw dust up
		//CreateDust();

		RemoveEffects( EF_NODRAW );
		RemoveFlag( FL_NOTARGET );

		return;
	}

	if (pEvent->event == AE_DRONE_SHADOW_ON)
	{
		RemoveEffects( EF_NOSHADOW );
		return;
	}

	if ( pEvent->event == AE_ASW_FOOTSTEP )
	{
		// footsteps are played clientside
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

//DRONETODO
void CASW_Drone_Advanced::StartTouch( CBaseEntity *pOther )
{
	BaseClass::StartTouch( pOther );

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(pOther);
	if (pMarine)
	{
		int iTouchDamage = asw_drone_touch_damage.GetInt();
		if (GetActivity() == ACT_CLIMB_UP || GetActivity() == ACT_CLIMB_DISMOUNT)
		{
			// if we touched the marine while climbing up, deliver a big dose of melee damage to him
			iTouchDamage = 20;
			EmitSound( "ASW_Drone.Attack" );

			// shove him a bit too
			Vector vecDir = pMarine->WorldSpaceCenter() - WorldSpaceCenter();
			//vecDir.z = 0.0; // planar
			VectorNormalize( vecDir );
			vecDir *= 200.0f;
			pMarine->ApplyAbsVelocityImpulse(vecDir);

			// we'll fall down already now?
		}
		// don't hurt him if he was hurt recently
		if (m_fLastTouchHurtTime + 0.6f > gpGlobals->curtime || iTouchDamage <= 0)
		{
			//Msg("already hurt recently: %f (cur=%f\n)", m_fLastTouchHurtTime, gpGlobals->curtime);
			return;
		}
		// hurt the marine
		Vector vecForceDir = ( pMarine->GetAbsOrigin() - GetAbsOrigin() );
		float fTouchDamage = ASWGameRules()->ModifyDamageByLevel( iTouchDamage, GetLevel() );
		CTakeDamageInfo info( this, this, fTouchDamage, DMG_SLASH );
		CalculateMeleeDamageForce( &info, vecForceDir, pMarine->GetAbsOrigin() );
		pMarine->TakeDamage( info );
		//Msg("HURTING MARINE: %f (cur=%f\n)", m_fLastTouchHurtTime, gpGlobals->curtime);
		m_fLastTouchHurtTime = gpGlobals->curtime;
	}
}

// DRONETODO
void CASW_Drone_Advanced::MeleeAttack( float distance, float damage, QAngle &viewPunch, Vector &shove )
{
	Vector vecForceDir;

	m_bHasAttacked = true;

	// Always hurt bullseyes for now
	if ( ( GetEnemy() != NULL ) && ( GetEnemy()->Classify() == CLASS_BULLSEYE ) )
	{
		vecForceDir = (GetEnemy()->GetAbsOrigin() - GetAbsOrigin());
		CTakeDamageInfo info( this, this, damage, DMG_SLASH );
		CalculateMeleeDamageForce( &info, vecForceDir, GetEnemy()->GetAbsOrigin() );
		GetEnemy()->TakeDamage( info );
		return;
	}

	CBaseEntity *pHurt = CheckTraceHullAttack( distance, -Vector(16,16,32), Vector(16,16,32), damage, DMG_SLASH, asw_drone_melee_force.GetFloat() );

	if ( pHurt )
	{
		// Play a random attack hit sound
		EmitSound( "ASW_Drone.Attack" );

		// change our sequence to one with the hit in it
		if ( GetActivity() == ACT_MELEE_ATTACK1 )
		{
			//SetActivity( (Activity) ACT_MELEE_ATTACK1_HIT );
		}
	}
}

// DRONETODO
void CASW_Drone_Advanced::BuildScheduleTestBits( void )
{
	//Don't allow any modifications when scripted
	if ( m_NPCState == NPC_STATE_SCRIPT )
		return;

	//Make sure we interrupt a run schedule if we can jump
	if ( IsCurSchedule(SCHED_CHASE_ENEMY) )
	{
		SetCustomInterruptCondition( COND_ENEMY_UNREACHABLE );
	}

	//Interrupt any schedule unless already fleeing, burrowing, burrowed, or unburrowing.
	if( GetFlags() & FL_ONGROUND )
	{
		if ( GetEnemy() == NULL )
		{
			SetCustomInterruptCondition( COND_HEAR_PHYSICS_DANGER );
		}					
	}

	BaseClass::BuildScheduleTestBits();
}

// DRONETODO
void CASW_Drone_Advanced::GatherEnemyConditions( CBaseEntity *pEnemy )
{
	// Do the base class
	BaseClass::GatherEnemyConditions( pEnemy );

	// If we're not already too far away, check again
	//TODO: Check to make sure we don't already have a condition set that removes the need for this
	if ( HasCondition( COND_ENEMY_UNREACHABLE ) == false )
	{
		Vector	predPosition;
		UTIL_PredictedPosition( GetEnemy(), 1.0f, &predPosition );

		Vector	predDir = ( predPosition - GetAbsOrigin() );
		float	predLength = VectorNormalize( predDir );

		// See if we'll be outside our effective target range
		if ( predLength > 2000 ) // m_flEludeDistance
		{
			Vector	predVelDir = ( predPosition - GetEnemy()->GetAbsOrigin() );
			float	predSpeed  = VectorNormalize( predVelDir );

			// See if the enemy is moving mostly away from us
			if ( ( predSpeed > 512.0f ) && ( DotProduct( predVelDir, predDir ) > 0.0f ) )
			{
				// Mark the enemy as eluded and burrow away
				ClearEnemyMemory();
				Msg("Drone lost enemy in CASW_Drone_Advanced::GatherEnemyConditions\n");
				SetEnemy( NULL );
				SetIdealState( NPC_STATE_ALERT );
				SetCondition( COND_ENEMY_UNREACHABLE );
			}
		}
	}
}

// DRONETODO
bool CASW_Drone_Advanced::OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval )
{
  	// FIXME: this will break scripted sequences that walk when they have an enemy
	
  	if ( GetEnemy() && GetNavigator()->GetMovementActivity() == ACT_RUN )
  	{
		Vector vecEnemyLKP = GetEnemyLKP();
		
		// Only start facing when we're close enough
		if ( UTIL_DistApprox( vecEnemyLKP, GetAbsOrigin() ) < 192 )
		{
			AddFacingTarget( GetEnemy(), vecEnemyLKP, 1.0, 0.2 );
		}
	}
	else	// otherwise face wher we're going
	{
		AddFacingTarget(move.target, 1.0, 0.2);
	}

	return BaseClass::OverrideMoveFacing( move, flInterval );
}

Activity CASW_Drone_Advanced::NPC_TranslateActivity( Activity eNewActivity )
{
	if ( eNewActivity == ACT_MELEE_ATTACK1 && !asw_drone_override_attack.GetBool() )
	{
		return (Activity) ACT_DRONE_STANDING_MELEE;
	}

	//if (eNewActivity == ACT_RUN)
	//{
		//eNewActivity = ( Activity ) ACT_DRONE_RUN_ATTACKING;
		//return eNewActivity;
	//}
	//if ( eNewActivity == ACT_CLIMB_DOWN )
		//return ACT_CLIMB_UP;

	return BaseClass::NPC_TranslateActivity(eNewActivity);
}

void CASW_Drone_Advanced::RunTaskOverlay()
{/*
	if ( IsCurTaskContinuousMove() )
	{
		Activity curActivity = GetNavigator()->GetMovementActivity();
		Activity newActivity = curActivity;

		switch( curActivity )
		{
		case ACT_WALK:
			newActivity = ACT_WALK_AIM;
			break;
		case ACT_RUN:
			newActivity = ACT_RUN_AIM;
			break;
		}		

		if ( curActivity != newActivity )
		{
			GetNavigator()->SetMovementActivity( newActivity );
		}
	}*/
	BaseClass::RunTaskOverlay();
}
/*
void CASW_Drone_Advanced::ReachedEndOfSequence()
{
	BaseClass::ReachedEndOfSequence();

	if (GetTask()->iTask == TASK_MELEE_ATTACK1 && GetActivity() == ACT_DRONE_RUN_ATTACKING)
	{
		Msg("Making task complete early!\n");
		TaskComplete();
		SetActivity( ACT_RUN );
	}
}*/

// DRONETODO
void CASW_Drone_Advanced::RunTask( const Task_t *pTask )
{
	// make sure the drone is small when bashing a door, or trying to get to a door
	SetSmallDoorBashHull(pTask->iTask == TASK_DRONE_ATTACK_DOOR || pTask->iTask == TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT);

	switch ( pTask->iTask )
	{
	case TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT:
		{
			// see if we're near enough to the door
			if (LinearDistanceToDoor() <= asw_drone_door_distance.GetFloat())
				TaskComplete();
			
			bool fTimeExpired = ( pTask->flTaskData != 0 && pTask->flTaskData < gpGlobals->curtime - GetTimeTaskStarted() );
			
			if (fTimeExpired || GetNavigator()->GetGoalType() == GOALTYPE_NONE)
			{
				//if (fTimeExpired)
					//Msg("Finished TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT with fTimeExpired\n");
				//else
					//Msg("Finished TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT with run no goal in runtask\n");
				//TaskComplete();
				//GetNavigator()->StopMoving();		// Stop moving
				//SetSchedule(SCHED_DRONE_DOOR_WAIT);
				TaskFail("Can't get to door");
			}
			else if (!GetNavigator()->IsGoalActive())
			{
				SetIdealActivity( GetStoppedActivity() );
			}
			else
			{
				// Check validity of goal type
				ValidateNavGoal();
			}

			break;
		}
	case TASK_DRONE_WAIT_FACE_ENEMY:
		{
			Vector vecEnemyLKP = GetEnemyLKP();
			if (!FInAimCone( vecEnemyLKP ))
			{
				GetMotor()->SetIdealYawToTargetAndUpdate( vecEnemyLKP , AI_KEEP_YAW_SPEED );
			}

			// stop waiting if our enemy moved
			if ((vecEnemyLKP - m_vecEnemyStandoffPosition).Length() > 120.0f)
			{
				TaskComplete();
			}
			else if ( IsWaitFinished() )
			{
				TaskComplete();
			}
			break;
		}
	case TASK_DRONE_FACE_FOOD:
		{
			if ( m_hFood.Get() )
			{
				// If the yaw is locked, this function will not act correctly
				Assert( GetMotor()->IsYawLocked() == false );

				Vector vecFood = m_hFood->WorldSpaceCenter();
				if ( !FInAimCone( vecFood ) )
				{
					GetMotor()->SetIdealYawToTarget( vecFood );
					GetMotor()->SetIdealYaw( CalcReasonableFacing( true ) ); // CalcReasonableFacing() is based on previously set ideal yaw
				}
				else
				{
					float flReasonableFacing = CalcReasonableFacing( true );
					if ( fabsf( flReasonableFacing - GetMotor()->GetIdealYaw() ) > 1 )
						GetMotor()->SetIdealYaw( flReasonableFacing );
				}

				GetMotor()->UpdateYaw();

				if ( FacingIdeal() )
				{
					TaskComplete();
				}
			}
			else
			{
				TaskComplete();
			}
			break;
		}
	case TASK_DRONE_WAIT_FOR_OVERRIDE_MOVE:
		{
			bool fTimeExpired = ( pTask->flTaskData != 0 && pTask->flTaskData < gpGlobals->curtime - GetTimeTaskStarted() );
			
			if (fTimeExpired || !GetEnemy() || m_lifeState == LIFE_DEAD || GetHealth() <= 0)
			{
				TaskComplete();
				//GetNavigator()->StopMoving();		// Stop moving
			}			
			break;
		}
	case TASK_DRONE_DOOR_WAIT:
		{
			CASW_Door *pDoor = m_hBlockingDoor.Get();
			if ( !pDoor || pDoor->m_bDoorFallen
					|| ( GetEnemy() && !IsBehindDoor( GetEnemy() ) && !IsMotive( ASW_MOTIVE_MOVE_TO_IGNORE_MARINES ) ) )	// or enemy is no longer behind the door
			{
				//if (!pDoor && entindex()==45)
					//Msg("Drone completing door wait since no door\n");
				//else if (entindex() == 45)
					//Msg("Drone completing door wait since door health is 0\n");
				
				m_iDoorPos = 0;
				TaskComplete();
			}
			break;
		}
	case TASK_DRONE_BURROW_WAIT:
		//See if enough time has passed
		if ( m_flBurrowTime < gpGlobals->curtime )
		{
			TaskComplete();
		}
		break;
	case TASK_DRONE_ATTACK_DOOR:
		{
			//if ( IsActivityFinished() )
			//{
				// periodically check if the door is still ok to bash
				if ( m_DurationDoorBash.Expired() )
				{
					if (!ValidBlockingDoor())
					{
						TaskComplete();
					}
					m_DurationDoorBash.Reset();
				}
				//else
					//ResetIdealActivity( SelectDoorBash() );
			//}
			break;
		}

	case TASK_DRONE_CHECK_FOR_UNBORROW:
		//Must wait for our next check time
		if ( m_flBurrowTime > gpGlobals->curtime )
			return;

		//See if we can pop up
		// todo: see if a marine is near?
		//if ( ValidBurrowPoint( GetAbsOrigin() ) )
		{
			m_spawnflags &= ~SF_NPC_GAG;			
			RemoveSolidFlags( FSOLID_NOT_SOLID );

			TaskComplete();
			return;
		}

	case TASK_DRONE_UNBURROW:
		{
			AutoMovement( );
			if ( IsActivityFinished() && GetCycle() >= 1.0f )
			{
				//Msg(" Burrow out complete seq = %d cycle = %f last vis cycle = %f\n", GetSequence(), GetCycle(), GetLastVisibleCycle( GetModelPtr(), GetSequence() ) );
				TaskComplete();
			}
			break;
		}

		//Try again in a couple of seconds
		m_flBurrowTime = gpGlobals->curtime + random->RandomFloat( 0.5f, 1.0f );
		break;
	default:
		{
			BaseClass::RunTask(pTask);
			break;
		}
	}

	switch ( pTask->iTask )
	{
		case TASK_MELEE_ATTACK1:
		{
			if (TaskIsComplete())
			{
				//m_flSpeed = GetIdealSpeed();
#ifdef INFESTED_DLL
		if (ai_sequence_debug.GetBool() == true && (m_debugOverlays & OVERLAY_NPC_SELECTED_BIT))
		{
			DevMsg("RunTask TASK_MELEE_ATTACK1 calling SetActivity(ACT_RUN)");
		}
#endif
				//SetActivity( ACT_RUN );
				GetNavigator()->ClearGoal();
				m_flSavedSpeed = GetIdealSpeed();

			}
			break;
		}
	}
	
/*
	//if (!HasCondition(COND_NPC_FREEZE) && !IsCurSchedule(SCHED_NPC_FREEZE))
	//{
		if (GetActivity() == ACT_RUN || GetActivity() == ACT_DRONE_RUN_ATTACKING
			|| GetActivity() == ACT_MELEE_ATTACK1)
			m_flPlaybackRate = 1.25f;
		else
			m_flPlaybackRate = 1.0f;
	//}
		*/
}

void CASW_Drone_Advanced::Event_Killed( const CTakeDamageInfo &info )
{
	CTakeDamageInfo newInfo( info );

	trace_t tr;
	UTIL_TraceLine( GetAbsOrigin() + Vector( 0, 0, 16 ), GetAbsOrigin() - Vector( 0, 0, 64 ), MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
	UTIL_DecalTrace( &tr, "GreenBloodBig" );

	BaseClass::Event_Killed( newInfo );
}

// === Door Bashing stuff ========

// does a rough check to see if we have a clear direct path to the target entity
//   (this is used to determine if we should use override movement, or pathed)
bool CASW_Drone_Advanced::HasOverridePathTo(CBaseEntity* pEnt)
{
	trace_t	tr;
	//UTIL_TraceLine( EyePosition(), GetEnemy()->WorldSpaceCenter(), MASK_SOLID, this, GetCollisionGroup(), &tr );
	CDroneTraceFilterLOS traceFilter( this, GetCollisionGroup() );
	UTIL_TraceLine( EyePosition(), pEnt->WorldSpaceCenter(), MASK_OPAQUE_AND_NPCS, &traceFilter, &tr );
	if (tr.m_pEnt != pEnt && tr.fraction < 1.0f)	// centre of the alien can't see the centre of the enemy
		return false;

	// check our corners
	Vector vecOffset(0,0,0);
	vecOffset.x = GetHullMins().x;
	vecOffset.y = GetHullMins().y;
	UTIL_TraceLine( WorldSpaceCenter() + vecOffset, pEnt->WorldSpaceCenter() + vecOffset, MASK_OPAQUE_AND_NPCS, &traceFilter, &tr );
	if (tr.m_pEnt != pEnt && tr.fraction < 1.0f)	// centre of the alien can't see this corner
		return false;

	vecOffset.x = GetHullMaxs().x;
	UTIL_TraceLine( WorldSpaceCenter() + vecOffset, pEnt->WorldSpaceCenter() + vecOffset, MASK_OPAQUE_AND_NPCS, &traceFilter, &tr );
	if (tr.m_pEnt != pEnt && tr.fraction < 1.0f)	// centre of the alien can't see this corner
		return false;

	vecOffset.x = GetHullMins().x;
	vecOffset.y = GetHullMaxs().y;
	UTIL_TraceLine( WorldSpaceCenter() + vecOffset, pEnt->WorldSpaceCenter() + vecOffset, MASK_OPAQUE_AND_NPCS, &traceFilter, &tr );
	if (tr.m_pEnt != pEnt && tr.fraction < 1.0f)	// centre of the alien can't see this corner
		return false;

	vecOffset.x = GetHullMaxs().x;
	UTIL_TraceLine( WorldSpaceCenter() + vecOffset, pEnt->WorldSpaceCenter() + vecOffset, MASK_OPAQUE_AND_NPCS, &traceFilter, &tr );
	if (tr.m_pEnt != pEnt && tr.fraction < 1.0f)	// centre of the alien can't see this corner
		return false;

		//AIMoveTrace_t moveTrace;
		//unsigned testFlags = AITGM_IGNORE_FLOOR;
		//GetMoveProbe()->TestGroundMove( GetLocalOrigin(), GetEnemy()->WorldSpaceCenter(), MASK_OPAQUE_AND_NPCS, testFlags, &moveTrace );
		//if ( !IsMoveBlocked(moveTrace.fStatus) || 
			//( moveTrace.flTotalDist - moveTrace.flDistObstructed < GetEnemy()->BoundingRadius() * 1.5 )
			//)
	return true;
}

bool CASW_Drone_Advanced::CheckStuck()
{
	trace_t traceresult;	
	Ray_t ray;
	ray.Init( GetAbsOrigin(), GetAbsOrigin(), GetHullMins(), GetHullMaxs() );
	UTIL_TraceRay( ray, MASK_NPCSOLID, this, COLLISION_GROUP_NPC, &traceresult );
	if ( (traceresult.contents & MASK_NPCSOLID) && traceresult.m_pEnt )
	{
		return true;
	}
	if (traceresult.fraction < 1.0f)
		return true;
	return false;
}

void CASW_Drone_Advanced::ClearBurrowPoint( const Vector &origin )
{
	CBaseEntity *pEntity = NULL;
	float		flDist;
	Vector		vecSpot, vecCenter, vecForce;

	//Cause a ruckus
	//UTIL_ScreenShake( origin, 1.0f, 80.0f, 1.0f, 256.0f, SHAKE_START );

	//Iterate on all entities in the vicinity.
	for ( CEntitySphereQuery sphere( origin, 128 ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		//if ( pEntity->m_takedamage != DAMAGE_NO && pEntity->Classify() != CLASS_PLAYER && pEntity->VPhysicsGetObject() )
		if ( pEntity->Classify() != CLASS_PLAYER && pEntity->VPhysicsGetObject() )
		{
			vecSpot	 = pEntity->BodyTarget( origin );
			vecForce = ( vecSpot - origin ) + Vector( 0, 0, 16 );

			// decrease damage for an ent that's farther from the bomb.
			flDist = VectorNormalize( vecForce );

			//float mass = pEntity->VPhysicsGetObject()->GetMass();
			CollisionProp()->RandomPointInBounds( vec3_origin, Vector( 1.0f, 1.0f, 1.0f ), &vecCenter );

			if ( flDist <= 128.0f )
			{
				pEntity->VPhysicsGetObject()->Wake();
				pEntity->VPhysicsGetObject()->ApplyForceOffset( vecForce * 250.0f, vecCenter );
			}
		}
	}
}

void CASW_Drone_Advanced::Unburrow( void )
{
	SetIdealActivity( GetBurrowOutActivity() );
	m_iStartBurrowed = 0;	
	ClearBurrowPoint(GetAbsOrigin());	// physics blast anything in the way out of the way

	//Become solid again and visible
	m_spawnflags &= ~SF_NPC_GAG;	
	RemoveSolidFlags( FSOLID_NOT_SOLID );
	m_takedamage	= DAMAGE_YES;

	SetGroundEntity( NULL );

	//If we have an enemy, come out facing them
	/*
	if ( GetEnemy() )
	{
		Vector	dir = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
		VectorNormalize(dir);

		QAngle angles = GetAbsAngles();
		angles[ YAW ] = UTIL_VecToYaw( dir );
		SetLocalAngles( angles );
	}*/
}

void CASW_Drone_Advanced::CreateDust( bool placeDecal )
{
	trace_t	tr;
	AI_TraceLine( GetAbsOrigin()+Vector(0,0,1), GetAbsOrigin()-Vector(0,0,64), MASK_SOLID_BRUSHONLY | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP, this, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction < 1.0f )
	{
		surfacedata_t *pdata = physprops->GetSurfaceData( tr.surface.surfaceProps );

		if ( ( pdata->game.material == CHAR_TEX_CONCRETE ) || 
			 ( pdata->game.material == CHAR_TEX_DIRT ) ||
			 ( pdata->game.material == CHAR_TEX_SAND ) )
		{
			UTIL_CreateAntlionDust( tr.endpos + Vector(0,0,24), GetAbsAngles() );
			
			if ( placeDecal )
			{
				UTIL_DecalTrace( &tr, "Antlion.Unburrow" );
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: Determine whether or not the drone is a screamer.
//-----------------------------------------------------------------------------
void CASW_Drone_Advanced::DetermineScreamer()
{
//	float flChance = asw_drone_screamer_chance.GetFloat() * ASWDirector()->ActivePlayerCount();
//	m_bScreamer = ( flChance > RandomFloat( 0.0f, 100.0f ) );

	// No screamers for now.  This will become another creature!
	m_bScreamer = false;
}

// DRONETODO
void CASW_Drone_Advanced::GatherConditions( void )
{	
	BaseClass::GatherConditions();

	bool bHadBlocked = HasCondition(COND_DRONE_BLOCKED_BY_DOOR);	

	// check if we have a clear view of our enemy, to do simple chasing movement instead of pathed movement
	bool bLOS = false;
	if (GetEnemy())
	{
		Vector diff = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
		float dist = diff.Length2D();
		if (dist < 1000)
		{
			//Vector eyediff = GetEnemy()->WorldspaceCenter() - EyePosition();
			bLOS = HasOverridePathTo(GetEnemy());
		}
	}
	ClearCondition(COND_DRONE_GAINED_LOS);
	if (!bLOS && m_bLastSoftLOS)
	{
		ClearCondition(COND_DRONE_LOS);
		SetCondition(COND_DRONE_LOST_LOS);
		m_fLastLostLOSTime = gpGlobals->curtime;
	}
	else if (bLOS)
	{		
		if (!m_bLastSoftLOS)
		{
			SetCondition(COND_DRONE_GAINED_LOS);
			//Msg("%f COND_DRONE_GAINED_LOS\n", gpGlobals->curtime);
		}
		SetCondition(COND_DRONE_LOS);
		ClearCondition(COND_DRONE_LOST_LOS);
	}
	else
	{
		ClearCondition( COND_DRONE_LOS );
		ClearCondition( COND_DRONE_LOST_LOS );
	}
	m_bLastSoftLOS = HasCondition( COND_DRONE_LOS );

	static int conditionsToClear[] = 
	{
		COND_DRONE_BLOCKED_BY_DOOR,
		COND_DRONE_DOOR_OPENED,
	};

	ClearConditions( conditionsToClear, ARRAYSIZE( conditionsToClear ) );

	if ( m_hBlockingDoor == NULL || 
		 ( m_hBlockingDoor->IsDoorOpen() || 
		   m_hBlockingDoor->IsDoorOpening() || m_hBlockingDoor->m_bDoorFallen )  )
	{
		ClearCondition( COND_DRONE_BLOCKED_BY_DOOR );
		if ( m_hBlockingDoor != NULL )
		{
			SetCondition( COND_DRONE_DOOR_OPENED );
			m_hBlockingDoor = NULL;
		}
	}
	else
	{
		if (!bHadBlocked)
		{
			if (asw_debug_drone.GetBool())
				Msg("Setting door blocked condition\n");
		}
		SetCondition( COND_DRONE_BLOCKED_BY_DOOR );
	}

	if ( HasCondition( COND_LIGHT_DAMAGE ) )
	{
		SetCondition( COND_DRONE_HURT_HOP );
			// TODO: do I need to clear this cond later?
	}
}

//---------------------------------------------------------
//---------------------------------------------------------

// DRONETODO
int CASW_Drone_Advanced::SelectSchedule( void )
{
	// If we're supposed to be burrowed, stay there
	if ( m_iStartBurrowed > 0 )
		return SCHED_DRONE_BURROW_WAIT;

	// check for jumping off marine heads
	if (GetGroundEntity() && GetGroundEntity()->Classify() == CLASS_ASW_MARINE && DoJumpOffHead())
		return SCHED_ASW_ALIEN_JUMP;

	if ( asw_drone_hop.GetBool() && HasCondition( COND_DRONE_HURT_HOP ) && gpGlobals->curtime > m_flNextHopTime )
		return SCHED_DRONE_HOP;

	//Msg("Drone Selecting schedule\n");
	if ( HasCondition( COND_DRONE_BLOCKED_BY_DOOR ) && m_hBlockingDoor != NULL )
	{
		//Msg("%d: possible selecting bash schedule\n", entindex());
		ClearCondition( COND_DRONE_BLOCKED_BY_DOOR );
		if ( ValidBlockingDoor() )
		{
			//Msg(" yes i did\n");
			return SCHED_DRONE_BASH_DOOR;
		}
		//Msg("Clearing door as it's not a valid blocking door\n");
		m_hBlockingDoor = NULL;
	}
	if ( m_hBlockingBreakable.Get() != NULL )
	{
		return SCHED_DRONE_BASH_BREAKABLE;
	}

	int nSched = SelectFlinchSchedule_ASW();
	if ( nSched != SCHED_NONE )
		return nSched;

	if ( GetEnemy() && GetEnemy()->Classify() == CLASS_ASW_MARINE )
	{
		CASW_Marine *pMarine = static_cast<CASW_Marine*>( GetEnemy() );
		if ( !pMarine->IsInTargetSlot( this, GetTargetSlotType() ) )
			return SCHED_RUN_RANDOM;
	}

	return BaseClass::SelectSchedule();
}

// DRONETODO
int CASW_Drone_Advanced::SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode )
{
	if ( HasCondition( COND_DRONE_BLOCKED_BY_DOOR ) && m_hBlockingDoor != NULL )
	{
		ClearCondition( COND_DRONE_BLOCKED_BY_DOOR );
		if ( ValidBlockingDoor()) // && failedSchedule != SCHED_DRONE_BASH_DOOR )
		{
			if (asw_debug_drone.GetBool())
				Msg("selecting bash from fail schedule\n");
			return SCHED_DRONE_BASH_DOOR;
		}
		//Msg("Clearing door in schedule failure because valid=%d failed=%d\n", ValidBlockingDoor(), (int) failedSchedule);
		m_hBlockingDoor = NULL;
	}

	return BaseClass::SelectFailSchedule( failedSchedule, failedTask, taskFailCode );
}

// DRONETODO
bool CASW_Drone_Advanced::ValidBlockingDoor()
{
	if (m_hBlockingDoor == NULL)
		return false;

	if (m_hBlockingDoor->IsDoorOpen() || m_hBlockingDoor->IsDoorOpening())
		return false;

	if (m_hBlockingDoor->m_bDoorFallen)
		return false;

	// not a valid door if our enemy isn't behind it
	if ( !IsMotive( ASW_MOTIVE_MOVE_TO_IGNORE_MARINES ) && ( !GetEnemy() || !IsBehindDoor( GetEnemy() ) ) )
		return false;

	return true;
}

// DRONETODO
void CASW_Drone_Advanced::StartTask( const Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_MELEE_ATTACK1:
		{
			// check for making a marine shout out in fear
			if (!m_bDoneAlienCloseChatter && gpGlobals->curtime > s_fNextTooCloseChatterTime)
			{
				CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(GetEnemy());
				if (pMarine)
				{
					pMarine->GetMarineSpeech()->Chatter(CHATTER_ALIEN_TOO_CLOSE);
					m_bDoneAlienCloseChatter = true;
					s_fNextTooCloseChatterTime = gpGlobals->curtime + random->RandomInt(10, 30);
				}
			}
			BaseClass::StartTask( pTask );
			break;
		}
	case TASK_SMALL_FLINCH:
	case TASK_BIG_FLINCH:
		{
			Remember(bits_MEMORY_FLINCHED);
			Activity flinch = GetFlinchActivity( false, false );
			SetIdealActivity( flinch );
			if (flinch == ACT_DRONE_TINY_FLINCH)
				m_flNextFlinchTime = gpGlobals->curtime + 0.45f;
			else if (flinch == ACT_SMALL_FLINCH)
				m_flNextFlinchTime = gpGlobals->curtime + 0.8f;
			else if (flinch == ACT_BIG_FLINCH)
				m_flNextFlinchTime = gpGlobals->curtime + 1.25f;
			break;
		}
	case TASK_DRONE_YAW_TO_DOOR:
		{
			AssertMsg( m_hBlockingDoor != NULL, "Expected condition handling to break schedule before landing here" );
			if ( m_hBlockingDoor != NULL )
			{
				SetDoorBashYaw();
				GetMotor()->SetIdealYaw( m_flDoorBashYaw );
			}
			TaskComplete();
			break;
		}
	case TASK_DRONE_YAW_TO_BREAKABLE:
		{
			AssertMsg( m_hBlockingBreakable != NULL, "Expected condition handling to break schedule before landing here" );
			if ( m_hBlockingBreakable != NULL )
			{
				float flYaw = UTIL_VecToYaw( m_hBlockingBreakable->WorldSpaceCenter() - WorldSpaceCenter() );
				GetMotor()->SetIdealYaw( flYaw );
			}
			TaskComplete();
			break;
		}
	case TASK_DRONE_FACE_FOOD:
		{
			if ( m_hFood.Get() )
			{
				Vector vecFood = m_hFood->GetAbsOrigin();
				if (!FInAimCone( vecFood ))
				{
					GetMotor()->SetIdealYawToTarget( vecFood );
					GetMotor()->SetIdealYaw( CalcReasonableFacing( true ) ); // CalcReasonableFacing() is based on previously set ideal yaw
					SetTurnActivity(); 
				}
				else
				{
					float flReasonableFacing = CalcReasonableFacing( true );
					if ( fabsf( flReasonableFacing - GetMotor()->GetIdealYaw() ) < 1 )
						TaskComplete();
					else
					{
						GetMotor()->SetIdealYaw( flReasonableFacing );
						SetTurnActivity();
					}
				}
			}
			else
			{
				TaskComplete();
			}
			break;
		}
	case TASK_DRONE_GET_PATH_TO_DOOR:
		{
			Vector vecGoalPos;
			Vector vecDir;

			float fDistToDoor = LinearDistanceToDoor();
			// if we have no door to bash then just set a path to our current loc
			if (!m_hBlockingDoor.IsValid() || fDistToDoor <= asw_drone_door_distance.GetFloat())
			{
				AI_NavGoal_t goal( GetAbsOrigin() );
				GetNavigator()->SetGoal(goal);
				TaskComplete();
				break;
			}

			vecDir = GetLocalOrigin() - m_hBlockingDoor->GetLocalOrigin();
			VectorNormalize(vecDir);
			vecDir.z = 0;

			Vector vecDoorPos = m_hBlockingDoor->GetAbsOrigin();
			// head to the sides of the door?
			if (m_iDoorPos == 1)
			{
				Vector vecSide;
				QAngle angFacing = m_hBlockingDoor->GetAbsAngles();
				angFacing[YAW] += 90;
				AngleVectors(angFacing, &vecSide);				
				vecDoorPos += vecSide * 50.0f;				
			}
			else if (m_iDoorPos == 2)
			{
				Vector vecSide;
				QAngle angFacing = m_hBlockingDoor->GetAbsAngles();
				angFacing[YAW] += 90;
				AngleVectors(angFacing, &vecSide);				
				vecDoorPos -= vecSide * 50.0f;	
			}

			m_iDoorPos = m_iDoorPos + 1;

			AI_NavGoal_t goal( m_hBlockingDoor->WorldSpaceCenter() );

			goal.pTarget = m_hBlockingDoor;
			GetNavigator()->SetGoal( goal );

			if ( asw_debug_drone.GetInt() == 1 )
			{
				NDebugOverlay::Cross3D( vecGoalPos, Vector(8,8,8), -Vector(8,8,8), 0, 255, 0, true, 2.0f );
				NDebugOverlay::Line( vecGoalPos, m_hBlockingDoor->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
				NDebugOverlay::Line( m_hBlockingDoor->WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), 0, 255, 0, true, 2.0f );
			}

			TaskComplete();
		}
		break;
	case TASK_DRONE_GET_CIRCLE_PATH:
		{
			CBaseEntity *pEnemy = GetEnemy();
			if (!pEnemy)
			{
				TaskFail(FAIL_NO_ROUTE);
				return;
			}
			// We want to move to a different location around our enemy, because the route from here to him is blocked
			// (even with triangulation).   We could pick a random spot around him, but that would probably cause lots
			// of drones to bump into each other.  Let's try and make them move anticlockwise around the enemy

			// rotate our position around the enemy by a random amount
			Vector vecDiff = GetAbsOrigin() - GetEnemy()->GetAbsOrigin();
			float dist = vecDiff.Length();
			float fYaw = UTIL_VecToYaw(vecDiff);
			fYaw -= random->RandomFloat(20.0f, 40.0f);
			QAngle newDir(0, fYaw, 0);
			Vector vecNewPos;
			AngleVectors(newDir, &vecNewPos);
			vecNewPos *= dist * (random->RandomFloat(0.8f, 1.2f));
			vecNewPos += GetEnemy()->GetAbsOrigin();

			// do a trace towards our new picked pos and stop at an obstruction, just to make it less likely we're
			// sending the AI into a solid object
			trace_t tr;			
			UTIL_TraceHull( GetAbsOrigin() + Vector(0, 0, 20),
							vecNewPos  + Vector(0, 0, 20),
							Vector(-5, -5, -5),
							Vector(5, 5, 5),
							MASK_NPCSOLID_BRUSHONLY,
							this,
							COLLISION_GROUP_NONE,
							&tr );

			Vector vecCirclePos;
			if (tr.fraction == 1.0)
				vecCirclePos = vecNewPos;
			else if (tr.fraction > 0)
				vecCirclePos = tr.endpos;
			else
			{
				TaskFail(FAIL_NO_ROUTE);
			}

			AI_NavGoal_t goal( vecCirclePos );

			TranslateNavGoal( pEnemy, goal.dest );

			if ( GetNavigator()->SetGoal( goal, AIN_CLEAR_TARGET ) )
			{
				TaskComplete();
			}
			else
			{
				// no way to get there =(
				DevWarning( 2, "TASK_DRONE_GET_CIRCLE_PATH failed!!\n" );				
				TaskFail(FAIL_NO_ROUTE);
			}
			break;
		}
	case TASK_DRONE_WAIT_FACE_ENEMY:
		SetWait( pTask->flTaskData );
		m_vecEnemyStandoffPosition = GetEnemyLKP();
		break;
	case TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT:
		{
			// see if we're near enough to the door
			if (LinearDistanceToDoor() <= asw_drone_door_distance.GetFloat())
				TaskComplete();			

			if (GetNavigator()->GetGoalType() == GOALTYPE_NONE)
			{
				//Msg("%d: Finished TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT with no goal\n", entindex());
				TaskComplete();
				GetNavigator()->ClearGoal();		// Clear residual state
			}
			else if (!GetNavigator()->IsGoalActive())
			{
				SetIdealActivity( GetStoppedActivity() );
			}
			else
			{
				// Check validity of goal type
				ValidateNavGoal();
			}
			break;
		}

	case TASK_DRONE_ATTACK_DOOR:
		{
			// check we're near enough to bash the door
			int door_dist = LinearDistanceToDoor();
			if ( door_dist > asw_drone_door_distance.GetFloat())
				TaskFail("Too far from door");
			else if (door_dist < asw_drone_door_distance_min.GetFloat())
			{
				//MoveAwayFromDoor();
			}
		 	m_DurationDoorBash.Reset();
			ResetIdealActivity( SelectDoorBash() );
			break;
		}
	case TASK_DRONE_WAIT_FOR_OVERRIDE_MOVE:
		{
			if (!GetEnemy() || m_lifeState == LIFE_DEAD || GetHealth()<=0)
			{
				TaskComplete();
			}
			else
			{
#ifdef INFESTED_DLL
		if (ai_sequence_debug.GetBool() == true && (m_debugOverlays & OVERLAY_NPC_SELECTED_BIT))
		{
			DevMsg("StartTask TASK_DRONE_WAIT_FOR_OVERRIDE_MOVE calling SetActivity(ACT_RUN)");
		}
#endif
				SetActivity(ACT_RUN);
				// note: Override move will kick in while we're doing this task and run us straight at our enemy
			}
			break;
		}
	case TASK_DRONE_BURROW_WAIT:
		//Msg("TASK_DRONE_BURROW_WAIT StartTask");
		if ( pTask->flTaskData == 1.0f )
		{
			//Set our next burrow time
			if (m_flBurrowTime == 0)
				m_flBurrowTime = gpGlobals->curtime;
			else
				m_flBurrowTime = gpGlobals->curtime + random->RandomFloat( 1,  6);
		}
		break;

	case TASK_DRONE_UNBURROW:
		//Msg("TASK_DRONE_UNBURROW StartTask");
		Unburrow();
		m_fFailedOverrideTime = gpGlobals->curtime;	// stop us doing an override move immediately
		break;
	case TASK_DRONE_CHECK_FOR_UNBORROW:
		//if ( ValidBurrowPoint( GetAbsOrigin() ) )
		//todo: if a marine is nearby?
		//Msg("TASK_DRONE_CHECK_FOR_UNBORROW StartTask");
		{
			m_spawnflags &= ~SF_NPC_GAG;
			RemoveSolidFlags( FSOLID_NOT_SOLID );
			TaskComplete();
		}
		break;
	case TASK_DRONE_DOOR_WAIT:
		{
			if (ValidBlockingDoor() && LinearDistanceToDoor() <= asw_drone_door_distance.GetFloat())
			{
				//Msg("Drone wait finishing to do a bash!\n");
				TaskComplete();
				SetSchedule(SCHED_DRONE_BASH_CLOSE_DOOR);
			}			
		}
		break;
	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//---------------------------------------------------------
//---------------------------------------------------------

// DRONETODO
bool CASW_Drone_Advanced::OnObstructionPreSteer( AILocalMoveGoal_t *pMoveGoal,
										float distClear,
										AIMoveResult_t *pResult )
{
	if ( pMoveGoal->directTrace.pObstruction )
	{
		//Msg("Drone blocked by %s\n", pMoveGoal->directTrace.pObstruction->GetClassname());		
		// check if we collide with a door or door padding
		CASW_Door *pDoor = dynamic_cast<CASW_Door *>( pMoveGoal->directTrace.pObstruction );
		if (!pDoor)
		{
			CASW_Door_Padding *pPadding = dynamic_cast<CASW_Door_Padding *>( pMoveGoal->directTrace.pObstruction );
			if (pPadding)
				pDoor = dynamic_cast<CASW_Door *>( pPadding->GetParent() );
		}
		if ( pDoor && OnObstructingASWDoor( pMoveGoal, pDoor, distClear, pResult ) )
		{
			//NDebugOverlay::HorzArrow(WorldSpaceCenter(), pMoveGoal->directTrace.pObstruction->WorldSpaceCenter(), 5, 255,255,0,255,true, 1.0f);
			return true;
		}
		else
		{
			CBreakable *pBreakable = dynamic_cast<CBreakable *>( pMoveGoal->directTrace.pObstruction );
			if ( pBreakable )
			{
				OnObstructingFuncBreakable( pBreakable );
				return true;
			}
			else
			{
				CASW_Drone_Advanced *pDrone = dynamic_cast<CASW_Drone_Advanced *>( pMoveGoal->directTrace.pObstruction );
				if (pDrone && pDrone->m_hBlockingDoor.Get() != NULL)
				{
					if (OnObstructingASWDoor( pMoveGoal, pDrone->m_hBlockingDoor.Get(), distClear, pResult ) )
					{
						//NDebugOverlay::HorzArrow(WorldSpaceCenter(), pMoveGoal->directTrace.pObstruction->WorldSpaceCenter(), 5, 255,255,0,255,true, 1.0f);
						return true;
					}
				}
			}
		}
	}
	//if (ValidBlockingDoor())
		//NDebugOverlay::HorzArrow(WorldSpaceCenter(), pMoveGoal->directTrace.pObstruction->WorldSpaceCenter(), 5, 0,0,255,255,true, 1.0f);
	//else
		//NDebugOverlay::HorzArrow(WorldSpaceCenter(), pMoveGoal->directTrace.pObstruction->WorldSpaceCenter(), 5, 255,0,0,255,true, 1.0f);

	return false;
}

bool CASW_Drone_Advanced::OnObstructingFuncBreakable( CBaseEntity *pBreakable )
{
	if ( IsCurSchedule( SCHED_DRONE_BASH_BREAKABLE ) )
		return false;

	m_hBlockingBreakable = pBreakable;
	return true;
}

bool CASW_Drone_Advanced::OnObstructingASWDoor( AILocalMoveGoal_t *pMoveGoal, CASW_Door *pDoor, 
							  float distClear, AIMoveResult_t *pResult )
{
	if ( pMoveGoal->maxDist < distClear )
		return false;

	// don't start bashing a door if we're already trying to bash a door
	if (GetTask() && GetTask()->iTask == TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT)
		return false;

	// By default, NPCs don't know how to open doors
	if ( pDoor->IsDoorClosed() || pDoor->IsDoorClosing() )
	{
		if ( distClear < 0.1 )
		{
			*pResult = AIMR_BLOCKED_ENTITY;
		}
		else
		{
			pMoveGoal->maxDist = distClear;
			*pResult = AIMR_OK;
		}

		if  ( IsMoveBlocked( *pResult ) && pMoveGoal->directTrace.vHitNormal != vec3_origin )
		{
			if (asw_debug_drone.GetBool())
				Msg("OnObstructingASWDoor setting m_hBlockingDoor, sched = %s\n", GetCurSchedule()->GetName());
			m_hBlockingDoor = pDoor;
			//m_flDoorBashYaw = UTIL_VecToYaw( pMoveGoal->directTrace.vHitNormal * -1 );	
			SetDoorBashYaw();
		}		
		return true;
	}

	return false;
}

bool CASW_Drone_Advanced::ShouldJump( void )
{
	if (!m_bJumper)
		return false;

	return BaseClass::ShouldJump();
}

#define ASW_DRONE_MAX_FEEDING_RANGE 256.0f

int CASW_Drone_Advanced::TranslateSchedule( int scheduleType )
{
	int i = BaseClass::TranslateSchedule( scheduleType );
	if ( i == SCHED_SHOVER_CHASE_ENEMY )
	{
		// decide whether to go with pathed movement or straight override running at the enemy
		if ( HasCondition( COND_DRONE_LOS ) && gpGlobals->curtime - m_fLastLostLOSTime > 2.0f
				&& asw_drone_override_move.GetBool() && ( !FailedOverrideMove() || IsMeleeAttacking() ) )
			i = SCHED_DRONE_OVERRIDE_MOVE;
		else
		{			
			i = SCHED_DRONE_CHASE_ENEMY;
		}
	}
	// translate our chase schedule into our version which is interrupted by a blocked door
	if ( i == SCHED_DRONE_DOOR_WAIT && m_hBlockingDoor.Get() && !m_hBlockingDoor.Get()->m_bDoorFallen )
	{
		if ( m_iDoorPos < 3 )
		{
			//Msg("Translated to door bash (doorpos=%d)\n", m_iDoorPos);
			return SCHED_DRONE_BASH_DOOR;
		}
	}
	if ( i == SCHED_CHASE_ENEMY_FAILED && GetEnemy() && HasCondition( COND_DRONE_LOS ) )
	{
		return SCHED_DRONE_CIRCLE_ENEMY;
	}
	if ( i == SCHED_STANDOFF )
	{
		return SCHED_DRONE_STANDOFF;
	}

	if ( i == SCHED_IDLE_STAND && m_hFood.Get() && GetAbsOrigin().DistTo( m_hFood->WorldSpaceCenter() ) < ASW_DRONE_MAX_FEEDING_RANGE )
	{
		return SCHED_DRONE_FEEDING;
	}

	if ( i == SCHED_MELEE_ATTACK2 )
	{
		m_flPounceTime = gpGlobals->curtime + asw_drone_pounce_interval.GetFloat();

		return SCHED_DRONE_POUNCE;
	}

	return i;
}

//---------------------------------------------------------
//---------------------------------------------------------

Activity CASW_Drone_Advanced::SelectDoorBash()
{
	//if ( random->RandomInt( 1, 3 ) == 1 )
		//return ACT_MELEE_ATTACK1;
	return (Activity)ACT_DRONE_WALLPOUND;
}

bool CASW_Drone_Advanced::IsCurTaskContinuousMove()
{
	const Task_t* pTask = GetTask();
	if( !pTask )
		return true;

	switch( pTask->iTask )
	{
	case TASK_DRONE_WAIT_FOR_OVERRIDE_MOVE:
		return true;
		break;

	case TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT:
		return true;
		break;

	default:
		return BaseClass::IsCurTaskContinuousMove();
		break;
	}
}

int	CASW_Drone_Advanced::DrawDebugTextOverlays()
{
	int text_offset = BaseClass::DrawDebugTextOverlays();

	if (m_debugOverlays & OVERLAY_TEXT_BIT)
	{
		if (GetEnemy())
		{
			if (HasCondition(COND_CAN_MELEE_ATTACK1))
				NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("VVV CAN ATTACK VV"),0);
			else
				NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("--- CAN'T ATTACK ---"),0);
			text_offset++;
		}
		if (CapabilitiesGet() & bits_CAP_MOVE_JUMP)
			NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("Can Jump!"),0);
		else
			NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("Cannot jump."),0);
		text_offset++;
			
		if (HasCondition(COND_DRONE_LOS))
			NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("Has COND_DRONE_LOS"),0);
		else
			NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("No COND_DRONE_LOS"),0);
		text_offset++;
		if (HasCondition(COND_DRONE_GAINED_LOS))
			NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("Has COND_DRONE_GAINED_LOS"),0);
		else
			NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("No COND_DRONE_GAINED_LOS"),0);
		text_offset++;

		if (HasCondition(COND_DRONE_HURT_HOP))
			NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("Has COND_DRONE_HURT_HOP"),0);
		else
			NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("No COND_DRONE_HURT_HOP"),0);
		text_offset++;		

		if (GetTask() && ( (GetTask()->iTask == TASK_DRONE_DOOR_WAIT) || (GetTask()->iTask == TASK_DRONE_ATTACK_DOOR)))
		{
			if (GetEnemy() && !IsBehindDoor(GetEnemy()))
				NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("Enemy behind door"),0);
			else
				NDebugOverlay::EntityText(entindex(),text_offset,CFmtStr("Not behind door or no enemy"),0);
			text_offset++;
		}

		NDebugOverlay::EntityText( entindex(), text_offset++, m_bMidPounce ? "- MID POUNCE -" : "NOT POUNCING", 0 );
		
	}
	return text_offset;
}

// DRONETODO
bool CASW_Drone_Advanced::MovementCost( int moveType, const Vector &vecStart, const Vector &vecEnd, float *pCost )
{	
	float multiplier = 1;
	if ( moveType == bits_CAP_MOVE_JUMP )
	{
		*pCost *= 10.0f;	// discourage jumping
	}
	else if ( moveType == bits_CAP_MOVE_CLIMB )
	{
		float delta = vecEnd.z - vecStart.z;
		multiplier = ( delta > 0 ) ? 0.5 : 4.0;		// make it really expensive to climb down
		*pCost *= multiplier;
	}

	// increase cost of marines can see vecend?
	//if (UTIL_ASW_MarineViewCone(vecEnd))
		//multiplier *= asw_marine_view_cone_cost.GetFloat();	

	return ( multiplier != 1 );
}

//-----------------------------------------------------------------------------
// Purpose: Custom trace filter used for NPC LOS traces
//-----------------------------------------------------------------------------
CDroneTraceFilterLOS::CDroneTraceFilterLOS( IHandleEntity *pHandleEntity, int collisionGroup ) :
		CTraceFilterSimple( pHandleEntity, collisionGroup )
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDroneTraceFilterLOS::ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
{
	CBaseEntity *pEntity = (CBaseEntity *)pServerEntity;

	if ( !pEntity->BlocksLOS() )
		return false;

	if (pEntity->Classify() == CLASS_ASW_DRONE)
		return false;

	if (pEntity->Classify() == CLASS_ASW_SHIELDBUG)
		return false;

	return CTraceFilterSimple::ShouldHitEntity( pServerEntity, contentsMask );
}

// only shock damage counts as heavy (and thus causes a flinch even during normal running)
bool CASW_Drone_Advanced::IsHeavyDamage( const CTakeDamageInfo &info )
{
	// shock damage never causes flinching
	if (( info.GetDamageType() & DMG_SHOCK ) != 0 )
		return false;

	// explosions always cause a flinch
	if (( info.GetDamageType() & DMG_BLAST ) != 0 )
		return true;

	// todo: melee, based on marine's melee skill?

	// check the attacker's weapon, if this is a marine
	//if (info.GetAttacker())
	//{
		//Msg("Drone attacked by %s\n", info.GetAttacker()->GetClassname());
	//}
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(info.GetAttacker());

	if (pMarine)
	{
		ASW_Marine_Class MarineClass = pMarine->GetMarineProfile()->GetMarineClass();
		CASW_Weapon *pWeapon = pMarine->GetActiveASWWeapon();
		
		bool bFlinch = false;

		if ( pWeapon )
		{
			bFlinch = pWeapon->ShouldAlienFlinch(this, info);
		}

		if ( asw_debug_alien_damage.GetBool() )
		{
			Msg("Drone checking damage from a marine, of type: %d\n", info.GetDamageType());
		}

		if ( asw_drone_weak_from_behind.GetBool() )		// always flinch when shot from behind if drones are weak from behind
		{
			Vector vecSrcDiff = pMarine->GetAbsOrigin() - GetAbsOrigin();
			VectorNormalize( vecSrcDiff );
			Vector forward;
			QAngle angFacing = GetAbsAngles();
			AngleVectors( angFacing, &forward );
			float flForwardDot = forward.Dot( vecSrcDiff );

			if ( flForwardDot < 0.1f )
			{
				bFlinch = true;
			}
		}
		
		// if we've been kicked by a marine, store the flinch we should do based on that marine's melee skill
		//  added: if the inflictor is a melee marine, only allow DMG_CLUB flinching if the weapon also allows it
		if ( (info.GetDamageType() & DMG_CLUB) != 0 && (MarineClass != MARINE_CLASS_NCO || bFlinch) )
		{
			// always reflinch on melee attack
			m_flNextFlinchTime = gpGlobals->curtime - 1;

			Vector vecSrcDiff = pMarine->GetAbsOrigin() - GetAbsOrigin();
			VectorNormalize( vecSrcDiff );
			Vector forward;
			QAngle angFacing = GetAbsAngles();
			AngleVectors( angFacing, &forward );
			float flForwardDot = forward.Dot( vecSrcDiff );

			angFacing[YAW] += 90;
			AngleVectors( angFacing, &forward );
			float flSideDot = forward.Dot( vecSrcDiff );

			// if we're facing the marine, stagger back
			if ( flForwardDot > 0.5f )
			{
				m_FlinchActivity = (Activity) ACT_DRONE_STAGGER_BACKFAR_FLINCH;
			}
			else if ( flForwardDot < 0.5f )
			{
				m_FlinchActivity = (Activity) ACT_BIG_FLINCH;
			}
			else if ( flSideDot > 0.5f )
			{
				m_FlinchActivity = (Activity) ACT_DRONE_LEFT_FLINCH;
			}
			else
			{
				m_FlinchActivity = (Activity) ACT_DRONE_RIGHT_FLINCH;
			}
			/*
			int i = pMarine->GetAlienMeleeFlinch();
			if (i == 0)
				m_FlinchActivity = (Activity) ACT_DRONE_TINY_FLINCH;
			else if (i == 2)
				m_FlinchActivity = (Activity) ACT_BIG_FLINCH;
			else 
				m_FlinchActivity = (Activity) ACT_SMALL_FLINCH;
			*/
			//Msg("Storing flinch %d (%d)\n", (int) m_FlinchActivity, i);
			bFlinch = true;
		}

		return bFlinch;
	}
	m_FlinchActivity = ACT_INVALID;
	return false;
}

void CASW_Drone_Advanced::ForceFlinch( const Vector &vecSrc )
{	
	BaseClass::ForceFlinch( vecSrc );

	// always reflinch on melee attack
	m_flNextFlinchTime = gpGlobals->curtime - 1;

	Vector vecSrcDiff = vecSrc - GetAbsOrigin();
	VectorNormalize( vecSrcDiff );
	Vector forward;
	QAngle angFacing = GetAbsAngles();
	AngleVectors( angFacing, &forward );
	float flForwardDot = forward.Dot( vecSrcDiff );

	angFacing[YAW] += 90;
	AngleVectors( angFacing, &forward );
	float flSideDot = forward.Dot( vecSrcDiff );

	// if we're facing the marine, stagger back
	if ( flForwardDot > 0.5f )
	{
		m_FlinchActivity = (Activity) ACT_DRONE_STAGGER_BACKFAR_FLINCH;
	}
	else if ( flForwardDot < 0.5f )
	{
		m_FlinchActivity = (Activity) ACT_BIG_FLINCH;
	}
	else if ( flSideDot > 0.5f )
	{
		m_FlinchActivity = (Activity) ACT_DRONE_LEFT_FLINCH;
	}
	else
	{
		m_FlinchActivity = (Activity) ACT_DRONE_RIGHT_FLINCH;
	}
}

int CASW_Drone_Advanced::SelectFlinchSchedule_ASW()
{
	//if ( IsCurSchedule( SCHED_ASW_FLINCH ) )
		//return SCHED_NONE;

	if (!HasCondition(COND_HEAVY_DAMAGE))	// only flinch on heavy damage condition (which is set if a particular marine's weapon + skills cause a flinch)
		return SCHED_NONE;

	if (asw_debug_alien_damage.GetBool())
		Msg("We have COND_HEAVY_DAMAGE, so flinching\n");

	return SCHED_NONE; //SCHED_ASW_FLINCH;
}

void CASW_Drone_Advanced::CheckFlinches( void )
{
	// If we're currently flinching, don't allow gesture flinches to be overlaid
	//if ( IsCurSchedule( SCHED_ASW_FLINCH ) )
	{
		//ClearCondition( COND_LIGHT_DAMAGE );
		//ClearCondition( COND_HEAVY_DAMAGE );
	}
	// asw - drone doesn't support gesture flinches
/*
	// If we've taken heavy damage, try to do a full schedule flinch
	if ( HasCondition(COND_HEAVY_DAMAGE) )
 	{
		// If we've already flinched recently, gesture flinch instead.
		if ( HasMemory(bits_MEMORY_FLINCHED) )
		{
			// Clear the heavy damage condition so we don't interrupt schedules
			// when we play a gesture flinch because we recently did a full flinch.
			// Prevents the player from stun-locking enemies, even though they don't full flinch.
			ClearCondition( COND_HEAVY_DAMAGE );
		}
		else if ( !HasInterruptCondition(COND_HEAVY_DAMAGE) )
		{
			// If we have taken heavy damage, but the current schedule doesn't 
			// break on that, resort to just playing a gesture flinch.
			PlayFlinchGesture();
		}

		// Otherwise, do nothing. The heavy damage will interrupt our schedule and we'll flinch.
	}
	else if ( HasCondition( COND_LIGHT_DAMAGE ) )
	{
		// If we have taken light damage play gesture flinches
		PlayFlinchGesture();
	}
	*/

	// If it's been a while since we did a full flinch, forget that we flinched so we'll flinch fully again
	if ( HasMemory(bits_MEMORY_FLINCHED) && gpGlobals->curtime > m_flNextFlinchTime )
	{
		Forget(bits_MEMORY_FLINCHED);
	}
}

Activity CASW_Drone_Advanced::GetFlinchActivity( bool bHeavyDamage, bool bGesture )
{
	static int iFlinchCount = 0;
	iFlinchCount++;
	if (asw_debug_alien_damage.GetBool())
		Msg("Drone flinching (total flinch count = %d)\n", iFlinchCount);
	// todo: if we have a flinch damage type set, use that
	if (m_FlinchActivity != ACT_INVALID)
	{
		if (asw_debug_alien_damage.GetBool())
			Msg("  Returning stored melee flinch %d\n", (int) m_FlinchActivity);
		return m_FlinchActivity;
	}

	//Msg("Returning default small flinch\n");
	//return (Activity) ACT_SMALL_FLINCH;
	// random flinch
	//   todo: use longer flinch for bigger melee hits?
	float f = random->RandomFloat();
	if (f < 0.3f)
		return (Activity) ACT_DRONE_TINY_FLINCH;
	else if (f < 0.66f)
		return (Activity) ACT_SMALL_FLINCH;
	return (Activity) ACT_BIG_FLINCH;
}

void CASW_Drone_Advanced::SetSmallDoorBashHull( bool bSmall )
{
	// don't change if something else is already messing with our hull
	if (IsUsingSmallHull())
		return;

	if ( bSmall && !m_bUsingSmallDoorBashHull )
	{
		m_bUsingSmallDoorBashHull = true;
		UTIL_SetSize(this, NAI_Hull::SmallMins(GetHullType()),NAI_Hull::SmallMaxs(GetHullType()));		
		if ( VPhysicsGetObject() )
		{
			SetupVPhysicsHull();
		}
	}
	else if (!bSmall && m_bUsingSmallDoorBashHull)
	{
		trace_t tr;
		Vector	vUpBit = GetAbsOrigin();
		vUpBit.z += 1;

		// check we have room to grow
		AI_TraceHull( GetAbsOrigin(), vUpBit, GetHullMins(),
			GetHullMaxs(), MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
		if ( !tr.startsolid && (tr.fraction == 1.0) )
		{				
			m_bUsingSmallDoorBashHull = false;
			UTIL_SetSize(this, GetHullMins(),GetHullMaxs());		
			if ( VPhysicsGetObject() )
			{
				SetupVPhysicsHull();
			}
		}
	}
	
}

// a rough heuristic to see if our enemy is sitting behind a door
bool CASW_Drone_Advanced::IsBehindDoor(CBaseEntity *pOther)
{
	CASW_Door *pDoor = m_hBlockingDoor.Get();
	if (!pOther || !pDoor)
	{
		//Msg("no door or other in behind door test\n");
		return false;
	}

	Vector diff = pOther->GetAbsOrigin() - GetAbsOrigin();
	Vector doorDiff = pDoor->GetAbsOrigin() - GetAbsOrigin();

	// if they're nearer than the door, they're probably not behind it
	if (diff.LengthSqr() < doorDiff.LengthSqr())
	{
		//Msg("Other too near in behind door test\n");
		return false;
	}

	// if they're not in the direction of the door, they're probably not behind it
	VectorNormalize(diff);
	VectorNormalize(doorDiff);
	if (diff.Dot(doorDiff) <= 0)
	{
		//Msg("Other not in door direction in behind door test\n");
		return false;
	}

	// if we can see him, he's not behind a door
	trace_t tr;
	UTIL_TraceLine(WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), MASK_NPCSOLID ,this, GetCollisionGroup(), &tr);
	if (tr.fraction >= 1.0f || tr.m_pEnt == GetEnemy())
		return false;

	return true;
}

// moves us back a bit from the door, so we're not attacking through it
void CASW_Drone_Advanced::MoveAwayFromDoor()
{
	CASW_Door *pDoor = m_hBlockingDoor.Get();
	if (!pDoor)
		return;
	
	Vector vecPerp;
	QAngle angFacing = pDoor->GetAbsAngles();
	angFacing[YAW] += 90;
	AngleVectors(angFacing, &vecPerp);
	float fDoorWidth = 75.0f;
	Vector vecDoorA = pDoor->GetAbsOrigin() + vecPerp * fDoorWidth;
	Vector vecDoorB = pDoor->GetAbsOrigin() - vecPerp * fDoorWidth;
	//NDebugOverlay::Line( vecDoorA, vecDoorB, 0, 255, 0, true, 2.0f );
	float dist = CalcDistanceToLine2D(GetAbsOrigin().AsVector2D(), vecDoorA.AsVector2D(), vecDoorB.AsVector2D());
	float move_amount = (asw_drone_door_distance_min.GetFloat()) - dist;
	Vector diff = GetAbsOrigin() - pDoor->GetAbsOrigin();
	angFacing[YAW] -=90;
	Vector vecForward;
	AngleVectors(angFacing, &vecForward);
	if (diff.Dot(vecForward) < 0)
	{
		move_amount *= -1;
	}
	vecForward *= move_amount;
	Msg("Moving alien by %f, %f, %f\n", vecForward.x, vecForward.y, vecForward.z);
	SetAbsOrigin(GetAbsOrigin() + vecForward);	// todo: check this isn't making us stuck in something?
}

float CASW_Drone_Advanced::LinearDistanceToDoor()
{
	CASW_Door *pDoor = m_hBlockingDoor.Get();
	if (!pDoor)
		return -1;
	
	Vector vecPerp;
	QAngle angFacing = pDoor->GetAbsAngles();
	angFacing[YAW] += 90;
	AngleVectors(angFacing, &vecPerp);
	float fDoorWidth = 75.0f;
	Vector vecDoorA = pDoor->GetAbsOrigin() + vecPerp * fDoorWidth;
	Vector vecDoorB = pDoor->GetAbsOrigin() - vecPerp * fDoorWidth;
	//NDebugOverlay::Line( vecDoorA, vecDoorB, 0, 255, 0, true, 2.0f );
	return CalcDistanceToLine2D(GetAbsOrigin().AsVector2D(), vecDoorA.AsVector2D(), vecDoorB.AsVector2D());
}

void CASW_Drone_Advanced::SetDoorBashYaw()
{
	CASW_Door *pDoor = m_hBlockingDoor.Get();
	if (!pDoor)
		return;
	
	// figure out which side of the door we're on
	Vector vecFacing;
	Vector vecDiff = GetAbsOrigin() - pDoor->GetAbsOrigin();
	AngleVectors(pDoor->GetAbsAngles(), &vecFacing);
	float dot = DotProduct(vecFacing, vecDiff);
	if (dot < 0)
	{
		m_flDoorBashYaw = pDoor->GetAbsAngles()[YAW];
	}
	else
	{
		m_flDoorBashYaw = anglemod(pDoor->GetAbsAngles()[YAW] + 180.0f);
	}
}

// if we arrive at our destination, clear our orders
bool CASW_Drone_Advanced::ShouldClearOrdersOnMovementComplete()
{
	// don't clear our orders if we're bashing a door while traveling a route
	if ( IsMotive( ASW_MOTIVE_MOVE_TO_IGNORE_MARINES ) && IsCurSchedule( SCHED_DRONE_BASH_DOOR ) )
	{
		return false;
	}

	return BaseClass::ShouldClearOrdersOnMovementComplete();
}

bool CASW_Drone_Advanced::IsJumpLegal( const Vector &startPos, const Vector &apex, const Vector &endPos ) const
{
	// regular drones can only jump down
	if ( !m_bJumper )
	{
		if ( endPos.z > startPos.z )
			return false;
	}
	return BaseClass::IsJumpLegal( startPos, apex, endPos );
}

// Script.


//-----------------------------------------------------------------------------
// Purpose: Function called by script to get see if a drone is a screamer.
//-----------------------------------------------------------------------------
bool CASW_Drone_Advanced::FromScript_IsScreamer()
{
	return IsScreamer();
}


// headcrab style leaping test

const int ASW_DRONE_MIN_JUMP_DIST = 48;
const int ASW_DRONE_MAX_JUMP_DIST = 170;

#define DRONE_IGNORE_WORLD_COLLISION_TIME 0.5

//-----------------------------------------------------------------------------
// Purpose: Does a jump attack at the given position.
// Input  : bRandomJump - Just hop in a random direction.
//			vecPos - Position to jump at, ignored if bRandom is set to true.
//			bThrown - 
//-----------------------------------------------------------------------------
void CASW_Drone_Advanced::PounceAttack( bool bRandomJump, const Vector &vecPos, bool bThrown, float flBaseHeight, float flAdditionalHeight )
{
	Vector vecJumpVel;
	if ( !bRandomJump )
	{
		float gravity = sv_gravity.GetFloat();
		if ( gravity <= 1 )
		{
			gravity = 1;
		}

		// How fast does the headcrab need to travel to reach the position given gravity?
		float flActualHeight = vecPos.z - GetAbsOrigin().z;
		float height = flActualHeight;
		if ( height < 16 )
		{
			height = flBaseHeight; //60; //16;
		}
		else
		{
			float flMaxHeight = bThrown ? 400 : 120;
			if ( height > flMaxHeight )
			{
				height = flMaxHeight;
			}
		}

		// overshoot the jump by an additional 8 inches
		// NOTE: This calculation jumps at a position INSIDE the box of the enemy (player)
		// so if you make the additional height too high, the crab can land on top of the
		// enemy's head.  If we want to jump high, we'll need to move vecPos to the surface/outside
		// of the enemy's box.

		float additionalHeight = 0;
		if ( height < 32 )
		{
			additionalHeight = flAdditionalHeight;
		}

		height += additionalHeight;

		// NOTE: This equation here is from vf^2 = vi^2 + 2*a*d
		float speed = sqrt( 2 * gravity * height );
		float time = speed / gravity;

		// add in the time it takes to fall the additional height
		// So the impact takes place on the downward slope at the original height
		time += sqrt( (2 * additionalHeight) / gravity );

		// Scale the sideways velocity to get there at the right time
		VectorSubtract( vecPos, GetAbsOrigin(), vecJumpVel );
		vecJumpVel /= time;

		// Speed to offset gravity at the desired height.
		vecJumpVel.z = speed;

		// Don't jump too far/fast.
		float flJumpSpeed = vecJumpVel.Length();
		float flMaxSpeed = bThrown ? 1000.0f : 650.0f;
		if ( flJumpSpeed > flMaxSpeed )
		{
			vecJumpVel *= flMaxSpeed / flJumpSpeed;
		}
	}
	else
	{
		//
		// Jump hop, don't care where.
		//
		Vector forward, up;
		AngleVectors( GetLocalAngles(), &forward, NULL, &up );
		vecJumpVel = Vector( forward.x, forward.y, up.z ) * 350;
	}

	//AttackSound();
	Leap( vecJumpVel );
}

void CASW_Drone_Advanced::Leap( const Vector &vecVel )
{
	SetTouch( &CASW_Drone_Advanced::LeapTouch );

	SetCondition( COND_FLOATING_OFF_GROUND );
	SetGroundEntity( NULL );

	m_flIgnoreWorldCollisionTime = gpGlobals->curtime + DRONE_IGNORE_WORLD_COLLISION_TIME;

	if( HasHeadroom() )
	{
		// Take him off ground so engine doesn't instantly reset FL_ONGROUND.
		UTIL_SetOrigin( this, GetLocalOrigin() + Vector( 0, 0, 1 ) );
	}
	else
	{
		Msg( "no headroom\n" );
	}

	SetAbsVelocity( vecVel );

	// Think every frame so the player sees the headcrab where he actually is...
	m_bMidPounce = true;
	SetThink( &CASW_Drone_Advanced::LeapThink );
	SetNextThink( gpGlobals->curtime );
}

bool CASW_Drone_Advanced::HasHeadroom()
{
	trace_t tr;
	UTIL_TraceEntity( this, GetAbsOrigin(), GetAbsOrigin() + Vector( 0, 0, 1 ), MASK_NPCSOLID, this, GetCollisionGroup(), &tr );

#if 0
	if( tr.fraction == 1.0f )
	{
		Msg("Headroom\n");
	}
	else
	{
		Msg("NO Headroom\n");
	}
#endif

	return (tr.fraction == 1.0);
}

void CASW_Drone_Advanced::LeapThink( void )
{
	if (gpGlobals->curtime > m_flNextNPCThink)
	{
		NPCThink();
		m_flNextNPCThink = gpGlobals->curtime + 0.1;
	}

	if( GetFlags() & FL_ONGROUND && gpGlobals->curtime >= m_flIgnoreWorldCollisionTime )
	{
		//Msg( "Ending leap since I'm on the ground\n" );
 		SetAbsVelocity( vec3_origin );
// 		GetMotor()->SetMoveVel( vec3_origin );
// 		m_vecSavedVelocity = vec3_origin;
// 		if ( VPhysicsGetObject() )
// 		{
// 			VPhysicsGetObject()->SetVelocityInstantaneous( &vec3_origin, &vec3_origin );
// 		}
// 		GetNavigator()->StopMoving( true );
		
		SetThink( &CASW_Drone_Advanced::CallNPCThink );
		SetNextThink( gpGlobals->curtime + 0.1 );
		return;
	}

	SetNextThink( gpGlobals->curtime );
}

//-----------------------------------------------------------------------------
// Purpose: LeapTouch - this is the headcrab's touch function when it is in the air.
// Input  : *pOther - 
//-----------------------------------------------------------------------------

void CASW_Drone_Advanced::LeapTouch( CBaseEntity *pOther )
{
	//Msg( "Ending leap since I touched %s\n", pOther ? pOther->GetDebugName() : "NULL" );
	
	if ( !pOther->ShouldCollide( GetCollisionGroup(), PhysicsSolidMaskForEntity() ) )
		return;

	if ( !g_pGameRules->ShouldCollide( GetCollisionGroup(), pOther->GetCollisionGroup() ) )
		return;

	//if ( pOther->m_takedamage == DAMAGE_NO )
		//return;

	if ( IRelationType( pOther ) == D_HT )
	{
		if ( pOther->m_takedamage != DAMAGE_NO )
		{
			Vector vecForceDir = GetAbsVelocity();
			vecForceDir.NormalizeInPlace();
			// TODO: Check they're not behind me
			CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(pOther);
			if ( pMarine )
			{
				pMarine->Stumble( this, vecForceDir, false );
			}

			float flDamage = ASWGameRules()->ModifyDamageByLevel( sk_asw_drone_leap_damage.GetFloat(), GetLevel() );
			CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_melee_damage );
			CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_melee_damage_scale );
			flDamage = MAX( flDamage, 1.0f );

			//Vector vecForceDir = (pOther->GetAbsOrigin() - GetAbsOrigin());
			CTakeDamageInfo info( this, this, flDamage, DMG_SLASH );
			const trace_t &touchTrace = GetTouchTrace();
			CalculateMeleeDamageForce( &info, vecForceDir, touchTrace.endpos );
			pOther->TakeDamage( info );

			//BiteSound();
			//TouchDamage( pOther );
			// gib us
			//CTakeDamageInfo info(NULL, NULL, Vector(0,0,0), GetAbsOrigin(), GetHealth() * 2,
			//DMG_ACID);
			//TakeDamage(info);
		}
		else
		{
			//ImpactSound();
		}
		// Don't hit if back on ground
		//if ( !( GetFlags() & FL_ONGROUND ) && m_bDefanged)	// if we're defanged, don't infest, just do some combat damage
		//{

		//}
		//else
		//{
		//ImpactSound();
		//}
	}
	else if( !(GetFlags() & FL_ONGROUND) )
	{
		// Still in the air...
		if( gpGlobals->curtime < m_flIgnoreWorldCollisionTime )
		{
			// Headcrabs try to ignore the world, static props, and friends for a 
			// fraction of a second after they jump. This is because they often brush
			// doorframes or props as they leap, and touching those objects turns off
			// this touch function, which can cause them to hit the player and not bite.
			// A timer probably isn't the best way to fix this, but it's one of our 
			// safer options at this point (sjb).
			return;
		}

		if( !pOther->IsSolid() )
		{
			// Touching a trigger or something.
			return;
		}
	}

	//Msg( "Resetting velocity\n" );
	SetAbsVelocity( vec3_origin );
// 	GetMotor()->SetMoveVel( vec3_origin );
// 	m_vecSavedVelocity = vec3_origin;
// 	if ( VPhysicsGetObject() )
// 	{
// 		VPhysicsGetObject()->SetVelocityInstantaneous( &vec3_origin, &vec3_origin );
// 	}
// 	GetNavigator()->StopMoving( true );

	m_bMidPounce = false;	

	// make sure we're solid
	RemoveSolidFlags( FSOLID_NOT_SOLID );
	// Shut off the touch function.
	SetTouch( NULL );
	SetThink ( &CASW_Drone_Advanced::CallNPCThink );
}


AI_BEGIN_CUSTOM_NPC( asw_drone_advanced, CASW_Drone_Advanced )
	DECLARE_CONDITION( COND_DRONE_BLOCKED_BY_DOOR )
	DECLARE_CONDITION( COND_DRONE_DOOR_OPENED )
	DECLARE_CONDITION( COND_DRONE_LOS )
	DECLARE_CONDITION( COND_DRONE_LOST_LOS )
	DECLARE_CONDITION( COND_DRONE_GAINED_LOS )
	DECLARE_CONDITION( COND_DRONE_HURT_HOP )
	DECLARE_TASK( TASK_DRONE_YAW_TO_DOOR )
	DECLARE_TASK( TASK_DRONE_ATTACK_DOOR )
	DECLARE_TASK( TASK_DRONE_WAIT_FOR_OVERRIDE_MOVE )
	DECLARE_TASK( TASK_DRONE_UNBURROW )
	DECLARE_TASK( TASK_DRONE_CHECK_FOR_UNBORROW )
	DECLARE_TASK( TASK_DRONE_BURROW_WAIT )
	DECLARE_TASK( TASK_DRONE_GET_PATH_TO_DOOR )
	DECLARE_TASK( TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT )
	DECLARE_TASK( TASK_DRONE_DOOR_WAIT )
	DECLARE_TASK( TASK_DRONE_GET_CIRCLE_PATH )
	DECLARE_TASK( TASK_DRONE_WAIT_FACE_ENEMY )
	DECLARE_TASK( TASK_DRONE_FACE_FOOD )
	DECLARE_TASK( TASK_DRONE_YAW_TO_BREAKABLE )
	// Activities
	DECLARE_ACTIVITY( ACT_DRONE_RUN_ATTACKING )
	DECLARE_ACTIVITY( ACT_DRONE_WALLPOUND )
	DECLARE_ACTIVITY( ACT_DRONE_BURROW_WALL008 )
	DECLARE_ACTIVITY( ACT_DRONE_BURROW_WALL064 )
	DECLARE_ACTIVITY( ACT_DRONE_BURROW_WALL124 )
	DECLARE_ACTIVITY( ACT_DRONE_BURROW_WALL160 )
	DECLARE_ACTIVITY( ACT_DRONE_BURROW_IDLE_WALL008 )
	DECLARE_ACTIVITY( ACT_DRONE_BURROW_IDLE_WALL064 )
	DECLARE_ACTIVITY( ACT_DRONE_BURROW_IDLE_WALL124 )
	DECLARE_ACTIVITY( ACT_DRONE_BURROW_IDLE_WALL160 )
	DECLARE_ACTIVITY( ACT_DRONE_TINY_FLINCH )
	DECLARE_ACTIVITY( ACT_DRONE_STAGGER_BACK_FLINCH )
	DECLARE_ACTIVITY( ACT_DRONE_STAGGER_BACKFAR_FLINCH )
	DECLARE_ACTIVITY( ACT_DRONE_LEFT_FLINCH )
	DECLARE_ACTIVITY( ACT_DRONE_RIGHT_FLINCH )
	DECLARE_ACTIVITY( ACT_DRONE_FEEDING )
	DECLARE_ACTIVITY( ACT_DRONE_STANDING_MELEE )
	DECLARE_ACTIVITY( ACT_DRONE_POUNCE )
	DECLARE_ACTIVITY( ACT_DRONE_POUNCE2 )
	DECLARE_ACTIVITY( ACT_DRONE_HOP )
	// Events
	DECLARE_ANIMEVENT( AE_DRONE_WALK_FOOTSTEP )
	DECLARE_ANIMEVENT( AE_DRONE_FOOTSTEP_SOFT )
	DECLARE_ANIMEVENT( AE_DRONE_FOOTSTEP_HEAVY )
	DECLARE_ANIMEVENT( AE_ALIEN_MELEE_HIT1 )
	DECLARE_ANIMEVENT( AE_ALIEN_MELEE_HIT2 )	
	DECLARE_ANIMEVENT( AE_DRONE_MELEE1_SOUND )
	DECLARE_ANIMEVENT( AE_DRONE_MELEE2_SOUND )
	DECLARE_ANIMEVENT( AE_DRONE_MOUTH_BLEED )
	DECLARE_ANIMEVENT( AE_DRONE_ALERT_SOUND )
	DECLARE_ANIMEVENT( AE_DRONE_BURROW_OUT )
	DECLARE_ANIMEVENT( AE_DRONE_SHADOW_ON )
	DECLARE_ANIMEVENT( AE_DRONE_JUMPATTACK )
	DECLARE_ANIMEVENT( AE_DRONE_HOP )
	DEFINE_SCHEDULE
	( 
		SCHED_DRONE_BASH_DOOR,

		"	Tasks"
		//"		TASK_SET_ACTIVITY				ACTIVITY:ACT_ALIEN_SHOVER_ROAR"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_DRONE_DOOR_WAIT"
		"		TASK_DRONE_GET_PATH_TO_DOOR		0"
		"		TASK_RUN_PATH					0"
		"		TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT		0"
		"		TASK_DRONE_YAW_TO_DOOR			0"
		"		TASK_FACE_IDEAL					0"
		"		TASK_STOP_MOVING				1"
		"		TASK_DRONE_ATTACK_DOOR			0"
		""
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_NEW_ENEMY"
		"		COND_DRONE_DOOR_OPENED"
	)

	// attack a door we're already near to
	DEFINE_SCHEDULE
	( 
		SCHED_DRONE_BASH_CLOSE_DOOR,

		"	Tasks"		
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_DRONE_DOOR_WAIT"		
		"		TASK_DRONE_YAW_TO_DOOR			0"
		"		TASK_FACE_IDEAL					0"
		"		TASK_STOP_MOVING				1"
		"		TASK_DRONE_ATTACK_DOOR			0"
		""
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_NEW_ENEMY"
		"		COND_DRONE_DOOR_OPENED"
	)

	// attack a door we're already near to
	DEFINE_SCHEDULE
	( 
		SCHED_DRONE_BASH_BREAKABLE,

		"	Tasks"		
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_DRONE_DOOR_WAIT"		
		"		TASK_DRONE_YAW_TO_BREAKABLE			0"
		"		TASK_FACE_IDEAL					0"
		"		TASK_STOP_MOVING				1"
		"		TASK_MELEE_ATTACK1			0"
		""
		"	Interrupts"
		"		COND_ENEMY_DEAD"
		"		COND_NEW_ENEMY"
		"		COND_DRONE_DOOR_OPENED"
	)

	// drone waiting for a door to be bashed open by some other aliens
	DEFINE_SCHEDULE
	( 
		SCHED_DRONE_DOOR_WAIT,

		"	Tasks"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_IDLE"
		"		TASK_DRONE_DOOR_WAIT			1"
		""
		"	Interrupts"
		"		COND_DRONE_DOOR_OPENED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_DRONE_CHASE_ENEMY,

		"	Tasks"
		"		 TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_CHASE_ENEMY_FAILED"
		//"		 TASK_SET_TOLERANCE_DISTANCE	24"
		"		 TASK_GET_CHASE_PATH_TO_ENEMY	300"
		"		 TASK_RUN_PATH					0"
		"		 TASK_WAIT_FOR_MOVEMENT			0"
		//"		 TASK_FACE_ENEMY				0"
		"	"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_TASK_FAILED"
		"		COND_ALIEN_SHOVER_PHYSICS_TARGET"
		"		COND_DRONE_BLOCKED_BY_DOOR"
		"		COND_DRONE_GAINED_LOS"
		"		COND_HEAVY_DAMAGE"
		"		COND_DRONE_HURT_HOP"
		//"		COND_DRONE_LOS"		// this is needed for override move, but currently seems to be bugged and always on, causing this schedule to fail constantly
	)
	DEFINE_SCHEDULE
	(
		SCHED_DRONE_CIRCLE_ENEMY,	

		"	Tasks"
		"		 TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_DRONE_CIRCLE_ENEMY_FAILED"
		//"		 TASK_SET_TOLERANCE_DISTANCE	24"
		"		 TASK_DRONE_GET_CIRCLE_PATH	300"
		"		 TASK_RUN_PATH					0"
		"		 TASK_WAIT_FOR_MOVEMENT			0"
		//"		 TASK_FACE_ENEMY				0"
		"	"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_TASK_FAILED"
		"		COND_ALIEN_SHOVER_PHYSICS_TARGET"
		"		COND_DRONE_BLOCKED_BY_DOOR"
		"		COND_DRONE_GAINED_LOS"
		"		COND_HEAVY_DAMAGE"
	)
	DEFINE_SCHEDULE
	(
		SCHED_DRONE_CIRCLE_ENEMY_FAILED,	
		// much like the default standoff schedule, but the AI is more agressive at starting chasing again
		// the wait is also much shorter, so the drone will try to circle to a new position fairly quickly
		// reattempts circling once this schedule is done
		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_SET_ACTIVITY			ACTIVITY:ACT_IDLE"		// Translated to cover
		"		TASK_DRONE_WAIT_FACE_ENEMY	0.4"
		"		TASK_SET_SCHEDULE					SCHEDULE:SCHED_DRONE_CIRCLE_ENEMY"
		""
		"	Interrupts"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_ENEMY_DEAD"
		"		COND_NEW_ENEMY"
		"		COND_HEAR_DANGER"
		"		COND_HEAVY_DAMAGE"
	)
	DEFINE_SCHEDULE
	(
		SCHED_DRONE_STANDOFF,	
		// much like the default standoff schedule, but the AI is more agressive at starting chasing again
		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_SET_ACTIVITY			ACTIVITY:ACT_IDLE"		// Translated to cover
		"		TASK_DRONE_WAIT_FACE_ENEMY	2"
		""
		"	Interrupts"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_ENEMY_DEAD"
		"		COND_NEW_ENEMY"
		"		COND_HEAR_DANGER"
		"		COND_HEAVY_DAMAGE"
	)
	DEFINE_SCHEDULE
	(
		SCHED_DRONE_OVERRIDE_MOVE,	

		"	Tasks"
		"		 TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_DRONE_CHASE_ENEMY"
		"		 TASK_RUN_PATH					0"
		"		 TASK_DRONE_WAIT_FOR_OVERRIDE_MOVE			0"		
		"	"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_TASK_FAILED"
		"		COND_ALIEN_SHOVER_PHYSICS_TARGET"
		"		COND_DRONE_BLOCKED_BY_DOOR"
		"		COND_DRONE_LOST_LOS"
		"		COND_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_DRONE_BURROW_WAIT,		
		"	Tasks"		
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_ALIEN_BURROW_IDLE"
		"		TASK_SET_FAIL_SCHEDULE				SCHEDULE:SCHED_DRONE_BURROW_WAIT"
		"		TASK_DRONE_BURROW_WAIT			1"
		"		TASK_SET_SCHEDULE					SCHEDULE:SCHED_DRONE_WAIT_FOR_CLEAR_UNBORROW"
		""
		"	Interrupts"
		"		COND_TASK_FAILED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_DRONE_WAIT_FOR_CLEAR_UNBORROW,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE				SCHEDULE:SCHED_DRONE_BURROW_WAIT"
		"		TASK_DRONE_CHECK_FOR_UNBORROW		1"
		"		TASK_SET_SCHEDULE					SCHEDULE:SCHED_DRONE_BURROW_OUT"
		""
		"	Interrupts"
		"		COND_TASK_FAILED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_DRONE_BURROW_OUT,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_DRONE_BURROW_WAIT"
		"		TASK_DRONE_UNBURROW			0"
		""
		"	Interrupts"
		"		COND_TASK_FAILED"
	)

	//===============================================
	//	> Idle_Stand
	//===============================================
	DEFINE_SCHEDULE
	(
		SCHED_DRONE_FEEDING,

		"	Tasks"
		"		TASK_DRONE_FACE_FOOD	0"
		"		TASK_STOP_MOVING		1"
		"		TASK_SET_ACTIVITY		ACTIVITY:ACT_DRONE_FEEDING"
		"		TASK_WAIT				5"
		"		TASK_WAIT_PVS			0"
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_SEE_FEAR"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_SMELL"
		"		COND_PROVOKED"
		"		COND_GIVE_WAY"
		"		COND_HEAR_PLAYER"
		"		COND_HEAR_DANGER"
		"		COND_HEAR_COMBAT"
		"		COND_HEAR_BULLET_IMPACT"
		"		COND_IDLE_INTERRUPT"
	)

	// forward pounce attack
	DEFINE_SCHEDULE
	(
		SCHED_DRONE_POUNCE,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_FACE_ENEMY			0"
		"		TASK_ANNOUNCE_ATTACK	1"
		"		TASK_RESET_ACTIVITY		0"
		"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_DRONE_POUNCE2"

		"	Interrupts"
		"		COND_TASK_FAILED"
	)

	// short side dodge
	DEFINE_SCHEDULE
	(
		SCHED_DRONE_HOP,

		"	Tasks"
		//"		TASK_STOP_MOVING		0"
		//"		TASK_FACE_ENEMY			0"
		//"		TASK_ANNOUNCE_ATTACK	1"
		//"		TASK_RESET_ACTIVITY		0"
		"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_DRONE_HOP"

		"	Interrupts"
		"		COND_TASK_FAILED"
	)
AI_END_CUSTOM_NPC()