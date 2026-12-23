// dota_gridnav.h

#ifndef DOTA_GRIDNAV_H
#define DOTA_GRIDNAV_H

#include "igamesystem.h"
#include "dota_obstructionmanager.h"

class CGridNavCell;
class CGridNavSector;
class IFindClosePassableCellFilter;

enum GridNavDirection
{
	GRID_NAV_NORTH = 0,
	GRID_NAV_NORTH_EAST = 1,
	GRID_NAV_EAST = 2,
	GRID_NAV_SOUTH_EAST = 3,
	GRID_NAV_SOUTH = 4,
	GRID_NAV_SOUTH_WEST = 5,
	GRID_NAV_WEST = 6,
	GRID_NAV_NORTH_WEST = 7
};

enum GridNavEdge
{
	GRID_NAV_TOP = 0,
	GRID_NAV_RIGHT = 1,
	GRID_NAV_BOTTOM = 2,
	GRID_NAV_LEFT = 3
};

enum PathResult
{
	GRID_NAV_PATH_COMPLETE,
	GRID_NAV_PATH_PARTIAL,
	GRID_NAV_PATH_FAILED
};

static const int GRID_NAV_SECTOR_SIZE = 16;


//////////////////


class CGridNavNode
{
protected:

	friend class CGridNav;

	CGridNavNode( bool bIsPortal );
	
	int m_nListID;
	
	CGridNavNode *m_pParent;

	CGridNavNode *m_pOpenListNext;

	int m_nHeuristic;
	int m_nCost;

	bool m_bIsPortal; // false indicates a low-level cell
};


class CGridNavCell : public CGridNavNode
{
public:

	enum ListIDOffsets
	{
		NO_LIST = 0,
		OPEN_LIST = 1,
		CLOSED_LIST = 2
	};

	inline bool IsPassable() const;

	inline int GetGridPosX() const;
	inline int GetGridPosY() const;

private:

	friend class CGridNav;

	CGridNavCell();

	bool m_bTraversable;
	bool m_bBlocked;

	static int sm_nListIDBase;

	int m_nGridPosX;
	int m_nGridPosY;
};


class CGridNavSectorPortalConnection
{
public:

	int m_nCost;

	unsigned char m_nWhichEdge;
	unsigned char m_nPortalID;
};


class CGridNavSectorPortal : public CGridNavNode
{
public:

	CGridNavSectorPortal();

	int m_nRegionID;

	CUtlVector< CGridNavSectorPortalConnection > m_Connections;

	CGridNavSector *m_pSector;

	unsigned char m_nStartIndex;
	unsigned char m_nEndIndex;

	void GetMidpointXY( int &x, int &y, int nWhichEdge, int nLeft, int nRight, int nBottom, int nTop ) const;
};


class CGridNavSector
{
public:

	void Build();

	CGridNavSectorPortal* GetPortal( int x, int y, int nWhichEdge );

private:

	friend class CGridNav;

	CGridNavSector();

	CUtlVector< CGridNavSectorPortal > m_Portals[ 4 ]; // north, east, south, west

	int m_nSectorX;
	int m_nSectorY;

	int m_nBaseRegionID;
	bool m_bDirty;
};


class CGridNav : public CAutoGameSystemPerFrame
{
public:

	CGridNav();
	~CGridNav();

	virtual bool Init();

	virtual void LevelInitPreEntity( void );
	virtual void PreClientUpdate();

	inline bool IsLoaded() const;

	inline int WorldToGridPosX( float flWorldX ) const;
	inline int WorldToGridPosY( float flWorldY ) const;

	inline float GridPosToWorldCenterX( int nGridPosX ) const;
	inline float GridPosToWorldCenterY( int nGridPosY ) const;

	inline int GridPosToSectorX( int nGridPosX ) const;
	inline int GridPosToSectorY( int nGridPosY ) const;

	inline int SectorToMinGridPosX( int nSectorX ) const;
	inline int SectorToMinGridPosY( int nSectorY ) const;

	PathResult BuildPath( int nStartGridPosX, int nStartGridPosY, int nGoalGridPosX, int nGoalGridPosY, CUtlVector< GridNavDirection > &path );

	void FindClosePassableCell( int nGridPosX, int nGridPosY, int nBiasGridPosX, int nBiasGridPosY, int &nPassableX, int &nPassableY, IFindClosePassableCellFilter *filter = NULL );

	bool IsEnclosed( int nTestPosX, int nTestPosY );

	inline void DirectionToDXDY( GridNavDirection d, int &dx, int &dy ) const;

	inline float GetEdgeSize() const;

	void GetSectorEdges( int &nLeft, int &nRight, int &nBottom, int &nTop, int nSectorX, int nSectorY );

	bool IsStripClear( EHANDLE &entity, const Vector &vEnd ) const;

	void SetTreeBlocked( const Vector &vTreePos, bool bBlock, ObstructionRecord_t *&obstructionRecord );

	inline const CGridNavCell& GetCell( int nGridPosX, int nGridPosY ) const;
	inline CGridNavCell& GetCell( int nGridPosX, int nGridPosY );

	void UpdateSectors( );

	void BuildSector( CGridNavSector &sector );

	void GetNPCsInRange( const Vector &vPos, float flSearchRadius, CUtlVector< CDOTA_BaseNPC* > &outNPCs );
	
	C2DGridObstructionManager m_ObstructionManager;

private:

	inline CGridNavCell& GetCell( int nCellID );

	inline int GetCellID( int nGridPosX, int nGridPosY ) const;

	inline CGridNavSector& GetSector( int nSectorX, int nSectorY );

	inline bool OutOfBounds( int nGridPosX, int nGridPosY ) const;

	inline GridNavDirection OppositeDirection( GridNavDirection d ) const;

	inline int CalculateHeuristic( int dx, int dy ) const;

	void SetPositionBlocked( const Vector &vBlockedPos, bool bBlock );

	bool IsLineClear( const Vector &vStart, const Vector &vEnd ) const;

	void FloodFillRegion( CGridNavSector &sector, CGridNavSectorPortal &portal, int nLeft, int nRight, int nBottom, int nTop, int nRegionID, int nWhichEdge, int nEdgeID );

	int ComputePortalConnectionCost( int nStartX, int nStartY, int nGoalX, int nGoalY, int nLeft, int nRight, int nBottom, int nTop );

	bool m_bLoaded;

	float m_flEdgeSize;
	float m_flOffsetX;
	float m_flOffsetY;

	int m_nWidth;
	int m_nHeight;
	int m_nMinX;
	int m_nMaxX;
	int m_nMinY;
	int m_nMaxY;

	int m_nSectorWidth;
	int m_nSectorHeight;

	CGridNavCell *m_pCells;

	CGridNavSector *m_pSectors;

	CUtlVector< int > m_CellsWithBlockingUnits;
};

extern CGridNav g_GridNav;


class IFindClosePassableCellFilter
{
public:
	virtual ~IFindClosePassableCellFilter() { }

	// Return 'true' to accept the cell, 'false' to reject it.
	virtual bool operator() ( CGridNavCell &cell ) = 0;
};


class CFindClosePassableCellPhysicalFilter : public IFindClosePassableCellFilter
{
public:
	CFindClosePassableCellPhysicalFilter( CBaseEntity *entity );

	virtual bool operator() ( CGridNavCell &cell );

private:

	CBaseEntity* m_entity;
	Vector m_vHullMins;
	Vector m_vHullMaxs;

public:

	Vector m_vReturnPosition;
};


///////////////


bool CGridNav::IsLoaded() const
{
	return m_bLoaded;
}


int CGridNav::WorldToGridPosX( float flWorldX ) const
{
	return (int)floor( ( flWorldX - m_flOffsetX + 0.5f * m_flEdgeSize ) / m_flEdgeSize );
}


int CGridNav::WorldToGridPosY( float flWorldY ) const
{
	return (int)floor( ( flWorldY - m_flOffsetY + 0.5f * m_flEdgeSize ) / m_flEdgeSize );
}


float CGridNav::GridPosToWorldCenterX( int nGridPosX ) const
{
	return ( (float)(nGridPosX) ) * m_flEdgeSize + m_flOffsetX;
}


float CGridNav::GridPosToWorldCenterY( int nGridPosY ) const
{
	return ( (float)(nGridPosY) ) * m_flEdgeSize + m_flOffsetY;
}


int CGridNav::GridPosToSectorX( int nGridPosX ) const
{
	return ( nGridPosX - m_nMinX ) / GRID_NAV_SECTOR_SIZE;
}


int CGridNav::GridPosToSectorY( int nGridPosY ) const
{
	return ( nGridPosY - m_nMinY ) / GRID_NAV_SECTOR_SIZE;
}


int CGridNav::SectorToMinGridPosX( int nSectorX ) const
{
	return nSectorX * GRID_NAV_SECTOR_SIZE + m_nMinX;
}


int CGridNav::SectorToMinGridPosY( int nSectorY ) const
{
	return nSectorY * GRID_NAV_SECTOR_SIZE + m_nMinY;
}


CGridNavCell& CGridNav::GetCell( int nGridPosX, int nGridPosY )
{
	return m_pCells[ GetCellID( nGridPosX, nGridPosY ) ];
}


const CGridNavCell& CGridNav::GetCell( int nGridPosX, int nGridPosY ) const
{
	return m_pCells[ GetCellID( nGridPosX, nGridPosY ) ];
}


CGridNavCell& CGridNav::GetCell( int nCellID )
{
	Assert( m_pCells );
	Assert( nCellID < m_nWidth * m_nHeight && nCellID >= 0 );

	return m_pCells[ nCellID ];
}


int CGridNav::GetCellID( int nGridPosX, int nGridPosY ) const
{
	Assert( m_pCells );
	Assert( !OutOfBounds( nGridPosX, nGridPosY ) );
	const int nIndexX = nGridPosX - m_nMinX;
	const int nIndexY = nGridPosY - m_nMinY;
	return nIndexY * m_nWidth + nIndexX;
}


CGridNavSector& CGridNav::GetSector( int nSectorX, int nSectorY )
{
	Assert( m_pSectors );
	Assert( 0 <= nSectorX && nSectorX < m_nSectorWidth && 0 <= nSectorY && nSectorY < m_nSectorHeight );
	return m_pSectors[ nSectorY * m_nSectorWidth + nSectorX ];
}


bool CGridNav::OutOfBounds( int nGridPosX, int nGridPosY ) const
{
	return nGridPosX < m_nMinX || nGridPosX > m_nMaxX || nGridPosY < m_nMinY || nGridPosY > m_nMaxY;
}


GridNavDirection CGridNav::OppositeDirection( GridNavDirection d ) const
{
	return (GridNavDirection)( d <= 1 ? d + 2 : d - 2 );
}


int CGridNav::CalculateHeuristic( int dx, int dy ) const
{
	const int absdx = abs( dx );
	const int absdy = abs( dy );
	if ( absdy >= absdx )
	{
		return 10 * ( absdy - absdx ) + 14 * absdx;
	}
	else
	{
		return 10 * ( absdx - absdy ) + 14 * absdy;
	}
}


void CGridNav::DirectionToDXDY( GridNavDirection d, int &dx, int &dy ) const
{
	switch( d )
	{
	case GRID_NAV_NORTH:
		dx = 0;
		dy = 1;
		break;
	case GRID_NAV_NORTH_EAST:
		dx = 1;
		dy = 1;
		break;
	case GRID_NAV_EAST:
		dx = 1;
		dy = 0;
		break;
	case GRID_NAV_SOUTH_EAST:
		dx = 1;
		dy = -1;
		break;
	case GRID_NAV_SOUTH:
		dx = 0;
		dy = -1;
		break;
	case GRID_NAV_SOUTH_WEST:
		dx = -1;
		dy = -1;
		break;
	case GRID_NAV_WEST:
		dx = -1;
		dy = 0;
		break;
	default: // case GRID_NAV_NORTH_WEST:
		dx = -1;
		dy = 1;
		break;
	}
}


float CGridNav::GetEdgeSize() const
{
	return m_flEdgeSize;
}


bool CGridNavCell::IsPassable() const
{
	return m_bTraversable && !m_bBlocked;
}


int CGridNavCell::GetGridPosX() const
{
	return m_nGridPosX;
}


int CGridNavCell::GetGridPosY() const
{
	return m_nGridPosY;
}


#endif // DOTA_GRIDNAV_H
