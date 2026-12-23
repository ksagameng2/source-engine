//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Procedurally generate Portal2 puzzles
//
//=====================================================================================//

#include "cbase.h"
#include "eventqueue.h"
#include "fmtstr.h"
#include "prop_weightedcube.h"
#include "prop_portal_shared.h"
#include "portal_procedural_generator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( portal_procedural_generator, CProceduralGenerator );

ConVar procedural_generator_debug( "procedural_generator_debug", "0", FCVAR_GAMEDLL | FCVAR_CHEAT );

// much more interesting puzzles when everything is at the same height, since you can't tell which relay is for which segment
ConVar procedural_generator_laser_catcher_at_same_height( "procedural_generator_laser_catcher_at_same_height", "1", FCVAR_GAMEDLL | FCVAR_CHEAT );
ConVar procedural_generator_laser_catcher_at_different_height( "procedural_generator_laser_catcher_at_different_height", "0", FCVAR_GAMEDLL | FCVAR_CHEAT );

#define CELL_SIZE 128.0f		// size of a "wall" block
#define HALF_CELL_SIZE 64.0f

static Vector s_MapOrigin( -256.0f, -256.0f, -128.0f );	// SW floor corner

enum SurfaceType
{
	SURFACE_INVALID = 0,
	SURFACE_NORTH_WALL,
	SURFACE_SOUTH_WALL,
	SURFACE_EAST_WALL,
	SURFACE_WEST_WALL,
	SURFACE_CEILING,
	SURFACE_FLOOR
};

Vector SurfaceToNormal( int surface )
{
	switch( surface )
	{
	case SURFACE_NORTH_WALL:
		return Vector( 0.0f, -1.0f, 0.0f );

	case SURFACE_SOUTH_WALL:
		return Vector( 0.0f, 1.0f, 0.0f );

	case SURFACE_EAST_WALL:
		return Vector( -1.0f, 0.0f, 0.0f );

	case SURFACE_WEST_WALL:
		return Vector( 1.0f, 0.0f, 0.0f );

	case SURFACE_CEILING:
		return Vector( 0.0f, 0.0f, -1.0f );

	case SURFACE_FLOOR:
	default:
		return Vector( 0.0f, 0.0f, 1.0f );
	}
}


//-------------------------------------------------------------------------------------
template < typename T >
void ShuffleVector( CUtlVector< T > *vector )
{
	for( int i = vector->Count()-1; i > 0; --i )
	{
		int which = RandomInt( 0, i );
		T tmp = vector->Element( which );
		vector->Element( which ) = vector->Element( i );
		vector->Element( i ) = tmp;
	}
}


//-------------------------------------------------------------------------------------
Vector ReflectVector( const Vector &in, const Vector &normal )
{
	return in - 2.0f * DotProduct( in, normal ) * normal;
}


//-------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------
struct CellInfo
{
	int m_cellX, m_cellY, m_cellZ;
	SurfaceType m_surface;
	bool m_isPortalable;

	Vector GetWorldPosition( void ) const;	// return world position of center of surface
	Vector GetNormal( void ) const;
	void SetPortalSurface( bool isEnabled );
};


//-------------------------------------------------------------------------------------
Vector CellInfo::GetWorldPosition( void ) const
{
	switch( m_surface )
	{
	case SURFACE_NORTH_WALL:
		return s_MapOrigin + Vector( m_cellX * CELL_SIZE + HALF_CELL_SIZE, m_cellY * CELL_SIZE + CELL_SIZE, m_cellZ * CELL_SIZE + HALF_CELL_SIZE );

	case SURFACE_SOUTH_WALL:
		return s_MapOrigin + Vector( m_cellX * CELL_SIZE + HALF_CELL_SIZE, m_cellY * CELL_SIZE, m_cellZ * CELL_SIZE + HALF_CELL_SIZE );

	case SURFACE_EAST_WALL:
		return s_MapOrigin + Vector( m_cellX * CELL_SIZE + CELL_SIZE, m_cellY * CELL_SIZE + HALF_CELL_SIZE, m_cellZ * CELL_SIZE + HALF_CELL_SIZE );

	case SURFACE_WEST_WALL:
		return s_MapOrigin + Vector( m_cellX * CELL_SIZE, m_cellY * CELL_SIZE + HALF_CELL_SIZE, m_cellZ * CELL_SIZE + HALF_CELL_SIZE );

	case SURFACE_CEILING:
		return s_MapOrigin + Vector( m_cellX * CELL_SIZE + HALF_CELL_SIZE, m_cellY * CELL_SIZE + HALF_CELL_SIZE, m_cellZ * CELL_SIZE + CELL_SIZE );

	case SURFACE_FLOOR:
		return s_MapOrigin + Vector( m_cellX * CELL_SIZE + HALF_CELL_SIZE, m_cellY * CELL_SIZE + HALF_CELL_SIZE, m_cellZ * CELL_SIZE );
	}

	return Vector( 0, 0, 0 );
}


//-------------------------------------------------------------------------------------
Vector CellInfo::GetNormal( void ) const
{
	switch( m_surface )
	{
	case SURFACE_NORTH_WALL:
		return Vector( 0.0f, -1.0f, 0.0f );

	case SURFACE_SOUTH_WALL:
		return Vector( 0.0f, 1.0f, 0.0f );

	case SURFACE_EAST_WALL:
		return Vector( -1.0f, 0.0f, 0.0f );

	case SURFACE_WEST_WALL:
		return Vector( 1.0f, 0.0f, 0.0f );

	case SURFACE_CEILING:
		return Vector( 0.0f, 0.0f, -1.0f );

	case SURFACE_FLOOR:
		return Vector( 0.0f, 0.0f, 1.0f );
	}

	return Vector( 0, 0, 0 );
}


//-------------------------------------------------------------------------------------
void CellInfo::SetPortalSurface( bool isEnabled )
{
	if ( !m_isPortalable )
		return;

	const char *side = ( m_cellX < 3 && m_cellZ != 1 ) ? "w" : "e";
	const char *surface = "";
	int index=0;

	switch( m_surface )
	{
	case SURFACE_NORTH_WALL:	
		surface = "n";

		if ( m_cellZ == 1 )
		{
			index = m_cellX+1;
		}
		else if ( m_cellX < 3 )
		{
			// westside
			index = m_cellX+1;
		}
		else
		{
			// eastside
			index = m_cellX-5;
		}
		break;

	case SURFACE_SOUTH_WALL:	
		surface = "s"; 

		if ( m_cellZ == 1 )
		{
			index = m_cellX+1;
		}
		else if ( m_cellX < 3 )
		{
			// westside
			index = m_cellX+1;
		}
		else
		{
			// eastside
			index = m_cellX-5;
		}
		break;

	case SURFACE_EAST_WALL:		
		surface = "e"; 
		index = 5-m_cellY;
		break;

	case SURFACE_WEST_WALL:		
		surface = "w"; 
		index = 5-m_cellY;
		break;

	case SURFACE_CEILING:		
		surface = "c";
		if ( m_cellX < 3 )
		{
			// westside
			index = m_cellX + (4-m_cellY)*3 + 1;
		}
		else
		{
			// eastside
			index = m_cellX-6 + (4-m_cellY)*3 + 1;
		}
		break;
	}

	// event queue needs a persistent string...
	CFmtStr *targetName = new CFmtStr( "%s_%s_%d-%s", side, surface, index, isEnabled ? "enable_white" : "enable_black" );

	const char *action = "trigger";
	variant_t value;
	int delay = 0;

	DevMsg( "Triggering portal wall '%s'...\n", targetName->Access() );

	g_EventQueue.AddEvent( targetName->Access(), action, value, delay, NULL, NULL );
}


//-------------------------------------------------------------------------------------
/*
 * The test map represented in cellular form
 */
static CellInfo cellMap[] = 
{
	// westside floor
	{ 0, 0, 0, SURFACE_FLOOR, false }, { 1, 0, 0, SURFACE_FLOOR, false }, { 2, 0, 0, SURFACE_FLOOR, false },
	{ 0, 1, 0, SURFACE_FLOOR, false }, { 1, 1, 0, SURFACE_FLOOR, false }, { 2, 1, 0, SURFACE_FLOOR, false },
	{ 0, 2, 0, SURFACE_FLOOR, false }, { 1, 2, 0, SURFACE_FLOOR, false }, { 2, 2, 0, SURFACE_FLOOR, false },
	{ 0, 3, 0, SURFACE_FLOOR, false }, { 1, 3, 0, SURFACE_FLOOR, false }, { 2, 3, 0, SURFACE_FLOOR, false },
	{ 0, 4, 0, SURFACE_FLOOR, false }, { 1, 4, 0, SURFACE_FLOOR, false }, { 2, 4, 0, SURFACE_FLOOR, false },

	// westside north wall
	{ 0, 4, 0, SURFACE_NORTH_WALL, true }, { 1, 4, 0, SURFACE_NORTH_WALL, true }, { 2, 4, 0, SURFACE_NORTH_WALL, true },
	// this row owned by eastside north wall
	{ 0, 4, 2, SURFACE_NORTH_WALL, false }, { 1, 4, 2, SURFACE_NORTH_WALL, false }, { 2, 4, 2, SURFACE_NORTH_WALL, false },

	// westside west wall
	{ 0, 0, 0, SURFACE_WEST_WALL, true }, { 0, 1, 0, SURFACE_WEST_WALL, true }, { 0, 2, 0, SURFACE_WEST_WALL, true }, { 0, 3, 0, SURFACE_WEST_WALL, true }, { 0, 4, 0, SURFACE_WEST_WALL, true },
	{ 0, 0, 1, SURFACE_WEST_WALL, false }, { 0, 1, 1, SURFACE_WEST_WALL, false }, { 0, 2, 1, SURFACE_WEST_WALL, false }, { 0, 3, 1, SURFACE_WEST_WALL, false }, { 0, 4, 1, SURFACE_WEST_WALL, false },
	{ 0, 0, 2, SURFACE_WEST_WALL, false }, { 0, 1, 2, SURFACE_WEST_WALL, false }, { 0, 2, 2, SURFACE_WEST_WALL, false }, { 0, 3, 2, SURFACE_WEST_WALL, false }, { 0, 4, 2, SURFACE_WEST_WALL, false },

	// westside south wall
	{ 0, 0, 0, SURFACE_SOUTH_WALL, true }, { 1, 0, 0, SURFACE_SOUTH_WALL, true }, { 2, 0, 0, SURFACE_SOUTH_WALL, true },
	// this row owned by eastside south wall
	{ 0, 0, 2, SURFACE_SOUTH_WALL, false }, { 1, 0, 2, SURFACE_SOUTH_WALL, false }, { 2, 0, 2, SURFACE_SOUTH_WALL, false },

	// westside ceiling
	{ 0, 0, 2, SURFACE_CEILING, true }, { 1, 0, 2, SURFACE_CEILING, true }, { 2, 0, 2, SURFACE_CEILING, true },
	{ 0, 1, 2, SURFACE_CEILING, true }, { 1, 1, 2, SURFACE_CEILING, true }, { 2, 1, 2, SURFACE_CEILING, true },
	{ 0, 2, 2, SURFACE_CEILING, true }, { 1, 2, 2, SURFACE_CEILING, true }, { 2, 2, 2, SURFACE_CEILING, true },
	{ 0, 3, 2, SURFACE_CEILING, true }, { 1, 3, 2, SURFACE_CEILING, true }, { 2, 3, 2, SURFACE_CEILING, true },
	{ 0, 4, 2, SURFACE_CEILING, true }, { 1, 4, 2, SURFACE_CEILING, true }, { 2, 4, 2, SURFACE_CEILING, true },

	// eastside floor
	{ 6, 0, 1, SURFACE_FLOOR, false }, { 7, 0, 1, SURFACE_FLOOR, false }, { 8, 0, 1, SURFACE_FLOOR, false },
	{ 6, 1, 1, SURFACE_FLOOR, false }, { 7, 1, 1, SURFACE_FLOOR, false }, { 8, 1, 1, SURFACE_FLOOR, false },
	{ 6, 2, 1, SURFACE_FLOOR, false }, { 7, 2, 1, SURFACE_FLOOR, false }, { 8, 2, 1, SURFACE_FLOOR, false },
	{ 6, 3, 1, SURFACE_FLOOR, false }, { 7, 3, 1, SURFACE_FLOOR, false }, { 8, 3, 1, SURFACE_FLOOR, false },
	{ 6, 4, 1, SURFACE_FLOOR, false }, { 7, 4, 1, SURFACE_FLOOR, false }, { 8, 4, 1, SURFACE_FLOOR, false },

	// eastside north wall
	{ 0, 4, 1, SURFACE_NORTH_WALL, true }, { 1, 4, 1, SURFACE_NORTH_WALL, true }, { 2, 4, 1, SURFACE_NORTH_WALL, true }, { 3, 4, 1, SURFACE_NORTH_WALL, true }, { 4, 4, 1, SURFACE_NORTH_WALL, true }, { 5, 4, 1, SURFACE_NORTH_WALL, true }, { 6, 4, 1, SURFACE_NORTH_WALL, true }, { 7, 4, 1, SURFACE_NORTH_WALL, true }, { 8, 4, 1, SURFACE_NORTH_WALL, true },
	{ 6, 4, 2, SURFACE_NORTH_WALL, false }, { 7, 4, 2, SURFACE_NORTH_WALL, false }, { 8, 4, 2, SURFACE_NORTH_WALL, false },

	// eastside east wall
	{ 8, 0, 1, SURFACE_EAST_WALL, true }, { 8, 1, 1, SURFACE_EAST_WALL, true }, { 8, 2, 1, SURFACE_EAST_WALL, true }, { 8, 3, 1, SURFACE_EAST_WALL, true }, { 8, 4, 1, SURFACE_EAST_WALL, true },
	{ 8, 0, 2, SURFACE_EAST_WALL, false }, { 8, 1, 2, SURFACE_EAST_WALL, false }, { 8, 2, 2, SURFACE_EAST_WALL, false }, { 8, 3, 2, SURFACE_EAST_WALL, false }, { 8, 4, 2, SURFACE_EAST_WALL, false },

	// eastside south wall
	{ 0, 0, 1, SURFACE_SOUTH_WALL, true }, { 1, 0, 1, SURFACE_SOUTH_WALL, true }, { 2, 0, 1, SURFACE_SOUTH_WALL, true }, { 3, 0, 1, SURFACE_SOUTH_WALL, true }, { 4, 0, 1, SURFACE_SOUTH_WALL, true }, { 5, 0, 1, SURFACE_SOUTH_WALL, true }, { 6, 0, 1, SURFACE_SOUTH_WALL, true }, { 7, 0, 1, SURFACE_SOUTH_WALL, true }, { 8, 0, 1, SURFACE_SOUTH_WALL, true },
	{ 6, 0, 2, SURFACE_SOUTH_WALL, false }, { 7, 0, 2, SURFACE_SOUTH_WALL, false }, { 8, 0, 2, SURFACE_SOUTH_WALL, false },

	// eastside ledge
	{ 5, 0, 0, SURFACE_EAST_WALL, false }, { 5, 1, 0, SURFACE_EAST_WALL, false }, { 5, 2, 0, SURFACE_EAST_WALL, false }, { 5, 3, 0, SURFACE_EAST_WALL, false }, { 5, 4, 0, SURFACE_EAST_WALL, false },

	// eastside ceiling
	{ 6, 0, 2, SURFACE_CEILING, true }, { 7, 0, 2, SURFACE_CEILING, true }, { 8, 0, 2, SURFACE_CEILING, true },
	{ 6, 1, 2, SURFACE_CEILING, true }, { 7, 1, 2, SURFACE_CEILING, true }, { 8, 1, 2, SURFACE_CEILING, true },
	{ 6, 2, 2, SURFACE_CEILING, true }, { 7, 2, 2, SURFACE_CEILING, true }, { 8, 2, 2, SURFACE_CEILING, true },
	{ 6, 3, 2, SURFACE_CEILING, true }, { 7, 3, 2, SURFACE_CEILING, true }, { 8, 3, 2, SURFACE_CEILING, true },
	{ 6, 4, 2, SURFACE_CEILING, true }, { 7, 4, 2, SURFACE_CEILING, true }, { 8, 4, 2, SURFACE_CEILING, true },

	{ 0, 0, 0, SURFACE_INVALID, false }
};


//-------------------------------------------------------------------------------------
CProceduralGenerator::CProceduralGenerator()
{
	Reset();
}


//-------------------------------------------------------------------------------------
CProceduralGenerator::~CProceduralGenerator()
{
}


//-------------------------------------------------------------------------------------
void CProceduralGenerator::Reset( void )
{
	m_isValid = false;
	m_laserThruCubeSpot = vec3_origin;
	m_laserEmitterSpot = vec3_origin;
	m_laserEmitterDirection = vec3_origin;
	m_reflectedLaserDirection = vec3_origin;
	m_intoPortalSpot = vec3_origin;
	m_exitPortalSpot = vec3_origin;
	m_exitPortalLaserDirection = vec3_origin;
	m_laserCatcherSpot = vec3_origin;
	m_laserCatcherDirection = vec3_origin;

	m_laserEmitter = NULL;
	m_laserCatcher = NULL;
	m_firstRelay = NULL;
	m_secondRelay = NULL;

	m_reflectorCubeCell = NULL;
	m_laserEmitterImpactCell = NULL;
	m_enterPortalCell = NULL;
	m_exitPortalCell = NULL;
	m_firstRelayCell = NULL;
	m_secondRelayCell = NULL;

	CBaseEntity *entity = NULL;
	while( ( entity = gEntList.FindEntityByClassname( entity, "env_portal_laser" ) ) != NULL )
	{
		UTIL_Remove( entity );
	}

	entity = NULL;
	while( ( entity = gEntList.FindEntityByClassname( entity, "prop_laser_catcher" ) ) != NULL )
	{
		UTIL_Remove( entity );
	}

	entity = NULL;
	while( ( entity = gEntList.FindEntityByClassname( entity, "prop_weighted_cube" ) ) != NULL )
	{
		UTIL_Remove( entity );
	}

	entity = NULL;
	while( ( entity = gEntList.FindEntityByClassname( entity, "prop_laser_relay" ) ) != NULL )
	{
		UTIL_Remove( entity );
	}
	
	for( int i=0; cellMap[i].m_surface != SURFACE_INVALID; ++i )
	{
		cellMap[i].SetPortalSurface( true );
	}

	// remove existing portals
	int count = CProp_Portal_Shared::AllPortals.Count();
	if ( count > 0 )
	{
		CProp_Portal **pPortals = CProp_Portal_Shared::AllPortals.Base();
		for( int p = 0; p < count; ++p )
		{
			if ( pPortals[p]->IsActive() )
			{
				pPortals[p]->DoFizzleEffect( PORTAL_FIZZLE_KILLED, false );
				pPortals[p]->Fizzle();
			}
		}
	}
}


//-------------------------------------------------------------------------------------
CellInfo *CProceduralGenerator::TraceToCell( const trace_t &result ) const
{
	int resultCellX = ( result.endpos.x - s_MapOrigin.x ) / CELL_SIZE;
	int resultCellY = ( result.endpos.y - s_MapOrigin.y ) / CELL_SIZE;
	int resultCellZ = ( result.endpos.z - s_MapOrigin.z ) / CELL_SIZE;

	for( int i=0; cellMap[i].m_surface != SURFACE_INVALID; ++i )
	{
		if ( DotProduct( cellMap[i].GetNormal(), result.plane.normal ) > 0.9f )
		{
			// normals match
			if ( resultCellX == cellMap[i].m_cellX &&
				 resultCellY == cellMap[i].m_cellY &&
				 resultCellZ == cellMap[i].m_cellZ )
			{
				return &cellMap[i];
			}
		}
	}

	return NULL;
}


//-------------------------------------------------------------------------------------
void CProceduralGenerator::Spawn( void )
{
	BaseClass::Spawn();

	// delete entities from prior run
	Reset();

	CUtlVector< CellInfo * > cellVector;
	CUtlVector< CellInfo * > portalSurfaceVector;

	int i;
	for( i=0; cellMap[i].m_surface != SURFACE_INVALID; ++i )
	{
		cellVector.AddToTail( &cellMap[i] );

		if ( cellMap[i].m_isPortalable )
		{
			portalSurfaceVector.AddToTail( &cellMap[i] );
		}
	}

	ShuffleVector( &cellVector );
	ShuffleVector( &portalSurfaceVector );

	m_reflectorCubeCell = NULL;
	for( i=0; i<cellVector.Count(); ++i )
	{
		if ( cellVector[i]->m_surface == SURFACE_FLOOR )
		{
			m_reflectorCubeCell = cellVector[i];
			break;
		}
	}

	if ( !m_reflectorCubeCell )
	{
		Warning( "Can't place reflector cube - no floor surfaces found!\n" );
		return;
	}

	// since the chosen cube cell is a floor cell, we need to move up to the laser's height
	m_laserThruCubeSpot = m_reflectorCubeCell->GetWorldPosition();
	m_laserThruCubeSpot.z += CELL_SIZE/4.0f;


	// laser emitter must pass through at least one ground-level cell so the reflector cube can be used
	// (since portaling a laser directly is not as interesting)
	CUtlVector< SurfaceType > potentialEmitterSurfaceVector;
	potentialEmitterSurfaceVector.AddToTail( SURFACE_NORTH_WALL );
	potentialEmitterSurfaceVector.AddToTail( SURFACE_SOUTH_WALL );
	potentialEmitterSurfaceVector.AddToTail( SURFACE_EAST_WALL );
	potentialEmitterSurfaceVector.AddToTail( SURFACE_WEST_WALL );
	potentialEmitterSurfaceVector.AddToTail( SURFACE_CEILING );

	ShuffleVector( &potentialEmitterSurfaceVector );

	int s;
	trace_t result;

	for( s=0; s<potentialEmitterSurfaceVector.Count(); ++s )
	{
		int emitSurface = potentialEmitterSurfaceVector[s];

		m_laserEmitterDirection = SurfaceToNormal( emitSurface );

		UTIL_TraceLine( m_laserThruCubeSpot, m_laserThruCubeSpot - 9999.9f * m_laserEmitterDirection, MASK_OPAQUE, NULL, COLLISION_GROUP_NONE, &result );

		m_laserEmitterSpot = result.endpos;

		const float minSeparationBetweenCubeAndEmitter = 1.5f * CELL_SIZE;
		if ( ( m_laserEmitterSpot - m_laserThruCubeSpot ).IsLengthLessThan( minSeparationBetweenCubeAndEmitter ) )
		{
			// laser emitter too close to reflector cube
			continue;
		}

		m_laserEmitter = CreateEntityByName( "env_portal_laser" );
		if ( m_laserEmitter )
		{
			m_laserEmitter->SetAbsOrigin( m_laserEmitterSpot );

			QAngle angles;
			VectorAngles( m_laserEmitterDirection, angles );
			m_laserEmitter->SetAbsAngles( angles );

			DispatchSpawn( m_laserEmitter );

			break;
		}
	}

	if ( s == potentialEmitterSurfaceVector.Count() )
	{
		Warning( "Couldn't find good spot for laser emitter!\n" );
		return;
	}

	// make sure wall where laser emitter hits isn't portalable to force interesting puzzle
	UTIL_TraceLine( m_laserEmitterSpot, m_laserEmitterSpot + 9999.9 * m_laserEmitterDirection, MASK_OPAQUE, NULL, COLLISION_GROUP_NONE, &result );
	m_laserEmitterImpactCell = TraceToCell( result );
	if ( m_laserEmitterImpactCell )
	{
		m_laserEmitterImpactCell->SetPortalSurface( false );
	}

	// collect floor cells where a relay can sit on same level as reflector
	CUtlVector< CellInfo * > firstRelayCellVector;
	for( i=0; i<cellVector.Count(); ++i )
	{
		if ( cellVector[i]->m_surface == SURFACE_FLOOR && 
			 cellVector[i]->m_cellZ == m_reflectorCubeCell->m_cellZ &&
			 cellVector[i] != m_reflectorCubeCell )
		{
			firstRelayCellVector.AddToTail( cellVector[i] );
		}
	}

	// pick a spot for the first laser relay
	ShuffleVector( &firstRelayCellVector );

	Vector firstRelaySpot = vec3_origin;
	m_reflectedLaserDirection = vec3_origin;
	m_enterPortalCell = NULL;
	m_firstRelayCell = NULL;

	for( i=0; i<firstRelayCellVector.Count(); ++i )
	{
		m_firstRelayCell = firstRelayCellVector[i];
		firstRelaySpot = m_firstRelayCell->GetWorldPosition();
		
		// make sure relay is not along initial laser line
		float rangeToLaser = CalcDistanceToLine( firstRelaySpot, m_laserEmitterSpot, m_laserThruCubeSpot );
		if ( rangeToLaser < CELL_SIZE/2.0f )
		{
			// in laser path - try again
			continue;
		}

		// don't put relay directly on top of cube
		if ( m_firstRelayCell == m_reflectorCubeCell )
		{
			continue;
		}

		// find where laser will hit after it goes thru relay
		m_reflectedLaserDirection = firstRelaySpot - m_laserThruCubeSpot;
		m_reflectedLaserDirection.z = 0.0f;
		m_reflectedLaserDirection.NormalizeInPlace();

		UTIL_TraceLine( m_laserThruCubeSpot, m_laserThruCubeSpot + 9999.9 * m_reflectedLaserDirection, MASK_OPAQUE, NULL, COLLISION_GROUP_NONE, &result );

		// where ray hits wall is where entrance portal of solution must be
		m_enterPortalCell = TraceToCell( result );

		if ( m_enterPortalCell && m_enterPortalCell->m_isPortalable )
		{
			// laser hit a wall that can take a portal - keep it
			break;
		}
	}

	if ( !m_enterPortalCell || !m_enterPortalCell->m_isPortalable )
	{
		Warning( "Can't position first relay!\n" );
		return;
	}

	m_enterPortalCell->SetPortalSurface( true );

	m_intoPortalSpot = result.endpos;

	Vector normal = m_enterPortalCell->GetNormal();
	float intoPortalRayNormal = DotProduct( normal, m_reflectedLaserDirection );

	Vector up( 0, 0, 1.0f );
	float intoPortalRayUp = DotProduct( up, m_reflectedLaserDirection );

	Vector side = CrossProduct( up, normal );
	float intoPortalRaySide = DotProduct( side, m_reflectedLaserDirection );

	if ( procedural_generator_debug.GetBool() )
	{
		NDebugOverlay::Cross( result.endpos, 5.0f, 0, 255, 0, true, 9999.9f );
		NDebugOverlay::Line( result.endpos, result.endpos + 20.0f * result.plane.normal, 255, 0, 255, true, 9999.9f );

		NDebugOverlay::Line( m_laserThruCubeSpot, result.endpos, 255, 0, 255, true, 9999.9f );
	}

	m_firstRelay = CreateEntityByName( "prop_laser_relay" );
	if ( m_firstRelay )
	{
		m_firstRelay->SetAbsOrigin( firstRelaySpot );
		DispatchSpawn( m_firstRelay );
	}

	// for now, restrict m_laserCatcher to walls - no floor or ceiling

	// pick outgoing portal surface
	m_exitPortalCell = NULL;
	for( i=0; i<portalSurfaceVector.Count(); ++i )
	{
		if ( procedural_generator_laser_catcher_at_different_height.GetBool() &&
			 portalSurfaceVector[i]->m_cellZ == m_reflectorCubeCell->m_cellZ )
		{
			continue;
		}

		if ( procedural_generator_laser_catcher_at_same_height.GetBool() &&
			 portalSurfaceVector[i]->m_cellZ != m_reflectorCubeCell->m_cellZ )
		{
			continue;
		}

		// can't be too close to entrance portal on the same wall
		const float minPortalSeparationRange = CELL_SIZE/2.0f;
		if ( m_enterPortalCell->m_surface == portalSurfaceVector[i]->m_surface &&
			 ( m_enterPortalCell->GetWorldPosition() - portalSurfaceVector[i]->GetWorldPosition() ).IsLengthLessThan( minPortalSeparationRange ) )
		{
			continue;
		}

		if ( portalSurfaceVector[i]->m_surface != SURFACE_CEILING && 
			 portalSurfaceVector[i]->m_surface != SURFACE_FLOOR )
		{
			m_exitPortalCell = portalSurfaceVector[i];
			m_exitPortalSpot = m_exitPortalCell->GetWorldPosition();

			normal = m_exitPortalCell->GetNormal();
			side = CrossProduct( up, normal );
			m_exitPortalLaserDirection = ( -intoPortalRayNormal * m_exitPortalCell->GetNormal() ) + ( intoPortalRayUp * up ) + ( -intoPortalRaySide * side );

			UTIL_TraceLine( m_exitPortalSpot + 25.0f * m_exitPortalLaserDirection, m_exitPortalSpot + 9999.9 * m_exitPortalLaserDirection, MASK_OPAQUE, NULL, COLLISION_GROUP_NONE, &result );

			m_laserCatcherSpot = result.endpos;
			m_laserCatcherDirection = result.plane.normal;

			// make sure we don't put the catcher on top of a necessary portal surface
			CellInfo *laserCatcherCell = TraceToCell( result );
			if ( laserCatcherCell != m_enterPortalCell )
			{
				// make sure we don't put the catcher on top of the emitter
				if ( ( m_laserCatcherSpot - m_laserEmitterSpot ).IsLengthGreaterThan( CELL_SIZE/2.0f ) )
				{
					// make sure we don't put the exit portal on top of the emitter
					if ( ( m_laserEmitterSpot - m_exitPortalSpot ).IsLengthGreaterThan( CELL_SIZE/2.0f ) )
					{
						break;
					}
				}
			}
		}
	}

	if ( !m_exitPortalCell )
	{
		Warning( "Can't find valid outgoing portal cell!\n" );
		return;
	}

	m_exitPortalCell->SetPortalSurface( true );

	m_laserCatcher = CreateEntityByName( "prop_laser_catcher" );
	if ( m_laserCatcher )
	{
		m_laserCatcher->SetAbsOrigin( m_laserCatcherSpot - Vector( 0, 0, CELL_SIZE/4.0f ) );

		QAngle angles;
		VectorAngles( m_laserCatcherDirection, angles );
		m_laserCatcher->SetAbsAngles( angles );

		DispatchSpawn( m_laserCatcher );

		// m_laserCatcher->SetModel( "models/props/laser_catcher_center.mdl" );
	}

	// make sure wall directly across from laser catcher is not portalable to force interesting puzzle
	UTIL_TraceLine( m_laserCatcherSpot, m_laserCatcherSpot + 9999.9 * m_laserCatcherDirection, MASK_OPAQUE, NULL, COLLISION_GROUP_NONE, &result );
	CellInfo *laserCatcherOppositeCell = TraceToCell( result );
	if ( laserCatcherOppositeCell && laserCatcherOppositeCell != m_exitPortalCell )
	{
		laserCatcherOppositeCell->SetPortalSurface( false );
	}

	// add a 2nd relay along catcher laser segment
	for( int retry=0; retry<1000; ++retry )
	{
		float t = RandomFloat( 0.0f, 1.0f );
		Vector secondRelaySpot = m_exitPortalSpot + t * ( m_laserCatcherSpot - m_exitPortalSpot );

		// snap to subcell grid so base of relay aligns with floor grid
		const float subCellSize = CELL_SIZE/4.0f;
		secondRelaySpot.x = (int)( ( secondRelaySpot.x + subCellSize/2.0f ) / subCellSize ) * subCellSize;
		secondRelaySpot.y = (int)( ( secondRelaySpot.y + subCellSize/2.0f ) / subCellSize ) * subCellSize;

		UTIL_TraceLine( secondRelaySpot, secondRelaySpot - Vector( 0, 0, CELL_SIZE ), MASK_OPAQUE, NULL, COLLISION_GROUP_NONE, &result );
		m_secondRelayCell = TraceToCell( result );
		if ( m_secondRelayCell && m_secondRelayCell->m_surface == SURFACE_FLOOR )
		{
			m_secondRelay = CreateEntityByName( "prop_laser_relay" );
			if ( m_secondRelay )
			{
				m_secondRelay->SetAbsOrigin( result.endpos );
				DispatchSpawn( m_secondRelay );
				break;
			}
		}
	}

	// toss in the actual reflector cube in a random spot so players have to figure out where to put it
	CUtlVector< CellInfo * > cubeStartCellVector;
	for( i=0; i<cellVector.Count(); ++i )
	{
		if ( cellVector[i]->m_surface == SURFACE_FLOOR && 
			 cellVector[i] != m_firstRelayCell &&
			 cellVector[i] != m_secondRelayCell &&
			 cellVector[i] != m_reflectorCubeCell )
		{
			cubeStartCellVector.AddToTail( cellVector[i] );
		}
	}

	ShuffleVector( &cubeStartCellVector );

	CPropWeightedCube::CreatePortalWeightedCube( CUBE_REFLECTIVE, CREATE_CUBE_AT_POSITION, cubeStartCellVector[0]->GetWorldPosition() + Vector( 0, 0, 50.0f ) );

	// puzzle is complete
	m_isValid = true;
}


//-------------------------------------------------------------------------------------
void CProceduralGenerator::ShowSolution( void )
{
	if ( !IsValid() )
	{
		Warning( "Generated puzzle is not valid!\n" );
		return;
	}

	NDebugOverlay::HorzArrow( m_laserEmitterSpot - Vector( 0, 0, CELL_SIZE/4.0f ), m_laserThruCubeSpot - Vector( 0, 0, CELL_SIZE/4.0f ), 10.0f, 255, 100, 0, 255, true, 10.0f );
	NDebugOverlay::HorzArrow( m_laserThruCubeSpot - Vector( 0, 0, CELL_SIZE/4.0f ), m_intoPortalSpot - Vector( 0, 0, CELL_SIZE/4.0f ), 10.0f, 255, 100, 0, 255, true, 10.0f );
	NDebugOverlay::HorzArrow( m_exitPortalSpot - Vector( 0, 0, CELL_SIZE/2.0f ), m_laserCatcherSpot - Vector( 0, 0, CELL_SIZE/2.0f ), 10.0f, 255, 0, 100, 255, true, 10.0f );
}


//-------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------
void CC_ProceduralSurfaceMap()
{
	int r=0, g=0, b=0;
	for( int n=0; cellMap[n].m_surface != SURFACE_INVALID; ++n )
	{
		switch( cellMap[n].m_surface )
		{
		case SURFACE_NORTH_WALL: r = 255; g = 0;   b = 0;   break;
		case SURFACE_SOUTH_WALL: r = 0;   g = 255; b = 0;   break;
		case SURFACE_EAST_WALL:  r = 0;   g = 0;   b = 255; break;
		case SURFACE_WEST_WALL:  r = 255; g = 0;   b = 255; break;
		case SURFACE_CEILING:    r = 0;   g = 255; b = 255; break;
		case SURFACE_FLOOR:      r = 255; g = 255; b = 0;   break;
		}

		NDebugOverlay::Cross3D( cellMap[n].GetWorldPosition(), 8.0f, r, g, b, true, 99999.9f );
	}
}

//-------------------------------------------------------------------------------------
static ConCommand procedural_surface_map( "procedural_surface_map", CC_ProceduralSurfaceMap, "", FCVAR_GAMEDLL | FCVAR_CHEAT );


//-------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------
void CC_ProceduralGeneratorTest()
{
	CBaseEntity *entity = NULL;
	while( ( entity = gEntList.FindEntityByClassname( entity, "portal_procedural_generator" ) ) != NULL )
	{
		UTIL_Remove( entity );
	}

	CProceduralGenerator *generator = (CProceduralGenerator *)CreateEntityByName( "portal_procedural_generator" );
	if ( generator )
	{
		DispatchSpawn( generator );

		if ( !generator->IsValid() )
		{
			Warning( "*** Generator failed to build a valid puzzle!\n" );
			Warning( "*** Generator failed to build a valid puzzle!\n" );
			Warning( "*** Generator failed to build a valid puzzle!\n" );
			generator->Reset();
		}
	}
}


//-------------------------------------------------------------------------------------
static ConCommand procedural_generator_test( "procedural_generator_test", CC_ProceduralGeneratorTest, "Test the procedural puzzle generator.", FCVAR_GAMEDLL | FCVAR_CHEAT );



//-------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------
void CC_ProceduralGeneratorSolveIt()
{
	CProceduralGenerator *generator = (CProceduralGenerator *)gEntList.FindEntityByClassname( NULL, "portal_procedural_generator" );
	if ( generator )
	{
		generator->ShowSolution();
	}
	else
	{
		Warning( "No puzzle has been generated.\n" );
	}
}


//-------------------------------------------------------------------------------------
static ConCommand procedural_generator_solve_it( "procedural_generator_solve_it", CC_ProceduralGeneratorSolveIt, "Solve the procedural puzzle generator.", FCVAR_GAMEDLL | FCVAR_CHEAT );
