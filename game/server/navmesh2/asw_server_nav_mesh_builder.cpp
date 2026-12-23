//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Runtime interface from Server DLL to nav mesh building routines.
//
//===============================================================================

#include "cbase.h"

#include "asw_server_nav_mesh_builder.h"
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
#include "asw_player.h"
#include "asw_marine.h"

// @TODO: compute z bounds properly.
// Heights should reasonably be in the +/- 512 range for now.  Also, offset by +2 to avoid missing surfaces perfectly aligned to the grid
static const int MIN_ROOM_Z_VALUE = 800.0f;
static const int MAX_ROOM_Z_VALUE = 1200.0f;

extern ConVar voxel_smallest_node;
extern ConVar voxel_render_time;
ConVar voxel_block_size( "voxel_block_size", "1024", FCVAR_CHEAT, "Block size for voxelizing level in chunks" );

CASW_ServerNavMeshBuilder g_ServerNavMeshBuilder( "ASWServerNavMeshBuilder" );



CASW_ServerNavMeshBuilder::CASW_ServerNavMeshBuilder( char const *name ) : CServerNavMeshBuilder( name )
{
	m_vecFollowSpotsSrc = vec3_origin;
	m_nAreaIndex = 0;
	m_bFindingFollowSpots = false;
	
	m_iHeatMapGrades = 200;
	m_flGradesMinusOne = (float)( m_iHeatMapGrades - 1 );

	m_pHeatMapColors = new Color[ m_iHeatMapGrades ];
	for ( int i = 0; i < m_iHeatMapGrades; ++i )
	{
		float flValue = (float)i / m_flGradesMinusOne;
		
		if ( flValue < 0.33f )			// red for lowest areas
		{
			m_pHeatMapColors[ i ].SetColor( ( flValue / 0.33f ) * 255, 0, 0, 255 );
		}
		else if ( flValue < 0.66f )		// yellow for mid range
		{
			m_pHeatMapColors[ i ].SetColor( 255, ( ( flValue - 0.33f ) / 0.33f ) * 255, 0, 255 );
		}
		else							// white for best
		{
			m_pHeatMapColors[ i ].SetColor( 255, 255, ( ( flValue - 0.66f ) / 0.33f ) * 255, 255 );
		}
	}
}

CASW_ServerNavMeshBuilder::~CASW_ServerNavMeshBuilder()
{
	delete[] m_pHeatMapColors;
}

void CASW_ServerNavMeshBuilder::StartPrecomputingVoxelData()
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
#ifdef ONE_BIG_GRID
	m_pVoxelizer = new CVoxelizer( vWorldMin, vWorldMax, voxel_smallest_node.GetFloat() );
#else
	// divide level up into blocks and put their voxelizers in the queue
	Vector vCurMin = vWorldMin;
	Vector vCurMax = vWorldMax;
	m_nCurrentBlock = 0;

	while ( vCurMin.y < vWorldMax.y )
	{
		vCurMax.y = vCurMin.y + voxel_block_size.GetFloat();
		vCurMax.y = MIN( vCurMax.y, vWorldMax.y );
		while ( vCurMin.x < vWorldMax.x )
		{
			vCurMax.x = vCurMin.x + voxel_block_size.GetFloat();
			vCurMax.x = MIN( vCurMax.x, vWorldMax.x );

			Vector vResult;
			if ( GetNodeWithinBounds( vCurMin, vCurMax,&vResult ) )			// only add voxelizer to the queue if there's a valid seed point within the bounds
			{
				CVoxelizer *pVoxelizer = new CVoxelizer( vCurMin, vCurMax, voxel_smallest_node.GetFloat() );
				m_VoxelizerQueue.AddToTail( pVoxelizer );
			}

			vCurMin.x += voxel_block_size.GetFloat();
		}
		vCurMin.y += voxel_block_size.GetFloat();
		vCurMin.x = vWorldMin.x;
	}	

	ProcessVoxelizerQueue();
#endif
}

void CASW_ServerNavMeshBuilder::ProcessVoxelizerQueue()
{
	if ( m_VoxelizerQueue.Count() > 0 )
	{
		if ( m_pVoxelizer )
		{
			delete m_pVoxelizer;
		}
		Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Processing next block on the voxelizer queue. Current block is %d. %d remain.\n", m_nCurrentBlock, m_VoxelizerQueue.Count() );
		m_pVoxelizer = m_VoxelizerQueue[ 0 ];
		m_VoxelizerQueue.Remove( 0 );

		m_State = BUILDER_VOXELIZING;
	}
	else
	{
		m_State = BUILDER_IDLE;
		Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Done precomputing voxel data.\n" );
	}
}

void CASW_ServerNavMeshBuilder::OnFailedToSeedAreaSampler()
{
	Log_Warning( LOG_SERVER_NAV_MESH_BUILDER, "Failed to seed voxel area sampler.\n");
	
	ProcessVoxelizerQueue();
}

void CASW_ServerNavMeshBuilder::OnFinishedAreaSampling( bool bUsingPrecomputedData )
{
	if ( !bUsingPrecomputedData )
	{
		char navFilename[MAX_PATH];

#ifdef ONE_BIG_GRID
		Q_snprintf( navFilename, _countof( navFilename ), "maps\\%s_%d", STRING( gpGlobals->mapname ), voxel_smallest_node.GetInt() );
#else
		Q_snprintf( navFilename, _countof( navFilename ), "maps\\%s_%d_%d", STRING( gpGlobals->mapname ), voxel_smallest_node.GetInt(), m_nCurrentBlock );
#endif
		Q_SetExtension( navFilename, "nav", MAX_PATH );

		CUtlStreamBuffer buffer( navFilename, "GAME" );
		m_pVoxelGrid->SaveToBuffer( &buffer );
		buffer.PutInt( m_pVoxelAreaSampler->GetAreaCount() );
		for ( int i = 0; i < m_pVoxelAreaSampler->GetAreaCount(); ++ i )
		{
			m_pVoxelAreaSampler->GetArea( i )->SaveToBuffer( &buffer );
		}

#if !defined( ONE_BIG_GRID )
		m_nCurrentBlock++;

		ProcessVoxelizerQueue();
#endif
	}

	if ( bUsingPrecomputedData )
	{
		m_State = BUILDER_CREATE_NAV_MESH;
		Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Done area sampling, building nav mesh from sampled areas.\n" );
	}
}


bool CASW_ServerNavMeshBuilder::GetMapBounds( Vector *pMin, Vector *pMax )
{
	*pMin = Vector( 0, 0, 0 );
	*pMax = Vector( 0, 0, 0 );

	if ( GetWorldEntity() )
	{
		GetWorldEntity()->GetWorldBounds( *pMin, *pMax );

		// @TODO: compute z bounds properly.
		pMin->z = MIN_ROOM_Z_VALUE;
		pMax->z = MAX_ROOM_Z_VALUE;

		return true;
	}
	return false;
}

bool CASW_ServerNavMeshBuilder::GetStartPosition( Vector *pStart )
{
	*pStart = Vector( 0, 0, 0 );

	if ( !m_pVoxelizer )
	{
		//Log_Warning( LOG_SERVER_NAV_MESH_BUILDER, "unable to find start position as have no voxelizer.\n" );
		/*
		CBaseEntity *pPlayerStart = gEntList.FindEntityByClassname( NULL, "info_player_start" );

		if ( pPlayerStart == NULL )
		{
			Log_Warning( LOG_SERVER_NAV_MESH_BUILDER, "No info_player_start found in level.\n" );
			return false;
		}

		*pStart = pPlayerStart->GetAbsOrigin();
		*/
		CASW_Player *pPlayer = assert_cast<CASW_Player*>( UTIL_PlayerByIndex( 1 ) );
		if ( pPlayer && pPlayer->GetMarine() )
		{
			*pStart = pPlayer->GetMarine()->GetAbsOrigin();
			return true;
		}
		return false;
	}

	Vector vMin, vMax;
	m_pVoxelizer->GetExpandedBounds( &vMin, &vMax );
	return GetNodeWithinBounds( vMin, vMax, pStart );
}

bool CASW_ServerNavMeshBuilder::LoadPrecomputedVoxelData( CVoxelGrid **ppVoxelGrid, CUtlVector< CSurfelArea > *pPrecomputedSurfelAreas )
{
	CUtlVector< CSurfelArea > &precomputedSurfelAreas = *pPrecomputedSurfelAreas;
	precomputedSurfelAreas.Purge();

#ifdef ONE_BIG_GRID
	char voxelGridFilename[MAX_PATH];
	Q_snprintf( voxelGridFilename, _countof( voxelGridFilename ), "maps\\%s_%d", STRING( gpGlobals->mapname ), voxel_smallest_node.GetInt() );
	Q_SetExtension( voxelGridFilename, "nav", MAX_PATH );
	if ( g_pFullFileSystem->FileExists( voxelGridFilename, "GAME" ) )
	{
		CUtlStreamBuffer buffer( voxelGridFilename, "GAME", CUtlBuffer::READ_ONLY );
		CVoxelGrid::LoadFromBuffer( &buffer, ppVoxelGrid );
		int nSurfelAreaCount = buffer.GetInt();
		precomputedSurfelAreas.SetCount( nSurfelAreaCount );
		for ( int i = 0; i < nSurfelAreaCount; ++ i )
		{
			precomputedSurfelAreas[i].LoadFromBuffer( &buffer );
		}
	}
	else
	{
		// .nav file doesn't exist
		return false;
	}
#else
	const float flIntToFloatEpsilon = 0.0f;
	*ppVoxelGrid = NULL;
	Vector vWorldMin, vWorldMax;
	GetMapBounds( &vWorldMin, &vWorldMax );

	struct Block_t
	{
		CVoxelGrid *m_pVoxelGrid;
		CUtlVector< CSurfelArea > m_SurfelAreas;		// Precomputed surfel areas for this block
	};

	CUtlVector<Block_t*> Blocks;
	char voxelGridFilename[MAX_PATH];
	int nTotalSurfelAreaCount = 0;

	while ( true )
	{
		Q_snprintf( voxelGridFilename, _countof( voxelGridFilename ), "maps\\%s_%d_%d", STRING( gpGlobals->mapname ), voxel_smallest_node.GetInt(), Blocks.Count() );
		Q_SetExtension( voxelGridFilename, "nav", MAX_PATH );
		
		if ( g_pFullFileSystem->FileExists( voxelGridFilename, "GAME" ) )
		{
			Block_t *pBlock = new Block_t;
			CUtlStreamBuffer buffer( voxelGridFilename, "GAME", CUtlBuffer::READ_ONLY );
			CVoxelGrid::LoadFromBuffer( &buffer, &pBlock->m_pVoxelGrid );
			int nSurfelAreaCount = buffer.GetInt();
			nTotalSurfelAreaCount += nSurfelAreaCount;
			pBlock->m_SurfelAreas.SetCount( nSurfelAreaCount );
			for ( int i = 0; i < nSurfelAreaCount; ++ i )
			{
				pBlock->m_SurfelAreas[i].LoadFromBuffer( &buffer );
			}
			Blocks.AddToTail( pBlock );
		}
		else
		{
			break;
		}
	}

	if ( Blocks.Count() > 0 )
	{
		IntVector3D vGridMin( vWorldMin, flIntToFloatEpsilon );
		IntVector3D vGridLength( vWorldMax - vWorldMin, flIntToFloatEpsilon );
		*ppVoxelGrid = new CVoxelGrid( vGridMin, vGridLength, voxel_smallest_node.GetInt() );

		precomputedSurfelAreas.SetCount( nTotalSurfelAreaCount );
		int nCurrentSurfelArea = 0;

		for ( int i = 0; i < Blocks.Count(); i++ )
		{
			CVoxelGrid *pVoxelGrid = Blocks[i]->m_pVoxelGrid;
			IntVector3D vOffset = pVoxelGrid->GetLowerCorner();		// lay blocks directly on top of the composite grid, since we're doing no shifting

			// merge voxel grid
			( *ppVoxelGrid )->CopyFrom( pVoxelGrid, vOffset );

			// Fix up surfel indices and merge into one big array
			// @TODO: rotation fixup will need to happen on surfel / edge directions here as well if we decide to allow rotation of pieces
			for ( int nSurfelArea = 0; nSurfelArea < Blocks[i]->m_SurfelAreas.Count(); ++ nSurfelArea )
			{
				const CSurfelArea *pSurfelArea = &Blocks[i]->m_SurfelAreas[nSurfelArea];

				precomputedSurfelAreas[nCurrentSurfelArea].SetDirection( pSurfelArea->GetDirection() );

				for ( int nSurfel = 0; nSurfel < pSurfelArea->GetSurfelCount(); ++ nSurfel )
				{
					// @TODO: fancy bit math here instead
					Surfel_t surfel = pSurfelArea->GetSurfel( nSurfel );
					IntVector3D vPosition = pVoxelGrid->GetPositionFromBitIndex( surfel.m_nVoxelBitIndex );// + vOffset;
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
						vPosition = pVoxelGrid->GetPositionFromBitIndex( neighborSurfel.m_nVoxelBitIndex );// + vOffset;
						neighborSurfel.m_nVoxelBitIndex = ( *ppVoxelGrid )->GetBitIndexFromPosition( vPosition );
					}

					vPosition = pVoxelGrid->GetPositionFromBitIndex( surfelEdge.m_Surfel.m_nVoxelBitIndex );// + vOffset;
					surfelEdge.m_Surfel.m_nVoxelBitIndex = ( *ppVoxelGrid )->GetBitIndexFromPosition( vPosition );

					precomputedSurfelAreas[nCurrentSurfelArea].AddNeighborSurfel( neighborSurfel, surfelEdge );
				}
				++ nCurrentSurfelArea;
			}
		}
	}
	return Blocks.Count() > 0;

#endif

	return true;
}

bool CASW_ServerNavMeshBuilder::GetNodeWithinBounds( const Vector &vMin, const Vector &vMax, Vector *pResult )
{
	// find an AI node near the center of the specified bounds
	Vector vMid;
	vMid = ( vMin + vMax ) / 2.0f;

	int nNodes = g_pBigAINet->NumNodes();
	int nBestNode = NO_NODE;
	float flClosestDistSqr = FLT_MAX;
	for ( int i = 0; i < nNodes; i++ )
	{
		Vector vecPos = g_pBigAINet->GetNodePosition( HULL_HUMAN, i );
		if ( !vecPos.WithinAABox( vMin, vMax ) )
			continue;

		float flDistSqr = vecPos.DistToSqr( vMid );
		if ( flDistSqr < flClosestDistSqr )
		{
			flClosestDistSqr = flDistSqr;
			nBestNode = i;
		}
	}

	if ( nBestNode == NO_NODE )
	{
		Log_Warning( LOG_SERVER_NAV_MESH_BUILDER, "Unable to find an AI node near our mid point.  Bounds (%f %f)->(%f %f)\n", vMin.x, vMin.y, vMax.x, vMax.y );
		return false;
	}

	*pResult = g_pBigAINet->GetNodePosition( HULL_HUMAN, nBestNode );

	Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Bounds (%f %f)->(%f %f) node (%f %f)\n", vMin.x, vMin.y, vMax.x, vMax.y, pResult->x, pResult->y );
	return true;
}

ConVar asw_follow_spot_surfel_value( "asw_follow_spot_surfel_value", "1.0" );
ConVar asw_follow_spot_distance_bonus( "asw_follow_spot_distance_bonus", "0.0" );

// follow
float CASW_ServerNavMeshBuilder::MeasureFollowSpotScore( const Vector &vecSrc, const QAngle &angFacing, bool bDrawOverlays )
{
	const float flSightRange = 525.0f;
	const float flSightRangeSqr = flSightRange * flSightRange;
	const float flViewConeDot = 0.5f;
	const bool bUseDirection = ( angFacing != vec3_angle );
	float flScore = 0.0f;	

	Vector vecForward;
	if ( bUseDirection )
	{
		AngleVectors( angFacing, &vecForward );
	}

	if ( bDrawOverlays )
	{
		NDebugOverlay::Cross( vecSrc, 30.0f, 255, 255, 0, true, voxel_render_time.GetFloat() );
		NDebugOverlay::Line( vecSrc, vecSrc + vecForward * 50.0f, 255, 128, 0, true, voxel_render_time.GetFloat() );
	}

	int nAreaCount = m_pVoxelAreaSampler->GetAreaCount();
	
	// find all upward facing surfels in range
	for ( int a = 0; a < nAreaCount; a++ )
	{
		const CSurfelArea *pArea = m_pVoxelAreaSampler->GetAreaByIndex( a );
		int nSurfels = pArea->GetSurfelCount();
		for ( int i = 0; i < nSurfels; i++ )
		{
			//  check it's a floor voxel
			Surfel_t surfel = pArea->GetSurfel( i );
			if ( surfel.GetDirection() != VD_UP )
				continue;
			
			// check it's in range
			IntVector3D vPosition = m_pVoxelGrid->GetPositionFromBitIndex( surfel.m_nVoxelBitIndex );
			Vector vecPos = vPosition.ToVector();
			
			if ( vecSrc.DistToSqr( vecPos ) > flSightRangeSqr )
				continue;

			// check view cone
			if ( bUseDirection )
			{
				Vector vecDir = ( vecPos - vecSrc ).Normalized();
				if ( vecDir.Dot( vecForward ) < flViewConeDot )
					continue;
			}

			// check for LOS
			if ( !CanSeeSurfel( vecSrc, vecPos ) )
				continue;
		
			// this is a valid surfel
			// give higher score for distant surfels
			flScore += asw_follow_spot_surfel_value.GetFloat();
			flScore += asw_follow_spot_distance_bonus.GetFloat() * ( ( vecPos - vecSrc ).Length() / flSightRange );

			if ( bDrawOverlays )
			{
				Vector vMin( -m_pVoxelGrid->GetGridPrecision(), -m_pVoxelGrid->GetGridPrecision(), -m_pVoxelGrid->GetGridPrecision() );
				Vector vMax( m_pVoxelGrid->GetGridPrecision(), m_pVoxelGrid->GetGridPrecision(), m_pVoxelGrid->GetGridPrecision() );
				debugoverlay->AddBoxOverlay( vecPos, vMin, vMax, QAngle( 0, 0, 0 ), 128, 128, 192, 16, voxel_render_time.GetFloat() );
			}
		}
	}
	return flScore;
}

bool CASW_ServerNavMeshBuilder::CanSeeSurfel( const Vector &vecSrc, const Vector &vecSurfelPos )
{
	Vector vecDest = vecSurfelPos;
	trace_t tr;

	// try tracing to spots above the surfel
	for ( int i = 1; i <= 3; i++ )
	{
		UTIL_TraceLine( vecSrc, vecSurfelPos + i * Vector( 0, 0, 25 ), MASK_SHOT_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );
		if ( tr.fraction >= 1.0f )
			return true;
	}
	return false;
}

ConVar asw_follow_spot_score_max( "asw_follow_spot_score_max", "800", FCVAR_CHEAT, "Scaling for follow spot scores" );
ConVar asw_follow_spots_radius( "asw_follow_spots_radius", "128.0f", FCVAR_CHEAT, "Follow spot radius" );
ConVar asw_follow_spots_render_time( "asw_follow_spots_render_time", "10.0f" );

void CASW_ServerNavMeshBuilder::FrameUpdatePostEntityThink()
{
	BaseClass::FrameUpdatePostEntityThink();
	
	UpdateRateNearbySurfels();
}

void CASW_ServerNavMeshBuilder::StartRatingNearbySurfels( const Vector &vecSrc )
{
	m_vecFollowSpotsSrc = vecSrc;
	m_nAreaIndex = 0;
	m_bFindingFollowSpots = true;
	m_FollowSpotResults.Purge();
}

void CASW_ServerNavMeshBuilder::UpdateRateNearbySurfels()
{
	if ( !m_bFindingFollowSpots )
		return;

	RateNearbySurfels( m_vecFollowSpotsSrc, asw_follow_spots_radius.GetFloat(), m_nAreaIndex );
	m_nAreaIndex++;
	if ( m_nAreaIndex >= m_pVoxelAreaSampler->GetAreaCount() )
	{
		m_bFindingFollowSpots = false;

		// visualize results

		// measure bounds
		float flMinScore = FLT_MAX;
		float flMaxScore = FLT_MIN;
		for ( int i = 0;i < m_FollowSpotResults.Count(); i++ )
		{
			flMinScore = MIN( flMinScore, m_FollowSpotResults[i].m_flScore );
			flMaxScore = MAX( flMaxScore, m_FollowSpotResults[i].m_flScore );
		}

		if ( flMinScore == flMaxScore )
			return;

		for ( int i = 0;i < m_FollowSpotResults.Count(); i++ )
		{
			float flNormalizedScore = ( m_FollowSpotResults[i].m_flScore - flMinScore ) / ( flMaxScore - flMinScore );

			const int nPrecision = m_pVoxelGrid->GetGridPrecision() * 0.5f;
			Vector vMin( -nPrecision, -nPrecision, -nPrecision );
			Vector vMax( nPrecision, nPrecision, nPrecision );
			Color col = m_pHeatMapColors[ (int) ( flNormalizedScore * m_flGradesMinusOne ) ];
			debugoverlay->AddBoxOverlay( m_FollowSpotResults[i].m_vecPos, vMin, vMax, QAngle( 0, 0, 0 ),
				col.r(), col.g(), col.b(), 255, asw_follow_spots_render_time.GetFloat() );
			Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Surfel score %f (%f %f %f)\n", flNormalizedScore, VectorExpand( m_FollowSpotResults[i].m_vecPos ) );
		}
	}
}

void CASW_ServerNavMeshBuilder::RateNearbySurfels( const Vector &vecSrc, float flRadius, int nAreaIndex )
{
	const float flRadiusSqr = flRadius * flRadius;

	/*
	QAngle directions[4]=
	{
		QAngle( 0, 90, 0 ),		// north
		QAngle( 0, -90, 0 ),	// south
		QAngle( 0, 0, 0 ),		// east
		QAngle( 0, 180, 0 ),	// west
	};
	*/

	// find all upward facing surfels in range
	int nAreaCount = m_pVoxelAreaSampler->GetAreaCount();
	if ( nAreaIndex >= 0 && nAreaIndex < nAreaCount )
	{
		const CSurfelArea *pArea = m_pVoxelAreaSampler->GetAreaByIndex( nAreaIndex );
		int nSurfels = pArea->GetSurfelCount();
		for ( int i = 0; i < nSurfels; i++ )
		{
			//  check it's a floor voxel
			Surfel_t surfel = pArea->GetSurfel( i );
			if ( surfel.GetDirection() != VD_UP )
				continue;

			// check it's in range
			IntVector3D vPosition = m_pVoxelGrid->GetPositionFromBitIndex( surfel.m_nVoxelBitIndex );
			Vector vecPos = vPosition.ToVector();

			if ( vecSrc.DistToSqr( vecPos ) > flRadiusSqr )
				continue;

			/*
			float flScore[4];
			float flBestScore = 0;
			int nBestDirection = 0;
			for ( int d = 0; d < 4; d++ )
			{
				flScore[d] = MeasureFollowSpotScore( vecPos + Vector( 0, 0, 55 ), directions[d] );
				if ( flScore[d] > flBestScore)
				{
					flBestScore = flScore[d];
					nBestDirection = d;
				}
			}
			*/
			float flBestScore = MeasureFollowSpotScore( vecPos + Vector( 0, 0, 55 ), vec3_angle );		// do a 360 degree check

			FollowSpotResult_t result;
			result.m_vecPos = vecPos;
			result.m_flScore = flBestScore;
			m_FollowSpotResults.AddToTail( result );
		}
	}
}

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
CON_COMMAND( asw_follow_spot_score, "Measure named marine's current pos+facing for follow spot fitness" )
{
	if ( args.ArgC() < 2 )
	{
		Msg( "Specify marine name to test current spot\n" );
		return;
	}
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( gEntList.FindEntityByName( NULL, args[1] ) );
	if ( !pMarine )
	{
		Msg( "Marine %s not found\n", args[1] );
		return;
	}

	QAngle angFacing = pMarine->ASWEyeAngles();
	Vector vecSrc = pMarine->EyePosition();

	float flScore = g_ServerNavMeshBuilder.MeasureFollowSpotScore( vecSrc, angFacing, true );
	Log_Msg( LOG_SERVER_NAV_MESH_BUILDER, "Spot score = %f\n", flScore );
}

//-----------------------------------------------------------------------------
CON_COMMAND( asw_follow_spots, "Rate spots nearby named marine for follow hold spots" )
{
	if ( args.ArgC() < 2 )
	{
		Msg( "Specify marine name to test current spot\n" );
		return;
	}
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( gEntList.FindEntityByName( NULL, args[1] ) );
	if ( !pMarine )
	{
		Msg( "Marine %s not found\n", args[1] );
		return;
	}

	Vector vecSrc = pMarine->GetAbsOrigin();
	g_ServerNavMeshBuilder.StartRatingNearbySurfels( vecSrc );
}