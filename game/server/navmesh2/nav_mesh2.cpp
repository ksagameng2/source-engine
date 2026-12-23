//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Runtime structures and functions for navigation meshes.
//
//===============================================================================

#include "cbase.h"

#include "voxel_area_sampler.h"
#include "mathlib/polygon.h"
#include "nav_mesh2.h"

CNavMesh2::CNavMesh2() :
m_vMin( FLT_MAX, FLT_MAX, FLT_MAX ),
m_vMax( -FLT_MAX, -FLT_MAX, -FLT_MAX ),
m_nGridLowerCornerX( 0 ),
m_nGridLowerCornerY( 0 ),
m_nGridCellCountX( 0 ),
m_nGridCellCountY( 0 )
{
}

Vector CNavMesh2::SnapPointToArea( NavAreaHandle_t areaHandle, const Vector &vPosition ) const
{
	Vector vPlanePosition = GetAreaCentroid( areaHandle );
	Vector vPlaneNormal = GetAreaNormal( areaHandle );
	return vPosition - ( vPosition - vPlanePosition ).Dot( vPlaneNormal ) * vPlaneNormal;
}

const NavAreaPortal_t *CNavMesh2::GetPortalBetweenAreas( NavAreaHandle_t fromAreaHandle, NavAreaHandle_t toAreaHandle ) const
{
	int nCurrentAreaNeighbors = GetAreaNeighborCount( fromAreaHandle );
	for ( int nNeighborIndex = 0; nNeighborIndex < nCurrentAreaNeighbors; ++ nNeighborIndex )
	{
		if ( GetAreaNeighborHandle( fromAreaHandle, nNeighborIndex ) == toAreaHandle )
		{
			return GetAreaNeighborPortal( fromAreaHandle, nNeighborIndex );
		}
	}
	return NULL;
}

NavAreaHandle_t CNavMesh2::GetAreaFromPosition( const Vector &vPosition ) const
{
	if ( !IsPointInBounds( vPosition, m_vMin, m_vMax ) )
	{
		return INVALID_NAV_AREA_HANDLE;
	}

	const UniformGridCell_t *pCell = GetGridCell( vPosition );

	for ( int i = 0; i < pCell->m_NavAreaIndices.Count(); ++ i )
	{
		const NavAreaDefinition_t *pArea = &m_NavAreas[pCell->m_NavAreaIndices[i]];
		float flHeight;
		if ( IsPointInPolygonPrism( m_NavAreaVertices.Base() + pArea->m_nFirstVertex, pArea->m_nVertexCount, vPosition, 0.0f, &flHeight ) )
		{
			if ( flHeight > 0.0f )
			{
				// We are above the given nav area
				return ( NavAreaHandle_t )pCell->m_NavAreaIndices[i];
			}
		}
	}

	return INVALID_NAV_AREA_HANDLE;
}

void CNavMesh2::GetNavAreaPolygon( NavAreaHandle_t navAreaHandle, CUtlVector< Vector > *pPoints ) const
{
	pPoints->SetCount( m_NavAreas[navAreaHandle].m_nVertexCount );
	for ( int i = 0; i < m_NavAreas[navAreaHandle].m_nVertexCount; ++ i )
	{
		pPoints->Element( i ) = m_NavAreaVertices[m_NavAreas[navAreaHandle].m_nFirstVertex + i];
	}
}

void CNavMesh2::BuildFromVoxelAreaSampler( const CVoxelAreaSampler *pVoxelAreaSampler )
{
	CreateNavAreasFromSurfelAreas( pVoxelAreaSampler );
	PrecomputeNavAreaInfo();
	BuildUniformGrid();
	ComputePortals();
}

void CNavMesh2::CreateNavAreasFromSurfelAreas( const CVoxelAreaSampler *pVoxelAreaSampler )
{
	// @TODO: add support for area subdivision
	// Remap surfel area indices to nav area indices
	// Usually 1:1, except where surfel areas are convex decomposed into multiple areas
	// CUtlVector< int > remapArray;

	CUtlVector< Vector > polygonPoints;
	for ( int nSurfelArea = 0; nSurfelArea < pVoxelAreaSampler->GetAreaCount(); ++ nSurfelArea )
	{
		const CSurfelArea *pSurfelArea = pVoxelAreaSampler->GetArea( nSurfelArea );
		
		m_NavAreas.AddToTail();
		NavAreaDefinition_t *pNewArea = &m_NavAreas[m_NavAreas.Count() - 1];

		pNewArea->m_nFirstNeighbor = m_NavAreaNeighborIndices.Count();
		pNewArea->m_nNeighborCount = pSurfelArea->GetNeighborAreaCount();
		
		m_NavAreaNeighborIndices.AddMultipleToTail( pNewArea->m_nNeighborCount );
		for ( int nNeighborIndex = 0; nNeighborIndex < pNewArea->m_nNeighborCount; ++ nNeighborIndex )
		{
			m_NavAreaNeighborIndices[pNewArea->m_nFirstNeighbor + nNeighborIndex] = pSurfelArea->GetNeighborArea( nNeighborIndex );
		}

		polygonPoints.RemoveAll();
		bool bConvex = pVoxelAreaSampler->GetAreaPolygon( nSurfelArea, &polygonPoints );

		// @TODO: add support for subdivision
		Assert( bConvex ); bConvex;
		Assert( polygonPoints.Count() >= 3 );

		pNewArea->m_nFirstVertex = m_NavAreaVertices.Count();
		pNewArea->m_nVertexCount = polygonPoints.Count();

		m_NavAreaVertices.AddMultipleToTail( pNewArea->m_nVertexCount );
		for ( int nVertexIndex = 0; nVertexIndex < pNewArea->m_nVertexCount; ++ nVertexIndex )
		{
			m_NavAreaVertices[pNewArea->m_nFirstVertex + nVertexIndex] = polygonPoints[nVertexIndex];
			AddPointToBounds( polygonPoints[nVertexIndex], m_vMin, m_vMax );
		}
	}

	// @TODO: compute appropriate Z bounds
	m_vMin.z = -FLT_MAX;
	m_vMax.z = FLT_MAX;
}

void CNavMesh2::PrecomputeNavAreaInfo()
{
	m_NavAreaPrecomputedInfo.SetCount( m_NavAreas.Count() );
	for ( int nAreaIndex = 0; nAreaIndex < m_NavAreas.Count(); ++ nAreaIndex )
	{
		const NavAreaDefinition_t *pArea = &m_NavAreas[nAreaIndex];
		Vector *pAreaPoints = &m_NavAreaVertices[pArea->m_nFirstVertex];

		Assert( pArea->m_nVertexCount >= 3 );
		
		Vector vNormal;
		vNormal = ( pAreaPoints[0] - pAreaPoints[1] ).Cross( pAreaPoints[2] - pAreaPoints[1] );
		vNormal.NormalizeInPlace();
		m_NavAreaPrecomputedInfo[nAreaIndex].m_vNormal = vNormal; 

		Vector vCentroid( 0, 0, 0 );
		for ( int nVertexIndex = 0; nVertexIndex < pArea->m_nVertexCount; ++ nVertexIndex )
		{
			vCentroid += pAreaPoints[nVertexIndex];
		}
		m_NavAreaPrecomputedInfo[nAreaIndex].m_vCentroid = vCentroid / ( float )pArea->m_nVertexCount;
	}
}

void CNavMesh2::BuildUniformGrid()
{
	m_nGridLowerCornerX = ( int )m_vMin.x;
	m_nGridLowerCornerY = ( int )m_vMin.y;
	m_nGridCellCountX = ( ( int )m_vMax.x - m_nGridLowerCornerX + GRID_CELL_LENGTH - 1) / GRID_CELL_LENGTH;
	m_nGridCellCountY = ( ( int )m_vMax.y - m_nGridLowerCornerY + GRID_CELL_LENGTH - 1) / GRID_CELL_LENGTH;
	m_UniformGrid.SetCount( m_nGridCellCountX * m_nGridCellCountY );

	Vector vMin, vMax;
	for ( int nAreaIndex = 0; nAreaIndex < m_NavAreas.Count(); ++ nAreaIndex )
	{
		NavAreaDefinition_t *pAreaDefinition = &m_NavAreas[nAreaIndex];
		ClearBounds( vMin, vMax );

		for ( int nVertexIndex = 0; nVertexIndex < pAreaDefinition->m_nVertexCount; ++ nVertexIndex )
		{
			AddPointToBounds( m_NavAreaVertices[pAreaDefinition->m_nFirstVertex + nVertexIndex], vMin, vMax );
		}

		int nMinX = GetUniformGridX( vMin );
		int nMinY = GetUniformGridY( vMin );
		int nMaxX = GetUniformGridX( vMax );
		int nMaxY = GetUniformGridY( vMax );

		for ( int x = nMinX; x <= nMaxX; ++ x )
		{
			for ( int y = nMinY; y <= nMaxY; ++ y )
			{
				UniformGridCell_t *pCell = GetGridCell( x, y );
				pCell->m_NavAreaIndices.AddToTail( nAreaIndex );
			}
		}
	}
}

void CNavMesh2::ComputePortals()
{
	m_NavAreaPortals.EnsureCapacity( m_NavAreaNeighborIndices.Count() );

	// For each area, find the edges that act as the best portals to the neighboring areas
	for ( int nNavArea1Index = 0; nNavArea1Index < m_NavAreas.Count(); ++ nNavArea1Index )
	{
		const NavAreaDefinition_t *pArea1 = &m_NavAreas[nNavArea1Index];
		Vector vNormal1 = GetAreaNormal( nNavArea1Index );
		for ( int nNeighbor1Index = 0; nNeighbor1Index < pArea1->m_nNeighborCount; ++ nNeighbor1Index )
		{
			int nNavArea2Index = m_NavAreaNeighborIndices[pArea1->m_nFirstNeighbor + nNeighbor1Index];
			const NavAreaDefinition_t *pArea2 = &m_NavAreas[nNavArea2Index];
			
			Assert( m_NavAreaPortals.Count() == pArea1->m_nFirstNeighbor + nNeighbor1Index );
			m_NavAreaPortals.AddToTail();
			NavAreaPortal_t *pPortal = &m_NavAreaPortals[m_NavAreaPortals.Count() - 1];
			ComputePortalBetweenAreas( *pArea1, *pArea2, vNormal1, &pPortal->v1, &pPortal->v2 );
		}
	}

	// Clip portals against each other
	for ( int nNavArea1Index = 0; nNavArea1Index < m_NavAreas.Count(); ++ nNavArea1Index )
	{
		const NavAreaDefinition_t *pArea1 = &m_NavAreas[nNavArea1Index];
		for ( int nNeighbor1Index = 0; nNeighbor1Index < pArea1->m_nNeighborCount; ++ nNeighbor1Index )
		{
			int nNavArea2Index = m_NavAreaNeighborIndices[pArea1->m_nFirstNeighbor + nNeighbor1Index];
			int nPortalIndex1 = pArea1->m_nFirstNeighbor + nNeighbor1Index;
			const NavAreaDefinition_t *pArea2 = &m_NavAreas[nNavArea2Index];

			// Find the corresponding portal on area 2
			int nPortalIndex2 = -1;
			for ( int nNeighbor2Index = 0; nNeighbor2Index < pArea2->m_nNeighborCount; ++ nNeighbor2Index )
			{
				if ( m_NavAreaNeighborIndices[pArea2->m_nFirstNeighbor + nNeighbor2Index] == nNavArea1Index )
				{
					nPortalIndex2 = pArea2->m_nFirstNeighbor + nNeighbor2Index;
				}
			}

			if ( nPortalIndex2 != -1 )
			{
				ClipPortalAgainstPortal( nPortalIndex1, nPortalIndex2 );
			}
		}
	}

	// Remove portals which were clipped away entirely
	for ( int nNavArea1Index = 0; nNavArea1Index < m_NavAreas.Count(); ++ nNavArea1Index )
	{
		const NavAreaDefinition_t *pArea1 = &m_NavAreas[nNavArea1Index];
		for ( int nNeighbor1Index = 0; nNeighbor1Index < pArea1->m_nNeighborCount; ++ nNeighbor1Index )
		{
			int nPortalIndex1 = pArea1->m_nFirstNeighbor + nNeighbor1Index;
			NavAreaPortal_t *pPortal1 = &m_NavAreaPortals[nPortalIndex1];
			if ( pPortal1->v1 == vec3_invalid )
			{
				RemoveNeighbor( nNavArea1Index, nNeighbor1Index );
				-- nNeighbor1Index;
			}
		}
	}
}

void CNavMesh2::ComputePortalBetweenAreas( const NavAreaDefinition_t &area1, const NavAreaDefinition_t &area2, const Vector &vNormal1, Vector *pPoint1, Vector *pPoint2 )
{
	Vector *pArea1Points = &m_NavAreaVertices[area1.m_nFirstVertex];
	Vector *pArea2Points = &m_NavAreaVertices[area2.m_nFirstVertex];

	// The minimum of the set of maximum penetrations given all vertices on area 2 and a single edge from area 1
	float flMinMaxPenetration = FLT_MAX;
	for ( int nEdge1 = 0; nEdge1 < area1.m_nVertexCount; ++ nEdge1 )
	{
		// Iterate through edges in area1 and find a reasonable separating plane 
		Vector vEdge1Point1 = pArea1Points[nEdge1];
		Vector vEdge1Point2 = pArea1Points[( nEdge1 + 1 ) % area1.m_nVertexCount];
		Vector vEdge1Dir = vEdge1Point2 - vEdge1Point1;
		Vector vInward1 = vEdge1Dir.Cross( vNormal1 );
		vInward1.NormalizeInPlace();

		// The maximum penetration of all vertices in area 2 into an edge from area 1
		float flMaxPenetration = -FLT_MAX;
		for ( int nVertex2 = 0; nVertex2 < area2.m_nVertexCount; ++ nVertex2 )
		{
			float flExtrusion = ( pArea2Points[nVertex2] - vEdge1Point1 ).Dot( vInward1 );
			if ( flExtrusion > flMaxPenetration )
			{
				flMaxPenetration = flExtrusion;
			}
		}

		if ( flMaxPenetration < flMinMaxPenetration )
		{
			flMinMaxPenetration = flMaxPenetration;
			*pPoint1 = vEdge1Point1;
			*pPoint2 = vEdge1Point2;
		}
	}
}

void CNavMesh2::ClipPortalAgainstPortal( int nPortal1Index, int nPortal2Index )
{
	NavAreaPortal_t *pPortal1 = &m_NavAreaPortals[nPortal1Index];
	const NavAreaPortal_t *pPortal2 = &m_NavAreaPortals[nPortal2Index];

	Vector vPortal2Normal1 = pPortal2->v2 - pPortal2->v1;
	vPortal2Normal1.NormalizeInPlace();
	Vector vPortal2Normal2 = -vPortal2Normal1;

	ClipLineSegmentToPlane( vPortal2Normal1, pPortal2->v1, &pPortal1->v1, &pPortal1->v2 );
	ClipLineSegmentToPlane( vPortal2Normal2, pPortal2->v2, &pPortal1->v1, &pPortal1->v2 );
}

void CNavMesh2::RemoveNeighbor( int nAreaIndex, int nNeighborIndex )
{
	NavAreaDefinition_t *pAreaDefinition = &m_NavAreas[nAreaIndex];
	Assert( nNeighborIndex < pAreaDefinition->m_nNeighborCount );
	
	// Swap the last neighbor into its place
	if ( nNeighborIndex < pAreaDefinition->m_nNeighborCount - 1 )
	{
		V_swap( m_NavAreaNeighborIndices[pAreaDefinition->m_nFirstNeighbor + nNeighborIndex], m_NavAreaNeighborIndices[pAreaDefinition->m_nFirstNeighbor + pAreaDefinition->m_nNeighborCount - 1] );
		V_swap( m_NavAreaPortals[pAreaDefinition->m_nFirstNeighbor + nNeighborIndex], m_NavAreaPortals[pAreaDefinition->m_nFirstNeighbor + pAreaDefinition->m_nNeighborCount - 1] );
	}

	-- pAreaDefinition->m_nNeighborCount;
}

int CNavMesh2::GetUniformGridX( const Vector &vPosition ) const
{
	int nX = ( int )( vPosition.x - m_vMin.x ) / GRID_CELL_LENGTH;
	if ( nX < 0 ) 
		nX = 0;
	if ( nX >= m_nGridCellCountX ) 
		nX = m_nGridCellCountX - 1;

	return nX;
}

int CNavMesh2::GetUniformGridY( const Vector &vPosition ) const
{
	int nY = ( int )( vPosition.y - m_vMin.y ) / GRID_CELL_LENGTH;
	if ( nY < 0 ) 
		nY = 0;
	if ( nY >= m_nGridCellCountY ) 
		nY = m_nGridCellCountY - 1;

	return nY;
}

const CNavMesh2::UniformGridCell_t *CNavMesh2::GetGridCell( const Vector &vPosition ) const
{
	int nX = GetUniformGridX( vPosition );
	int nY = GetUniformGridY( vPosition );

	return GetGridCell( nX, nY );
}
// 
// void ComputeShortestPath( const CNavMesh2 *pNavMesh, const CUtlVector< NavAreaHandle_t > &pathSteps, const Vector &vStartPosition, const Vector &vEndPosition, CUtlVector< Vector > *pPathPoints )
// {
// 	Assert( pathSteps.Count() >= 1 );
// 	Assert( pNavMesh->GetAreaFromPosition( vStartPosition ) == pathSteps[0] );
// 	Assert( pNavMesh->GetAreaFromPosition( vEndPosition ) == pathSteps[pathSteps.Count() - 1] );
// 
// 	if ( pathSteps.Count() == 1 )
// 	{
// 		pPathPoints->AddToTail( vEndPosition );
// 		return;
// 	}
// 	
// 	int nCurrentStep = 0;
// 	Vector vCurrentPos = vStartPosition;
// 	const NavAreaPortal_t *pPortal = pNavMesh->GetPortalBetweenAreas( pathSteps[nCurrentStep], pathSteps[nCurrentStep + 1] );
// 
// 	// Portals are always clockwise around a given area
// 	Vector vCurrentLeft = pPortal->v1 - vCurrentPos;
// 	Vector vCurrentRight = pPortal->v2 - vCurrentPos;
// 	Vector vNormal = pNavMesh->GetAreaNormal( pathSteps[nCurrentStep] );
// 	
// 	const NavAreaPortal_t *pLastPortal = pPortal;
// 
// 	++ nCurrentStep;
// 	while ( nCurrentStep + 1 < pathSteps.Count() )
// 	{
// 		NavAreaHandle_t currentAreaHandle = pathSteps[nCurrentStep];
// 		NavAreaHandle_t nextAreaHandle = pathSteps[nCurrentStep + 1];
// 		pPortal = pNavMesh->GetPortalBetweenAreas( currentAreaHandle, nextAreaHandle );
// 		
// 		Vector vNewLeft = pPortal->v1 - vCurrentPos;
// 		Vector vNewRight = pPortal->v2 - vCurrentPos;
// 		if ( vNewLeft.Cross( vCurrentRight ).Dot( vNormal ) > 0 )
// 		{
// 			vCurrentPos = pLastPortal->v2;
// 			pPathPoints->AddToTail( vCurrentPos );
// 			vCurrentLeft = pPortal->v1 - vCurrentPos;
// 			vCurrentRight = pPortal->v2 - vCurrentPos;
// 		}
// 		else if ( vNewRight.Cross( vCurrentLeft ).Dot( vNormal ) < 0 )
// 		{
// 			vCurrentPos = pLastPortal->v1;
// 			pPathPoints->AddToTail( vCurrentPos );
// 			vCurrentLeft = pPortal->v1 - vCurrentPos;
// 			vCurrentRight = pPortal->v2 - vCurrentPos;
// 		}
// 		else
// 		{
// 			if ( vNewLeft.Cross( vCurrentLeft ).Dot( vNormal ) > 0 )
// 			{
// 				vCurrentLeft = vNewLeft;
// 			}
// 
// 			if ( vNewRight.Cross( vCurrentRight ).Dot( vNormal ) < 0 )
// 			{
// 				vCurrentRight = vNewRight;
// 			}
// 		}
// 
// 		pLastPortal = pPortal;
// 		++ nCurrentStep;
// 	}
// 
// 	Vector vFinalStep = vEndPosition - vCurrentPos;
// 	if ( vFinalStep.Cross( vCurrentRight ).Dot( vNormal ) > 0 )
// 	{
// 		vCurrentPos = pLastPortal->v2;
// 		pPathPoints->AddToTail( vCurrentPos );
// 	}
// 	else if ( vFinalStep.Cross( vCurrentLeft ).Dot( vNormal ) < 0 )
// 	{
// 		vCurrentPos = pLastPortal->v1;
// 		pPathPoints->AddToTail( vCurrentPos );
// 	}
// 
// 	pPathPoints->AddToTail( vEndPosition );
// }

// Given N navAreas, there are N-1 PathStep_t structs used to store information about the waypoints
struct PathStep_t
{
	// Given the PathStep_t corresponding to the step from area i to area ( i + 1 )...

	Vector m_vLeft, m_vRight; // vector from last good position to the left and right portal point on navAreas[i+1]
	Vector m_vNormal; // normal of navAreas[i]
	const NavAreaPortal_t *m_pPortal; // portal between area i and area i+1, from nav area i+1 (not the portal on nav area i)
};

static void FillInPathPoints( CUtlVector< PathStep_t > *pPathSteps, int nLastGoodPoint, int nNewGoodPoint, Vector vLastGoodPoint, Vector vNewGoodPoint, CUtlVector< Vector > *pPoints )
{
	static const float LINE_INTERSECT_EPSILON = 1e-3f;

	pPoints->Element( nNewGoodPoint ) = vNewGoodPoint;
	for ( int nPoint = nLastGoodPoint + 1; nPoint < nNewGoodPoint; ++ nPoint )
	{
		Vector vPortalA = pPathSteps->Element( nPoint ).m_pPortal->v1;
		Vector vPortalB = pPathSteps->Element( nPoint ).m_pPortal->v2;
		Vector vAreaNormal = pPathSteps->Element( nPoint ).m_vNormal;
		Vector vPathA = vLastGoodPoint - ( vLastGoodPoint - vPortalA ).Dot( vAreaNormal ) * vAreaNormal;
		Vector vPathB = vNewGoodPoint - ( vNewGoodPoint - vPortalA ).Dot( vAreaNormal ) * vAreaNormal;

		float t1, t2;

		CalcLineToLineIntersectionSegment( vPathA, vPathB, vPortalA, vPortalB, NULL, &pPoints->Element( nPoint ), &t1, &t2 );
		t2 = MIN( 1.0f, t2 );
		t2 = MAX( 0.0f, t2 );
		pPoints->Element( nPoint ) = t2 * ( vPortalB - vPortalA ) + vPortalA;
	}

	// Compute the left/right vectors to the next portal.
	// But don't do this on the end point, because there are no more portals to traverse.
	if ( nNewGoodPoint + 1 < pPoints->Count() )
	{
		const NavAreaPortal_t *pPortal = pPathSteps->Element( nNewGoodPoint + 1 ).m_pPortal;
		pPathSteps->Element( nNewGoodPoint + 1 ).m_vLeft = pPortal->v2 - vNewGoodPoint;
		pPathSteps->Element( nNewGoodPoint + 1 ).m_vRight = pPortal->v1 - vNewGoodPoint;
	}
}

void ComputeShortestPath( const CNavMesh2 *pNavMesh, const CUtlVector< NavAreaHandle_t > &navAreas, const Vector &vStartPosition, const Vector &vEndPosition, CUtlVector< Vector > *pPathPoints )
{
	Assert( navAreas.Count() >= 1 );
	Assert( pNavMesh->GetAreaFromPosition( vStartPosition ) == navAreas[0] );
	Assert( pNavMesh->GetAreaFromPosition( vEndPosition ) == navAreas[navAreas.Count() - 1] );

	Vector vAdjustedEnd = pNavMesh->SnapPointToArea( navAreas[navAreas.Count() - 1], vEndPosition );
	if ( navAreas.Count() <= 1 )
	{
		pPathPoints->AddToTail( vAdjustedEnd );
		return;
	}

	NavAreaPortal_t endPortal;
	endPortal.v1 = endPortal.v2 = vAdjustedEnd;
	CUtlVector< PathStep_t > pathSteps;
	pathSteps.SetCount( navAreas.Count() );

	int nCurrentArea;
	for ( nCurrentArea = 0; nCurrentArea < navAreas.Count(); ++ nCurrentArea )
	{
		if ( nCurrentArea == navAreas.Count() - 1 )
		{
			// A dummy portal to the end point which simplifies the algorithm
			pathSteps[nCurrentArea].m_pPortal = &endPortal;
		}
		else
		{
			pathSteps[nCurrentArea].m_pPortal = pNavMesh->GetPortalBetweenAreas( navAreas[nCurrentArea + 1], navAreas[nCurrentArea] );
			Assert( pathSteps[nCurrentArea].m_pPortal != NULL );
		}
		pathSteps[nCurrentArea].m_vNormal = pNavMesh->GetAreaNormal( navAreas[nCurrentArea] );
	}

	pPathPoints->SetCount( navAreas.Count() );
	
	// Project the start position on to the floor
	Vector vLastGoodPosition = pNavMesh->SnapPointToArea( navAreas[0], vStartPosition );
	// Index into pPathPoints to grab of the last valid position
	int nLastGoodPoint = -1;
	// Index into pathSteps to grab the last good left and right vectors from
	int nCurrentLeft = 0, nCurrentRight = 0;
	nCurrentArea = 0;
	while ( nCurrentArea < navAreas.Count() )
	{
		// Find the portal in the next area which faces back to our current are
		const NavAreaPortal_t *pPortal = pathSteps[nCurrentArea].m_pPortal;
		const Vector &vRightNormal = pathSteps[nCurrentRight].m_vNormal;
		const Vector &vLeftNormal = pathSteps[nCurrentLeft].m_vNormal;
		
		pathSteps[nCurrentArea].m_vLeft = pPortal->v2 - vLastGoodPosition;
		pathSteps[nCurrentArea].m_vRight = pPortal->v1 - vLastGoodPosition;

		const Vector &vCurrentLeft = pathSteps[nCurrentLeft].m_vLeft;
		const Vector &vCurrentRight = pathSteps[nCurrentRight].m_vRight;
		if ( pathSteps[nCurrentArea].m_vLeft.Cross( vCurrentRight ).Dot( vRightNormal ) > 0 )
		{
			// Sharp right turn
			FillInPathPoints( &pathSteps, nLastGoodPoint, nCurrentRight, vLastGoodPosition, vLastGoodPosition + vCurrentRight, pPathPoints );
			nLastGoodPoint = nCurrentRight;
			vLastGoodPosition = pPathPoints->Element( nLastGoodPoint );
			nCurrentArea = nCurrentRight + 2;
			nCurrentLeft = nCurrentArea - 1;
			nCurrentRight = nCurrentArea - 1;
		}
		else if ( pathSteps[nCurrentArea].m_vRight.Cross( vCurrentLeft ).Dot( vLeftNormal ) < 0 )
		{
			// Sharp left turn
			FillInPathPoints( &pathSteps, nLastGoodPoint, nCurrentLeft, vLastGoodPosition, vLastGoodPosition + vCurrentLeft, pPathPoints );
			nLastGoodPoint = nCurrentLeft;
			vLastGoodPosition = pPathPoints->Element( nLastGoodPoint );
			nCurrentArea = nCurrentLeft + 2;
			nCurrentLeft = nCurrentArea - 1;
			nCurrentRight = nCurrentArea - 1;
		}
		else
		{
			if ( pathSteps[nCurrentArea].m_vLeft.Cross( vCurrentLeft ).Dot( vLeftNormal ) > 0 )
			{
				nCurrentLeft = nCurrentArea;
			}

			if ( pathSteps[nCurrentArea].m_vRight.Cross( vCurrentRight ).Dot( vRightNormal ) < 0 )
			{
				nCurrentRight = nCurrentArea;
			}

			++ nCurrentArea;
		}
	}

	FillInPathPoints( &pathSteps, nLastGoodPoint, pPathPoints->Count() - 1, vLastGoodPosition, vAdjustedEnd, pPathPoints );
}