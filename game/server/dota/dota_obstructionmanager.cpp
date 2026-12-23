// ======= Copyright © 2009, Valve Corporation, All rights reserved. ========
// 
// File: dota_bstructionmanager.cpp
// Purpose: Generic 2D tile based Obstruction Manager
//
// ==========================================================================

#include "cbase.h"
#include "dota_obstructionmanager.h"
#include "dota_npc_base.h"
#include "dota_gridnav.h"



// ==========================================================================
// Macros we use
// PointInBox, Point in Circle Macros
// ==========================================================================

#define PointInBox( x, y, minxpt, maxxpt, minypt, maxypt )     ( ( (x) >= (minxpt) ) && ( (x) <= (maxxpt) ) && ( (y) >= (minypt) ) && ( (y) <= (maxypt) ) )

#define PointInCircle( PX, PY, x, y, r )      ( ( ( (PX) - (x) ) * ( (PX) - (x) ) + ( (PY) - (y) ) * ( (PY) - (y) ) ) <= ( (r) * (r) ) )

#define ABS( a )	   ( ( (a) < 0 ) ? -(a) : (a) )

#define CLAMP( num, minVal, maxVal )       ( (num) < (minVal) ) ? (minVal) : ( (num) > (maxVal) ) ? (maxVal) : (num) 

#define AscendInt( x, y )		if ( x > y ) { int temp = x; x = y; y = temp; }
#define AscendFloat( x, y )		if ( x > y ) { float temp = x; x = y; y = temp; }

#define ZeroVar( x )   V_memset( &x, 0, sizeof(x) )

#define ZeroArray( n )   V_memset( n, 0, sizeof(n) )

#define SafeDelete( x )		if ( x != NULL )  { delete x; x = NULL; }

#define SafeDeleteArray( x )	if ( x != NULL )  { delete[] x; x = NULL; }

const float cFloatEpsilon = 0.00001f;

// ==========================================================================
// inlined Math Utility Functions
// ==========================================================================

#define POINTS_CLOCKWISE		-1
#define POINTS_COUNTERCLOCKWISE	 1
#define POINTS_COLINEAR			 0

// ==========================================================================
// ccw - are points in (counter) clockwise order
// returns   1 if points are in counter clockwise order
//          -1 if points are in clockwise order
//           0 if points are collinear (neither clockwise or counterclockwise)
//
// NOTE:  This assumes the origin is in the lower-left of the positive quadrant
//        i.e.  +x = "right" and +y = "up".   If the origin is in the upper-
//        left (i.e. +y = "down" aka monitor coordinates), the meaning of
//        the return values are switched:  1 = clockwise, -1 = counter-clockwise
// ==========================================================================
FORCEINLINE long ccw( const Point_t &p0, const Point_t &p1, const Point_t &p2 )
{
	float dx1 = p1.X - p0.X;
	float dy1 = p1.Y - p0.Y;

	float dx2 = p2.X - p0.X;
	float dy2 = p2.Y - p0.Y;

	if ( ( dx1 * dy2 ) > ( dy1 * dx2 ) ) 	return POINTS_COUNTERCLOCKWISE;

	if ( ( dx1 * dy2 ) < ( dy1 * dx2 ) )	return POINTS_CLOCKWISE;

	if ( ( ( dx1 * dx2 ) < 0.0f ) || ( ( dy1 * dy2 ) < 0.0f ) )		return POINTS_CLOCKWISE;

	if ( ( dx1 * dx1 + dy1 * dy1 ) < ( dx2 * dx2 + dy2 * dy2 ) )	return POINTS_COUNTERCLOCKWISE;

	return POINTS_COLINEAR;
}

// ==========================================================================
// LineSegmentIntersection test
// ==========================================================================
FORCEINLINE bool LineSegmentIntersection( float l1x1, float l1y1, float l1x2, float l1y2, 
									      float l2x1, float l2y1, float l2x2, float l2y2 )
{
	Point_t l1p1 = { l1x1, l1y1 };
	Point_t l1p2 = { l1x2, l1y2 };

	Point_t l2p1 = { l2x1, l2y1 };
	Point_t l2p2 = { l2x2, l2y2 };

	return ( ( ccw( l1p1, l1p2, l2p1 ) * ccw( l1p1, l1p2, l2p2 ) ) <= 0.0f ) &&
		   ( ( ccw( l2p1, l2p2, l1p1 ) * ccw( l2p1, l2p2, l1p2 ) ) <= 0.0f );
      
} 


// ==========================================================================
// LineSegmentIntersection test
// ==========================================================================
FORCEINLINE bool LineSegmentIntersection( const Line_t &L1, const Line_t &L2 ) 
{
	return ( ( ccw( L1.P0, L1.P1, L2.P0 ) * ccw( L1.P0, L1.P1, L2.P1 ) ) <= 0.0f ) &&
		   ( ( ccw( L2.P0, L2.P1, L1.P0 ) * ccw( L2.P0, L2.P1, L1.P1 ) ) <= 0.0f );
} 

// ==========================================================================
// FindLineIntersectPoint
// ==========================================================================
FORCEINLINE void FindLineIntersectPoint( float Ax, float Ay, float Bx, float By, 
									     float Cx, float Cy, float Dx, float Dy,
										 Point_t *pPoint )
{
   float r = ( ( Ay - Cy ) * ( Dx - Cx ) ) - ( ( Ax - Cx ) * ( Dy - Cy ) );
   float divisor = ( ( Bx - Ax ) * ( Dy - Cy ) ) - ( ( By - Ay ) * ( Dx - Cx ) );

   r /= divisor;

   pPoint->X = Ax + r * ( Bx - Ax );
   pPoint->Y = Ay + r * ( By - Ay );
} 

// ==========================================================================
// FindLineIntersectPoint
// ==========================================================================
FORCEINLINE void FindLineIntersectPoint( const Line_t &L1, const Line_t &L2, Point_t *pPoint )
{
   float r = ( ( L1.P0.Y - L2.P0.Y ) * ( L2.P1.X - L2.P0.X ) ) - ( ( L1.P0.X - L2.P0.X ) * ( L2.P1.Y - L2.P0.Y ) );
   float divisor = ( ( L1.P1.X - L1.P0.X ) * ( L2.P1.Y - L2.P0.Y ) ) - ( ( L1.P1.Y - L1.P0.Y ) * ( L2.P1.X - L2.P0.X ) );

   r /= divisor;

   pPoint->X = L1.P0.X + r * ( L1.P1.X - L1.P0.X );
   pPoint->Y = L1.P0.Y + r * ( L1.P1.Y - L1.P0.Y );
} 

// ==========================================================================
// C2DGridObstructionManager::Constructor
// ==========================================================================
C2DGridObstructionManager::C2DGridObstructionManager() :
	m_bObManagerInitialized( false ),
	m_WorldWidth( 0 ),
	m_WorldHeight( 0 ),
	m_pObstructionNodeManager( NULL ),
	m_nQTreeLevels( 0 ),
	m_pQTreeNodeArray( NULL ),
	m_nQTreeNodeArraySize( 0 ),
	m_ObjectPropertiesMaskAny( 0 ),
	m_ObjectPropertiesMaskAll( 0 ),
	m_ObjectPropertiesMaskNone( 0 ),
	m_TileXScale( 1.0f ),
	m_TileXOffset(0.0f ),
	m_TileYScale( 1.0f ),
	m_TileYOffset( 0.0f )
{
	ZeroArray( m_QTreeNodeLevelIndex );
	ZeroArray( m_QTreeLevelInfo );
	
	SetIgnoreList( false, NULL, 0 );
	SetCollisionRadius( false, 0.0f );
}

// ==========================================================================
// C2DGridObstructionManager::Destructor
// ==========================================================================
C2DGridObstructionManager::~C2DGridObstructionManager()
{
	DeInit();
}

// ==========================================================================
// C2DGridObstructionManager::Reset
// ==========================================================================
void C2DGridObstructionManager::Reset()
{
   // reset our testing values
	ZeroVar( m_CheckLine );
	ZeroVar( m_CheckBoundingBox );
}

// ==========================================================================
// C2DGridObstructionManager::ValidateAgainstPropertySearchMasks
//   inline method for checking if an obstruction should be tested
// ==========================================================================
FORCEINLINE bool C2DGridObstructionManager::ValidateAgainstPropertySearchMasks( int thePropertyFlags )
{
	return ( ( thePropertyFlags & m_ObjectPropertiesMaskNone ) == 0 ) &&
	       ( ( thePropertyFlags & m_ObjectPropertiesMaskAll ) == m_ObjectPropertiesMaskAll ) &&
	       ( ( m_ObjectPropertiesMaskAny == 0 ) || ( ( thePropertyFlags & m_ObjectPropertiesMaskAny ) != 0 ) );
}

// ==========================================================================
// C2DGridObstructionManager::ConvertToTileX
//  inline method to convert world X coordinates to internal tile coordinates
// ==========================================================================
FORCEINLINE float C2DGridObstructionManager::ConvertToTileX( float worldX )
{
	return  ( worldX + m_TileXOffset ) * m_TileXScale;
}

// ==========================================================================
// C2DGridObstructionManager::ConvertToTileY
//  inline method to convert world Y coordinates to internal tile coordinates
// ==========================================================================
FORCEINLINE float C2DGridObstructionManager::ConvertToTileY( float worldY )
{
	return  ( worldY + m_TileYOffset ) * m_TileYScale;
}

// ==========================================================================
// C2DGridObstructionManager::Init
//    Initialize the Obstruction Manager for a given world
// ==========================================================================
void C2DGridObstructionManager::Init( int mapTileWidth, int mapTileHeight, float inXMin, float inYMin, float inXMax, float inYMax, float objectToTileDensity )
{
	Assert( !m_bObManagerInitialized );
	Assert( mapTileWidth > 0 && mapTileHeight > 0 && inXMin < inXMax && inYMin < inYMax && objectToTileDensity > 0.0f );

	// compute scale and offset factors for tile coordinate systems, note that we could introduce tiny 
	// floating point error issues ( which is why we special case the 1:1 case)
	if ( inXMin == 0.0f && inYMin == 0.0f && inXMax == (float) mapTileWidth && inYMax == (float) mapTileHeight )
	{
		// default scale is 1:1
		m_TileXScale  = 1.0f;
		m_TileXOffset = 0.0f;
		m_TileYScale  = 1.0f;
		m_TileYOffset = 0.0f;
	}
	else
	{
		m_TileXOffset = -inXMin;
		m_TileXScale  = (float) mapTileWidth / ( inXMax - inXMin );
		m_TileYOffset = -inYMin;
		m_TileYScale  = (float) mapTileHeight / ( inYMax - inYMin );
	}

	m_WorldWidth  = mapTileWidth;
	m_WorldHeight = mapTileHeight;

	// Setup a memory pool manager/allocator for Obstruction records
	// objectToTileDensity is the # of objects per tile average in the world
	// and used to set the initial size and grow sizes of the pool
	int n = (int) ( m_WorldWidth * m_WorldHeight * objectToTileDensity );
	m_pObstructionNodeManager = new CObstructionRecordPoolManager( n, n/2 );

	// Determine number of levels in the tree
	int largestSize = MAX( m_WorldWidth, m_WorldHeight );

	// Here we determine the quadtree size and how many nodes it will contain
	// Get next smallest power of 2 that fits the tile map?
	int CellSize = 4096;
	while ( (CellSize>>1)  > largestSize )
	{
		CellSize>>=1;
	}
      
   int BaseCellSize = CellSize;
   int numNodes = 1;				// top level (0) has 1 node
   
   m_nQTreeLevels = 0;              // Start @ Top level (0)
   m_nQTreeNodeArraySize = 0;
   
   while ( CellSize >= 8 )
   {
      m_nQTreeNodeArraySize += numNodes;    // Count total # of nodes
      m_nQTreeLevels++;							// and # of levels

      numNodes *= 4;                // Next level has 4x numNodes
      CellSize >>=1;             // and 1/2 the size per axis
   }

   // Allocate Node array & Init
   m_pQTreeNodeArray = new QuadTreeNodeArrayInfo_t[m_nQTreeNodeArraySize];
   memset( m_pQTreeNodeArray, 0, m_nQTreeNodeArraySize * sizeof(QuadTreeNodeArrayInfo_t) );

   // Now fill out the level info for each used level..
   int p = 0;
   for ( n = 0, numNodes=1; n < m_nQTreeLevels; n++ )
   {
      m_QTreeLevelInfo[n].m_nTreeLevel = n;
      m_QTreeLevelInfo[n].m_ShiftCount = 3 + m_nQTreeLevels - 1 - n;      // why 3?  2^3 = 8; smallest cell size
      m_QTreeLevelInfo[n].m_YScale = BaseCellSize >> n;
      m_QTreeLevelInfo[n].m_NodeIndex = p;
      m_QTreeLevelInfo[n].m_pNodeBase = &m_pQTreeNodeArray[p];
      p+=numNodes;
      numNodes*=4;
   } 

   // Fill out remaining level info nodes as invalid
   for ( n = m_nQTreeLevels; n < 8; n++ )   
   {
      m_QTreeLevelInfo[n].m_nTreeLevel = -1;
      m_QTreeLevelInfo[n].m_ShiftCount = -1;
      m_QTreeLevelInfo[n].m_YScale = 0;
      m_QTreeLevelInfo[n].m_NodeIndex = -1;
      m_QTreeLevelInfo[n].m_pNodeBase = NULL;
   } 

   // Now fill out Node level Index (Quick Index of bits)
   for ( int y = 0; y < 128; y++ )
   {
      n = m_nQTreeLevels-1;              // Start at highest level (smallest cells)
      largestSize = y;
      
      // go up a level if any bits remain
      while ( largestSize > 0 )	
      {
         n--;
         largestSize>>=1;
      }
      
      if (n < 0) n = -1;				// is this used?
      m_QTreeNodeLevelIndex[y] = n;
   }
   
	m_bObManagerInitialized = true;
}


// ==========================================================================
// C2DGridObstructionManager:DeInit
// ==========================================================================
void C2DGridObstructionManager::DeInit()
{
	for ( int i = 0; i < m_nQTreeNodeArraySize; i++ )
	{
		SafeDeleteArray( m_pQTreeNodeArray[i].m_pRecList );
	}
	SafeDeleteArray( m_pQTreeNodeArray );
	m_nQTreeNodeArraySize = 0;

	SafeDelete( m_pObstructionNodeManager );

	Reset();

	m_bObManagerInitialized = false;
}

// ==========================================================================
// C2DGridObstructionManager::UpdateObjectObstruction
// ==========================================================================
bool C2DGridObstructionManager::UpdateObjectObstruction( CDOTA_BaseNPC* pBaseNPC )
{
	// this is needed because entities may be updating before the world is valid (and thus we can initialize)
	if ( !m_bObManagerInitialized )
	{
		return false;
	}

	// Extract variables from the object
	ObstructionType_t  obsShape = pBaseNPC->GetObstructionShape();
	ObstructionRecord_t  *ObRec = pBaseNPC->GetCurrentObstructionRecord();

	Assert( obsShape > cObstructionTypeNone && obsShape < cObstructionTypeCount );

	// Get an obstruction record if we don't already have one for this object
	if ( ObRec == NULL )
	{
		ObRec = m_pObstructionNodeManager->GetNewObsRecord();
		pBaseNPC->AssignObstructionRecord( ObRec );
		
		ObRec->m_ThisNodeIndex = -1;
		ObRec->m_ThisNodeIndex = -1;
	}
	else
	{
		// sanity tests only
		Assert( ObRec->m_pBaseNPC == pBaseNPC );
		Assert( ObRec == m_pQTreeNodeArray[ObRec->m_ThisNodeIndex].m_pRecList[ObRec->m_ThisPtrIndex] );
	}

	// Update Obstruction Record with info supplied by the entity
	float  x = pBaseNPC->GetAbsOrigin().x;
	float  y = pBaseNPC->GetAbsOrigin().y;
	float  r = pBaseNPC->GetUnitCollisionRadius();
	int    p = pBaseNPC->GetObstructionProperties();
	
	if ( obsShape == cObstructionTypeSquare )
	{
		UpdateSquareObstruction( ObRec, x-r, y-r, x+r, y+r, p, (EHANDLE) pBaseNPC, pBaseNPC );
	}
	else if ( obsShape == cObstructionTypeCircle )
	{
		UpdateCircleObstruction( ObRec, x, y, r, p, (EHANDLE) pBaseNPC, pBaseNPC );
	}
	else if ( obsShape == cObstructionTypeQuad )
	{
		UpdateQuadObstruction( ObRec, NULL /*pBaseNPC->GetObstructionPoints() */, p, (EHANDLE) pBaseNPC, pBaseNPC );
	}
	
	return true;
}


// ==========================================================================
// C2DGridObstructionManager::UpdateSquareObstruction
// ==========================================================================
ObstructionRecord_t* C2DGridObstructionManager::UpdateSquareObstruction( ObstructionRecord_t *curObRec, float x1, float y1, float x2, float y2,
																		 int properties, EHANDLE theHandle, void *object )
{
	// this is needed because entities may be updating before the world is valid
	if ( !m_bObManagerInitialized )
	{
		return false;
	}

	// make sure our box coordinates are ok and we aren't trying to insert a point
	AscendFloat( x1, x2 );		// ok to get X out of order with Y because we are bounding a square
	AscendFloat( y1, y2 );
	Assert( ( x2 - x1 ) > cFloatEpsilon && ( y2 - y1 ) > cFloatEpsilon );

	// Get an obstruction record if we don't already have one
	ObstructionRecord_t *ObRec = curObRec;
	if ( ObRec == NULL )
	{
		ObRec = m_pObstructionNodeManager->GetNewObsRecord();
		ObRec->m_ThisNodeIndex = -1;
		ObRec->m_ThisPtrIndex = -1;			// Mark that we aren't in the quadtree... yet
	}

	// Fill out the obstruction record
	ObRec->m_ObjectProperties = properties;
	ObRec->m_ObjectID = theHandle;
	ObRec->m_pBaseNPC = (CDOTA_BaseNPC*) object;
	ObRec->m_pNext    = NULL;
	ObRec->m_ObsType  = cObstructionTypeSquare;

	ObRec->m_idxMinX = 0;			// assign bound indices
	ObRec->m_idxMinY = 1;
	ObRec->m_idxMaxX = 2;
	ObRec->m_idxMaxY = 3;
	
	ObRec->X1 = x1;					// assign point coordinates
	ObRec->Y1 = y1;
	ObRec->X2 = x2;
	ObRec->Y2 = y2;
	
	ObRec->X3 = 0.0f;
	ObRec->Y3 = 0.0f;
	ObRec->X4 = 0.0f;
	ObRec->Y4 = 0.0f;

	UpdateObstructionRecord( ObRec );
	
	return ObRec;
}


// ==========================================================================
// C2DGridObstructionManager::UpdateCircleObstruction
// ==========================================================================
ObstructionRecord_t* C2DGridObstructionManager::UpdateCircleObstruction( ObstructionRecord_t *curObRec, float x, float y, float radius,
																		 int properties, EHANDLE theHandle, void *object )
{
	// this is needed because entities may be updating before the world is valid
	if ( !m_bObManagerInitialized )
	{
		return false;
	}

	// Get an obstruction record if we don't already have one
	ObstructionRecord_t *ObRec = curObRec;
	if ( ObRec == NULL )
	{
		ObRec = m_pObstructionNodeManager->GetNewObsRecord();
		ObRec->m_ThisNodeIndex = -1;
		ObRec->m_ThisPtrIndex = -1;			// Mark that we aren't in the quadtree... yet
	}

	// Fill out the obstruction record
	ObRec->m_ObjectProperties = properties;
	ObRec->m_ObjectID = theHandle;
	ObRec->m_pBaseNPC = (CDOTA_BaseNPC*) object;
	ObRec->m_pNext    = NULL;
	ObRec->m_ObsType  = cObstructionTypeCircle;

	ObRec->m_idxMinX = 4;			// assign bound indices
	ObRec->m_idxMinY = 5;
	ObRec->m_idxMaxX = 6;
	ObRec->m_idxMaxY = 7;

	ObRec->X = x;					// assign circle and bounding values
	ObRec->Y = y;
	ObRec->Radius = radius;
	ObRec->Radius2 = radius * radius;
	ObRec->Xmin = x - radius;
	ObRec->Ymin = y - radius;
	ObRec->Xmax = x + radius;
	ObRec->Ymax = y + radius;

	UpdateObstructionRecord( ObRec );
	
	return ObRec;
}


// ==========================================================================
// C2DGridObstructionManager::UpdateQuadObstruction
// ==========================================================================
ObstructionRecord_t* C2DGridObstructionManager::UpdateQuadObstruction( ObstructionRecord_t *curObRec, Point_t *pPoints,
																	   int properties, EHANDLE theHandle, void *object )
{
	Assert( pPoints != NULL );
	
	// this is needed because entities may be updating before the world is valid
	if ( !m_bObManagerInitialized )
	{
		return false;
	}

	// Get an obstruction record if we don't already have one
	ObstructionRecord_t *ObRec = curObRec;
	if ( ObRec == NULL )
	{
		ObRec = m_pObstructionNodeManager->GetNewObsRecord();
		ObRec->m_ThisNodeIndex = -1;
		ObRec->m_ThisPtrIndex = -1;			// Mark that we aren't in the quadtree... yet
	}

	// Fill out the obstruction record
	ObRec->m_ObjectProperties = properties;
	ObRec->m_ObjectID = theHandle;
	ObRec->m_pBaseNPC = (CDOTA_BaseNPC*) object;
	ObRec->m_pNext    = NULL;
	ObRec->m_ObsType  = cObstructionTypeQuad;
	
	// copy the 4 pairs of points
	V_memcpy( ObRec->m_Point, pPoints, 4*sizeof(Point_t) );

	// we need to make sure points are ordered correctly
	Assert( ccw( ObRec->m_Point[0], ObRec->m_Point[1], ObRec->m_Point[2] ) == POINTS_CLOCKWISE );
	Assert( ccw( ObRec->m_Point[2], ObRec->m_Point[3], ObRec->m_Point[0] ) == POINTS_CLOCKWISE );

	// assign starting bounding box indices
	ObRec->m_idxMinX = 0;			
	ObRec->m_idxMinY = 1;
	ObRec->m_idxMaxX = 0;
	ObRec->m_idxMaxY = 1;
	
	// determine bounding box values
	for ( int i = 2; i < 8; i+=2 )
	{
		if ( ObRec->m_fDirectVal[i] < ObRec->m_fDirectVal[ObRec->m_idxMinX] )	ObRec->m_idxMinX = i;
		if ( ObRec->m_fDirectVal[i] > ObRec->m_fDirectVal[ObRec->m_idxMaxX] )	ObRec->m_idxMaxX = i;
	
		if ( ObRec->m_fDirectVal[i+1] < ObRec->m_fDirectVal[ObRec->m_idxMinY] )	ObRec->m_idxMinY = i+1;
		if ( ObRec->m_fDirectVal[i+1] > ObRec->m_fDirectVal[ObRec->m_idxMaxY] )	ObRec->m_idxMaxY = i+1;
	}
	
	UpdateObstructionRecord( ObRec );
	
	return ObRec;
}																	   


// ==========================================================================
// C2DGridObstructionManager::UpdateObstructionRecord
//   Installs into or moves an obstruction around the quadtree
// ==========================================================================
void C2DGridObstructionManager::UpdateObstructionRecord( ObstructionRecord_t *ObRec )
{
	// Locate where in the quadtree this node is located at
	Assert( ObRec != NULL );
	
	// Determine which new node level it belongs in.
	int X1 = (int)   ConvertToTileX( ObRec->m_fDirectVal[ObRec->m_idxMinX] );
	int Y1 = (int)   ConvertToTileY( ObRec->m_fDirectVal[ObRec->m_idxMinY] );
	int X2 = (int) ( ConvertToTileX( ObRec->m_fDirectVal[ObRec->m_idxMaxX] ) - cFloatEpsilon );
	int Y2 = (int) ( ConvertToTileY( ObRec->m_fDirectVal[ObRec->m_idxMaxY] ) - cFloatEpsilon );

	// World boundary Check
	Assert( X1 >= 0 && Y1 >= 0 && X2 <= m_WorldWidth && Y2 <= m_WorldHeight );

	// Get Quadtree level this obstruction fits on (choose the higher (numerically lower) level for each axis)
	int lvl = MIN( m_QTreeNodeLevelIndex[ (X1^X2) >> 3 ], m_QTreeNodeLevelIndex[ (Y1^Y2) >> 3 ] );

	Assert( lvl >= 0 && lvl < m_nQTreeLevels );

	int x = X1 >> m_QTreeLevelInfo[lvl].m_ShiftCount;
	int y = Y1 >> m_QTreeLevelInfo[lvl].m_ShiftCount;
	    y = y <<  m_QTreeLevelInfo[lvl].m_nTreeLevel;   // y = y * (num cells across) 

	int newIdx = m_QTreeLevelInfo[lvl].m_NodeIndex + y + x;   // Index # = y * (num cells across) + x

	QuadTreeNodeArrayInfo_t *NodeInfo;
	int nodeIndex = ObRec->m_ThisNodeIndex;
	int ptrIndex  = ObRec->m_ThisPtrIndex;

	// Do we move the pointer from one node to another, or install it for the first time into the quadtree?
	if ( newIdx != nodeIndex )
	{
		if ( nodeIndex >= 0 && nodeIndex < m_nQTreeNodeArraySize )     // Is there a prior pointer to be (re)moved?
		{
			NodeInfo = &m_pQTreeNodeArray[nodeIndex];
			
			// we are assuming we have a valid node list and the record pointer is already in it
			Assert( NodeInfo->m_NumActive > 0 );
			Assert( ObRec == NodeInfo->m_pRecList[ptrIndex] );

			// Is the pointer not at the end of the list?  if so swap the end node pointer into it's position
			if ( ptrIndex+1 < NodeInfo->m_NumActive )
			{
				NodeInfo->m_pRecList[ptrIndex] = NodeInfo->m_pRecList[NodeInfo->m_NumActive-1];		// Move the last pointer into the slot we just vacated
				NodeInfo->m_pRecList[ptrIndex]->m_ThisPtrIndex = ptrIndex;							// Fixup index in the node whose pointer we just moved
			}
			NodeInfo->m_pRecList[NodeInfo->m_NumActive-1] = NULL;		// Clear the end pointer (safety precaution)
			NodeInfo->m_NumActive--;
		}

		// Install the new pointer
		NodeInfo = &m_pQTreeNodeArray[newIdx];      // find the new quadtree node

		// Do we need to allocate a pointer array for this node?
		// either we expand the node, or create it the first time
		if ( NodeInfo->m_NumActive >= NodeInfo->m_BlockSize )
		{
			NodeInfo->m_BlockSize+=32;
			ObstructionRecord_t **tempList = new ObstructionRecord_t*[ NodeInfo->m_BlockSize ];

			if ( NodeInfo->m_pRecList != NULL )
			{
				if ( NodeInfo->m_NumActive > 0 )
				{
					memcpy( tempList, NodeInfo->m_pRecList, NodeInfo->m_NumActive * sizeof(ObstructionRecord_t*) );
				}
				delete[] NodeInfo->m_pRecList;
			}

			NodeInfo->m_pRecList = tempList;
		}

		// Note in the obstruction record where we are in the quadtree
		ObRec->m_ThisNodeIndex = newIdx;
		ObRec->m_ThisPtrIndex = NodeInfo->m_NumActive;
		
		// Install record at end of pointer list
		NodeInfo->m_pRecList[NodeInfo->m_NumActive] = ObRec;
		NodeInfo->m_NumActive++;  
	}

}


// ==========================================================================
// C2DGridObstructionManager::RemoveObjectObstruction
// ==========================================================================
void C2DGridObstructionManager::RemoveObjectObstruction( CDOTA_BaseNPC* pBaseNPC )
{
	Assert( pBaseNPC != NULL );
	
	RemoveObjectObstruction( pBaseNPC->GetCurrentObstructionRecord() );
	pBaseNPC->AssignObstructionRecord( NULL );
}


// ==========================================================================
// C2DGridObstructionManager::RemoveObjectObstruction
// ==========================================================================
void C2DGridObstructionManager::RemoveObjectObstruction( ObstructionRecord_t *ObRec )
{
	Assert( ObRec != NULL );

	// remove it from our Quadtree
	DeleteObRecord( ObRec );
}


// ==========================================================================
// C2DGridObstructionManager::DeleteObRecord
// ==========================================================================
void C2DGridObstructionManager::DeleteObRecord( ObstructionRecord_t *ObRec )
{
	if ( ObRec == NULL ) return;

	int PtrIndex  = ObRec->m_ThisPtrIndex;
	QuadTreeNodeArrayInfo_t  *NodeInfo = &m_pQTreeNodeArray[ObRec->m_ThisNodeIndex];         
	Assert( ObRec == NodeInfo->m_pRecList[PtrIndex] );

	// is it not the last one in the list?
	if ( PtrIndex < NodeInfo->m_NumActive-1 )
	{
		NodeInfo->m_pRecList[PtrIndex] = NodeInfo->m_pRecList[NodeInfo->m_NumActive-1];
		NodeInfo->m_pRecList[PtrIndex]->m_ThisPtrIndex = PtrIndex;                        // Fixup Back Pointer in the node
	}

	// Remove the pointer to the record
	NodeInfo->m_pRecList[NodeInfo->m_NumActive-1] = NULL;		// Clear the end pointer (safety precaution)
	NodeInfo->m_NumActive--;

	// Delete the Node
	m_pObstructionNodeManager->FreeRecord( ObRec );
}

// ==========================================================================
// C2DGridObstructionManager::IsRecordInIgnoreList
// ==========================================================================
bool C2DGridObstructionManager::IsRecordInIgnoreList( ObstructionRecord_t* ObRec )
{
	Assert( ObRec != NULL );
	
	// Get the ID of the obstruction we are checking
	EHANDLE	theId = ObRec->m_ObjectID;			
	
	// Is it the quick check handle to ignore?
	if ( theId == m_IgnoreHandle ) 
	{
		return true;
	}

	// are we using the ignore list?
	if ( m_bUseIgnoreList ) 
	{
		// look for the handle in the list	
		for ( int i = 0; i < m_NumIgnoreIDs; i++ )
		{
			if ( m_pIgnoreIDList[i] == theId )
			{
				return true;
			}
		}
	}
	
	// didn't find it	
	return false;
}

// ==========================================================================
// C2DGridObstructionManager::SetIgnoreList
// ==========================================================================
void C2DGridObstructionManager::SetIgnoreList( bool ignore, EHANDLE *idList, int NumIds )
{
	if ( idList == NULL || NumIds <= 0 ) ignore = false;

	m_bUseIgnoreList  = ignore;
	m_pIgnoreIDList = ( ignore ) ? idList : NULL;
	m_NumIgnoreIDs  = ( ignore ) ? NumIds : 0;
}


// ==========================================================================
// C2DGridObstructionManager::SetCollisionRadius
// ==========================================================================
void C2DGridObstructionManager::SetCollisionRadius( bool UseFlag, float Radius )
{
	Assert( Radius >= 0.0f );
	m_bUseCollisionRadius = UseFlag;
	m_CollisionRadius = Radius;
}






// ==========================================================================
// C2DGridObstructionManager::CheckForCollisions
// ==========================================================================
bool C2DGridObstructionManager::CheckForCollisions( float X1, float Y1, float X2, float Y2, CUtlVector<IntersectionRecord_t> *resultList, 
													EHANDLE ignoreHandle, int checkFlags, int maxResults )
{
	VPROF_BUDGET( "C2DGridObstructionManager::CheckForCollisions", "DOTA" );

	Assert( resultList != NULL );

	// No collisions if not initialized
	if ( !m_bObManagerInitialized )
		return false;

	// process the checkFlags into options
	m_bCheckLineIntersections = ( ( checkFlags & OBCHECK_CHECK_LINE_INTERSECTIONS ) != 0 );
	m_bCheckPoint1Contained   = ( ( checkFlags & OBCHECK_CHECK_POINT1_CONTAINED ) != 0 );
	m_bCheckPoint2Contained   = ( ( checkFlags & OBCHECK_CHECK_POINT2_CONTAINED ) != 0 );
	m_bReturnAllIntersections = ( ( checkFlags & OBCHECK_RETURN_ALL_INTERSECTIONS ) != 0 );
	m_bReturnOnlyClosest      = ( ( checkFlags & OBCHECK_RETURN_ONLY_CLOSEST ) != 0 );
	m_bQueryComplete		  = false;
	
	// Make sure options make sense
	Assert( m_bCheckLineIntersections || m_bCheckPoint1Contained || m_bCheckPoint2Contained );
	
	// We can't cap the number of results if we need to find the closest collision
	// (or we might return early before finding the true closest collision)
	if ( m_bReturnOnlyClosest )
	{
		Assert( maxResults < 1 && m_bCheckPoint1Contained );
		maxResults = -1;
	}
	
	// Initialize our collision query state
	m_CurrentCollisionCount = 0;
	m_MaxCollisionCount = ( maxResults < 1 ) ? -1 : maxResults;
	m_ClosestDistanceIndex = -1;
	m_ClosestDistance = FLT_MAX;
	m_CurrentObstruciton = NULL;
	m_ResultList = resultList;
	m_IgnoreHandle = ignoreHandle;

	// Are we only testing one point?  if so, clone the point to set the bounding box correctly
	if ( !m_bCheckLineIntersections )
	{
		// checking only for point 1 contained?
		if ( !m_bCheckPoint2Contained )
		{
			X2 = X1;
			Y2 = Y1;
		}
		// weird, checking only for point #2 contained?
		if ( !m_bCheckPoint1Contained )
		{
			X1 = X2;
			Y1 = Y2;
		}
	}

	// initialize the line/points we are checking
	m_CheckLine.Set( X1, Y1, X2, Y2 );
	m_CheckBoundingBox.Set( MIN( X1, X2 ), MIN( Y1, Y2 ), MAX( X1, X2 ), MAX( Y1, Y2 ) );

	// Determine which new node level it belongs in.
	// If we are using a collision buffer radius, use it to expand the target's bounding box.
	float radiusAdjustment = ( m_bUseCollisionRadius ) ? m_CollisionRadius : 0.0f;

	// We take the exact positions, translate them into tiles and get our quadtree bounds
	int x1 = (int) ConvertToTileX( m_CheckBoundingBox.m_minPt.X - radiusAdjustment );
	int y1 = (int) ConvertToTileY( m_CheckBoundingBox.m_minPt.Y - radiusAdjustment );
	int x2 = (int) ConvertToTileX( m_CheckBoundingBox.m_maxPt.X + radiusAdjustment );
	int y2 = (int) ConvertToTileY( m_CheckBoundingBox.m_maxPt.Y + radiusAdjustment );
	
	// Is the item we are testing off the world?
	if ( x2 < 0 || y2 < 0 || x1 >= m_WorldWidth || y1 > m_WorldHeight )
	{
		return false;
	}

	// Clamp tile coordinates to valid range
	if ( x1 < 0 )  x1 = 0;
	if ( y1 < 0 )  y1 = 0;
	if ( x2 >= m_WorldWidth )  x2 = m_WorldWidth-1;
	if ( y2 >= m_WorldHeight ) y2 = m_WorldHeight-1;

	// Get Quadtree level for each axis of the tile collision area
	int lvl = MIN( m_QTreeNodeLevelIndex[(x1^x2)>>3], m_QTreeNodeLevelIndex[(y1^y2)>>3] );

	Assert( lvl >= 0 && lvl < m_nQTreeLevels );

	// Compute level-correct quadtree coordinates
	int x = x1 >> m_QTreeLevelInfo[lvl].m_ShiftCount;
	int y = y1 >> m_QTreeLevelInfo[lvl].m_ShiftCount;
   
	// we find the quadtree level where the line fits in just once cell, then check it and all of its parents
	for ( int level = lvl; level >= 0; level--, x>>=1, y>>=1 )
	{
		int NodeIdx = m_QTreeLevelInfo[level].m_NodeIndex + ( y <<  m_QTreeLevelInfo[level].m_nTreeLevel ) + x;   // Index # = y * (num cells across) + x

		if ( m_pQTreeNodeArray[NodeIdx].m_NumActive == 0 ) continue;
		
		CheckForCollisionsInNode( NodeIdx );
		
		if ( m_bQueryComplete )
		{
			return ( m_CurrentCollisionCount > 0 );	
		}
	}

	// this code zeros in on the nodes where the collision area occupies more than node per quadtree level
	for ( int level = lvl+1; level < m_nQTreeLevels; level++ )
	{
		// Compute level-correct quadtree coordinates 
		int Xa = x1 >> m_QTreeLevelInfo[level].m_ShiftCount;
		int Ya = y1 >> m_QTreeLevelInfo[level].m_ShiftCount;
		int Xb = x2 >> m_QTreeLevelInfo[level].m_ShiftCount;
		int Yb = y2 >> m_QTreeLevelInfo[level].m_ShiftCount;

		// we could optimize this using a Brezhams line algorithm instead of sweeping the whole bounding volume
		for ( y = Ya; y <= Yb; y++ )
		{
			for ( x = Xa; x <= Xb; x++ )
			{
				int NodeIdx = m_QTreeLevelInfo[level].m_NodeIndex + ( y <<  m_QTreeLevelInfo[level].m_nTreeLevel ) + x;   // Index # = y * (num cells across) + x

				if ( m_pQTreeNodeArray[NodeIdx].m_NumActive == 0 ) continue;

				CheckForCollisionsInNode( NodeIdx );
				
				if ( m_bQueryComplete )
				{
					return ( m_CurrentCollisionCount > 0 );
				}
			}
		}
	}

	return ( m_CurrentCollisionCount > 0 );
}


// ==========================================================================
// C2DGridObstructionManager::CheckForCollisions
// ==========================================================================
void C2DGridObstructionManager::CheckForCollisionsInNode( int NodeIdx )
{
	QuadTreeNodeArrayInfo_t  *Node = &m_pQTreeNodeArray[NodeIdx];

	// If we are using a collision buffer radius, use it to expand the target's bounding box.
	float  radiusAdjustment = ( m_bUseCollisionRadius ) ? m_CollisionRadius : 0.0f;

	// check all obstructions in this quadtree node
	for ( int n = 0; n < Node->m_NumActive; n++ )
	{
		ObstructionRecord_t *ObRec = Node->m_pRecList[n];
		Assert( ObRec != NULL );

		// check to see if this object is interesting to us
		if ( !ValidateAgainstPropertySearchMasks( ObRec->m_ObjectProperties ) ) continue;

		// expand the bounding box radius by sqrt(2) * radius if the obstruction is a rotated quad
		float scaledRadiusAdjustment = ( ObRec->m_ObsType == cObstructionTypeQuad ) ? radiusAdjustment * 1.41421356f : radiusAdjustment;

		//	Get bounding box
		float bbXMax = ObRec->m_fDirectVal[ObRec->m_idxMaxX] + scaledRadiusAdjustment;
		float bbXMin = ObRec->m_fDirectVal[ObRec->m_idxMinX] - scaledRadiusAdjustment;
		float bbYMax = ObRec->m_fDirectVal[ObRec->m_idxMaxY] + scaledRadiusAdjustment;
		float bbYMin = ObRec->m_fDirectVal[ObRec->m_idxMinY] - scaledRadiusAdjustment;

		// Check bounding Boxes
		if ( ( m_CheckBoundingBox.m_minPt.X > bbXMax ) || ( m_CheckBoundingBox.m_maxPt.X < bbXMin ) || 
		     ( m_CheckBoundingBox.m_minPt.Y > bbYMax ) || ( m_CheckBoundingBox.m_maxPt.Y < bbYMin ) ) continue;

		// Is this obstruction in the ignore list?
		if ( IsRecordInIgnoreList( ObRec ) ) continue;

		// perform the correct type of collision check
		if ( ObRec->m_ObsType == cObstructionTypeSquare )
		{
			CheckBoxCollision( ObRec );
		}
		else if (ObRec->m_ObsType == cObstructionTypeCircle )
		{
			CheckCircleCollision( ObRec, radiusAdjustment );
		}
		else if (ObRec->m_ObsType == cObstructionTypeQuad )
		{
			CheckQuadCollision( ObRec );
		}
		else
		{
			Assert( false );
		}

		if ( m_bQueryComplete )
		{
			return;
		}
	}

}


// ==========================================================================
// C2DGridObstructionManager::RecordDetails
// ==========================================================================
void C2DGridObstructionManager::RecordDetails( IntersectionType_t recType, ObstructionRecord_t *ObRec, Point_t *thePoint, Line_t *theLine )
{
	IntersectionRecord_t	iRec;
	iRec.m_RecordType = recType;
	iRec.m_pObsRec = ObRec;
	if ( thePoint != NULL )	iRec.m_IntersectionPoint = *thePoint;
	if ( theLine != NULL ) iRec.m_IntersectionLine = *theLine;

	// are we only processing the closest collision?
	if ( m_bReturnOnlyClosest )
	{
		// is this a point contained result?
		if ( recType != cIntersectsLineSegment && recType != cIntersectsCircle )
		{
			m_CurrentCollisionCount++;
			m_ResultList->AddToTail( iRec );
			return;
		}
	
		Assert( thePoint != NULL );
	
		// get distance to intersection
		float dist2 = ( thePoint->X - m_CheckLine.P0.X ) * ( thePoint->X - m_CheckLine.P0.X ) + 
					  ( thePoint->Y - m_CheckLine.P0.Y ) * ( thePoint->Y - m_CheckLine.P0.Y );
					  
		// Is this the closest thing we found so far?					  
		if ( dist2 < m_ClosestDistance )
		{
			if ( m_ClosestDistanceIndex >= 0 )
			{
				(*m_ResultList)[m_ClosestDistanceIndex] = iRec;
			}
			else
			{
				m_ClosestDistanceIndex = m_ResultList->AddToTail( iRec );
				m_CurrentCollisionCount++;
			}

			
			m_ClosestDistance = dist2;
		}
		return;
	}

	// 	are we not reporting more than one record per obstruction?
	if ( !m_bReturnAllIntersections )
	{
		// already written something about this obstruction?
		if ( ObRec == m_CurrentObstruciton )
		{
			return;
		}
		
		m_CurrentObstruciton = ObRec;
	}

	// Add intersection ( or contained ) info to the results list
	m_ResultList->AddToTail( iRec );
	
	// Did we hit the maximum # of results?
	m_CurrentCollisionCount++;
	m_bQueryComplete = ( m_MaxCollisionCount > 0 ) ? ( m_CurrentCollisionCount >= m_MaxCollisionCount ) : false;

}


// ==========================================================================
// C2DGridObstructionManager::CheckBoxCollision
// ==========================================================================
void C2DGridObstructionManager::CheckBoxCollision( ObstructionRecord_t* ObRec )
{
	Assert( ObRec->m_ObsType == cObstructionTypeSquare );

	// If we are using a collision buffer radius, use it to expand the target's bounding box.
	float radiusAdjustment = ( m_bUseCollisionRadius ) ? m_CollisionRadius : 0.0f;

	// determine the adjusted coordinates of the box
	float x1 = ObRec->X1 - radiusAdjustment;
	float y1 = ObRec->Y1 - radiusAdjustment;
	float x2 = ObRec->X2 + radiusAdjustment;
	float y2 = ObRec->Y2 + radiusAdjustment;

	Point_t IntPoint = { 0.0f, 0.0f };
	
	if ( m_bCheckLineIntersections )
	{
		Line_t Lines[4] = { { x1, y1, x2, y1 }, { x2, y1, x2, y2 }, { x2, y2, x1, y2 }, { x1, y2, x1, y1 } };

		for ( int n = 0; n < 4; n++ )
		{
			if ( LineSegmentIntersection( m_CheckLine, Lines[n] ) )
			{
				FindLineIntersectPoint( m_CheckLine, Lines[n], &IntPoint );
				RecordDetails( cIntersectsLineSegment, ObRec, &IntPoint, &Lines[n] );
				
				if ( m_bQueryComplete ) return;
			}
		}
	}
	
	if ( m_bCheckPoint1Contained )
	{
		if ( PointInBox( m_CheckLine.P0.X, m_CheckLine.P0.Y, x1, x2, y1, y2 ) )
		{
			RecordDetails( cEndPoint1IsContained, ObRec );
			
			if ( m_bQueryComplete ) return;
		}
	}

	if ( m_bCheckPoint2Contained )	
	{
		if ( PointInBox( m_CheckLine.P1.X, m_CheckLine.P1.Y, x1, x2, y1, y2 ) )
		{
			RecordDetails( cEndPoint2IsContained, ObRec );
		}
	}

} 


// ==========================================================================
// C2DGridObstructionManager::CheckCircleCollision
// ==========================================================================
void C2DGridObstructionManager::CheckCircleCollision( ObstructionRecord_t* ObRec, float radiusAdjustment )
{
	Assert( ObRec != NULL );

	float X = ObRec->X;
	float Y = ObRec->Y;
	float radius = ObRec->Radius + radiusAdjustment;

	// check to see if any of the endpoints are inside the circle
	if ( m_bCheckPoint1Contained )
	{
		if ( PointInCircle( m_CheckLine.P0.X, m_CheckLine.P0.Y, X, Y, radius ) )
		{
			RecordDetails( cEndPoint1IsContained, ObRec );
		}
	}
	
	if ( m_bCheckPoint2Contained )
	{
		if ( PointInCircle( m_CheckLine.P1.X, m_CheckLine.P1.Y, X, Y, radius ) )
		{
			RecordDetails( cEndPoint2IsContained, ObRec );
		}
	}

	if ( !m_bCheckLineIntersections )
	{
		return;
	}

	float xDelta = m_CheckLine.P1.X - m_CheckLine.P0.X;
	float yDelta = m_CheckLine.P1.Y - m_CheckLine.P0.Y;

	// Shift working coordinates so origin is at circle center. Fixes significant floating point inaccuracy when dealing with large squared values far from the world origin. Also simplifies calculations.
	const float p0x = m_CheckLine.P0.X - X;
	const float p0y = m_CheckLine.P0.Y - Y;

	float a = xDelta * xDelta + yDelta * yDelta;
	float b = 2 * ( xDelta * p0x + yDelta * p0y );
	float c = p0x * p0x + p0y * p0y - radius * radius;

	float bb4ac = b * b - 4 * a * c;
	
	// no line intersection?
	if ( a < cFloatEpsilon || bb4ac < 0.0f )
	{
		return ;
	}

	Circle_t theCircle = { X, Y, radius, 0.0f };

	// compute intersection points.  we avoid divide by 0 with the prior if check..
 	float mu1 = ( -b + sqrt( bb4ac ) ) / ( 2 * a );
 	if ( mu1 >= 0.0f && mu1 <= 1.0f )
 	{
	 	Point_t thePoint = { m_CheckLine.P0.X + mu1 * xDelta, m_CheckLine.P0.Y + mu1 * yDelta };
		RecordDetails( cIntersectsCircle, ObRec, &thePoint, (Line_t*) &theCircle );
		
		if ( m_bQueryComplete ) return;
 	}
 
 	float mu2 = ( -b - sqrt( bb4ac ) ) / ( 2 * a );
 	if ( mu2 >= 0.0f && mu2 <= 1.0f )
 	{
	 	Point_t thePoint = { m_CheckLine.P0.X + mu2 * xDelta, m_CheckLine.P0.Y + mu2 * yDelta };
		RecordDetails( cIntersectsCircle, ObRec, &thePoint, (Line_t*) &theCircle );
	}		

} 


// ==========================================================================
// C2DGridObstructionManager::CheckQuadCollision
// ==========================================================================
void C2DGridObstructionManager::CheckQuadCollision( ObstructionRecord_t *ObRec )
{
	Assert( ObRec->m_ObsType == cObstructionTypeQuad );

	// If we are using a collision buffer radius, use it to expand the target's bounding box.
	float radiusAdjustment = ( m_bUseCollisionRadius ) ? m_CollisionRadius : 0.0f;

	float x = 0.0f;
	float y = 0.0f;

	// take the first line as a vector, scale by radius to get x and y adjustment components
	if ( radiusAdjustment > 0.0f )
	{
	    Vector2D   V1( ObRec->X2 - ObRec->X1, ObRec->Y2 - ObRec->Y1 );
	    V1.NormalizeInPlace();
	    x = V1.x * radiusAdjustment;
	    y = V1.y * radiusAdjustment;
	}

    // p1 = (x1, y1) + ( -y, x ) + ( -x, -y )
    float aX1 = ObRec->X1 - y - x;
    float aY1 = ObRec->Y1 + x - y;
    
    // p2 = (x2, y2) + ( x, y ) + ( -y, x )
    float aX2 = ObRec->X2 + x - y;
    float aY2 = ObRec->Y2 + y + x;

	// p3 = (X3, y3) + ( x, y ) + ( y, -x )
	float aX3 = ObRec->X3 + x + y;
	float aY3 = ObRec->Y3 + y - x;
	
	// p4 = (x4, y4) + ( -x, -y ) + ( y, -x )
	float aX4 = ObRec->X4 - x + y;
	float aY4 = ObRec->Y4 - y - x;

	Line_t Lines[4] = { { aX1, aY1, aX2, aY2 },
						{ aX2, aY2, aX3, aY3 },
						{ aX3, aY3, aX4, aY4 },
						{ aX4, aY4, aX1, aY1 } };

	Point_t IntPoint = { 0.0f, 0.0f };
	
	// check for intersections with our adjusted lines
	if ( m_bCheckLineIntersections )
	{
		for ( int n = 0; n < 4; n++ )
		{
			if ( LineSegmentIntersection( m_CheckLine, Lines[n] ) )
			{
				FindLineIntersectPoint( m_CheckLine, Lines[n], &IntPoint );
				RecordDetails( cIntersectsLineSegment, ObRec, &IntPoint, &Lines[n] );
				
				if ( m_bQueryComplete ) return;
			}
		}
	}

	// if the point is clockwise from every line segment, it is contained inside the rectangle
	if ( m_bCheckPoint1Contained )
	{
		if ( ccw( Lines[0].P0, Lines[0].P1, m_CheckLine.P0 ) == POINTS_CLOCKWISE && 
			 ccw( Lines[1].P0, Lines[1].P1, m_CheckLine.P0 ) == POINTS_CLOCKWISE && 
			 ccw( Lines[2].P0, Lines[2].P1, m_CheckLine.P0 ) == POINTS_CLOCKWISE && 
			 ccw( Lines[3].P0, Lines[3].P1, m_CheckLine.P0 ) == POINTS_CLOCKWISE )
		{
			RecordDetails( cEndPoint1IsContained, ObRec );
			
			if ( m_bQueryComplete ) return;
		}
	}

	if ( m_bCheckPoint2Contained )	
	{
		if ( ccw( Lines[0].P0, Lines[0].P1, m_CheckLine.P1 ) == POINTS_CLOCKWISE && 
			 ccw( Lines[1].P0, Lines[1].P1, m_CheckLine.P1 ) == POINTS_CLOCKWISE && 
			 ccw( Lines[2].P0, Lines[2].P1, m_CheckLine.P1 ) == POINTS_CLOCKWISE && 
			 ccw( Lines[3].P0, Lines[3].P1, m_CheckLine.P1 ) == POINTS_CLOCKWISE )
		{
			RecordDetails( cEndPoint2IsContained, ObRec );
		}
	}

}


// ==========================================================================
// CObstructionRecordPoolManager  
//		class to handles the allocation and deallocation of  
//		ObstructionRecord_t objects in a high speed/low overhead manner.
// ==========================================================================

// ==========================================================================
// CObstructionRecordPoolManager constructor
// ==========================================================================
CObstructionRecordPoolManager::CObstructionRecordPoolManager( int InitialSize, int GrowSize )
{
	// Initialize member variables
	m_pPoolBasePtrs = NULL;
	m_pPoolSizes = NULL;

	m_nMaxPools  = 0;      
	m_nUsedPools = 0;

	m_pFreeHead = NULL;

	m_nFreePoolZone = cFreeFreePoolUnavailable;
	m_nFreePoolIndex = cFreeFreePoolUnavailable;

	m_nTotalBlocks = 0;
	m_nFreeBlocks = 0;

	m_nDefaultGrowSize = GrowSize;

	// Allocate space for Pool info
	SetNumPools( 8 );	// start out with 8 pools

	// Allocate first pool of records
	InitNewPool( InitialSize );  
}



// ==========================================================================
// CObstructionRecordPoolManager destructor
// ==========================================================================
CObstructionRecordPoolManager::~CObstructionRecordPoolManager()
{
	// Destroy allocated Pools
	if ( m_pPoolBasePtrs != NULL )
	{
		for ( int n = 0; n < m_nUsedPools; n++ )
		{
			SafeDeleteArray( m_pPoolBasePtrs[n] )
		}
		delete[] m_pPoolBasePtrs; 
	}

	SafeDeleteArray( m_pPoolSizes );
}


// ==========================================================================
// CObstructionRecordPoolManager::SetNumPools - Initializes or Expands the 
//    array of object pools
// ==========================================================================
void CObstructionRecordPoolManager::SetNumPools( int numPools )
{
	Assert( numPools > m_nMaxPools );

	// Allocate spaces for new pointers and size arrays
	ObstructionRecord_t	**poolPtrs = new ObstructionRecord_t*[numPools];
	int *poolSizes = new int[numPools];
	for ( int n = 0; n < numPools; n++ )
	{
		poolPtrs[n] = NULL;
		poolSizes[n] = 0;
	}

	// Copy over existing pointers, free old arrays 
	if ( m_pPoolBasePtrs != NULL )  // Copy over data if this isn't the first time
	{
		for ( int n = 0; n < m_nUsedPools; n++ )
		{ 
			poolPtrs[n] = m_pPoolBasePtrs[n];
			poolSizes[n] = m_pPoolSizes[n];
		}
		delete[] m_pPoolBasePtrs; 
		delete[] m_pPoolSizes;
	}

	// Link to new arrays
	m_pPoolBasePtrs = poolPtrs;
	m_pPoolSizes = poolSizes;

	// update array sizes
	m_nMaxPools = numPools;

}

// ==========================================================================
// CObstructionRecordPoolManager::InitNewPool - initializes a new record pool
// ==========================================================================
void CObstructionRecordPoolManager::InitNewPool( int poolSize )
{
	// Do we have space for another pool, or need to expand?
	if ( m_nUsedPools == m_nMaxPools )
	{ 
		// grow the array of pools
		SetNumPools( m_nUsedPools + 4 );
	}

	int curPool = m_nUsedPools;
	m_nUsedPools++;

	// Allocated new pool
	m_pPoolSizes[curPool] = poolSize;
	m_pPoolBasePtrs[curPool] = new ObstructionRecord_t[poolSize];

	// update stats
	m_nTotalBlocks+= poolSize;
	m_nFreeBlocks+= poolSize;

	// Add its records to the Free Pool
	if ( m_nFreePoolZone == cFreeFreePoolUnavailable )   // Is the Free Pool Empty?
	{
		m_nFreePoolZone = curPool;
		m_nFreePoolIndex = 0;
	} 
}

// ==========================================================================
// CObstructionRecordPoolManager::GetNewObsRecord - Returns a new (free)
//   obstruction record from the record pool
// ==========================================================================
ObstructionRecord_t* CObstructionRecordPoolManager::GetNewObsRecord()
{
	ObstructionRecord_t* newRecord;

	// do we need more free records?
	if ( m_nFreeBlocks == 0 )
	{
		InitNewPool( m_nDefaultGrowSize );
	}

	// See if any elements are in the Free List;
	if ( m_pFreeHead != NULL ) 
	{
		newRecord = m_pFreeHead;
		m_pFreeHead = newRecord->m_pNext;
		m_nFreeBlocks--;

		return newRecord;
	}

	// Get the first Element from the Free Pool
	newRecord = m_pPoolBasePtrs[m_nFreePoolZone];
	newRecord = &newRecord[m_nFreePoolIndex];

	m_nFreeBlocks--;

	// adjust Free Pool Pointer
	m_nFreePoolIndex++;
	if ( m_nFreePoolIndex == m_pPoolSizes[m_nFreePoolZone] )
	{
		m_nFreePoolZone++;
		m_nFreePoolIndex = 0;
		if ( m_nFreePoolZone == m_nUsedPools )
		{
			// we ran out of pools with contiguous unreclaimed free records
			m_nFreePoolZone = cFreeFreePoolUnavailable;
			Assert( m_nFreeBlocks == 0 );
		}
	}

	return newRecord;
}

// ==========================================================================
// CObstructionRecordPoolManager::FreeRecord - Returns a record to pool
// ==========================================================================
void CObstructionRecordPoolManager::FreeRecord( ObstructionRecord_t* theRecord )
{
	// Add record to the free list, update count
	theRecord->m_pNext = m_pFreeHead;
	m_pFreeHead = theRecord;
	m_nFreeBlocks++;
}

// ==========================================================================
// CObstructionRecordPoolManager::ReclaimAllRecords - Puts all records back 
//   into the free pool (use for resetting)
// ==========================================================================
void CObstructionRecordPoolManager::ReclaimAllRecords()
{
	m_pFreeHead = NULL;
	m_nFreePoolZone = 0;
	m_nFreePoolIndex = 0;
	m_nFreeBlocks = m_nTotalBlocks;
}



