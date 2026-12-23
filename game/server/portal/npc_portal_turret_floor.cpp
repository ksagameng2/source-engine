//========= Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "portal_player.h"
#include "weapon_physcannon.h"
#include "basehlcombatweapon_shared.h"
#include "ammodef.h"
#include "ai_senses.h"
#include "ai_memory.h"
#include "sprite.h"
#include "npc_portal_turret_floor.h"

#ifdef PORTAL2
#include "explode.h"
#include "props_shared.h"
#endif // PORTAL2


#define SF_FLOOR_TURRET_AUTOACTIVATE		0x00000020
#define SF_FLOOR_TURRET_STARTINACTIVE		0x00000040
#define SF_FLOOR_TURRET_FASTRETIRE			0x00000080
#define SF_FLOOR_TURRET_OUT_OF_AMMO			0x00000100

#define	FLOOR_TURRET_PORTAL_MODEL	"models/npcs/turret/turret.mdl"
char const *const FLOOR_TURRET_FIZZLE_FX_MODEL = "models/npcs/turret/turret_fx_fizzler.mdl";
#define FLOOR_TURRET_GLOW_SPRITE	"sprites/glow1.vmt"
#define FLOOR_TURRET_BC_YAW			"aim_yaw"
#define FLOOR_TURRET_BC_PITCH		"aim_pitch"
#define	PORTAL_FLOOR_TURRET_RANGE	1024
#define	PORTAL_FLOOR_TURRET_MAX_SHOT_DELAY	2.5f
#define	FLOOR_TURRET_MAX_WAIT		4
#define FLOOR_TURRET_SHORT_WAIT		1.5f		// Used for FAST_RETIRE spawnflag

#define	FLOOR_TURRET_BOX_MODEL			"models/npcs/turret/turret_boxed.mdl"
#define	FLOOR_TURRET_BACKWARDS_MODEL	"models/npcs/turret/turret_backwards.mdl"
#define	FLOOR_TURRET_SKELETON_MODEL		"models/npcs/turret/turret_skeleton.mdl"


#define TURRET_FLOOR_SUPER_DAMAGE_MULTIPLIER 4.0f // in some cases we want them to do A LOT of damage - this gets multiplied by the normal multiplier above
#define TURRET_FLOOR_PHYSICAL_FORCE_MULTIPLIER 135.0f

//Turret skins
#define PORTAL_TURRET_CLEAN_SKIN 0
#define PORTAL_TURRET_BROKEN_SKIN 1
#define PORTAL_TURRET_CLEAN_BOUNCE_SKIN 2
#define PORTAL_TURRET_BROKEN_BOUNCE_SKIN 4
#define PORTAL_TURRET_CLEAN_SPEED_SKIN 3
#define PORTAL_TURRET_BROKEN_SPEED_SKIN 5

//Turret Models
#define PORTAL_TURRET_MODEL_INDEX_DEFAULT 0
#define PORTAL_TURRET_MODEL_INDEX_BOX 2
#define PORTAL_TURRET_MODEL_INDEX_BACKWARDS 3
#define PORTAL_TURRET_MODEL_INDEX_SKELETON 4


//Turret states
enum portalTurretState_e
{
	PORTAL_TURRET_DISABLED = TURRET_STATE_TOTAL,
	PORTAL_TURRET_COLLIDE,
	PORTAL_TURRET_PICKUP,
	PORTAL_TURRET_SHOTAT,
	PORTAL_TURRET_DISSOLVED,
	PORTAL_TURRET_FLUNG,
	PORTAL_TURRET_BURNED,
	PORTAL_TURRET_START_BURNING,

	PORTAL_TURRET_STATE_TOTAL
};

//Debug visualization
extern ConVar	g_debug_turret;
extern ConVar	player_held_object_collide_with_player;

ConVar sv_portal_turret_fire_cone_z_tolerance( "sv_portal_turret_fire_cone_z_tolerance", "45.0", FCVAR_CHEAT, "The max height of the turrets firing view cone (in degrees)", true, 0.0, true, 180 );
ConVar sv_portal_turret_burn_time_min( "sv_portal_turret_min_burn_time", "1.0f", FCVAR_CHEAT, "The min time that the turret will burn for." );
ConVar sv_portal_turret_burn_time_max( "sv_portal_turret_max_burn_time", "1.5f", FCVAR_CHEAT, "The max time that the turret will burn for." );
ConVar sv_portal_turret_shoot_at_death( "sv_portal_turret_shoot_at_death", "1", FCVAR_CHEAT, "If the turrets should shoot after they die." );
ConVar sv_portal_turret_shoot_through_portals_proximity( "sv_portal_turret_shoot_through_portals_proximity", "36864", FCVAR_CHEAT, "Only allow turrets to shoot through portals at players this close to portals (in square units)" );

//Activities
extern int ACT_FLOOR_TURRET_OPEN;
extern int ACT_FLOOR_TURRET_CLOSE;
extern int ACT_FLOOR_TURRET_OPEN_IDLE;
extern int ACT_FLOOR_TURRET_CLOSED_IDLE;
extern int ACT_FLOOR_TURRET_FIRE;
int ACT_FLOOR_TURRET_DIE;
int ACT_FLOOR_TURRET_DIE_IDLE;
int ACT_FLOOR_TURRET_FIRE2;


const char *g_TalkNames[] = 
{
	"NPC_FloorTurret.TalkSearch",
	"NPC_FloorTurret.TalkAutosearch",
	"NPC_FloorTurret.TalkActive",
	"",	// Unused
	"NPC_FloorTurret.TalkDeploy",
	"NPC_FloorTurret.TalkRetire",
	"NPC_FloorTurret.TalkTipped",
	NULL							// Must have NULL at end of list in case more states are added to base turret!
};

const char *g_PortalTalkNames[ PORTAL_TURRET_STATE_TOTAL - TURRET_STATE_TOTAL ] = 
{
	"NPC_FloorTurret.TalkDisabled",
	"NPC_FloorTurret.TalkCollide",
	"NPC_FloorTurret.TalkPickup",
	"NPC_FloorTurret.TalkShotAt",
	"NPC_FloorTurret.TalkDissolved",
	"NPC_FloorTurret.TalkFlung",
	"NPC_FloorTurret.TalkBurned",
	"NPC_FloorTurret.TalkStartBurning"
};


bool IsPlayerNearTargetPortal( const CPortal_Base2D *pPortal )
{
	if ( sv_portal_turret_shoot_through_portals_proximity.GetFloat() < 0 )
		return true;

	for ( int i = 0; i < gpGlobals->maxClients; ++i )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex ( i+1 );
		if ( !pPlayer )
			continue;

		if ( pPlayer->GetAbsOrigin().DistToSqr( pPortal->GetAbsOrigin() ) < sv_portal_turret_shoot_through_portals_proximity.GetFloat() )
		{
			return true;
		}
	}
	return false;
}

const char* GetTurretTalkName( int iState )
{
	if ( iState < TURRET_STATE_TOTAL )
		return g_TalkNames[ iState ];
	
	return g_PortalTalkNames[ iState - TURRET_STATE_TOTAL ];
}

LINK_ENTITY_TO_CLASS( npc_portal_turret_floor, CNPC_Portal_FloorTurret );

//Datatable
BEGIN_DATADESC( CNPC_Portal_FloorTurret )

	DEFINE_FIELD( m_bOutOfAmmo, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bLaserOn, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsFiring, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_sLaserHaloSprite, FIELD_INTEGER ),
	DEFINE_FIELD( m_flDistToEnemy, FIELD_FLOAT ),
	DEFINE_FIELD( m_bSeeEnemyThroughPortal, FIELD_BOOLEAN ),

	DEFINE_FIELD( m_iNextShootingBarrel, FIELD_INTEGER ),
	DEFINE_FIELD( m_fSearchSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_iLastState, FIELD_INTEGER ),
	DEFINE_FIELD( m_fNextTalk, FIELD_FLOAT ),
	DEFINE_FIELD( m_bDelayTippedTalk, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsDead, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hPreviousHeldOwner, FIELD_EHANDLE ),

	DEFINE_KEYFIELD( m_nModelIndex, FIELD_INTEGER, "ModelIndex" ),

	DEFINE_KEYFIELD( m_bDamageForce, FIELD_BOOLEAN, "DamageForce" ),
	DEFINE_KEYFIELD( m_bGagged, FIELD_BOOLEAN, "Gagged" ),
	DEFINE_KEYFIELD( m_bUsedAsActor, FIELD_BOOLEAN, "UsedAsActor" ),
	DEFINE_KEYFIELD( m_bPickupEnabled, FIELD_BOOLEAN, "PickupEnabled" ),
	DEFINE_KEYFIELD( m_bDisableMotion, FIELD_BOOLEAN, "DisableMotion" ),
	DEFINE_KEYFIELD( m_flTurretRange, FIELD_FLOAT, "TurretRange" ),
	DEFINE_KEYFIELD( m_nCollisionType, FIELD_INTEGER, "CollisionType" ),
	DEFINE_KEYFIELD( m_bAllowShootThroughPortals, FIELD_BOOLEAN, "AllowShootThroughPortals" ),
	DEFINE_KEYFIELD( m_bUseSuperDamageScale, FIELD_BOOLEAN, "UseSuperDamageScale" ),

	DEFINE_KEYFIELD( m_bLoadAlternativeModels, FIELD_BOOLEAN, "LoadAlternativeModels" ),

	DEFINE_THINKFUNC( Retire ),
	DEFINE_THINKFUNC( Deploy ),
	DEFINE_THINKFUNC( ActiveThink ),
	DEFINE_THINKFUNC( SearchThink ),
	DEFINE_THINKFUNC( AutoSearchThink ),
	DEFINE_THINKFUNC( TippedThink ),
	DEFINE_THINKFUNC( HeldThink ),
	DEFINE_THINKFUNC( InactiveThink ),
	DEFINE_THINKFUNC( DieThink ),
	DEFINE_THINKFUNC( SuppressThink ),
	DEFINE_THINKFUNC( DisabledThink ),
	DEFINE_THINKFUNC( BurnThink ),
	DEFINE_THINKFUNC( BreakThink ),
	DEFINE_THINKFUNC( TractorBeamThink ),
	// Inputs
	DEFINE_INPUTFUNC( FIELD_STRING, "FireBullet", InputFireBullet ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableGagging", InputEnableGagging ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableGagging", InputDisableGagging ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnablePickup", InputEnablePickup ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisablePickup", InputDisablePickup ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SelfDestructImmediately", InputSelfDestructImmediately ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SetAsBouncePainted", InputSetAsBouncePainted ),

	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetModel", InputSetModel ),

	DEFINE_OUTPUT( m_OnPainted, "OnPainted" ),

END_DATADESC()

IMPLEMENT_SERVERCLASS_ST(CNPC_Portal_FloorTurret, DT_NPC_Portal_FloorTurret)

	SendPropBool( SENDINFO( m_bOutOfAmmo ) ),
	SendPropBool( SENDINFO( m_bLaserOn ) ),
	SendPropBool( SENDINFO( m_bIsFiring ) ),
	SendPropInt( SENDINFO( m_sLaserHaloSprite ) ),

END_SEND_TABLE()


CNPC_Portal_FloorTurret::CNPC_Portal_FloorTurret( void )
#ifdef PORTAL2
:  BaseClass( DAMAGED_TURRET )
#endif
{
	CNPC_FloorTurret::fMaxTipControllerVelocity = 100.0f * 100.0f;
	CNPC_FloorTurret::fMaxTipControllerAngularVelocity = 30.0f * 30.0f;

	m_bDamageForce = false;
	m_flPreviousVelocity = 0.0f;
	m_bPickupEnabled = true;
	m_bSeeEnemyThroughPortal = false;
	m_bDisableMotion = false;
	m_nModelIndex = PORTAL_TURRET_MODEL_INDEX_DEFAULT;
	m_nCurrentPaintedType = -1;
	m_bUseSuperDamageScale = false;
}

void CNPC_Portal_FloorTurret::Precache( void )
{
	if( m_bLoadAlternativeModels )
	{
		PrecacheModel( FLOOR_TURRET_BOX_MODEL );
		PrecacheModel( FLOOR_TURRET_BACKWARDS_MODEL );
		PrecacheModel( FLOOR_TURRET_SKELETON_MODEL );
	}
	
	int modelIndex = PrecacheModel( FLOOR_TURRET_PORTAL_MODEL );
	PrecacheGibsForModel( modelIndex );
	
	BaseClass::Precache();

	ADD_CUSTOM_ACTIVITY( CNPC_FloorTurret, ACT_FLOOR_TURRET_FIRE2 );
	ADD_CUSTOM_ACTIVITY( CNPC_FloorTurret, ACT_FLOOR_TURRET_DIE );
	ADD_CUSTOM_ACTIVITY( CNPC_FloorTurret, ACT_FLOOR_TURRET_DIE_IDLE );

	PrecacheParticleSystem( "turret_coop_explosion" );

	CRopeKeyframe::PrecacheShakeRopes();

	m_sLaserHaloSprite = PrecacheModel( "sprites/redlaserglow.vmt" );
	PrecacheModel("effects/redlaser1.vmt");
	PrecacheModel( FLOOR_TURRET_FIZZLE_FX_MODEL );

	for ( int iTalkScript = 0; iTalkScript < PORTAL_TURRET_STATE_TOTAL; ++iTalkScript )
	{
		if ( iTalkScript < TURRET_STATE_TOTAL )
		{
			if ( g_TalkNames[ iTalkScript ] )
				PrecacheScriptSound( g_TalkNames[ iTalkScript ] );
			else
				iTalkScript = TURRET_STATE_TOTAL - 1;	// We hit the last script item, so jump to the portal only states
		}
		else
		{
			PrecacheScriptSound( g_PortalTalkNames[ iTalkScript - TURRET_STATE_TOTAL ] );
		}
	}

	// Get our tracer type
	PrecacheEffect( GetTracerType() );

	// Our ropes will need this content. Precache here so we don't hit the disk if/when the ropes get created.
	PrecacheModel( "cable/cable.vmt" );
	PrecacheMaterial( "cable/rope_shadowdepth" );

	SetTurretType( m_nModelIndex );

	// If we changed to a new turret type we need to precache the gibs for it
	if ( GetModelIndex() != modelIndex )
	{
		PrecacheGibsForModel( GetModelIndex() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Spawn the entity
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::Spawn( void )
{ 
	BaseClass::Spawn();
	AddFlag( FL_NPC );

	// do this *after* base class spawn because we're overriding the bullet type.
	m_iAmmoType = GetAmmoDef()->Index( "PortalTurretBullet" );

	m_iBarrelAttachments[ 0 ] = LookupAttachment( "LFT_Gun1_Muzzle" );
	m_iBarrelAttachments[ 1 ] = LookupAttachment( "RT_Gun1_Muzzle" );
	m_iBarrelAttachments[ 2 ] = LookupAttachment( "LFT_Gun2_Muzzle" );
	m_iBarrelAttachments[ 3 ] = LookupAttachment( "RT_Gun2_Muzzle" );

	m_fSearchSpeed = RandomFloat( 1.0f, 1.4f );

	m_bNoAlarmSounds = true;
	m_bIsFiring = false;
	m_bOutOfAmmo = ( m_spawnflags & SF_FLOOR_TURRET_OUT_OF_AMMO ) != 0;
	m_iNextShootingBarrel = 0;

	if( m_flTurretRange == 0.f )
	{
		m_flTurretRange = PORTAL_FLOOR_TURRET_RANGE;
	}

#ifdef PORTAL2
	// FIXME: Temp!
	SetMaxHealth( 10 );
	SetHealth( 10 );
#endif // PORTAL2

	m_bIsDead = false;
	GetSenses()->AddSensingFlags( SENSING_FLAGS_DONT_LOOK | SENSING_FLAGS_DONT_LISTEN );

	if( !m_bAllowShootThroughPortals )
	{
		GetSenses()->AddSensingFlags( SENSING_FLAGS_IGNORE_PORTALS );
	}

	if( m_bDisableMotion )
	{
		IPhysicsObject *pPhysicsObject = VPhysicsGetObject();
		if ( pPhysicsObject != NULL )
		{
			pPhysicsObject->EnableMotion( false );
		}
	}

	if ( m_nCollisionType == 1 )
	{
		// Special case where we don't what the player to collided with turrets
		SetCollisionGroup( COLLISION_GROUP_DEBRIS_TRIGGER );
	}

	m_nSkin = m_iKeySkin;
	AddEffects( EF_MARKED_FOR_FAST_REFLECTION );

	// Never let crucial game components fade out!
	SetFadeDistance( -1.0f, 0.0f );
	SetGlobalFadeScale( 0.0f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::Activate( void )
{
	BaseClass::Activate();

	// Find all nearby physics objects and add them to the list of objects we will sense
	CBaseEntity *pObject = gEntList.FindEntityByClassname( NULL, "prop_physics" );
	while ( pObject )
	{
		// Tell the AI sensing list that we want to consider this
		g_AI_SensedObjectsManager.AddEntity( pObject );

		pObject = gEntList.FindEntityByClassname( pObject, "prop_physics" );
	}

	pObject = gEntList.FindEntityByClassname( NULL, "func_physbox" );
	while ( pObject )
	{
		// Tell the AI sensing list that we want to consider this
		g_AI_SensedObjectsManager.AddEntity( pObject );

		pObject = gEntList.FindEntityByClassname( pObject, "func_physbox" );
	}

	m_iLastState = TURRET_AUTO_SEARCHING;

	m_iBarrelAttachments[ 0 ] = LookupAttachment( "LFT_Gun1_Muzzle" );
	m_iBarrelAttachments[ 1 ] = LookupAttachment( "RT_Gun1_Muzzle" );
	m_iBarrelAttachments[ 2 ] = LookupAttachment( "LFT_Gun2_Muzzle" );
	m_iBarrelAttachments[ 3 ] = LookupAttachment( "RT_Gun2_Muzzle" );
}


void CNPC_Portal_FloorTurret::OnRestore( void )
{
	BaseClass::OnRestore();

	IPhysicsObject *pPhysics = VPhysicsGetObject();
	if ( pPhysics && pPhysics->IsAsleep() )
	{
		pPhysics->Wake();
	}
}


void CNPC_Portal_FloorTurret::UpdateOnRemove( void )
{
	if ( IsDissolving() )
		TryEmitSound( GetTurretTalkName( PORTAL_TURRET_DISSOLVED ) );

	LaserOff();
	RopesOff();
	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &info - 
//-----------------------------------------------------------------------------
int CNPC_Portal_FloorTurret::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( m_lifeState == LIFE_ALIVE && ( info.GetDamageType() & DMG_BULLET ) && !info.GetAttacker()->IsPlayer() )
	{
		if ( gpGlobals->curtime > m_fNextTalk )
		{
			TryEmitSound( GetTurretTalkName( PORTAL_TURRET_SHOTAT ) );
			m_fNextTalk = gpGlobals->curtime + 3.0f;
		}
	}

	return BaseClass::OnTakeDamage( info );
}

bool CNPC_Portal_FloorTurret::ShouldAttractAutoAim( CBaseEntity *pAimingEnt )
{
	return ( m_lifeState == LIFE_ALIVE );
}

float CNPC_Portal_FloorTurret::GetAutoAimRadius()
{
	return 64.0f;
}

Vector CNPC_Portal_FloorTurret::GetAutoAimCenter()
{
	// We want to shoot portals right under them
	return WorldSpaceCenter() + Vector( 0.0f, 0.0f, -18.0f );
}

void CNPC_Portal_FloorTurret::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( m_bPickupEnabled == false )
	{
		return;
	}

	BaseClass::Use( pActivator, pCaller, useType, value );
}
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::OnPhysGunPickup( CBasePlayer *pPhysGunUser, PhysGunPickup_t reason )
{
	if ( m_lifeState == LIFE_ALIVE && m_bEnabled )
	{
		m_bActive = true;
		SetThink( &CNPC_Portal_FloorTurret::HeldThink );
	}

	m_hPreviousHeldOwner = pPhysGunUser;

	BaseClass::OnPhysGunPickup( pPhysGunUser, reason );

	EnableTipController( false );

	// if we weren't allowed to shoot through portals allow that now - we don't want to be in a weird situation.
	if( !m_bAllowShootThroughPortals )
	{
		m_bAllowShootThroughPortals = true;
		GetSenses()->RemoveSensingFlags( SENSING_FLAGS_IGNORE_PORTALS );
	}
}

void CNPC_Portal_FloorTurret::NotifySystemEvent(CBaseEntity *pNotify, notify_system_event_t eventType, const notify_system_event_params_t &params )
{
	// On teleport, we record a pointer to the portal we are arriving at
	if ( eventType == NOTIFY_EVENT_TELEPORT )
	{
		RopesOff();
		RopesOn();
	}

	BaseClass::NotifySystemEvent( pNotify, eventType, params );
}

float CNPC_Portal_FloorTurret::GetFireConeZTolerance( void )
{
	return sv_portal_turret_fire_cone_z_tolerance.GetFloat();
}

//-----------------------------------------------------------------------------
// Purpose: Determine if we're very suddenly moving quickly
//-----------------------------------------------------------------------------
bool CNPC_Portal_FloorTurret::IsMovingSuddenly( void )
{
	if ( VPhysicsGetObject() == NULL )
		return false;

	if ( IsHeldByPhyscannon() )
		return false;

	Vector vVelocity;
	VPhysicsGetObject()->GetVelocity( &vVelocity, NULL );

	float flOldVelocity = m_flPreviousVelocity;
	float flCurrentVelocity = vVelocity.Length();

	m_flPreviousVelocity = flCurrentVelocity;

	if ( fabs( flCurrentVelocity - flOldVelocity ) > 200 )
		return true;

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Allows a generic think function before the others are called
// Input  : state - which state the turret is currently in
//-----------------------------------------------------------------------------
bool CNPC_Portal_FloorTurret::PreThink( turretState_e state )
{
#ifdef PORTAL2
	if ( IsOnFire() )
	{
		// Burn me!
		m_flBurnExplodeTime = gpGlobals->curtime + random->RandomFloat( sv_portal_turret_burn_time_min.GetFloat(), sv_portal_turret_burn_time_max.GetFloat() );

		// Randomly start out with a proclamation of burnination
		if ( random->RandomInt( 0, 3 ) == 0 )
		{
			TryEmitSound( GetTurretTalkName( PORTAL_TURRET_START_BURNING ) );
			m_fNextTalk = gpGlobals->curtime + 1.0f;
		}

		SetThink( &CNPC_Portal_FloorTurret::BurnThink );
		SetNextThink( gpGlobals->curtime + 0.1f );
		return false;
	}
#endif // PORTAL2

	// Working 2 enums into one integer
	int iNewState = state;

	m_bIsFiring = ( state == TURRET_ACTIVE ) ? ( true ) : ( false );

	// If the turret is dissolving go to a special state
	if ( IsDissolving() )
		iNewState = PORTAL_TURRET_DISSOLVED;

	// Emit a sound if the turret is moving suddenly
	if ( IsMovingSuddenly() )
	{
		const char *pchScriptName = GetTurretTalkName( PORTAL_TURRET_FLUNG );
		TryEmitSound( pchScriptName );
		m_fNextTalk = gpGlobals->curtime + 1.0f;
	}

	// Need to play these sounds immediately
	if ( m_iLastState != iNewState && ( ( iNewState == TURRET_TIPPED && !m_bDelayTippedTalk ) || 
										iNewState == TURRET_RETIRING || 
										iNewState == PORTAL_TURRET_DISSOLVED || 
										iNewState == PORTAL_TURRET_PICKUP ||
										iNewState == PORTAL_TURRET_FLUNG ) )
	{
		m_fNextTalk = gpGlobals->curtime -1.0f;
	}

	// If we've changed states or are in a state with a repeating message
	if ( gpGlobals->curtime > m_fNextTalk && m_iLastState != iNewState )
	{
		m_iLastState = (turretState_e)iNewState;

		const char *pchScriptName = GetTurretTalkName( m_iLastState );

		switch ( iNewState )
		{
			case TURRET_SEARCHING:
				TryEmitSound( pchScriptName );
				m_fNextTalk = gpGlobals->curtime + 1.75f;
				break;

			case TURRET_AUTO_SEARCHING:
				TryEmitSound( pchScriptName );
				m_fNextTalk = gpGlobals->curtime + 1.75f;
				break;

			/*case TURRET_ACTIVE:
				TryEmitSound( pchScriptName );
				m_fNextTalk = gpGlobals->curtime + 2.5f;
				break;*/

			// Suppress is too fleeting for a message
			/*case TURRET_SUPPRESSING:
				TryEmitSound( pchScriptName );
				m_fNextTalk = gpGlobals->curtime + 1.5f;
				break;*/

			case TURRET_DEPLOYING:
				TryEmitSound( pchScriptName );
				m_fNextTalk = gpGlobals->curtime + 1.75f;
				break;

			case TURRET_RETIRING:
				TryEmitSound( pchScriptName );
				m_fNextTalk = gpGlobals->curtime + 3.5f;
				break;

			case TURRET_TIPPED:
				TryEmitSound( pchScriptName );
				m_fNextTalk = gpGlobals->curtime + 1.15f;
				break;

			case PORTAL_TURRET_PICKUP:
				TryEmitSound( GetTurretTalkName( PORTAL_TURRET_PICKUP ) );
				m_fNextTalk = gpGlobals->curtime + 2.25f;
				break;

			case PORTAL_TURRET_DISSOLVED:
				TryEmitSound( pchScriptName );
				m_fNextTalk = gpGlobals->curtime + 10.0f;	// Never going to talk again
				break;
		}
	}

	if ( !m_bUsedAsActor && iNewState != TURRET_TIPPED && iNewState < TURRET_STATE_TOTAL )	// New states are not supported by old turret code
		return BaseClass::PreThink( (turretState_e)iNewState );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Fire!
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::TryEmitSound( const char *soundname )
{
	if( !m_bGagged )
	{
		EmitSound( soundname );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Fire!
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::Shoot( const Vector &vecSrc, const Vector &vecDirToEnemy, bool bStrict )
{
	FireBulletsInfo_t info;

	//if ( !bStrict && GetEnemy() == UTIL_PlayerByIndex( 1 ) )
	CBaseEntity *pEnemy = GetEnemy();
	if( !bStrict && (pEnemy && pEnemy->IsPlayer()) )
	{
		Vector vecDir = GetActualShootTrajectory( vecSrc );

		info.m_vecSrc = vecSrc;
		info.m_vecDirShooting = vecDir;
		info.m_iTracerFreq = 1;
		info.m_iShots = 1;
		info.m_pAttacker = this;
		info.m_vecSpread = GetAttackSpread( NULL, GetEnemy() );
		info.m_flDistance = MAX_COORD_RANGE;
		info.m_iAmmoType = m_iAmmoType;
	}
	else
	{
		// Just shoot where you're facing!
		Vector vecMuzzle, vecMuzzleDir;

		GetAttachment( m_iMuzzleAttachment, vecMuzzle, &vecMuzzleDir );

		info.m_vecSrc = vecSrc;
		info.m_vecDirShooting = vecMuzzleDir;
		info.m_iTracerFreq = 1;
		info.m_iShots = 1;
		info.m_pAttacker = this;
		info.m_vecSpread = GetAttackSpread( NULL, GetEnemy() );
		info.m_flDistance = MAX_COORD_RANGE;
		info.m_iAmmoType = m_iAmmoType;
	}

	if( m_nModelIndex == PORTAL_TURRET_MODEL_INDEX_BACKWARDS )
	{
		info.m_vecDirShooting *= -1.f;
		m_iNextShootingBarrel = 0;
	}

	CEG_GCV_PRE();
	static const float CEG_TURRET_FLOOR_BULLET_FORCE_MULTIPLIER = CEG_GET_CONSTANT_VALUE( TurretFloorBulletForceMultiplier );
	CEG_GCV_POST();
	info.m_flDamageForceScale = ( ( !m_bDamageForce ) ? ( 0.0f ) : ( CEG_TURRET_FLOOR_BULLET_FORCE_MULTIPLIER ) );

	QAngle angBarrelDir;

	// Shoot out of the left barrel if there's nothing solid between the turret's center and the muzzle
	trace_t tr;
	GetAttachment( m_iBarrelAttachments[ m_iNextShootingBarrel ], info.m_vecSrc, angBarrelDir );
	Vector vecCenter = GetAbsOrigin();
	UTIL_TraceLine( vecCenter, info.m_vecSrc, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );
	if ( !tr.m_pEnt || !tr.m_pEnt->IsWorld() )
	{
		FireBullets( info );
	}

	// cycle through all of our barrels
	m_iNextShootingBarrel = (m_iNextShootingBarrel + 1) % 4;

	EmitSound( "NPC_FloorTurret.ShotSounds" );
	DoMuzzleFlash();

	// If a turret is partially tipped the recoil with each shot so that it can knock itself over
	Vector	up;
	GetVectors( NULL, NULL, &up );

	if ( up.z < 0.9f )
	{
		if( m_pMotionController != NULL )
		{
			m_pMotionController->Suspend( 2.0f );
		}

		IPhysicsObject *pTurretPhys = VPhysicsGetObject();
		Vector vVelocityImpulse = info.m_vecDirShooting * -30.0f;
		pTurretPhys->AddVelocity( &vVelocityImpulse, &vVelocityImpulse );
	}

	if ( m_iLastState == TURRET_ACTIVE && gpGlobals->curtime > m_fNextTalk )
	{
		TryEmitSound( GetTurretTalkName( m_iLastState ) );
		m_fNextTalk = gpGlobals->curtime + 2.5f;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Sets the state of the glowing eye attached to the turret
// Input  : state - state the eye should be in
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::SetEyeState( eyeState_t state )
{
	// Must have a valid eye to affect
	if ( !m_hEyeGlow )
	{
		// Create our eye sprite
		m_hEyeGlow = CSprite::SpriteCreate( FLOOR_TURRET_GLOW_SPRITE, GetLocalOrigin(), false );
		if ( !m_hEyeGlow )
			return;

		m_hEyeGlow->SetTransparency( kRenderWorldGlow, 255, 0, 0, 128, kRenderFxNoDissipation );
		m_hEyeGlow->SetAttachment( this, m_iEyeAttachment );
	}


#if 0
	//NOTE: New turret model (turret/turret.mdl) has no 'off' skin for eye... disabling this
	bool bNewState = ( m_iEyeState != state );
#endif

	m_iEyeState = state;

	//Set the state
	switch( state )
	{
	default:
	case TURRET_EYE_SEE_TARGET: //Fade in and scale up
		m_hEyeGlow->SetColor( 255, 0, 0 );
		m_hEyeGlow->SetBrightness( 255, 0.1f );
		m_hEyeGlow->SetScale( 0.4f, 0.1f );
		break;

	case TURRET_EYE_SEEKING_TARGET: //Ping-pongs

		//Toggle our state
		m_bBlinkState = !m_bBlinkState;
		m_hEyeGlow->SetColor( 255, 0, 0 );

		if ( m_bBlinkState )
		{
			//Fade up and scale up
			m_hEyeGlow->SetScale( 0.3f, 0.1f );
			m_hEyeGlow->SetBrightness( 224, 0.1f );
		}
		else
		{
			//Fade down and scale down
			m_hEyeGlow->SetScale( 0.2f, 0.1f );
			m_hEyeGlow->SetBrightness( 192, 0.1f );
		}

		break;

	case TURRET_EYE_DORMANT: //Fade out and scale down
		m_hEyeGlow->SetColor( 255, 0, 0 );
		m_hEyeGlow->SetScale( 0.2f, 0.5f );
		m_hEyeGlow->SetBrightness( 192, 0.5f );
		break;

	case TURRET_EYE_DEAD: //Fade out
		m_hEyeGlow->SetColor( 255, 0, 0 );
		m_hEyeGlow->SetScale( 0.1f, 0.25f );
		m_hEyeGlow->SetBrightness( 0, 0.25f );

#if 0
		//NOTE: New turret model (turret/turret.mdl) has no 'off' skin for eye... disabling this
		if ( bNewState )
			m_nSkin = 1;
#endif
		break;

	case TURRET_EYE_DISABLED:
		m_hEyeGlow->SetColor( 255, 0, 0 );
		m_hEyeGlow->SetScale( 0.1f, 1.0f );
		m_hEyeGlow->SetBrightness( 0, 1.0f );
		break;
	}
}

inline bool CNPC_Portal_FloorTurret::OnSide( void )
{
	if ( GetWaterLevel() > 0 )
		return true;

	Vector	up;
	GetVectors( NULL, NULL, &up );

	return ( DotProduct( up, Vector(0,0,1) ) < 0.5f );
}

void CNPC_Portal_FloorTurret::EnableTipController( bool bEnabled )
{
	if( m_pMotionController != NULL )
	{
		m_pMotionController->Enable( bEnabled );
	}
}

float CNPC_Portal_FloorTurret::GetAttackDamageScale( CBaseEntity *pVictim )
{
	CBaseCombatCharacter *pBCC = pVictim->MyCombatCharacterPointer();
	CEG_GCV_PRE();
	static const float CEG_TURRET_FLOOR_DAMAGE_MULTIPLIER = CEG_GET_CONSTANT_VALUE( TurretFloorDamageMultiplier );
	CEG_GCV_POST();

	if ( pBCC )
	{
		if ( pBCC->Classify() == CLASS_PLAYER )
		{
			// Does normal damage when thrashing
			if ( OnSide() || m_bSeeEnemyThroughPortal )
				return 1.0f;

			if ( m_bUseSuperDamageScale )
				return CEG_TURRET_FLOOR_DAMAGE_MULTIPLIER * TURRET_FLOOR_SUPER_DAMAGE_MULTIPLIER;

			// This is doubled since the turret shoots half as many bullets
			return CEG_TURRET_FLOOR_DAMAGE_MULTIPLIER;
		}
	}

	return BaseClass::GetAttackDamageScale( pVictim );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
Vector CNPC_Portal_FloorTurret::GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget ) 
{
	WeaponProficiency_t weaponProficiency = WEAPON_PROFICIENCY_AVERAGE;

	// Switch our weapon proficiency based upon our target
	if ( pTarget )
	{
		if ( pTarget->Classify() == CLASS_PLAYER || pTarget->Classify() == CLASS_ANTLION || pTarget->Classify() == CLASS_ZOMBIE )
		{
			// Make me much more accurate
			weaponProficiency = WEAPON_PROFICIENCY_PERFECT;
		}
		else if ( pTarget->Classify() == CLASS_COMBINE )
		{
			// Make me more accurate
			weaponProficiency = WEAPON_PROFICIENCY_VERY_GOOD;
		}
	}

	return VECTOR_CONE_4DEGREES * ((CBaseHLCombatWeapon::GetDefaultProficiencyValues())[ weaponProficiency ].spreadscale);
}

void CNPC_Portal_FloorTurret::Retire( void )
{
	LaserOn();

	BaseClass::Retire();
}

void CNPC_Portal_FloorTurret::Deploy( void )
{
	LaserOn();
	RopesOn();

	BaseClass::Deploy();
}


bool CNPC_Portal_FloorTurret::IsEnemyBehindGlass( CPortal_Base2D *pPortal, CBaseEntity *pEnemy, const Vector &vecMuzzle, const Vector &vecDirToEnemy, float flDistToEnemy )
{
	Ray_t ray_to_enemy;
	ray_to_enemy.Init( vecMuzzle, vecMuzzle + vecDirToEnemy*m_flDistToEnemy );
	CTraceFilterSimple filter( this, COLLISION_GROUP_NONE );
	trace_t tr;

	bool bHitPortal = UTIL_Portal_TraceRay_Bullets( pPortal, ray_to_enemy, CONTENTS_WINDOW, &filter, &tr, false );

	if( g_debug_turret.GetBool() )
	{
		NDebugOverlay::Line( tr.startpos, tr.endpos, 255, 0, 0, true, 1.0f );
		if( bHitPortal )
		{
			NDebugOverlay::Line( vecMuzzle, vecMuzzle + vecDirToEnemy * pPortal->GetAbsOrigin().DistTo( vecMuzzle ), 0, 0, 255, true, 1.0f );
		}
		NDebugOverlay::Sphere( tr.endpos, 4.0f, 0, 255, 0, true, 1.0f );
	}

	// Any solid windows between us and our enemy will cause us to look but not shoot
	if ( tr.DidHit() && tr.m_pEnt && tr.m_pEnt != pEnemy && tr.contents & CONTENTS_WINDOW )
	{
		return true;
	}

	return false;
}


void CNPC_Portal_FloorTurret::ActiveThink( void )
{
	LaserOn();

	//Allow descended classes a chance to do something before the think function
	if ( PreThink( TURRET_ACTIVE ) )
		return;

	// Turrets pick best target based on distance and don't care if they're hitting their current target or not.
	// This is a brute force trace to see if the current enemy is blocked by something, and if it is then mark it as unreachable
	if ( g_pGameRules->IsMultiplayer() && GetEnemy() && GetEnemies() && GetEnemies()->NumEnemies() > 1 )
	{
		trace_t tr;
		UTIL_TraceLine( EyePosition(), m_vecEnemyLKP, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );
		if ( tr.DidHit() && tr.m_pEnt != GetEnemy() )
		{
			RememberUnreachable( GetEnemy(), 4.0f );
		}
	}

	HackFindEnemy();

	//Update our think time
	SetNextThink( gpGlobals->curtime + 0.1f );

	CBaseEntity *pEnemy = GetEnemy();

	//If we've become inactive, go back to searching
	if ( ( m_bActive == false ) || ( pEnemy == NULL ) )
	{
		SetEnemy( NULL );
		m_flLastSight = gpGlobals->curtime + FLOOR_TURRET_MAX_WAIT;
		SetThink( &CNPC_FloorTurret::SearchThink );
		m_vecGoalAngles = GetAbsAngles();
		return;
	}


	//Get our shot positions
	Vector vecMid = EyePosition();
	Vector vecMidEnemy = pEnemy->BodyTarget( vecMid );

	// Store off our last seen location so we can suppress it later
	m_vecEnemyLKP = vecMidEnemy;

	//Look for our current enemy
	bool bEnemyInFOV = FInViewCone( pEnemy );
	bool bEnemyVisible = FVisible( pEnemy ) && pEnemy->IsAlive();
	m_bSeeEnemyThroughPortal = false;

	//Calculate dir and dist to enemy
	Vector	vecDirToEnemy = vecMidEnemy - vecMid;	
	m_flDistToEnemy = VectorNormalize( vecDirToEnemy );

	// If the enemy isn't in the normal fov, check the fov through portals
	CPortal_Base2D *pPortal = NULL;
	if ( m_bAllowShootThroughPortals && pEnemy->IsAlive() )
	{
		pPortal = FInViewConeThroughPortal( pEnemy );

		if ( pPortal && FVisibleThroughPortal( pPortal, pEnemy ) )
		{
			// Translate our target across the portal
			Vector vecMidEnemyTransformed;
			UTIL_Portal_PointTransform( pPortal->m_hLinkedPortal->MatrixThisToLinked(), vecMidEnemy, vecMidEnemyTransformed );

			//Calculate dir and dist to enemy
			Vector	vecDirToEnemyTransformed = vecMidEnemyTransformed - vecMid;	
			float	flDistToEnemyTransformed = VectorNormalize( vecDirToEnemyTransformed );

			// If it's not visible through normal means or the enemy is closer through the portal, use the translated info
			if ( !bEnemyInFOV || !bEnemyVisible || flDistToEnemyTransformed < m_flDistToEnemy )
			{
				bEnemyInFOV = true;
				bEnemyVisible = true;
				vecMidEnemy = vecMidEnemyTransformed;
				vecDirToEnemy = vecDirToEnemyTransformed;
				m_flDistToEnemy = flDistToEnemyTransformed;
				m_bSeeEnemyThroughPortal = true;
			}
			else
			{
				pPortal = NULL;
			}
		}
		else
		{
			pPortal = NULL;
		}
	}

	//Draw debug info
	if ( g_debug_turret.GetBool() )
	{
		NDebugOverlay::Cross3D( vecMid, -Vector(2,2,2), Vector(2,2,2), 0, 255, 0, false, 0.05 );
		NDebugOverlay::Cross3D( GetEnemy()->WorldSpaceCenter(), -Vector(2,2,2), Vector(2,2,2), 0, 255, 0, false, 0.05 );
		NDebugOverlay::Line( vecMid, GetEnemy()->WorldSpaceCenter(), 0, 255, 0, false, 0.05 );

		NDebugOverlay::Cross3D( vecMid, -Vector(2,2,2), Vector(2,2,2), 0, 255, 0, false, 0.05 );
		NDebugOverlay::Cross3D( vecMidEnemy, -Vector(2,2,2), Vector(2,2,2), 0, 255, 0, false, 0.05 );
		NDebugOverlay::Line( vecMid, vecMidEnemy, 0, 255, 0, false, 0.05f );
	}

	//See if they're past our FOV of attack
	if ( bEnemyInFOV == false )
	{
		// Should we look for a new target?
		ClearEnemyMemory();
		SetEnemy( NULL );

		if ( m_spawnflags & SF_FLOOR_TURRET_FASTRETIRE )
		{
			// Retire quickly in this case. (The case where we saw the player, but he hid again).
			m_flLastSight = gpGlobals->curtime + FLOOR_TURRET_SHORT_WAIT;
		}
		else
		{
			m_flLastSight = gpGlobals->curtime + FLOOR_TURRET_MAX_WAIT;
		}

		SetThink( &CNPC_FloorTurret::SearchThink );
		m_vecGoalAngles = GetAbsAngles();

		SpinDown();

		return;
	}

	//Current enemy is not visible
	if ( ( bEnemyVisible == false ) || ( m_flDistToEnemy > m_flTurretRange ))
	{
		m_flLastSight = gpGlobals->curtime + 2.0f;

		ClearEnemyMemory();
		SetEnemy( NULL );
		SetThink( &CNPC_FloorTurret::SuppressThink );

		return;
	}

	if ( g_debug_turret.GetBool() )
	{
		Vector vecMuzzle, vecMuzzleDir;

		UpdateMuzzleMatrix();
		MatrixGetColumn( m_muzzleToWorld, 0, vecMuzzleDir );
		MatrixGetColumn( m_muzzleToWorld, 3, vecMuzzle );

		// Visualize vertical firing ranges
		for ( int i = 0; i < 4; i++ )
		{
			QAngle angMaxDownPitch = GetAbsAngles();

			switch( i )
			{
			case 0:	angMaxDownPitch.x -= 15; break;
			case 1:	angMaxDownPitch.x += 15; break;
			case 2:	angMaxDownPitch.x -= 25; break;
			case 3:	angMaxDownPitch.x += 25; break;
			default:
				break;
			}

			Vector vecMaxDownPitch;
			AngleVectors( angMaxDownPitch, &vecMaxDownPitch );
			NDebugOverlay::Line( vecMuzzle, vecMuzzle + (vecMaxDownPitch*256), 255, 255, 255, false, 0.1 );
		}
	}

	if ( m_flShotTime < gpGlobals->curtime )
	{
		Vector vecMuzzle, vecMuzzleDir;

		UpdateMuzzleMatrix();
		MatrixGetColumn( m_muzzleToWorld, 0, vecMuzzleDir );
		MatrixGetColumn( m_muzzleToWorld, 3, vecMuzzle );

		Vector2D vecDirToEnemy2D = vecDirToEnemy.AsVector2D();
		Vector2D vecMuzzleDir2D = vecMuzzleDir.AsVector2D();

		bool bCanShoot = true;
		float minCos3d = DOT_10DEGREE; // 10 degrees slop

		if ( m_flDistToEnemy < 60.0 )
		{
			vecDirToEnemy2D.NormalizeInPlace();
			vecMuzzleDir2D.NormalizeInPlace();

			bCanShoot = ( vecDirToEnemy2D.Dot(vecMuzzleDir2D) >= DOT_10DEGREE );
			minCos3d = 0.7071; // 45 degrees
		}

		//BUG 31290: If we're aiming through glass, just look but don't shoot to avoid noise and decal clutter
		GetAttachment( m_iMuzzleAttachment, vecMuzzle, &vecMuzzleDir );
		if( IsEnemyBehindGlass( pPortal, pEnemy, vecMuzzle, vecDirToEnemy, m_flDistToEnemy ) )
		{
			bCanShoot = false;
		}

		//Fire the gun
		if ( bCanShoot ) // 10 degree slop XY
		{
			float dot3d = DotProduct( vecDirToEnemy, vecMuzzleDir );

			if( m_bOutOfAmmo )
			{
				DryFire();
			}
			else
			{
				if ( dot3d >= minCos3d ) 
				{
					SetActivity( (Activity) ACT_FLOOR_TURRET_OPEN_IDLE );
					SetActivity( (Activity)( ( m_iNextShootingBarrel >= 2 ) ? ( ACT_FLOOR_TURRET_FIRE2 ) : ( ACT_FLOOR_TURRET_FIRE ) ) );

					//Fire the weapon
#if !DISABLE_SHOT
					Shoot( vecMuzzle, vecMuzzleDir, (dot3d < DOT_10DEGREE) );
#endif
				}
			}
		} 
	}
	else
	{
		SetActivity( (Activity) ACT_FLOOR_TURRET_OPEN_IDLE );
	}

	//If we can see our enemy, face it
	if ( bEnemyVisible )
	{
		//We want to look at the enemy's eyes so we don't jitter
		Vector vEnemyWorldSpaceCenter = pEnemy->WorldSpaceCenter();
		if ( pPortal && pPortal->IsActivedAndLinked() )
		{
			// Translate our target across the portal
			UTIL_Portal_PointTransform( pPortal->m_hLinkedPortal->MatrixThisToLinked(), vEnemyWorldSpaceCenter, vEnemyWorldSpaceCenter );
		}

		Vector	vecDirToEnemyEyes = vEnemyWorldSpaceCenter - vecMid;
		VectorNormalize( vecDirToEnemyEyes );

		QAngle vecAnglesToEnemy;
		VectorAngles( vecDirToEnemyEyes, vecAnglesToEnemy );

		m_vecGoalAngles.y = vecAnglesToEnemy.y;
		m_vecGoalAngles.x = vecAnglesToEnemy.x;
	}

	//Turn to face
	UpdateFacing();
}


//-----------------------------------------------------------------------------
// Purpose: Target doesn't exist or has eluded us, so search for one
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::SearchThink( void )
{
	//Allow descended classes a chance to do something before the think function
	if ( PreThink( TURRET_SEARCHING ) )
		return;

	SetNextThink( gpGlobals->curtime + 0.1f );

	SetActivity( (Activity) ACT_FLOOR_TURRET_OPEN_IDLE );

	//If our enemy has died, pick a new enemy
	if ( ( GetEnemy() != NULL ) && ( GetEnemy()->IsAlive() == false ) )
	{
		SetEnemy( NULL );
	}

	//Acquire the target
	if ( GetEnemy() == NULL )
	{
		HackFindEnemy();
	}

	LaserOn();

	CBaseEntity *pEnemy = GetEnemy();

	//If we've found a target, spin up the barrel and start to attack
	if ( pEnemy != NULL )
	{
		//Get our shot positions
		Vector vecMid = EyePosition();
		Vector vecMidEnemy = pEnemy->BodyTarget( vecMid );

		//Look for our current enemy
		bool bEnemyInFOV = FInViewCone( pEnemy );
		bool bEnemyVisible = FVisible( pEnemy );

		//Calculate dir and dist to enemy
		Vector	vecDirToEnemy = vecMidEnemy - vecMid;	
		m_flDistToEnemy = VectorNormalize( vecDirToEnemy );

		if ( m_bAllowShootThroughPortals )
		{
			// If the enemy isn't in the normal fov, check the fov through portals
			CPortal_Base2D *pPortal = NULL;
			pPortal = FInViewConeThroughPortal( pEnemy );

			if ( pPortal && FVisibleThroughPortal( pPortal, pEnemy ) )
			{
				// Translate our target across the portal
				Vector vecMidEnemyTransformed;
				UTIL_Portal_PointTransform( pPortal->m_hLinkedPortal->MatrixThisToLinked(), vecMidEnemy, vecMidEnemyTransformed );

				//Calculate dir and dist to enemy
				Vector	vecDirToEnemyTransformed = vecMidEnemyTransformed - vecMid;	
				float	flDistToEnemyTransformed = VectorNormalize( vecDirToEnemyTransformed );

				// If it's not visible through normal means or the enemy is closer through the portal, use the translated info
				if ( !bEnemyInFOV || !bEnemyVisible || flDistToEnemyTransformed < m_flDistToEnemy )
				{
					bEnemyInFOV = true;
					bEnemyVisible = true;
					vecMidEnemy = vecMidEnemyTransformed;
					vecDirToEnemy = vecDirToEnemyTransformed;
					m_flDistToEnemy = flDistToEnemyTransformed;
				}
			}
		}

		// Give enemies that are farther away a longer grace period
		float fDistanceRatio = m_flDistToEnemy / m_flTurretRange;
		m_flShotTime = gpGlobals->curtime + fDistanceRatio * fDistanceRatio * PORTAL_FLOOR_TURRET_MAX_SHOT_DELAY;

		m_flLastSight = 0;
		SetThink( &CNPC_FloorTurret::ActiveThink );
		SetEyeState( TURRET_EYE_SEE_TARGET );

		SpinUp();

		if ( gpGlobals->curtime > m_flNextActivateSoundTime )
		{
			TryEmitSound( "NPC_FloorTurret.Activate" );
			m_flNextActivateSoundTime = gpGlobals->curtime + 3.0;
		}
		return;
	}

	//Are we out of time and need to retract?
	if ( gpGlobals->curtime > m_flLastSight )
	{
		//Before we retrace, make sure that we are spun down.
		m_flLastSight = 0;
		SetThink( &CNPC_FloorTurret::Retire );
		return;
	}

	//Display that we're scanning
	m_vecGoalAngles.x = GetAbsAngles().x + ( sin( ( m_flLastSight + gpGlobals->curtime * m_fSearchSpeed ) * 1.5f ) * 20.0f );
	m_vecGoalAngles.y = GetAbsAngles().y + ( sin( ( m_flLastSight + gpGlobals->curtime * m_fSearchSpeed ) * 2.5f ) * 20.0f );

	//Turn and ping
	UpdateFacing();
	Ping();
}

void CNPC_Portal_FloorTurret::AutoSearchThink( void )
{
	LaserOn();
	RopesOff();

	BaseClass::AutoSearchThink();
}

//-----------------------------------------------------------------------------
// Purpose: The turret has been tipped over and will thrash for awhile
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::TippedThink( void )
{
	PreThink( TURRET_TIPPED );

	SetNextThink( gpGlobals->curtime + 0.05f );
	SetEnemy( NULL );

	StudioFrameAdvance();
	// If we're not on side anymore, stop thrashing
	if ( !OnSide() && VPhysicsGetObject()->GetContactPoint( NULL, NULL ) )
	{
		ReturnToLife();
		return;
	}

	LaserOn();
	RopesOn();

	//See if we should continue to thrash
	if ( gpGlobals->curtime < m_flThrashTime && !IsDissolving() )
	{
		if ( m_flShotTime < gpGlobals->curtime )
		{
			if( m_bOutOfAmmo )
			{
				SetActivity( (Activity) ACT_FLOOR_TURRET_OPEN_IDLE );
				DryFire();
			}
			else
			{
				if( sv_portal_turret_shoot_at_death.GetBool() )
				{
					Vector vecMuzzle, vecMuzzleDir;
					GetAttachment( m_iMuzzleAttachment, vecMuzzle, &vecMuzzleDir );

					SetActivity( (Activity) ACT_FLOOR_TURRET_OPEN_IDLE );
					SetActivity( (Activity)( ( m_iNextShootingBarrel >= 2 ) ? ( ACT_FLOOR_TURRET_FIRE2 ) : ( ACT_FLOOR_TURRET_FIRE ) ) );

#if !DISABLE_SHOT
					Shoot( vecMuzzle, vecMuzzleDir );
#endif
				}
			}

			m_flShotTime = gpGlobals->curtime + 0.05f;
		}

		m_vecGoalAngles.x = GetAbsAngles().x + random->RandomFloat( -60, 60 );
		m_vecGoalAngles.y = GetAbsAngles().y + random->RandomFloat( -60, 60 );

		UpdateFacing();
	}
	else
	{
		//Face forward
		m_vecGoalAngles = GetAbsAngles();

		//Set ourselves to close
		if ( GetActivity() != ACT_FLOOR_TURRET_CLOSE )
		{
			SetActivity( (Activity) ACT_FLOOR_TURRET_OPEN_IDLE );

			//If we're done moving to our desired facing, close up
			if ( UpdateFacing() == false )
			{
				//Make any last death noises and anims
				TryEmitSound( "NPC_FloorTurret.Die" );
				TryEmitSound( GetTurretTalkName( PORTAL_TURRET_DISABLED ) );
				SpinDown();

				SetActivity( (Activity) ACT_FLOOR_TURRET_CLOSE );
				TryEmitSound( "NPC_FloorTurret.Retract" );

				CTakeDamageInfo	info;
				info.SetDamage( 1 );
				info.SetDamageType( DMG_CRUSH );
				Event_Killed( info );
			}
		}
		else if ( IsActivityFinished() )
		{	
			m_bActive		= false;
			m_flLastSight	= 0;

			SetActivity( (Activity) ACT_FLOOR_TURRET_DIE );

			// Don't need to store last NPC anymore, because I've been knocked over
			if ( m_hLastNPCToKickMe )
			{
				m_hLastNPCToKickMe = NULL;
				m_flKnockOverFailedTime = 0;
			}

			//Try to look straight
			if ( UpdateFacing() == false )
			{
				ResetSequenceInfo();

				m_OnTipped.FireOutput( this, this );
				SetEyeState( TURRET_EYE_DEAD );
				//SetCollisionGroup( COLLISION_GROUP_DEBRIS_TRIGGER );

				// Turn off our eye.
				SetThink( &CNPC_Portal_FloorTurret::DieThink );
				SetNextThink( gpGlobals->curtime + 0.1f );
				RopesOff();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: The turret has shut and his eye is in the process of going out
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::DieThink( void )
{
	LaserOff();
	StudioFrameAdvance();
	SetNextThink( gpGlobals->curtime + 0.1f );

	m_bIsDead = true;

	if ( GetActivity() != ACT_FLOOR_TURRET_DIE )
	{
		SetActivity( (Activity) ACT_FLOOR_TURRET_DIE );
	}
	else if ( IsActivityFinished() )
	{
		SetActivity( (Activity) ACT_FLOOR_TURRET_DIE_IDLE);

		SetThink( &CNPC_Portal_FloorTurret::InactiveThink );
		SetNextThink( gpGlobals->curtime + 1.0f );
	}
}

//-----------------------------------------------------------------------------
// Purpose: The turret is being carried and will thrash for awhile
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::HeldThink( void )
{
	PreThink( (turretState_e)PORTAL_TURRET_PICKUP );

	SetNextThink( gpGlobals->curtime + 0.05f );
	SetEnemy( NULL );

	StudioFrameAdvance();

	IPhysicsObject *pTurretPhys = VPhysicsGetObject();

	// If we're not held anymore, stop thrashing
	if ( !(pTurretPhys->GetGameFlags() & FVPHYSICS_PLAYER_HELD) )
	{
		m_fNextTalk = gpGlobals->curtime + 1.25f;

		if ( m_lifeState == LIFE_ALIVE )
			SetThink( &CNPC_FloorTurret::ActiveThink );
		else
			SetThink( &CNPC_FloorTurret::InactiveThink );
	}

	LaserOn();
	RopesOn();

	//See if we should continue to thrash
	if ( !IsDissolving() && !m_bSelfDestructing )
	{
		if ( m_flShotTime < gpGlobals->curtime )
		{
			SetActivity( (Activity) ACT_FLOOR_TURRET_OPEN_IDLE );

			DryFire();

			m_flShotTime = gpGlobals->curtime + RandomFloat( 0.25f, 0.75f );

			m_vecGoalAngles.x = GetAbsAngles().x + RandomFloat( -15, 15 );
			m_vecGoalAngles.y = GetAbsAngles().y + RandomFloat( -40, 40 );
		}

		UpdateFacing();
	}
}

void CNPC_Portal_FloorTurret::MakeSolid( void )
{
	if ( false == player_held_object_collide_with_player.GetBool() )
	{
		IPhysicsObject *pTurretPhys = VPhysicsGetObject();

		if ( (pTurretPhys->GetGameFlags() & FVPHYSICS_PLAYER_HELD) )
		{
			SetCollisionGroup( COLLISION_GROUP_PLAYER_HELD );
		}
		else
		{
			SetCollisionGroup( COLLISION_GROUP_NONE );
		}
	}
	else
	{
		SetCollisionGroup( COLLISION_GROUP_NONE );
	}
}

void CNPC_Portal_FloorTurret::InactiveThink( void )
{
	LaserOff();
	RopesOff();

	// Update our PVS state
	CheckPVSCondition();

	SetNextThink( gpGlobals->curtime + 0.1f );

	// Wake up if we're not on our side
	if ( !OnSide() && VPhysicsGetObject()->GetContactPoint( NULL, NULL ) && m_bEnabled )
	{
		// Never return to life!
		MakeSolid();
		//ReturnToLife();
	}
#ifdef PORTAL2
	// Wake up if burning
	else if( IsOnFire() )
	{
		MakeSolid();
		ReturnToLife();
		LaserOn();
		//RopesOn();
		PreThink( static_cast< turretState_e >( PORTAL_TURRET_BURNED ) );
	}
#endif
	else
	{
		IPhysicsObject *pTurretPhys = VPhysicsGetObject();

		// If held, we either want to be NONE or PLAYER_HELD
		if ( (pTurretPhys->GetGameFlags() & FVPHYSICS_PLAYER_HELD) )
		{
			if ( false == player_held_object_collide_with_player.GetBool() )
			{
				SetCollisionGroup( COLLISION_GROUP_PLAYER_HELD );
			}
			else
			{
				SetCollisionGroup( COLLISION_GROUP_NONE );
			}
		}
		else if ( pTurretPhys->IsAsleep() ) // not held, asleep
		{
			SetCollisionGroup( COLLISION_GROUP_DEBRIS_TRIGGER );
		}
		else // not held, not asleep
		{
			SetCollisionGroup( COLLISION_GROUP_NONE );
		}
	}
}

void CNPC_Portal_FloorTurret::SuppressThink( void )
{
	LaserOn();

	BaseClass::SuppressThink();
}

//-----------------------------------------------------------------------------
// Purpose: The turret is not doing anything at all
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::DisabledThink( void )
{
	LaserOff();
	RopesOff();


	if( m_bUsedAsActor )
	{
		NPCThink();
		SetNextThink( gpGlobals->curtime + 0.1 );
	}
	else
	{
		SetNextThink( gpGlobals->curtime + 0.5 );
	}

	if ( OnSide() )
	{
		m_OnTipped.FireOutput( this, this );
		SetEyeState( TURRET_EYE_DEAD );
		//SetCollisionGroup( COLLISION_GROUP_DEBRIS_TRIGGER );
		SetThink( NULL );
	}
}

//-----------------------------------------------------------------------------
// Purpose: The turret doesn't run base AI properly, which is a bad decision.
//			As a result, it has to manually find enemies.
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::HackFindEnemy( void )
{
	// We have to refresh our memories before finding enemies, so
	// dead enemies are cleared out before new ones are added.
	GetEnemies()->RefreshMemories();

	GetSenses()->Look( m_flTurretRange );
	SetEnemy( BestEnemy() );
}

void CNPC_Portal_FloorTurret::StartTouch( CBaseEntity *pOther )
{
	BaseClass::StartTouch( pOther );

	IPhysicsObject *pOtherPhys = pOther->VPhysicsGetObject();

	if ( !pOtherPhys )
		return;

	if ( !m_pMotionController )
		return;

	if ( m_pMotionController->Enabled() )
	{
		m_pMotionController->Suspend( 2.0f );

		IPhysicsObject *pTurretPhys = VPhysicsGetObject();

		if ( !pOther->IsPlayer() && pOther->GetMoveType() == MOVETYPE_VPHYSICS && !(pTurretPhys && ((pTurretPhys->GetGameFlags() & FVPHYSICS_PLAYER_HELD) != 0)) )
		{
			// Get a lateral impulse
			Vector vVelocityImpulse = GetAbsOrigin() - pOther->GetAbsOrigin();
			vVelocityImpulse.z = 0.0f;
			if ( vVelocityImpulse.IsZero() )
			{
				vVelocityImpulse.x = 1.0f;
				vVelocityImpulse.y = 1.0f;
			}
			VectorNormalize( vVelocityImpulse );

			// If impulse is too much along the forward or back axis, skew it
			Vector vTurretForward, vTurretRight;
			GetVectors( &vTurretForward, &vTurretRight, NULL );
			float fForwardDotImpulse = vTurretForward.Dot( vVelocityImpulse );
			if ( fForwardDotImpulse > 0.7f || fForwardDotImpulse < -0.7f )
			{
				vVelocityImpulse += vTurretRight;
				VectorNormalize( vVelocityImpulse );
			}

			Vector vAngleImpulse( ( vTurretRight.Dot( vVelocityImpulse ) < 0.0f ) ? ( -1.6f ) : ( 1.6f ), RandomFloat( -0.5f, 0.5f ), RandomFloat( -0.5f, 0.5f ) );

			vVelocityImpulse *= TURRET_FLOOR_PHYSICAL_FORCE_MULTIPLIER;
			vAngleImpulse *= TURRET_FLOOR_PHYSICAL_FORCE_MULTIPLIER;
			pTurretPhys->AddVelocity( &vVelocityImpulse, &vAngleImpulse );

			// Check if another turret is hitting us
			CNPC_Portal_FloorTurret *pPortalFloor = dynamic_cast<CNPC_Portal_FloorTurret*>( pOther );
			if ( pPortalFloor && pPortalFloor->m_lifeState == LIFE_ALIVE )
			{
				Vector vTurretVelocity, vOtherVelocity;
				pTurretPhys->GetVelocity( &vTurretVelocity, NULL );
				pOtherPhys->GetVelocity( &vOtherVelocity, NULL );

				// If it's moving faster
				if ( vOtherVelocity.LengthSqr() > vTurretVelocity.LengthSqr() )
				{
					// Make the turret falling onto this one talk
					pPortalFloor->TryEmitSound( GetTurretTalkName( PORTAL_TURRET_COLLIDE ) );
					pPortalFloor->m_fNextTalk = gpGlobals->curtime + 1.2f;
					pPortalFloor->m_bDelayTippedTalk = true;

					// Delay out potential tipped talking so we can here the other turret talk
					m_fNextTalk = gpGlobals->curtime + 0.6f;
					m_bDelayTippedTalk = true;
				}
			}

			if ( pPortalFloor && m_bEnabled && m_bLaserOn && !m_bOutOfAmmo )
			{
				// Award friendly fire achievement if we're a live turret being knocked over by another turret.
				IGameEvent *event = gameeventmanager->CreateEvent( "turret_hit_turret" );
				if ( event )
				{
					gameeventmanager->FireEvent( event );
				}
			}
		}
	}
}


void CNPC_Portal_FloorTurret::LaserOff( void )
{
	m_bLaserOn = false;
}

void CNPC_Portal_FloorTurret::LaserOn( void )
{
	if( m_nModelIndex == PORTAL_TURRET_MODEL_INDEX_BOX )
	{
		m_bLaserOn = false;
	}
	else
	{
		m_bLaserOn = true;
	}
}

void CNPC_Portal_FloorTurret::RopesOn( void )
{
	// ROPES BE EXPENSIVE, YO
}

void CNPC_Portal_FloorTurret::RopesOff( void )
{

}

void CNPC_Portal_FloorTurret::FireBullet( const char *pTargetName )
{
	CBaseEntity *pEnemy = gEntList.FindEntityByName( NULL, pTargetName );
	if ( !pEnemy )
		return;

	//Get our shot positions
	Vector vecMid = EyePosition();
	Vector vecMidEnemy = pEnemy->BodyTarget( vecMid );

	// Store off our last seen location so we can suppress it later
	m_vecEnemyLKP = vecMidEnemy;

	//Calculate dir and dist to enemy
	Vector	vecDirToEnemy = vecMidEnemy - vecMid;
	m_flDistToEnemy = VectorNormalize( vecDirToEnemy );

	//We want to look at the enemy's eyes so we don't jitter
	Vector	vecDirToEnemyEyes = vecMidEnemy - vecMid;
	VectorNormalize( vecDirToEnemyEyes );

	QAngle vecAnglesToEnemy;
	VectorAngles( vecDirToEnemyEyes, vecAnglesToEnemy );

	Vector vecMuzzle, vecMuzzleDir;
	GetAttachment( m_iMuzzleAttachment, vecMuzzle, &vecMuzzleDir );

	if ( m_flShotTime < gpGlobals->curtime )
	{
		//Fire the gun
		if( m_bOutOfAmmo )
		{
			DryFire();
		}
		else
		{
			SetActivity( (Activity) ACT_FLOOR_TURRET_OPEN_IDLE );
			SetActivity( (Activity)( ( m_iNextShootingBarrel >= 2 ) ? ( ACT_FLOOR_TURRET_FIRE2 ) : ( ACT_FLOOR_TURRET_FIRE ) ) );

			//Fire the weapon
#if !DISABLE_SHOT
			Shoot( vecMuzzle, vecDirToEnemy, true );
#endif
		}

		//If we can see our enemy, face it
		m_vecGoalAngles.y = vecAnglesToEnemy.y;
		m_vecGoalAngles.x = vecAnglesToEnemy.x;

		//Turn to face
		UpdateFacing();

		TryEmitSound( "NPC_FloorTurret.Alert" );
		SetThink( &CNPC_FloorTurret::SuppressThink );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Fire a bullet in the specified direction
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::InputFireBullet( inputdata_t &inputdata )
{
	FireBullet( inputdata.value.String() );
}

//-----------------------------------------------------------------------------
// Purpose: Control if the turret is allowed to automatically speak
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::InputEnableGagging( inputdata_t &inputdata )
{
	m_bGagged = true;
}

void CNPC_Portal_FloorTurret::InputDisableGagging( inputdata_t &inputdata )
{
	m_bGagged = false;
}

//-----------------------------------------------------------------------------
// Purpose: Allow a turret to be picked up 
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::InputEnablePickup( inputdata_t &inputdata )
{
	m_bPickupEnabled = true;
}

void CNPC_Portal_FloorTurret::InputDisablePickup( inputdata_t &inputdata )
{
	m_bPickupEnabled = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::InputSelfDestructImmediately( inputdata_t &inputdata )
{
	SetThink( &CNPC_Portal_FloorTurret::BreakThink );
	SetNextThink( gpGlobals->curtime );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::InputSetModel( inputdata_t &inputdata )
{
	SetTurretType( inputdata.value.Int() );

	VPhysicsDestroyObject();
	CreateVPhysics();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::SetTurretType( int nType )
{
	m_nModelIndex = nType;
	switch( m_nModelIndex )
	{
	case PORTAL_TURRET_MODEL_INDEX_DEFAULT:
		SetModelName( MAKE_STRING( FLOOR_TURRET_PORTAL_MODEL ) );
		SetModel( FLOOR_TURRET_PORTAL_MODEL );
		break;
	case PORTAL_TURRET_MODEL_INDEX_BOX:
		SetModelName( MAKE_STRING( FLOOR_TURRET_BOX_MODEL ) );
		SetModel( FLOOR_TURRET_BOX_MODEL );
		break;
	case PORTAL_TURRET_MODEL_INDEX_BACKWARDS:
		SetModelName( MAKE_STRING( FLOOR_TURRET_BACKWARDS_MODEL ) );
		SetModel( FLOOR_TURRET_BACKWARDS_MODEL );
		break;
	case PORTAL_TURRET_MODEL_INDEX_SKELETON:
		SetModelName( MAKE_STRING( FLOOR_TURRET_SKELETON_MODEL ) );
		SetModel( FLOOR_TURRET_SKELETON_MODEL );
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Burn to death!
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::BurnThink( void )
{
	// Tick down
	if ( gpGlobals->curtime > m_flBurnExplodeTime )
	{
		ExplosionCreate( WorldSpaceCenter(), vec3_angle, this, 1000, 500.0f, 
						 SF_ENVEXPLOSION_NODAMAGE |
						 SF_ENVEXPLOSION_NOSPARKS |
						 SF_ENVEXPLOSION_NODLIGHTS |
						 SF_ENVEXPLOSION_NOSMOKE |
						 SF_ENVEXPLOSION_NOFIREBALLSMOKE |
						 SF_ENVEXPLOSION_NOSOUND, 0 );

		UTIL_ScreenShake( WorldSpaceCenter(), 20.0, 150.0, 0.75, 750.0f, SHAKE_START );

		// AddEffects( EF_NODRAW );
		SetThink( &CNPC_Portal_FloorTurret::BreakThink );
		SetNextThink( gpGlobals->curtime );

		StopSound( GetTurretTalkName( PORTAL_TURRET_BURNED ) );
		return;
	}

	// Keep talking!
	if ( gpGlobals->curtime > m_fNextTalk )
	{
		TryEmitSound( GetTurretTalkName( PORTAL_TURRET_BURNED ) );
		m_fNextTalk = gpGlobals->curtime + random->RandomFloat( 0.5f, 0.75f );
	}

	// Think again
	SetThink( &CNPC_Portal_FloorTurret::BurnThink );
	SetNextThink( gpGlobals->curtime + 0.1f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_Portal_FloorTurret::BreakThink( void )
{
	bool bIsCoop = (g_pGameRules && g_pGameRules->IsMultiplayer()) ? true : false;

	Vector vecUp;
	GetVectors( NULL, NULL, &vecUp );
	Vector vecOrigin = WorldSpaceCenter() + ( vecUp * 12.0f );

	// K-boom
	m_takedamage = DAMAGE_NO;
	RadiusDamage( CTakeDamageInfo( this, this, 15.0f, DMG_BLAST ), vecOrigin, (10*12), CLASS_NONE, this );

	EmitSound( "NPC_FloorTurret.Destruct" );

	// don't break in coop.  Spawn some cheap particle gibs and be done
	if ( bIsCoop )
	{
		DispatchParticleEffect( "turret_coop_explosion", vecOrigin, GetAbsAngles() );
	}
	else
	{
		breakablepropparams_t params( GetAbsOrigin(), GetAbsAngles(), vec3_origin, RandomAngularImpulse( -800.0f, 800.0f ) );
		params.impactEnergyScale = 1.0f;
		params.defCollisionGroup = COLLISION_GROUP_DEBRIS;

		// no damage/damage force? set a burst of 100 for some movement
		params.defBurstScale = 100;
		PropBreakableCreateAll( GetModelIndex(), VPhysicsGetObject(), params, this, -1, true );
	}

	m_OnExplode.FireOutput( NULL, this );

	// We're done!
	UTIL_Remove( this );
}

void CNPC_Portal_FloorTurret::InputSetAsBouncePainted( inputdata_t &inputdata )
{
	PaintDatabase.PaintEntity( this, BOUNCE_POWER, GetAbsOrigin() ); 
}

void CNPC_Portal_FloorTurret::OnEnteredTractorBeam( void )
{
	AngularImpulse impulse;
	impulse.Init( 100, RandomFloat(-70, 70), RandomFloat(-30, 30) );
	ApplyLocalAngularVelocityImpulse( impulse );	
	if ( !m_bIsDead )
	{
		SetThink( &CNPC_Portal_FloorTurret::TractorBeamThink );
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}

void CNPC_Portal_FloorTurret::OnExitedTractorBeam( void )
{
	if ( !m_bIsDead )
	{
		SetThink( &CNPC_Portal_FloorTurret::SearchThink );
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}

void CNPC_Portal_FloorTurret::TractorBeamThink( void )
{
	if ( !m_bIsDead )
	{
		PreThink( TURRET_DEPLOYING );
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}


void CNPC_Portal_FloorTurret::Paint( PaintPowerType paintType, const Vector &vecWorldContactPt )
{
	BaseClass::Paint( paintType, vecWorldContactPt );

	// if we are now painted or our paint type changed, fire the output
	if ( m_nCurrentPaintedType != paintType )
	{
		m_OnPainted.FireOutput( this, this );
		RANDOM_CEG_TEST_SECRET_PERIOD( 6, 10 );
	}

	m_nCurrentPaintedType = paintType;


	bool bBrokenSkin = m_iKeySkin == PORTAL_TURRET_BROKEN_SKIN;

	switch( GetPaintedPower() )
	{
		case BOUNCE_POWER:
		{
			if( bBrokenSkin )
			{
				m_nSkin = PORTAL_TURRET_BROKEN_BOUNCE_SKIN;
			}
			else
			{
				m_nSkin = PORTAL_TURRET_CLEAN_BOUNCE_SKIN;
			}
		}
		break;
		case SPEED_POWER:
		{
			if( bBrokenSkin )
			{
				m_nSkin = PORTAL_TURRET_BROKEN_SPEED_SKIN;
			}
			else
			{
				m_nSkin = PORTAL_TURRET_CLEAN_SPEED_SKIN;
			}
		}
		break;
		default:
		{
			if( bBrokenSkin )
			{
				m_nSkin = PORTAL_TURRET_BROKEN_SKIN;
			}
			else
			{
				m_nSkin = PORTAL_TURRET_CLEAN_SKIN;
			}
		}
		break;
	}
}

bool CNPC_Portal_FloorTurret::IsProjectedWallBlockingTurretFromPlayer( CBasePlayer *pQueryPlayer )
{	
	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBaseEntity* pBlocker = NULL;
		CBasePlayer* pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer && FInViewCone( pPlayer ) && FVisible( pPlayer, MASK_BLOCKLOS, &pBlocker ) == false )
		{
			if ( pBlocker && FClassnameIs( pBlocker, "projected_wall_entity" ) )
			{
				if ( pQueryPlayer == pPlayer )
				{
					RANDOM_CEG_TEST_SECRET();
					return true;
				}
			}
		}
	}
	return false;
}


CBasePlayer *CNPC_Portal_FloorTurret::GetPreviousHeldOwner() const
{
	return m_hPreviousHeldOwner;
}
