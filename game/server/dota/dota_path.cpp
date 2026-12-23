// dota_path.cpp

#include "cbase.h"
#include "dota_path.h"
#include "dota_gridnav.h"
#include "nextbot.h"
#include "dota_npc_base.h"


CGridNavPath::CGridNavPath()
	: m_nCurPositionIndex( 0 )
	, m_bPartial( false )
	, m_vGoalPos( 0.0f, 0.0f, 0.0f )
	, m_nCurShortPathIndex( 0 )
	, m_flShortPathRecomputeDistance( 0.0f )
	, m_bShortPathEndedEarly( false )
{
}


void CGridNavPath::Build( const Vector& vStart, const Vector& vGoal, EHANDLE &entity )
{
	VPROF_BUDGET( "CGridNavPath::Build", "DOTA" );

	m_vGoalPos = vGoal;

	m_Positions.RemoveAll();
	m_nCurPositionIndex = 0;

	m_bShortPathEndedEarly = false;

	m_RebuildTimer.Start( 2.f );

	if ( !g_GridNav.IsLoaded() )
	{
		m_Positions.AddToTail( vGoal );
		m_ShortPath.RemoveAll();
		m_ShortPath.AddToTail( vGoal );
		m_nCurShortPathIndex = 0;
		m_bPartial = false;
		return;
	}

	const int nStartGridPosX = g_GridNav.WorldToGridPosX( vStart.x );
	const int nStartGridPosY = g_GridNav.WorldToGridPosY( vStart.y );
	const int nGoalGridPosX = g_GridNav.WorldToGridPosX( vGoal.x );
	const int nGoalGridPosY = g_GridNav.WorldToGridPosY( vGoal.y );

	if ( nStartGridPosX == nGoalGridPosX && nStartGridPosY == nGoalGridPosY )
	{
		m_Positions.AddToTail( vGoal );
		m_bPartial = false;
		ComputeShortPath( entity );
		return;
	}

	int nPassableGoalX, nPassableGoalY;
	g_GridNav.FindClosePassableCell( nGoalGridPosX, nGoalGridPosY, nStartGridPosX, nStartGridPosY, nPassableGoalX, nPassableGoalY );

	CUtlVector< GridNavDirection > dirPath;
	PathResult result = g_GridNav.BuildPath( nStartGridPosX, nStartGridPosY, nPassableGoalX, nPassableGoalY, dirPath );
	m_bPartial = ( result == GRID_NAV_PATH_PARTIAL );

	const float flEdgeSize = g_GridNav.GetEdgeSize();
	Vector vCurPos = Vector( g_GridNav.GridPosToWorldCenterX( nStartGridPosX ), g_GridNav.GridPosToWorldCenterY( nStartGridPosY ), 0.0f );

	m_Positions.AddToTail( vCurPos );

	for ( int i = 0; i < dirPath.Count(); ++i )
	{
		GridNavDirection d = dirPath[i];
		switch( d )
		{
		case GRID_NAV_NORTH:
		case GRID_NAV_NORTH_EAST:
		case GRID_NAV_NORTH_WEST:
			vCurPos.y += flEdgeSize;
			break;
		case GRID_NAV_SOUTH:
		case GRID_NAV_SOUTH_EAST:
		case GRID_NAV_SOUTH_WEST:
			vCurPos.y -= flEdgeSize;
			break;
		}

		switch( d )
		{
		case GRID_NAV_EAST:
		case GRID_NAV_SOUTH_EAST:
		case GRID_NAV_NORTH_EAST:
			vCurPos.x += flEdgeSize;
			break;
		case GRID_NAV_WEST:
		case GRID_NAV_SOUTH_WEST:
		case GRID_NAV_NORTH_WEST:
			vCurPos.x -= flEdgeSize;
			break;
		}

		m_Positions.AddToTail( vCurPos );
	}

	// If final position is in the goal cell, add the exact goal position.
	const Vector &vFinalPos = GetFurthestPathPoint();
	if ( g_GridNav.WorldToGridPosX( vFinalPos.x ) == nGoalGridPosX &&
		g_GridNav.WorldToGridPosY( vFinalPos.y ) == nGoalGridPosY )
	{
		m_Positions.AddToTail( vGoal );
	}

	TrySkipAhead( entity );
	
	ComputeShortPath( entity );
}


void CGridNavPath::Rebuild( const Vector& vPos, EHANDLE &entity )
{
	if ( !m_RebuildTimer.IsElapsed() )
		return;

	if ( m_nCurPositionIndex >= m_Positions.Count() )
		return;

	Build( vPos, m_vGoalPos, entity );
}


bool CGridNavPath::TrySkipAhead( EHANDLE &entity )
{
	Assert( m_Positions.Count() > 0 );
	Assert( entity.Get() != NULL );

	const Vector &vCurPosition = entity->GetAbsOrigin();

	const int nLastPos = m_Positions.Count() - 1; // try very last point first

	bool bSkippedAhead = false;

	for( int nTestOffset = nLastPos - m_nCurPositionIndex; nTestOffset >= 1; nTestOffset /= 2 )
	{
		const Vector &vEndPos = m_Positions[ m_nCurPositionIndex + nTestOffset ];

		// Skip long, expensive tests
		const float MAX_SKIP_AHEAD_DIST_SQR = Square( 2048.0f );
		const Vector vToEndPos = ( vEndPos - vCurPosition );
		const float flToEndPosLenSqr = vToEndPos.Length2DSqr();
		if ( flToEndPosLenSqr > MAX_SKIP_AHEAD_DIST_SQR )
			continue;

		if ( g_GridNav.IsStripClear( entity, vEndPos ) )
		{
			m_nCurPositionIndex += nTestOffset;
			bSkippedAhead = true;
			break;
		}
	}

	const float flSkipAheadRecheckInterval = RandomFloat( 1.0f, 1.2f );
	m_SkipAheadRecheckTimer.Start( flSkipAheadRecheckInterval );

	return bSkippedAhead;
}


void CGridNavPath::Update( CDOTA_BaseNPC *npc )
{
	VPROF_BUDGET( "CGridNavPath::Update", "DOTA" );

	Assert( npc );

	if ( m_nCurPositionIndex >= m_Positions.Count() || m_nCurShortPathIndex >= m_ShortPath.Count() )
		return;

	if ( !g_GridNav.IsLoaded() )
	{
		Vector vShortTarget = m_ShortPath[ m_nCurShortPathIndex ];
		npc->GetLocomotionInterface()->FaceTowards( vShortTarget );
		npc->GetLocomotionInterface()->Approach( vShortTarget );
		return;
	}

	EHANDLE entity( npc );
	
	const Vector vCurPos = npc->GetPosition();

	// If we're progressing along a partial path, build a new path once we get about half way through the current one.
	if ( m_bPartial )
	{
		if ( m_nCurPositionIndex >= m_Positions.Count() / 2 )
		{
			// Min path cost before portal use is 300, or 30 straight tiles (10/tile). So looking for a total distance less than half of that, 15 tiles.
			const float REPATH_TRIGGER_DISTANCE = 15.0f * g_GridNav.GetEdgeSize();

			Vector vNextPosition = m_Positions[ m_nCurPositionIndex ];
			Vector vToNextPosition = vNextPosition - vCurPos;
			Vector vNextPosToEnd = GetFurthestPathPoint() - vNextPosition;
			if ( vToNextPosition.Length2D() + vNextPosToEnd.Length2D() < REPATH_TRIGGER_DISTANCE )
			{
				Build( vCurPos, m_vGoalPos, entity );
			}
		}
	}

	if ( m_SkipAheadRecheckTimer.IsElapsed() )
	{
		if ( TrySkipAhead( entity ) )
			ComputeShortPath( entity );
	}

	/*if ( m_ValidatePathTimer.IsElapsed() )
	{
		bool bPathNeedsRefresh = false;

		const Vector &vNextPos = m_Positions[ m_nCurPositionIndex ];

		// Check strip to look-ahead tile
		if ( !g_GridNav.IsStripClear( entity, vNextPos ) )
		{
			bPathNeedsRefresh = true;
		}
		else // Check next several tiles to ensure still passable
		{
			const Vector vToNext = vNextPos - vCurPos;
			const float flManhattan = ( abs( vToNext.x ) + abs( vToNext.y ) ) * ( 1.0f / 64.0f );
			const int VALIDATION_TILE_LOOK_AHEAD = 25;
			const int nStepEnd = MIN( m_nCurPositionIndex + VALIDATION_TILE_LOOK_AHEAD - (int)flManhattan, m_Positions.Count() );
			for ( int nCurStep = m_nCurPositionIndex + 1; nCurStep < nStepEnd; ++nCurStep )
			{
				const Vector& vPos = m_Positions[ nCurStep ];
				const int x = g_GridNav.WorldToGridPosX( vPos.x );
				const int y = g_GridNav.WorldToGridPosY( vPos.y );
				if ( !g_GridNav.GetCell( x, y ).IsPassable() )
				{
					bPathNeedsRefresh = true;
					break;
				}
			}
		}

		if ( bPathNeedsRefresh )
		{
			Build( vCurPos, m_vGoalPos, entity ); // Refresh the path
		}

		const float flValidateInterval = RandomFloat( 0.5f, 0.7f );
		m_ValidatePathTimer.Start( flValidateInterval );
	}*/

	// Recompute the short path when we're half way through it if enough time has passed
	if ( m_ShortPathRecentlyComputedTimer.IsElapsed() )
	{
		const float flRemainingPathLength = ComputePathLength( vCurPos, m_ShortPath, m_nCurShortPathIndex );
		if ( flRemainingPathLength <= m_flShortPathRecomputeDistance || flRemainingPathLength < 0.5f )
		{
			ComputeShortPath( entity );
		}
	}

	Vector vShortTarget = m_ShortPath[ m_nCurShortPathIndex ];
	
	const float TARGET_REACH_DIST_SQR = Square( 1.4f );
	if ( ( vShortTarget - vCurPos ).Length2DSqr() < TARGET_REACH_DIST_SQR )
	{
		if ( m_nCurShortPathIndex < m_ShortPath.Count() - 1 )
		{
			++m_nCurShortPathIndex;
		}
		else if ( m_nCurPositionIndex < m_Positions.Count() - 1 )
		{
			++m_nCurPositionIndex;
			TrySkipAhead( entity );
			ComputeShortPath( entity );
		}
		
		vShortTarget = m_ShortPath[ m_nCurShortPathIndex ];
	}

	// Face path point if it is far enough away
	const float MIN_FACE_TARGET_DIST_SQR = Square( 0.5f );
	if ( ( vShortTarget - vCurPos ).Length2DSqr() >= MIN_FACE_TARGET_DIST_SQR )
	{
		npc->GetLocomotionInterface()->FaceTowards( vShortTarget );
	}
	
	// Move the bot
	npc->GetLocomotionInterface()->Approach( vShortTarget );

	// Draw the path if requested
	if ( npc->ShouldDrawPath() )
	{
		Vector prevPos = npc->GetPosition();

		const int nStart[2] = { m_nCurShortPathIndex, m_nCurPositionIndex };
		CUtlVector<Vector>* path[2] = { &m_ShortPath, &m_Positions };
		Color color[2] = { Color( 255, 0, 0 ), Color( 255, 127, 255 ) };

		for ( int round = 0; round < 2; ++round )
		{
			CUtlVector<Vector> &curPath = *path[round];

			const int nFinal = curPath.Count() - 1;
			for ( int i = nStart[ round ]; i <= nFinal ; ++i )
			{
				Vector &nextPathPos = curPath[ i ];
				const Vector vTraceStart( nextPathPos.x, nextPathPos.y, 3500.f );
				const Vector vTraceEnd( nextPathPos.x, nextPathPos.y, -3500.f );
				trace_t result;
				CTraceFilterWorldOnly worldFilter;
				UTIL_TraceLine( vTraceStart, vTraceEnd, MASK_SOLID_BRUSHONLY, &worldFilter, &result );
				const float flGroundCenterZ = vTraceStart.z + result.fraction * ( vTraceEnd.z - vTraceStart.z );
				Vector nextPos = Vector( nextPathPos.x, nextPathPos.y, flGroundCenterZ );
				Color &c = color[ round ];
				NDebugOverlay::Line( prevPos, nextPos, c.r(), c.g(), c.b(), true, NDEBUG_PERSIST_TILL_NEXT_SERVER );
				prevPos = nextPos;
			}
		}
	}
}


float CGridNavPath::ComputePathLength( const Vector &vMyPos, CUtlVector< Vector > &path, int nStartIndex )
{
	float flTotalLength = 0.0f;
	const Vector *vOldPos = &vMyPos;
	for ( int i = nStartIndex; i < path.Count(); ++i )
	{
		flTotalLength += ( path[i] - (*vOldPos) ).Length2D();
		vOldPos = &( path[i] );
	}

	return flTotalLength;
}


// Returns true if a collision was detected
static bool TestCollision( const Vector &v1, const Vector &v2, float &outDistance, ObstructionRecord_t *&outObstruction, EHANDLE ignoreEntity, int nObcheckFlags = OBCHECK_CHECK_POINT1_CONTAINED | OBCHECK_RETURN_ONLY_CLOSEST | OBCHECK_CHECK_LINE_INTERSECTIONS )
{
	VPROF_BUDGET( "TestCollision", "DOTA::Pathfinding" );

	outDistance = 0.0f;

	CUtlVector< IntersectionRecord_t > intersectionRecords;
	g_GridNav.m_ObstructionManager.CheckForCollisions( v1.x, v1.y, v2.x, v2.y, &intersectionRecords, ignoreEntity, nObcheckFlags );

	bool bFoundCollision = false;
	ObstructionRecord_t *pClosestObstruction = NULL;
	float flClosestDistSqr = 0.0f;

	FOR_EACH_VEC( intersectionRecords, it )
	{
		IntersectionRecord_t &record = intersectionRecords[ it ];

		const Vector vCenter( record.m_pObsRec->X, record.m_pObsRec->Y, 0.0f );

		if ( record.m_RecordType == cEndPoint1IsContained )
		{
			bFoundCollision = true;
			pClosestObstruction = record.m_pObsRec;
			flClosestDistSqr = 0.0f;
			break;
		}

		if ( record.m_RecordType == cIntersectsCircle || record.m_RecordType == cIntersectsLineSegment )
		{
			const Vector vIntersection( record.m_IntersectionPoint.X, record.m_IntersectionPoint.Y, 0.0f );
			const Vector vToIntersection = vIntersection - v1;
			const float flDistSqrToIntersection = vToIntersection.Length2DSqr();
			if ( flDistSqrToIntersection < flClosestDistSqr || !bFoundCollision )
			{
				bFoundCollision = true;
				pClosestObstruction = record.m_pObsRec;
				flClosestDistSqr = flDistSqrToIntersection;
			}
		}
	}

	if( !bFoundCollision )
		return false;

	outDistance = sqrt( flClosestDistSqr );
	outObstruction = pClosestObstruction;

	return true;
}


// Assumes normalized input vector with z == 0
static inline Vector GetPerpendicularRight( Vector &v )
{
	return Vector( v.y, -v.x, 0.0f );
}


// Assumes the given point is outside the circle
static void GetPointsOnCircleEdgeTangentToPoint( const Vector &point, const Vector &center, float flRadius, Vector &vResult1, Vector &vResult2 )
{
	// Crazy math.
	//	c = center of circle = (0,0)
	//	m = midpoint between start point and center of circle
	//	R = radius of circle
	//	H = half-length between start point and center of circle
	//	(x-cx)^2 + (y-cy)^2 = R^2
	//	(x-mx)^2 + (y-my)^2 = H^2
	//	x^2 + y^2 = R^2
	//	x^2 - 2xmx + y^2 - 2ymy = H^2 - mx^2 - my^2
	//	2xmx + 2ymy = R^2 - H^2 + mx^2 + my^2
	//	x( 2mx ) + y( 2my ) = R^2 - H^2 + mx^2 + my^2

	//	(method 1, abs(my) >= abs(mx) )
	//	y = ( R^2 - H^2 + mx^2 + my^2 - x( 2mx ) ) / ( 2my )
	//	J = ( -mx ) / ( my )
	//	K = ( R^2 - H^2 + mx^2 + my^2 ) / ( 2my )
	//	y = Jx + K
	//	x^2 + J^2x^2 + 2JxK + K^2 = R^2
	//	x^2(1 + J^2) + x(2JK) + (K^2 - R^2) = 0
	//	a = (1 + J^2)
	//	b = (2JK)
	//	c = (K^2 - R^2)
	//	x = ( (-b) +- sqrt( b^2 - 4ac ) ) / (2a)
	//	y = Jx + K

	//	(method 2, abs(my) < abs(mx) )
	//	x = ( R^2 - H^2 - cy^2 + mx^2 + my^2 - y( 2my ) ) / ( 2mx )
	//	J = ( -my ) / ( mx )
	//	K = ( R^2 - H^2 + mx^2 + my^2 ) / ( 2mx )
	//	x = Jy + K
	//	J^2y^2 + 2JyK + K^2 + y^2 = R^2
	//	y^2(1 + J^2) + y(2JK) + (K^2 - R^2) = 0
	//	a = (1 + J^2)
	//	b = (2JK)
	//	c = (K^2 - R^2)
	//	y = ( (-b) +- sqrt( b^2 - 4ac ) ) / (2a)
	//	x = Jy + K

	Assert( ( center - point ).Length() > flRadius + 0.5f ); // Assures two resulting points
	Assert( flRadius > 0.01f ); // If we can assume non-tiny circles, we avoid the possibility of null or small divisors

	// Perform calculations relative to the center of the circle. Simplifies equations. Also lowers inaccuracies due to squaring large coordinates.
	Vector p = point - center;

	Vector vToCenterDir = -p;
	float flToCenterDist = vToCenterDir.NormalizeInPlace();
	float flHalfLength = flToCenterDist * 0.5f;
	Vector m = p + vToCenterDir * flHalfLength; // Midway between point and center

	if ( abs( m.y ) >= abs( m.x ) )
	{
		const float J = -m.x / m.y;
		const float K = ( Square( flRadius ) - Square( flHalfLength ) + Square( m.x ) + Square( m.y ) ) / ( 2.f * m.y );
		const float A = 1 + Square( J );
		const float B = 2.f * J * K;
		const float C = Square( K ) - Square( flRadius );
		const float flDiscrim = Square( B ) - 4.0f * A * C;
		Assert( flDiscrim > 0.0f );
		const float flSqrtDiscrim = sqrt( flDiscrim );
		const float x1 = ( -B + flSqrtDiscrim ) / ( 2.f * A );
		const float y1 = J * x1 + K;
		const float x2 = ( -B - flSqrtDiscrim ) / ( 2.f * A );
		const float y2 = J * x2 + K;
		vResult1 = Vector( x1, y1, 0.0f ) + center;
		vResult2 = Vector( x2, y2, 0.0f ) + center;
	}
	else
	{
		const float J = -m.y / m.x;
		const float K = ( Square( flRadius ) - Square ( flHalfLength ) + Square( m.x ) + Square( m.y ) ) / ( 2.f * m.x );
		const float A = 1 + Square( J );
		const float B = 2.f * J * K;
		const float C = Square( K ) - Square( flRadius );
		const float flDiscrim = Square( B ) - 4.0f * A * C;
		Assert( flDiscrim > 0.0f );
		const float flSqrtDiscrim = sqrt( flDiscrim );
		const float y1 = ( -B + flSqrtDiscrim ) / ( 2.f * A );
		const float x1 = J * y1 + K;
		const float y2 = ( -B - flSqrtDiscrim ) / ( 2.f * A );
		const float x2 = J * y2 + K;
		vResult1 = Vector( x1, y1, 0.0f ) + center;
		vResult2 = Vector( x2, y2, 0.0f ) + center;
	}
}


Vector ComputeObstacleCenter( ObstructionRecord_t *pObsRec )
{
	Assert( pObsRec );
	Assert( pObsRec->m_ObsType != cObstructionTypeNone );

	switch( pObsRec->m_ObsType )
	{
	case cObstructionTypeCircle:
		return Vector( pObsRec->X, pObsRec->Y, 0.0f );

	case cObstructionTypeSquare:
		return Vector( 0.5f * ( pObsRec->X1 + pObsRec->X2 ), 0.5f * ( pObsRec->Y1 + pObsRec->Y2 ), 0.0f );

	default: // case cObstructionTypeQuad:
		return Vector( 0.0f, 0.0f, 0.0f );
	}
}


void AddBugPath( CUtlVector< Vector > &finalPath, CUtlVector< Vector > &bugPath, const Vector &vMyPos, const Vector &vShortGoal, EHANDLE ignoreEntity )
{
	Assert( bugPath.Count() > 0 );

	// Straighten the path. Keep finding furthest visible path point until end is reached.
	Vector vPos = vMyPos;
	int nNext = 0;

	while ( nNext < bugPath.Count() )
	{
		for ( int i = bugPath.Count() - 1; i >= nNext; --i )
		{

			float flDistToCollision;
			ObstructionRecord_t* obstruction;
			if ( i == nNext || !TestCollision( vPos, bugPath[ i ], flDistToCollision, obstruction, ignoreEntity ) )
			{
				vPos = bugPath[ i ];
				finalPath.AddToTail( vPos );
				nNext = i + 1;
				break;
			}
		}
	}
}


// This little guy crawls along obstructions until he can skitter across the floor in the direction of the goal.
//  Two of them are spawned when an obstacle is hit, one to crawl in each direction.
class CBug
{
public:

	const Vector& Position() { return m_Path[ m_Path.Count() - 1 ]; }
	ObstructionRecord_t* Obstruction() { return m_Obstructions[ m_Obstructions.Count() - 1 ]; }

	bool m_bFeelingLeft; // Otherwise, feeling right, clearly. Indicates edge follow direction.
	
	float m_flDistTraveled; // How far I have traveled so far from the pathing unit's position.
	float m_flDistToGoal; // Stored to avoid recomputing it when searching for the best bug to update.

	CBug *m_pNext; // Linked list of dynamically allocated bugs
	CBug *m_pPrevious;

	CUtlVector< Vector > m_Path; // Memory of points used to get here. Last element is my current position.
	CUtlVector< ObstructionRecord_t* > m_Obstructions; // For testing path history for bugs doubling back on their path. Last element is current. Corresponds with m_Path elements.

	int m_nUpdates; // Used to kill the bug if it updates too many times. Can't spend forever trying.

	ObstructionRecord_t *m_pCurObstruction;

	void DeleteMe( CBug *&pListHead ) // Removes me from the linked list too
	{
		if ( m_pNext )
		{
			m_pNext->m_pPrevious = m_pPrevious;
		}
		if ( m_pPrevious )
		{
			m_pPrevious->m_pNext = m_pNext;
		}
		else
		{
			pListHead = m_pNext;
		}

		delete this;
		// NO CODE AFTER DELETE
	}
};


void CGridNavPath::ComputeShortPath( EHANDLE &entity )
{
	VPROF_BUDGET( "CGridNav::ComputeShortPath", "DOTA::Pathfinding" );

	CDOTA_BaseNPC *npc = ToDOTABaseNPC( entity );
	Assert( npc );

	Vector vMyPos = entity->GetAbsOrigin();
	vMyPos.z = 0.f;

	m_nCurShortPathIndex = 0;
	m_ShortPath.RemoveAll();

	m_bShortPathEndedEarly = false;

	m_ShortPathRecentlyComputedTimer.Start( 0.5f );

	C2DGridObstructionManager &obMan = g_GridNav.m_ObstructionManager;
	const float flMyRadius = npc->GetUnitCollisionRadius();
	const float flMyRadiusSqr = Square( flMyRadius );
	obMan.SetCollisionRadius( true, flMyRadius );
	int nMask = ( DOTA_OBSTRUCTION_PROPERTY_MOVING | DOTA_OBSTRUCTION_PROPERTY_DEAD | DOTA_OBSTRUCTION_PROPERTY_PHASED );
	obMan.SetObstructionPropertyMaskNone( nMask );
	obMan.SetObstructionPropertyMaskAll( npc->IsPhased() ? DOTA_OBSTRUCTION_PROPERTY_BUILDING : 0 );

	float flDistToCollision;
	ObstructionRecord_t* obstruction;

	// If we start in an obstruction, create a trivial path and prime for re-building once we get physically pushed out.
	if ( TestCollision( vMyPos, vMyPos, flDistToCollision, obstruction, entity, OBCHECK_CHECK_POINT1_CONTAINED ) )
	{
		m_ShortPath.AddToTail( vMyPos );
		
		m_bShortPathEndedEarly = true;

		m_RebuildTimer.Invalidate();
		return;
	}

	// The short path would prefer a clear final position.
	bool foundClear = false;
	while( m_nCurPositionIndex < m_Positions.Count() - 1 )
	{
		const Vector &vNextPos = m_Positions[ m_nCurPositionIndex ];
		float x = vNextPos.x;
		float y = vNextPos.y;
		Vector v( x, y, 0.0f );
		if ( TestCollision( v, v, flDistToCollision, obstruction, entity, OBCHECK_CHECK_POINT1_CONTAINED ) )
		{
			++m_nCurPositionIndex;
		}
		else
		{
			foundClear = true;
			break;
		}
	}

	Vector vShortGoal = m_Positions[ m_nCurPositionIndex ];
	vShortGoal.z = 0.f;

	float flRange = flMyRadius + 1.0f;
	if ( !foundClear && TestCollision( vShortGoal, vShortGoal, flDistToCollision, obstruction, entity ) )
	{
		// If there is an obstacle at the end point, add its radius to the range to effectively ignore it
		if ( obstruction->m_ObsType == cObstructionTypeCircle )
		{
			flRange += obstruction->Radius;
			vShortGoal = Vector( obstruction->X, obstruction->Y, 0.0f );
		}
		// TODO: SQUARES. Will likely need to reconsider my solution to this on a high level.
	}

	// Test for smooth sailing to the desired point, or getting within range
	bool bCollision = TestCollision( vMyPos, vShortGoal, flDistToCollision, obstruction, entity );
	Vector vToShortGoal = vShortGoal - vMyPos;
	Vector vToShortGoalDir = vToShortGoal.Normalized();
	if ( !bCollision || ( flRange > 0.0f && ( vMyPos + vToShortGoalDir * flDistToCollision - vShortGoal ).Length2D() <= flRange )	)
	{
		// Head straight for the desired point
		if ( !bCollision )
		{
			m_ShortPath.AddToTail( vShortGoal );
		}
		else
		{
			m_ShortPath.AddToTail( vMyPos + vToShortGoalDir * flDistToCollision );
			m_bShortPathEndedEarly = true;
		}
		
		return;
	}

	const float PULL_BACK_DIST = 20.0f;

	// Create two bugs here
	float flDistToCollisionPulledBack = MAX( flDistToCollision - PULL_BACK_DIST, 0.0f );
	Vector vCollisionPos = vMyPos + vToShortGoalDir * ( flDistToCollisionPulledBack );
	float flDistToGoal = ( vShortGoal - vCollisionPos ).Length();

	CBug *pBugListHead = new CBug;
	pBugListHead->m_bFeelingLeft = true;
	pBugListHead->m_flDistToGoal = flDistToGoal;
	pBugListHead->m_flDistTraveled = flDistToCollisionPulledBack;
	pBugListHead->m_nUpdates = 0;
	pBugListHead->m_Obstructions.AddToTail( obstruction );
	pBugListHead->m_Path.AddToTail( vCollisionPos );
	pBugListHead->m_pNext = new CBug;
	pBugListHead->m_pPrevious = NULL;

	CBug *pSecondBug = pBugListHead->m_pNext;
	pSecondBug->m_bFeelingLeft = false;
	pSecondBug->m_flDistToGoal = flDistToGoal;
	pSecondBug->m_flDistTraveled = flDistToCollisionPulledBack;
	pSecondBug->m_nUpdates = 0;
	pSecondBug->m_Obstructions.AddToTail( obstruction );
	pSecondBug->m_Path.AddToTail( vCollisionPos );
	pSecondBug->m_pNext = NULL;
	pSecondBug->m_pPrevious = pBugListHead;

	CUtlVector< Vector > closestPath;
	closestPath.AddToTail( vCollisionPos );
	float flClosestDist = flDistToGoal;
	float flClosestPathLength = flDistToCollisionPulledBack;

	while ( 1 )
	{
		if ( !pBugListHead )
		{
			// No bugs left to update. Use the path that gets us closest.
			AddBugPath( m_ShortPath, closestPath, vMyPos, vShortGoal, entity );
			m_bShortPathEndedEarly = true;
			break;
		}

		// Get lowest score bug
		CBug *pTestBug = pBugListHead->m_pNext;
		float flBestScore = pBugListHead->m_flDistToGoal + pBugListHead->m_flDistTraveled;
		CBug *pBestBug = pBugListHead;
		while ( pTestBug )
		{
			float flTestScore = pTestBug->m_flDistToGoal + pTestBug->m_flDistTraveled;
			if ( flTestScore < flBestScore )
			{
				flBestScore = flTestScore;
				pBestBug = pTestBug;
			}
			pTestBug = pTestBug->m_pNext;
		}

		CBug *pBug = pBestBug;

		++pBug->m_nUpdates;

		// Throw away this bug if it has been updated too many times
		const int MAX_BUG_UPDATES = 100; // Sanity cap
		if ( pBug->m_nUpdates > MAX_BUG_UPDATES )
		{
			pBug->DeleteMe( pBugListHead );
			continue;
		}

		const float AVOIDANCE_BUFFER = 3.0f;

		const Vector &vPos = pBug->Position();
		Vector vTravelDir, vTravelEndpoint;

		ObstructionRecord_t *pCurObstruction = pBug->Obstruction();
		if ( pCurObstruction->m_ObsType == cObstructionTypeCircle )
		{
			const float ITERATION_DISTANCE = 30.0f;

			Vector vCircleCenter( pCurObstruction->X, pCurObstruction->Y, 0.0f );
			Vector vToCircleCenter = vCircleCenter - vPos;
			Vector vToCircleCenterDir = vToCircleCenter.Normalized();
			float flDistToObstacleCenter = vToCircleCenter.Length();
			float flRadius = pCurObstruction->Radius;
			if ( flDistToObstacleCenter < flMyRadius + flRadius + AVOIDANCE_BUFFER + 1.f ) // 1.f is larger than the 0.5f minimum inside GetPointsOnCircleEdgeTangentToPoint
			{
				Vector vSideDir = GetPerpendicularRight( vToCircleCenterDir ) * ( pBug->m_bFeelingLeft ? 1.0f : -1.0f );
				vTravelDir = vSideDir;
			}
			else
			{
				Vector vTangentPoint1, vTangentPoint2;
				GetPointsOnCircleEdgeTangentToPoint( vPos, vCircleCenter, flMyRadius + flRadius + AVOIDANCE_BUFFER, vTangentPoint1, vTangentPoint2 );
				bool bPoint1Left = ( vToCircleCenterDir.Cross( vTangentPoint1 - vPos ).z > 0.0f );
				vTravelDir = ( bPoint1Left == pBug->m_bFeelingLeft ? vTangentPoint2 : vTangentPoint1 ) - vPos;
				vTravelDir.NormalizeInPlace();
			}

			vTravelEndpoint = vPos + vTravelDir * ITERATION_DISTANCE;
		}
		else if ( pCurObstruction->m_ObsType == cObstructionTypeSquare )
		{
			const float minX = pCurObstruction->X1 - flMyRadius;
			const float maxX = pCurObstruction->X2 + flMyRadius;
			const float minY = pCurObstruction->Y1 - flMyRadius;
			const float maxY = pCurObstruction->Y2 + flMyRadius;
			
			bool bMirror = !pBug->m_bFeelingLeft;
			Vector vWorkingPos = ( !bMirror ? vPos : Vector( maxX - ( vPos.x - minX ), vPos.y, 0.0f ) );

			Vector vEndPos;

			if ( vWorkingPos.y >= maxY && vWorkingPos.x > minX ) // top side
			{
				vEndPos = Vector( minX - AVOIDANCE_BUFFER, vWorkingPos.y, 0.0f );
			}
			else if ( vWorkingPos.x <= minX && vWorkingPos.y > minY ) // left side
			{
				vEndPos = Vector( vWorkingPos.x, minY - AVOIDANCE_BUFFER, 0.0f );
			}
			else if ( vWorkingPos.y <= minY && vWorkingPos.x < maxX ) // bottom side
			{
				vEndPos = Vector( maxX + AVOIDANCE_BUFFER, vWorkingPos.y, 0.0f );
			}
			else if ( vWorkingPos.x >= maxX && vWorkingPos.y < maxY ) // right side
			{
				vEndPos = Vector( vWorkingPos.x, maxY + AVOIDANCE_BUFFER, 0.0f );
			}
			else // inside the rectangle, move out
			{
				const float dxMin = vWorkingPos.x - minX;
				const float dxMax = maxX - vWorkingPos.x;
				const float dyMin = vWorkingPos.y - minY;
				const float dyMax = maxY - vWorkingPos.y;
				if ( dxMin <= dxMax && dxMin <= dyMin && dxMin <= dyMax ) // move out left
				{
					vEndPos = Vector( minX - AVOIDANCE_BUFFER, vWorkingPos.y, 0.0f );
				}
				else if ( dxMax <= dyMin && dxMax <= dyMax ) // move out right
				{
					vEndPos = Vector( maxX + AVOIDANCE_BUFFER, vWorkingPos.y, 0.0f );
				}
				else if ( dyMin <= dyMax ) // move out bottom
				{
					vEndPos = Vector( vWorkingPos.x, minY - AVOIDANCE_BUFFER, 0.0f );
				}
				else // move out top
				{
					vEndPos = Vector( vWorkingPos.x, maxY + AVOIDANCE_BUFFER, 0.0f );
				}
			}

			if ( bMirror )
			{
				vEndPos = Vector( maxX - ( vEndPos.x - minX ), vEndPos.y, 0.0f );
			}

			vTravelEndpoint = vEndPos;
			vTravelDir = ( vTravelEndpoint - vMyPos ).Normalized();
		}
		else // TODO: Rotated Quad
		{
			vTravelDir = Vector(1,0,0);
			vTravelEndpoint = Vector(0,0,0);
		}

		bool bHitObstacle = false;
		if ( TestCollision( vPos, vTravelEndpoint, flDistToCollision, obstruction, entity ) )
		{
			// Hit an obstacle. Back up and switch to new obstacle.
			flDistToCollisionPulledBack = MAX( flDistToCollision - PULL_BACK_DIST, 0.0f );
			vCollisionPos = vPos + vTravelDir * ( flDistToCollisionPulledBack );
			pBug->m_Path.AddToTail( vCollisionPos );
			pBug->m_Obstructions.AddToTail( obstruction );
			pBug->m_flDistTraveled += flDistToCollisionPulledBack;

			bHitObstacle = true;
		}
		else
		{
			// No collision. Move up.
			pBug->m_Path.AddToTail( vTravelEndpoint );
			ObstructionRecord_t* pPreviousObstruction = pBug->Obstruction();
			pBug->m_Obstructions.AddToTail( pPreviousObstruction );
			pBug->m_flDistTraveled += ( vTravelEndpoint - vPos ).Length();
		}
		
		flDistToGoal = ( vShortGoal - pBug->Position() ).Length();
		pBug->m_flDistToGoal = flDistToGoal;

		// Is the score too high?
		const float MAX_SCORE = 3000.0f;
		const float flCurScore = pBug->m_flDistTraveled + pBug->m_flDistToGoal;
		if ( flCurScore > MAX_SCORE )
		{
			pBug->DeleteMe( pBugListHead );
			continue;
		}

		// Test for a bug that has doubled back on itself. Doubling back is defined as overlapping one of our previous positions more than several steps back that was attached to the same obstacle.
		bool bDoubleBack = false;
		for ( int i = 0; i < pBug->m_Path.Count() - 5; ++i )
		{
			if ( pBug->m_Obstructions[ i ] == pBug->Obstruction() && ( pBug->m_Path[ i ] - pBug->Position() ).Length2DSqr() < flMyRadiusSqr )
			{
				bDoubleBack = true;
				break;
			}
		}
		if ( bDoubleBack )
		{
			pBug->DeleteMe( pBugListHead );
			continue;
		}

		// Keep track of the best path
		if ( pBug->m_flDistToGoal < flClosestDist )
		{
			// Avoid choosing a much longer path with only a slight improvement in closeness.
			const float flPathLength = pBug->m_flDistTraveled;
			const float flAmountCloser = flClosestDist - pBug->m_flDistToGoal;
			const float flPathLengthDifference = flPathLength - flClosestPathLength;
			if ( flAmountCloser > 20.f || flPathLengthDifference < 60.0f )
			{
				flClosestDist = pBug->m_flDistToGoal;
				flClosestPathLength = flPathLength;
				closestPath = pBug->m_Path;
			}
		}

		if ( bHitObstacle )
			continue;

		// If we're on the wrong side of the obstacle, done, don't test for a line to the goal
		Vector vCurToGoal = vShortGoal - pBug->Position();
		Vector vCurToObstacleCenter = ComputeObstacleCenter( pBug->Obstruction() ) - pBug->Position();
		bool bGoalLeftOfObstacleCenter = ( vCurToObstacleCenter.Cross( vCurToGoal ).z > 0.0f );
		if ( bGoalLeftOfObstacleCenter == pBug->m_bFeelingLeft )
			continue;

		// Test a line from this new position to the goal
		bCollision = TestCollision( pBug->Position(), vShortGoal, flDistToCollision, obstruction, entity );
		vToShortGoal = vShortGoal - pBug->Position();
		vToShortGoalDir = vToShortGoal.Normalized();

		// In range?
		bool bInRange = false;
		if ( bCollision && flRange > 0.0f )
		{
			float flDistToGoal = ( pBug->Position() + vToShortGoalDir * flDistToCollision - vShortGoal ).Length2D();
			if ( flDistToGoal < flRange )
			{
				// Ensure we don't stomp a much quicker route that didn't quite get in range
				const float flAmountCloser = flClosestDist - flDistToGoal;
				const float flPathLengthDifference = pBug->m_flDistTraveled + flDistToCollision - flClosestPathLength;
				if ( flAmountCloser > 20.0f || flPathLengthDifference < 60.0f )
				{
					bInRange = true;
				}
			}
		}

		if ( !bCollision || bInRange )
		{
			// This bug can get in range of the goal point! Use it.
			AddBugPath( m_ShortPath, pBug->m_Path, vMyPos, vShortGoal, entity );

			Vector vFinalBugPos = pBug->Position();

			// Clean up bug linked list
			CBug *pDeadBug = pBugListHead;
			while ( pDeadBug )
			{
				CBug *pBugToDelete = pDeadBug;
				pDeadBug = pDeadBug->m_pNext;
				delete pBugToDelete;
			}

			// Get as close to the goal point as possible after the bug path
			if ( !bCollision )
			{
				m_ShortPath.AddToTail( vShortGoal );
			}
			else
			{
				m_ShortPath.AddToTail( vFinalBugPos + vToShortGoalDir * flDistToCollision );
				m_bShortPathEndedEarly = true;
			}

			break;
		}

		// Hit something and not in range of goal. If the obstacle is the same one we are already edge following, don't proceed
		if ( pBug->Obstruction() == obstruction )
			continue;

		// Move up
		flDistToCollisionPulledBack = MAX( flDistToCollision - PULL_BACK_DIST, 0.0f );
		vCollisionPos = pBug->Position() + vToShortGoalDir * ( flDistToCollisionPulledBack );
		flDistToGoal = ( vShortGoal - vCollisionPos ).Length();

		pBug->m_flDistToGoal = flDistToGoal;
		pBug->m_flDistTraveled += flDistToCollisionPulledBack;
		pBug->m_Obstructions.AddToTail( obstruction );
		pBug->m_Path.AddToTail( vCollisionPos );

		// If we didn't move up very far, don't spawn a new bug. We're still on the same obstacle blob.
		const float SPLIT_DISTANCE = 20.0f;
		if ( flDistToCollisionPulledBack < SPLIT_DISTANCE )
			continue;

		// Split the bug, spawn a new bug following the opposite direction.
		CBug *pNewBug = new CBug;
		pNewBug->m_bFeelingLeft = !pBug->m_bFeelingLeft;
		pNewBug->m_flDistToGoal = pBug->m_flDistToGoal;
		pNewBug->m_flDistTraveled = pBug->m_flDistTraveled;
		pNewBug->m_nUpdates = pBug->m_nUpdates;
		pNewBug->m_Obstructions = pBug->m_Obstructions;
		pNewBug->m_Path = pBug->m_Path;
		pNewBug->m_pNext = pBugListHead;
		pNewBug->m_pPrevious = NULL;

		pBugListHead = pNewBug;

		Assert( pNewBug->m_pNext ); // The bug that spawned us is still in the list, so there is at least one element
		pNewBug->m_pNext->m_pPrevious = pNewBug;
	}

	// Recompute when we get half way through this path length
	m_flShortPathRecomputeDistance = ComputePathLength( vMyPos, m_ShortPath, m_nCurShortPathIndex ) * 0.5f;
}
