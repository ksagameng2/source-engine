// dota_gridnav.cpp

#include "cbase.h"
#include "dota_gridnav.h"
#include "dota_npc_base.h"

CGridNav g_GridNav;


int CGridNavCell::sm_nListIDBase = 0;


CGridNavNode::CGridNavNode( bool bIsPortal )
	: m_nListID( 0 )
	, m_pParent( NULL )
	, m_pOpenListNext( NULL )
	, m_nHeuristic( 0 )
	, m_nCost( 0 )
	, m_bIsPortal( bIsPortal )
{
}


CGridNavCell::CGridNavCell()
	: CGridNavNode( false )
	, m_bTraversable( false )
	, m_bBlocked( false )
	, m_nGridPosX( 0 )
	, m_nGridPosY( 0 )
{
}


CGridNavSector::CGridNavSector()
	: m_nSectorX( 0 )
	, m_nSectorY( 0 )
	, m_nBaseRegionID( 0 )
	, m_bDirty( true )
{
}


CGridNavSectorPortal::CGridNavSectorPortal()
	: CGridNavNode( true )
	, m_pSector( NULL )
{
}


CGridNav::CGridNav()
	: CAutoGameSystemPerFrame( "Grid Nav" )
	, m_bLoaded( false )
	, m_flEdgeSize( 0.0f )
	, m_flOffsetX( 0.0f )
	, m_flOffsetY( 0.0f )
	, m_nWidth( 0 )
	, m_nHeight( 0 )
	, m_nMinX( 0 )
	, m_nMaxX( -1 )
	, m_nMinY( 0 )
	, m_nMaxY( -1 )
	, m_pCells( NULL )
	, m_pSectors( NULL )
{
}


CGridNav::~CGridNav()
{
	if ( m_pCells )
	{
		delete [] m_pCells;
		m_pCells = NULL;
	}

	if ( m_pSectors )
	{
		delete [] m_pSectors;
		m_pSectors = NULL;
	}

	m_ObstructionManager.DeInit();
}


bool CGridNav::Init()
{
	return true;
}


void CGridNav::LevelInitPreEntity( void )
{
	if ( m_pCells ) // Need to clean up
	{
		delete [] m_pCells;
		m_pCells = NULL;

		m_CellsWithBlockingUnits.RemoveAll();

		Assert( m_pSectors );
		delete [] m_pSectors;
		m_pSectors = NULL;

		m_bLoaded = false;
		m_nWidth = 0;
		m_nHeight = 0;
		m_nMinX = 0;
		m_nMinY = 0;
		m_nMaxX = -1;
		m_nMaxY = -1;
		m_nSectorWidth = 0;
		m_nSectorHeight = 0;

		m_ObstructionManager.DeInit();
	}

	char pFileName[MAX_PATH];
	Q_snprintf( pFileName, MAX_PATH, "maps/%s.gnv", STRING( gpGlobals->mapname ) );	

	if ( !g_pFullFileSystem->FileExists( pFileName ) )
	{
		Warning( "Grid nav file (%s) not found!\n", pFileName );
		return;
	}

	CUtlBuffer Buffer;
	g_pFullFileSystem->ReadFile( pFileName, NULL, Buffer );	

	if ( Buffer.GetInt() != 0xFADEBEAD )
	{
		Warning( "Grid nav file is invalid: bad magic number.\n" );
		return;
	}

	m_bLoaded = true;

	m_flEdgeSize = Buffer.GetFloat();
	m_flOffsetX = Buffer.GetFloat();
	m_flOffsetY = Buffer.GetFloat();

	m_nWidth = Buffer.GetInt();
	m_nHeight = Buffer.GetInt();
	m_nMinX = Buffer.GetInt();
	m_nMinY = Buffer.GetInt();

	m_nMaxX = m_nMinX + m_nWidth - 1;
	m_nMaxY = m_nMinY + m_nHeight - 1;

	m_pCells = new CGridNavCell[ m_nWidth * m_nHeight ];

	const float flMinX = GridPosToWorldCenterX( m_nMinX ) - .5f * m_flEdgeSize;
	const float flMaxX = GridPosToWorldCenterX( m_nMaxX ) + .5f * m_flEdgeSize;
	const float flMinY = GridPosToWorldCenterY( m_nMinY ) - .5f * m_flEdgeSize;
	const float flMaxY = GridPosToWorldCenterY( m_nMaxY ) + .5f * m_flEdgeSize;

	m_ObstructionManager.Init( m_nWidth, m_nHeight, flMinX, flMinY, flMaxX, flMaxY );

	byte curByte = Buffer.GetUnsignedChar();
	int nCurBitPos = 0;
	int nArrayPos = 0;

	for ( int j = 0; j < m_nHeight; ++j )
	{
		const int nGridPosY = m_nMinY + j;

		for ( int i = 0; i < m_nWidth; ++i )
		{
			const int nGridPosX = m_nMinX + i;

			const bool bTraversable = ( ( curByte & ( 1 << nCurBitPos ) ) ? true : false );

			CGridNavCell &cell = m_pCells[nArrayPos];
			cell.m_bTraversable = bTraversable;
			cell.m_nGridPosX = nGridPosX;
			cell.m_nGridPosY = nGridPosY;

			if ( !bTraversable )
			{
				// Create a permanent obstruction record here
				float x = GridPosToWorldCenterX( nGridPosX ) - m_flEdgeSize * 0.5f + DOTA_UNIT_COLLISION_PADDING;
				float y = GridPosToWorldCenterY( nGridPosY ) - m_flEdgeSize * 0.5f + DOTA_UNIT_COLLISION_PADDING;
				m_ObstructionManager.UpdateSquareObstruction( NULL, x, y, x + m_flEdgeSize - 2.f * DOTA_UNIT_COLLISION_PADDING, y + m_flEdgeSize - 2.f * DOTA_UNIT_COLLISION_PADDING );
			}

			++nArrayPos;

			++nCurBitPos;
			if ( nCurBitPos >= 8 )
			{
				curByte = Buffer.GetUnsignedChar();
				nCurBitPos = 0;
			}
		}
	}

	CGridNavCell::sm_nListIDBase = 0;

	m_nSectorWidth = ( m_nWidth - 1 ) / GRID_NAV_SECTOR_SIZE + 1;
	m_nSectorHeight = ( m_nHeight - 1 ) / GRID_NAV_SECTOR_SIZE + 1;

	m_pSectors = new CGridNavSector[ m_nSectorWidth * m_nSectorHeight ];

	// Initialize sector positions
	for ( int j = 0; j < m_nSectorHeight; ++j )
	{
		for ( int i = 0; i < m_nSectorWidth; ++i )
		{
			CGridNavSector &sector = GetSector( i, j );

			sector.m_nSectorX = i;
			sector.m_nSectorY = j;
		}
	}
}


ConVar dota_gridnav_show( "dota_gridnav_show", "0", FCVAR_CHEAT );

void CGridNav::PreClientUpdate()
{
	if ( !m_bLoaded )
		return;

	UpdateSectors();	

	// Visualize the grid if enabled
	if ( dota_gridnav_show.GetBool() )
	{
		const bool SNAP_EACH_CELL_TO_TERRAIN = true; // Downsides: More expensive to trace on each square each frame. Slopes facing away from view produce cells that appear to overlap.

		CBasePlayer *pPlayer = UTIL_PlayerByIndex( 1 );
		if ( !pPlayer )
			return;

		const Vector& vCamPos = pPlayer->GetAbsOrigin();
		const int nCenterGridPosX = WorldToGridPosX( vCamPos.x );
		const int nCenterGridPosY = WorldToGridPosY( vCamPos.y );

		const Vector vTraceStart( vCamPos.x, vCamPos.y, 3500.f );
		const Vector vTraceEnd( vCamPos.x, vCamPos.y, -3500.f );
		trace_t result;
		UTIL_TraceLine( vTraceStart, vTraceEnd, MASK_SOLID_BRUSHONLY, NULL, &result );

		float flGroundCenterZ = vTraceStart.z + result.fraction * ( vTraceEnd.z - vTraceStart.z );

		for ( int j = nCenterGridPosY + 4; j <= nCenterGridPosY + 20; ++j )
		{
			if ( j < m_nMinX || j > m_nMaxX )
				continue;

			const float y = GridPosToWorldCenterY( j );
			for ( int i = nCenterGridPosX - 15; i <= nCenterGridPosX + 15; ++i )
			{
				if ( i < m_nMinX )
					continue;

				if ( i > m_nMaxX )
					break;

				const float x = GridPosToWorldCenterX( i );

				if ( SNAP_EACH_CELL_TO_TERRAIN )
				{
					const Vector vTraceStart( x, y, 3500.f );
					const Vector vTraceEnd( x, y, -3500.f );
					trace_t result;
					CTraceFilterWorldOnly worldFilter;
					UTIL_TraceLine( vTraceStart, vTraceEnd, MASK_SOLID_BRUSHONLY, &worldFilter, &result );
					flGroundCenterZ = vTraceStart.z + result.fraction * ( vTraceEnd.z - vTraceStart.z );
				}

				const CGridNavCell& cell = GetCell( i, j );
				Color drawColor = ( cell.IsPassable() ? Color( 0, 255, 0, 50 ) : Color( 255, 0, 0, 50 ) );
				
				const float CENTER_TO_MARGIN = m_flEdgeSize * 0.5f * 0.9f;
				const Vector pCorners[] = {
					Vector( x - CENTER_TO_MARGIN, y + CENTER_TO_MARGIN, flGroundCenterZ ),
					Vector( x + CENTER_TO_MARGIN, y + CENTER_TO_MARGIN, flGroundCenterZ ),
					Vector( x + CENTER_TO_MARGIN, y - CENTER_TO_MARGIN, flGroundCenterZ ),
					Vector( x - CENTER_TO_MARGIN, y - CENTER_TO_MARGIN, flGroundCenterZ )
				};

				for ( int n = 0; n < 4; ++n )
				{
					int next = ( n + 1 ) % 4;
					NDebugOverlay::Line( pCorners[n], pCorners[next], drawColor.r(), drawColor.g(), drawColor.b(), true, NDEBUG_PERSIST_TILL_NEXT_SERVER );
				}

				// Draw portal square if in a portal
				int nSectorX = GridPosToSectorX( i );
				int nSectorY = GridPosToSectorY( j );
				CGridNavSector &sector = GetSector( nSectorX, nSectorY );
				if ( !sector.m_bDirty )
				{
					int nLeft, nRight, nBottom, nTop;
					GetSectorEdges( nLeft, nRight, nBottom, nTop, nSectorX, nSectorY );

					int pTestEdges[ 4 ] = { nTop, nRight, nBottom, nLeft };
					int pTestCoordinate[ 4 ] = { j, i, j, i };

					for ( int nWhichEdge = 0; nWhichEdge < 4; ++nWhichEdge )
					{
						if ( pTestEdges[ nWhichEdge ] != pTestCoordinate[ nWhichEdge ] )
							continue;

						CGridNavSectorPortal *portal = sector.GetPortal( i, j, nWhichEdge );
						if ( !portal )
							continue;

						const float CENTER_TO_INNER_MARGIN = m_flEdgeSize * 0.5f * 0.6f;
						const Vector pInnerCorners[] = {
							Vector( x - CENTER_TO_INNER_MARGIN, y + CENTER_TO_INNER_MARGIN, flGroundCenterZ ),
							Vector( x + CENTER_TO_INNER_MARGIN, y + CENTER_TO_INNER_MARGIN, flGroundCenterZ ),
							Vector( x + CENTER_TO_INNER_MARGIN, y - CENTER_TO_INNER_MARGIN, flGroundCenterZ ),
							Vector( x - CENTER_TO_INNER_MARGIN, y - CENTER_TO_INNER_MARGIN, flGroundCenterZ )							
						};

						int next = ( nWhichEdge + 1 ) % 4;
						NDebugOverlay::Line( pInnerCorners[nWhichEdge], pInnerCorners[next], 255, 255, 255, true, NDEBUG_PERSIST_TILL_NEXT_SERVER );
					}
				}
			}
		}
	}
}


void CGridNav::UpdateSectors( )
{
	Assert( m_pSectors );

	for ( int j = 0; j < m_nSectorHeight; ++j )
	{
		for ( int i = 0; i < m_nSectorWidth; ++i )
		{
			CGridNavSector &sector = GetSector( i, j );

			if( sector.m_bDirty )
			{
				BuildSector( sector ); // clears dirty flag
				return; // only one sector gets built per frame
			}
		}
	}
}


void CGridNav::BuildSector( CGridNavSector &sector )
{
	int nLeft, nRight, nBottom, nTop;
	GetSectorEdges( nLeft, nRight, nBottom, nTop, sector.m_nSectorX, sector.m_nSectorY );

	for ( int nSide = 0; nSide < 4; ++nSide ) // north, east, south, west
	{
		CUtlVector< CGridNavSectorPortal > &portalList = sector.m_Portals[ nSide ];
		portalList.RemoveAll();

		const int nDir = nSide * 2; // see GridNavDirection
		int dx, dy;
		DirectionToDXDY( (GridNavDirection)nDir, dx, dy );

		const int nIterateDX = abs( dy ); // iterate on opposite axis as edge direction
		const int nIterateDY = abs( dx );

		int nStartX, nStartY, nEdgeLength;

		switch( nDir )
		{
		case GRID_NAV_NORTH:
			nStartX = nLeft;
			nStartY = nTop;
			nEdgeLength = nRight - nLeft + 1;
			break;
		case GRID_NAV_EAST:
			nStartX = nRight;
			nStartY = nBottom;
			nEdgeLength = nTop - nBottom + 1;
			break;
		case GRID_NAV_SOUTH:
			nStartX = nLeft;
			nStartY = nBottom;
			nEdgeLength = nRight - nLeft + 1;
			break;
		default: // case GRID_NAV_WEST:
			nStartX = nLeft;
			nStartY = nBottom;
			nEdgeLength = nTop - nBottom + 1;
			break;
		}

		// If this edge is on a boundary, no portals.
		if ( OutOfBounds( nStartX + dx, nStartY + dy ) )
			continue;

		bool bPortalStarted = false;
		int nPortalStart = 0;

		// iterate on each cell on this edge to find portals
		for ( int i = 0; i < nEdgeLength; ++i )
		{
			const int x = nStartX + i * nIterateDX;
			const int y = nStartY + i * nIterateDY;

			Assert( !OutOfBounds( x, y ) );

			const int ax = x + dx; // adjacent x
			const int ay = y + dy;

			Assert( !OutOfBounds( ax, dy ) );

			CGridNavCell &cell = GetCell( x, y );
			CGridNavCell &adjCell = GetCell( ax, ay );

			if ( !bPortalStarted )
			{
				if ( cell.IsPassable() && adjCell.IsPassable() )
				{
					bPortalStarted = true;
					nPortalStart = i;
				}
			}
			else // bPortalStarted
			{
				if ( !cell.IsPassable() || !adjCell.IsPassable() )
				{
					bPortalStarted = false;
					portalList.AddToTail();
					CGridNavSectorPortal &portal = portalList[ portalList.Count() - 1 ];
					portal.m_nStartIndex = (char)nPortalStart;
					portal.m_nEndIndex = (char)( i - 1 );
					portal.m_nRegionID = -1;
					portal.m_pSector = &sector;
				}
			}
		}

		if ( bPortalStarted )
		{
			bPortalStarted = false;
			portalList.AddToTail();
			CGridNavSectorPortal &portal = portalList[ portalList.Count() - 1 ];
			portal.m_nStartIndex = (char)nPortalStart;
			portal.m_nEndIndex = (char)( nEdgeLength - 1 );
			portal.m_nRegionID = -1;
			portal.m_pSector = &sector;
		}
	}

	int nCurRegionID = 0;

	for ( int nSide = 0; nSide < 4; ++nSide )
	{
		CUtlVector< CGridNavSectorPortal > &portalList = sector.m_Portals[ nSide ];

		for ( int p = 0; p < portalList.Count(); ++p )
		{
			CGridNavSectorPortal &portal = portalList[p];

			if ( portal.m_nRegionID == -1 )
			{
				portal.m_nRegionID = nCurRegionID;

				FloodFillRegion( sector, portal, nLeft, nRight, nBottom, nTop, nCurRegionID, nSide, p );

				++nCurRegionID;

				continue;
			}

			int x, y;
			portal.GetMidpointXY( x, y, nSide, nLeft, nRight, nBottom, nTop );

			// Need to connect with other portals in this region and find costs.
			for ( int nInnerSide = nSide; nInnerSide < 4; ++nInnerSide )
			{
				CUtlVector< CGridNavSectorPortal > &innerPortalList = sector.m_Portals[ nInnerSide ];

				const int startInnerP = ( nInnerSide == nSide ? p + 1 : 0 );
				for ( int nInnerP = startInnerP; nInnerP < innerPortalList.Count(); ++nInnerP )
				{
					CGridNavSectorPortal &innerPortal = innerPortalList[ nInnerP ];

					// Ensure these two portals are in the same region
					if ( innerPortal.m_nRegionID != portal.m_nRegionID )
						continue;

					int ix, iy;
					innerPortal.GetMidpointXY( ix, iy, nInnerSide, nLeft, nRight, nBottom, nTop );

					const int nCost = ComputePortalConnectionCost( x, y, ix, iy, nLeft, nRight, nBottom, nTop );

					// Add connections in both directions
					portal.m_Connections.AddToTail();
					CGridNavSectorPortalConnection &connection = portal.m_Connections[ portal.m_Connections.Count() - 1 ];
					connection.m_nCost = nCost;
					connection.m_nWhichEdge = nInnerSide;
					connection.m_nPortalID = nInnerP;

					innerPortal.m_Connections.AddToTail();
					CGridNavSectorPortalConnection &innerConnection = innerPortal.m_Connections[ innerPortal.m_Connections.Count() - 1 ];
					innerConnection.m_nCost = nCost;
					innerConnection.m_nWhichEdge = nSide;
					innerConnection.m_nPortalID = p;
				}
			}
		}
	}

	sector.m_bDirty = false;
}


class RegionBounds
{
public:
	RegionBounds( int minX, int minY, int maxX, int maxY )
		: m_nMinX( minX ), m_nMinY( minY ), m_nMaxX( maxX ), m_nMaxY( maxY )
	{ }

	bool OutOfBounds( int x, int y ) { return !( m_nMinX <= x && x <= m_nMaxX && m_nMinY <= y && y <= m_nMaxY ); }

private:

	int m_nMinX, m_nMinY, m_nMaxX, m_nMaxY;
};


void CGridNav::FloodFillRegion( CGridNavSector &sector, CGridNavSectorPortal &portal, int nLeft, int nRight, int nBottom, int nTop, int nRegionID, int nWhichEdge, int nEdgeID )
{
	RegionBounds bounds( nLeft, nBottom, nRight, nTop );

	int nStartX, nStartY;
	portal.GetMidpointXY( nStartX, nStartY, nWhichEdge, nLeft, nRight, nBottom, nTop );

	const int OPEN_LIST = CGridNavCell::sm_nListIDBase + CGridNavCell::OPEN_LIST;
	const int CLOSED_LIST = CGridNavCell::sm_nListIDBase + CGridNavCell::CLOSED_LIST;
	CGridNavCell::sm_nListIDBase += 2;

	CGridNavCell &startCell = GetCell( nStartX, nStartY );

	Assert( startCell.IsPassable() );

	startCell.m_nListID = OPEN_LIST;
	startCell.m_nCost = 0;
	startCell.m_pOpenListNext = NULL;

	CGridNavNode *pOpenList = &startCell;

	while( 1 )
	{
		// Get lowest cost cell on the open list
		int nLowestCost = pOpenList->m_nCost;
		CGridNavNode **pBestPrevLink = &pOpenList;
		CGridNavNode *pBestNode = pOpenList;

		CGridNavNode **pPrevLink = &( pOpenList->m_pOpenListNext );
		CGridNavNode *pCurNode = pOpenList->m_pOpenListNext;

		while ( pCurNode )
		{
			int nCurCost = pCurNode->m_nCost;
			if ( nCurCost < nLowestCost )
			{
				nLowestCost = nCurCost;
				pBestPrevLink = pPrevLink;
				pBestNode = pCurNode;
			}

			pPrevLink = &(pCurNode->m_pOpenListNext);
			pCurNode = pCurNode->m_pOpenListNext;
		}

		// Remove lowest cost element from open list
		pCurNode = pBestNode;
		(*pBestPrevLink) = pCurNode->m_pOpenListNext;
		pCurNode->m_nListID = CLOSED_LIST;

		CGridNavCell &curCell = *static_cast< CGridNavCell* >( pCurNode );
		const int nPosX = curCell.m_nGridPosX;
		const int nPosY = curCell.m_nGridPosY;

		for ( int nDir = 0; nDir < 8; ++nDir )
		{
			int dx, dy;
			DirectionToDXDY( (GridNavDirection)nDir, dx, dy );

			const int nCurPosX = nPosX + dx;
			const int nCurPosY = nPosY + dy;

			if ( bounds.OutOfBounds( nCurPosX, nCurPosY ) )
				continue;

			CGridNavCell &testCell = GetCell( nCurPosX, nCurPosY );

			// Already on closed/open list? Skip.
			if ( testCell.m_nListID == CLOSED_LIST || testCell.m_nListID == OPEN_LIST )
				continue;

			// Can't traverse? Skip.
			if ( !testCell.IsPassable() )
				continue;

			// For diagonals, test adjacent cells for traversability as well.
			const bool bIsDiagonal = ( ( nDir & 0x1 ) != 0 ); // every other direction is diagonal
			if ( bIsDiagonal )
			{
				int nDirRight = ( ( nDir + 1 ) & 0x7 ); // % 8
				int nDirLeft = ( ( nDir + 7 ) & 0x7 ); // % 8

				int cdxR, cdyR;
				DirectionToDXDY( (GridNavDirection)nDirRight, cdxR, cdyR );
				const int cxR = nPosX + cdxR;
				const int cyR = nPosY + cdyR;
				if ( !bounds.OutOfBounds( cxR, cyR ) && !GetCell( cxR, cyR ).IsPassable() )
					continue;

				int cdxL, cdyL;
				DirectionToDXDY( (GridNavDirection)nDirLeft, cdxL, cdyL );
				const int cxL = nPosX + cdxL;
				const int cyL = nPosY + cdyL;
				if ( !bounds.OutOfBounds( cxL, cyL ) && !GetCell( cxL, cyL ).IsPassable() )
					continue;
			}

			const int nStepCost = ( bIsDiagonal ? 14 : 10 );
			const int nCost = curCell.m_nCost + nStepCost;

			// Add to open list
			testCell.m_nListID = OPEN_LIST;
			testCell.m_nCost = nCost;
			testCell.m_pOpenListNext = pOpenList;
			pOpenList = &testCell;
		}

		if ( pOpenList == NULL ) // No more cells to expand in the region.
			break;
	}

	// Now, connect the portals that were touched to the seed portal
	for ( int nSide = nWhichEdge; nSide < 4; ++nSide ) // Can start at current edge, portals on previous edges are already handled
	{
		CUtlVector< CGridNavSectorPortal > &portalList = sector.m_Portals[ nSide ];

		for ( int nPortal = 0; nPortal < portalList.Count(); ++nPortal )
		{
			CGridNavSectorPortal &curPortal = portalList[ nPortal ];

			if ( curPortal.m_nRegionID != -1 )
				continue; // already processed

			int x, y;
			curPortal.GetMidpointXY( x, y, nSide, nLeft, nRight, nBottom, nTop );

			CGridNavCell &cell = GetCell( x, y );
			if ( cell.m_nListID != CLOSED_LIST )
				continue; // wasn't touched by flood-fill, not in this region

			curPortal.m_nRegionID = nRegionID;

			const int nCost = cell.m_nCost;
			
			// Create a connection with this cost in both directions
			portal.m_Connections.AddToTail();
			CGridNavSectorPortalConnection &connection = portal.m_Connections[ portal.m_Connections.Count() - 1 ];
			connection.m_nCost = nCost;
			connection.m_nWhichEdge = nSide;
			connection.m_nPortalID = nPortal;

			curPortal.m_Connections.AddToTail();
			CGridNavSectorPortalConnection &curConnection = curPortal.m_Connections[ curPortal.m_Connections.Count() - 1 ];
			curConnection.m_nCost = nCost;
			curConnection.m_nWhichEdge = nWhichEdge;
			curConnection.m_nPortalID = nEdgeID;
		}
	}
}


int CGridNav::ComputePortalConnectionCost( int nStartX, int nStartY, int nGoalX, int nGoalY, int nLeft, int nRight, int nBottom, int nTop )
{
	RegionBounds bounds( nLeft, nBottom, nRight, nTop );

	Assert( !bounds.OutOfBounds( nStartX, nStartY ) );
	Assert( !bounds.OutOfBounds( nGoalX, nGoalY ) );

	const int OPEN_LIST = CGridNavCell::sm_nListIDBase + CGridNavCell::OPEN_LIST;
	const int CLOSED_LIST = CGridNavCell::sm_nListIDBase + CGridNavCell::CLOSED_LIST;
	CGridNavCell::sm_nListIDBase += 2;
	
	CGridNavCell &goalCell = GetCell( nGoalX, nGoalY );
	CGridNavCell &startCell = GetCell( nStartX, nStartY );

	startCell.m_nListID = OPEN_LIST;
	startCell.m_nHeuristic = CalculateHeuristic( nStartX - nGoalX, nStartY - nGoalY );
	startCell.m_nCost = 0;
	startCell.m_pOpenListNext = NULL;
	startCell.m_pParent = NULL;

	CGridNavNode *pOpenList = &startCell;

	while ( pOpenList != NULL )
	{
		// Get lowest score cell on the open list
		int nLowestScore = pOpenList->m_nHeuristic + pOpenList->m_nCost;
		CGridNavNode **pBestPrevLink = &pOpenList;
		CGridNavNode *pBestNode = pOpenList;

		CGridNavNode **pPrevLink = &(pOpenList->m_pOpenListNext);
		CGridNavNode *pCurNode = pOpenList->m_pOpenListNext;

		while ( pCurNode )
		{
			int nCurScore = pCurNode->m_nCost + pCurNode->m_nHeuristic;
			if ( nCurScore < nLowestScore )
			{
				nLowestScore = nCurScore;
				pBestPrevLink = pPrevLink;
				pBestNode = pCurNode;
			}

			pPrevLink = &(pCurNode->m_pOpenListNext);
			pCurNode = pCurNode->m_pOpenListNext;
		}

		// Remove lowest score element from open list
		pCurNode = pBestNode;
		(*pBestPrevLink) = pCurNode->m_pOpenListNext;
		pCurNode->m_nListID = CLOSED_LIST;

		CGridNavCell *pCurCell = static_cast< CGridNavCell* >( pCurNode );

		// Goal?
		if ( pCurCell == &goalCell )
		{
			return pCurCell->m_nCost;
		}

		const int nPosX = pCurCell->m_nGridPosX;
		const int nPosY = pCurCell->m_nGridPosY;

		// Check adjacent cells
		for ( int nDir = 0; nDir < 8; ++nDir )
		{
			int dx, dy;
			DirectionToDXDY( (GridNavDirection)nDir, dx, dy );

			const int nTestPosX = nPosX + dx;
			const int nTestPosY = nPosY + dy;

			if ( bounds.OutOfBounds( nTestPosX, nTestPosY ) )
				continue;

			CGridNavCell &testCell = GetCell( nTestPosX, nTestPosY );

			// Already on closed list? Skip.
			if ( testCell.m_nListID == CLOSED_LIST )
				continue;

			// Can't traverse? Skip.
			if ( !testCell.IsPassable() )
				continue;

			// For diagonals, test adjacent cells for traversability as well.
			const bool bIsDiagonal = ( ( nDir & 0x1 ) != 0 ); // every other direction is diagonal
			if ( bIsDiagonal )
			{
				int nDirRight = ( ( nDir + 1 ) & 0x7 ); // % 8
				int nDirLeft = ( ( nDir + 7 ) & 0x7 ); // % 8

				int cdxR, cdyR;
				DirectionToDXDY( (GridNavDirection)nDirRight, cdxR, cdyR );
				const int cxR = nPosX + cdxR;
				const int cyR = nPosY + cdyR;
				if ( !bounds.OutOfBounds( cxR, cyR ) && !GetCell( cxR, cyR ).IsPassable() )
					continue;

				int cdxL, cdyL;
				DirectionToDXDY( (GridNavDirection)nDirLeft, cdxL, cdyL );
				const int cxL = nPosX + cdxL;
				const int cyL = nPosY + cdyL;
				if ( !bounds.OutOfBounds( cxL, cyL ) && !GetCell( cxL, cyL ).IsPassable() )
					continue;
			}

			const int nStepCost = ( bIsDiagonal ? 14 : 10 );
			const int nCost = pCurCell->m_nCost + nStepCost;

			// If it's not on the open list, add it.
			if ( testCell.m_nListID != OPEN_LIST )
			{
				const int nHeuristic = CalculateHeuristic( nTestPosX - nGoalX, nTestPosY - nGoalY );

				testCell.m_nListID = OPEN_LIST;
				testCell.m_pParent = pCurCell;
				testCell.m_nHeuristic = nHeuristic;
				testCell.m_nCost = nCost;
				testCell.m_pOpenListNext = pOpenList;
				pOpenList = &testCell;

				continue;
			}

			// Already on the open list. Update it if the cost from the current cell is less.
			if ( nCost < testCell.m_nCost )
			{
				testCell.m_nCost = nCost;
				testCell.m_pParent = pCurCell;
			}
		}
	}

	// Should never get here. Flood fill touched both these cells, so a path should have been found.
	Assert( false );
	return 99999; 
}


PathResult CGridNav::BuildPath( int nStartGridPosX, int nStartGridPosY, int nGoalGridPosX, int nGoalGridPosY, CUtlVector< GridNavDirection > &path )
{
	VPROF_BUDGET( "CGridNav::BuildPath", "DOTA::Pathfinding" );

	if ( !m_bLoaded )
		return GRID_NAV_PATH_FAILED;

	// Ensure start and goal are in-bounds
	nStartGridPosX = MAX( m_nMinX, MIN( nStartGridPosX, m_nMaxX ) );
	nStartGridPosY = MAX( m_nMinY, MIN( nStartGridPosY, m_nMaxY ) );
	nGoalGridPosX = MAX( m_nMinX, MIN( nGoalGridPosX, m_nMaxX ) );
	nGoalGridPosY = MAX( m_nMinY, MIN( nGoalGridPosY, m_nMaxY ) );

	bool bGoalIsEnclosed = IsEnclosed( nGoalGridPosX, nGoalGridPosY );

	CGridNavCell &goalCell = GetCell( nGoalGridPosX, nGoalGridPosY );
	CGridNavCell &startCell = GetCell( nStartGridPosX, nStartGridPosY );

	// Can't build paths starting from a blocked cell
	if ( !startCell.IsPassable() )
		return GRID_NAV_PATH_FAILED;

	const int nGoalSectorX = GridPosToSectorX( nGoalGridPosX );
	const int nGoalSectorY = GridPosToSectorY( nGoalGridPosY );
	CGridNavSector &goalSector = GetSector( nGoalSectorX, nGoalSectorY );

	const int OPEN_LIST = CGridNavCell::sm_nListIDBase + CGridNavCell::OPEN_LIST;
	const int CLOSED_LIST = CGridNavCell::sm_nListIDBase + CGridNavCell::CLOSED_LIST;
	CGridNavCell::sm_nListIDBase += 2;

	startCell.m_nListID = OPEN_LIST;
	startCell.m_nHeuristic = CalculateHeuristic( nStartGridPosX - nGoalGridPosX, nStartGridPosY - nGoalGridPosY );
	startCell.m_nCost = 0;
	startCell.m_pOpenListNext = NULL;
	startCell.m_pParent = NULL;

	CGridNavNode *pOpenList = &startCell;

	CGridNavNode *pClosestNode = &startCell;
	int nBestHeuristic = startCell.m_nHeuristic;

	bool bBeenCloseToGoal = false;
	int nCloseScore = 0;

	while ( pOpenList != NULL )
	{
		// Get lowest score node on the open list
		int nLowestScore = pOpenList->m_nHeuristic + pOpenList->m_nCost;
		CGridNavNode **pBestPrevLink = &pOpenList;
		CGridNavNode *pBestNode = pOpenList;

		CGridNavNode **pPrevLink = &(pOpenList->m_pOpenListNext);
		CGridNavNode *pCurNode = pOpenList->m_pOpenListNext;
		
		while ( pCurNode )
		{
			int nCurScore = pCurNode->m_nCost + pCurNode->m_nHeuristic;
			if ( nCurScore < nLowestScore )
			{
				nLowestScore = nCurScore;
				pBestPrevLink = pPrevLink;
				pBestNode = pCurNode;
			}

			pPrevLink = &(pCurNode->m_pOpenListNext);
			pCurNode = pCurNode->m_pOpenListNext;
		}

		// Remove lowest score element from open list
		pCurNode = pBestNode;
		(*pBestPrevLink) = pCurNode->m_pOpenListNext;
		pCurNode->m_nListID = CLOSED_LIST;

		// Goal?
		if ( pCurNode == &goalCell )
		{
			break;
		}

		// If goal is enclosed and we have been near the goal, abort once we start pulling open list tiles that are further away.
		//  Avoids flood-filling the map.
		if ( bGoalIsEnclosed && bBeenCloseToGoal )
		{
			const int ABORT_COST_DELTA = 100;
			if ( pCurNode->m_nHeuristic + pCurNode->m_nCost > nCloseScore + ABORT_COST_DELTA )
			{
				break;
			}
		}
		
		if ( !pCurNode->m_bIsPortal ) // Current node is a cell
		{
			CGridNavCell *pCurCell = static_cast< CGridNavCell* >( pCurNode );

			const int nPosX = pCurCell->m_nGridPosX;
			const int nPosY = pCurCell->m_nGridPosY;

			const int nSectorX = GridPosToSectorX( nPosX );
			const int nSectorY = GridPosToSectorY( nPosY );

			// Check adjacent cells
			for ( int nDir = 0; nDir < 8; ++nDir )
			{
				int dx, dy;
				DirectionToDXDY( (GridNavDirection)nDir, dx, dy );
				
				const int nTestPosX = nPosX + dx;
				const int nTestPosY = nPosY + dy;

				if ( OutOfBounds( nTestPosX, nTestPosY ) )
					continue;

				CGridNavCell &testCell = GetCell( nTestPosX, nTestPosY );

				// Already on closed list? Skip.
				if ( testCell.m_nListID == CLOSED_LIST )
					continue;

				// Can't traverse? Skip.
				if ( !testCell.IsPassable() )
					continue;

				const int nTestSectorX = GridPosToSectorX( nTestPosX );
				const int nTestSectorY = GridPosToSectorY( nTestPosY );

				const bool bIsDiagonal = ( ( nDir & 0x1 ) != 0 ); // every other direction is diagonal

				// Crossing a sector border?
				if ( nSectorX != nTestSectorX || nSectorY != nTestSectorY )
				{
					// Can't cross sector borders diagonally. Simplifies logic.
					if ( bIsDiagonal )
						continue;

					// Only use this portal if the sector isn't dirty and it's not the goal sector
					CGridNavSector &testSector = GetSector( nTestSectorX, nTestSectorY );
					if ( !testSector.m_bDirty && &testSector != &goalSector )
					{
						const int nEdge = nDir >> 1;
						const int nTestEdge = ( nEdge + 2 ) & 0x3;

						CGridNavSectorPortal *pTestPortal = testSector.GetPortal( nTestPosX, nTestPosY, nTestEdge );
						Assert( pTestPortal );

						CGridNavSector &sector = GetSector( nSectorX, nSectorY );
						CGridNavSectorPortal *pPortal = sector.GetPortal( nPosX, nPosY, nEdge ); // pPortal may be NULL if the sector is dirty

						// A portal on the closed list is a dead end
						if ( pTestPortal->m_nListID == CLOSED_LIST )
							continue;

						// Don't use portals until we have spent enough cost getting away from the start cell unless it's already on the open list
						const int MIN_COST_BEFORE_PORTAL_USE = 300;
						if ( pCurCell->m_nCost >= MIN_COST_BEFORE_PORTAL_USE || pTestPortal->m_nListID == OPEN_LIST )
						{
							const int nCost = pCurCell->m_nCost + 10;

							// If it's not on the open list, add it
							if ( pTestPortal->m_nListID != OPEN_LIST )
							{
								// Crossing this portal for the first time. Close the near side.
								if ( pPortal )
								{
									Assert( pPortal->m_nListID != OPEN_LIST );
									pPortal->m_nListID = CLOSED_LIST;
								}

								int nLeft, nRight, nBottom, nTop;
								GetSectorEdges( nLeft, nRight, nBottom, nTop, testSector.m_nSectorX, testSector.m_nSectorY );

								int nTestPortalX, nTestPortalY;
								pTestPortal->GetMidpointXY( nTestPortalX, nTestPortalY, nTestEdge, nLeft, nRight, nBottom, nTop );
								const int nHeuristic = CalculateHeuristic( nTestPortalX - nGoalGridPosX, nTestPortalY - nGoalGridPosY );

								pTestPortal->m_nListID = OPEN_LIST;
								pTestPortal->m_pParent = pCurCell;
								pTestPortal->m_nHeuristic = nHeuristic;
								pTestPortal->m_nCost = nCost;
								pTestPortal->m_pOpenListNext = pOpenList;
								pOpenList = pTestPortal;

								// Track closest node to goal encountered
								if ( nHeuristic < nBestHeuristic )
								{
									nBestHeuristic = nHeuristic;
									pClosestNode = pTestPortal;
								}

								// Track if we are close to the goal
								const int CLOSE_HEURISTIC_RANGE = 150;
								if ( !bBeenCloseToGoal && nHeuristic < CLOSE_HEURISTIC_RANGE )
								{
									bBeenCloseToGoal = true;
									nCloseScore = nHeuristic + nCost;
								}

								continue;
							}
							
							// Already on the open list. Update it if the cost from the current cell is less.
							if ( nCost < pTestPortal->m_nCost )
							{
								pTestPortal->m_nCost = nCost;
								pTestPortal->m_pParent = pCurCell;
							}
							continue;
						}

						// We have chosen not to use this portal because our cost is not yet high enough. Close this portal on both sides so it will not be used.
						if ( pPortal )
						{
							Assert( pPortal->m_nListID != OPEN_LIST );
							pPortal->m_nListID = CLOSED_LIST;
						}
						
						Assert( pTestPortal->m_nListID != OPEN_LIST );
						pTestPortal->m_nListID = CLOSED_LIST;
					}
				}

				// For diagonals, test adjacent cells for traversability as well.
				if ( bIsDiagonal )
				{
					int nDirRight = ( ( nDir + 1 ) & 0x7 ); // % 8
					int nDirLeft = ( ( nDir + 7 ) & 0x7 ); // % 8

					int cdxR, cdyR;
					DirectionToDXDY( (GridNavDirection)nDirRight, cdxR, cdyR );
					const int cxR = nPosX + cdxR;
					const int cyR = nPosY + cdyR;
					if ( !OutOfBounds( cxR, cyR ) && !GetCell( cxR, cyR ).IsPassable() )
						continue;

					int cdxL, cdyL;
					DirectionToDXDY( (GridNavDirection)nDirLeft, cdxL, cdyL );
					const int cxL = nPosX + cdxL;
					const int cyL = nPosY + cdyL;
					if ( !OutOfBounds( cxL, cyL ) && !GetCell( cxL, cyL ).IsPassable() )
						continue;
				}

				const int nStepCost = ( bIsDiagonal ? 14 : 10 );
				const int nCost = pCurCell->m_nCost + nStepCost;

				// If it's not on the open list, add it.
				if ( testCell.m_nListID != OPEN_LIST )
				{
					const int nHeuristic = CalculateHeuristic( nTestPosX - nGoalGridPosX, nTestPosY - nGoalGridPosY );

					testCell.m_nListID = OPEN_LIST;
					testCell.m_pParent = pCurCell;
					testCell.m_nHeuristic = nHeuristic;
					testCell.m_nCost = nCost;
					testCell.m_pOpenListNext = pOpenList;
					pOpenList = &testCell;

					// Track closest node to goal encountered
					if ( nHeuristic < nBestHeuristic )
					{
						nBestHeuristic = nHeuristic;
						pClosestNode = &testCell;
					}

					// Track if we are close to the goal
					const int CLOSE_HEURISTIC_RANGE = 150;
					if ( !bBeenCloseToGoal && nHeuristic < CLOSE_HEURISTIC_RANGE )
					{
						bBeenCloseToGoal = true;
						nCloseScore = nHeuristic + nCost;
					}

					continue;
				}

				// Already on the open list. Update it if the cost from the current cell is less.
				if ( nCost < testCell.m_nCost )
				{
					testCell.m_nCost = nCost;
					testCell.m_pParent = pCurCell;
				}
			}
		}
		else // Current node is a portal
		{
			CGridNavSectorPortal *pCurPortal = static_cast< CGridNavSectorPortal* >( pCurNode );
			CGridNavSector &curSector = *(pCurPortal->m_pSector);

			int nLeft, nRight, nBottom, nTop;
			GetSectorEdges( nLeft, nRight, nBottom, nTop, curSector.m_nSectorX, curSector.m_nSectorY );

			for ( int i = 0; i < pCurPortal->m_Connections.Count(); ++i )
			{
				CGridNavSectorPortalConnection connection = pCurPortal->m_Connections[ i ];

				const int nCost = pCurPortal->m_nCost + connection.m_nCost + 10; // 10 more to step over the boundary

				CGridNavSectorPortal *pPortal = &curSector.m_Portals[ connection.m_nWhichEdge ][ connection.m_nPortalID ];

				int nPortalX, nPortalY;
				pPortal->GetMidpointXY( nPortalX, nPortalY, connection.m_nWhichEdge, nLeft, nRight, nBottom, nTop );

				int dx, dy;
				DirectionToDXDY( (GridNavDirection)( connection.m_nWhichEdge * 2 ), dx, dy );

				int nTestPortalX = nPortalX + dx;
				int nTestPortalY = nPortalY + dy;

				Assert( !OutOfBounds( nTestPortalX, nTestPortalY ) );

				int nTestSectorX = GridPosToSectorX( nTestPortalX );
				int nTestSectorY = GridPosToSectorY( nTestPortalY );

				CGridNavSector &testSector = GetSector( nTestSectorX, nTestSectorY );

				// If the test sector is dirty or the goal sector, switch back to tiles
				if ( testSector.m_bDirty || &testSector == &goalSector )
				{
					// Close far end of the portal
					if ( !testSector.m_bDirty )
					{
						CGridNavSectorPortal *pTestPortal = testSector.GetPortal( nTestPortalX, nTestPortalY, ( connection.m_nWhichEdge + 2 ) & 0x3 );
						Assert( pTestPortal );
						Assert( pTestPortal->m_nListID != OPEN_LIST );
						pTestPortal->m_nListID = CLOSED_LIST;
					}

					CGridNavCell &testCell = GetCell( nTestPortalX, nTestPortalY );
					Assert( testCell.IsPassable() );

					if ( testCell.m_nListID == CLOSED_LIST )
						continue;

					// If it's not on the open list, add it.
					if ( testCell.m_nListID != OPEN_LIST )
					{
						const int nHeuristic = CalculateHeuristic( nTestPortalX - nGoalGridPosX, nTestPortalY - nGoalGridPosY );

						testCell.m_nListID = OPEN_LIST;
						testCell.m_pParent = pCurPortal;
						testCell.m_nHeuristic = nHeuristic;
						testCell.m_nCost = nCost;
						testCell.m_pOpenListNext = pOpenList;
						pOpenList = &testCell;

						// Track closest node to goal encountered
						if ( nHeuristic < nBestHeuristic )
						{
							nBestHeuristic = nHeuristic;
							pClosestNode = &testCell;
						}

						// Track if we are close to the goal
						const int CLOSE_HEURISTIC_RANGE = 150;
						if ( !bBeenCloseToGoal && nHeuristic < CLOSE_HEURISTIC_RANGE )
						{
							bBeenCloseToGoal = true;
							nCloseScore = nHeuristic + nCost;
						}

						continue;
					}

					// Already on the open list. Update it if the cost from the current portal is less.
					if ( nCost < testCell.m_nCost )
					{
						testCell.m_nCost = nCost;
						testCell.m_pParent = pCurPortal;
					}
				}
				else // Using the portal
				{
					CGridNavSectorPortal *pTestPortal = testSector.GetPortal( nTestPortalX, nTestPortalY, ( connection.m_nWhichEdge + 2 ) & 0x3 );
					Assert( pTestPortal );

					if ( pTestPortal->m_nListID == CLOSED_LIST )
						continue;

					// If it's not on the open list, add it.
					if ( pTestPortal->m_nListID != OPEN_LIST )
					{
						const int nHeuristic = CalculateHeuristic( nTestPortalX - nGoalGridPosX, nTestPortalY - nGoalGridPosY );

						pTestPortal->m_nListID = OPEN_LIST;
						pTestPortal->m_pParent = pCurPortal;
						pTestPortal->m_nHeuristic = nHeuristic;
						pTestPortal->m_nCost = nCost;
						pTestPortal->m_pOpenListNext = pOpenList;
						pOpenList = pTestPortal;

						// Track closest node to goal encountered
						if ( nHeuristic < nBestHeuristic )
						{
							nBestHeuristic = nHeuristic;
							pClosestNode = pTestPortal;
						}

						// Track if we are close to the goal
						const int CLOSE_HEURISTIC_RANGE = 150;
						if ( !bBeenCloseToGoal && nHeuristic < CLOSE_HEURISTIC_RANGE )
						{
							bBeenCloseToGoal = true;
							nCloseScore = nHeuristic + nCost;
						}

						continue;
					}

					// Already on the open list. Update it if the cost from the current portal is less.
					if ( nCost < pTestPortal->m_nCost )
					{
						pTestPortal->m_nCost = nCost;
						pTestPortal->m_pParent = pCurPortal;
					}
				}
			}
		}
	}

	// Find the furthest cell before any portal, as well as the number of path steps to that cell.
	CGridNavNode *pNode = pClosestNode;
	CGridNavNode *pFinalNode = pNode;
	bool bOnPortal = false;
	int nPathSteps = -1;
	PathResult result = GRID_NAV_PATH_COMPLETE;
	while( pNode )
	{
		if ( bOnPortal )
		{
			if( !pNode->m_bIsPortal )
			{
				bOnPortal = false;
				pFinalNode = pNode;
				nPathSteps = 0;
			}
		}
		else // !bOnPortal
		{
			++nPathSteps;

			if ( pNode->m_bIsPortal )
			{
				bOnPortal = true;
				pFinalNode = NULL;
				nPathSteps = 0;
				result = GRID_NAV_PATH_PARTIAL;
			}
		}

		pNode = pNode->m_pParent;
	}

	Assert( pFinalNode );
	Assert( nPathSteps >= 0 );

	CGridNavCell *pFinalCell = static_cast< CGridNavCell* >( pFinalNode );

	// Reserve enough space to cover the entire path
	path.SetSize( nPathSteps );

	// Follow parent links from goal to start to build path
	CGridNavCell *pCell = pFinalCell;
	for ( int j = nPathSteps - 1; j >= 0; --j )
	{
		CGridNavCell *pParent = static_cast< CGridNavCell* >( pCell->m_pParent );

		const int cx = pCell->m_nGridPosX;
		const int cy = pCell->m_nGridPosY;
		const int px = pParent->m_nGridPosX;
		const int py = pParent->m_nGridPosY;

		if ( cx < px )
		{
			if ( cy < py )
			{
				path[ j ] = GRID_NAV_SOUTH_WEST;
			}
			else if ( cy > py )
			{
				path[ j ] = GRID_NAV_NORTH_WEST;
			}
			else
			{
				path[ j ] = GRID_NAV_WEST;
			}
		}
		else if ( cx > px )
		{
			if ( cy < py )
			{
				path[ j ] = GRID_NAV_SOUTH_EAST;
			}
			else if ( cy > py )
			{
				path[ j ] = GRID_NAV_NORTH_EAST;
			}
			else
			{
				path[ j ] = GRID_NAV_EAST;
			}
		}
		else if ( cy < py )
		{
			path[ j ] = GRID_NAV_SOUTH;
		}
		else
		{
			path[ j ] = GRID_NAV_NORTH;
		}

		pCell = static_cast< CGridNavCell* >( pCell->m_pParent );
	}

	return result;
}


void CGridNav::FindClosePassableCell( int nGridPosX, int nGridPosY, int nBiasGridPosX, int nBiasGridPosY, int &nPassableX, int &nPassableY, IFindClosePassableCellFilter *filter )
{
	// Ensure return values are initialized
	nPassableX = 0;
	nPassableY = 0;

	// Ignore out of bounds requests
	if ( OutOfBounds( nGridPosX, nGridPosY ) )
		return;

	// If requested tile is passable, trivial
	CGridNavCell &startCell = GetCell( nGridPosX, nGridPosY );
	if ( startCell.IsPassable() )
	{
		if ( !filter || (*filter)( startCell ) )
		{
			nPassableX = nGridPosX;
			nPassableY = nGridPosY;
			return;
		}
	}

	// Expand search in diamond rings until we find a passable tile
	const int dx[4] = { 1, 1, -1, -1 };
	const int dy[4] = { 1, -1, -1, 1 };
	for ( int nRadius = 1; nRadius < m_nWidth + m_nHeight - 1; ++nRadius ) // Will end up covering every tile of map if necessary
	{
		// Starting position is to the left of the requested cell
		int x = nGridPosX - nRadius;
		int y = nGridPosY;

		bool bFoundPassable = false;
		int nBestX = 0;
		int nBestY = 0;
		int nBestDistance = 0;

		// Diamond goes clockwise
		for ( int i = 0; i < 4; ++i )
		{
			for ( int n = 0; n < nRadius; ++n )
			{
				if ( !OutOfBounds( x, y ) )
				{
					CGridNavCell &cell = GetCell( x, y );

					if( cell.IsPassable() )
					{
						const int distance = abs( nBiasGridPosX - x ) + abs( nBiasGridPosY - y );

						// Found a passable cell! Best yet?
						if ( !bFoundPassable || distance < nBestDistance )
						{
							// Make sure there's no filter, or if it exists, it passes
							if ( !filter || (*filter)( cell ) )
							{
								bFoundPassable = true;
								nBestX = x;
								nBestY = y;
								nBestDistance = distance;
							}
						}
					}
				}

				x += dx[ i ];
				y += dy[ i ];
			}
		}

		if ( bFoundPassable )
		{
			nPassableX = nBestX;
			nPassableY = nBestY;
			return;
		}
	}
}


CFindClosePassableCellPhysicalFilter::CFindClosePassableCellPhysicalFilter( CBaseEntity *entity )
	: m_entity ( entity )
	, m_vReturnPosition( 0.0f, 0.0f, 0.0f )
{
	entity->CollisionProp()->WorldSpaceAABB( &m_vHullMins, &m_vHullMaxs );
	m_vHullMins -= entity->GetAbsOrigin();
	m_vHullMaxs -= entity->GetAbsOrigin();
	
	// Add padding to the box
	float flPadSize = 10;
	Vector vTestMins = m_vHullMins - Vector( flPadSize, flPadSize, 0 );
	Vector vTestMaxs = m_vHullMaxs + Vector( flPadSize, flPadSize, 0 );
}

Vector DropToGround( CBaseEntity *pMainEnt, const Vector &vPos, const Vector &vMins, const Vector &vMaxs );
bool UTIL_DOTA_IsSpaceEmpty( CBaseEntity *pMainEnt, const Vector &vOrigin, const Vector &vMin, const Vector &vMax );

bool CFindClosePassableCellPhysicalFilter::operator() ( CGridNavCell &cell )
{
	Vector pos( 0.f, 0.f, 0.f );
	pos.x = g_GridNav.GridPosToWorldCenterX( cell.GetGridPosX() );
	pos.y = g_GridNav.GridPosToWorldCenterY( cell.GetGridPosY() );

	Vector onGround = DropToGround( m_entity, pos, m_vHullMins, m_vHullMaxs );

	if ( UTIL_DOTA_IsSpaceEmpty( m_entity, onGround, m_vHullMins, m_vHullMaxs ) )
	{
		m_vReturnPosition = onGround;
		return true;
	}

	return false;
}


bool CGridNav::IsEnclosed( int nTestPosX, int nTestPosY )
{
	Assert( m_pCells );
	Assert( !OutOfBounds( nTestPosX, nTestPosY ) );

	const int MAX_ENCLOSED_TILES = 60; // Areas larger than this many tiles are treated as non-enclosed.

	const int OPEN_LIST = CGridNavCell::sm_nListIDBase + CGridNavCell::OPEN_LIST;
	const int CLOSED_LIST = CGridNavCell::sm_nListIDBase + CGridNavCell::CLOSED_LIST;
	CGridNavCell::sm_nListIDBase += 2;

	CGridNavCell &startCell = GetCell( nTestPosX, nTestPosY );

	if ( !startCell.IsPassable() )
		return true;

	startCell.m_nListID = OPEN_LIST;
	startCell.m_pOpenListNext = NULL;

	CGridNavNode *pOpenList = &startCell;

	for ( int nTilesFilled = 0; nTilesFilled < MAX_ENCLOSED_TILES; ++nTilesFilled )
	{
		CGridNavCell &curCell = *static_cast< CGridNavCell* >( pOpenList );
		const int nPosX = curCell.m_nGridPosX;
		const int nPosY = curCell.m_nGridPosY;
		curCell.m_nListID = CLOSED_LIST;

		pOpenList = curCell.m_pOpenListNext;

		for ( int nDir = 0; nDir < 8; nDir += 2 ) // Only cardinal directions
		{
			int dx, dy;
			DirectionToDXDY( (GridNavDirection)nDir, dx, dy );

			const int nCurPosX = nPosX + dx;
			const int nCurPosY = nPosY + dy;

			if ( OutOfBounds( nCurPosX, nCurPosY ) )
				continue;

			CGridNavCell &sideCell = GetCell( nCurPosX, nCurPosY );

			// Already on closed/open list? Skip.
			if ( sideCell.m_nListID == CLOSED_LIST || sideCell.m_nListID == OPEN_LIST )
				continue;

			// Can't traverse? Skip.
			if ( !sideCell.IsPassable() )
				continue;

			// Add to open list
			sideCell.m_nListID = OPEN_LIST;
			sideCell.m_pOpenListNext = pOpenList;
			pOpenList = &sideCell;
		}

		if ( pOpenList == NULL ) // No more cells to expand from in this region. It's enclosed.
			return true;
	}

	return false;
}


bool CGridNav::IsStripClear( EHANDLE &entity, const Vector &vEnd ) const
{
	Assert( m_bLoaded );

	CDOTA_BaseNPC *baseNPC = ToDOTABaseNPC( entity.Get() );

	Assert( baseNPC );

	const float flRadius = baseNPC->GetHullRadius();

	const Vector vCurPos = entity->GetAbsOrigin();

	const Vector vToEndPos = vEnd - vCurPos;
	const float flToEndPosLenSqu = vToEndPos.Length2DSqr();
	if ( flToEndPosLenSqu < 0.001 )
	{
		const int nGridPosX = WorldToGridPosX( vCurPos.x );
		const int nGridPosY = WorldToGridPosY( vCurPos.y );
		if ( OutOfBounds( nGridPosX, nGridPosY ) )
			return false;
		return GetCell( nGridPosX, nGridPosY ).IsPassable();
	}

	Vector vToEndPosDir = vToEndPos;
	vToEndPosDir.z = 0.0f;
	vToEndPosDir.NormalizeInPlace();

	Vector vSideDir = vToEndPosDir.Cross( Vector( 0.f, 0.f, 1.f ) );
	Vector vSide = vSideDir * flRadius;

	if ( g_GridNav.IsLineClear( vCurPos + vSide, vEnd + vSide ) && 
		g_GridNav.IsLineClear( vCurPos - vSide, vEnd - vSide ) )
	{
		return true;
	}

	return false;
}


bool CGridNav::IsLineClear( const Vector &vStart, const Vector &vEnd ) const
{
	Assert( m_pCells );
	
	const int nStartGridPosX = WorldToGridPosX( vStart.x );
	const int nStartGridPosY = WorldToGridPosY( vStart.y );
	const int nEndGridPosX = WorldToGridPosX( vEnd.x );
	const int nEndGridPosY = WorldToGridPosY( vEnd.y );

	if ( OutOfBounds( nStartGridPosX, nStartGridPosY ) || OutOfBounds( nEndGridPosX, nEndGridPosY ) )
		return false;

	// Handle trivial case start=end
	if ( nStartGridPosX == nEndGridPosX && nStartGridPosY == nEndGridPosY )
	{
		return GetCell( nStartGridPosX, nStartGridPosY ).IsPassable();
	}

	float dx = vEnd.x - vStart.x;
	float dy = vEnd.y - vStart.y;

	Vector2D vDir( dx, dy );
	vDir.NormalizeInPlace();

	// Pure horizontal tests
	if ( nStartGridPosY == nEndGridPosY || abs( vDir.y ) < .001f )
	{
		int nDir = ( nEndGridPosX > nStartGridPosX ? 1 : -1 );
		for ( int i = nStartGridPosX; i != nEndGridPosX + nDir; i += nDir )
		{
			if ( !GetCell( i, nStartGridPosY ).IsPassable() )
			{
				return false;
			}
		}
		return true;
	}

	// Pure vertical tests
	if ( nStartGridPosX == nEndGridPosX || abs( vDir.x ) < .001f )
	{
		int nDir = ( nEndGridPosY > nStartGridPosY ? 1 : -1 );
		for ( int i = nStartGridPosY; i != nEndGridPosY + nDir; i += nDir )
		{
			if ( !GetCell( nStartGridPosX, i ).IsPassable() )
			{
				return false;
			}
		}
		return true;
	}

	const float flInvDirX = 1.0f / vDir.x;
	const float flInvDirY = 1.0f / vDir.y;

	float x = vStart.x;
	float y = vStart.y;

	const float flXDir = ( dx > 0.0f ? 1.0f : -1.0f );
	const float flYDir = ( dy > 0.0f ? 1.0f : -1.0f );
	
	const int nXDir = ( dx > 0.0f ? 1 : -1 );
	const int nYDir = ( dy > 0.0f ? 1 : -1 );

	int nCellX = nStartGridPosX;
	int nCellY = nStartGridPosY;

	float flBorderX = GridPosToWorldCenterX( WorldToGridPosX( x ) ) - m_flEdgeSize * 0.5f;
	float flBorderY = GridPosToWorldCenterY( WorldToGridPosY( y ) ) - m_flEdgeSize * 0.5f;

	if ( dx > 0.0f )
	{
		flBorderX += m_flEdgeSize;
	}

	if ( dy > 0.0f )
	{
		flBorderY += m_flEdgeSize;
	}

	while( ( vEnd.x - x ) * flXDir > 0.0f )
	{
		if ( !OutOfBounds( nCellX, nCellY ) && !GetCell( nCellX, nCellY ).IsPassable() ) // It's possible the cell could be out of bounds due to floating point rounding errors
			return false;

		float tx = ( flBorderX - x ) * flInvDirX;
		float ty = ( flBorderY - y ) * flInvDirY;

		float t;
		if ( tx < ty )
		{
			t = tx;
			flBorderX += m_flEdgeSize * flXDir;
			nCellX += nXDir;
		}
		else
		{
			t = ty;
			flBorderY += m_flEdgeSize * flYDir;
			nCellY += nYDir;
		}

		x += vDir.x * t;
		y += vDir.y * t;
	}

	return true;
}


void CGridNav::SetTreeBlocked( const Vector &vTreePos, bool bBlock, ObstructionRecord_t *&obstructionRecord )
{
	const float d = m_flEdgeSize * 0.5f;

	SetPositionBlocked( vTreePos + Vector( d, d, 0.f ), bBlock );
	SetPositionBlocked( vTreePos + Vector( -d, d, 0.f ), bBlock );
	SetPositionBlocked( vTreePos + Vector( d, -d, 0.f ), bBlock );
	SetPositionBlocked( vTreePos + Vector( -d, -d, 0.f ), bBlock );

	// Update the obstruction
	if ( bBlock )
	{
		obstructionRecord = m_ObstructionManager.UpdateSquareObstruction( obstructionRecord, 
			vTreePos.x - m_flEdgeSize + DOTA_UNIT_COLLISION_PADDING,
			vTreePos.y - m_flEdgeSize + DOTA_UNIT_COLLISION_PADDING,
			vTreePos.x + m_flEdgeSize - DOTA_UNIT_COLLISION_PADDING,
			vTreePos.y + m_flEdgeSize - DOTA_UNIT_COLLISION_PADDING );
	}
	else
	{
		if ( obstructionRecord )
		{
			m_ObstructionManager.RemoveObjectObstruction( obstructionRecord );
			obstructionRecord = NULL;
		}
	}
}


void CGridNav::SetPositionBlocked( const Vector &vBlockedPos, bool bBlock )
{
	const int nPosX = WorldToGridPosX( vBlockedPos.x );
	const int nPosY = WorldToGridPosY( vBlockedPos.y );
	
	if ( OutOfBounds( nPosX, nPosY ) )
		return;

	CGridNavCell &cell = GetCell( nPosX, nPosY );
	cell.m_bBlocked = bBlock;

	const int nSectorX = GridPosToSectorX( nPosX );
	const int nSectorY = GridPosToSectorY( nPosY );
	CGridNavSector &sector = GetSector( nSectorX, nSectorY );
	sector.m_bDirty = true;

	//Dirty the surrounding tiles' sectors as well
	const int dx[] = { 0, 1, 0, -1 };
	const int dy[] = { 1, 0, -1, 0 };
	for ( int i = 0; i < 4; ++i )
	{
		const int x = nPosX + dx[ i ];
		const int y = nPosY + dy[ i ];
		if ( OutOfBounds( x, y ) )
			continue;

		const int sx = GridPosToSectorX( x );
		const int sy = GridPosToSectorY( y );
		CGridNavSector &adjSector = GetSector( sx, sy );
		adjSector.m_bDirty = true;
	}
}


void CGridNav::GetSectorEdges( int &nLeft, int &nRight, int &nBottom, int &nTop, int nSectorX, int nSectorY )
{
	nLeft = nSectorX * GRID_NAV_SECTOR_SIZE + m_nMinX;
	nRight = MIN( nLeft + GRID_NAV_SECTOR_SIZE - 1, m_nMaxX );
	nBottom = nSectorY * GRID_NAV_SECTOR_SIZE + m_nMinY;
	nTop = MIN( nBottom + GRID_NAV_SECTOR_SIZE - 1, m_nMaxY );
}


void CGridNav::GetNPCsInRange( const Vector &vPos, float flSearchRadius, CUtlVector< CDOTA_BaseNPC* > &outNPCs )
{
	VPROF_BUDGET( "CGridNav::GetNPCsInRange", "DOTA" );

	CUtlVector< IntersectionRecord_t > intersections;

	m_ObstructionManager.SetObstructionPropertyMaskNone( 0 );
	m_ObstructionManager.SetObstructionPropertyMaskAll( DOTA_OBSTRUCTION_PROPERTY_NPC );
	m_ObstructionManager.SetCollisionRadius( true, MAX( 0.0, flSearchRadius - DOTA_UNIT_COLLISION_PADDING ) ); // Search on unit hulls, not collision radius
	m_ObstructionManager.CheckForCollisions( vPos.x, vPos.y, vPos.x, vPos.y, &intersections, UNSPECIFIED_EHANDLE_INDEX, OBCHECK_CHECK_POINT1_CONTAINED );

	for ( int i = 0; i < intersections.Count(); ++i )
	{
		IntersectionRecord_t &record = intersections[ i ];

		Assert( record.m_pObsRec && record.m_pObsRec->m_pBaseNPC );

		outNPCs.AddToTail( record.m_pObsRec->m_pBaseNPC );
	}
}


void CGridNavSectorPortal::GetMidpointXY( int &x, int &y, int nWhichEdge, int nLeft, int nRight, int nBottom, int nTop ) const
{
	const int nIndex = ( m_nStartIndex + m_nEndIndex ) >> 1;

	switch( nWhichEdge * 2 )
	{
	case GRID_NAV_NORTH:
		x = nLeft + nIndex;
		y = nTop;
		return;
	case GRID_NAV_EAST:
		x = nRight;
		y = nBottom + nIndex;
		return;
	case GRID_NAV_SOUTH:
		x = nLeft + nIndex;
		y = nBottom;
		return;
	default: // case GRID_NAV_WEST:
		x = nLeft;
		y = nBottom + nIndex;
		return;
	}
}

CGridNavSectorPortal* CGridNavSector::GetPortal( int nGridPosX, int nGridPosY, int nWhichEdge )
{
	if ( m_bDirty )
		return NULL;

	int nGridPosMinX = g_GridNav.SectorToMinGridPosX( m_nSectorX );
	int nGridPosMinY = g_GridNav.SectorToMinGridPosY( m_nSectorY );

	int nOffset = ( ( nWhichEdge & 0x1 ) ? nGridPosY - nGridPosMinY : nGridPosX - nGridPosMinX );

	CUtlVector< CGridNavSectorPortal > &portalList = m_Portals[ nWhichEdge ];

	for( int i = 0; i < portalList.Count(); ++i )
	{
		CGridNavSectorPortal &portal = portalList[ i ];

		if ( portal.m_nStartIndex <= nOffset && nOffset <= portal.m_nEndIndex )
			return &portal;
	}

	return NULL;
}
