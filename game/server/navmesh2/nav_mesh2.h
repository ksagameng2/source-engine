//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Runtime structures and functions for navigation meshes.
//
//===============================================================================

#ifndef NAV_MESH_2_H
#define NAV_MESH_2_H

#if defined( COMPILER_MSVC )
#pragma once
#endif

#include "utlhash.h"

class CVoxelAreaSampler;

// @TODO: Keep the size of this structure compact.
// Pack fields together where possible.
struct NavAreaDefinition_t
{
	// Index into CNavMesh2::m_NavAreaNeighborIndices and m_NavAreaPortals
	int m_nFirstNeighbor;
	int m_nNeighborCount;

	// Index into m_NavAreaVertices
	int m_nFirstVertex;
	int m_nVertexCount;
};

struct NavAreaPrecomputedInfo_t
{
	Vector m_vCentroid;
	Vector m_vNormal;
};

struct NavAreaPortal_t
{
	Vector v1, v2;
};

typedef int NavAreaHandle_t;

// @TODO: make NavAreaHandle_t and other handles opaque:
// struct NavAreaHandle_t
// {
// 	int m_nInternalIndex;
// };

static const NavAreaHandle_t INVALID_NAV_AREA_HANDLE = -1;

class CNavMesh2
{
public:
	CNavMesh2();

	int GetAreaCount() const { return m_NavAreas.Count(); }
	Vector GetAreaNormal( NavAreaHandle_t areaHandle ) const { return m_NavAreaPrecomputedInfo[( int )areaHandle].m_vNormal; }
	Vector GetAreaCentroid( NavAreaHandle_t areaHandle ) const { return m_NavAreaPrecomputedInfo[( int )areaHandle].m_vCentroid; }
	Vector SnapPointToArea( NavAreaHandle_t areaHandle, const Vector &vPosition ) const;

	int GetAreaNeighborCount( NavAreaHandle_t areaHandle ) const { return m_NavAreas[( int )areaHandle].m_nNeighborCount; }
	int GetAreaNeighborHandle( NavAreaHandle_t areaHandle, int nNeighborIndex ) const 
	{ 
		Assert( nNeighborIndex < m_NavAreas[( int )areaHandle].m_nNeighborCount );
		return m_NavAreaNeighborIndices[m_NavAreas[( int )areaHandle].m_nFirstNeighbor + nNeighborIndex]; 
	}
	const NavAreaPortal_t *GetAreaNeighborPortal( NavAreaHandle_t areaHandle, int nNeighborIndex ) const
	{
		Assert( nNeighborIndex < m_NavAreas[( int )areaHandle].m_nNeighborCount );
		return &m_NavAreaPortals[m_NavAreas[( int )areaHandle].m_nFirstNeighbor + nNeighborIndex]; 
	}

	const NavAreaPortal_t *GetPortalBetweenAreas( NavAreaHandle_t fromAreaHandle, NavAreaHandle_t toAreaHandle ) const;

	NavAreaHandle_t GetAreaFromPosition( const Vector &vPosition ) const;
	
	void GetNavAreaPolygon( NavAreaHandle_t navAreaHandle, CUtlVector< Vector > *pPoints ) const;

	void BuildFromVoxelAreaSampler( const CVoxelAreaSampler *pVoxelAreaSampler );

private:
	void CreateNavAreasFromSurfelAreas( const CVoxelAreaSampler *pVoxelAreaSampler );
	void PrecomputeNavAreaInfo();
	void BuildUniformGrid();
	void ComputePortals();
	
	// Finds the best edge in area1 to act as a portal to area 2.  Portal needs to be clipped against area 2's portal to area 1.
	void ComputePortalBetweenAreas( const NavAreaDefinition_t &area1, const NavAreaDefinition_t &area2, const Vector &vNormal1, Vector *pPoint1, Vector *pPoint2 );
	
	// Clips portal 1 against the terminating planes of portal 2.
	void ClipPortalAgainstPortal( int nPortal1Index, int nPortal2Index );

	// Removes the Nth neighbor from a given area.  nNeighborIndex is in the range [0, # area neighbors)
	void RemoveNeighbor( int nAreaIndex, int nNeighborIndex );
	
	// m_NavAreas and m_NavAreaPrecomputedInfo are the same size; their entries correspond 1:1.
	// Each nav area has a basic definition (connectivity, geometry) stored in a NavAreaDefinition_t structure
	// and derived/precomputed information stored in a NavAreaPrecomputedInfo_t structure.
	CUtlVector< NavAreaDefinition_t > m_NavAreas;
	CUtlVector< NavAreaPrecomputedInfo_t > m_NavAreaPrecomputedInfo;
	
	// m_NavAreaNeighborIndices and m_NavAreaPortals are the same size; their entries correspond 1:1
	// Each nav area has a first index (m_nFirstNeighbor) and a count (m_nNeighborCount) which refers
	// to a contiguous span in these two arrays.
	CUtlVector< int > m_NavAreaNeighborIndices;
	CUtlVector< NavAreaPortal_t > m_NavAreaPortals;
	
	CUtlVector< Vector > m_NavAreaVertices;

	Vector m_vMin, m_vMax;

	// Square edge length of grid nodes
	static const int GRID_CELL_LENGTH = 64;

	// A 2D uniform grid used to accelerate point-to-area queries
	struct UniformGridCell_t
	{
		CUtlVector< int > m_NavAreaIndices;
	};

	// Lowest XY coordinates of the grid
	int m_nGridLowerCornerX, m_nGridLowerCornerY;
	// Number of XY grid cells (Z is ignored)
	int m_nGridCellCountX, m_nGridCellCountY;
	// The grid itself.
	// m_UniformGrid.Count() == m_nGridCellCountX * m_nGridCellCountY
	CUtlVector< UniformGridCell_t > m_UniformGrid;

	int GetUniformGridX( const Vector &vPosition ) const;
	int GetUniformGridY( const Vector &vPosition ) const;
	
	const UniformGridCell_t *GetGridCell( const Vector &vPosition ) const;

	UniformGridCell_t *GetGridCell( int nCellX, int nCellY ) { return &m_UniformGrid[nCellX + nCellY * m_nGridCellCountX]; }
	const UniformGridCell_t *GetGridCell( int nCellX, int nCellY ) const { return &m_UniformGrid[nCellX + nCellY * m_nGridCellCountX]; }
};

struct DefaultNavCostFunctor_t
{
	float operator()( const CNavMesh2 *pNavMesh, NavAreaHandle_t fromAreaHandle, NavAreaHandle_t toAreaHandle )
	{
		return pNavMesh->GetAreaCentroid( fromAreaHandle ).DistTo( pNavMesh->GetAreaCentroid( toAreaHandle ) );
	}
};

template< typename TCostFunctor >
class CPathFinder
{
public:
	CPathFinder( const CNavMesh2 *pNavMesh ) : 
	m_pNavMesh( pNavMesh ),
	m_OpenSet( OpenSetEntryLessThan_t() )
	{
	}

	void BeginPathfind( NavAreaHandle_t startArea, NavAreaHandle_t endArea, const TCostFunctor &costFunctor )
	{
		m_OpenSetIndices.RemoveAll();
		m_OpenSet.RemoveAll();
		m_ClosedSet.RemoveAll();
		
		m_EndArea = endArea;
		m_CostFunctor = costFunctor;

		NavAreaPathInfo_t startAreaInfo;
		startAreaInfo.m_AreaHandle = startArea;
		startAreaInfo.m_flCostSoFar = 0.0f;
		startAreaInfo.m_flEstimatedCostToGoal = m_pNavMesh->GetAreaCentroid( startArea ).DistTo( m_pNavMesh->GetAreaCentroid( endArea ) );
		startAreaInfo.m_PreviousAreaHandle = INVALID_NAV_AREA_HANDLE;
		int nOpenSetIndex = m_OpenSet.Insert( startAreaInfo );
		m_OpenSetIndices.Insert( startArea, nOpenSetIndex );
	}

	bool TakePathfindStep()
	{
		int nNextOpenSetEntry;
		if ( ( nNextOpenSetEntry = m_OpenSet.FirstInorder() ) != m_OpenSet.InvalidIndex() )
		{
			NavAreaPathInfo_t navAreaPathInfo = m_OpenSet[nNextOpenSetEntry];
			UtlHashFastHandle_t openSetIndicesHandle = m_OpenSetIndices.FindByUniqueKey( navAreaPathInfo.m_AreaHandle );
			m_OpenSetIndices.Remove( openSetIndicesHandle );
			m_OpenSet.RemoveAt( nNextOpenSetEntry );

			m_ClosedSet.Insert( navAreaPathInfo.m_AreaHandle, navAreaPathInfo.m_PreviousAreaHandle );

			if ( navAreaPathInfo.m_AreaHandle == m_EndArea )
			{
				// Found goal
				return false;
			}

			// Try all neighbors
			int nNeighborCount = m_pNavMesh->GetAreaNeighborCount( navAreaPathInfo.m_AreaHandle );
			for ( int nNeighborIndex = 0; nNeighborIndex < nNeighborCount; ++ nNeighborIndex )
			{
				NavAreaHandle_t neighborAreaHandle = m_pNavMesh->GetAreaNeighborHandle( navAreaPathInfo.m_AreaHandle, nNeighborIndex );
				if ( m_ClosedSet.FindByUniqueKey( ( int )neighborAreaHandle ) != m_ClosedSet.InvalidHandle() )
				{
					// In closed set; ignore
					continue;
				}

				float flNewCostSoFar = navAreaPathInfo.m_flCostSoFar + m_CostFunctor( m_pNavMesh, navAreaPathInfo.m_AreaHandle, neighborAreaHandle );

				UtlHashFastHandle_t openSetIndexHandle = m_OpenSetIndices.FindByUniqueKey( ( int )neighborAreaHandle );
				int nOpenSetIndex = -1;
				if ( openSetIndexHandle != m_OpenSetIndices.InvalidHandle() )
				{
					// This area is already in the open set
					nOpenSetIndex = m_OpenSetIndices[openSetIndexHandle];
					
					// This is a better candidate than the existing one
					if ( m_OpenSet[nOpenSetIndex].m_flCostSoFar > flNewCostSoFar )
					{
						m_OpenSet[nOpenSetIndex].m_PreviousAreaHandle = navAreaPathInfo.m_AreaHandle;
						m_OpenSet[nOpenSetIndex].m_flCostSoFar = flNewCostSoFar;
						m_OpenSet.Reinsert( nOpenSetIndex );
					}
				}
				else
				{
					// Area has not yet been added to the open set
					NavAreaPathInfo_t newAreaInfo;
					newAreaInfo.m_AreaHandle = neighborAreaHandle;
					newAreaInfo.m_flEstimatedCostToGoal = m_pNavMesh->GetAreaCentroid( neighborAreaHandle ).DistTo( m_pNavMesh->GetAreaCentroid( m_EndArea ) );
					newAreaInfo.m_PreviousAreaHandle = navAreaPathInfo.m_AreaHandle;
					newAreaInfo.m_flCostSoFar = flNewCostSoFar;
					nOpenSetIndex = m_OpenSet.Insert( newAreaInfo );
					m_OpenSetIndices.Insert( ( int )neighborAreaHandle, nOpenSetIndex );
				}
			}			

			return true;
		}
		else
		{
			return false;
		}
	}

	// Returns a list of connected nav areas comprising the path, from start to finish.
	void GetPathfindSteps( CUtlVector< NavAreaHandle_t > *pSteps )
	{
		UtlHashFastHandle_t currentEntry = m_ClosedSet.FindByUniqueKey( m_EndArea );
		if ( currentEntry == m_ClosedSet.InvalidHandle() )
		{
			// Pathfind did not succeed
			return;
		}

		pSteps->AddToTail( m_EndArea );

		// While the previous nav area is valid...
		NavAreaHandle_t previousNavArea;
		while ( ( previousNavArea = m_ClosedSet[currentEntry] ) != INVALID_NAV_AREA_HANDLE )
		{
			pSteps->AddToTail( previousNavArea );

			// Find the previous entry in the closed set
			currentEntry = m_ClosedSet.FindByUniqueKey( previousNavArea );
		}

		// Reverse the list, since it was built from the goal to the start
		int nCount = pSteps->Count();
		for ( int i = 0; i < nCount / 2; ++ i )
		{
			V_swap( pSteps->Element( i ), pSteps->Element( nCount - 1 - i ) );
		}
	}

private:
	const CNavMesh2 *m_pNavMesh;

	struct NavAreaPathInfo_t
	{
		NavAreaHandle_t m_PreviousAreaHandle;
		NavAreaHandle_t m_AreaHandle;
		float m_flCostSoFar;
		float m_flEstimatedCostToGoal;

		float GetTotalCost() const { return m_flCostSoFar + m_flEstimatedCostToGoal; }
	};

	struct OpenSetEntryLessThan_t
	{
		bool operator()( const NavAreaPathInfo_t &lhs, const NavAreaPathInfo_t &rhs )
		{
			return lhs.GetTotalCost() < rhs.GetTotalCost();
		}

		// This stupid function is required because CUtlRBTree has a broken implementation of functors (assumes they can be tested for NULL)
		operator bool()
		{
			return true;
		}
	};

	// A map of nav area handles (cast to integers) to information about areas in the open set.
	CUtlRBTree< NavAreaPathInfo_t, int, OpenSetEntryLessThan_t > m_OpenSet;

	// A map of nav area handles (cast to integers) to their indices in m_OpenSet.
	CUtlScalarHash< int > m_OpenSetIndices;

	// A map of nav area handles (cast to integers) to the nav area handle of the previous entry in the set.
	CUtlScalarHash< NavAreaHandle_t > m_ClosedSet;
	
	NavAreaHandle_t m_EndArea;
	TCostFunctor m_CostFunctor;
};

void ComputeShortestPath( const CNavMesh2 *pNavMesh, const CUtlVector< NavAreaHandle_t > &navAreas, const Vector &vStartPos, const Vector &vEndPos, CUtlVector< Vector > *pPathPoints );

#endif // NAV_MESH_2_H