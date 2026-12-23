//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: CPropGlassFutbol entity implementation. This entity is a physics object which self-punts a long distance
//			when dropped by the player. It has a catcher object (CPropFutbolSocket) which holds a thrown futbol and fires an output.
//			There is a CPropFutbolSpawner object which creates futbols and re-creates them if the futbol it produces is broken.
//
//=====================================================================================//

#include "cbase.h"					// for pch
#include "props.h"					// for physics prop
#include "filters.h"
#include "portal_player.h"
#include "prop_portal.h"
#include "portal/weapon_physcannon.h"		// for objectholding helper fucntions
#include "portal_mp_gamerules.h"			// when used in multiplayer, some  behaviors depend	on gamemodes

// Hard code this eventually, convar for tuning.
ConVar sv_futbol_fake_force( "sv_futbol_fake_force", "500" );
ConVar sv_futbol_force_players_to_catch ( "sv_futbol_force_players_to_catch", "1" );
ConVar sv_futbol_use_cooldown_time ( "sv_futbol_use_cooldown_time", "0.7" );
ConVar sv_futbol_use_steals_from_holding_player ( "sv_futbol_use_steals_from_holding_player", "1" ); 

// force these model names/locations for the objects
#define FUTBOL_MODEL_NAME			"models/props/futbol.mdl"
#define FUTBOL_SPAWNER_MODEL_NAME	"models/props/futbol_dispenser.mdl"
#define FUTBOL_SOCKET_MODEL_NAME	"models/props/futbol_socket.mdl"

#define FUTBOL_ANIM_THINK_RATE 0.1f

#define FUTBOL_SPAWNER_CATCH_BOX_HALF_DIAG 7.0f
#define FUTBOL_SOCKET_CATCH_BOX_HALF_DIAG 25.0f

char* g_szFutbolAnimThinkContext	= "FutbolAnimateThinkContext";
char* g_szFutbolThrownThinkContext	= "FutbolThrownThinkContext";

class CPropGlassFutbol;

// Trace filter for the socket's futbol catching bounds
class CFilterOnlyGlassFutbol : public ITraceFilter
{
public:

	bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
	{
		CBaseEntity *pEntity = EntityFromEntityHandle( pServerEntity );
		return FClassnameIs( pEntity, "prop_glass_futbol" );
	}
	virtual TraceType_t	GetTraceType() const
	{
		return TRACE_ENTITIES_ONLY;
	}
};

// Object which can catch and hold futbols
class CFutbolCatcher : public CBaseAnimating
{
public:
	DECLARE_CLASS( CFutbolCatcher, CBaseAnimating );
	DECLARE_DATADESC();

	CFutbolCatcher();
	virtual void Spawn();

protected:
	EHANDLE			m_hCaughtFutbol;

	Vector			m_vCatcherBoxHalfDiagonal;

	// Catch box bounds
	Vector			m_vecCatchBoxMins;
	Vector			m_vecCatchBoxMaxs;
	Vector			m_vecCatchBoxOrig;

	bool			m_bDisableRecaptureOnPlayerGrab;	// After the player picks up a caught futbol, prevent re-grab until it fully leaves the capture bounds.

	COutputEvent	m_OnFutbolReleased;
	COutputEvent	m_OnFutbolCaught;

	virtual void	CatchThink( void );
	virtual void	CaptureThink( void );

	virtual void 	CaptureFutbol( CPropGlassFutbol* pFutbol );

};

LINK_ENTITY_TO_CLASS( futbol_catcher, CFutbolCatcher );

BEGIN_DATADESC( CFutbolCatcher )

	DEFINE_FIELD( m_hCaughtFutbol, FIELD_EHANDLE ),
	DEFINE_FIELD( m_vecCatchBoxMins, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecCatchBoxMaxs, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecCatchBoxOrig, FIELD_VECTOR ),
	//	DEFINE_FIELD( s_CatcherBoxHalfDiagonal, FIELD_VECTOR),	
	DEFINE_FIELD( m_bDisableRecaptureOnPlayerGrab, FIELD_BOOLEAN ),

	DEFINE_OUTPUT( m_OnFutbolReleased, "OnFutbolReleased" ),
	DEFINE_OUTPUT( m_OnFutbolCaught, "OnFutbolCaught" ),

	DEFINE_THINKFUNC( CatchThink ),
	DEFINE_THINKFUNC( CaptureThink ),

END_DATADESC()


// Object which creates prop_glass_futbols, and respawns them when they are killed.
class CPropFutbolSpawner : public CFutbolCatcher
{
public:
	DECLARE_CLASS( CPropFutbolSpawner, CFutbolCatcher );
	DECLARE_DATADESC();

	CPropFutbolSpawner();

	virtual void Spawn();
	virtual void Precache();

	virtual void FutbolDestroyed();
	virtual void FutbolGrabbed();

private:
	bool m_bHasFutbol;

	COutputEvent m_OnFutbolSpawned;
	COutputEvent m_OnFutbolGrabbed;

	void InputForceSpawn( inputdata_t& data );

	virtual void SpawnFutbol();
};

LINK_ENTITY_TO_CLASS( prop_glass_futbol_spawner, CPropFutbolSpawner );


BEGIN_DATADESC( CPropFutbolSpawner )

	DEFINE_KEYFIELD( m_bHasFutbol, FIELD_BOOLEAN, "StartWithFutbol" ),

	DEFINE_OUTPUT( m_OnFutbolSpawned, "OnFutbolSpawned" ),
	DEFINE_OUTPUT( m_OnFutbolGrabbed, "OnFutbolGrabbed" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "ForceSpawn", InputForceSpawn ),

END_DATADESC()

// Enum current 'held' state of a prop_glass_futbol. 
enum futbol_holder_type_t
{ 
	FUTBOL_HELD_BY_NONE,
	FUTBOL_HELD_BY_PLAYER,
	FUTBOL_HELD_BY_SPAWNER,
	FUTBOL_HELD_BY_CATCHER,

	FUTBOL_HELD_BY_COUNT,
};

// Easily breakable prop the player can toss around. Needed to activate prop_glass_futbol_socket objects.
// created by prop_glass_futbol_spawner objects.
class CPropGlassFutbol : public CPhysicsProp
{
public:
	DECLARE_CLASS( CPropGlassFutbol, CPhysicsProp );
	DECLARE_DATADESC();

	CPropGlassFutbol();

	virtual QAngle	PreferredCarryAngles( void ) { return QAngle( 180, -90, 180 ); }
	virtual bool	HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer ) { return true; }

	virtual void Precache();
	virtual void Spawn();
	virtual void Event_Killed( const CTakeDamageInfo &info );

	// This runs the frame after the player drops the object.
	void ThrownThink( void );

	// Updates studio frame
	void AnimThink( void );

	// We add an artificial punt force whenever the player drops us.
	virtual void OnPhysGunDrop( CBasePlayer* pPhysGunUser, PhysGunDrop_t reason );

	// When the player picks this ball out of it's spawner entity, update the spawner and held state.
	virtual void OnPhysGunPickup( CBasePlayer* pPhysGunUser, PhysGunPickup_t reason );

	// Set internal handle to the spawner that created us.
	virtual void SetSpawner( CPropFutbolSpawner* pMySpawner );

	// Skip damage if we are in a spawner
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );

	void VPhysicsCollision( int index, gamevcollisionevent_t *pEvent );

	// Held state
	futbol_holder_type_t GetHolder( void ) { return m_Holder; }
	void SetHolder ( futbol_holder_type_t type );

	CPortal_Player* GetLastPlayerToHold( void ) { return m_hLastHeldByPlayer.Get(); }
	
private:
	CHandle<CPropFutbolSpawner>		m_hSpawner;				// CPropFutbolSpawner that created us.
	string_t						m_strSpawnerName;		// Targetname of the CPropFutbolSpawner we respawn in.
	futbol_holder_type_t			m_Holder;				// Current held state of this futbol
	Vector							m_vecThrowDirection;	// Set by player's facing when dropped/thrown, used in ThrownThink
	CHandle<CPortal_Player>			m_hLastHeldByPlayer;	// Last player to hold this (used for scoring in MP)
};

LINK_ENTITY_TO_CLASS( prop_glass_futbol, CPropGlassFutbol );


BEGIN_DATADESC( CPropGlassFutbol )

	DEFINE_KEYFIELD( m_strSpawnerName, FIELD_STRING, "SpawnerName" ),

	DEFINE_FIELD( m_hSpawner, FIELD_EHANDLE ),
	DEFINE_FIELD( m_Holder, FIELD_INTEGER ),
	DEFINE_FIELD ( m_vecThrowDirection, FIELD_VECTOR ),

	DEFINE_FIELD ( m_hLastHeldByPlayer, FIELD_EHANDLE ),

	DEFINE_THINKFUNC( ThrownThink ),
	DEFINE_THINKFUNC( AnimThink ),
	
END_DATADESC()

// Entity which 'catches' prop_glass_futbols and fires outputs based on it's possesion of them.
class CPropFutbolSocket : public CFutbolCatcher
{
	DECLARE_CLASS( CPropFutbolSocket, CFutbolCatcher );
public:
	CPropFutbolSocket();

	virtual void	Spawn( void );
	virtual void	Precache( void );
};

LINK_ENTITY_TO_CLASS( prop_glass_futbol_socket, CPropFutbolSocket );


//////////////////////////////////////////////////////////////////////////
//
/// FUTBOL CATCHER BOX
//
//////////////////////////////////////////////////////////////////////////


CFutbolCatcher::CFutbolCatcher():
m_hCaughtFutbol( NULL ),
m_vecCatchBoxOrig( vec3_origin ),
m_vecCatchBoxMins( vec3_origin ),
m_vecCatchBoxMaxs( vec3_origin ),
m_bDisableRecaptureOnPlayerGrab( false ),
m_vCatcherBoxHalfDiagonal( FUTBOL_SOCKET_CATCH_BOX_HALF_DIAG, FUTBOL_SOCKET_CATCH_BOX_HALF_DIAG, FUTBOL_SOCKET_CATCH_BOX_HALF_DIAG )
{

}

void CFutbolCatcher::Spawn( void )
{
	BaseClass::Spawn();

	GetAttachment( "ball", m_vecCatchBoxOrig );
	Assert( m_vecCatchBoxOrig != vec3_origin );

	m_vecCatchBoxMins = -m_vCatcherBoxHalfDiagonal;
	m_vecCatchBoxMaxs = m_vCatcherBoxHalfDiagonal;

	SetThink( &CFutbolCatcher::CatchThink );
	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
}

//-----------------------------------------------------------------------------
// Purpose: Called while the socket has no futbol, and is looking to catch one
//-----------------------------------------------------------------------------
void CFutbolCatcher::CatchThink( void )
{
	// Test for any prop_glass_futbol in the catcher bounds
	Ray_t ray;
	ray.Init( m_vecCatchBoxOrig, m_vecCatchBoxOrig, m_vecCatchBoxMins, m_vecCatchBoxMaxs );
	CFilterOnlyGlassFutbol filter; 
	trace_t tr;
	UTIL_TraceRay( ray, MASK_SOLID, &filter, &tr );

	if ( tr.m_pEnt && !tr.m_pEnt->IsWorld() && !m_bDisableRecaptureOnPlayerGrab )
	{
		CPropGlassFutbol* pFutbol = dynamic_cast<CPropGlassFutbol*>(tr.m_pEnt);
		Assert( pFutbol );

		// Capture nearby futbols.
		if ( pFutbol && (pFutbol->GetHolder() == FUTBOL_HELD_BY_NONE || pFutbol->GetHolder() == FUTBOL_HELD_BY_PLAYER) )
		{
			CaptureFutbol( pFutbol );
		}
	}

	if ( tr.m_pEnt == NULL )
	{
		m_bDisableRecaptureOnPlayerGrab = false;
	}

	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
}


void CFutbolCatcher::CaptureFutbol( CPropGlassFutbol* pFutbol )
{
	Assert( pFutbol );
	if ( !pFutbol )
		return;

	// Get a handle to our captured futbol
	Assert( !m_hCaughtFutbol.Get() );
	m_hCaughtFutbol.Set( pFutbol );

	// Disable physics so we can move this thing ourselves
	IPhysicsObject *pPhysicsObject = pFutbol->VPhysicsGetObject();
	Assert ( pPhysicsObject );
	if ( pPhysicsObject != NULL )
	{
		pPhysicsObject->EnableMotion( false );
	}

	pFutbol->Teleport( &m_vecCatchBoxOrig, &vec3_angle, &vec3_origin );
	SetThink( &CFutbolCatcher::CaptureThink );
	pFutbol->SetHolder( FUTBOL_HELD_BY_CATCHER );
	m_OnFutbolCaught.FireOutput( pFutbol, pFutbol->GetLastPlayerToHold() );
}

//-----------------------------------------------------------------------------
// Purpose: Socket is currently holding a futbol, test to see if the player removes so we can go back to catching.
//-----------------------------------------------------------------------------
void CFutbolCatcher::CaptureThink( void )
{
	CPropGlassFutbol* pFutbol = static_cast<CPropGlassFutbol*>( m_hCaughtFutbol.Get() );
	Assert( pFutbol );

	if ( !pFutbol || pFutbol->GetHolder() != FUTBOL_HELD_BY_CATCHER )
	{
		// Lost our captured futbol, switch back to catch mode
		SetThink( &CFutbolCatcher::CatchThink );
		m_OnFutbolReleased.FireOutput( this, this );
		m_hCaughtFutbol.Set( NULL );
		m_bDisableRecaptureOnPlayerGrab = true;
	}

	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
}


//////////////////////////////////////////////////////////////////////////
//
/// GLASS FUTBOL
//
//////////////////////////////////////////////////////////////////////////



CPropGlassFutbol::CPropGlassFutbol():
m_hSpawner( NULL ),
m_Holder( FUTBOL_HELD_BY_NONE ),
m_strSpawnerName( NULL_STRING ),
m_vecThrowDirection( vec3_origin ),
m_hLastHeldByPlayer( NULL )
{}


//-----------------------------------------------------------------------------
// Purpose: Precache
// Input  :  - 
//-----------------------------------------------------------------------------
void CPropGlassFutbol::Precache()
{
	BaseClass::Precache();
	PrecacheModel( FUTBOL_MODEL_NAME );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CPropGlassFutbol::Spawn()
{
	Precache();

	// We always use this model, don't need to specify in hammer.
	KeyValue( "model", FUTBOL_MODEL_NAME );

	// If this futbol was placed by the mapper, make sure it has a respawner set.
	if ( !m_hSpawner.Get() )
	{
		CBaseEntity* pEnt = NULL;
		if ( m_strSpawnerName != NULL_STRING )
		{
			pEnt = gEntList.FindEntityByName( NULL, STRING(m_strSpawnerName) );

			if ( pEnt )
			{
				CPropFutbolSpawner* pSpawner = dynamic_cast<CPropFutbolSpawner*>( pEnt );
				if ( pSpawner )
				{
					m_hSpawner.Set( pSpawner );
				}
				else
				{
					Warning( "prop_glass_futbol has an invalid spawner set (%s: %s). It will not respawn.\n", pSpawner->GetClassname(), pSpawner->GetDebugName() );
				}
			}

		}

		if ( !pEnt )
		{
			Warning( "prop_glass_futbol has an no spawner set. It will not respawn.\n" );
		}

	}

	// Any futbol that can't respawn is a potential broken map.
	Assert( m_hSpawner.Get() );
	
	BaseClass::Spawn();

	ResetSequence( LookupSequence( "rot" ) );

	SetContextThink( &CPropGlassFutbol::AnimThink, gpGlobals->curtime + FUTBOL_ANIM_THINK_RATE, g_szFutbolAnimThinkContext );

	// Force these flags to allow pickup of motion disabled futbols
	AddSpawnFlags( SF_PHYSPROP_ENABLE_PICKUP_OUTPUT | SF_PHYSPROP_ENABLE_ON_PHYSCANNON );
}

void CPropGlassFutbol::Event_Killed( const CTakeDamageInfo &info )
{
	if ( FClassnameIs( info.GetAttacker(), "trigger_portal_cleanser" ) )
	{
		CBaseEntity::Event_Killed( info );
	}
	else
	{
		BaseClass::Event_Killed( info );
	}

	Assert( m_hSpawner.Get() );
	if ( m_hSpawner.Get() )
	{
		m_hSpawner->FutbolDestroyed();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Force motion enable, update held state, tell spawner it doesn't have a futbol anymore.
//-----------------------------------------------------------------------------
void CPropGlassFutbol::OnPhysGunPickup( CBasePlayer* pPhysGunUser, PhysGunPickup_t reason )
{
	// Record the player holding this futbol
	CPortal_Player* pHoldingPlayer = dynamic_cast < CPortal_Player* > ( pPhysGunUser );
	Assert ( pHoldingPlayer );
	m_hLastHeldByPlayer = pHoldingPlayer;

	IPhysicsObject *pPhysicsObject = VPhysicsGetObject();
	Assert ( pPhysicsObject );
	if ( pPhysicsObject != NULL )
	{
		pPhysicsObject->EnableMotion( true );
	}

	if ( reason == PICKED_UP_BY_PLAYER )
	{
		// If we +use stole this, disable use for a short time
		if ( pHoldingPlayer && sv_futbol_use_steals_from_holding_player.GetBool() )
		{
			pHoldingPlayer->SetUseKeyCooldownTime( sv_futbol_use_cooldown_time.GetFloat() );
		}
	}

	if ( m_hSpawner.Get() )
	{
		m_hSpawner->FutbolGrabbed();
	}

	if ( m_Holder == FUTBOL_HELD_BY_PLAYER )
	{
		CBasePlayer* pOtherPlayer = GetPlayerHoldingEntity( this );
		Assert( pOtherPlayer );
		if ( pOtherPlayer )
		{
			pOtherPlayer->ForceDropOfCarriedPhysObjects();
		}
	}

	m_Holder = FUTBOL_HELD_BY_PLAYER;
}

//-----------------------------------------------------------------------------
// Purpose: Dropping this ent always causes it to be thrown
//-----------------------------------------------------------------------------
void CPropGlassFutbol::OnPhysGunDrop( CBasePlayer* pPhysGunUser, PhysGunDrop_t reason )
{
	if ( !pPhysGunUser )
		return;

	BaseClass::OnPhysGunDrop( pPhysGunUser, reason );

	Vector forward;
	pPhysGunUser->EyeVectors( &forward );

	// If held across a portal plane, reorient the throw direction
	if ( ToPortalPlayer( pPhysGunUser )->IsHeldObjectOnOppositeSideOfPortal() )
	{
		CPortal_Base2D *pPortal = ToPortalPlayer( pPhysGunUser )->GetHeldObjectPortal();
		UTIL_Portal_VectorTransform( pPortal->MatrixThisToLinked(), forward, forward );
	}

	// Save the direction we're throwing and wait until next tick to kick in the force
	// this avoids a conflict with other physics settings caused by other dropping methods.
	m_vecThrowDirection = forward;
	SetContextThink( &CPropGlassFutbol::ThrownThink, gpGlobals->curtime + TICK_INTERVAL, g_szFutbolThrownThinkContext );
	
	m_Holder = FUTBOL_HELD_BY_NONE;
}


void CPropGlassFutbol::SetSpawner( CPropFutbolSpawner* pMySpawner )
{
	Assert ( !m_hSpawner.Get() );
	m_hSpawner.Set( pMySpawner );
}

int CPropGlassFutbol::OnTakeDamage( const CTakeDamageInfo &info )
{
	// Invulnerable when in spawner or socket
	if ( m_Holder == FUTBOL_HELD_BY_SPAWNER || m_Holder == FUTBOL_HELD_BY_CATCHER )
	{
		return 0;
	}
	else
	{
		return BaseClass::OnTakeDamage( info );
	}
}

void CPropGlassFutbol::VPhysicsCollision( int index, gamevcollisionevent_t *pEvent )
{
	if ( sv_futbol_force_players_to_catch.GetBool() )
	{
		CBaseEntity *pHitEntity = pEvent->pEntities[!index];
		if ( pHitEntity->IsPlayer() )
		{
			CPortal_Player* pPlayer = dynamic_cast<CPortal_Player*> ( pHitEntity );
			Assert( pPlayer );
			if ( pPlayer && ( GetPlayerHeldEntity( pPlayer ) == NULL ) && (m_Holder == FUTBOL_HELD_BY_NONE) )
			{
				pPlayer->PickupObject( this, true );
				pPlayer->SetUseKeyCooldownTime( sv_futbol_use_cooldown_time.GetBool() );
			}	
		}
	}

	BaseClass::VPhysicsCollision( index, pEvent );
}

void CPropGlassFutbol::SetHolder( futbol_holder_type_t type )
{
	m_Holder = type;
}

//-----------------------------------------------------------------------------
// Purpose: Set velocity to a specific requirement
//-----------------------------------------------------------------------------
void CPropGlassFutbol::ThrownThink( void )
{
	Vector vecForce = m_vecThrowDirection * sv_futbol_fake_force.GetFloat();

	IPhysicsObject * pPhys = VPhysicsGetObject();
	Assert( pPhys );
	if ( pPhys )
	{
		pPhys->SetVelocityInstantaneous( &vec3_origin, NULL );
		pPhys->ApplyForceCenter( vecForce );
	}

	ApplyAbsVelocityImpulse( vecForce );

	SetContextThink( NULL, TICK_NEVER_THINK, g_szFutbolThrownThinkContext );
}

void CPropGlassFutbol::AnimThink( void )
{
	Assert( m_hSpawner.Get() );

	StudioFrameAdvance();
	SetNextThink( gpGlobals->curtime + TICK_INTERVAL, g_szFutbolAnimThinkContext );
}


//////////////////////////////////////////////////////////////////////////
//
/// SPAWNER
//
//////////////////////////////////////////////////////////////////////////


CPropFutbolSpawner::CPropFutbolSpawner():
m_bHasFutbol( false )
{
	m_vCatcherBoxHalfDiagonal = Vector( FUTBOL_SPAWNER_CATCH_BOX_HALF_DIAG, 
										FUTBOL_SPAWNER_CATCH_BOX_HALF_DIAG,
										FUTBOL_SPAWNER_CATCH_BOX_HALF_DIAG );
}

void CPropFutbolSpawner::Precache( void )
{
	PrecacheModel( FUTBOL_SPAWNER_MODEL_NAME );
}

void CPropFutbolSpawner::Spawn( void )
{
	Precache();

	SetModel( FUTBOL_SPAWNER_MODEL_NAME );
	SetSolid( SOLID_VPHYSICS );

	// After set model, before spawning the ball.
	BaseClass::Spawn();

	if ( m_bHasFutbol )
	{
		SpawnFutbol();
	}
}

void CPropFutbolSpawner::FutbolDestroyed( void )
{
	if ( m_bHasFutbol )
	{
		//BUG: This will keep happening until timeline_players have a portalgun equiped and pickup the ball through normal means.
		AssertMsg( 0, "CPropFutbolSpawner received a call to spawn a futbol while it already has one." );
		// When this is fixed (ie, replaying players pickup the ball through the normal physics prop codepath, this return and assert will
		// be meaningful.
		//return;
	}
	SpawnFutbol();
}

void CPropFutbolSpawner::SpawnFutbol( void )
{
	CPropGlassFutbol *pBall = static_cast<CPropGlassFutbol*>( CreateEntityByName( "prop_glass_futbol" ) );

	if ( pBall == NULL )
	{
		Assert( 0 );
		return;
	}

	m_OnFutbolSpawned.FireOutput( this, this );

	//TODO: We'd like it to float in the spawner... but physics objects can't move in hierarchy. 
	Vector vecBallSpawnPoint;
	GetAttachment( "ball", vecBallSpawnPoint );
	pBall->SetAbsOrigin( vecBallSpawnPoint );
	pBall->SetSpawner( this );
	pBall->SetHolder( FUTBOL_HELD_BY_SPAWNER );

	m_bHasFutbol = true;

	DispatchSpawn( pBall );

	// Grab it in our internal capture box
	CaptureFutbol( pBall );
}

void CPropFutbolSpawner::FutbolGrabbed( void )
{
	if ( m_bHasFutbol )
	{
		m_OnFutbolGrabbed.FireOutput( this, this );
	}

	m_bHasFutbol = false;
}

// Emergency spawn of futbol, even if the spawner thinks it has a live futbol out.
void CPropFutbolSpawner::InputForceSpawn( inputdata_t& data )
{
	SpawnFutbol();
}




//////////////////////////////////////////////////////////////////////////
//
/// SOCKET
//
//////////////////////////////////////////////////////////////////////////


CPropFutbolSocket::CPropFutbolSocket()
{
}

void CPropFutbolSocket::Precache( void )
{
	PrecacheModel( FUTBOL_SOCKET_MODEL_NAME );
}

void CPropFutbolSocket::Spawn( void )
{
	Precache();

	SetModel( FUTBOL_SOCKET_MODEL_NAME );
	SetSolid( SOLID_VPHYSICS );
	SetSequence( LookupSequence( "hold" ) );

	BaseClass::Spawn();
}