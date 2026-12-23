//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Runtime interface from Server DLL to nav mesh building routines.
//
//===============================================================================

#ifndef SERVER_NAV_MESH_BUILDER_H
#define SERVER_NAV_MESH_BUILDER_H

#if defined( COMPILER_MSVC )
#pragma once
#endif

#include "voxel_area_sampler.h"

class CVoxelizer;
class CVoxelGrid;
class CNavMesh2;

//-----------------------------------------------------------------------------
// Class which manages and schedules the various steps of the 
// Navigation Mesh building process.
//-----------------------------------------------------------------------------
class CServerNavMeshBuilder : public CAutoGameSystemPerFrame
{
public:
	CServerNavMeshBuilder( char const *name );
	virtual ~CServerNavMeshBuilder();

	//-----------------------------------------------------------------------------
	// Called once per frame to update the state of the builder.
	// Mostly a no-op unless a nav mesh build has been requested.
	//-----------------------------------------------------------------------------
	virtual void FrameUpdatePostEntityThink();

	//-----------------------------------------------------------------------------
	// Returns true if the system is processing a nav mesh.  
	// Update() should be called each tick regardless, since it determines
	// when to stat building.
	//-----------------------------------------------------------------------------
	bool IsBuilding() { return m_State != BUILDER_IDLE; }
	
protected:
	void StartBuildingNavMesh();
	void OnError();

	void UpdateVoxelization();
	void StartAreaSampling( bool bUsingPrecomputedData );
	void UpdateAreaSampling( bool bUsingPrecomputedData );
	virtual void OnFinishedAreaSampling( bool bUsingPrecomputedData );
	virtual void OnFailedToSeedAreaSampler();

	void CreateNavMesh();

	void RenderAreaPerimeter( int nAreaIndex );

	void ProcessVoxelizerQueue();

	virtual bool GetMapBounds( Vector *pMin, Vector *pMax );
	virtual bool GetStartPosition( Vector *pStart );
	virtual void StartPrecomputingVoxelData();
	virtual bool LoadPrecomputedVoxelData( CVoxelGrid **ppVoxelGrid, CUtlVector< CSurfelArea > *pPrecomputedSurfelAreas );

	enum NavMeshBuilderState_t
	{
		// Idle, either pre-build or post-build
		BUILDER_IDLE,

		//-----------------------------------------------------------------------------
		// Code path #1: precompute voxel grid & basic surfel areas.
		//-----------------------------------------------------------------------------

		// Generating the voxel tree / grid
		BUILDER_VOXELIZING,
		// Flood filling to sample connected areas from the voxel grid
		BUILDER_FLOOD_FILLING_AREAS,

		//-----------------------------------------------------------------------------
		// Code path #2: load precomputed voxel grid and condition data so that 
		//   it can be used to create nav areas.
		//-----------------------------------------------------------------------------

		// Sampling areas after having loaded precomputed voxel grid & surfel areas
		BUILDER_AREA_SAMPLING_FROM_PRECOMPUTED_DATA,
		// Create nav mesh from sampled areas
		BUILDER_CREATE_NAV_MESH,
	};

	NavMeshBuilderState_t m_State;
	CVoxelizer *m_pVoxelizer;
	CVoxelGrid *m_pVoxelGrid;
	CVoxelAreaSampler *m_pVoxelAreaSampler;
	CNavMesh2 *m_pNavMesh;
	// This field is only used when loading surfel areas from .nav files on disk
	CUtlVector< CSurfelArea > m_PrecomputedSurfelAreas;
};

DECLARE_LOGGING_CHANNEL( LOG_SERVER_NAV_MESH_BUILDER );

#endif // SERVER_NAV_MESH_BUILDER_H