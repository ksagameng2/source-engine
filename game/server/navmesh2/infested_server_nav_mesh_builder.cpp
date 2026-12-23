//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Runtime interface from Server DLL to nav mesh building routines.
//
//===============================================================================

#include "cbase.h"

#include "infested_server_nav_mesh_builder.h"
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


// @TODO: compute z bounds properly.
// Heights should reasonably be in the +/- 512 range for now.  Also, offset by +2 to avoid missing surfaces perfectly aligned to the grid
static const int INFESTED_MIN_ROOM_Z_VALUE = -510.0f;
static const int INFESTED_MAX_ROOM_Z_VALUE = 514.0f;


CInfestedServerNavMeshBuilder g_ServerNavMeshBuilder( "InfestedServerNavMeshBuilder" );

CInfestedServerNavMeshBuilder::CInfestedServerNavMeshBuilder( char const *name ) : CInfestedServerNavMeshBuilder( name )
{
}

void CInfestedServerNavMeshBuilder::StartPrecomputingVoxelData()
{
	Assert( m_State == BUILDER_IDLE );

	m_State = BUILDER_VOXELIZING;
	Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Beginning voxelization.\n" );
	
	delete m_pVoxelizer;
	m_pVoxelizer = NULL;
	m_VoxelizerQueue.PurgeAndDeleteElements();

	Vector vWorldMin, vWorldMax;
	if ( !GetMapBounds( &vWorldMin, &vWorldMax ) )
	{
		OnError();
		return;
	}

	m_pVoxelizer = new CVoxelizer( vWorldMin, vWorldMax, voxel_smallest_node.GetFloat() );
}

void CInfestedServerNavMeshBuilder::StartBuildingNavMesh()
{
	Assert( m_State == BUILDER_IDLE );

	if ( missionchooser->RandomMissions()->GetNumRooms() >= 0 )
	{
		if ( !LoadPrecomputedVoxelData( &m_pVoxelGrid, &m_PrecomputedSurfelAreas ) )
		{
			Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Attempting to build nav for a level but voxelization has not been performed on each room.\n" );
			OnError();
		}
		else
		{
			StartAreaSampling( true );
		}
	}
}


void CInfestedServerNavMeshBuilder::OnFinishedAreaSampling( bool bUsingPrecomputedData )
{
	if ( !bUsingPrecomputedData )
	{
		if ( missionchooser->RandomMissions()->GetNumRooms() != 1 )
		{
			Log_Warning( LOG_SERVER_NAV_MESH_BUILDER, "Can only precompute voxel data for one room at a time." );
			OnError();
			return;
		}
		char roomName[MAX_PATH];
		IASW_Room_Details *pRoomDetails = missionchooser->RandomMissions()->GetRoomDetails( 0 );
		if ( !pRoomDetails->GetFullRoomName( roomName, MAX_PATH ) )
		{
			Log_Warning( LOG_SERVER_NAV_MESH_BUILDER, "Failed to get full room name." );
			OnError();
			return;
		}

		char navFilename[MAX_PATH];
		Q_snprintf( navFilename, _countof( navFilename ), "tilegen\\roomtemplates\\%s_%d", roomName, voxel_smallest_node.GetInt() );
		Q_SetExtension( navFilename, "nav", MAX_PATH );

		CUtlStreamBuffer buffer( navFilename, "GAME" );
		m_pVoxelGrid->SaveToBuffer( &buffer );
		buffer.PutInt( m_pVoxelAreaSampler->GetAreaCount() );
		for ( int i = 0; i < m_pVoxelAreaSampler->GetAreaCount(); ++ i )
		{
			m_pVoxelAreaSampler->GetArea( i )->SaveToBuffer( &buffer );
		}
	}

	BaseClass::OnFinishedAreaSampling( bUsingPrecomputedData );
}

bool CInfestedServerNavMeshBuilder::GetMapBounds( Vector *pMin, Vector *pMax )
{
	*pMin = Vector( 0, 0, 0 );
	*pMax = Vector( 0, 0, 0 );

	Vector vStart;
	if ( !GetStartPosition( &vStart ) )
	{
		return false;
	}

	IASW_Room_Details *pRoomDetails = missionchooser->RandomMissions()->GetRoomDetails( vStart );
	if ( pRoomDetails == NULL )
	{
		Log_Warning( LOG_SERVER_NAV_MESH_BUILDER, "No info_player_start found in valid room.\n" );
		return false;
	}
	
	pRoomDetails->GetWorldBounds( pMin, pMax );

	// @TODO: compute z bounds properly.
	pMin->z = INFESTED_MIN_ROOM_Z_VALUE;
	pMax->z = INFESTED_MAX_ROOM_Z_VALUE;

	return true;
}

bool CInfestedServerNavMeshBuilder::GetStartPosition( Vector *pStart )
{
	*pStart = Vector( 0, 0, 0 );

	CBaseEntity *pPlayerStart = gEntList.FindEntityByClassname( NULL, "info_player_start" );

	if ( pPlayerStart == NULL )
	{
		Log_Warning( LOG_SERVER_NAV_MESH_BUILDER, "No info_player_start found in level.\n" );
		return false;
	}

	*pStart = pPlayerStart->GetAbsOrigin();
	return true;
}

bool CInfestedServerNavMeshBuilder::LoadPrecomputedVoxelData( CVoxelGrid **ppVoxelGrid, CUtlVector< CSurfelArea > *pPrecomputedSurfelAreas )
{
	bool bSuccess = true;

	const float flIntToFloatEpsilon = 0.0f;
	*ppVoxelGrid = NULL;
	Vector vWorldMin, vWorldMax;
	ClearBounds( vWorldMin, vWorldMax );

	CUtlVector< CSurfelArea > &precomputedSurfelAreas = *pPrecomputedSurfelAreas;
	
	struct RoomVoxelGrid_t
	{
		CVoxelGrid *m_pVoxelGrid;
		char m_RoomName[MAX_PATH];
		
		// Room nav data is pre-computed on a single room at a time.  Therefore, when merging into a level's voxel grid,
		// the voxel bit indices need to be recomputed relative to the lower corner of the level's voxel grid.
		// m_vOffset is used to do this.
		IntVector3D m_vOffset;

		// Precomputed surfel areas from the room
		CUtlVector< CSurfelArea > m_SurfelAreas;
	};

	int nRoomCount = missionchooser->RandomMissions()->GetNumRooms();
	RoomVoxelGrid_t *pRoomVoxelGrids = new RoomVoxelGrid_t[nRoomCount];
	int nTotalSurfelAreaCount = 0;
	for ( int nRoom = 0; nRoom < nRoomCount; ++ nRoom )
	{
		IASW_Room_Details *pRoomDetails = missionchooser->RandomMissions()->GetRoomDetails( nRoom );
		Vector vRoomMin, vRoomMax;
		pRoomDetails->GetWorldBounds( &vRoomMin, &vRoomMax );
		// @TODO: compute z bounds properly.
		vRoomMin.z = INFESTED_MIN_ROOM_Z_VALUE;
		vRoomMax.z = INFESTED_MAX_ROOM_Z_VALUE;
		AddPointToBounds( vRoomMin, vWorldMin, vWorldMax );
		AddPointToBounds( vRoomMax, vWorldMin, vWorldMax );
		
		pRoomVoxelGrids[nRoom].m_vOffset = IntVector3D( vRoomMin, flIntToFloatEpsilon );

		if ( !pRoomDetails->GetFullRoomName( pRoomVoxelGrids[nRoom].m_RoomName, MAX_PATH ) )
		{
			// This shouldn't happen
			bSuccess = false;
			break;
		}

		// @TODO: don't reload the same room multiple times
		char voxelGridFilename[MAX_PATH];
		Q_snprintf( voxelGridFilename, _countof( voxelGridFilename ), "tilegen\\roomtemplates\\%s_%d", pRoomVoxelGrids[nRoom].m_RoomName, voxel_smallest_node.GetInt() );
		Q_SetExtension( voxelGridFilename, "nav", MAX_PATH );
		if ( g_pFullFileSystem->FileExists( voxelGridFilename, "GAME" ) )
		{
			CUtlStreamBuffer buffer( voxelGridFilename, "GAME", CUtlBuffer::READ_ONLY );
			CVoxelGrid::LoadFromBuffer( &buffer, &pRoomVoxelGrids[nRoom].m_pVoxelGrid );
			int nSurfelAreaCount = buffer.GetInt();
			nTotalSurfelAreaCount += nSurfelAreaCount;
			pRoomVoxelGrids[nRoom].m_SurfelAreas.SetCount( nSurfelAreaCount );
			for ( int i = 0; i < nSurfelAreaCount; ++ i )
			{
				pRoomVoxelGrids[nRoom].m_SurfelAreas[i].LoadFromBuffer( &buffer );
			}
		}
		else
		{
			// .nav file doesn't exist
			bSuccess = false;
			break;
		}
	}	

	if ( bSuccess )
	{
		IntVector3D vGridMin( vWorldMin, flIntToFloatEpsilon );
		IntVector3D vGridLength( vWorldMax - vWorldMin, flIntToFloatEpsilon );
		*ppVoxelGrid = new CVoxelGrid( vGridMin, vGridLength, voxel_smallest_node.GetInt() );

		precomputedSurfelAreas.SetCount( nTotalSurfelAreaCount );
		int nCurrentSurfelArea = 0;
		for ( int nRoom = 0; nRoom < nRoomCount; ++ nRoom )
		{
			const CVoxelGrid *pRoomVoxelGrid = pRoomVoxelGrids[nRoom].m_pVoxelGrid;
			( *ppVoxelGrid )->CopyFrom( pRoomVoxelGrid, pRoomVoxelGrids[nRoom].m_vOffset );
			
			// Amount to offset the room-relative position in order to get the level-relative position
			IntVector3D vOffset = pRoomVoxelGrids[nRoom].m_vOffset - pRoomVoxelGrid->GetLowerCorner();
			// Ignore z
			vOffset.z = 0;

			// Fix up surfel indices and merge into one big array
			// @TODO: rotation fixup will need to happen on surfel / edge directions here as well if we decide to allow rotation of pieces
			for ( int nSurfelArea = 0; nSurfelArea < pRoomVoxelGrids[nRoom].m_SurfelAreas.Count(); ++ nSurfelArea )
			{
				const CSurfelArea *pSurfelArea = &pRoomVoxelGrids[nRoom].m_SurfelAreas[nSurfelArea];
				
				precomputedSurfelAreas[nCurrentSurfelArea].SetDirection( pSurfelArea->GetDirection() );

				for ( int nSurfel = 0; nSurfel < pSurfelArea->GetSurfelCount(); ++ nSurfel )
				{
					// @TODO: fancy bit math here instead
					Surfel_t surfel = pSurfelArea->GetSurfel( nSurfel );
					IntVector3D vPosition = pRoomVoxelGrid->GetPositionFromBitIndex( surfel.m_nVoxelBitIndex ) + vOffset;
					surfel.m_nVoxelBitIndex = ( *ppVoxelGrid )->GetBitIndexFromPosition( vPosition );
					precomputedSurfelAreas[nCurrentSurfelArea].AddSurfel( surfel );
				}
				for ( int nNeighborSurfel = 0; nNeighborSurfel < pSurfelArea->GetNeighborSurfelCount(); ++ nNeighborSurfel )
				{
					SurfelEdge_t surfelEdge = pSurfelArea->GetBoundaryEdge( nNeighborSurfel );
					Surfel_t neighborSurfel = pSurfelArea->GetNeighborSurfel( nNeighborSurfel );

					IntVector3D vPosition;
					if ( neighborSurfel.IsValid() )
					{
						vPosition = pRoomVoxelGrid->GetPositionFromBitIndex( neighborSurfel.m_nVoxelBitIndex ) + vOffset;
						neighborSurfel.m_nVoxelBitIndex = ( *ppVoxelGrid )->GetBitIndexFromPosition( vPosition );
					}
					
					vPosition = pRoomVoxelGrid->GetPositionFromBitIndex( surfelEdge.m_Surfel.m_nVoxelBitIndex ) + vOffset;
					surfelEdge.m_Surfel.m_nVoxelBitIndex = ( *ppVoxelGrid )->GetBitIndexFromPosition( vPosition );
					
					precomputedSurfelAreas[nCurrentSurfelArea].AddNeighborSurfel( neighborSurfel, surfelEdge );
				}
				++ nCurrentSurfelArea;
			}
		}
	}

	delete[] pRoomVoxelGrids;
	return bSuccess;
}