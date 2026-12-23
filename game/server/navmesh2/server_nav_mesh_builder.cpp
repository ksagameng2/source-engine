//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Runtime interface from Server DLL to nav mesh building routines.
//
//===============================================================================

#include "cbase.h"

#include "server_nav_mesh_builder.h"
#include "missionchooser/iasw_mission_chooser.h"
#include "missionchooser/iasw_random_missions.h"
#include "mathlib/planefit.h"
#include "filesystem.h"
#include "tier2/utlstreambuffer.h"
#include "voxelizer.h"
#include "voxel_grid.h"
#include "voxel_area_sampler.h"
#include "nav_visualize.h"
#include "nav_mesh2.h"
#include "world.h"
#include "ai_network.h"
#include "ai_node.h"

ConVar server_precompute_nav_data( "server_precompute_nav_data", "0", FCVAR_CHEAT, "Kicks off a task to pre-compute voxel data which is saved to a .nav file." );
ConVar server_build_nav_mesh( "server_build_nav_mesh", "0", FCVAR_CHEAT, "Kicks off a nav mesh build and resets the value to 0." );
ConVar voxel_smallest_node( "voxel_smallest_node", "16.0", FCVAR_CHEAT, "Edge length of the finest voxel cube to generate." );

ConVar voxel_areas_to_fit( "voxel_areas_to_fit", "1", FCVAR_CHEAT );

DEFINE_LOGGING_CHANNEL_NO_TAGS( LOG_SERVER_NAV_MESH_BUILDER, "ServerNavMeshBuilder", 0, LS_MESSAGE, Color( 192, 255, 192, 255 ) );

CServerNavMeshBuilder::CServerNavMeshBuilder( char const *name ) : CAutoGameSystemPerFrame( name ),
m_State( BUILDER_IDLE ),
m_pVoxelizer( NULL ),
m_pVoxelGrid( NULL ),
m_pVoxelAreaSampler( NULL ),
m_pNavMesh( NULL )
{
}

CServerNavMeshBuilder::~CServerNavMeshBuilder()
{
	delete m_pVoxelizer;
	delete m_pVoxelGrid;
	delete m_pVoxelAreaSampler;
}

void CServerNavMeshBuilder::FrameUpdatePostEntityThink()
{
	// @TODO: ensure the level hasn't been changed out from beneath us (make LevelShutdownPreEntity stop the build)

	switch ( m_State )
	{
	case BUILDER_IDLE:
		if ( server_precompute_nav_data.GetInt() == 1 )
		{
			server_precompute_nav_data.SetValue( 0 );
			StartPrecomputingVoxelData();
		}
		else if ( server_build_nav_mesh.GetInt() == 1 )
		{
			server_build_nav_mesh.SetValue( 0 );
			StartBuildingNavMesh();
		}
		else
		{
			HandleNavMeshDebugRendering( m_pVoxelizer, m_pVoxelGrid, m_pVoxelAreaSampler, m_pNavMesh );
		}
		break;

	case BUILDER_VOXELIZING:
		UpdateVoxelization();
		break;

	case BUILDER_FLOOD_FILLING_AREAS:
		UpdateAreaSampling( false );
		break;

	case BUILDER_AREA_SAMPLING_FROM_PRECOMPUTED_DATA:
		UpdateAreaSampling( true );
		break;

	case BUILDER_CREATE_NAV_MESH:
		CreateNavMesh();
		break;
	}
}

void CServerNavMeshBuilder::StartPrecomputingVoxelData()
{
	Assert( m_State == BUILDER_IDLE );

	m_State = BUILDER_VOXELIZING;
	Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Beginning voxelization.\n" );
	
	delete m_pVoxelizer;
	m_pVoxelizer = NULL;

	Vector vWorldMin, vWorldMax;
	if ( !GetMapBounds( &vWorldMin, &vWorldMax ) )
	{
		OnError();
		return;
	}

	m_pVoxelizer = new CVoxelizer( vWorldMin, vWorldMax, voxel_smallest_node.GetFloat() );
}

void CServerNavMeshBuilder::StartBuildingNavMesh()
{
	Assert( m_State == BUILDER_IDLE );

	if ( !LoadPrecomputedVoxelData( &m_pVoxelGrid, &m_PrecomputedSurfelAreas ) )
	{
		Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Attempting to build nav for a level but voxelization has not been performed on this map.\n" );
		OnError();
	}
	else
	{
		StartAreaSampling( true );
	}
}

void CServerNavMeshBuilder::OnError()
{
	m_State = BUILDER_IDLE;
}

void CServerNavMeshBuilder::UpdateVoxelization()
{
	engine->Con_NPrintf( 20, "Voxelization: %2.6f%% complete.\n", m_pVoxelizer->GetApproximatePercentComplete() * 100.0f );

	m_pVoxelizer->Update();
	if ( !m_pVoxelizer->IsGenerating() )		// finished voxelization
	{
		Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Done with voxelization, pruning tree.\n" );
		m_pVoxelizer->PruneTree();
		Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Done pruning voxel tree, converting to voxel grid.\n" );

		Vector vMin, vMax;
		m_pVoxelizer->GetBounds( &vMin, &vMax );
		Vector vExpandedMin, vExpandedMax;
		m_pVoxelizer->GetExpandedBounds( &vExpandedMin, &vExpandedMax );

		delete m_pVoxelGrid;
		m_pVoxelGrid = NULL;

		if ( ( vExpandedMax - vExpandedMin).LengthSqr() == 0 )
		{
			OnError();
			return;
		}

		m_pVoxelGrid = new CVoxelGrid( IntVector3D( vExpandedMin, VOXEL_EPSILON ), IntVector3D( ceilf( vMax.x - vMin.x ), ceilf( vMax.y - vMin.y ), ceilf( vMax.z - vMin.z ) ), voxel_smallest_node.GetInt() );
		m_pVoxelGrid->ReadFromVoxelTree( m_pVoxelizer->GetVoxelStream(), m_pVoxelizer->GetVoxelChildIndices(), 0, IntVector3D( vExpandedMin, VOXEL_EPSILON ), vExpandedMax.x - vExpandedMin.x + VOXEL_EPSILON );

		StartAreaSampling( false );
	}
}

void CServerNavMeshBuilder::StartAreaSampling( bool bUsingPrecomputedData )
{
	Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Done creating voxel grid, now tracing to find start position to seed area sampling.\n" );

	Vector vPlayerStart;
	if ( !GetStartPosition( &vPlayerStart ) )
	{
		OnError();
	}

	m_pVoxelAreaSampler = new CVoxelAreaSampler( m_pVoxelGrid );
	
	bool bInitializeSuccess;
	if ( bUsingPrecomputedData )
	{
		bInitializeSuccess = m_pVoxelAreaSampler->InitializeFromSurfelAreas( vPlayerStart, &m_PrecomputedSurfelAreas );
	}
	else
	{
		m_pVoxelAreaSampler->SetLastStep( CVoxelAreaSampler::ES_FLOOD_FILLING_AREAS );
		bInitializeSuccess = m_pVoxelAreaSampler->Initialize( vPlayerStart );
	}

	if ( bInitializeSuccess )
	{
		m_State = bUsingPrecomputedData ? BUILDER_AREA_SAMPLING_FROM_PRECOMPUTED_DATA : BUILDER_FLOOD_FILLING_AREAS;
	}
	else
	{
		OnFailedToSeedAreaSampler();
	}
}

void CServerNavMeshBuilder::OnFailedToSeedAreaSampler()
{
	Log_Warning( LOG_SERVER_NAV_MESH_BUILDER, "Failed to seed voxel area sampler.\n");
	OnError();
}

void CServerNavMeshBuilder::UpdateAreaSampling( bool bUsingPrecomputedData )
{
	m_pVoxelAreaSampler->Update();
	if ( !m_pVoxelAreaSampler->IsGenerating() )		// finished area sampling
	{
		OnFinishedAreaSampling( bUsingPrecomputedData );
	}
}

void CServerNavMeshBuilder::OnFinishedAreaSampling( bool bUsingPrecomputedData )
{
	if ( bUsingPrecomputedData )
	{
		m_State = BUILDER_CREATE_NAV_MESH;
		Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Done area sampling, building nav mesh from sampled areas.\n" );
	}
	else
	{
		m_State = BUILDER_IDLE;
		Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Done precomputing voxel data.\n" );
	}
}

void CServerNavMeshBuilder::CreateNavMesh()
{
	delete m_pNavMesh;
	m_pNavMesh = new CNavMesh2();
	m_pNavMesh->BuildFromVoxelAreaSampler( m_pVoxelAreaSampler );

	Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Done building nav mesh.\n" );
	m_State = BUILDER_IDLE;
}

bool CServerNavMeshBuilder::GetMapBounds( Vector *pMin, Vector *pMax )
{
	*pMin = Vector( 0, 0, 0 );
	*pMax = Vector( 0, 0, 0 );

	return false;
}

bool CServerNavMeshBuilder::GetStartPosition( Vector *pStart )
{
	*pStart = Vector( 0, 0, 0 );

	return false;
}

bool CServerNavMeshBuilder::LoadPrecomputedVoxelData( CVoxelGrid **ppVoxelGrid, CUtlVector< CSurfelArea > *pPrecomputedSurfelAreas )
{
	CUtlVector< CSurfelArea > &precomputedSurfelAreas = *pPrecomputedSurfelAreas;
	precomputedSurfelAreas.Purge();

	*ppVoxelGrid = NULL;

	return false;
}