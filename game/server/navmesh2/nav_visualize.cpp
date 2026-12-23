//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Functionality for visualizing navigation data.
//
//===============================================================================

#include "cbase.h"

#include "nav_visualize.h"
#include "voxelizer.h"
#include "voxel_grid.h"
#include "voxel_area_sampler.h"
#include "nav_mesh2.h"
#include "mathlib/polygon.h"

// Toggle values to invoke debug rendering
ConVar voxel_render_tree( "voxel_render_tree", "0", FCVAR_CHEAT, "Renders the voxel tree for a short duration." );
ConVar voxel_render_grid( "voxel_render_grid", "0", FCVAR_CHEAT, "Renders the voxel grid for a short duration." );
ConVar voxel_render_set( "voxel_render_set", "0", FCVAR_CHEAT, "Renders the voxel set for a short duration." );
ConVar voxel_render_area( "voxel_render_area", "-1", FCVAR_CHEAT, "Renders info about a given voxel area for a short duration." );
ConVar voxel_render_perimeters( "voxel_render_perimeters", "-1", FCVAR_CHEAT, "Renders the simplified polygon perimeter of an area for a short duration." );
ConVar nav_render_area_portals( "nav_render_area_portals", "-1", FCVAR_CHEAT, "Renders nav area portals for a short duration." );
ConVar nav_render_test_path( "nav_render_test_path", "-1", FCVAR_CHEAT, "Renders a test nav path." );

// Settings to control debug rendering of surfel areas & perimeters
ConVar voxel_render_time( "voxel_render_time", "1.0", FCVAR_CHEAT, "Duration (in server time) to keep voxel debug rendering active." );
ConVar voxel_render_depth_test( "voxel_render_depth_test", "1", FCVAR_CHEAT, "Use z-buffer tests when rendering voxel data." );
ConVar voxel_render_area_connections( "voxel_render_area_connections", "1", FCVAR_CHEAT, "Render lines between the centroids of adjacent areas." );
ConVar voxel_render_area_indices( "voxel_render_area_indices", "1", FCVAR_CHEAT, "Display the index for each surfel area." );
ConVar voxel_render_alpha( "voxel_render_alpha", "150", FCVAR_CHEAT, "Opacity value for voxel debug rendering." );
ConVar voxel_render_polygon_scale( "voxel_render_polygon_scale", "1.0", FCVAR_CHEAT, "Scale polygons by this amount (relative to polygon centroid) when rendering." );

ConVar nav_target_point( "nav_target_point", "0 0 0", FCVAR_CHEAT );

extern ConVar voxel_polygon_simplify_threshold;

static IntVector3D s_Colors[] = 
{
	IntVector3D( 128, 64, 64 ),
	IntVector3D( 64, 128, 64 ),
	IntVector3D( 64, 64, 128 ),
	IntVector3D( 64, 128, 128 ),
	IntVector3D( 128, 128, 64 ),
	IntVector3D( 128, 64, 128 ),
	IntVector3D( 128, 128, 128 ),
	IntVector3D( 192, 128, 128 ),
	IntVector3D( 128, 192, 128 ),
	IntVector3D( 128, 128, 192 ),
	IntVector3D( 192, 192, 128 ),
	IntVector3D( 192, 128, 192 ),
	IntVector3D( 128, 192, 192 ),
	IntVector3D( 192, 192, 192 ),
};

//////////////////////////////////////////////////////////////////////////
// Public Implementation
//////////////////////////////////////////////////////////////////////////

#ifdef INFESTED_DLL
#include "asw_game_resource.h"
#include "asw_marine_resource.h"
#include "asw_marine.h"
#endif

void HandleNavMeshDebugRendering( const CVoxelizer *pVoxelizer, const CVoxelGrid *pVoxelGrid, const CVoxelAreaSampler *pVoxelAreaSampler, const CNavMesh2 *pNavMesh )
{
	if ( pVoxelizer != NULL && voxel_render_tree.GetInt() == 1 )
	{
		voxel_render_tree.SetValue( 0 );
		pVoxelizer->DebugRender();
	}
	else if ( pVoxelGrid != NULL && voxel_render_grid.GetInt() == 1 )
	{
		voxel_render_grid.SetValue( 0 );
		pVoxelGrid->RenderVoxelGrid();
	}
	else if ( pVoxelGrid != NULL && pVoxelAreaSampler != NULL && voxel_render_set.GetInt() == 1 )
	{
		for ( int i = 0; i < pVoxelAreaSampler->GetAreaCount(); ++ i )
		{
			RenderSurfelArea( pVoxelGrid, pVoxelAreaSampler, i, *( s_Colors + ( i % _countof( s_Colors ) ) ) );
		}
		voxel_render_set.SetValue( 0 );
	}
	else if ( pVoxelGrid != NULL && pVoxelAreaSampler != NULL && voxel_render_area.GetInt() != -1 )
	{
		RenderSurfelArea( pVoxelGrid, pVoxelAreaSampler, voxel_render_area.GetInt(), IntVector3D( 128, 128, 128 ), NULL );

		voxel_render_area.SetValue( -1 );
	}
	else if ( pVoxelGrid != NULL && pVoxelAreaSampler != NULL && voxel_render_perimeters.GetInt() != -1 )
	{
		for ( int i = 0; i < pVoxelAreaSampler->GetAreaCount(); ++ i )
		{
			RenderSurfelAreaPolygons( pVoxelGrid, pVoxelAreaSampler, i );
		}

		voxel_render_perimeters.SetValue( -1 );
	}
	else if ( pNavMesh != NULL && nav_render_area_portals.GetInt() != -1 )
	{
		RenderNavAreaPortals( pNavMesh );
		nav_render_area_portals.SetValue( -1 );
	}
	else if ( pNavMesh != NULL && nav_render_test_path.GetInt() != -1 )
	{
#ifdef INFESTED_DLL
		if ( pNavMesh && ASWGameResource() )
		{
			if ( ASWGameResource()->GetMarineResource( 0 ) )
			{
				CASW_Marine *pMarine = ASWGameResource()->GetMarineResource( 0 )->GetMarineEntity();
				if ( pMarine )
				{
					bool bNoDepthTest = !voxel_render_depth_test.GetBool();
					float flVoxelRenderTime = voxel_render_time.GetFloat();
					int nVoxelRenderAlpha = voxel_render_alpha.GetInt();

					// Bias the position upwards a little bit to be near the torso
					Vector vPosition = pMarine->GetAbsOrigin() + Vector( 0, 0, 20.0f );
					debugoverlay->AddBoxOverlay( vPosition, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), QAngle( 0, 0, 0 ), 128, 128, 64, nVoxelRenderAlpha, flVoxelRenderTime );

					Vector vDestPoint( 0, 0, 0 );
					const char *pTargetPointString = nav_target_point.GetString();
					sscanf( pTargetPointString, "%f %f %f", &vDestPoint.x, &vDestPoint.y, &vDestPoint.z );

					debugoverlay->AddBoxOverlay( vDestPoint, Vector( -6, -6, -6 ), Vector( 6, 6, 6 ), QAngle( 0, 0, 0 ), 255, 255, 0, nVoxelRenderAlpha, flVoxelRenderTime );

					NavAreaHandle_t navAreaHandle = pNavMesh->GetAreaFromPosition( vPosition );
					if ( navAreaHandle != INVALID_NAV_AREA_HANDLE )
					{
						RenderNavArea( pNavMesh, navAreaHandle );

						NavAreaHandle_t destNavAreaHandle = pNavMesh->GetAreaFromPosition( vDestPoint );
						engine->Con_NPrintf( 21, "Target nav point: %f %f %f (area %d)\n", vDestPoint.x, vDestPoint.y, vDestPoint.z, destNavAreaHandle );

						if ( destNavAreaHandle != INVALID_NAV_AREA_HANDLE )
						{
							CPathFinder< DefaultNavCostFunctor_t > pathFinder( pNavMesh );
							pathFinder.BeginPathfind( navAreaHandle, destNavAreaHandle, DefaultNavCostFunctor_t() );

							while ( pathFinder.TakePathfindStep() )
							{
							}
							CUtlVector< NavAreaHandle_t > pathSteps;
							pathFinder.GetPathfindSteps( &pathSteps );
							for ( int i = 0; i < pathSteps.Count(); ++ i )
							{
								RenderNavArea( pNavMesh, pathSteps[i] );
							}

							if ( pathSteps.Count() > 0 )
							{
								CUtlVector< Vector > pathPoints;
								ComputeShortestPath( pNavMesh, pathSteps, vPosition, vDestPoint, &pathPoints );
								Vector vCurrentPos = vPosition;
								for ( int i = 0; i < pathPoints.Count(); ++ i )
								{
									debugoverlay->AddLineOverlay( vCurrentPos, pathPoints[i], 64, 128, 128, bNoDepthTest, flVoxelRenderTime );
									vCurrentPos = pathPoints[i];
									debugoverlay->AddBoxOverlay( vCurrentPos, Vector( -6, -6, -6 ), Vector( 6, 6, 6 ), QAngle( 0, 0, 0 ), 255, 255, 0, nVoxelRenderAlpha, flVoxelRenderTime );
								}
							}
						}
					}
				}
			}
		}
#endif // INFESTED_DLL
		nav_render_test_path.SetValue( -1 );
	}	
}

void RenderPolygon( const CUtlVector< Vector > &perimeterPoints, const IntVector3D &color )
{
	bool bNoDepthTest = !voxel_render_depth_test.GetBool();
	float flVoxelRenderTime = voxel_render_time.GetFloat();
	int nVoxelRenderAlpha = voxel_render_alpha.GetInt();
	float flPolyScale = voxel_render_polygon_scale.GetFloat();
	Vector vCentroid( 0, 0, 0 );

	if ( flPolyScale != 1.0f )
	{
		float flNumPoints = ( float )perimeterPoints.Count();

		for ( int i = 0; i < perimeterPoints.Count(); ++ i )
		{
			vCentroid += perimeterPoints[i];
		}
		vCentroid /= flNumPoints;
	}


	for ( int i = 0; i < perimeterPoints.Count(); ++ i )
	{
		int nNextIndex = ( i + 1 ) % perimeterPoints.Count();

		Vector vCurrent = ( perimeterPoints[i] - vCentroid ) * flPolyScale + vCentroid;
		Vector vNext = ( perimeterPoints[nNextIndex] - vCentroid ) * flPolyScale + vCentroid;

		debugoverlay->AddLineOverlayAlpha( vCurrent, vNext, color.x, color.y, color.z, nVoxelRenderAlpha, bNoDepthTest, flVoxelRenderTime );
		debugoverlay->AddBoxOverlay( vCurrent, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), QAngle( 0, 0, 0 ), color.x, color.y, color.z, nVoxelRenderAlpha, flVoxelRenderTime );
	}
}

void RenderSurfelArea( const CVoxelGrid *pVoxelGrid, const CVoxelAreaSampler *pVoxelAreaSampler, SurfelAreaHandle_t areaHandle, const IntVector3D &color, const VPlane *pFitPlane )
{
	const CSurfelArea *pSurfelArea = pVoxelAreaSampler->GetArea( areaHandle );

	bool bNoDepthTest = !voxel_render_depth_test.GetBool();
	float flVoxelRenderTime = voxel_render_time.GetFloat();
	bool bRenderConnections = voxel_render_area_connections.GetBool();
	bool bRenderAreaIndices = voxel_render_area_indices.GetBool();
	int nVoxelRenderAlpha = voxel_render_alpha.GetInt();

	Vector vAreaCentroid = pSurfelArea->ComputeAreaCentroid( pVoxelGrid );

	if ( bRenderConnections )
	{
		for ( int i = 0; i < pSurfelArea->GetNeighborAreaCount(); ++ i )
		{
			SurfelAreaHandle_t otherAreaHandle = pSurfelArea->GetNeighborArea( i );
			
			const CSurfelArea *pOtherArea = pVoxelAreaSampler->GetArea( otherAreaHandle );
			Vector vOtherCentroid = pOtherArea->ComputeAreaCentroid( pVoxelGrid );
			debugoverlay->AddLineOverlayAlpha( vAreaCentroid, vOtherCentroid + Vector( 0, 0, 10 ), 255, 255, 255, 255, bNoDepthTest, flVoxelRenderTime );
		}
	}

	if ( bRenderAreaIndices )
	{
		debugoverlay->AddTextOverlay( vAreaCentroid, flVoxelRenderTime, "%d", ( int )areaHandle );
	}

	for ( int nSurfel = 0; nSurfel < pSurfelArea->GetSurfelCount(); ++ nSurfel )
	{
		Surfel_t surfel = pSurfelArea->GetSurfel( nSurfel );
		IntVector3D vPosition = pVoxelGrid->GetPositionFromBitIndex( surfel.m_nVoxelBitIndex );
		float flEdgeLength = ( float )pVoxelGrid->GetGridPrecision();

		// Center of the voxel we are rendering a face (surfel) of
		Vector vCenter = vPosition.ToVector() + Vector( flEdgeLength, flEdgeLength, flEdgeLength ) * 0.5f;

		Vector vCornerPositions[4];

		// Iterate over all 4 planar neighbors to draw the edges of the surfel square
		for ( int i = 0; i < 4; ++ i )
		{
			// Compute the 2 endpoints of the line which represents the surfel edge
			int nNextIndex = ( i + 1 ) % 4;
			int nNextNextIndex = ( nNextIndex + 1 ) % 4;
			Vector v1, v2;

			// Take a step in the neighbor direction to see if we have a neighbor surfel in the same set.
			// This is used to identify boundaries of regions
			IntVector3D vNeighborPosition = vPosition + GetPlanarNeighborDirectionVector( surfel.GetDirection(), nNextIndex ) * pVoxelGrid->GetGridPrecision();

			bool bHasNeighborInSet = false;

			Surfel_t neighborSurfel = GetNeighborSurfelInArea( surfel, areaHandle, GetPlanarNeighborDirection( surfel.GetDirection(), nNextIndex ), pVoxelGrid, pVoxelAreaSampler->GetSurfelSet() );
			if ( neighborSurfel.IsValid() )
			{
				bHasNeighborInSet = true;
			}

			if ( !bHasNeighborInSet )
			{
				v1 = vCenter + GetDirectionVector( surfel.GetDirection() ).ToVector() * flEdgeLength * 0.45f;
				v2 = v1;
				v1 = v1 + GetPlanarNeighborDirectionVector( surfel.GetDirection(), i ).ToVector() * flEdgeLength * 0.4f;
				v1 = v1 + GetPlanarNeighborDirectionVector( surfel.GetDirection(), nNextIndex ).ToVector() * flEdgeLength * 0.4f;
				v2 = v2 + GetPlanarNeighborDirectionVector( surfel.GetDirection(), nNextIndex ).ToVector() * flEdgeLength * 0.4f;
				v2 = v2 + GetPlanarNeighborDirectionVector( surfel.GetDirection(), nNextNextIndex ).ToVector() * flEdgeLength * 0.4f;
				if ( pFitPlane )
				{
					v1 = pFitPlane->SnapPointToPlane( v1 );
					v2 = pFitPlane->SnapPointToPlane( v2 );
				}
				debugoverlay->AddLineOverlayAlpha( v1, v2, color.x, color.y, color.z, bHasNeighborInSet ? nVoxelRenderAlpha : 255, bNoDepthTest, flVoxelRenderTime );
			}

			// Used to render triangles for the interior
			vCornerPositions[i] = 
				vCenter + 
				GetDirectionVector( surfel.GetDirection() ).ToVector() * flEdgeLength * 0.45f + 
				GetPlanarNeighborDirectionVector( surfel.GetDirection(), i ).ToVector() * flEdgeLength * 0.3f + 
				GetPlanarNeighborDirectionVector( surfel.GetDirection(), nNextIndex ).ToVector() * flEdgeLength * 0.3f;

			// Snap to fit plane
			if ( pFitPlane )
			{
				vCornerPositions[i] = pFitPlane->SnapPointToPlane( vCornerPositions[i] );
			}
		}

		debugoverlay->AddTriangleOverlay( vCornerPositions[0], vCornerPositions[1], vCornerPositions[2], color.x, color.y, color.z, nVoxelRenderAlpha, bNoDepthTest, flVoxelRenderTime );
		debugoverlay->AddTriangleOverlay( vCornerPositions[2], vCornerPositions[3], vCornerPositions[0], color.x, color.y, color.z, nVoxelRenderAlpha, bNoDepthTest, flVoxelRenderTime );
	}
}

void RenderSurfelEdges( const CVoxelGrid *pVoxelGrid, const CUtlVector< SurfelEdge_t > &surfelEdges, const IntVector3D &color )
{
	bool bNoDepthTest = !voxel_render_depth_test.GetBool();
	float flVoxelRenderTime = voxel_render_time.GetFloat();
	int nVoxelRenderAlpha = voxel_render_alpha.GetInt();

	for ( int nSurfelEdge = 0; nSurfelEdge < surfelEdges.Count(); ++ nSurfelEdge )
	{
		SurfelEdge_t surfelEdge = surfelEdges[nSurfelEdge];
		IntVector3D vPosition = pVoxelGrid->GetPositionFromBitIndex( surfelEdge.m_Surfel.m_nVoxelBitIndex );
		float flEdgeLength = ( float )pVoxelGrid->GetGridPrecision();

		// Center of the voxel we are rendering a face (surfel) of
		Vector vCenter = vPosition.ToVector() + Vector( flEdgeLength, flEdgeLength, flEdgeLength ) * 0.5f;

		int nPlanarDirectionIndex = 0;
		for ( ; nPlanarDirectionIndex < 4; ++ nPlanarDirectionIndex )
		{
			if ( GetPlanarNeighborDirection( surfelEdge.m_Surfel.GetDirection(), nPlanarDirectionIndex ) == surfelEdge.m_EdgeDirection )
			{
				break;
			}
		}
		int nPrevDirectionIndex = ( nPlanarDirectionIndex + 3 ) % 4;
		int nNextDirectionindex = ( nPlanarDirectionIndex + 1 ) % 4;

		Vector v1, v2;
		v1 = vCenter + GetDirectionVector( surfelEdge.m_Surfel.GetDirection() ).ToVector() * flEdgeLength * 0.5f;
		v2 = v1;
		v1 = v1 + GetPlanarNeighborDirectionVector( surfelEdge.m_Surfel.GetDirection(), nPrevDirectionIndex ).ToVector() * flEdgeLength * 0.5f;
		v1 = v1 + GetPlanarNeighborDirectionVector( surfelEdge.m_Surfel.GetDirection(), nPlanarDirectionIndex ).ToVector() * flEdgeLength * 0.5f;
		v2 = v2 + GetPlanarNeighborDirectionVector( surfelEdge.m_Surfel.GetDirection(), nPlanarDirectionIndex ).ToVector() * flEdgeLength * 0.5;
		v2 = v2 + GetPlanarNeighborDirectionVector( surfelEdge.m_Surfel.GetDirection(), nNextDirectionindex ).ToVector() * flEdgeLength * 0.5f;
		debugoverlay->AddLineOverlayAlpha( v1, v2, color.x, color.y, color.z, nVoxelRenderAlpha, bNoDepthTest, flVoxelRenderTime );
	}
}

void RenderSurfelAreaPolygons( const CVoxelGrid *pVoxelGrid, const CVoxelAreaSampler *pVoxelAreaSampler, int nAreaIndex )
{
	CUtlVector< SurfelEdge_t > perimeterSurfelEdges;
	CUtlVector< CUtlVector< SurfelEdge_t > > holeSurfelEdges;
	CUtlVector< Vector > perimeterPoints;

	float flPolygonSimplifyThreshold = voxel_polygon_simplify_threshold.GetFloat();
	bool bRenderConnections = voxel_render_area_connections.GetBool();

	if ( bRenderConnections )
	{
		bool bNoDepthTest = !voxel_render_depth_test.GetBool();
		float flVoxelRenderTime = voxel_render_time.GetFloat();

		const CSurfelArea *pSurfelArea = pVoxelAreaSampler->GetArea( nAreaIndex );
		Vector vAreaCentroid = pSurfelArea->ComputeAreaCentroid( pVoxelGrid );
		for ( int i = 0; i < pSurfelArea->GetNeighborAreaCount(); ++ i )
		{
			SurfelAreaHandle_t otherAreaHandle = pSurfelArea->GetNeighborArea( i );

			const CSurfelArea *pOtherArea = pVoxelAreaSampler->GetArea( otherAreaHandle );
			Vector vOtherCentroid = pOtherArea->ComputeAreaCentroid( pVoxelGrid );
			debugoverlay->AddLineOverlayAlpha( vAreaCentroid, vOtherCentroid + Vector( 0, 0, 10 ), 255, 255, 255, 255, bNoDepthTest, flVoxelRenderTime );
		}
	}

	pVoxelAreaSampler->WalkPerimeter( nAreaIndex, &perimeterSurfelEdges, &holeSurfelEdges );
	
	if ( perimeterSurfelEdges.Count() > 0 )
	{	
		GetPolygonFromPerimeter( perimeterSurfelEdges, pVoxelGrid, &perimeterPoints );

		Vector vNormal = GetDirectionVector( perimeterSurfelEdges[0].m_Surfel.GetDirection() ).ToVector();

		SimplifyPolygon( &perimeterPoints, vNormal, 1.0f );
		SimplifyPolygonQEM( &perimeterPoints, vNormal, flPolygonSimplifyThreshold, true );

		CUtlVector< SubPolygon_t > partitions;
		SubPolygon_t originalPolygon;
		CUtlVector< SubPolygon_t > holes;

		for ( int i = 0; i < perimeterPoints.Count(); ++ i )
		{
			originalPolygon.m_Indices.AddToTail( i );
		}

		// @TODO: this code is doing a lot of unnecessary copies 
		for ( int i = 0; i < holeSurfelEdges.Count(); ++ i )
		{
			CUtlVector< Vector > holePoints;

			GetPolygonFromPerimeter( holeSurfelEdges[i], pVoxelGrid, &holePoints );
			SimplifyPolygon( &holePoints, vNormal, 1.0f );
			SimplifyPolygonQEM( &holePoints, vNormal, flPolygonSimplifyThreshold, true );

			holes.AddToTail();

			int nPointsBeforeHole = perimeterPoints.Count();
			for ( int j = 0; j < holePoints.Count(); ++ j )
			{
				holes[i].m_Indices.AddToTail( nPointsBeforeHole + j );
				perimeterPoints.AddToTail( holePoints[j] );
			}
		}

		DecomposePolygon( perimeterPoints, vNormal, &originalPolygon, &holes, &partitions );

		// 			m_pVoxelAreaSampler->RenderPerimeter( perimeterPoints, IntVector3D( 128, 128, 128 ) );
		// 			for ( int i = 0; i < holeSurfelEdges.Count(); ++ i )
		// 			{
		// 				m_pVoxelAreaSampler->RenderPerimeter( holeSurfelEdges[i], IntVector3D( 192, 192, 64 ) );
		// 			}

		CUtlVector< Vector > tempPolygon;
		for ( int i = 0; i < partitions.Count(); ++ i )
		{
			tempPolygon.RemoveAll();
			for ( int j = 0; j < partitions[i].m_Indices.Count(); ++ j )
			{
				tempPolygon.AddToTail( SubPolygon_t::GetPoint( perimeterPoints, partitions[i].m_Indices[j] ) );
			}

			RenderPolygon( tempPolygon, s_Colors[i % _countof( s_Colors )] );
		}
	}
}

void RenderNavAreaPortals( const CNavMesh2 *pNavMesh )
{
	bool bNoDepthTest = !voxel_render_depth_test.GetBool();
	float flVoxelRenderTime = voxel_render_time.GetFloat();
	int nVoxelRenderAlpha = voxel_render_alpha.GetInt();

	int nColor = 0;
	for ( int nArea = 0; nArea < pNavMesh->GetAreaCount(); ++ nArea )
	{
		for ( int nPortal = 0; nPortal < pNavMesh->GetAreaNeighborCount( nArea ); ++ nPortal )
		{
			const NavAreaPortal_t *pPortal = pNavMesh->GetAreaNeighborPortal( nArea, nPortal );
			Vector vHeight = pNavMesh->GetAreaNormal( nArea ) * 10.0f;
			IntVector3D color = s_Colors[nColor++ % _countof( s_Colors )];
			debugoverlay->AddTriangleOverlay( pPortal->v2, pPortal->v1, pPortal->v2 + vHeight, color.x, color.y, color.z, nVoxelRenderAlpha, bNoDepthTest, flVoxelRenderTime );
			debugoverlay->AddTriangleOverlay( pPortal->v1, pPortal->v1 + vHeight, pPortal->v2 + vHeight, color.x, color.y, color.z, nVoxelRenderAlpha, bNoDepthTest, flVoxelRenderTime );
		}
	}
}

void RenderNavArea( const CNavMesh2 *pNavMesh, NavAreaHandle_t navAreaHandle )
{
	CUtlVector< Vector > navAreaPolygonPoints;
	pNavMesh->GetNavAreaPolygon( navAreaHandle, &navAreaPolygonPoints );
	RenderPolygon( navAreaPolygonPoints, IntVector3D( 128, 128, 128 ) );
}