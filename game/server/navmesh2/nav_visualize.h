//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Functionality for visualizing navigation data.
//
//===============================================================================

#ifndef NAV_VISUALIZE_H
#define NAV_VISUALIZE_H

#if defined( COMPILER_MSVC )
#pragma once
#endif

#include "voxel_common.h"
#include "nav_mesh2.h"

class CVoxelizer;
class CVoxelGrid;
class CVoxelAreaSampler;
class CNavMesh2;
struct NavAreaPortal_t;

//-----------------------------------------------------------------------------
// Performs debug rendering based on the state of various ConVars.
//-----------------------------------------------------------------------------
void HandleNavMeshDebugRendering( const CVoxelizer *pVoxelizer, const CVoxelGrid *pVoxelGrid, const CVoxelAreaSampler *pVoxelAreaSampler, const CNavMesh2 *pNavMesh );

//-----------------------------------------------------------------------------
// Renders a polygon via the debug renderer.
//-----------------------------------------------------------------------------
void RenderPolygon( const CUtlVector< Vector > &perimeterPoints, const IntVector3D &color );

//-----------------------------------------------------------------------------
// Renders the a surfel area along with associated information.
//-----------------------------------------------------------------------------
void RenderSurfelArea( const CVoxelGrid *pVoxelGrid, const CVoxelAreaSampler *pVoxelAreaSampler, SurfelAreaHandle_t nArea, const IntVector3D &color = IntVector3D( 128, 128, 128 ), const VPlane *pFitPlane = NULL );

//-----------------------------------------------------------------------------
// Renders a list of surfel edges.
//-----------------------------------------------------------------------------
void RenderSurfelEdges( const CUtlVector< SurfelEdge_t > &surfelEdges, const IntVector3D &color );

//-----------------------------------------------------------------------------
// Decomposes and renders a surfel area as a set of convex polygons.
//-----------------------------------------------------------------------------
void RenderSurfelAreaPolygons( const CVoxelGrid *pVoxelGrid, const CVoxelAreaSampler *pVoxelAreaSampler, int nAreaIndex );

//-----------------------------------------------------------------------------
// Renders a quad (vertically extruded line segment) for every portal.
//-----------------------------------------------------------------------------
void RenderNavAreaPortals( const CNavMesh2 *pNavMesh );

//-----------------------------------------------------------------------------
// Render information about a given nav area.
//-----------------------------------------------------------------------------
void RenderNavArea( const CNavMesh2 *pNavMesh, NavAreaHandle_t navAreaHandle );

#endif // NAV_VISUALIZE_H