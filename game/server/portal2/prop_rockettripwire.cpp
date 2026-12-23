//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Tripwire laser that fires a rocket when crossed 
//
//===============================================================================

#include "cbase.h"
#include "prop_rockettripwire.h"
#include "physicsshadowclone.h"
#include "portal_base2d_shared.h"	
#include "weapon_physcannon.h" // for info on held objects

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


#define	TRIPWIRE_RANGE		8192
#define	TRIPWIRE_THINK_RATE 0.1 
#define TRIPWIRE_ROCKET_COOLDOWN_TIME 2.5f
#define TRIPWIRE_MODEL_NAME "models/props/tripwire_turret.mdl"
#define TRIPWIRE_ROCKET_LAUNCH_DELAY 1.2f

#define TRIPWIRE_TURRET_SOUND_REARMED "NPC_TripwireTurret.LockingBeep"
#define TRIPWIRE_TURRET_SOUND_LAUNCHING "NPC_TripwireTurret.LockedBeep"
#define TRIPWIRE_TURRET_SOUND_RELOAD "NPC_TripwireTurret.Reload"

// these should technically be in a shared file.. make
// sure they stay in sync with the client 
#define TRIPWIRE_BEAM_TEXTURE "effects/bluelaser1.vmt"
#define TRIPWIRE_ENDPOINT_TEXTURE "sprites/light_glow03.vmt" 

#define MIN_SPEED_SQR_TO_TRIP_WIRE 100.0f

LINK_ENTITY_TO_CLASS( prop_rocket_tripwire, CPropRocketTripwire );

BEGIN_DATADESC( CPropRocketTripwire )

	DEFINE_FIELD( m_hCurRocket, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hPlacementHelper, FIELD_EHANDLE ),
	DEFINE_FIELD( m_nBeamEndpointTexture, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_flRocketSpeed, FIELD_FLOAT, "RocketSpeed" ),
	DEFINE_KEYFIELD( m_flRocketLifetime, FIELD_FLOAT, "RocketLifetime" ),
	DEFINE_KEYFIELD( m_bDisabled,	FIELD_BOOLEAN,	"StartDisabled" ),

	DEFINE_FIELD( m_flTimeLastFired, FIELD_FLOAT ),
	DEFINE_FIELD( m_flRocketTimeOfDeath, FIELD_FLOAT ),
	DEFINE_FIELD( m_State, FIELD_INTEGER ),
	DEFINE_FIELD( m_iMuzzleAttachment, FIELD_INTEGER ),
	DEFINE_FIELD( m_bHasRocketOut, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bDrawBeams, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hRocket, FIELD_EHANDLE ),

	DEFINE_OUTPUT( m_OnTripped, "OnTripped" ),
	DEFINE_OUTPUT( m_OnRocketExplode, "OnRocketExplode" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "ForceFire", InputForceFire ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableTripwire", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableTripwire", InputDisable ),

	DEFINE_THINKFUNC( FireRocketThink ),
	DEFINE_THINKFUNC( WaitingThink ),


END_DATADESC()

IMPLEMENT_SERVERCLASS_ST(CPropRocketTripwire, DT_PropRocketTripwire)

	SendPropInt( SENDINFO( m_iMuzzleAttachment ) ),
	SendPropInt( SENDINFO( m_nBeamEndpointTexture ) ),
	SendPropBool( SENDINFO( m_bDrawBeams ) ), 
	SendPropEHandle( SENDINFO( m_hRocket ) ), // network over the rocket handle

END_SEND_TABLE()

CPropRocketTripwire::CPropRocketTripwire():
m_flRocketSpeed( 400 ),
m_flRocketLifetime( 15 ),
m_flTimeLastFired( 0 ),
m_flRocketTimeOfDeath( 0 ),
m_bHasRocketOut( false ),
m_bDrawBeams( true ) // turret beams are on by default
{
}

CPropRocketTripwire::~CPropRocketTripwire()
{
	UTIL_Remove( m_hPlacementHelper );
}

void CPropRocketTripwire::Precache( void )
{
	PrecacheModel( TRIPWIRE_MODEL_NAME );
	PrecacheModel( TRIPWIRE_BEAM_TEXTURE );
	m_nBeamEndpointTexture = PrecacheModel( TRIPWIRE_ENDPOINT_TEXTURE );

	UTIL_PrecacheOther( "rocket_turret_projectile" );

	PrecacheScriptSound( TRIPWIRE_TURRET_SOUND_RELOAD );
	PrecacheScriptSound( TRIPWIRE_TURRET_SOUND_LAUNCHING );
	PrecacheScriptSound( TRIPWIRE_TURRET_SOUND_REARMED );

	BaseClass::Precache();
}

void CPropRocketTripwire::Spawn( void )
{
	Precache();

	SetModel( TRIPWIRE_MODEL_NAME );
	m_iMuzzleAttachment = LookupAttachment ( "barrel" );
	Vector vecMuzzle;
	QAngle angMuzzleDir;
	GetAttachment( m_iMuzzleAttachment, vecMuzzle, angMuzzleDir );
	Vector vecAimDir = EyeDirection();


	m_hPlacementHelper = (CInfoPlacementHelper *) CreateEntityByName( "info_placement_helper" );
	if ( m_hPlacementHelper != NULL )
	{
		m_hPlacementHelper->KeyValue( "radius", "52" );
		m_hPlacementHelper->KeyValue( "force_placement", "1" );
		DispatchSpawn( m_hPlacementHelper.Get() );
		m_hPlacementHelper->Activate();
	}

	// Start the beam in the appropriate state
	if ( m_bDisabled )
		DisableTripwire();
	else
		EnableTripwire();

	SetThink( &CPropRocketTripwire::WaitingThink );
	SetNextThink( gpGlobals->curtime + TRIPWIRE_THINK_RATE );
}

Vector CPropRocketTripwire::EyePosition( void )
{
	Vector vMuzzlePos;
	GetAttachment( m_iMuzzleAttachment, vMuzzlePos, NULL, NULL, NULL );
	return vMuzzlePos;
}

Vector CPropRocketTripwire::EyeDirection( void )
{
	Vector vMuzzlePos, vMuzzleDir;
	GetAttachment( m_iMuzzleAttachment, vMuzzlePos, &vMuzzleDir, NULL, NULL );
	return vMuzzleDir;
}

void CPropRocketTripwire::UpdateOnRemove( void )
{
	if ( m_hPlacementHelper.Get() )
	{
		UTIL_Remove( m_hPlacementHelper );
	}
	BaseClass::UpdateOnRemove();
}

void CPropRocketTripwire::WaitingThink( void )
{
	SetNextThink( gpGlobals->curtime + TRIPWIRE_THINK_RATE );

	switch ( m_State )
	{
	case DISABLED:
		break;
	case ACTIVE:
		ActiveThink();
		break;
	case FIRING:
		PreFiringThink();
		break;
	}
}

// Scan for targets along beam, fire rocket if anything trips
void CPropRocketTripwire::ActiveThink( void )
{
	Vector vStart = EyePosition();
	Vector vDir = EyeDirection();

	int nBounces = 0;
	bool bHittingPaint = false, bHittingPortal = false;
	trace_t tempTrace;
	CTraceFilterSimple pTraceFilter( this, COLLISION_GROUP_NONE );

	do
	{
		Ray_t ray;
		ray.Init( vStart, vStart + MAX_TRACE_LENGTH * vDir );
		UTIL_ClearTrace( tempTrace );
		UTIL_TraceRay( ray, MASK_VISIBLE_AND_NPCS, &pTraceFilter, &tempTrace );

		CPortal_Base2D *pPortal;
		bHittingPaint = false;
		bHittingPortal = UTIL_DidTraceTouchPortals( ray, tempTrace, &pPortal ) && pPortal && pPortal->IsActivedAndLinked();
		if ( bHittingPortal )
		{
			// Transform start point and direction into the new portal's space
			Ray_t rayTransformed;
			UTIL_Portal_RayTransform( pPortal->MatrixThisToLinked(), ray, rayTransformed );
			vDir = rayTransformed.m_Delta;
			VectorNormalize( vDir );
			UTIL_Portal_PointTransform( pPortal->MatrixThisToLinked(), tempTrace.endpos, vStart );
		}
		else
		{
			bHittingPaint = UTIL_Paint_Reflect( tempTrace, vStart, vDir );
		}

		++nBounces;
	}
	while ( ( bHittingPaint || bHittingPortal ) && nBounces < MAX_BEAM_ENTS );

	if ( tempTrace.m_pEnt )
	{
		if ( tempTrace.m_pEnt->IsPlayer() || IsAlternativeTripwireTarget( tempTrace.m_pEnt ) )
		{
			PrepareToFireRocket();
			m_OnTripped.FireOutput( this, tempTrace.m_pEnt );
		}
	}
}

//-----------------------------------------------------------------------------
// Play the rocket "prepare to fire" sound and set up the think for actual firing
//-----------------------------------------------------------------------------
void CPropRocketTripwire::PrepareToFireRocket( void )
{
	// Do not fire if tripwire is disabled
	if ( m_State == DISABLED )
		return;

	// Delay the rocket launch so the lock-on sound can complete
	SetThink( &CPropRocketTripwire::FireRocketThink	 );
	SetNextThink( gpGlobals->curtime + TRIPWIRE_ROCKET_LAUNCH_DELAY );

	// Play the lock-on sound
	EmitSound( "NPC_FloorTurret.LockedBeep" );

	m_State = FIRING;
}

void CPropRocketTripwire::FireRocketThink( void )
{
	FireRocket();
}

void CPropRocketTripwire::FireRocket( void )
{
	if ( m_hCurRocket )
	{
		UTIL_RemoveImmediate( m_hCurRocket );
	}

	Vector vForward = EyeDirection();
	QAngle spawnAngles;
	VectorAngles( vForward, spawnAngles );
	CRocket_Turret_Projectile *pRocket = (CRocket_Turret_Projectile *) CBaseEntity::Create( "rocket_turret_projectile", EyePosition(), spawnAngles, this );

	m_hCurRocket = pRocket;

	m_hRocket = pRocket; // networked handle for rocket

	IPhysicsObject* pPhys = pRocket->VPhysicsGetObject();
	if( pPhys )
	{
		Vector vVel = vForward * m_flRocketSpeed;
		pPhys->SetVelocity( &vVel, NULL );
	}
	pRocket->SetLauncher( this );

	m_flTimeLastFired = gpGlobals->curtime;
	m_bHasRocketOut = true;

	// Now that the rocket has been launched we can switch the think back to WaitingThink
	SetThink( &CPropRocketTripwire::WaitingThink );
	SetNextThink( gpGlobals->curtime + TRIPWIRE_THINK_RATE );
}

CBasePlayer *GetPlayerHoldingEntity( const CBaseEntity *pEntity );

// Determine if a rocket turret in tripwire mode should shoot at this 
bool CPropRocketTripwire::IsAlternativeTripwireTarget( CBaseEntity *pEnt )
{
	if ( !pEnt )
		return false;

	// Trip the tripwire if this is an object held by a player
	if ( GetPlayerHoldingEntity( pEnt ) != NULL )
	{
		return true;	
	}
	
	// Any moving object, excluding moving brushes like doors or crushers.
	if ( pEnt->GetMoveType() == MOVETYPE_VPHYSICS )
	{
		Vector vVel;
		pEnt->GetVelocity( &vVel );

		if ( vVel.LengthSqr() > MIN_SPEED_SQR_TO_TRIP_WIRE )
		{
			return true;
		}
	}

	return false;
}

// While rocket is out, we don't re-trip until it dies
void CPropRocketTripwire::PreFiringThink( void )
{
	CRocket_Turret_Projectile* pRocket = m_hCurRocket.Get();

	if ( pRocket )
	{
		// If this rocket has been out too long, detonate it and launch a new one
		if ( (gpGlobals->curtime - m_flTimeLastFired) > m_flRocketLifetime )
		{
			pRocket->Explode();
			m_flTimeLastFired = gpGlobals->curtime;
		}
	}
	else if ( m_bHasRocketOut )
	{
		// Rocket just went null, flag as lost and wait our cooldown out
		m_flRocketTimeOfDeath = gpGlobals->curtime;
		m_bHasRocketOut = false;
		m_OnRocketExplode.FireOutput( this, this );
		m_bDrawBeams = false;

		// play the reloading sound
		EmitSound( "NPC_TripwireTurret.Reload" );

	}
	else if ( gpGlobals->curtime > m_flRocketTimeOfDeath + TRIPWIRE_ROCKET_COOLDOWN_TIME )
	{
		// null rocket, and it's been dead for a cooldown's worth of seconds
		if ( !m_bDisabled )
		{
			m_State = ACTIVE;
			m_bDrawBeams = true;

			// play the tripwire armed sound
			EmitSound( "NPC_RocketTurret.LockingBeep" );
		}
	}
}

void CPropRocketTripwire::InputForceFire( inputdata_t &inputdata )
{
	PrepareToFireRocket();
}

// Input to enable tripwire
void CPropRocketTripwire::InputEnable( inputdata_t &inputdata )
{
	EnableTripwire();
}

// Input to disable tripwire
void CPropRocketTripwire::InputDisable( inputdata_t &inputdata )
{
	DisableTripwire();
}

// Enable the tripwire
void CPropRocketTripwire::EnableTripwire( void )
{
	m_State = ACTIVE;
	m_bDrawBeams = true;
	m_bDisabled = false;
}

// Disable the tripwire
void CPropRocketTripwire::DisableTripwire( void )
{
	m_State = DISABLED;
	m_bDrawBeams = false;
	m_bDisabled = true;
}