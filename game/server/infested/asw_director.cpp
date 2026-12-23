//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====//
// Purpose: Alien Swarm Director.
//
//=============================================================================
#include "cbase.h"
#include "asw_director.h"
#include "asw_gamerules.h"
#include "asw_game_resource.h"
#include "asw_marine_resource.h"
#include "ai_network.h"
#include "ai_node.h"
#include "ai_networkmanager.h"
#include "missionchooser/iasw_mission_chooser.h"
#include "missionchooser/iasw_random_missions.h"
#include "collisionutils.h"
#include "asw_player.h"
#include "asw_spawner.h"
#include "world.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ASW_DIRECTOR_STIMMUSIC_SUPPRESS		120.0f

// Debugging!
ConVar asw_director_debug( "asw_director_debug", "0", FCVAR_CHEAT, "Displays director status on screen" );

extern ConVar asw_intensity_far_range;
extern ConVar asw_random_crates;
extern ConVar asw_random_weapons;
extern ConVar asw_threat_map_full;
extern ConVar asw_marine_radius_view;

ConVar asw_interval_min("asw_interval_min", "1.8f", FCVAR_CHEAT, "Director: Alien spawn interval will never go lower than this");
ConVar asw_director_threat( "asw_director_threat", "1", FCVAR_CHEAT, "Director doesn't spawn aliens when threat is low" );
ConVar asw_director_threat_threshold( "asw_director_threat_threshold", "0.3", FCVAR_CHEAT, "Director doesn't spawn aliens when threat is below this number" );
ConVar asw_director_finale_music( "asw_director_finale_music", "1", FCVAR_CHEAT, "If set, director will play special music when you reach the finale" );
ConVar asw_cells_debug( "asw_cells_debug", "0", FCVAR_CHEAT, "Draw debug cell information." );
ConVar asw_director_swarm_interval_min( "asw_director_swarm_interval_min", "100.0", FCVAR_CHEAT, "Min time between damaged aliens calling a horde." );
ConVar asw_director_swarm_interval_max( "asw_director_swarm_interval_max", "190.0", FCVAR_CHEAT, "Min time between damaged aliens calling a horde." );

CASW_Director g_ASWDirector;
CASW_Director* ASWDirector() { return &g_ASWDirector; }

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_Director::CASW_Director( void ) : CAutoGameSystemPerFrame( "CASW_Director" )
{
	m_vHullMin.x = -ASW_DIRECTOR_CELL_SIZE / 2;
	m_vHullMin.y = -ASW_DIRECTOR_CELL_SIZE / 2;
	m_vHullMin.z = 0;
	m_vHullMax.x = ASW_DIRECTOR_CELL_SIZE / 2;
	m_vHullMax.y = ASW_DIRECTOR_CELL_SIZE / 2;
	m_vHullMax.z = 64;
	m_nHoldoutType = ASW_HOLDOUT_NONE;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_Director::~CASW_Director()
{
	// Close the 
	if ( m_hLogFile != NULL )
	{
		g_pFullFileSystem->Close( m_hLogFile );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director::Init()
{
	// Initialize sub-directors.
	DirectorItem()->Init( this );
	DirectorMap()->Init( this );
	DirectorNPC()->Init( this );
	DirectorObject()->Init( this );
	DirectorSwarm()->Init( this );

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::Shutdown()
{
	// Destroy the threat map.
	if ( m_pThreatMap )
	{
		delete m_pThreatMap;
		m_pThreatMap = NULL;
	}

	DirectorItem()->Shutdown();
	DirectorMap()->Shutdown();
	DirectorNPC()->Shutdown();
	DirectorObject()->Shutdown();
	DirectorSwarm()->Shutdown();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::LevelInitPostEntity()
{
	// Don't need to initialize anything for the lobby map.
	if ( ASWGameRules()->IsLobbyMap() )
		return;

	// Initialize variables.
	m_nDirectorState = 0;
	m_flHoldoutTime = 0.0f;
	m_flFrenzyTime = 0.0f;
	m_bFirstThink = false;
	m_flNextRequestHordeTime = 0.0f;

	DirectorItem()->LevelInit();
	DirectorMap()->LevelInit();
	DirectorNPC()->LevelInit();
	DirectorObject()->LevelInit();
	DirectorSwarm()->LevelInit();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director::SendMessage( unsigned int nId, int nParam0, int nParam1 )
{
	if ( nId == ASW_DIRECTOR_MSG_REQUEST_HORDE )
	{
		if ( gpGlobals->curtime < m_flNextRequestHordeTime )
			return false;

		m_flNextRequestHordeTime = gpGlobals->curtime + RandomFloat( asw_director_swarm_interval_min.GetFloat(), asw_director_swarm_interval_max.GetFloat() );
	}

	// Send the message to all of the sub-directors.
	DirectorItem()->ReceiveMessage( nId, nParam0, nParam1 );
	DirectorMap()->ReceiveMessage( nId, nParam0, nParam1 );
	DirectorNPC()->ReceiveMessage( nId, nParam0, nParam1 );
	DirectorObject()->ReceiveMessage( nId, nParam0, nParam1 );
	DirectorSwarm()->ReceiveMessage( nId, nParam0, nParam1 );

	switch ( nId )
	{
	case ASW_DIRECTOR_MSG_HOLDOUT_START: { OnHoldoutStart( nParam0 ); break; }
	case ASW_DIRECTOR_MSG_HOLDOUT_STOP: { OnHoldoutStop(); break; }
	case ASW_DIRECTOR_MSG_HACKING_START: { OnHackingStart(); break; }
	case ASW_DIRECTOR_MSG_HACKING_STOP: { OnHackingStop(); break; }	
	case ASW_DIRECTOR_MSG_BLOCKSPAWN_START: { OnBlockSpawnStart(); break; }
	case ASW_DIRECTOR_MSG_BLOCKSPAWN_STOP: { OnBlockSpawnStop(); break; }	
	case ASW_DIRECTOR_MSG_FRENZY_START: { OnFrenzyStart( nParam0, nParam1 ); break; }
	case ASW_DIRECTOR_MSG_FRENZY_STOP: { OnFrenzyStop(); break; }	
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::OnHoldoutStart( int nParam0 )
{
	CASW_Holdout_Control *pHoldout = reinterpret_cast<CASW_Holdout_Control*>( nParam0 );
	m_nHoldoutType = pHoldout->GetHoldoutType();

	// Update the holdout time.
	float flNextStartTime = pHoldout->GetDuration();
	flNextStartTime = flNextStartTime < 0.0f ? 0.0f : flNextStartTime;
	m_flHoldoutTime = gpGlobals->curtime + flNextStartTime;

	// Were we already in a holdout state?  
	if ( InState( ASW_DIRECTOR_STATE_HOLDOUT ) )
		return;

	// Suppress Adrenaline Music and play finale song.
	if ( ASWGameRules() )
	{
		ASWGameRules()->PreventStimMusicUntil( gpGlobals->curtime + ASW_DIRECTOR_STIMMUSIC_SUPPRESS );

		if ( m_nHoldoutType == ASW_HOLDOUT_REGULAR )
		{
			ASWGameRules()->BroadcastPatchSound( "asw_song.holdout" );
		}
		else	// finale
		{
			ASWGameRules()->BroadcastSound( "asw_song.finale" );
		}
	}

	// We are in a holdout state now.
	SetState( ASW_DIRECTOR_STATE_HOLDOUT );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::OnHoldoutStop()
{
	ASWGameRules()->BroadcastStopPatchSound( "asw_song.holdout", 4.0 );		// Stop holdout song, if it is still playing.
	ASWGameRules()->BroadcastStopSound( "asw_song.finale" );				// Stop finale song, if it is still playing.

	// Force the holdout end time, in case it stop is called before the time interval has passed.
	m_flHoldoutTime = 0.0f;

	ClearState( ASW_DIRECTOR_STATE_HOLDOUT );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::OnHackingStart()
{
	SetState( ASW_DIRECTOR_STATE_HACKING );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::OnHackingStop()
{
	ClearState( ASW_DIRECTOR_STATE_HACKING );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::OnBlockSpawnStart()
{
	SetState( ASW_DIRECTOR_STATE_BLOCKSPAWN );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::OnBlockSpawnStop()
{
	ClearState( ASW_DIRECTOR_STATE_BLOCKSPAWN );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::OnFrenzyStart( int nParam0, int nParam1 )
{
	// Setup the start time.
	float flNextStartTime = static_cast<float>( nParam0 );
	flNextStartTime = flNextStartTime < 0.0f ? 0.0f : flNextStartTime;
	m_flFrenzyTime = gpGlobals->curtime + flNextStartTime;

	SetState( ASW_DIRECTOR_STATE_FRENZY );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::OnFrenzyStop()
{
	// Force the frenzy end time, in case it stop is called before the time interval has passed.
	m_flFrenzyTime = 0.0f;

	ClearState( ASW_DIRECTOR_STATE_FRENZY );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::FirstThink()
{
	VPROF( "CASW_Director::FirstThink" );

	// Create the threat map.
	m_pThreatMap = new CASW_Threat_Map;
	if ( m_pThreatMap )
	{
		m_pThreatMap->InitThreatMap();
	}

	// Create cells.
	CreateCells();

	DirectorItem()->FirstThink();
	DirectorMap()->FirstThink();
	DirectorNPC()->FirstThink();
	DirectorObject()->FirstThink();
	DirectorSwarm()->FirstThink();

	m_bFirstThink = true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::FrameUpdatePreEntityThink()
{
	// Sub-directors pre update.
	DirectorItem()->DirectorPreFrameUpdate();
	DirectorMap()->DirectorPreFrameUpdate();
	DirectorNPC()->DirectorPreFrameUpdate();
	DirectorObject()->DirectorPreFrameUpdate();
	DirectorSwarm()->DirectorPreFrameUpdate();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::FrameUpdatePostEntityThink()
{
	VPROF_BUDGET( "CASW_Director::FrameUpdatePostEntityThink()", VPROF_BUDGETGROUP_NPCS );

	// Only think when we're in game.
	if ( !ASWGameRules() || ASWGameRules()->GetGameState() != ASW_GS_INGAME )
		return;

	// Verify the network manager is initialized.
	if ( !g_pAINetworkManager->IsInitialized() )
		return;

	// Some things (like the threat map) have to happen post LevelInitPostEntity so.....
	if ( !m_bFirstThink )
	{
		FirstThink();
	}

	// Update the threat map.
	if ( m_pThreatMap )
	{
		VPROF( "m_pThreatMap->Update" );

		m_pThreatMap->Update();
	}
	
	// Sub-directors update. 
	// (put each in its own vprof scope so we can track them individually, and I did this here 
	//  so it's harder to forget to vprof up a new director system when added.)
	{ VPROF("DirectorItem()->DirectorFrameUpdate()");	DirectorItem()->DirectorFrameUpdate();		}
	{ VPROF("DirectorMap()->DirectorFrameUpdate()");	DirectorMap()->DirectorFrameUpdate();		}
	{ VPROF("DirectorNPC()->DirectorFrameUpdate()");	DirectorNPC()->DirectorFrameUpdate();		}
	{ VPROF("DirectorObject()->DirectorFrameUpdate()");	DirectorObject()->DirectorFrameUpdate();	}
	{ VPROF("DirectorSwarm()->DirectorFrameUpdate()");	DirectorSwarm()->DirectorFrameUpdate();		}

	// Update the timers.
	UpdateTimers();

	if ( asw_cells_debug.GetInt() > 0 )
	{
		DrawDebugCells();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::UpdateTimers()
{
	VPROF("CASW_Director::UpdateTimers");
	// Holdout.
	if ( m_flHoldoutTime > gpGlobals->curtime )
	{
		SendMessage( ASW_DIRECTOR_MSG_HOLDOUT_STOP );
	}

	// Frenzy.
	if ( m_flFrenzyTime > gpGlobals->curtime )
	{
		SendMessage( ASW_DIRECTOR_MSG_FRENZY_STOP );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director::CreateCells()
{
	VPROF( "CASW_Director::CreateCells" );

	// Get a valid mission chooser.
	if ( !missionchooser || !missionchooser->RandomMissions() )
		return false;

	// Get the map bounds.
	Vector vecWorldMins, vecWorldMaxs;

	IASW_Random_Missions *pRandomMissions = missionchooser->RandomMissions();
	if ( !pRandomMissions->ValidMapLayout() )
	{
		CWorld *world = dynamic_cast< CWorld * >( CBaseEntity::Instance( INDEXENT( 0 ) ) );
		if ( !world )
		{
			return false;
		}

		world->GetWorldBounds( vecWorldMins, vecWorldMaxs );
	}
	else
	{
		pRandomMissions->GetMapBounds( &vecWorldMins, &vecWorldMaxs );
	}

	// Find the starting and ending points for the cells.
	for ( int iAxis = 0; iAxis < 2; ++iAxis )
	{
		int nStepMin = static_cast<int>( fabs( vecWorldMins[iAxis] ) * ASW_DIRECTOR_OO_CELL_SIZE );
		m_vecCellMin[iAxis] = ( vecWorldMins[iAxis] < 0.0f ) ? -( ASW_DIRECTOR_CELL_SIZE * ( nStepMin + 1 ) ) : ( ASW_DIRECTOR_CELL_SIZE * ( nStepMin - 1 ) );

		int nStepMax = static_cast<int>( fabs( vecWorldMaxs[iAxis] ) * ASW_DIRECTOR_OO_CELL_SIZE );
		m_vecCellMax[iAxis] = ( vecWorldMaxs[iAxis] < 0.0f ) ? -( ASW_DIRECTOR_CELL_SIZE * ( nStepMax - 1 ) ) : ( ASW_DIRECTOR_CELL_SIZE * ( nStepMax + 1 ) );
	}

	// The number of cells in width and height encompassing the map.
	m_nCellWidth = static_cast<int>( ( m_vecCellMax.x - m_vecCellMin.x ) * ASW_DIRECTOR_OO_CELL_SIZE );
	m_nCellHeight = static_cast<int>( ( m_vecCellMax.y - m_vecCellMin.y ) * ASW_DIRECTOR_OO_CELL_SIZE );

	// Allocate cells and initialize.
	int nCellCount = ( m_nCellWidth * m_nCellHeight );
	m_aCells.Purge();
	m_aCells.SetCount( nCellCount );
	for ( int iCell = 0; iCell < nCellCount; ++iCell )
	{
		m_aCells[iCell] = NULL;
	}

	// Populate the cells.
	PopulateCellsSpawnLocations( vecWorldMins, vecWorldMaxs );
	PopulateCellsSpawners( vecWorldMins, vecWorldMaxs );
//	PopulatePassableCells( vecWorldMins, vecWorldMaxs );
	if ( pRandomMissions->ValidMapLayout() )
	{
		PopulateCellsRooms();
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::PopulateCellsSpawnLocations( const Vector &vecWorldMins, const Vector &vecWorldMaxs )
{
	// Do we have a valid AI network?
	if ( !g_pBigAINet )
		return;

	// Use any hull for now.  We only check the x,y values anyway.
	int iHull = HULL_MEDIUMBIG;

	// Find all ground nodes.
	int nNodeCount = g_pBigAINet->NumNodes();
	for ( int iNode = 0; iNode < nNodeCount; ++iNode )
	{
		CAI_Node *pNode = g_pBigAINet->GetNode( iNode );
		if ( !pNode || pNode->GetType() != NODE_GROUND )
			continue;

		// Get the position of the node.
		Vector vecNodePos = pNode->GetPosition( iHull );
		vecNodePos.z = 0.0f;

		// Check to see if the node is inside the world bounds.
		if ( !IsPointInBox( vecNodePos, vecWorldMins, vecWorldMaxs ) )
			continue;

		CASW_Spawn_Location spawnLocation;
		spawnLocation.SetNode( pNode, HULL_MEDIUMBIG );
		if ( spawnLocation.IsValidSpawnLocation() )
		{
			ASWCellData_t *pCell = AllocateCellAtPosition( vecNodePos );
			if ( !pCell )
			{
				Msg( "Warning: Cannot find or create a Director Cell(Spawn Locations)!\n" );
				continue;
			}

			pCell->m_aSpawnLocations.AddToTail( spawnLocation );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::PopulateCellsSpawners( const Vector &vecWorldMins, const Vector &vecWorldMaxs )
{
	for ( int nSpawner = 0; nSpawner < ISpawnerAutoList::AutoList().Count(); ++nSpawner )
	{
		CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ nSpawner ] );			
		if ( pSpawner )
		{
			// Get the position of the node.
			Vector vecPos = pSpawner->GetAbsOrigin();
			vecPos.z = 0.0f;

			// Check to see if the node is inside the world bounds.
			if ( !IsPointInBox( vecPos, vecWorldMins, vecWorldMaxs ) )
				continue;

			ASWCellData_t *pCell = AllocateCellAtPosition( vecPos );
			if ( !pCell )
			{
				Msg( "Warning: Cannot find or create a Director Cell(Spawners)!\n" );
				continue;
			}

			if ( !pSpawner->IsEggSpawner() )
			{
				pCell->m_aSpawners.AddToTail( pSpawner );
			}
		}
	}
}

void CASW_Director::FloodFill_r( Vector vPosition )
{
	int				nIndex = GetCellIndexAtPosition( vPosition );
	Vector			vCenter;
	int				nX, nY;
	int				nStartX, nEndX;

	nX = nY = 0;
	GetCellOffsets( nIndex, nX, nY );
	GetCellCenter( nIndex, vCenter );

	vCenter.z = vPosition.z;

	ASWCellData_t	*pCell = GetCell( nIndex );

	if ( pCell && ( pCell->m_Flags & ASW_CELL_FLAG_PASSABLE ) == ASW_CELL_FLAG_PASSABLE )
	{
		return;
	}

	nStartX = nEndX = nX;

	Vector vCurrent = vCenter;
	while( 1 )
	{
		Vector vNext = vCurrent;
		vNext.x -= ASW_DIRECTOR_CELL_SIZE;

		trace_t tr;
		UTIL_TraceHull( vCurrent, vNext, m_vHullMin, m_vHullMax, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );

		if ( tr.fraction == 1.0f )
		{
			Msg( "Marked: %d: %g, %g, %g\n", nStartX, vCurrent.x, vCurrent.y, vCurrent.z );
			pCell = AllocateCellAtPosition( vCurrent );
			pCell->m_Flags |= ASW_CELL_FLAG_PASSABLE;
			vCurrent = vNext;
			nStartX--;
			Msg( "Marked: %d: %g, %g, %g\n", nStartX, vCurrent.x, vCurrent.y, vCurrent.z );
			pCell = AllocateCellAtPosition( vCurrent );
			pCell->m_Flags |= ASW_CELL_FLAG_PASSABLE;
		}
		else
		{
			break;
		}
	}

	vCurrent = vCenter;
	while( 1 )
	{
		Vector vNext = vCurrent;
		vNext.x += ASW_DIRECTOR_CELL_SIZE;

		trace_t tr;
		UTIL_TraceHull( vCurrent, vNext, m_vHullMin, m_vHullMax, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );

		if ( tr.fraction == 1.0f )
		{
			Msg( "Marked: %d: %g, %g, %g\n", nEndX, vCurrent.x, vCurrent.y, vCurrent.z );
			pCell = AllocateCellAtPosition( vCurrent );
			pCell->m_Flags |= ASW_CELL_FLAG_PASSABLE;
			vCurrent = vNext;
			nEndX++;
			Msg( "Marked: %d: %g, %g, %g\n", nEndX, vCurrent.x, vCurrent.y, vCurrent.z );
			pCell = AllocateCellAtPosition( vCurrent );
			pCell->m_Flags |= ASW_CELL_FLAG_PASSABLE;
		}
		else
		{
			break;
		}
	}

	vCurrent = vCenter;
	vCurrent.x -= ( nX - nStartX ) * ASW_DIRECTOR_CELL_SIZE;
	bool bFoundUp = false;
	bool bFoundDown = false;
	Vector vNext;
	trace_t tr;

	for( nX = nStartX; nX <= nEndX; nX++ )
	{
		vNext = vCurrent;
		vNext.y += ASW_DIRECTOR_CELL_SIZE;

		UTIL_TraceHull( vCurrent, vNext, m_vHullMin, m_vHullMax, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );

		if ( tr.fraction == 1.0f )
		{
			bFoundUp = true;
		}
		else
		{
			if ( bFoundUp )
			{
				pCell = AllocateCellAtPosition( vCurrent );
				pCell->m_Flags |= ASW_CELL_FLAG_PASSABLE;

				Vector vTest = vCurrent;
				vTest.y += ASW_DIRECTOR_CELL_SIZE;
				vTest.x -= ASW_DIRECTOR_CELL_SIZE;
				FloodFill_r( vTest );
				bFoundUp = false;
			}
		}

		vNext = vCurrent;
		vNext.y -= ASW_DIRECTOR_CELL_SIZE;

		UTIL_TraceHull( vCurrent, vNext, m_vHullMin, m_vHullMax, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );

		if ( tr.fraction == 1.0f )
		{
			bFoundDown = true;
		}
		else
		{
			if ( bFoundDown )
			{
				pCell = AllocateCellAtPosition( vCurrent );
				pCell->m_Flags |= ASW_CELL_FLAG_PASSABLE;

				Vector vTest = vCurrent;
				vTest.y -= ASW_DIRECTOR_CELL_SIZE;
				vTest.x -= ASW_DIRECTOR_CELL_SIZE;
				FloodFill_r( vTest );
				bFoundDown = false;
			}
		}

		vCurrent.x += ASW_DIRECTOR_CELL_SIZE;
	}

	if ( bFoundUp || bFoundDown )
	{
		vCurrent.x -= ASW_DIRECTOR_CELL_SIZE;
		pCell = AllocateCellAtPosition( vCurrent );
		pCell->m_Flags |= ASW_CELL_FLAG_PASSABLE;
	}

	if ( bFoundUp )
	{
		Vector vTest = vCurrent;
		vTest.y += ASW_DIRECTOR_CELL_SIZE;
		FloodFill_r( vTest );
		bFoundUp = false;
	}

	if ( bFoundDown )
	{
		pCell = AllocateCellAtPosition( vCurrent );
		pCell->m_Flags |= ASW_CELL_FLAG_PASSABLE;

		Vector vTest = vCurrent;
		vTest.y -= ASW_DIRECTOR_CELL_SIZE;
		FloodFill_r( vTest );
		bFoundDown = false;
	}
}

void CASW_Director::PopulatePassableCells( const Vector &vecWorldMins, const Vector &vecWorldMaxs )
{
	// Do we have a valid AI network?
	if ( !g_pBigAINet )
		return;

	// Use any hull for now.  We only check the x,y values anyway.
	int iHull = HULL_MEDIUMBIG;

	// Find all ground nodes.
	int nNodeCount = g_pBigAINet->NumNodes();
	for ( int iNode = 0; iNode < nNodeCount; ++iNode )
	{
		CAI_Node *pNode = g_pBigAINet->GetNode( iNode );
		if ( !pNode || pNode->GetType() != NODE_GROUND )
			continue;

		// Get the position of the node.
		Vector vecNodePos = pNode->GetPosition( iHull );

		// Check to see if the node is inside the world bounds.
		if ( !IsPointInBox( vecNodePos, vecWorldMins, vecWorldMaxs ) )
			continue;

		FloodFill_r( vecNodePos );
#if 0
		int				nIndex = GetCellIndexAtPosition( vecNodePos );
		ASWCellData_t	*pCell = AllocateCellAtPosition( vecNodePos );
		if ( !pCell )
		{
			Msg( "Warning: Cannot find or create a Director Cell(AINodes)!\n" );
			continue;
		}

		FloodFill_r

		Vector	vStart;
		GetCellCenter( nIndex, vStart );

		vStart.z = vecNodePos.z;

		Vector vEnd = vStart;
		vEnd.x += ASW_DIRECTOR_CELL_SIZE;

		trace_t tr;
		UTIL_TraceHull( vStart, vEnd, vHullMin, vHullMax, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );

		pCell->m_Flags |= ASW_CELL_FLAG_PASSABLE;

		pCell = AllocateCellAtPosition( vEnd );
		if ( pCell )
		{
			pCell->m_Flags |= ASW_CELL_FLAG_PASSABLE;
		}
#endif
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::PopulateCellsRooms()
{
	// Make sure we have a game resource.
	CASW_Game_Resource *pGameResource = ASWGameResource();
	if ( !pGameResource )
		return;

	// Make sure we are in a random mission.
	if ( !missionchooser || !missionchooser->RandomMissions() )
		return;

	// For each room, find all the nodes the it resides in.
	int nRoomCount = missionchooser->RandomMissions()->GetNumRooms();
	for ( int iRoom = 0; iRoom < nRoomCount; ++iRoom )
	{
		IASW_Room_Details *pRoom = missionchooser->RandomMissions()->GetRoomDetails( iRoom );
		if ( !pRoom )
			continue;

		// Get the room min/max.
		Vector vecRoomMin, vecRoomMax;
		pRoom->GetWorldBounds( &vecRoomMin, &vecRoomMax );

		int nStartX = static_cast<int>( ( vecRoomMin.x + -m_vecCellMin.x ) * ASW_DIRECTOR_OO_CELL_SIZE );
		int nStartY = static_cast<int>( ( vecRoomMin.y + -m_vecCellMin.y ) * ASW_DIRECTOR_OO_CELL_SIZE );
		int nEndX = static_cast<int>( ( vecRoomMax.x + -m_vecCellMin.x ) * ASW_DIRECTOR_OO_CELL_SIZE );
		int nEndY = static_cast<int>( ( vecRoomMax.y + -m_vecCellMin.y )* ASW_DIRECTOR_OO_CELL_SIZE );

		for ( int iNodeY = nStartY; iNodeY <= nEndY; ++iNodeY )
		{
			for ( int iNodeX = nStartX; iNodeX <= nEndX; ++iNodeX )
			{
				ASWCellData_t *pCell = AllocateCell( iNodeX, iNodeY );
				if ( !pCell )
				{
					Msg( "Warning: Cannot find or create a Director Cell!\n" );
					continue;
				}

				pCell->m_aRooms.AddToTail( pRoom );
			}
		}
	}	
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
ASWCellData_t *CASW_Director::GetCell( int nCellIndex )
{
	return m_aCells[nCellIndex];
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
ASWCellData_t *CASW_Director::GetCell( int nX, int nY )
{
	int nCellIndex = GetCellIndex( nX, nY );
	return m_aCells[nCellIndex];
}


void CASW_Director::GetCellOffsets( int nCellIndex, int &nX, int nY )
{
	nX = ( nCellIndex / m_nCellWidth );
	nY = ( nCellIndex % m_nCellWidth );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
ASWCellData_t *CASW_Director::GetCellAtPosition( const Vector &vecPos )
{
	int nX = static_cast<int>( ( vecPos.x + -m_vecCellMin.x ) * ASW_DIRECTOR_OO_CELL_SIZE );
	int nY = static_cast<int>( ( vecPos.y + -m_vecCellMin.y ) * ASW_DIRECTOR_OO_CELL_SIZE );
	return GetCell( nX, nY );
}


int CASW_Director::GetCellIndex( ASWCellData_t *pCell )
{
	return m_aCells.Find( pCell );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CASW_Director::GetCellIndexAtPosition( const Vector &vecPos )
{
	int nX = static_cast<int>( ( vecPos.x + -m_vecCellMin.x ) * ASW_DIRECTOR_OO_CELL_SIZE );
	int nY = static_cast<int>( ( vecPos.y + -m_vecCellMin.y ) * ASW_DIRECTOR_OO_CELL_SIZE );
	Assert( nX >= 0 && nX < m_nCellWidth );
	Assert( nY >= 0 && nY < m_nCellHeight );
	return GetCellIndex( nX, nY );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
ASWCellData_t *CASW_Director::AllocateCell( int nX, int nY )
{
	int nCellIndex = GetCellIndex( nX, nY );
	Assert( nCellIndex >= 0 && nCellIndex < GetCellCount() );

	// Just return the cell if it exists.
	if ( m_aCells[nCellIndex] )
		return m_aCells[nCellIndex];

	// Create a new cell.
	ASWCellData_t *pCell = new ASWCellData_t;
	if ( pCell )
	{
		m_aCells[nCellIndex] = pCell;

		pCell->m_nIndex = nCellIndex;
		// check if cell is in free space?
		//trace_t tr;
		//UTIL_TraceHull( vCurrent, vNext, m_vHullMin, m_vHullMax, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );

		return m_aCells[nCellIndex];
	}

	return pCell;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
ASWCellData_t *CASW_Director::AllocateCellAtPosition( const Vector &vecPos )
{
	// Find the location of the cell to create.
	int nX = static_cast<int>( ( vecPos.x + -m_vecCellMin.x ) * ASW_DIRECTOR_OO_CELL_SIZE );
	int nY = static_cast<int>( ( vecPos.y + -m_vecCellMin.y ) * ASW_DIRECTOR_OO_CELL_SIZE );
	return AllocateCell( nX, nY );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::GetCellMinAndMax( int nX, int nY, Vector &vecMin, Vector &vecMax )
{
	vecMin.Init( m_vecCellMin.x + ( nX * ASW_DIRECTOR_CELL_SIZE ), m_vecCellMin.y + ( nY * ASW_DIRECTOR_CELL_SIZE ) );
	vecMax = vecMin;
	vecMax.x += ASW_DIRECTOR_CELL_SIZE;
	vecMax.y += ASW_DIRECTOR_CELL_SIZE;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::GetCellMinAndMax( int nCellIndex, Vector &vecMin, Vector &vecMax )
{
	int nY = nCellIndex / m_nCellWidth;
	int nX = nCellIndex % m_nCellWidth;
	return GetCellMinAndMax( nX, nY, vecMin, vecMax );
}


void CASW_Director::GetCellCenter( int nCellIndex, Vector &vecCenter )
{
	int nY = nCellIndex / m_nCellWidth;
	int nX = nCellIndex % m_nCellWidth;

	vecCenter.Init( m_vecCellMin.x + ( nX * ASW_DIRECTOR_CELL_SIZE ) + ( ASW_DIRECTOR_CELL_SIZE / 2 ), m_vecCellMin.y + ( nY * ASW_DIRECTOR_CELL_SIZE ) + ( ASW_DIRECTOR_CELL_SIZE / 2 ) );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::DrawDebugCells()
{
	int nCount = 0;

	int nCellCount = GetCellCount();
	for ( int iCell = 0; iCell < nCellCount; ++iCell )
	{
		ASWCellData_t *pCell = GetCell( iCell );
		if ( !pCell )
			continue;

		if ( nCount > 1024 )
			return;

		color32 color;
		if ( asw_cells_debug.GetInt() == 1 )
		{
			// Does this cell contain a room value.
			if ( pCell->m_aRooms.Count() == 0 )
				continue;

			color.r = 0;
			color.g = 128;
			color.b = 128;
			color.a = 255;
		}
		else if ( asw_cells_debug.GetInt() == 2 )
		{
			// Does this cell contain a spawn location value.
			if ( pCell->m_aSpawnLocations.Count() == 0 )
				continue;

			color.r = 128;
			color.g = 128;
			color.b = 0;
			color.a = 255;
		}
		else if ( asw_cells_debug.GetInt() == 3 )
		{
			// Does this cell contain an ai node value.
			if ( pCell->m_aFixedNPCList.Count() == 0 )
				continue;

			color.r = 128;
			color.g = 0;
			color.b = 128;
			color.a = 255;
		}
		else if ( asw_cells_debug.GetInt() == 4 )
		{
			// Does this cell contain an ai node value.
			if ( ( pCell->m_Flags & ASW_CELL_FLAG_PASSABLE ) != ASW_CELL_FLAG_PASSABLE )
			{
				continue;
			}

			color.r = 0;
			color.g = 0;
			color.b = 128;
			color.a = 255;
		}

		DrawCell( iCell, color );
		++nCount;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director::DrawCell( int iCell, color32 &color )
{
	Vector vecMin, vecMax;
	GetCellMinAndMax( iCell, vecMin, vecMax );
	vecMin.z = 0.0f;
	vecMax.z = 256.0f;

	// Outline the box.
	NDebugOverlay::Line( Vector( vecMin.x, vecMin.y, vecMin.z ), Vector( vecMax.x, vecMin.y, vecMin.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMin.x, vecMin.y, vecMin.z ), Vector( vecMin.x, vecMax.y, vecMin.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMax.x, vecMin.y, vecMin.z ), Vector( vecMax.x, vecMax.y, vecMin.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMin.x, vecMax.y, vecMin.z ), Vector( vecMax.x, vecMax.y, vecMin.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMin.x, vecMin.y, vecMax.z ), Vector( vecMax.x, vecMin.y, vecMax.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMin.x, vecMin.y, vecMax.z ), Vector( vecMin.x, vecMax.y, vecMax.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMax.x, vecMin.y, vecMax.z ), Vector( vecMax.x, vecMax.y, vecMax.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMin.x, vecMax.y, vecMax.z ), Vector( vecMax.x, vecMax.y, vecMax.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMin.x, vecMin.y, vecMin.z ), Vector( vecMin.x, vecMin.y, vecMax.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMax.x, vecMin.y, vecMin.z ), Vector( vecMax.x, vecMin.y, vecMax.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMin.x, vecMax.y, vecMin.z ), Vector( vecMin.x, vecMax.y, vecMax.z ), color.r, color.g, color.b, 150, 0.0f );
	NDebugOverlay::Line( Vector( vecMax.x, vecMax.y, vecMin.z ), Vector( vecMax.x, vecMax.y, vecMax.z ), color.r, color.g, color.b, 150, 0.0f );

	// Draw the box.
	Vector vecBoxCenter = ( vecMax + vecMin ) * 0.5f;
	vecBoxCenter.z = 0.0f;
	float flHalfCell = ASW_DIRECTOR_CELL_SIZE * 0.5f;
	NDebugOverlay::Box( vecBoxCenter, Vector( -flHalfCell, -flHalfCell, 0.0f ), Vector( flHalfCell, flHalfCell, 256.0f ), color.r, color.g, color.b, 50, 0.0f );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CASW_Director::NPCInViewCount()
{
	if ( !ASWGameResource() )
		return 0;

	++m_nViewTestCount;

	int nCount = 0;
	int iMarineResources = ASWGameResource()->GetMaxMarineResources();
	for ( int iMarine = 0; iMarine < iMarineResources; iMarine++ )	
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( iMarine );
		if ( !pMR )
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if ( !pMarine )
			continue;

		// Go through the NPC list and count all NPCs in the players view.
		int nTotalNPCCount = GetNPCListCount();
		for ( int iNPC = 0; iNPC < nTotalNPCCount; ++iNPC )
		{
			CASW_Alien *pNPC = GetNPCFromList( iNPC );
			if ( !pNPC )
				continue;

			// Already been counted!
			if ( pNPC->IsInView( m_nViewTestCount ) )
				continue;

			// Test.
			float flViewRadius = asw_marine_radius_view.GetFloat();
			if ( pMarine->GetCommander() )
			{
				flViewRadius = pMarine->GetCommander()->GetViewRadius();
			}
			float flViewRadiusSqr = flViewRadius * flViewRadius;
			Vector vecDelta = pMarine->GetAbsOrigin() - pNPC->GetAbsOrigin();
			if ( vecDelta.Length2DSqr() < flViewRadiusSqr )
			{
				pNPC->SetInView( m_nViewTestCount );
				++nCount;
			}
		}
	}

	return nCount;
}


//-----------------------------------------------------------------------------
// Purpose: Logging director information.
//-----------------------------------------------------------------------------
void CASW_Director::DebugLog( int nLevel, const char *fmt, ... )
{
	// Create file.
	if ( m_hLogFile == NULL )
	{
		m_hLogFile = g_pFullFileSystem->Open( "director.txt", "wt", "LOGDIR" );
	}

	// Make sure we have a valid file to write to.
	if ( m_hLogFile == NULL )
		return;

	// Buffer to write into.
	CUtlBuffer buf( 0, 0, CUtlBuffer::TEXT_BUFFER );

	va_list argptr;
	va_start( argptr, fmt );

	while ( nLevel-- > 0 )
	{
		buf.Printf( "  " );
	}

	buf.VaPrintf( fmt, argptr );
	va_end( argptr );

	g_pFullFileSystem->Write( buf.Base(), buf.TellPut(), m_hLogFile );
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
static void ASW_Director_SwarmTest( const CCommand &args )
{
	if ( args.ArgC() == 2 )
	{
		ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_SWARMER_TEST, ( int )args[ 1 ] );
	}
	else if ( args.ArgC() == 3 )
	{
		ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_SWARMER_TEST, ( int )args[ 1 ], atoi( args[ 2 ] ) );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
static void ASW_Director_SwarmReload( const CCommand &args )
{
	ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_SWARMER_RELOAD, ( int )args[ 1 ] );
}


static ConCommand asw_director_swarmtest("asw_director_swarmtest", ASW_Director_SwarmTest, "Creates a test swarm.", FCVAR_GAMEDLL | FCVAR_CHEAT);
static ConCommand asw_director_swarmreload("asw_director_swarmreload", ASW_Director_SwarmReload, "Reloads all swarm files.", FCVAR_GAMEDLL | FCVAR_CHEAT);


