//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=====================================================================================//

#include "cbase.h"					
#include "projectedwallentity.h"	
#include "vphysics_interface.h"		// for creating physics hulls
#include "mathlib/polyhedron.h"		// CPolyhedron class
#include "physics_shared.h"			// for physics environment
#include "vcollide_parse.h"			// for solid_t struct
#include "portal_player.h"			
#include "collisionutils.h"			// OBB intersection test
#include "prop_portal.h"
#include "info_placement_helper.h"

#include "paint_color_manager.h"
#include "paint_database.h"

#include "portal_player.h"
#include "portal_player_shared.h"
#include "physicsshadowclone.h"

// memdbgon must be the last include file in a .cpp file!!! 
#include "tier0/memdbgon.h"


#define PAINTABLE_PROJECTED_WALL_SEGMENT_SIZE 64

#define WALL_PARTICLE_DELAY		0.5f


extern CGlobalVars* gpGlobals;
extern ConVar sv_thinnerprojectedwalls;

char const *const HARD_LIGHT_BRIDGE_SURFACE_PROP_NAME = "hard_light_bridge";
short CProjectedWallEntity::s_HardLightBridgeSurfaceProps = -1;


IMPLEMENT_AUTO_LIST( IProjectedWallEntityAutoList );


LINK_ENTITY_TO_CLASS( projected_wall_entity, CProjectedWallEntity );


BEGIN_DATADESC( CProjectedWallEntity )

	DEFINE_FIELD( m_vWorldSpace_WallMins, FIELD_VECTOR ),
	DEFINE_FIELD( m_vWorldSpace_WallMaxs, FIELD_VECTOR ),

	DEFINE_FIELD( m_flLength, FIELD_FLOAT ),
	DEFINE_FIELD( m_flWidth, FIELD_FLOAT ),
	DEFINE_FIELD( m_flHeight, FIELD_FLOAT ),

	DEFINE_FIELD( m_bIsHorizontal, FIELD_BOOLEAN ),

	DEFINE_FIELD( m_flSegmentLength, FIELD_FLOAT ),
	DEFINE_FIELD( m_nNumSegments, FIELD_INTEGER ),

	//DEFINE_FIELD( m_pWallCollideable, FIELD_NOTSAVED ),

END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CProjectedWallEntity, DT_ProjectedWallEntity )
	SendPropVector( SENDINFO( m_vWorldSpace_WallMins ), -1, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),
	SendPropVector( SENDINFO( m_vWorldSpace_WallMaxs ), -1, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),

	SendPropEHandle( SENDINFO( m_hColorPortal ) ),

	SendPropFloat( SENDINFO( m_flLength ), -1, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),
	SendPropFloat( SENDINFO( m_flWidth ), -1, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),
	SendPropFloat( SENDINFO( m_flHeight ), -1, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),
	SendPropFloat( SENDINFO( m_flSegmentLength ), -1, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),
	SendPropFloat( SENDINFO( m_flParticleUpdateTime ), -1, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),

	SendPropInt( SENDINFO( m_nNumSegments ) ),

	SendPropBool( SENDINFO( m_bIsHorizontal ) ),
END_SEND_TABLE()


CProjectedWallEntity::CProjectedWallEntity( void ):
	m_flLength ( 0.0f ),
	m_flWidth ( WALL_PROJECTOR_THICKNESS ),
	m_flHeight ( WALL_PROJECTOR_HEIGHT ),
	m_bIsHorizontal( false ),
	m_nNumSegments( 0 ),
	m_flSegmentLength( PAINTABLE_PROJECTED_WALL_SEGMENT_SIZE ),
	m_flParticleUpdateTime( 0.0f )
{
}

CProjectedWallEntity::~CProjectedWallEntity( void )
{
	CleanupWall();

	// cleanup paint
	PaintDatabase.RemovePaintedWall( this );
}

void CProjectedWallEntity::UpdateOnRemove( void )
{
	CheckForPlayersOnBridge();

	CheckForSettledReflectorCubes();
	CleanupWall();
	BaseClass::UpdateOnRemove();
}

void CProjectedWallEntity::Precache( void )
{
	PrecacheParticleSystem( "projected_wall_impact" );
}

void CProjectedWallEntity::Spawn( void )
{
	BaseClass::Spawn();

	Precache();

	SetSolid( SOLID_CUSTOM );
	SetSolidFlags( FSOLID_CUSTOMRAYTEST | FSOLID_CUSTOMBOXTEST | FSOLID_FORCE_WORLD_ALIGNED );
	CollisionProp()->SetSurroundingBoundsType( USE_GAME_CODE );
		
	SetMoveType( MOVETYPE_NONE );

	// Make sure base class spawn is called before this
	CreateVPhysics();

	SetTransmitState( FL_EDICT_ALWAYS );

	if( s_HardLightBridgeSurfaceProps == -1 )
		s_HardLightBridgeSurfaceProps = physprops->GetSurfaceIndex( HARD_LIGHT_BRIDGE_SURFACE_PROP_NAME );
}

// Make walls eat +use traces so the radial use doesn't grab usable objects behind it (67009)
int CProjectedWallEntity::ObjectCaps( void )
{
	return BaseClass::ObjectCaps() & FCAP_IMPULSE_USE;
}

void CProjectedWallEntity::OnRestore( void )
{
	BaseClass::OnRestore();

	SetTransmitState( FL_EDICT_ALWAYS );
}

void CProjectedWallEntity::CheckForPlayersOnBridge()
{
	for( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CPortal_Player *pPlayer = static_cast< CPortal_Player* >( UTIL_PlayerByIndex(i) );
		if( pPlayer && (pPlayer->GetGroundEntity() == this) )
		{
			// setup flag that this player was dropped by the other player while taunting
			if ( pPlayer->m_Shared.InCond( PORTAL_COND_TAUNTING ) )
			{
				pPlayer->WasDroppedByOtherPlayerWhileTaunting();
			}

			pPlayer->SetGroundEntity( NULL );
			pPlayer->BridgeRemovedFromUnder();
		}
	}
}

//#define DEBUG_WALLPROJECTION

//--------------------------------------------------------------------------------------------------
// Creates the physics collideable for this wall.
// NOTE: Does *not* go through portals. The recursive reorientation through portals is handled by 'CPropWallProjector'.
//--------------------------------------------------------------------------------------------------
void CProjectedWallEntity::ProjectWall( void )
{
	CleanupWall();
	AddEffects( EF_NOINTERP );

#if defined( DEBUG_WALLPROJECTION )
	EASY_DIFFPRINT( this, "CProjectedWallEntity::ProjectWall %f %f %f", XYZ( GetStartPoint() ) );

	Warning( "SERVER projecting wall at %f   %f\n", gpGlobals->curtime, gpGlobals->tickcount * TICK_INTERVAL ); //gpGlobals->GetNetworkBase( gpGlobals->tickcount, entindex() ) * gpGlobals->interval_per_tick );
#endif

	CheckForPlayersOnBridge();

	// Require that our base class has traced for the end point by this call
	Assert( m_vecEndPoint.Get() != vec3_origin );

	Vector vWallStartPoint = GetStartPoint();
	Vector vWallEndPoint = GetEndPoint();

	// Get current orientation
	Vector vecForward, vecRight, vecUp;
	GetVectors( &vecForward, &vecRight, &vecUp );

	if( sv_thinnerprojectedwalls.GetBool() )
	{
		Vector vScaledRight = vecRight * (WALL_PROJECTOR_THICKNESS * 0.5f);
		Vector vStart = vWallStartPoint;// + (vecForward * 0.1f);
		Vector vEnd = vWallEndPoint;// - (vecForward * 0.1f);

		Vector vVerts[4];
		vVerts[0] = vStart + vScaledRight;
		vVerts[1] = vStart - vScaledRight;
		vVerts[2] = vEnd - vScaledRight;
		vVerts[3] = vEnd + vScaledRight;

		//NDebugOverlay::Triangle(vVerts[0], vVerts[1], vVerts[2], 255, 0, 0, 128, false, 20.0f );
		//NDebugOverlay::Triangle(vVerts[2], vVerts[3], vVerts[0], 255, 0, 0, 128, false, 20.0f );

		//CPhysPolysoup *pDispCollideSoup = physcollision->PolysoupCreate();
		//physcollision->PolysoupAddTriangle( pDispCollideSoup, vVerts[0], vVerts[1], vVerts[2], 0 );
		//physcollision->PolysoupAddTriangle( pDispCollideSoup, vVerts[2], vVerts[3], vVerts[0], 0 );		
		//m_pWallCollideable = physcollision->ConvertPolysoupToCollide( pDispCollideSoup, false );
		//physcollision->PolysoupDestroy( pDispCollideSoup );

		Vector *pVerts[4] = { &vVerts[0], &vVerts[1], &vVerts[2], &vVerts[3]  }; //hmm, an odd conversion
		CPhysConvex *pTempConvex = physcollision->ConvexFromVerts( pVerts, 4 );
		m_pWallCollideable = physcollision->ConvertConvexToCollide( &pTempConvex, 1 );

		/*Vector *outVerts;
		int vertCount = physcollision->CreateDebugMesh( m_pWallCollideable, &outVerts );
		int triCount = vertCount / 3;
		int vert = 0;
		for ( int i = 0; i < triCount; i++ )
		{
			NDebugOverlay::Triangle( outVerts[vert], outVerts[vert+1], outVerts[vert+2], 42, 82, 190, 128, false, 20.0f );
			vert+=3;
		}
		physcollision->DestroyDebugMesh( vertCount, outVerts );*/
	}
	else
	{
		// six planes of the collideable for this wall
		float flWallPlanes[6 * 4];
		(-vecForward).CopyToArray( &flWallPlanes[0 * 4] );
		flWallPlanes[0 * 4 + 3]				= vWallStartPoint.Dot( -vecForward );

		vecForward.CopyToArray( &flWallPlanes[1 * 4] );
		flWallPlanes[1 * 4 + 3]				= vWallEndPoint.Dot( vecForward );
		
		Vector vWallPointRight				= vWallStartPoint + vecRight*WALL_PROJECTOR_THICKNESS/2;
		vecRight.CopyToArray( &flWallPlanes[2 * 4] );
		flWallPlanes[2 * 4 + 3]				= vWallPointRight.Dot( vecRight );

		Vector vWallPointLeft				= vWallStartPoint - vecRight*WALL_PROJECTOR_THICKNESS/2;
		(-vecRight).CopyToArray( &flWallPlanes[3 * 4] );
		flWallPlanes[3 * 4 + 3]				= vWallPointLeft.Dot( -vecRight );

		Vector vWallPointUp					= vWallStartPoint + vecUp*WALL_PROJECTOR_HEIGHT/2;
		vecUp.CopyToArray( &flWallPlanes[4 * 4] );
		flWallPlanes[4 * 4 + 3]				= vWallPointUp.Dot( vecUp );

		Vector vWallPointDown				= vWallStartPoint - vecUp*WALL_PROJECTOR_HEIGHT/2;
		(-vecUp).CopyToArray( &flWallPlanes[5 * 4] );
		flWallPlanes[5 * 4 + 3]				= vWallPointDown.Dot( -vecUp );

		// create a convex physcollide from the planes
		CPolyhedron *pTempPolyhedron = GeneratePolyhedronFromPlanes( flWallPlanes, 6, 0.0f );
		if ( !pTempPolyhedron )
		{
			Warning( "CProjectedWallEntity: GeneratePolyhedronFromPlanes failed! Get a save game for me!.\n" );
			Assert( 0 );
			return;
		}
		CPhysConvex *pTempConvex = physcollision->ConvexFromConvexPolyhedron( *pTempPolyhedron );
		pTempPolyhedron->Release();
		if ( !pTempConvex )
		{
			Assert( 0 );
			return;
		}

		m_pWallCollideable = physcollision->ConvertConvexToCollide( &pTempConvex, 1 );

		/*Vector *outVerts;
		int vertCount = physcollision->CreateDebugMesh( m_pWallCollideable, &outVerts );
		int triCount = vertCount / 3;
		int vert = 0;
		for ( int i = 0; i < triCount; i++ )
		{
			NDebugOverlay::Triangle( outVerts[vert], outVerts[vert+1], outVerts[vert+2], 42, 82, 190, 128, false, 20.0f );
			vert+=3;
		}
		physcollision->DestroyDebugMesh( vertCount, outVerts );*/
	}

	if ( !m_pWallCollideable )
	{
		Assert( 0 );
		return;
	}
	
	solid_t solid;
	Q_strncpy( solid.surfaceprop, HARD_LIGHT_BRIDGE_SURFACE_PROP_NAME, sizeof(solid.surfaceprop) );
	solid.params = g_PhysDefaultObjectParams;
	solid.params.pGameData = this;
	IPhysicsObject* pWallObj = PhysModelCreateCustom( this, m_pWallCollideable, vec3_origin, vec3_angle, HARD_LIGHT_BRIDGE_SURFACE_PROP_NAME, true, &solid );
	Assert ( pWallObj );
	if ( !pWallObj )
		return;

	if ( VPhysicsGetObject() )
	{
		Assert( 0 ); 
		VPhysicsDestroyObject();
	}
	
	VPhysicsSetObject( pWallObj );
	pWallObj->RecheckContactPoints( true );

	if ( !pWallObj->GetCollide() )
	{
		Assert ( 0 );
		return;
	}

	// find the bounding aabb of this collide, 
	Vector vMins, vMaxs;
	vMins = vMaxs = vec3_origin;
	physcollision->CollideGetAABB( &vMins, &vMaxs, 
				pWallObj->GetCollide(), vec3_origin, vec3_angle );
	
	Assert( vMins != vMaxs );

	m_vWorldSpace_WallMins = vMins;
	m_vWorldSpace_WallMaxs = vMaxs;

	// use that bounding area as localspace size
	{
		Vector vSetMins = vMins - vWallStartPoint;
		Vector vSetMaxs = vMaxs - vWallStartPoint;

		// use that bounding area as localspace size
		SetSize( vSetMins, vSetMaxs );

#if defined( DEBUG_WALLPROJECTION )
		Warning( "SERVER projectAABB1 %.2f %.2f %.2f  %.2f %.2f %.2f\n", XYZ( vMins ), XYZ( vMaxs ) );
		Warning( "SERVER projectAABB2 %.2f %.2f %.2f  %.2f %.2f %.2f\n", XYZ( vSetMins ), XYZ( vSetMaxs ) );
#endif
	}

	m_flLength = (vWallStartPoint - vWallEndPoint).Length();

	// Not worried about net traffic in a single player game... and we might want to make these dynamic as well soon.
	m_flWidth  = WALL_PROJECTOR_THICKNESS;
	m_flHeight = WALL_PROJECTOR_HEIGHT;

	// this is required for SOLID_CUSTOM, and will cause collision code to call into us for bounding area info
	CollisionProp()->MarkSurroundingBoundsDirty();
	CollisionProp()->MarkPartitionHandleDirty();
	CollisionProp()->UpdatePartition();

	Vector vUp, vRight;
	AngleVectors( GetAbsAngles(), NULL, &vRight, &vUp );
	m_bIsHorizontal = ( vUp.z > 0.7f || vUp.z < -0.7f ) && ( vRight.z > -0.7f && vRight.z < 0.7f );

	DisplaceObstructingEntities();

	m_nNumSegments = ceil( m_flLength/m_flSegmentLength );

	m_PaintPowers.SetCount( m_nNumSegments );
	CleansePaint();

	//Warning( "Server projecting wall (%f)   %f %f %f \n", gpGlobals->curtime, XYZ( GetStartPoint() ) );
}

void CProjectedWallEntity::CleanupWall( void )
{
	if ( VPhysicsGetObject() )
	{
		CPhysicsShadowClone::NotifyDestroy( VPhysicsGetObject(), this );
		VPhysicsDestroyObject();
	}

	if ( m_pWallCollideable )
	{
		CPhysicsShadowClone::NotifyDestroy( m_pWallCollideable, this );
		physenv->DestroyCollideOnDeadObjectFlush( m_pWallCollideable );
		m_pWallCollideable = NULL;
	}

	m_vWorldSpace_WallMaxs = m_vWorldSpace_WallMins = vec3_origin;
	m_flLength = m_flWidth = m_flHeight = 0.0f;
	m_hHitPortal = NULL;
}


void CProjectedWallEntity::GetProjectionExtents( Vector &outMins, Vector &outMaxs )
{
	// currently only use 50% width of the box to trace if we are able to project the wall
	GetExtents( outMins, outMaxs, 0.5f );
}






bool CProjectedWallEntity::CreateVPhysics( void )
{
	ProjectWall();
	return true;
}

// Custom collision handler
bool CProjectedWallEntity::TestCollision( const Ray_t& ray, unsigned int mask, trace_t& trace )
{
	if ( !m_pWallCollideable )
	{
		// this is a valid situation when the initial wall creation trace fires... 
		// not a bug because we don't want that trace to hit ourselves anyway.
		return false;
	}

	physcollision->TraceBox( ray, mask, NULL, m_pWallCollideable, vec3_origin, vec3_angle, &trace );

	// Fill in the surface properties. The engine trace doesn't do this for custom traces.
	trace.surface.name = HARD_LIGHT_BRIDGE_SURFACE_PROP_NAME;
	trace.surface.flags = 0;
	trace.surface.surfaceProps = s_HardLightBridgeSurfaceProps;

	return trace.DidHit();
}

// Custom bounding area
void CProjectedWallEntity::ComputeWorldSpaceSurroundingBox( Vector *pWorldMins, Vector *pWorldMaxs )
{
	Vector vMins = m_vWorldSpace_WallMins;
	Vector vMaxs = m_vWorldSpace_WallMaxs;
	ASSERT_COORD( vMins );
	ASSERT_COORD( vMaxs );
	Assert ( vMins != vMaxs );

	*pWorldMins = vMins;
	*pWorldMaxs = vMaxs;
}


void CProjectedWallEntity::DrawWallBoundsHighlight( void )
{
	Assert( m_pWallCollideable );
	if ( !m_pWallCollideable )
		return;

	Vector *outVerts;
	int vertCount = physcollision->CreateDebugMesh( m_pWallCollideable, &outVerts );
	int triCount = vertCount / 3;
	int vert = 0;
	for ( int i = 0; i < triCount; i++ )
	{
		NDebugOverlay::Triangle( outVerts[vert], outVerts[vert+1], outVerts[vert+2], 42, 82, 190, 128, false, 0.5f );
		vert+=3;
	}
	physcollision->DestroyDebugMesh( vertCount, outVerts );
}

void CProjectedWallEntity::NotifyPortalEvent( PortalEvent_t nEventType, CPortal_Base2D *pNotifier )
{
	// Stop listening if the portal is linked to the bridge
	if ( nEventType == PORTALEVENT_LINKED )
	{
		pNotifier->RemovePortalEventListener( this );
		//m_hHitPortal = NULL;
	}
}


// Get a handle to the source portal and network it to the client for wall coloring
void CProjectedWallEntity::SetSourcePortal( CPortal_Base2D *pPortal )
{
	if ( ( pPortal && DidRedirectionPortalMove( pPortal ) ) || ( pPortal == NULL && GetSourcePortal() != NULL ) )
	{
		m_flParticleUpdateTime = gpGlobals->curtime + WALL_PARTICLE_DELAY;
	}

	m_hColorPortal = pPortal;
	BaseClass::SetSourcePortal( pPortal );
}

void CProjectedWallEntity::SetHitPortal( CPortal_Base2D *pPortal )
{
	if ( ( pPortal && DidRedirectionPortalMove( pPortal ) ) || ( pPortal == NULL && GetHitPortal() != NULL ) )
	{
		m_flParticleUpdateTime = gpGlobals->curtime + WALL_PARTICLE_DELAY;
	}

	BaseClass::SetHitPortal( pPortal );
}


//-----------------------------------------------------------------------------
// Purpose: Sending wall paint event to client
//-----------------------------------------------------------------------------
class CTEWallPaintedEvent : public CBaseTempEntity
{
public:
	DECLARE_CLASS( CTEWallPaintedEvent, CBaseTempEntity );
	DECLARE_SERVERCLASS();

	CTEWallPaintedEvent( const char* name ) : CBaseTempEntity( name ) {}

public:
	CNetworkHandle( CBaseEntity, m_hEntity );
	CNetworkVar( int, m_colorIndex );
	CNetworkVar( int, m_nSegment );
};

IMPLEMENT_SERVERCLASS_ST_NOBASE( CTEWallPaintedEvent, DT_TEWallPaintedEvent )
SendPropEHandle( SENDINFO( m_hEntity ) ),
SendPropInt( SENDINFO( m_colorIndex ) ),
SendPropInt( SENDINFO( m_nSegment ) ),
END_SEND_TABLE()

static CTEWallPaintedEvent g_TEWallPaintedEvent( "WallPaintedEvent" );

void WallPainted( int colorIndex, int nSegment, CBaseEntity *pWall )
{
	CRecipientFilter filter;
	filter.AddAllPlayers();

	g_TEWallPaintedEvent.m_hEntity = pWall;
	g_TEWallPaintedEvent.m_colorIndex = colorIndex;
	g_TEWallPaintedEvent.m_nSegment = nSegment;
	g_TEWallPaintedEvent.Create( filter, 0 );
}

bool CProjectedWallEntity::IsWallPainted( const Vector &vecPosition ) const
{
	// Explicitly call CProjectedWallEntity's override to avoid vf lookup.
	return CProjectedWallEntity::GetPaintPowerAtPoint( vecPosition ) != NO_POWER;
}


int CProjectedWallEntity::GetNumSegments( void ) const
{
	return m_nNumSegments;
}

float CProjectedWallEntity::GetSegmentLength( void ) const
{
	return m_flSegmentLength;
}

PaintPowerType CProjectedWallEntity::GetPaintPowerAtSegment( int i ) const
{
	return m_PaintPowers[ i ];
}

CProjectedWallEntity * CProjectedWallEntity::CreateNewInstance( void )
{
	return (CProjectedWallEntity*)CreateEntityByName( "projected_wall_entity" );
}

CBaseProjectedEntity * CProjectedWallEntity::CreateNewProjectedEntity( void )
{
	return CreateNewInstance();
}


//-----------------------------------------------------------------------------
// Purpose: Create a single placement helper at the endpoint of a projected ent.
// overwritten from base to handle a special case with horizontal walls
//-----------------------------------------------------------------------------
void CProjectedWallEntity::PlacePlacementHelper( CInfoPlacementHelper *pHelper )
{
	float flZOffset = ( IsHorizontal() ) ? 32.0f : 0.0f;
	Vector vecPosition = GetEndPoint() + Vector( 0, 0, flZOffset );
	if ( pHelper != NULL )
	{
		pHelper->SetAbsOrigin( vecPosition );
		pHelper->KeyValue( "radius", "52" );
		pHelper->KeyValue( "force_placement", "1" );
		pHelper->SetOwnerEntity( this );
	}
}


void CProjectedWallEntity::OnPreProjected( void )
{
	CheckForSettledReflectorCubes();
}


void CProjectedWallEntity::OnProjected( void )
{
	BaseClass::OnProjected();
	ProjectWall();

	m_flParticleUpdateTime = gpGlobals->curtime + WALL_PARTICLE_DELAY;
}
