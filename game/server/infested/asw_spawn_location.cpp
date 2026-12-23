#include "cbase.h"
#include "ai_network.h"
#include "ai_node.h"
#include "ai_hint.h"
#include "asw_spawn_location.h"
#include "asw_director.h"
#include "asw_func_no_spawns.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Vector CASW_Spawn_Location::gm_vecSpawnOffsets[ ASW_NUM_SPAWN_OFFSETS ];
const int g_iUseHull = HULL_MEDIUMBIG;		// asw_drone's hull

//-----------------------------------------------------------------------------
// Purpose: assigns the ai node to use for this location and counts the valid spawn locations near it
//-----------------------------------------------------------------------------
void CASW_Spawn_Location::SetNode( CAI_Node *pNode, int iHull ) {
	m_ValidSpawns = 0;
	m_bCoverSpawn = false;
	m_iHull = iHull;
	m_vecPosition = pNode->GetPosition( iHull );
	if ( CASW_FuncNoSpawns::IsAlienAllowedAt( m_vecPosition ) )
	{
		m_bCoverSpawn = ( pNode->GetHint() && pNode->GetHint()->HintType() == HINT_ASW_COVERED_SPAWN );
		m_ValidSpawns = FindValidSpawnLocations( m_vecPosition );
	}
}

//-----------------------------------------------------------------------------
// Purpose: assigns the ai node to use for this location and counts the valid spawn locations near it
//-----------------------------------------------------------------------------
void CASW_Spawn_Location::SetPosition( const Vector &vecPosition, int iHull ) {
	m_vecPosition = vecPosition;
	m_ValidSpawns = 0;
	m_bCoverSpawn = false;
	m_iHull = iHull;
	if ( CASW_FuncNoSpawns::IsAlienAllowedAt( m_vecPosition ) )
	{
		m_ValidSpawns = FindValidSpawnLocations( m_vecPosition );
	}
}

//-----------------------------------------------------------------------------
// Purpose: assigns the ai node to use for this location and counts the valid spawn locations near it
//-----------------------------------------------------------------------------
uint32 CASW_Spawn_Location::FindValidSpawnLocations( const Vector &vecPosition ) const {
	bool bCheckGround = false;
	Vector vecMins = NAI_Hull::Mins( m_iHull );
	Vector vecMaxs = NAI_Hull::Maxs( m_iHull );
	int spawnBit = 0;

	uint32 validSpawns = 0;
	for( int iPos = 0; iPos < ASW_NUM_SPAWN_OFFSETS; iPos++ )
	{
		Vector vecNewPosition = vecPosition + gm_vecSpawnOffsets[ iPos ];
		if ( !LineBlockedByGeometry( vecPosition, vecNewPosition ) && ValidSpawnPoint( vecNewPosition, vecMins, vecMaxs, bCheckGround ) )
		{
			validSpawns |= ( 1 << spawnBit );
		}
		spawnBit++;
	}

	return validSpawns;
}

//-----------------------------------------------------------------------------
// Purpose: checks if any geometry blocks the center of the spawn location to the outer position
//-----------------------------------------------------------------------------
bool CASW_Spawn_Location::LineBlockedByGeometry( const Vector &vecSrc, const Vector &vecEnd ) const
{
	if ( vecSrc == vecEnd )
		return false;

	trace_t tr;
	UTIL_TraceLine( vecSrc,
		vecEnd, MASK_SOLID_BRUSHONLY, 
		NULL, COLLISION_GROUP_NONE, &tr );

	return ( tr.fraction != 1.0f );
}

//-----------------------------------------------------------------------------
// Purpose:checks if a location at or around the spawn location is clear of obstacles
//-----------------------------------------------------------------------------
bool CASW_Spawn_Location::ValidSpawnPoint( const Vector &vecPosition, const Vector &vecMins, const Vector &vecMaxs, bool bCheckGround ) const
{
	if ( !CASW_FuncNoSpawns::IsAlienAllowedAt( vecPosition ) )
		return false;

	// check if we can fit there
	trace_t tr;
	UTIL_TraceHull( vecPosition,
		vecPosition + Vector( 0, 0, 1 ),
		vecMins,
		vecMaxs,
		MASK_NPCSOLID,
		NULL,
		COLLISION_GROUP_NONE,
		&tr );

	if( tr.fraction != 1.0 )
		return false;

	// check there's ground underneath this point
	if ( bCheckGround )
	{
		UTIL_TraceHull( vecPosition + Vector( 0, 0, 1 ),
			vecPosition - Vector( 0, 0, 64 ),
			vecMins,
			vecMaxs,
			MASK_NPCSOLID,
			NULL,
			COLLISION_GROUP_NONE,
			&tr );

		if( tr.fraction == 1.0 )
			return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
Vector CASW_Spawn_Location::GetPosition( int iLocation ) const
{
	Assert( iLocation < ASW_NUM_SPAWN_OFFSETS );
	return m_vecPosition + gm_vecSpawnOffsets[ iLocation ];
}


//-----------------------------------------------------------------------------
// Purpose: Create a list of vectors for a 5x5 grid of spawn locations, starting at the centre and expanding outwards
//-----------------------------------------------------------------------------
void CASW_Spawn_Location::CreateSpawnOffsets() {
	Vector vecMins = NAI_Hull::Mins( HULL_MEDIUMBIG );
	Vector vecMaxs = NAI_Hull::Maxs( HULL_MEDIUMBIG );
	int offsetNum = 0;

	float flAlienWidth = vecMaxs.x - vecMins.x;
	float flAlienDepth = vecMaxs.y - vecMins.y;

	// spawn one in the middle
	gm_vecSpawnOffsets[ offsetNum++ ].Zero();

	// create locations for a 5x5 grid of spawn locations, starting at the centre and expanding outwards
	Vector vecNewPos;
	vecNewPos.Zero();
	for ( int i=1; i<=ASW_SPAWN_GRID_MAX; i++ )
	{
		// positions along top of box
		for ( int x=-i; x<=i; x++ )
		{
			vecNewPos.x = x * flAlienWidth;
			vecNewPos.y = -i * flAlienDepth;
			gm_vecSpawnOffsets[ offsetNum++ ] = vecNewPos;
		}

		// positions along bottom of box
		for ( int x=-i; x<=i; x++ )
		{
			vecNewPos.x = x * flAlienWidth;
			vecNewPos.y = i * flAlienDepth;
			gm_vecSpawnOffsets[ offsetNum++ ] = vecNewPos;
		}

		// positions along left of box
		for ( int y=-i + 1; y<i; y++ )
		{
			vecNewPos.x = -i * flAlienWidth;
			vecNewPos.y = y * flAlienDepth;
			gm_vecSpawnOffsets[ offsetNum++ ] = vecNewPos;
		}

		// positions along right of box
		for ( int y=-i + 1; y<i; y++ )
		{
			vecNewPos.x = i * flAlienWidth;
			vecNewPos.y = y * flAlienDepth;
			gm_vecSpawnOffsets[ offsetNum++ ] = vecNewPos;
		}
	}

	Assert( offsetNum == ASW_NUM_SPAWN_OFFSETS );
}
