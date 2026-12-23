//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Classes to peel and fit co-planar, connected surfaces from a voxel grid.
//
//===============================================================================

#ifndef VOXEL_AREA_SAMPLER_H
#define VOXEL_AREA_SAMPLER_H

#if defined( COMPILER_MSVC )
#pragma once
#endif

#include "mathlib/intvector3d.h"
#include "utlvector.h"
#include "utlstack.h"
#include "bitvec.h"
#include "voxel_common.h"

class CVoxelGrid;
class CSurfelSet;

//-----------------------------------------------------------------------------
// Computes the bit indices for a hypothetical neighboring surfel and 
// ensures that it is at a valid location in the voxel grid.
//-----------------------------------------------------------------------------
Surfel_t GetNeighborSurfel( Surfel_t surfel, VoxelDirection_t direction, const CVoxelGrid *pVoxelGrid );

//-----------------------------------------------------------------------------
// Computes the bit indices for a hypothetical neighboring surfel and 
// ensures that it is at a valid location in the voxel grid.  Also verifies
// that the neighbor surfel is in the area whose handle is provided.
// An invalid surfel is returned if all conditions are not met.
//-----------------------------------------------------------------------------
Surfel_t GetNeighborSurfelInArea( Surfel_t surfel, SurfelAreaHandle_t areaHandle, VoxelDirection_t direction, const CVoxelGrid *pVoxelGrid, const CSurfelSet *pSurfelSet );

//-----------------------------------------------------------------------------
// Gets the end points of a surfel edge line segment.
//-----------------------------------------------------------------------------
void GetSurfelEdgePoints( const CVoxelGrid *pVoxelGrid, SurfelEdge_t surfelEdge, IntVector3D *pA, IntVector3D *pB );

//-----------------------------------------------------------------------------
// Gets an ordered array of points from an ordered array of surfel edges.
// Outer perimeters are counter-clockwise, inner perimeters are clockwise.
//-----------------------------------------------------------------------------
void GetPolygonFromPerimeter( const CUtlVector< SurfelEdge_t > &surfelEdges, const CVoxelGrid *pVoxelGrid, CUtlVector< Vector > *pPoints );

//-----------------------------------------------------------------------------
// A hash map of unique surfels to area handles.
//-----------------------------------------------------------------------------
class CSurfelSet
{
public:
	int Count() const { return m_Hash.Count(); }
	void InsertSurfel( Surfel_t surfel, int nAreaIndex ) { m_Hash.Insert( surfel.AsInteger(), SurfelAreaHandle_t( nAreaIndex ) ); }
	bool Contains( Surfel_t surfel ) const { return m_Hash.FindByUniqueKey( surfel.AsInteger() ) != m_Hash.InvalidHandle(); }
	SurfelAreaHandle_t GetSurfelAreaHandle( Surfel_t surfel ) const;
	void ChangeSurfelArea( Surfel_t surfel, SurfelAreaHandle_t areaHandle );
	void RemoveSurfel( Surfel_t surfel );

	void GetPointsInArea( const CVoxelGrid *pVoxelGrid, int nAreaIndex, CUtlVector< Vector > *pPoints ) const;

private:
	// Key is an integer form of Surfel_t, payload is the area info handle
	CUtlScalarHash< SurfelAreaHandle_t > m_Hash;
};

//-----------------------------------------------------------------------------
// A hash set of surfel edges.
//-----------------------------------------------------------------------------
class CSurfelEdgeSet
{
public:
	void InsertSurfelEdge( SurfelEdge_t surfelEdge ) { m_Hash.Insert( surfelEdge.m_Surfel.AsInteger(), surfelEdge ); }
	bool Contains( SurfelEdge_t surfelEdge ) const { return m_Hash.Find( surfelEdge.m_Surfel.AsInteger(), surfelEdge ) != m_Hash.InvalidHandle(); }

private:
	// Key is the integer form of SurfelEdge_t::m_Surfel (keys are not necessarily unique but should have low multiplicity)
	CUtlScalarHash< SurfelEdge_t > m_Hash;
};

class CSurfelPerimeterEdgeSet
{
public:
	void InsertSurfelEdge( int nIndex, SurfelEdge_t surfelEdge ) { m_Hash.Insert( surfelEdge.m_Surfel.AsInteger(), IndexedSurfelEdge_t( nIndex, surfelEdge ) ); }
	int GetIndexForSurfelEdge( SurfelEdge_t surfelEdge ) const
	{
		UtlHashFastHandle_t handle = m_Hash.Find( surfelEdge.m_Surfel.AsInteger(), IndexedSurfelEdge_t( surfelEdge ) );
		if ( handle != m_Hash.InvalidHandle() )
		{
			return m_Hash.Element( handle ).m_nIndex;
		}
		else
		{
			return -1;
		}
	}

private:
	struct IndexedSurfelEdge_t
	{
		IndexedSurfelEdge_t( ) : m_nIndex( -1 ), m_SurfelEdge() { }
		IndexedSurfelEdge_t( SurfelEdge_t surfelEdge ) : m_nIndex( -1 ), m_SurfelEdge( surfelEdge ) { }
		IndexedSurfelEdge_t( int nIndex, SurfelEdge_t surfelEdge ) : m_nIndex( nIndex ), m_SurfelEdge( surfelEdge ) { }

		int m_nIndex;
		SurfelEdge_t m_SurfelEdge;
		bool operator==( const IndexedSurfelEdge_t &other ) { return m_SurfelEdge == other.m_SurfelEdge; }
	};

	// Key is the integer form of SurfelEdge_t::m_Surfel (keys are not necessarily unique but should have low multiplicity)
	CUtlScalarHash< IndexedSurfelEdge_t > m_Hash;
};

//-----------------------------------------------------------------------------
// An collection of co-planar, connected surfels that comprise a single 'area'.
//-----------------------------------------------------------------------------
class CSurfelArea
{
public:
	void Clear( CSurfelSet *pSurfelSet );

	int GetSurfelCount() const { return m_Surfels.Count(); }
	Surfel_t GetSurfel( int nSurfel ) const { return m_Surfels[nSurfel]; }
	// Removes the specified element and swaps in the last element from the array
	void FastRemoveSurfel( int nSurfel ) { m_Surfels.FastRemove( nSurfel ); }

	int GetNeighborSurfelCount() const { return m_NeighboringSurfels.Count(); }
	Surfel_t GetNeighborSurfel( int nSurfel ) const { return m_NeighboringSurfels[nSurfel].m_NeighboringSurfel; }
	SurfelEdge_t GetBoundaryEdge( int nSurfel ) const { return m_NeighboringSurfels[nSurfel].m_SurfelEdge; }
	void FastRemoveNeighborSurfel( int nSurfel ) { m_NeighboringSurfels.FastRemove( nSurfel ); }

	int GetNeighborAreaCount() const { return m_NeighboringSurfelAreas.Count(); }
	SurfelAreaHandle_t GetNeighborArea( int nArea ) const { return m_NeighboringSurfelAreas[nArea]; }
	void AddNeighborArea( SurfelAreaHandle_t areaHandle );
	void RemapNeighborAreas( const CUtlVector< int > &remapAreas );
	
	VoxelDirection_t GetDirection() const { return m_VoxelDirection; }
	void SetDirection( VoxelDirection_t voxelDirection ) { m_VoxelDirection = voxelDirection; }

	void AddSurfel( Surfel_t surfel ) 
	{ 
		Assert( surfel.GetDirection() == m_VoxelDirection ); 
		m_Surfels.AddToTail( surfel ); 
	}

	void AddNeighborSurfel( Surfel_t neighborSurfel, SurfelEdge_t surfelEdge ) 
	{ 
		m_NeighboringSurfels.AddToTail( Neighbor_t( neighborSurfel, surfelEdge ) ); 
	}

	Vector ComputeAreaCentroid( const CVoxelGrid *pVoxelGrid ) const;

	// All surfels in the positive half-space of the given plane will be put into the new area.
	// This call should be made before neighboring surfel areas are computed.
	void Split( const CVoxelGrid *pVoxelGrid, CSurfelSet *pSurfelSet, SurfelAreaHandle_t currentAreaHandle, SurfelAreaHandle_t newAreaHandle, CSurfelArea *pNewArea, const IntVector3D &vHalfSpacePosition, VoxelDirection_t halfSpaceDirection, int nSplitLength, Surfel_t splitStartSurfel );

	void SaveToBuffer( CUtlBuffer *pBuffer ) const;
	void LoadFromBuffer( CUtlBuffer *pBuffer );

private:
	struct Neighbor_t
	{
		Neighbor_t() { }
		Neighbor_t( Surfel_t neighborSurfel, SurfelEdge_t surfelEdge ) : m_NeighboringSurfel( neighborSurfel ), m_SurfelEdge( surfelEdge ) { }

		Surfel_t m_NeighboringSurfel;
		SurfelEdge_t m_SurfelEdge;
	};

	VoxelDirection_t m_VoxelDirection;
	// Surfels contained in this area (co-planar and contiguous)
	CUtlVector< Surfel_t > m_Surfels;
	// Surfels neighboring this area, contiguous but not co-planar (always perpendicular along the boundary)
	CUtlVector< Neighbor_t > m_NeighboringSurfels;
	// Handles to neighboring surfel areas
	CUtlVector< SurfelAreaHandle_t > m_NeighboringSurfelAreas;
};

class CVoxelAreaSampler;

//-----------------------------------------------------------------------------
// A collection of surfel areas which can be reasonably fit to a single plane.
//-----------------------------------------------------------------------------
struct CCombinedArea
{
public:
	int GetSurfelAreaCount() const { return m_CombinedSurfelAreas.Count(); }
	SurfelAreaHandle_t GetSurfelArea( int i ) const { return m_CombinedSurfelAreas[i]; }

	const VPlane *GetFitPlane() const { return &m_FitPlane; }

	bool TryAddArea( SurfelAreaHandle_t nNextArea, const CVoxelAreaSampler *pVoxelAreaSampler );

private:
	VPlane m_FitPlane;
	CUtlVector< SurfelAreaHandle_t > m_CombinedSurfelAreas;
	CUtlVector< Vector > m_Points;
};

//-----------------------------------------------------------------------------
// A class which flood fills to find co-planar, connected surfel areas from
// a voxel grid.  The class also sets up connectivity for the areas and
// greedily fits neighboring areas with regression planes.
//-----------------------------------------------------------------------------
class CVoxelAreaSampler
{
public:
	CVoxelAreaSampler( const CVoxelGrid *pVoxelGrid );

	enum ExecutionState_t
	{
		ES_INVALID,
		ES_FLOOD_FILLING_AREAS,
		ES_CULLING_AREAS,
		ES_SPLITTING_AREAS,
		ES_CULLING_AREAS_POST_SPLIT,
		ES_FINDING_NEIGHBORS,
		ES_CULLING_UNREACHABLE_AREAS,
		ES_COMBINING_AREAS,
		ES_DONE,
	};

	// Tells the voxel area sampler to stop processing once we reach the specified step (default is ES_DONE)
	void SetLastStep( ExecutionState_t step ) { m_LastStep = step; }

	bool Initialize( const Vector &vSeedPosition );
	
	// Takes ownership of the passed-in surfel areas and initializes the area sampler from a set of flood-filled areas.
	// (pSurfelAreas will be empty after this operation if it succeeds).
	bool InitializeFromSurfelAreas( const Vector &vSeedPosition, CUtlVector< CSurfelArea > *pSurfelAreas );

	const CSurfelSet *GetSurfelSet() const { return &m_SurfelSet; }

	int GetAreaCount() const { return m_SurfelAreas.Count(); }
	const CSurfelArea *GetArea( SurfelAreaHandle_t areaHandle ) const { return &m_SurfelAreas[( int )areaHandle]; }
	const CSurfelArea *GetAreaByIndex( int i ) const { return &m_SurfelAreas[i]; }
	int GetCombinedAreaCount() const { return m_CombinedAreas.Count(); }
	const CCombinedArea *GetCombinedArea( int i ) const { return &m_CombinedAreas[i]; }

	Surfel_t GetNeighborSurfelInArea( Surfel_t surfel, SurfelAreaHandle_t areaHandle, VoxelDirection_t direction ) const { return ::GetNeighborSurfelInArea( surfel, areaHandle, direction, m_pVoxelGrid, &m_SurfelSet ); }

	void CollectPointsInArea( SurfelAreaHandle_t areaHandle, CUtlVector< Vector > *pPoints ) const; 

	// If pHolePerimeterSurfelEdges is non-NULL, this will also walk the inner perimeter around holes
	void WalkPerimeter( SurfelAreaHandle_t areaHandle, CUtlVector< SurfelEdge_t > *pPerimeterSurfelEdges, CUtlVector< CUtlVector< SurfelEdge_t > > *pHolePerimeterSurfelEdges ) const; 

	bool GetAreaPolygon( SurfelAreaHandle_t areaHandle, CUtlVector< Vector > *pPoints ) const;

	bool IsGenerating() const { return ( m_State != ES_INVALID && m_State != ES_DONE ); }
	void Update();
	
private:
	int FindStartingVoxelIndex( const Vector &vSeedPosition );
	void BuildSurfelSetFromAreas();

	void ExecuteIteration();

	void BeginNewArea();
	void FloodFillIteration();
	void AddSurfel( Surfel_t surfel );
	void AddNeighborSurfel( Surfel_t neighborSurfel, SurfelEdge_t surfelEdge );

	void CullAreaIteration( bool bAirspaceTest );

	void SplitAreaIteration();
	void TestSplit( Surfel_t startingSurfel, const CUtlVector< SurfelEdge_t > &perimeterSurfelEdges, const CSurfelPerimeterEdgeSet &perimeterSurfelEdgeSet, VoxelDirection_t splitDirection, int *pDestinationSurfelIndex, int *pStraightLineDistance );
	
	void FindNeighborIteration();
	
	void CullUnreachableAreas();

	void WalkSingleBoundary( SurfelAreaHandle_t areaHandle, SurfelEdge_t startingSurfelEdge, VoxelDirection_t primaryDirection, VoxelDirection_t secondaryDirection, CUtlVector< SurfelEdge_t > *pBoundarySurfelEdges ) const;
	void ValidateSurfelSet() const;
	void RemoveEmptyAreas();

	ExecutionState_t m_State;
	ExecutionState_t m_LastStep;

	// Set of all voxel faces that have been explored so far, along with information about the area they belong to.
	CSurfelSet m_SurfelSet;
	CUtlVector< CSurfelArea > m_SurfelAreas;

	// Voxel grid
	const CVoxelGrid *m_pVoxelGrid;

	// A stack of voxel faces to explore in the current area.
	CUtlStack< Surfel_t > m_VoxelStack;

	// A stack of voxel faces to explore that would constitute new areas
	CUtlStack< Surfel_t > m_NewAreaVoxelStack;

	int m_nCurrentFloodFillAreaIndex;
	int m_nCurrentCullAreaIndex;
	int m_nCurrentSplitAreaIndex;

	// The index of the area we are currently finding neighbors for.  This step happens after all of the flood fills are complete.
	int m_nCurrentFindNeighborAreaIndex;

	// The index of the are we are currently trying to greedily grow.  This step happens after flood fills and neighbor finding are complete.
	int m_nCurrentCombineAreaIndex;
	CVarBitVec m_IsAreaCombined;
	CUtlVector< CCombinedArea > m_CombinedAreas;
	CUtlVector< SurfelAreaHandle_t > m_StartingAreas;

	ASSERT_INVARIANT( sizeof( Surfel_t ) == sizeof( int ) );
};

#endif // VOXEL_AREA_SAMPLER_H