Copyright (c) Valve Corporation, All rights reserved. ============
//
// Classes to peel and fit co-planar, connected surfaces from a voxel grid.
//
//===============================================================================

#include "cbase.h"

#include "mathlib/planefit.h"
#include "voxel_area_sampler.h"
#include "voxel_grid.h"
#include "mathlib/polygon.h"

ConVar voxel_area_iterations_per_tick( "voxel_area_iterations_per_tick", "250", FCVAR_CHEAT, "Number of iterations to take per server tick; a higher number means faster generation but a less responsive engine." );

ConVar voxel_starting_seed_vertical_steps( "voxel_starting_seed_vertical_steps", "5", FCVAR_CHEAT, "Maximum number of vertical steps from the starting position that will be tried before the area sampler gives up." );
ConVar voxel_cull_unreachable_areas( "voxel_cull_unreachable_areas", "1", FCVAR_CHEAT, "Cull voxel areas which are unreachable from the start of the map." );

// Threshold for plane fitting
ConVar voxel_plane_squared_error_threshold( "voxel_plane_squared_error_threshold", "20.0", FCVAR_CHEAT, "Maximum per-point squared residual error allowed when combining areas with a fit plane." );

// Settings to tune splitting regions based on the difference / ratio of perimeter length to diagonal length.
// Splitting will stop when a region is convex, so setting the min ratios/differences to low values simply ensures that no concave regions are left.
ConVar voxel_split_ratio( "voxel_split_ratio", "1", FCVAR_CHEAT, "Value of perimeter length divided by diagonal length above which a polygon will be split by a diagonal." );
ConVar voxel_split_difference( "voxel_split_difference", "1.0", FCVAR_CHEAT, "Minimum difference (in world units) between perimeter length and diagonal above which a polygon will be eligible to be split by a diagonal." );
ConVar voxel_polygon_simplify_threshold( "voxel_polygon_simplify_threshold", "5000.0", FCVAR_CHEAT, "Sum squared error threshold below which to remove vertices and simplify polygons." );

// Criteria for culling surfel areas
ConVar voxel_area_min_size( "voxel_area_min_size", "1", FCVAR_CHEAT, "Minimum size of a connected surfel area that is considered navigable." );
ConVar voxel_area_horizontal_only( "voxel_area_horizontal_only", "1", FCVAR_CHEAT, "Consider only horizontal (normal direction = up) surfel areas for navigation." );
ConVar voxel_area_min_girth( "voxel_area_min_girth", "16", FCVAR_CHEAT, "Horizontal square edge length (in world units) of a rectangular prism which corresponds to the volume of the smallest object which can use navigation data." ); 
ConVar voxel_area_min_height( "voxel_area_min_height", "96", FCVAR_CHEAT, "Height (in world units) of a rectangular prism which corresponds to the volume of the smallest object which can use navigation data." );
ConVar voxel_area_ignore_step_height( "voxel_area_ignore_step_height", "16", FCVAR_CHEAT, "Height (in world units) from the ground to ignore steps/blockers." );
ConVar voxel_area_min_footprint( "voxel_area_min_footprint", "16", FCVAR_CHEAT, "Square edge length (in world units) of the footprint of the smallest object which can use navigation data. Regions which cannot contain this square are culled." ); 

// Criteria for finding surfel area neighbors
ConVar voxel_neighbor_max_horizontal_distance( "voxel_neighbor_max_horizontal_distance", "32", FCVAR_CHEAT, "Maximum horizontal distance allowed between neighboring voxel regions." );
ConVar voxel_neighbor_max_vertical_distance( "voxel_neighbor_max_vertical_distance", "32", FCVAR_CHEAT, "Maximum vertical distance allowed between neighboring voxel regions." );

//////////////////////////////////////////////////////////////////////////
// Public Implementation
//////////////////////////////////////////////////////////////////////////

Surfel_t GetNeighborSurfel( Surfel_t surfel, VoxelDirection_t direction, const CVoxelGrid *pVoxelGrid )
{
	IntVector3D vPosition = pVoxelGrid->GetPositionFromBitIndex( surfel.m_nVoxelBitIndex );
	int nStepSize = pVoxelGrid->GetGridPrecision();
	IntVector3D vNeighborPosition = vPosition + GetDirectionVector( direction ) * nStepSize;
	if ( pVoxelGrid->IsPointInBounds( vNeighborPosition ) )
	{
		return Surfel_t( pVoxelGrid->GetBitIndexFromPosition( vNeighborPosition ), surfel.GetDirection() );
	}
	else
	{
		return Surfel_t();
	}
}

Surfel_t GetNeighborSurfelInArea( Surfel_t surfel, SurfelAreaHandle_t areaHandle, VoxelDirection_t direction, const CVoxelGrid *pVoxelGrid, const CSurfelSet *pSurfelSet )
{
	Surfel_t neighborSurfel = GetNeighborSurfel( surfel, direction, pVoxelGrid );
	if ( neighborSurfel.IsValid() && pSurfelSet->GetSurfelAreaHandle( neighborSurfel ) == areaHandle )
	{
		return neighborSurfel;
	}
	else
	{
		return Surfel_t();
	}
}

void GetSurfelEdgePoints( const CVoxelGrid *pVoxelGrid, SurfelEdge_t surfelEdge, IntVector3D *pA, IntVector3D *pB )
{
	int nEdgeLength = pVoxelGrid->GetGridPrecision();
	IntVector3D vPosition = pVoxelGrid->GetPositionFromBitIndex( surfelEdge.m_Surfel.m_nVoxelBitIndex );
	
	VoxelDirection_t surfelDirection = surfelEdge.m_Surfel.GetDirection();
	VoxelDirection_t edgeDirection = surfelEdge.m_EdgeDirection;
	VoxelDirection_t crossDirection1 = GetCrossProductDirection( surfelDirection, edgeDirection );
	VoxelDirection_t crossDirection2 = GetCrossProductDirection( edgeDirection, surfelDirection );

	IntVector3D vOffset1 = IntVector3D( 1, 1, 1 ) + GetDirectionVector( surfelDirection ) + GetDirectionVector( edgeDirection );
	IntVector3D vOffset2 = vOffset1;
	vOffset1 += GetDirectionVector( crossDirection1 );
	vOffset2 += GetDirectionVector( crossDirection2 );
	vOffset1 /= 2;
	vOffset2 /= 2;

	*pA = vPosition + vOffset1 * nEdgeLength;
	*pB = vPosition + vOffset2 * nEdgeLength;
}

void GetPolygonFromPerimeter( const CUtlVector< SurfelEdge_t > &surfelEdges, const CVoxelGrid *pVoxelGrid, CUtlVector< Vector > *pPoints )
{
	if ( surfelEdges.Count() < 2 )
	{
		Log_Warning( LOG_VOXELIZER, "GetPolygonFromPerimeter: Insufficient edges in perimeter.\n" );
		return;
	}

	IntVector3D vEdgePoints[2][2];
	int nPointToAdd;
	
	GetSurfelEdgePoints( pVoxelGrid, surfelEdges[surfelEdges.Count() - 1], &vEdgePoints[1][0], &vEdgePoints[1][1] );
	for ( int i = 0; i < surfelEdges.Count(); ++ i )
	{
		int nEdgePointIndex = i % 2;
		int nOtherEdgePointIndex = nEdgePointIndex ^ 1;
		GetSurfelEdgePoints( pVoxelGrid, surfelEdges[i], &vEdgePoints[nEdgePointIndex][0], &vEdgePoints[nEdgePointIndex][1] );

		// @TODO: we can optimize this to remove half of the equality checks by remembering bPointToAdd from the last iteration
		if ( vEdgePoints[nEdgePointIndex][0] == vEdgePoints[nOtherEdgePointIndex][0] || vEdgePoints[nEdgePointIndex][0] == vEdgePoints[nOtherEdgePointIndex][1] )
		{
			nPointToAdd = 1;
		}
		else if ( vEdgePoints[nEdgePointIndex][1] == vEdgePoints[nOtherEdgePointIndex][0] || vEdgePoints[nEdgePointIndex][1] == vEdgePoints[nOtherEdgePointIndex][1] )
		{
			nPointToAdd = 0;
		}
		else
		{
			Log_Warning( LOG_VOXELIZER, "GetPolygonFromPerimeter: Perimeter edges are not contiguous.\n" );
			return;
		}

		pPoints->AddToTail( vEdgePoints[nEdgePointIndex][nPointToAdd].ToVector() );
	}
}

//////////////////////////////////////////////////////////////////////////

void CSurfelArea::Clear( CSurfelSet *pSurfelSet )
{
	for ( int i = 0; i < m_Surfels.Count(); ++ i )
	{
		pSurfelSet->RemoveSurfel( m_Surfels[i] );
	}
	m_Surfels.RemoveAll();
	m_NeighboringSurfels.RemoveAll();
	m_NeighboringSurfelAreas.RemoveAll();
}

void CSurfelArea::AddNeighborArea( SurfelAreaHandle_t areaHandle )
{
	if ( m_NeighboringSurfelAreas.Find( areaHandle ) == -1 )
	{
		m_NeighboringSurfelAreas.AddToTail( areaHandle );
	}
}

void CSurfelArea::RemapNeighborAreas( const CUtlVector< int > &remapAreas )
{
	for ( int nNeighborArea = 0; nNeighborArea < m_NeighboringSurfelAreas.Count(); ++ nNeighborArea )
	{
		if ( remapAreas[m_NeighboringSurfelAreas[nNeighborArea]] == -1 )
		{
			m_NeighboringSurfelAreas.FastRemove( nNeighborArea );
			-- nNeighborArea;
		}
		else
		{
			m_NeighboringSurfelAreas[nNeighborArea] = remapAreas[m_NeighboringSurfelAreas[nNeighborArea]];
		}
	}
}

Vector CSurfelArea::ComputeAreaCentroid( const CVoxelGrid *pVoxelGrid ) const
{
	Vector vCentroid( 0, 0, 0 );
	float flCount = ( float ) m_Surfels.Count();
	float flEdgeLength = ( float )pVoxelGrid->GetGridPrecision();

	for ( int i = 0; i < m_Surfels.Count(); ++ i )
	{
		Surfel_t surfel = m_Surfels[i];
		Vector vPosition = pVoxelGrid->GetPositionFromBitIndex( surfel.m_nVoxelBitIndex ).ToVector() + Vector( flEdgeLength, flEdgeLength, flEdgeLength ) * 0.5f;
		Vector vSurfelOffset = GetDirectionVector( surfel.GetDirection() ).ToVector() * flEdgeLength * 0.5f;
		vPosition += vSurfelOffset;
		vCentroid += vPosition / flCount;
	}
	return vCentroid;
}

void CSurfelArea::Split( const CVoxelGrid *pVoxelGrid, CSurfelSet *pSurfelSet, SurfelAreaHandle_t currentAreaHandle, SurfelAreaHandle_t newAreaHandle, CSurfelArea *pNewArea, const IntVector3D &vHalfSpacePosition, VoxelDirection_t halfSpaceDirection, int nSplitLength, Surfel_t splitStartSurfel )
{
	// Function must be called before neighbor areas are found
	Assert( m_NeighboringSurfelAreas.Count() == 0 );
	
	IntVector3D vHalfSpaceNormal = GetDirectionVector( halfSpaceDirection );
	VoxelDirection_t splitDirection = GetCrossProductDirection( halfSpaceDirection, m_VoxelDirection );
	IntVector3D vSplitDirection = GetDirectionVector( splitDirection );
	pNewArea->SetDirection( m_VoxelDirection );

	// Flood fill and find all surfels connected to the split start surfel which are in the positive half space of the specific plane
	CUtlVector< Surfel_t > floodFillStack;
	floodFillStack.AddToTail( splitStartSurfel );

	while ( floodFillStack.Count() > 0 )
	{
		Surfel_t currentSurfel = floodFillStack[floodFillStack.Count() - 1];
		floodFillStack.FastRemove( floodFillStack.Count() - 1 );

		SurfelAreaHandle_t areaHandle = pSurfelSet->GetSurfelAreaHandle( currentSurfel );
		if ( areaHandle == currentAreaHandle )
		{
			pSurfelSet->ChangeSurfelArea( currentSurfel, newAreaHandle );
			pNewArea->m_Surfels.AddToTail( currentSurfel );
		}
		else
		{
			// Already processed this surfel
			Assert( areaHandle == newAreaHandle );
			continue;
		}
		
		int nCurrentSurfelDistanceFromEdge = ( pVoxelGrid->GetPositionFromBitIndex( currentSurfel.m_nVoxelBitIndex ) - vHalfSpacePosition ).Dot( vHalfSpaceNormal );

		// Try to add the 4 planar neighbors to the stack
		for ( int i = 0; i < 4; ++ i )
		{
			VoxelDirection_t planarDirection = GetPlanarNeighborDirection( m_VoxelDirection, i );
			Surfel_t neighborSurfel = GetNeighborSurfelInArea( currentSurfel, currentAreaHandle, planarDirection, pVoxelGrid, pSurfelSet );
			if ( neighborSurfel.IsValid() )
			{
				IntVector3D vTestPositon = pVoxelGrid->GetPositionFromBitIndex( neighborSurfel.m_nVoxelBitIndex );
				int nDistanceFromEdge = ( vTestPositon - vHalfSpacePosition ).Dot( vHalfSpaceNormal );
				bool bSplitBoundary = false;

				if ( nCurrentSurfelDistanceFromEdge == 0 && nDistanceFromEdge < 0 )
				{
					// Crossing the halfspace split, check to see if we're crossing the split line segment itself
					int nDistanceAlongSplit = ( vTestPositon - vHalfSpacePosition ).Dot( vSplitDirection );
					if ( nDistanceAlongSplit >= 0 && nDistanceAlongSplit < nSplitLength )
					{
						// On the boundary between the current area and the new area
						m_NeighboringSurfels.AddToTail( Neighbor_t( currentSurfel, SurfelEdge_t( neighborSurfel, halfSpaceDirection ) ) );
						pNewArea->m_NeighboringSurfels.AddToTail( Neighbor_t( neighborSurfel, SurfelEdge_t( currentSurfel, GetOppositeDirection( halfSpaceDirection ) ) ) );
						bSplitBoundary = true;
					}
				}

				if ( !bSplitBoundary )
				{
					// Not crossing the split line, ok to add
					floodFillStack.AddToTail( neighborSurfel );
				}
			}
		}
	}

	// Remove stale surfels
	for ( int i = 0; i < m_Surfels.Count(); ++ i )
	{
		SurfelAreaHandle_t areaHandle = pSurfelSet->GetSurfelAreaHandle( m_Surfels[i] );
		if ( areaHandle != currentAreaHandle )
		{
			Assert( areaHandle == newAreaHandle );
			m_Surfels.FastRemove( i );
			-- i;
		}
	}

	// Re-assign neighbor surfels to the new area where appropriate
	for ( int i = 0; i < m_NeighboringSurfels.Count(); ++ i )
	{
		if ( pSurfelSet->GetSurfelAreaHandle( m_NeighboringSurfels[i].m_SurfelEdge.m_Surfel ) == newAreaHandle )
		{
			pNewArea->m_NeighboringSurfels.AddToTail( m_NeighboringSurfels[i] );

			m_NeighboringSurfels.FastRemove( i );
			-- i;
		}
	}
}

void CSurfelArea::SaveToBuffer( CUtlBuffer *pBuffer ) const
{
	pBuffer->PutInt( m_VoxelDirection );
	pBuffer->PutInt( m_Surfels.Count() );
	for ( int i = 0; i < m_Surfels.Count(); ++ i )
	{
		pBuffer->PutInt( m_Surfels[i].AsInteger() );
	}
	pBuffer->PutInt( m_NeighboringSurfels.Count() );
	for ( int i = 0; i < m_NeighboringSurfels.Count(); ++ i )
	{
		pBuffer->PutInt( m_NeighboringSurfels[i].m_NeighboringSurfel.AsInteger() );
		pBuffer->PutInt( m_NeighboringSurfels[i].m_SurfelEdge.m_Surfel.AsInteger() );
		pBuffer->PutInt( m_NeighboringSurfels[i].m_SurfelEdge.m_EdgeDirection );
	}
}

void CSurfelArea::LoadFromBuffer( CUtlBuffer *pBuffer )
{
	int nVoxelDirection = pBuffer->GetInt();
	Assert( nVoxelDirection >= VD_FIRST && nVoxelDirection < VD_LAST );
	m_VoxelDirection = ( VoxelDirection_t )nVoxelDirection;
	
	int nSurfelCount = pBuffer->GetInt();
	m_Surfels.SetCount( nSurfelCount );
	for ( int i = 0; i < nSurfelCount; ++ i )
	{
		m_Surfels[i] = Surfel_t( pBuffer->GetInt() );
	}

	int nNeighboringSurfelCount = pBuffer->GetInt();
	m_NeighboringSurfels.SetCount( nNeighboringSurfelCount );
	for ( int i = 0; i < nNeighboringSurfelCount; ++ i )
	{
		Surfel_t neighborSurfel( pBuffer->GetInt() );
		Surfel_t edgeSurfel( pBuffer->GetInt() );

		nVoxelDirection = pBuffer->GetInt();
		Assert( nVoxelDirection >= VD_FIRST && nVoxelDirection < VD_LAST );
		VoxelDirection_t edgeDirection( ( VoxelDirection_t )nVoxelDirection );
		m_NeighboringSurfels[i] = Neighbor_t( neighborSurfel, SurfelEdge_t( edgeSurfel, edgeDirection ) );
	}
}

//////////////////////////////////////////////////////////////////////////

SurfelAreaHandle_t CSurfelSet::GetSurfelAreaHandle( Surfel_t surfel ) const
{
	UtlHashFastHandle_t handle = m_Hash.FindByUniqueKey( surfel.AsInteger() );
	if ( handle == m_Hash.InvalidHandle() )
	{
		return INVALID_SURFEL_AREA_HANDLE;
	}
	else
	{
		return m_Hash[handle];
	}
}

void CSurfelSet::ChangeSurfelArea( Surfel_t surfel, SurfelAreaHandle_t areaHandle )
{
	UtlHashFastHandle_t handle = m_Hash.FindByUniqueKey( surfel.AsInteger() );
	m_Hash[handle] = areaHandle;
}

void CSurfelSet::RemoveSurfel( Surfel_t surfel )
{
	UtlHashFastHandle_t handle = m_Hash.FindByUniqueKey( surfel.AsInteger() );
	m_Hash.Remove( handle );
}

//////////////////////////////////////////////////////////////////////////

bool CCombinedArea::TryAddArea( SurfelAreaHandle_t nNextArea, const CVoxelAreaSampler *pVoxelAreaSampler )
{
	int nExistingPointCount = m_Points.Count();
	pVoxelAreaSampler->CollectPointsInArea( nNextArea, &m_Points );
	int nNewPointCount = m_Points.Count();

	bool bAccept = false;

	VPlane fitPlane;
	ComputeLeastSquaresPlaneFitZ( m_Points.Base(), m_Points.Count(), &fitPlane );
	float flTotalError = ComputeSquaredError( m_Points.Base(), m_Points.Count(), &fitPlane );

	float flNumPoints = ( float ) m_Points.Count();
	if ( flNumPoints > 0 && flTotalError < flNumPoints * voxel_plane_squared_error_threshold.GetFloat() )
	{
		bAccept = true;
	}

	if ( bAccept )
	{
		m_CombinedSurfelAreas.AddToTail( nNextArea );
		m_FitPlane = fitPlane;
	}
	else
	{
		// Remove recently added points
		m_Points.RemoveMultipleFromTail( nNewPointCount - nExistingPointCount );
	}

	return bAccept;
}

//////////////////////////////////////////////////////////////////////////

CVoxelAreaSampler::CVoxelAreaSampler( const CVoxelGrid *pVoxelGrid ) :
m_State( ES_INVALID ),
m_LastStep( ES_DONE ),
m_pVoxelGrid( pVoxelGrid ),
m_nCurrentFloodFillAreaIndex( 0 ),
m_nCurrentCullAreaIndex( 0 ),
m_nCurrentSplitAreaIndex( 0 ),
m_nCurrentFindNeighborAreaIndex( 0 ),
m_nCurrentCombineAreaIndex( 0 )
{	
}

bool CVoxelAreaSampler::Initialize( const Vector &vSeedPosition )
{
	int nStartingVoxelBitIndex = FindStartingVoxelIndex( vSeedPosition );
	
	if ( nStartingVoxelBitIndex == -1 )
	{
		return false;
	}
	else
	{
		m_State = ES_FLOOD_FILLING_AREAS;

		Log_Msg( LOG_VOXELIZER, "\tVoxel Area Sampler: flood filling areas.\n" );

		Assert( m_nCurrentFloodFillAreaIndex == 0 );
		
		Surfel_t surfel( nStartingVoxelBitIndex, VD_UP );
		m_VoxelStack.Push( surfel );
		m_SurfelAreas.AddToTail();
		m_SurfelAreas[m_nCurrentFloodFillAreaIndex].SetDirection( surfel.GetDirection() );
		AddSurfel( surfel );

		m_StartingAreas.AddToTail( m_nCurrentFloodFillAreaIndex );
		return true;
	}
}

bool CVoxelAreaSampler::InitializeFromSurfelAreas( const Vector &vSeedPosition, CUtlVector< CSurfelArea > *pSurfelAreas )
{
	int nStartingVoxelBitIndex = FindStartingVoxelIndex( vSeedPosition );

	if ( nStartingVoxelBitIndex == -1 )
	{
		return false;
	}
	else
	{
		Assert( m_SurfelAreas.Count() == 0 );
		m_SurfelAreas.Swap( *pSurfelAreas );
		BuildSurfelSetFromAreas();
		ValidateSurfelSet();
		
		m_State = ES_CULLING_AREAS;
		Log_Msg( LOG_VOXELIZER, "\tVoxel Area Sampler: initialized from surfel areas, culling areas (airspace test).\n" );

		SurfelAreaHandle_t startingAreaHandle = m_SurfelSet.GetSurfelAreaHandle( Surfel_t( nStartingVoxelBitIndex, VD_UP ) );
		if ( startingAreaHandle != INVALID_SURFEL_AREA_HANDLE )
		{
			m_StartingAreas.AddToTail( startingAreaHandle );
		}
		else
		{
			Log_Warning( LOG_VOXELIZER, "Seed position not above a valid surfel area.\n" );
		}

		return true;
	}
}

void CVoxelAreaSampler::AddSurfel( Surfel_t surfel )
{
	m_SurfelSet.InsertSurfel( surfel, m_nCurrentFloodFillAreaIndex );

	Assert( m_nCurrentFloodFillAreaIndex + 1 == m_SurfelAreas.Count() );
	m_SurfelAreas[m_nCurrentFloodFillAreaIndex].AddSurfel( surfel );
}

void CVoxelAreaSampler::AddNeighborSurfel( Surfel_t neighborSurfel, SurfelEdge_t surfelEdge )
{
	// neighborSurfel can be invalid to denote a surfeledge at the edge of the world.
	// This is useful because you want to track the boundary edge of all voxel areas, even when they abut
	// the edge of the voxel grid
	if ( neighborSurfel.IsValid() )
	{
		m_NewAreaVoxelStack.Push( neighborSurfel );
	}	

	Assert( m_nCurrentFloodFillAreaIndex + 1 == m_SurfelAreas.Count() );
	Assert( neighborSurfel.GetDirection() != m_SurfelAreas[m_nCurrentFloodFillAreaIndex].GetDirection() ); 
	m_SurfelAreas[m_nCurrentFloodFillAreaIndex].AddNeighborSurfel( neighborSurfel, surfelEdge );
}

void CVoxelAreaSampler::CollectPointsInArea( SurfelAreaHandle_t areaHandle, CUtlVector< Vector > *pPoints ) const
{
	int nAreaIndex = ( int )areaHandle;
	if ( nAreaIndex < 0 || nAreaIndex >= m_SurfelAreas.Count() )
	{
		return;
	}

	int nSurfelCount = m_SurfelAreas[nAreaIndex].GetSurfelCount();
	for ( int i = 0; i < nSurfelCount; ++ i )
	{
		Surfel_t surfel = m_SurfelAreas[nAreaIndex].GetSurfel( i );
		IntVector3D vPosition = m_pVoxelGrid->GetPositionFromBitIndex( surfel.m_nVoxelBitIndex );

		float flEdgeLength = ( float )m_pVoxelGrid->GetGridPrecision();

		// Center of the voxel
		Vector vCenter = vPosition.ToVector() + Vector( flEdgeLength, flEdgeLength, flEdgeLength ) * 0.5f;

		// Center of the surfel
		vCenter += GetDirectionVector( surfel.GetDirection() ).ToVector() * flEdgeLength * 0.5f;

		pPoints->AddToTail( vCenter );
	}
}

void CVoxelAreaSampler::WalkPerimeter( SurfelAreaHandle_t areaHandle, CUtlVector< SurfelEdge_t > *pPerimeterSurfelEdges, CUtlVector< CUtlVector< SurfelEdge_t > > *pHolePerimeterSurfels ) const
{
	int nAreaIndex = ( int )areaHandle;
	if ( nAreaIndex < 0 || nAreaIndex >= m_SurfelAreas.Count() )
	{
		return;
	}

	// Find an extremal point to start with
	int nSurfelCount = m_SurfelAreas[nAreaIndex].GetSurfelCount();
	VoxelDirection_t voxelDirection = m_SurfelAreas[nAreaIndex].GetDirection();

	VoxelDirection_t majorDirection = GetPlanarNeighborDirection( voxelDirection, 0 );
	VoxelDirection_t minorDirection = GetPlanarNeighborDirection( voxelDirection, 1 );

	int nMajorAxisIndex = GetAxisIndex( majorDirection );
	int nMinorAxisIndex = GetAxisIndex( minorDirection );
	int nMajorAxisScale = GetAxisScale( majorDirection );
	int nMinorAxisScale = GetAxisScale( minorDirection );
	
	int nMajorAxisLowestValue = INT_MAX;
	int nMinorAxisLowestValue = INT_MAX;
	Surfel_t startingSurfel;
	
	Assert( nSurfelCount > 0 );

	for ( int i = 0; i < nSurfelCount; ++ i )
	{
		Surfel_t surfel = m_SurfelAreas[nAreaIndex].GetSurfel( i );
		IntVector3D vPosition = m_pVoxelGrid->GetPositionFromBitIndex( surfel.m_nVoxelBitIndex );
		if ( vPosition[nMajorAxisIndex] * nMajorAxisScale < nMajorAxisLowestValue || ( vPosition[nMajorAxisIndex] * nMajorAxisScale == nMajorAxisLowestValue && vPosition[nMinorAxisIndex] * nMinorAxisScale < nMinorAxisLowestValue ) )
		{
			startingSurfel = surfel;
			nMajorAxisLowestValue = vPosition[nMajorAxisIndex] * nMajorAxisScale;
			nMinorAxisLowestValue = vPosition[nMinorAxisIndex] * nMinorAxisScale;
		}
	}
	
	// Ensure that this surfel is valid and that we have no immediate neighbors with more extremal major/minor axis coordinates
	Assert( startingSurfel.IsValid() );
	Assert( !GetNeighborSurfelInArea( startingSurfel, areaHandle, GetOppositeDirection( majorDirection ) ).IsValid() );
	Assert( !GetNeighborSurfelInArea( startingSurfel, areaHandle, GetOppositeDirection( minorDirection ) ).IsValid() );
	
	// Found the "lowest" corner surfel, walk the outer perimeter (clockwise) from here
	WalkSingleBoundary( areaHandle, SurfelEdge_t( startingSurfel, GetOppositeDirection( minorDirection ) ), majorDirection, minorDirection, pPerimeterSurfelEdges );

	if ( pHolePerimeterSurfels != NULL )
	{
		// A set of all unique surfel edges encountered so far
		CSurfelEdgeSet surfelEdgeSet;
		for ( int i = 0; i < pPerimeterSurfelEdges->Count(); ++ i )
		{
			surfelEdgeSet.InsertSurfelEdge( pPerimeterSurfelEdges->Element( i ) );
		}

		// Now find all "holes" in the area and walk their inner perimeters counter-clockwise
		for ( int i = 0; i < m_SurfelAreas[nAreaIndex].GetNeighborSurfelCount(); ++ i )
		{
			SurfelEdge_t boundaryEdge = m_SurfelAreas[nAreaIndex].GetBoundaryEdge( i );
			Assert( m_SurfelSet.GetSurfelAreaHandle( boundaryEdge.m_Surfel ) == nAreaIndex );

			if ( surfelEdgeSet.Contains( boundaryEdge ) )
			{
				// Already included in a previous boundary walk
				continue;
			}

			int nHoleIndex = pHolePerimeterSurfels->AddToTail();
			CUtlVector< SurfelEdge_t > *pSurfelEdges = &pHolePerimeterSurfels->Element( nHoleIndex );
			WalkSingleBoundary( areaHandle, boundaryEdge, majorDirection, minorDirection, pSurfelEdges );

			for ( int j = 0; j < pSurfelEdges->Count(); ++ j )
			{
				surfelEdgeSet.InsertSurfelEdge( pSurfelEdges->Element( j ) );
			}
		}
	}
}

bool CVoxelAreaSampler::GetAreaPolygon( SurfelAreaHandle_t areaHandle, CUtlVector< Vector > *pPoints ) const
{
	CUtlVector< SurfelEdge_t > perimeterSurfelEdges;
	CUtlVector< CUtlVector< SurfelEdge_t > > holeSurfelEdges;

	WalkPerimeter( areaHandle, &perimeterSurfelEdges, &holeSurfelEdges );
	// Holes should have been removed already
	Assert( holeSurfelEdges.Count() == 0 );
	int nPerimeterEdgeCount = perimeterSurfelEdges.Count();
	if ( nPerimeterEdgeCount == 0 )
	{
		return false;
	}

	float flPolygonSimplifyThreshold = voxel_polygon_simplify_threshold.GetFloat();
	GetPolygonFromPerimeter( perimeterSurfelEdges, m_pVoxelGrid, pPoints );

	Vector vNormal = GetDirectionVector( perimeterSurfelEdges[0].m_Surfel.GetDirection() ).ToVector();

	SimplifyPolygon( pPoints, vNormal, 1.0f );
	SimplifyPolygonQEM( pPoints, vNormal, flPolygonSimplifyThreshold, true );

	if ( IsConcave( pPoints->Base(), pPoints->Count(), vNormal ) )
	{
		return false;
	}

	return true;
}

void CVoxelAreaSampler::Update()
{
	int i = 0;
	while ( IsGenerating() && i < voxel_area_iterations_per_tick.GetInt() )
	{
		ExecuteIteration();
		++ i;
	}
}

//////////////////////////////////////////////////////////////////////////
// Private Implementation
//////////////////////////////////////////////////////////////////////////

int CVoxelAreaSampler::FindStartingVoxelIndex( const Vector &vSeedPosition )
{
	int nStartingVoxelBitIndex = INVALID_VOXEL_BIT_INDEX;
	IntVector3D vGridStartPosition( vSeedPosition, VOXEL_EPSILON );
	if ( m_pVoxelGrid->IsPointInBounds( vGridStartPosition ) )
	{
		CVoxelGrid::Trace_t trace;
		m_pVoxelGrid->TraceAxialRay( vGridStartPosition, VD_DOWN, CVoxelGrid::TRACE_INFINITE, &trace );
		if ( !trace.m_bStartSolid && !trace.m_bNoHit )
		{
			nStartingVoxelBitIndex = trace.m_nBitIndex;
		}
		else
		{
			if ( trace.m_bStartSolid )
			{
				const int nMaxSteps = voxel_starting_seed_vertical_steps.GetInt();
				for ( int nStep = 0; nStep < nMaxSteps; ++ nStep )
				{
					// Walk up a step at a time; if it's not solid, consider this to be a valid starting point
					IntVector3D vStepUp = trace.m_vHit + IntVector3D( 0, 0, nStep * m_pVoxelGrid->GetGridPrecision() );
					if ( m_pVoxelGrid->IsPointInBounds( vStepUp ) && !m_pVoxelGrid->IsPointSolid( vStepUp ) )
					{
						nStartingVoxelBitIndex = m_pVoxelGrid->GetBitIndexFromPosition( trace.m_vHit );
						break;
					}
				}
				if ( nStartingVoxelBitIndex == INVALID_VOXEL_BIT_INDEX )
				{
					Log_Warning( LOG_VOXELIZER, "Seed position embedded in solid.\n" );
				}
			}
			else
			{
				Log_Warning( LOG_VOXELIZER, "No ground beneath seed position.\n" );
			}
		}
	}
	else
	{
		Log_Warning( LOG_VOXELIZER, "Seed position not within voxel volume bounds.\n" );
	}

	return nStartingVoxelBitIndex;
}


void CVoxelAreaSampler::BuildSurfelSetFromAreas()
{
	Assert( m_SurfelSet.Count() == 0 );
	for ( int nSurfelArea = 0; nSurfelArea < m_SurfelAreas.Count(); ++ nSurfelArea )
	{
		int nSurfelCount = m_SurfelAreas[nSurfelArea].GetSurfelCount();
		const CSurfelArea *pSurfelArea = &m_SurfelAreas[nSurfelArea];
		for ( int nSurfel = 0; nSurfel < nSurfelCount; ++ nSurfel )
		{
			m_SurfelSet.InsertSurfel( pSurfelArea->GetSurfel( nSurfel ), nSurfelArea );
		}
	}
}

void CVoxelAreaSampler::ExecuteIteration()
{
	switch ( m_State )
	{
	case ES_FLOOD_FILLING_AREAS:
		if ( m_VoxelStack.Count() == 0 )
		{
			if ( m_NewAreaVoxelStack.Count() > 0 )
			{
				// Done flood filling the current area, pull a new candidate off of the "new area" stack.
				BeginNewArea();

				// If there are new areas to begin, m_VoxelStack.Count == 1, otherwise we'll exhaust both stacks
				// and move to the next state
			}
			else
			{
				ValidateSurfelSet();
				if ( m_State == m_LastStep )
				{
					m_State = ES_DONE;
				}
				else
				{
					Log_Msg( LOG_VOXELIZER, "\tVoxel Area Sampler: culling areas (airspace test).\n" );
					m_State = ES_CULLING_AREAS;
				}
			}
		}
		else
		{
			// Continue flood filling the current area
			FloodFillIteration();
		}
		break;

	case ES_CULLING_AREAS:
	case ES_CULLING_AREAS_POST_SPLIT:
		if ( m_nCurrentCullAreaIndex < m_SurfelAreas.Count() )
		{
			// Do the airspace test only on the first pass
			CullAreaIteration( m_State == ES_CULLING_AREAS );
			++ m_nCurrentCullAreaIndex;
		}
		else
		{
			ValidateSurfelSet();
			RemoveEmptyAreas();
			ValidateSurfelSet();
			if ( m_State == m_LastStep )
			{
				m_State = ES_DONE;
			}
			else
			{
				if ( m_State == ES_CULLING_AREAS )
				{
					Log_Msg( LOG_VOXELIZER, "\tVoxel Area Sampler: splitting areas.\n" );
					m_State = ES_SPLITTING_AREAS;
				}
				else
				{
					Log_Msg( LOG_VOXELIZER, "\tVoxel Area Sampler: finding neighbors.\n" );
					m_State = ES_FINDING_NEIGHBORS;
				}
			}
		}
		break;

	case ES_SPLITTING_AREAS:
		if ( m_nCurrentSplitAreaIndex < m_SurfelAreas.Count() )
		{
			// Will increment m_nCurrentSplitAreaIndex when an area is done being split
			SplitAreaIteration();
		}
		else
		{
			ValidateSurfelSet();
			m_nCurrentCullAreaIndex = 0;
			if ( m_State == m_LastStep )
			{
				m_State = ES_DONE;
			}
			else
			{
				Log_Msg( LOG_VOXELIZER, "\tVoxel Area Sampler: culling areas (post-split).\n" );
				m_State = ES_CULLING_AREAS_POST_SPLIT;
			}
		}
		break;

	case ES_FINDING_NEIGHBORS:
		if ( m_nCurrentFindNeighborAreaIndex < m_SurfelAreas.Count() )
		{
			// Compute connectivity for surfel areas
			FindNeighborIteration();
			++ m_nCurrentFindNeighborAreaIndex;
		}
		else
		{
			ValidateSurfelSet();
			if ( m_State == m_LastStep )
			{
				m_State = ES_DONE;
			}
			else
			{
				Log_Msg( LOG_VOXELIZER, "\tVoxel Area Sampler: culling unreachable areas.\n" );
				m_State = ES_CULLING_UNREACHABLE_AREAS;
			}
		}
		break;

	case ES_CULLING_UNREACHABLE_AREAS:
		if ( voxel_cull_unreachable_areas.GetBool() )
		{
			CullUnreachableAreas();
		}
		
		ValidateSurfelSet();
		// @TODO: temporarily skip over the area combination
		Log_Msg( LOG_VOXELIZER, "\tVoxel Area Sampler: done.\n" );
		m_State = ES_DONE; // ES_COMBINING_AREAS;
		break;

	case ES_COMBINING_AREAS:
		if ( m_nCurrentCombineAreaIndex < m_SurfelAreas.Count() )
		{
			// Greedily grow horizontal areas to include neighboring areas so long as we can keep 
			// squared error below a specified threshold

			if ( m_IsAreaCombined.GetNumBits() == 0 )
			{
				m_IsAreaCombined.Resize( m_SurfelAreas.Count(), true );
			}

			// Only start crawling from horizontal surfaces we haven't yet visited
			if ( !m_IsAreaCombined.IsBitSet( m_nCurrentCombineAreaIndex ) && m_SurfelAreas[m_nCurrentCombineAreaIndex].GetDirection() == VD_UP )
			{
				CUtlVector< SurfelAreaHandle_t > candidateAreaList;

				// Begin growing a new area
				m_CombinedAreas.AddToTail();
				CCombinedArea *pCombinedArea = &m_CombinedAreas[m_CombinedAreas.Count() - 1];

				int nListIndex = 0;
				candidateAreaList.AddToTail( m_nCurrentCombineAreaIndex );
				while ( nListIndex < candidateAreaList.Count() )
				{
					SurfelAreaHandle_t areaHandle = candidateAreaList[nListIndex];
					++ nListIndex;

					if ( !m_IsAreaCombined.IsBitSet( areaHandle ) )
					{
						// Successfully grew the area; add neighbors of this area as potential candidates for further growth
						if ( pCombinedArea->TryAddArea( areaHandle, this ) )
						{
							m_IsAreaCombined.Set( areaHandle );
							for ( int i = 0; i < m_SurfelAreas[areaHandle].GetNeighborAreaCount(); ++ i )
							{
								SurfelAreaHandle_t neighborArea = m_SurfelAreas[areaHandle].GetNeighborArea( i );
								if ( !m_IsAreaCombined.IsBitSet( neighborArea ) && candidateAreaList.Find( neighborArea ) == - 1 )
								{
									candidateAreaList.AddToTail( neighborArea );
								}
							}
						}
					}
				}
			}

			++ m_nCurrentCombineAreaIndex;
		}
		else
		{
			m_State = ES_DONE;
		}
		break;
	}
}

void CVoxelAreaSampler::BeginNewArea()
{
	while ( m_NewAreaVoxelStack.Count() > 0 )
	{
		Surfel_t surfel = m_NewAreaVoxelStack.Top();
		m_NewAreaVoxelStack.Pop();

		// Check to see if this voxel has already been included in another area
		if ( !m_SurfelSet.Contains( surfel ) )
		{
			// Found a new area to crawl
			++ m_nCurrentFloodFillAreaIndex;
			m_VoxelStack.Push( surfel );
			m_SurfelAreas.AddToTail();
			m_SurfelAreas[m_nCurrentFloodFillAreaIndex].SetDirection( surfel.GetDirection() );
			AddSurfel( surfel );
			return;
		}
	}
}

void CVoxelAreaSampler::FloodFillIteration()
{
	Surfel_t surfel = m_VoxelStack.Top();
	m_VoxelStack.Pop();

	// Search for valid neighbors along our current plane
	IntVector3D vVoxelPosition = m_pVoxelGrid->GetPositionFromBitIndex( surfel.m_nVoxelBitIndex );

	// 4 neighbor positions to attempt to flood-fill to
	int neighboringVoxelBitIndices[4];
	// If we wrap around the current voxel in the direction of vTestPosition[i], what face would we be on?
	VoxelDirection_t adjacentFaceDirection[4];
	
	for ( int i = 0; i < 4; ++ i )
	{
		adjacentFaceDirection[i] = GetPlanarNeighborDirection( surfel.GetDirection(), i );
		neighboringVoxelBitIndices[i] = m_pVoxelGrid->GetNeighborBitIndex( surfel.m_nVoxelBitIndex, adjacentFaceDirection[i] );
	}
	
	// Iterate over the 4 co-planar neighbors
	for ( int i = 0; i < 4; ++ i )
	{
		// If we haven't gone outside the voxel grid...
		if ( neighboringVoxelBitIndices[i] != -1 )
		{
			Surfel_t neighborSurfel( neighboringVoxelBitIndices[i], surfel.GetDirection() );

			// If the voxel face is not already contained in the set of explored voxels...
			if ( !m_SurfelSet.Contains( neighborSurfel.AsInteger() ) )
			{
				// If the neighboring voxel is solid...
				if ( m_pVoxelGrid->TestBit( neighborSurfel.m_nVoxelBitIndex ) )
				{	
					// Test the position 1 step "above" (normal to) the neighboring voxel to see if the neighboring
					// voxel is a "surface" voxel.
					int nAboveNeighborVoxelBitIndex = m_pVoxelGrid->GetNeighborBitIndex( neighborSurfel.m_nVoxelBitIndex, surfel.GetDirection() );
					if ( nAboveNeighborVoxelBitIndex != -1 )
					{
						if ( !m_pVoxelGrid->TestBit( nAboveNeighborVoxelBitIndex ) )
						{
							// Found a new, in-bounds, neighboring, surface voxel to add to the current area
							m_VoxelStack.Push( neighborSurfel );
							AddSurfel( neighborSurfel );
						}
						else
						{
							// Found a "wall" cutting off the flood fill; add the surfel along that wall to the future search list
							// for new areas.
							//
							// ________|   <-- we've reached the end of a connected, co-planar area and hit a wall
							Surfel_t adjacentSurfel( nAboveNeighborVoxelBitIndex, GetOppositeDirection( adjacentFaceDirection[i] ) );
							AddNeighborSurfel( adjacentSurfel, SurfelEdge_t( surfel, adjacentFaceDirection[i] ) );
						}
					}
				}
				else
				{
					// Found a "drop off" cutting off the flood fill.
					// Neighboring voxel is not solid, which means that the this voxel is the boundary of the area.
					// Add the surfel along the drop off to the future search list.
					//
					// ________    <--- surfels on top comprise the connected, co-planar area
					//         |   <--- this perpendicular surfel is a "drop off" from the area and marks the boundary
					Surfel_t adjacentSurfel( surfel.m_nVoxelBitIndex, adjacentFaceDirection[i] );
					AddNeighborSurfel( adjacentSurfel, SurfelEdge_t( surfel, adjacentFaceDirection[i] ) );
				}
			}
		}
		else
		{
			// Gone outside voxel grid, add an "invalid" neighbor surfel
			AddNeighborSurfel( Surfel_t(), SurfelEdge_t( surfel, adjacentFaceDirection[i] ) );
		}
	}
}

void CVoxelAreaSampler::CullAreaIteration( bool bAirspaceTest )
{
	int nMinSize = MAX( voxel_area_min_size.GetInt(), 1 );
	bool bHorizontalOnly = voxel_area_horizontal_only.GetBool();

	CSurfelArea *pSurfelArea = &m_SurfelAreas[m_nCurrentCullAreaIndex];
	if ( pSurfelArea->GetSurfelCount() < nMinSize )
	{
		pSurfelArea->Clear( &m_SurfelSet );
	}
	else if ( bHorizontalOnly && pSurfelArea->GetDirection() != VD_UP )
	{
		pSurfelArea->Clear( &m_SurfelSet );
	}
	else if ( bAirspaceTest )
	{
		int nGridSize = m_pVoxelGrid->GetGridPrecision();
		int nMinGirth = ( ( voxel_area_min_girth.GetInt() / 2 ) + nGridSize - 1 ) / nGridSize;
		int nMinHeight = ( voxel_area_min_height.GetInt() + nGridSize - 1 ) / nGridSize;
		int nIgnoreStepHeight = MAX( voxel_area_ignore_step_height.GetInt() / nGridSize, 0 );
//		int nMinFootprint = ( voxel_area_min_footprint.GetInt() + nGridSize - 1 ) / nGridSize;

		VoxelDirection_t primaryDirection = GetPlanarNeighborDirection( pSurfelArea->GetDirection(), 0 );
		VoxelDirection_t secondaryDirection = GetPlanarNeighborDirection( pSurfelArea->GetDirection(), 1 );

		// Skip airspace test if the airspace volume is 0
		if ( nMinGirth <= 0 || nMinHeight <= 0 || nIgnoreStepHeight >= nMinHeight )
			return;

		// @TODO: lots of redundant area testing here, could probably be optimized
		{
			// Footprint test
// 			CUtlScalarHash< bool > surfelFootprintValidMap;
// 			for ( int nSurfel = 0; nSurfel < pSurfelArea->GetSurfelCount(); ++ nSurfel )
// 			{
// 				surfelFootprintValidMap.Insert( pSurfelArea->GetSurfel( nSurfel ).AsInteger(), false );
// 			}
//  
// 			for ( int nSurfel = 0; nSurfel < pSurfelArea->GetSurfelCount(); ++ nSurfel )
// 			{
// 				Surfel_t currentSurfel = pSurfelArea->GetSurfel( nSurfel );
// 
// 				bool bValidFootPrint = true;
// 				Surfel_t currentSurfelX = currentSurfel;
// 				for ( int x = 0; x < nMinFootprint; ++ x )
// 				{
// 					bValidFootPrint = bValidFootPrint && currentSurfelX.IsValid();
// 					if ( !bValidFootPrint )
// 						break;
// 
// 					Surfel_t currentSurfelY = currentSurfelX;
// 					for ( int y = 1; y < nMinFootprint; ++ y )
// 					{
// 						currentSurfelY = GetNeighborSurfelInArea( currentSurfelY, m_nCurrentCullAreaIndex, secondaryDirection );
// 						bValidFootPrint = bValidFootPrint && currentSurfelY.IsValid();
// 						if ( !bValidFootPrint )
// 							break;
// 					}
// 					currentSurfelX = GetNeighborSurfelInArea( currentSurfelX, m_nCurrentCullAreaIndex, primaryDirection );
// 				}
// 
// 				if ( bValidFootPrint )
// 				{
// 					currentSurfelX = currentSurfel;
// 					for ( int x = 0; x < nMinFootprint; ++ x )
// 					{
// 						UtlHashFastHandle_t handle = surfelFootprintValidMap.FindByUniqueKey( currentSurfelX.AsInteger() );
// 						surfelFootprintValidMap[handle] = true;
// 
// 						Surfel_t currentSurfelY = currentSurfelX;
// 						for ( int y = 1; y < nMinFootprint; ++ y )
// 						{
// 							currentSurfelY = GetNeighborSurfelInArea( currentSurfelY, m_nCurrentCullAreaIndex, secondaryDirection );
// 
// 							handle = surfelFootprintValidMap.FindByUniqueKey( currentSurfelY.AsInteger() );
// 							surfelFootprintValidMap[handle] = true;
// 						}
// 
// 						currentSurfelX = GetNeighborSurfelInArea( currentSurfelX, m_nCurrentCullAreaIndex, primaryDirection );
// 					}
// 				}
// 			}

			// Airspace (height/girth) test
			CUtlScalarHash< bool > surfelAirspaceValidMap;
			
			for ( int nSurfel = 0; nSurfel < pSurfelArea->GetSurfelCount(); ++ nSurfel )
			{	
				bool bAirspaceValid = false;
				int nBoxLength = 2 * nMinGirth + 1;
				
				Surfel_t currentSurfel = pSurfelArea->GetSurfel( nSurfel );

				// Start in the "lower" corner of the box we need to test
				int nVoxelAbove = m_pVoxelGrid->GetNeighborBitIndex( currentSurfel.m_nVoxelBitIndex, pSurfelArea->GetDirection() );
				Assert( nVoxelAbove != INVALID_VOXEL_BIT_INDEX );
				IntVector3D vStart = m_pVoxelGrid->GetPositionFromBitIndex( nVoxelAbove ) + 
					( GetDirectionVector( GetOppositeDirection( primaryDirection ) ) + GetDirectionVector( GetOppositeDirection( secondaryDirection ) ) ) * nMinGirth * nGridSize + 
					GetDirectionVector( pSurfelArea->GetDirection() ) * nIgnoreStepHeight * nGridSize;
				
				if ( m_pVoxelGrid->IsPointInBounds( vStart ) )
				{
					int nCurrentVoxelX = m_pVoxelGrid->GetBitIndexFromPosition( vStart );
					for ( int x = 0; x < nBoxLength; ++ x )
					{
						int nCurrentVoxelY = nCurrentVoxelX;
						for ( int y = 0; y < nBoxLength; ++ y )
						{
							int nCurrentVoxelZ = nCurrentVoxelY;
							// Always test the full vertical pillar of voxels over the center surfel.
							// Ignore the first nIgnoreStepHeight steps for the other neighboring surfels.
							int nStartHeight = ( x == nMinGirth && y == nMinGirth ) ? 0 : nIgnoreStepHeight;
							for ( int z = nStartHeight; z < nMinHeight; ++ z )
							{
								if ( nCurrentVoxelZ == -1 || m_pVoxelGrid->TestBit( nCurrentVoxelZ ) )
								{
									goto DoneAirspaceTesting;
								}

								nCurrentVoxelZ = m_pVoxelGrid->GetNeighborBitIndex( nCurrentVoxelZ, pSurfelArea->GetDirection() );
							}
							nCurrentVoxelY = m_pVoxelGrid->GetNeighborBitIndex( nCurrentVoxelY, secondaryDirection );
						}
						nCurrentVoxelX = m_pVoxelGrid->GetNeighborBitIndex( nCurrentVoxelX, primaryDirection );
					}
					bAirspaceValid = true;
				}

DoneAirspaceTesting:
				surfelAirspaceValidMap.Insert( currentSurfel.AsInteger(), bAirspaceValid );
			}

			// Remove neighbor information for surfels which are going to be culled
			for ( int nSurfelNeighbor = 0; nSurfelNeighbor < pSurfelArea->GetNeighborSurfelCount(); ++ nSurfelNeighbor )
			{
				Surfel_t surfel = pSurfelArea->GetBoundaryEdge( nSurfelNeighbor ).m_Surfel;
				UtlHashFastHandle_t handle = surfelAirspaceValidMap.FindByUniqueKey( surfel.AsInteger() );
				if ( !surfelAirspaceValidMap[handle] )
				{
					pSurfelArea->FastRemoveNeighborSurfel( nSurfelNeighbor );
					-- nSurfelNeighbor;
				}
			}

			// Add neighbor information for surfels which border those that are about to be culled
			for ( int nSurfel = 0; nSurfel < pSurfelArea->GetSurfelCount(); ++ nSurfel )
			{
				Surfel_t surfel = pSurfelArea->GetSurfel( nSurfel );
				UtlHashFastHandle_t handle = surfelAirspaceValidMap.FindByUniqueKey( surfel.AsInteger() );
				if ( surfelAirspaceValidMap[handle] )
				{
					for ( int nDirection = 0; nDirection < 4; ++ nDirection )
					{
						// Search the 4 neighbors and see if neighbor areas need to be added
						VoxelDirection_t planarDirection = GetPlanarNeighborDirection( pSurfelArea->GetDirection(), nDirection );
						Surfel_t neighborSurfel = GetNeighborSurfelInArea( surfel, m_nCurrentCullAreaIndex, planarDirection );
						if ( neighborSurfel.IsValid() )
						{
							handle = surfelAirspaceValidMap.FindByUniqueKey( neighborSurfel.AsInteger() );
							if ( !surfelAirspaceValidMap[handle] )
							{
								pSurfelArea->AddNeighborSurfel( neighborSurfel, SurfelEdge_t( surfel, planarDirection ) );
							}
						}
					}
				}
			}

			// Remove surfels which do not pass the footprint test
			for ( int nSurfel = pSurfelArea->GetSurfelCount() - 1; nSurfel >= 0; -- nSurfel )
			{
				Surfel_t surfel = pSurfelArea->GetSurfel( nSurfel );
				UtlHashFastHandle_t handle = surfelAirspaceValidMap.FindByUniqueKey( surfel.AsInteger() );
				if ( !surfelAirspaceValidMap[handle] )
				{
					m_SurfelSet.RemoveSurfel( surfel );
					pSurfelArea->FastRemoveSurfel( nSurfel );
				}
			}
		}

		// Flood fill to find disconnected areas (since removing surfels above may have created islands)
		if ( pSurfelArea->GetSurfelCount() > 0 )
		{
			// A map that stores the iteration on which a given surfel was visited
			CUtlScalarHash< int > surfelVisitedMap;
			for ( int nSurfel = 0; nSurfel < pSurfelArea->GetSurfelCount(); ++ nSurfel )
			{
				surfelVisitedMap.Insert( pSurfelArea->GetSurfel( nSurfel ).AsInteger(), -1 );
			}

			int nVisitedSurfels = 0;
			int nVisitIteration = 0;

			while ( nVisitedSurfels < pSurfelArea->GetSurfelCount() )
			{
				CUtlVector< Surfel_t > floodFillStack;

				for ( int nSurfel = 0; nSurfel < pSurfelArea->GetSurfelCount(); ++ nSurfel )
				{
					Surfel_t surfel = pSurfelArea->GetSurfel( nSurfel );
					if ( surfelVisitedMap[surfelVisitedMap.FindByUniqueKey( surfel.AsInteger() )] == -1 )
					{
						floodFillStack.AddToTail( surfel );
						break;
					}
				}
				Assert( floodFillStack.Count() == 1 );

				while ( floodFillStack.Count() > 0 )
				{
					Surfel_t currentSurfel = floodFillStack[floodFillStack.Count() - 1];
					floodFillStack.FastRemove( floodFillStack.Count() - 1 );

					UtlHashFastHandle_t handle = surfelVisitedMap.FindByUniqueKey( currentSurfel.AsInteger() );
					if ( surfelVisitedMap[handle] == -1 )
					{
						surfelVisitedMap[handle] = nVisitIteration;
						++ nVisitedSurfels;

						// Try to add the 4 planar neighbors to the stack
						for ( int nDirection = 0; nDirection < 4; ++ nDirection )
						{
							VoxelDirection_t planarDirection = GetPlanarNeighborDirection( pSurfelArea->GetDirection(), nDirection );
							Surfel_t neighborSurfel = GetNeighborSurfelInArea( currentSurfel, m_nCurrentCullAreaIndex, planarDirection );
							if ( neighborSurfel.IsValid() )
							{
								int nNeighborVisitedIteration = surfelVisitedMap[surfelVisitedMap.FindByUniqueKey( neighborSurfel.AsInteger() )];
								Assert( nNeighborVisitedIteration == -1 || nNeighborVisitedIteration == nVisitIteration );
								if ( nNeighborVisitedIteration == -1 )
								{
									floodFillStack.AddToTail( neighborSurfel );
								}
							}
						}
					}
				}

				++ nVisitIteration;
			}

			// We have more than 1 resulting area, create new ones for the split data
			int nNewAreas = nVisitIteration - 1;
			if ( nNewAreas > 0 )
			{
				int nFirstNewArea = m_SurfelAreas.Count();
				m_SurfelAreas.AddMultipleToTail( nNewAreas );

				// Refresh the pointer since adding new areas may have invalidated the surfel area pointers
				pSurfelArea = &m_SurfelAreas[m_nCurrentCullAreaIndex];

				// If this was one of the starting areas, add its newly split areas to the list of starting areas
				if ( m_StartingAreas.Find( m_nCurrentCullAreaIndex ) != -1 )
				{
					for ( int i = 0; i < nNewAreas; ++ i )
					{
						m_StartingAreas.AddToTail( nFirstNewArea + i );
					}
				}

				CSurfelArea *pNewSurfelAreas = &m_SurfelAreas[nFirstNewArea];
				for ( int nNewArea = 0; nNewArea < nNewAreas; ++ nNewArea )
				{
					pNewSurfelAreas[nNewArea].SetDirection( pSurfelArea->GetDirection() );
					for ( int nSurfel = pSurfelArea->GetSurfelCount() - 1; nSurfel >= 0; -- nSurfel )
					{
						Surfel_t surfel = pSurfelArea->GetSurfel( nSurfel );
						UtlHashFastHandle_t handle = surfelVisitedMap.FindByUniqueKey( surfel.AsInteger() );
						if ( surfelVisitedMap[handle] == nNewArea + 1 )
						{
							m_SurfelSet.ChangeSurfelArea( surfel, nFirstNewArea + nNewArea );
							pNewSurfelAreas[nNewArea].AddSurfel( surfel );
							pSurfelArea->FastRemoveSurfel( nSurfel );
						}
					}
				}

				for ( int nSurfelNeighbor = 0; nSurfelNeighbor < pSurfelArea->GetNeighborSurfelCount(); ++ nSurfelNeighbor )
				{
					Surfel_t surfel = pSurfelArea->GetBoundaryEdge( nSurfelNeighbor ).m_Surfel;
					UtlHashFastHandle_t handle = surfelVisitedMap.FindByUniqueKey( surfel.AsInteger() );
					int nNewArea = surfelVisitedMap[handle] - 1;
					if ( nNewArea >= 0 )
					{
						pNewSurfelAreas[nNewArea].AddNeighborSurfel( pSurfelArea->GetNeighborSurfel( nSurfelNeighbor ), pSurfelArea->GetBoundaryEdge( nSurfelNeighbor ) );
						pSurfelArea->FastRemoveNeighborSurfel( nSurfelNeighbor );

						-- nSurfelNeighbor;
					}
				}
			}
		}
	}
}

void CVoxelAreaSampler::SplitAreaIteration()
{
	CSurfelArea *pSurfelArea = &m_SurfelAreas[m_nCurrentSplitAreaIndex];
	CUtlVector< SurfelEdge_t > perimeterSurfelEdges;
	CUtlVector< CUtlVector< SurfelEdge_t > > holeSurfelEdges;
	CSurfelPerimeterEdgeSet perimeterSurfelEdgeSet;
	
	WalkPerimeter( m_nCurrentSplitAreaIndex, &perimeterSurfelEdges, &holeSurfelEdges );
	int nPerimeterEdgeCount = perimeterSurfelEdges.Count();
	Assert( nPerimeterEdgeCount > 0 );

	// See if we need further splitting (concavity or holes necessitate it)
	if ( holeSurfelEdges.Count() == 0 )
	{
		float flPolygonSimplifyThreshold = voxel_polygon_simplify_threshold.GetFloat();
		CUtlVector< Vector > perimeterPoints;
		GetPolygonFromPerimeter( perimeterSurfelEdges, m_pVoxelGrid, &perimeterPoints );

		Vector vNormal = GetDirectionVector( perimeterSurfelEdges[0].m_Surfel.GetDirection() ).ToVector();

		SimplifyPolygon( &perimeterPoints, vNormal, 1.0f );
		SimplifyPolygonQEM( &perimeterPoints, vNormal, flPolygonSimplifyThreshold, true );

		if ( !IsConcave( perimeterPoints.Base(), perimeterPoints.Count(), vNormal ) )
		{
			++ m_nCurrentSplitAreaIndex;
			return;
		}
	}	

	for ( int i = 0; i < nPerimeterEdgeCount; ++ i )
	{
		perimeterSurfelEdgeSet.InsertSurfelEdge( i, perimeterSurfelEdges[i] );
	}

	int nBestStart = -1, nBestEnd = -1;
	Surfel_t bestSplitStartSurfel;
	VoxelDirection_t bestSplitPlaneNormalDirection = VD_INVALID;
	int nBestSplitLength = -1;
	float flBestRatio = 1.0f;
	const float flMinSplitDistance = voxel_split_difference.GetFloat();

	for ( int i = 0; i < nPerimeterEdgeCount; ++ i )
	{
		int nNextSurfelIndex = ( i + 1 ) % nPerimeterEdgeCount;
		VoxelDirection_t walkDirection = GetCrossProductDirection( perimeterSurfelEdges[i].m_EdgeDirection, pSurfelArea->GetDirection() );
		VoxelDirection_t splitDirection = GetOppositeDirection( perimeterSurfelEdges[i].m_EdgeDirection );
		
		Assert( GetCrossProductDirection( walkDirection, pSurfelArea->GetDirection() ) == splitDirection );

		if ( perimeterSurfelEdges[i].m_Surfel == perimeterSurfelEdges[nNextSurfelIndex].m_Surfel )
		{
			// Making an inward (right) turn, don't do any split tests
			Assert( perimeterSurfelEdges[nNextSurfelIndex].m_EdgeDirection == walkDirection );
		}
		else 
		{
			// Making a forward or outward (left) movement, do at least 1 split test
			int nDestinationSurfelIndex;
			int nStraightLineDistance;
			TestSplit( perimeterSurfelEdges[i].m_Surfel, perimeterSurfelEdges, perimeterSurfelEdgeSet, splitDirection, &nDestinationSurfelIndex, &nStraightLineDistance );
			Surfel_t nextSurfel = GetNeighborSurfel( perimeterSurfelEdges[i].m_Surfel, walkDirection, m_pVoxelGrid );
			
			int nPerimeterDistance = ( nDestinationSurfelIndex - i + nPerimeterEdgeCount ) % nPerimeterEdgeCount;
			nPerimeterDistance = MIN( nPerimeterDistance, nPerimeterEdgeCount - nPerimeterDistance );
			nPerimeterDistance *= m_pVoxelGrid->GetGridPrecision();
			float flPerimeterOverStraight = ( float )nPerimeterDistance / ( float )nStraightLineDistance;
			if ( ( nPerimeterDistance - nStraightLineDistance ) > flMinSplitDistance && flPerimeterOverStraight > flBestRatio )
			{
				nBestStart = i;
				nBestEnd = nDestinationSurfelIndex;
				bestSplitStartSurfel = nextSurfel;
				bestSplitPlaneNormalDirection = walkDirection;
				nBestSplitLength = nStraightLineDistance;
				flBestRatio = flPerimeterOverStraight;
			}

			if ( perimeterSurfelEdges[i].m_EdgeDirection == perimeterSurfelEdges[nNextSurfelIndex].m_EdgeDirection )
			{
				// Making a forward movement, we're done
				Assert( perimeterSurfelEdges[nNextSurfelIndex].m_Surfel == nextSurfel );
			}
			else
			{
				// Making an outward (left) turn, do a 2nd split test
				Assert( perimeterSurfelEdges[nNextSurfelIndex].m_EdgeDirection == GetOppositeDirection( walkDirection ) );

				// Rotate directions 90 degrees
				walkDirection = GetOppositeDirection( splitDirection );
				splitDirection = walkDirection;

				TestSplit( nextSurfel, perimeterSurfelEdges, perimeterSurfelEdgeSet, splitDirection, &nDestinationSurfelIndex, &nStraightLineDistance );
				
				nPerimeterDistance = ( nDestinationSurfelIndex - i + nPerimeterEdgeCount ) % nPerimeterEdgeCount;
				nPerimeterDistance = MIN( nPerimeterDistance, nPerimeterEdgeCount - nPerimeterDistance );
				nPerimeterDistance *= m_pVoxelGrid->GetGridPrecision();
				flPerimeterOverStraight = ( float )nPerimeterDistance / ( float )nStraightLineDistance;
				if ( ( nPerimeterDistance - nStraightLineDistance ) > flMinSplitDistance && flPerimeterOverStraight > flBestRatio )
				{
					nBestStart = i;
					nBestEnd = nDestinationSurfelIndex;
					bestSplitStartSurfel = GetNeighborSurfel( nextSurfel, walkDirection, m_pVoxelGrid );
					bestSplitPlaneNormalDirection = perimeterSurfelEdges[i].m_EdgeDirection;
					nBestSplitLength = nStraightLineDistance;
					flBestRatio = flPerimeterOverStraight;
				}
			}
		}
	}

	if ( nBestStart != -1 && flBestRatio > voxel_split_ratio.GetFloat() )
	{
		Assert( bestSplitStartSurfel.IsValid() );
		IntVector3D vSplitStartPosition = m_pVoxelGrid->GetPositionFromBitIndex( bestSplitStartSurfel.m_nVoxelBitIndex );
			
		// For a given surfel (with position X), split into a new area if:
		// ( X - vSplitStartPosition ).Dot( walkDirection ) >= 0
		// and surfel is reachable via a flood fill from the starting surfel
		m_SurfelAreas.AddToTail();
		m_SurfelAreas[m_nCurrentSplitAreaIndex].Split( m_pVoxelGrid, &m_SurfelSet, m_nCurrentSplitAreaIndex, m_SurfelAreas.Count() - 1, &m_SurfelAreas[m_SurfelAreas.Count() - 1], vSplitStartPosition, bestSplitPlaneNormalDirection, nBestSplitLength, bestSplitStartSurfel );
		if ( m_StartingAreas.Find( m_nCurrentSplitAreaIndex ) != -1 )
		{
			m_StartingAreas.AddToTail( m_SurfelAreas.Count() - 1 );
		}
	}
	else
	{
		++ m_nCurrentSplitAreaIndex;
	}
}

void CVoxelAreaSampler::TestSplit( Surfel_t startingSurfel, const CUtlVector< SurfelEdge_t > &perimeterSurfelEdges, const CSurfelPerimeterEdgeSet &perimeterSurfelEdgeSet, VoxelDirection_t splitDirection, int *pDestinationSurfelIndex, int *pStraightLineDistance )
{
	Surfel_t currentSurfel1 = startingSurfel;
	VoxelDirection_t walkDirection = GetCrossProductDirection( currentSurfel1.GetDirection(), splitDirection );
	Surfel_t currentSurfel2 = GetNeighborSurfel( startingSurfel, walkDirection, m_pVoxelGrid );
	
	// We're stepping down an imaginary line which runs perpendicular to the starting surfel edge, in-between the starting surfel (surfel1) and the "next" surfel clockwise around the perimeter (surfel2):
	//
	// 
	//  _________   <--- surfels along the perimeter
	//      |    |
	//      |    |  <--- vertical arrow represents hypothetical split to test
	//      v    |
	//           |
	//  _________|
	//
	// Every step we take in the split direction, we need to test for the presence of surfel edges on both sides of the split line, since we may be ray casting to the other side of a jagged perimeter

	int nCurrentPerimeterSurfelIndex1 = perimeterSurfelEdgeSet.GetIndexForSurfelEdge( SurfelEdge_t( currentSurfel1, splitDirection ) );
	int nCurrentPerimeterSurfelIndex2 = perimeterSurfelEdgeSet.GetIndexForSurfelEdge( SurfelEdge_t( currentSurfel2, splitDirection ) );
	while ( nCurrentPerimeterSurfelIndex1 == -1 && nCurrentPerimeterSurfelIndex2 == -1 )
	{
		currentSurfel1 = GetNeighborSurfel( currentSurfel1, splitDirection, m_pVoxelGrid );
		currentSurfel2 = GetNeighborSurfel( currentSurfel2, splitDirection, m_pVoxelGrid );

		nCurrentPerimeterSurfelIndex1 = perimeterSurfelEdgeSet.GetIndexForSurfelEdge( SurfelEdge_t( currentSurfel1, splitDirection ) );
		nCurrentPerimeterSurfelIndex2 = perimeterSurfelEdgeSet.GetIndexForSurfelEdge( SurfelEdge_t( currentSurfel2, splitDirection ) );
	}

	// There are 3 terminating cases:
	//
	// _______
	//    |
	//    v
	//
	//   _
	//    |_    <--- case 1
	//
	//   ___    <--- case 2
	//     _
	//   _|     <--- case 3
	//
	if ( nCurrentPerimeterSurfelIndex2 == -1 )
	{
		// Handles case 1 above, destination surfel is the surfel which contains the vertical edge
		Assert( nCurrentPerimeterSurfelIndex1 != -1 );
		*pDestinationSurfelIndex = nCurrentPerimeterSurfelIndex1 - 1;
		IntVector3D vStraightLine = m_pVoxelGrid->GetPositionFromBitIndex( perimeterSurfelEdges[*pDestinationSurfelIndex].m_Surfel.m_nVoxelBitIndex ) - m_pVoxelGrid->GetPositionFromBitIndex( startingSurfel.m_nVoxelBitIndex );
		*pStraightLineDistance = vStraightLine.Dot( GetDirectionVector( splitDirection ) );
	}
	else
	{
		// Handles case 2 and 3 above, destination surfel is the right-most surfel (based on the above illustration)
		*pDestinationSurfelIndex = nCurrentPerimeterSurfelIndex2;
		IntVector3D vStraightLine = m_pVoxelGrid->GetPositionFromBitIndex( perimeterSurfelEdges[*pDestinationSurfelIndex].m_Surfel.m_nVoxelBitIndex ) - m_pVoxelGrid->GetPositionFromBitIndex( startingSurfel.m_nVoxelBitIndex );
		*pStraightLineDistance = vStraightLine.Dot( GetDirectionVector( splitDirection ) ) + m_pVoxelGrid->GetGridPrecision();
	}
}

void CVoxelAreaSampler::FindNeighborIteration()
{
	CSurfelArea *pSurfelArea = &m_SurfelAreas[m_nCurrentFindNeighborAreaIndex];
	int nGridSize = m_pVoxelGrid->GetGridPrecision();

	// @TODO: use different vertical distances for jump-up and fall-down
	// @TODO: use different distances for non-horizontal surfaces
	const int nMaxHorizontalDistance = voxel_neighbor_max_horizontal_distance.GetInt();
	const int nMaxVerticalDistance = voxel_neighbor_max_vertical_distance.GetInt();

	for ( int nNeighborSurfel = 0; nNeighborSurfel < pSurfelArea->GetNeighborSurfelCount(); ++ nNeighborSurfel )
	{
		SurfelEdge_t boundaryEdge = pSurfelArea->GetBoundaryEdge( nNeighborSurfel );
		VoxelDirection_t horizontalWalkDirection = boundaryEdge.m_EdgeDirection;
		VoxelDirection_t verticalWalkDirection = pSurfelArea->GetDirection();
		SurfelAreaHandle_t areaHandle = m_SurfelSet.GetSurfelAreaHandle( pSurfelArea->GetNeighborSurfel( nNeighborSurfel ) );
		if ( areaHandle != INVALID_SURFEL_AREA_HANDLE )
		{
			pSurfelArea->AddNeighborArea( areaHandle );
		}
		else
		{
			// The neighboring surfel was culled away at some prior point.
			// Do a linear walk to find a neighbor.

			SurfelAreaHandle_t neighborAreaHandle = INVALID_SURFEL_AREA_HANDLE;
			Surfel_t neighborSurfel;

			int nCurrentVoxelIndex = boundaryEdge.m_Surfel.m_nVoxelBitIndex;
			Assert( m_pVoxelGrid->TestBit( nCurrentVoxelIndex ) );
			int nAboveCurrentVoxelIndex = m_pVoxelGrid->GetNeighborBitIndex( nCurrentVoxelIndex, verticalWalkDirection );
			Assert( nAboveCurrentVoxelIndex != -1 );
			Assert( !m_pVoxelGrid->TestBit( nAboveCurrentVoxelIndex ) );
			
			int nHorizontalDistance = 0;
			int nVerticalDistance = 0;

			while ( nHorizontalDistance < nMaxHorizontalDistance )
			{
				// Attempt a step forward
				nCurrentVoxelIndex = m_pVoxelGrid->GetNeighborBitIndex( nCurrentVoxelIndex, horizontalWalkDirection );
				nHorizontalDistance += nGridSize;
				if ( nCurrentVoxelIndex == -1 )
				{
					// reached edge of the world
					goto DoneScanning;
				}

				// If solid...
				if ( m_pVoxelGrid->TestBit( nCurrentVoxelIndex ) )
				{
					// Climb up until we find non-solid space
					nAboveCurrentVoxelIndex = m_pVoxelGrid->GetNeighborBitIndex( nCurrentVoxelIndex, verticalWalkDirection );
					while ( nVerticalDistance <= nMaxVerticalDistance && nAboveCurrentVoxelIndex != INVALID_VOXEL_BIT_INDEX && m_pVoxelGrid->TestBit( nAboveCurrentVoxelIndex ) )
					{
						// Check perpendicular wall surface facing towards the nav area to see if there are any value surfel areas:
						//
						// surfel area
						//   |
						//   v      |  <-- check for walls like this  
						// _________|
						//   
						neighborSurfel = Surfel_t( nAboveCurrentVoxelIndex, GetOppositeDirection( horizontalWalkDirection ) );
						neighborAreaHandle = m_SurfelSet.GetSurfelAreaHandle( neighborSurfel );
						if ( neighborAreaHandle != INVALID_SURFEL_AREA_HANDLE )
						{
							goto DoneScanning;
						}

						nCurrentVoxelIndex = nAboveCurrentVoxelIndex;
						nAboveCurrentVoxelIndex = m_pVoxelGrid->GetNeighborBitIndex( nAboveCurrentVoxelIndex, verticalWalkDirection );
						nVerticalDistance += nGridSize;
					}

					if ( nVerticalDistance > nMaxVerticalDistance || nAboveCurrentVoxelIndex == INVALID_VOXEL_BIT_INDEX )
					{
						// barrier too high or reached edge of the world
						goto DoneScanning;
					}
					else
					{
						neighborSurfel = Surfel_t( nCurrentVoxelIndex, verticalWalkDirection );
						neighborAreaHandle = m_SurfelSet.GetSurfelAreaHandle( neighborSurfel );
						if ( neighborAreaHandle != INVALID_SURFEL_AREA_HANDLE )
						{
							goto DoneScanning;
						}
					}
				}
				else
				{
					int nBelowCurrentVoxelIndex = nCurrentVoxelIndex;
					do
					{
						nCurrentVoxelIndex = nBelowCurrentVoxelIndex;
						nBelowCurrentVoxelIndex = m_pVoxelGrid->GetNeighborBitIndex( nBelowCurrentVoxelIndex, GetOppositeDirection( verticalWalkDirection ) );
						nVerticalDistance -= nGridSize;

						// Check perpendicular wall surface facing away from the nav area to see if there are any valid surfel areas
						//
						// _________   <-- surfel area (top surface)
						//          |
						//          |  <-- check for cliff walls like this
						int nPreviousVoxelIndex = m_pVoxelGrid->GetNeighborBitIndex( nCurrentVoxelIndex, GetOppositeDirection( horizontalWalkDirection ) );
						Assert( nPreviousVoxelIndex != -1 );
						neighborSurfel = Surfel_t( nPreviousVoxelIndex, horizontalWalkDirection );
						neighborAreaHandle = m_SurfelSet.GetSurfelAreaHandle( neighborSurfel );
						if ( neighborAreaHandle != INVALID_SURFEL_AREA_HANDLE )
						{
							goto DoneScanning;
						}
					}
					while ( nVerticalDistance >= -nMaxVerticalDistance && nBelowCurrentVoxelIndex != INVALID_VOXEL_BIT_INDEX && !m_pVoxelGrid->TestBit( nBelowCurrentVoxelIndex ) );

					if ( nVerticalDistance < -nMaxVerticalDistance || nBelowCurrentVoxelIndex == INVALID_VOXEL_BIT_INDEX )
					{
						// drop too low or reached edge of the world
						goto DoneScanning;
					}
					else
					{
						neighborSurfel = Surfel_t( nBelowCurrentVoxelIndex, verticalWalkDirection );
						neighborAreaHandle = m_SurfelSet.GetSurfelAreaHandle( neighborSurfel );
						if ( neighborAreaHandle != INVALID_SURFEL_AREA_HANDLE )
						{
							goto DoneScanning;
						}
						else
						{
							// nVerticalDistance is the distance to the "top" of nBelowCurrentVoxelIndex, so we need to add nGridSize to get the height of nCurrentVoxelIndex for subsequent iterations
							nVerticalDistance += nGridSize;

						}
					}
				}
			}

DoneScanning:
			if ( neighborAreaHandle != INVALID_SURFEL_AREA_HANDLE )
			{
				pSurfelArea->AddNeighborArea( neighborAreaHandle );
			}
		}
	}
}

void CVoxelAreaSampler::CullUnreachableAreas()
{
	if ( m_SurfelAreas.Count() == 0 )
		return;

	CVarBitVec isAreaReachable( m_SurfelAreas.Count() );
	CUtlVector< int > floodFillStack;

	for ( int i = 0; i < m_StartingAreas.Count(); ++ i )
	{
		isAreaReachable.Set( m_StartingAreas[i] );
		floodFillStack.AddToTail( m_StartingAreas[i] );
	}

	while ( floodFillStack.Count() > 0 )
	{
		int nArea = floodFillStack[floodFillStack.Count() - 1];
		floodFillStack.RemoveMultipleFromTail( 1 );

		const CSurfelArea *pSurfelArea = &m_SurfelAreas[nArea];
		for ( int i = 0; i < pSurfelArea->GetNeighborAreaCount(); ++ i )
		{
			int nNeighborArea = pSurfelArea->GetNeighborArea( i );
			if ( !isAreaReachable.IsBitSet( nNeighborArea ) )
			{
				isAreaReachable.Set( nNeighborArea );
				floodFillStack.AddToTail( nNeighborArea );
			}
		}
	}

	for ( int i = 0; i < m_SurfelAreas.Count(); ++ i )
	{
		if ( !isAreaReachable.IsBitSet( i ) )
		{
			m_SurfelAreas[i].Clear( &m_SurfelSet );
		}
	}

	RemoveEmptyAreas();
}

void CVoxelAreaSampler::WalkSingleBoundary( SurfelAreaHandle_t areaHandle, SurfelEdge_t startingSurfelEdge, VoxelDirection_t primaryDirection, VoxelDirection_t secondaryDirection, CUtlVector< SurfelEdge_t > *pBoundarySurfelEdges ) const
{
	const VoxelDirection_t windingDirections[] = { primaryDirection, secondaryDirection, GetOppositeDirection( primaryDirection ), GetOppositeDirection( secondaryDirection ) };

	// Find the starting direction in our ordered list of directions
	int nDirectionIndex;
	for ( nDirectionIndex = 0; nDirectionIndex < 4; ++ nDirectionIndex )
	{
		if ( windingDirections[nDirectionIndex] == startingSurfelEdge.m_EdgeDirection )
		{
			break;
		}
	}
	Assert( nDirectionIndex != 4 );

	// Our initial walk direction should be orthogonal ("inward") to the starting surfel edge direction (otherwise we're clearly going to walk out of the area)
	nDirectionIndex = ( nDirectionIndex + 1 ) % 4;

	Surfel_t currentSurfel = startingSurfelEdge.m_Surfel;
	Surfel_t nextSurfel;

	pBoundarySurfelEdges->AddToTail( startingSurfelEdge );
	
	do
	{
		VoxelDirection_t nextStepDirection = windingDirections[nDirectionIndex];

		nextSurfel = GetNeighborSurfelInArea( currentSurfel, areaHandle, nextStepDirection );
		if ( !nextSurfel.IsValid() )
		{
			SurfelEdge_t surfelEdge( currentSurfel, nextStepDirection );
			pBoundarySurfelEdges->AddToTail( surfelEdge );
			
			// Turn "inward"
			nDirectionIndex = ( nDirectionIndex + 1 ) % 4;
		}
		else
		{
			currentSurfel = nextSurfel;

			// Turn "outward" to stay at the perimeter when walking
			nDirectionIndex = ( nDirectionIndex + 3 ) % 4;
		}
	}
	while( !( currentSurfel.AsInteger() == startingSurfelEdge.m_Surfel.AsInteger() && windingDirections[nDirectionIndex] == startingSurfelEdge.m_EdgeDirection ) );
}

void CVoxelAreaSampler::ValidateSurfelSet() const
{
	int nTotalSurfels = 0;
	for ( int nArea = 0; nArea < m_SurfelAreas.Count(); ++ nArea )
	{
		int nSurfelCount = m_SurfelAreas[nArea].GetSurfelCount();
		nTotalSurfels += nSurfelCount;
		for ( int nSurfel = 0; nSurfel < nSurfelCount; ++ nSurfel )
		{
			Surfel_t surfel = m_SurfelAreas[nArea].GetSurfel( nSurfel );
			Assert( m_SurfelSet.Contains( surfel ) && m_SurfelSet.GetSurfelAreaHandle( surfel ) == nArea );
		}
	}

	Assert( m_SurfelSet.Count() == nTotalSurfels );
}

void CVoxelAreaSampler::RemoveEmptyAreas()
{
	CUtlVector< int > remapAreas;
	remapAreas.EnsureCapacity( m_SurfelAreas.Count() );
	int nNonEmptyAreaCount = 0;
	
	// Remove areas with 0 surfels and build a remapping table of old indices to new indices
	for ( int nArea = 0; nArea < m_SurfelAreas.Count(); ++ nArea )
	{
		if ( m_SurfelAreas[nArea].GetSurfelCount() > 0 )
		{
			remapAreas.AddToTail( nNonEmptyAreaCount ++ );
		}
		else
		{
			remapAreas.AddToTail( -1 );
			m_SurfelAreas.Remove( nArea );
			-- nArea;
		}
	}

	// Fix up the area index mapped to each surfel and fix up neighbor information for each area
	for ( int nArea = 0; nArea < m_SurfelAreas.Count(); ++ nArea )
	{
		for ( int nSurfel = 0; nSurfel < m_SurfelAreas[nArea].GetSurfelCount(); ++ nSurfel )
		{
			m_SurfelSet.ChangeSurfelArea( m_SurfelAreas[nArea].GetSurfel( nSurfel ), nArea );
		}
		m_SurfelAreas[nArea].RemapNeighborAreas( remapAreas );
	}

	// Fix up the indices of the starting areas and remove non-existent ones
	for ( int nArea = 0; nArea < m_StartingAreas.Count(); ++ nArea )
	{
		m_StartingAreas[nArea] = remapAreas[m_StartingAreas[nArea]];
		if ( m_StartingAreas[nArea] == -1 )
		{
			m_StartingAreas.FastRemove( nArea );
			-- nArea;
		}
	}
}