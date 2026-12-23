// ======= Copyright © 2009, Valve Corporation, All rights reserved. =========
// 
// File: dota_obstructionmanager.h
// Purpose: Generic 2D tile based Obstruction Manager
//
// ===========================================================================

#pragma once

#ifndef OBSTRUCTIONMANAGER_H
#define OBSTRUCTIONMANAGER_H

// ==========================================================================
// forward declarations
// ==========================================================================
class CDOTA_BaseNPC;
struct ObstructionRecord_t;

// ==========================================================================
// Geometric information used by the obstruction manager
// ==========================================================================
struct Point_t
{
	float      X;
	float      Y;
	
	inline void Set( float x, float y )  { X = x; Y = y; }
	inline void Set( Point_t &pt ) { X = pt.X; Y = pt.Y; }
};

struct Line_t
{
	Point_t    P0;
	Point_t    P1;
	
	inline void Set( float x1, float y1, float x2, float y2 ) { P0.Set( x1, y1 ); P1.Set ( x2, y2 ); }
	inline void Set( Point_t &pt0, Point_t &pt1 ) { P0.Set( pt0 ); P1.Set( pt1 ); }
};

struct Box_t
{
	Point_t		m_minPt;
	Point_t		m_maxPt;
	
	inline void Set( float x1, float y1, float x2, float y2 ) { m_minPt.Set( x1, y1 ); m_maxPt.Set ( x2, y2 ); }
	inline void Set( Point_t &pt0, Point_t &pt1 ) { m_minPt.Set( pt0 ); m_maxPt.Set( pt1 ); }
};

struct Circle_t
{
	float	X;
	float	Y;
	float	Radius;
	float   unused;
};



// Obstruction Type (shape) values
enum ObstructionType_t
{
	cObstructionTypeNone = 0,
	cObstructionTypeSquare,
	cObstructionTypeQuad,
	cObstructionTypeCircle,
	
	cObstructionTypeCount			// Auto list counter
};

// Collision/Intersection Result Record Types
enum IntersectionType_t
{
	cIntersectsNone	= 0,
	cIntersectsLineSegment,
	cIntersectsCircle,
	cEndPoint1IsContained,
	cEndPoint2IsContained,
};

// Collision/Intersection Result Record
typedef struct IntersectionRecord_t
{
	IntersectionType_t		m_RecordType;			// The type of intersection being returned
	ObstructionRecord_t    *m_pObsRec;				// The Obstruction Record that has the collision/intersection
	Point_t					m_IntersectionPoint;	// Point of Intersection
	union
	{
		Line_t				m_IntersectionLine;		// The Collision Radius adjusted line we intersected with
		Circle_t			m_IntersectionCircle;	// The Collision Radius adjusted circle we intersected with
	};
} IntersectionRecord_t;

// Values for checkFlag in Collection checking calls
#define  OBCHECK_CHECK_LINE_INTERSECTIONS	1
#define  OBCHECK_CHECK_POINT1_CONTAINED		2
#define  OBCHECK_CHECK_POINT2_CONTAINED		4
#define  OBCHECK_RETURN_ALL_INTERSECTIONS	8
#define  OBCHECK_RETURN_ONLY_CLOSEST		16

// ****************** Obstruction Manager Check Flag Rules ****************** 
// 
// 
// OBCHECK_CHECK_LINE_INTERSECTIONS - if set, then the OBManager checks the line segment for intersections 
//       between the line, and the radius adjusted outline of any obstruction**
// 
//       For each intersection detected, an IntersectionType_t Record with a m_RecordType of cIntersectsLineSegment 
//        or cIntersectsCircle is added to the results list.
// 
//       When IntersectionType_t.m_RecordType == cIntersectsLineSegment, the intersection point is m_IntersectionPoint, 
//        and the line segment it intersected is put in m_IntersectionLine
// 
//       When IntersectionType_t.m_RecordType == cIntersectsCircle, the intersection point is m_IntersectionPoint, and 
//        the circle it intersected is in m_IntersectionCircle
//
// ** = Obstructions that are not in the ignore list, and pass the property bit mask tests
// 
// 
// OBCHECK_CHECK_POINT1_CONTAINED
// OBCHECK_CHECK_POINT2_CONTAINED - if either of these is set, the start (POINT1) and/ or end point (POINT2) of the line 
//       segment passed in is checked to see if it lies inside the radius adjusted outline of any obstruction**
// 
//       For each point contained inside an obstruction outline, an IntersectionType_t Record with a m_RecordType of 
//        cEndPoint1IsContained or cEndPoint2IsContained is added to the results list
// 
//       When IntersectionType_t.m_RecordType == cEndPoint1IsContained or cEndPoint2IsContained, the m_IntersectionPoint,
//        m_IntersectionLine and m_IntersectionCircle members are undefined
// 
// 
// OBCHECK_RETURN_ALL_INTERSECTIONS - if this flag is set, then all intersections for a given obstruction record (line 
//       intersection, and start/end points contained inside if appropriate flags are set), are added to the results list.
//
//       If this flag is not set, only the first intersection result for a given obstruction is added to the resuls list, 
//        and any additional intersections or containments are not added to the list.  When multiple intersections with 
//        an obstruction occur, and this flag is not set, it is undefined as to which intersection result is put into the list.
// 
//       The purpose for not using this flag is to generate a list of unique obstructions that collide with a given line, or 
//        contain a given point.  i.e. the intersection details are not relevant, and can be safely ignored, and all 
//        ObstructionRecord_t pointers in the results list are quarenteed to be uniqe.
// 
// 
// OBCHECK_RETURN_ONLY_CLOSEST - if this flag is set, only the record of type cIntersectsLineSegment or cIntersectsCircle
//        containing the intersection point closest to the start point is returned.  OBCHECK_CHECK_LINE_INTERSECTIONS must 
//         also be set to get this result.  The setting for OBCHECK_RETURN_ALL_INTERSECTIONS is ignored.
// 
//        If OBCHECK_CHECK_POINT1_CONTAINED or OBCHECK_CHECK_POINT2_CONTAINED is set, appropriate IntersectionType_t are 
//         generated and added to the result list, in addition to the closest line/circle intersection (if found).  These 
//         point contained records may appear before and/or after the record with the closest intersection point.
//
//        When OBCHECK_RETURN_ONLY_CLOSEST is specified, the maxResults (Maximum Number of recors to return) value is ignored.
// 

#define OBCHECK_DEFAULT_TESTS  ( OBCHECK_CHECK_LINE_INTERSECTIONS | OBCHECK_CHECK_POINT1_CONTAINED | OBCHECK_CHECK_POINT2_CONTAINED | OBCHECK_RETURN_ALL_INTERSECTIONS )

#define UNSPECIFIED_EHANDLE_INDEX  (EHANDLE) (INVALID_EHANDLE_INDEX - 1)


#pragma warning( disable:4201 )	// C4201: nonstandard extension used: nameless struct/union

// ==========================================================================
// Obstruction Info Record (Important!) Try and keep it at 64 bytes in size
//
// Note that we are assuming the coordinate origin is in the lower left (i.e.
//   +x = go right, +y = go up) for the purposes of determining clockwise
//   and counterclockwise ordering.  
// ==========================================================================
typedef struct ObstructionRecord_t
{
	int                  m_ObjectProperties;    // Properties flag to use against a mask when checking
	EHANDLE              m_ObjectID;            // Game Supplied ID used by ignore list...
	CDOTA_BaseNPC       *m_pBaseNPC;            // Pointer to object owning this record
	ObstructionRecord_t *m_pNext;               // Needed by the obstruction record memory pool

	BYTE                 m_ObsType;             // Shape of this obstruction / type of union to use
	BYTE				 m_Unused[3];			// currently unused

	int                  m_ThisNodeIndex;
	int                  m_ThisPtrIndex;

	BYTE                 m_idxMinX;             // m_fDirectVal[] index # of minimum X coordinate
	BYTE                 m_idxMinY;             // m_fDirectVal[] index # of minimum Y coordinate
	BYTE                 m_idxMaxX;             // m_fDirectVal[] index # of maximum X coordinate
	BYTE                 m_idxMaxY;             // m_fDirectVal[] index # of maximum Y coordinate

	union
	{
		struct
		{
			float		m_fDirectVal[8];     // Direct Access to floats
		};
		struct 
		{
			Point_t		m_Point[4];			// Direct access to point pairs
		};
		struct
		{
			float       X;                	// X Position of Center
			float       Y;                	// Y Position of Center
			float       Radius;           	// Radius of Circle
			float       Radius2;          	// Radius Squared value
			float       Xmin;             	// Bounding Box Left side
			float       Ymin;             	// Bounding Box Top side
			float       Xmax;             	// Bounding Box Right side
			float       Ymax;             	// Bounding Box Bottom side
		};
		struct                            	// Quad & Rectangle info
		{
			float       X1, Y1;         	// 1st Point (in clockwise order if rotated quad), or min value corner of square 
			float       X2, Y2;         	// 2nd Point, or max value corner of square
			float       X3, Y3;         	// 3rd Point
			float       X4, Y4;         	// 4th Point
		}; 
	};

} ObstructionRecord_t;

#pragma warning( default:4201 )	// C4201: nonstandard extension used: nameless struct/union

typedef struct QuadTreeNodeArrayInfo_t
{
	ObstructionRecord_t     **m_pRecList;          // Pointer to array of element pointers
	int                       m_NumActive;         // Number of elements in array segment currently in use
	int                       m_BlockSize;         // size of this array segment

} QuadTreeNodeArrayInfo_t;

typedef struct QTLevelInfo_t
{
	int                        m_nTreeLevel;
	int                        m_ShiftCount;       // Number of bits to shift to scale X, Y to current level
	int                        m_YScale;           // Number of bits to shift Y to get (Y*Height + X);
	int                        m_NodeIndex;        // index # equal to array pos of NodeBase in
	QuadTreeNodeArrayInfo_t   *m_pNodeBase;        // pos in array for level #N nodes
} QTLevelInfo_t;




// ==========================================================================
// CObstructionRecordPoolManager Class -> custom record heap manager for 
//   C2DGridObstructionManager Class
// ==========================================================================
class CObstructionRecordPoolManager
{
	private:
		enum { cFreeFreePoolUnavailable = -1 };
   
		ObstructionRecord_t   **m_pPoolBasePtrs;     // array of Pool Base Pointers
		int                    *m_pPoolSizes;        // size of each Pool in Records

		int                     m_nUsedPools;       // Number of record pool allocated/used entries in zone pointer array
		int                     m_nMaxPools;        // Maximum number of record pools

		ObstructionRecord_t    *m_pFreeHead;        // Head of threaded free record list

		int                     m_nFreePoolZone;    // Zone # where the Free Pool of records starts
		int                     m_nFreePoolIndex;   // Index # in m_nFreePoolZone of the starting free element

		int                     m_nTotalBlocks;     // Number of records allocated
		int                     m_nFreeBlocks;      // Number of unreleased records

		int                     m_nDefaultGrowSize; // Number of records to allocate in each new pool

		// Internal functions

		void                    SetNumPools( int numPools );
		void                    InitNewPool( int poolSize );

	public:

		CObstructionRecordPoolManager( int InitialSize, int GrowSize );
		~CObstructionRecordPoolManager();

		ObstructionRecord_t*    GetNewObsRecord();
		void                    FreeRecord( ObstructionRecord_t* theNode );
		void                    ReclaimAllRecords();

		// "Property" (member variable) access functions
		int                     GetTotalRecords()           { return m_nTotalBlocks; }
		int                     GetFreeRecords()            { return m_nFreeBlocks; }
		int                     GetAllocatedRecord()        { return m_nTotalBlocks - m_nFreeBlocks; }

		int                     GetGrowSize()               { return(m_nDefaultGrowSize); }
		void                    SetGrowSize( int sz )       { m_nDefaultGrowSize = sz; }
};

                                    
// ==========================================================================
// C2DGridObstructionManager Class
//
// Usage:  Objects are responsible for notifying the Obstruction Manager
//         whenever they move, change size, teleport, or come into or out
//         of existence.  The obstruction Manager owns the obstObstructionRecord_t
//         but the object gets a pointer to its obstruction record via the
//		   CDOTA_BaseNPC::AssignObstructionRecord() method which is called
//		   the first time the object calls UpdateObjectObstruction().
//		   When an object dies, it should call RemoveObjectObstruction().
//
//		   There is a tight relationship between game entities, but it is not
//         mandatory so that terrain and other "lesser" entities can have obstructions
//         and not be limited to the restrictions imposed on CDOTA_BaseNPC entities 
//		   (i.e. only one obstruction, support for callback methods, etc).
//
//	  The CDOTA_BaseNPC has the following methods for callbacks by the Obstruction manager
//
//    void					AssignObstructionRecord( ObstructionRecord_t* )
//    ObstructionRecord_t  *GetCurrentObstructionRecord()
//    ObstructionType_t		GetObstructionShape()
//    int					GetObstructionProperties()
//    float					GetUnitCollisionRadius()
//    const Vector&			GetAbsOrigin()
//    Point_t			   *GetObstructionPoints()
//
//
// ==========================================================================
class C2DGridObstructionManager
{
	public:
		C2DGridObstructionManager();
		~C2DGridObstructionManager();

		void        Init( int mapTileWidth, int mapTileHeight, float inXMin, float inYMin, float inXMax, float inYMax, float objectToTileDensity = 0.25f);
		void        DeInit();
		void        Reset();

		// Methods call by units as they move, resize, teleport or otherwise update in the world
		bool        UpdateObjectObstruction( CDOTA_BaseNPC *theObj );
		void        RemoveObjectObstruction( CDOTA_BaseNPC *theObj );

		ObstructionRecord_t *UpdateSquareObstruction( ObstructionRecord_t *curObRec, float x1, float y1, float x2, float y2,
													  int properties = 0, EHANDLE theHandle =  (EHANDLE) INVALID_EHANDLE_INDEX, void *object = NULL );

		ObstructionRecord_t *UpdateCircleObstruction( ObstructionRecord_t *curObRec, float x, float y, float radius,
													  int properties = 0, EHANDLE theHandle =  (EHANDLE) INVALID_EHANDLE_INDEX, void *object = NULL);

		ObstructionRecord_t *UpdateQuadObstruction( ObstructionRecord_t *curObRec, Point_t *pPoints,
													  int properties = 0, EHANDLE theHandle =  (EHANDLE) INVALID_EHANDLE_INDEX, void *object = NULL );

		void        RemoveObjectObstruction( ObstructionRecord_t *ObRec );


		// methods used to setup conditions for collision testing
		void        SetCollisionRadius( bool UseFlag, float Radius );
		float       GetCollisionRadius( float &Radius )		{ return ( m_bUseCollisionRadius ) ? m_CollisionRadius : 0.0f; }

		void        SetIgnoreList( bool ignore, EHANDLE *idList = NULL, int NumIds = 0);

		void        SetObstructionPropertyMaskAny( int mask )		{ m_ObjectPropertiesMaskAny = mask; }
		void        SetObstructionPropertyMaskAll( int mask )		{ m_ObjectPropertiesMaskAll = mask; }
		void        SetObstructionPropertyMaskNone( int mask )		{ m_ObjectPropertiesMaskNone = mask; }
		
		
		// methods used to perform collision checks
		bool		CheckForCollisions( float X1, float Y1, float X2, float Y2, CUtlVector<IntersectionRecord_t> *results, 
										EHANDLE ignoreHandle = UNSPECIFIED_EHANDLE_INDEX, int checkFlags = OBCHECK_DEFAULT_TESTS, int maxResults = -1 );

		// internal methods
	private:
		void		UpdateObstructionRecord( ObstructionRecord_t *ObRec );
	
		void        DeleteObRecord( ObstructionRecord_t *ObRec );
		
		bool		IsRecordInIgnoreList( ObstructionRecord_t* theRecord );
		
		void        CheckForCollisionsInNode( int NodeIdx );
		
		void		CheckQuadCollision( ObstructionRecord_t *ObRec );		

		void        CheckBoxCollision( ObstructionRecord_t* ObRec );

		void        CheckCircleCollision( ObstructionRecord_t* ObRec, float radiusAdjustment  );

		void        RecordDetails( IntersectionType_t recType, ObstructionRecord_t *ObRec, Point_t *thePoint = NULL , Line_t *theLine = NULL );


		bool        ValidateAgainstPropertySearchMasks( int thePropertyFlags );
		
		float		ConvertToTileX( float worldX );
		float		ConvertToTileY( float worldY );

		// private member variables
		// Various state and option flags
		bool                    m_bObManagerInitialized;    // Internal flag indicating system is set up and has a valid world
		
		// info on the 
		float					m_TileXScale, m_TileXOffset;	// Scale and offset to transform world X coordinates into quadtree tile locations
		float					m_TileYScale, m_TileYOffset;	// Scale and offset to transform world Y coordinates into quadtree tile locations 
		
		int                     m_WorldWidth;				// Size of tile map
		int						m_WorldHeight;				// Size of tile map

		CObstructionRecordPoolManager	*m_pObstructionNodeManager;    // Memory Manager for Obstruction Records

		// Info about the map and the quadtree
		int                     m_nQTreeLevels;				// Number of quad tree levels

		QuadTreeNodeArrayInfo_t *m_pQTreeNodeArray;			// Pointer to Tree Nodes (stored in array);
		int                     m_nQTreeNodeArraySize;		// Number of Tree Nodes in the array

		int                     m_QTreeNodeLevelIndex[128]; // lookup for XORed values (determine level in quadtree)
		QTLevelInfo_t           m_QTreeLevelInfo[8];        // Lookup for node array

		// -----------------------------------------------
		// Current Collision Query State related variables
		// -----------------------------------------------

		// various flags and conditions
		bool                  	m_bUseCollisionRadius;		// Should we add a Buffer Radius to all collision checks?
		bool                    m_bUseIgnoreList;			// Should collision checking use the ID ignore list?
		
		bool					m_bCheckLineIntersections;	// Should we test for obstruction line intersections?
		bool					m_bCheckPoint1Contained;	// Should we check for point 1 being contained inside an obstruction?
		bool					m_bCheckPoint2Contained;	// Should we check for point 2 being contained inside an obstruction?
		bool                  	m_bReturnAllIntersections;	// Should we report each separate intersection with an obstruction?
		bool					m_bReturnOnlyClosest;		// Should we only return only the closest intersection record?
		bool					m_bQueryComplete;			// Should we stop collision checking and return now?


		// Info on obstructions we want to ignore
		int                     m_NumIgnoreIDs;				// Number of ID's in the ignore list
		EHANDLE                *m_pIgnoreIDList;			// List of Unit id's to Ignore collisions with
		EHANDLE				    m_IgnoreHandle;				// Individual handle to ignore (fast path case)
  
		// info on the line to check for collisions with
		float                 	m_CollisionRadius;      	// Amount of Collision Buffer Radius
		
		Line_t					m_CheckLine;				// the line we are testing
		Box_t					m_CheckBoundingBox;			// the bounding box of the line of we are testing

		int                   	m_ObjectPropertiesMaskAny; 	// At least one set bit must match. Useful for testing if a unit is on one of several teams. No set bits disables this test.
		int                   	m_ObjectPropertiesMaskAll; 	// All set bits must match. Useful for filtering by object properties.
		int                     m_ObjectPropertiesMaskNone; // The object must not match any of the set bits.

		// info on the results in progress
		int						m_CurrentCollisionCount;
		int						m_MaxCollisionCount;
		int						m_ClosestDistanceIndex;
		float					m_ClosestDistance;
		ObstructionRecord_t    *m_CurrentObstruciton;

		CUtlVector<IntersectionRecord_t>  *m_ResultList;

};


#endif      // OBSTRUCTIONMANAGER_H

