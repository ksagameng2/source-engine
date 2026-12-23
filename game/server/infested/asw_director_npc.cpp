//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm NPC Director
//
//=============================================================================

#include "cbase.h"
#include "asw_director.h"
#include "asw_gamerules.h"
#include "asw_alien.h"
#include "asw_spawner.h"
#include "asw_npc_group.h"
#include "missionchooser/iasw_mission_chooser.h"
#include "missionchooser/iasw_random_missions.h"
#include "ai_network.h"
#include "ai_node.h"
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_func_no_spawns.h"
#include "props.h"
#include "asw_drone_advanced.h"
#include "asw_marine_resource.h"
#include "asw_objective_escape.h"
#include "asw_util_shared.h"
#include "asw_path_utils.h"
#include "asw_trace_filter_doors.h"
#include "triggers.h"
#include "tier0/vprof.h"
#include "asw_egg.h"
#include "env_projectedtexture.h"
#include "env_ambient_light.h"
#include "asw_ai_behavior.h"
#include "asw_game_resource.h"
#include "ai_waypoint.h"
#include "asw_ai_behavior_ranged_attack.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern bool g_bAIDisabledByUser;

extern ConVar asw_director_threat;
extern ConVar asw_director_threat_threshold;
extern ConVar asw_director_debug;
extern ConVar asw_marine_radius_view;
extern ConVar asw_marine_radius_spawn;
ConVar asw_max_alien_batch("asw_max_alien_batch", "10", FCVAR_CHEAT, "Max number of aliens spawned in a horde batch" );
ConVar asw_batch_interval("asw_batch_interval", "5", FCVAR_CHEAT, "Time between successive batches spawning in the same spot");
ConVar asw_wanderer_interval("asw_wanderer_interval", "30.0", FCVAR_CHEAT, "Interval between spawning wandering aliens");
ConVar asw_wanderer_spawn_distance("asw_wanderer_spawn_distance", "512.0", FCVAR_CHEAT, "Max distance away from marines to choose spawners");
ConVar asw_holdout_wave_interval_min("asw_holdout_wave_interval_min", "5.0", FCVAR_CHEAT, "Min time between spawning waves during holdout");
ConVar asw_holdout_wave_interval_max("asw_holdout_wave_interval_max", "10.0", FCVAR_CHEAT, "Max time between spawning waves during holdout");
ConVar asw_holdout_wave_interval_change("asw_holdout_wave_interval_change", "1.0", FCVAR_CHEAT, "Amount to reduce time between spawning waves during holdout");
ConVar asw_holdout_spawn_interval("asw_holdout_spawn_interval", "0.5", FCVAR_CHEAT, "Amount of time between spawning aliens during a wave");
ConVar asw_holdout_spawn_count("asw_holdout_spawn_count", "5", FCVAR_CHEAT, "Number of aliens to spawn during a holdout wave");
ConVar asw_candidate_interval("asw_candidate_interval", "1.0", FCVAR_CHEAT, "Interval between updating candidate spawning nodes");
ConVar asw_director_spawn_npcs( "asw_director_spawn_npcs", "1", FCVAR_CHEAT, "Enable/Disable director spawning npcs." );
ConVar asw_director_spawn_dynamic_npcs( "asw_director_spawn_dynamic_npcs", "1", FCVAR_CHEAT, "Enable/Disable director spawning dynamic npcs (hordes/wanderers)." );
ConVar asw_group_interval_min( "asw_group_interval_min", "15", FCVAR_CHEAT, "Min time between group spawns." );		// 30
ConVar asw_group_interval_max( "asw_group_interval_max", "30", FCVAR_CHEAT, "Max time between group spawns." );		// 40
ConVar asw_group_finale_interval_min( "asw_group_finale_interval_min", "10", FCVAR_CHEAT, "Min time between group spawns in finale" );
ConVar asw_group_finale_interval_max( "asw_group_finale_interval_max", "15", FCVAR_CHEAT, "Max time between group spawns in finale" );
ConVar asw_group_holdout_interval_min( "asw_group_holdout_interval_min", "10", FCVAR_CHEAT, "Min time between group spawns in holdout" );
ConVar asw_group_holdout_interval_max( "asw_group_holdout_interval_max", "15", FCVAR_CHEAT, "Max time between group spawns in holdout" );
ConVar asw_horde_min_burrow_distance("asw_horde_min_burrow_distance", "500", FCVAR_CHEAT, "Minimum distance away from the marines the horde can spawn burrowed" );
ConVar asw_horde_max_burrow_distance("asw_horde_max_burrow_distance", "1200", FCVAR_CHEAT, "Minimum distance away from the marines the horde can spawn burrowed" );
ConVar asw_horde_min_distance("asw_horde_min_distance", "1000", FCVAR_CHEAT, "Minimum distance away from the marines the horde can spawn" );
ConVar asw_horde_max_distance("asw_horde_max_distance", "1500", FCVAR_CHEAT, "Maximum distance away from the marines the horde can spawn" );
ConVar asw_horde_build_up_time( "asw_horde_build_up_time", "15", FCVAR_CHEAT, "Time during which the horde build up sound is ramped up" );
ConVar asw_horde_alert_sound_delay( "asw_horde_alert_sound_delay", "4", FCVAR_CHEAT, "How much time before horde spawns to play horde sound" );
ConVar asw_horde_threat_duration_scale("asw_horde_threat_duration_scale", "0.8", FCVAR_CHEAT, "What fraction of the horde interval is kept even when at a full threat tile");
ConVar asw_horde_debug( "asw_horde_debug", "0", FCVAR_CHEAT, "Show details on active hordes" );
ConVar asw_horde_sound_max_duration( "asw_horde_sound_max_duration", "20.0", FCVAR_CHEAT, "Max duration of the horde's swarmbience sound" );
ConVar asw_interval_initial_min("asw_interval_initial_min", "5", FCVAR_CHEAT, "Director: Min time between alien spawns when first entering spawning state");
ConVar asw_interval_initial_max("asw_interval_initial_max", "8", FCVAR_CHEAT, "Director: Max time between alien spawns when first entering spawning state");
ConVar asw_interval_change_min("asw_interval_change_min", "0.9", FCVAR_CHEAT, "Director: Min scale applied to alien spawn interval each spawn");
ConVar asw_interval_change_max("asw_interval_change_max", "0.95", FCVAR_CHEAT, "Director: Max scale applied to alien spawn interval each spawn");
ConVar asw_director_feeding_threat_threshold( "asw_director_feeding_threat_threshold", "0.2f", FCVAR_CHEAT, "Feeding groups spawn in tiles with a threat above this" );
ConVar asw_director_horde_chance( "asw_director_horde_chance", "0.4", FCVAR_CHEAT, "Percentage chance (0.0-1.0) a horde will trigger when an NPC is damaged." );
ConVar asw_director_max_npcs_in_view( "asw_director_max_npcs_in_view", "48", FCVAR_CHEAT, "Throttle spawning based on number of npcs in view" );
ConVar asw_director_spawn_secondary_chance( "asw_director_spawn_secondary_chance", "1.00", FCVAR_CHEAT, "Percentage chance (0.0-1.0) to spawn a secondary set of creates to follow runners!" );
ConVar asw_director_spawn_inview( "asw_director_spawn_inview", 0, FCVAR_CHEAT, "Force creatures to spawn in view - needed for tile design." );
ConVar asw_director_large_room( "asw_director_large_room", "400000", FCVAR_CHEAT, "Set the size of what is considered to be a large room."  );
ConVar asw_spawn_selection_debug( "asw_spawn_selection_debug", "0", FCVAR_CHEAT, "Prints debug info on alien selected for the mission" );
ConVar asw_allow_all_aliens( "asw_allow_all_aliens", "0", FCVAR_CHEAT, "Allows all alien types to be spawned" );
ConVar asw_encounter_eggs( "asw_encounter_eggs", "1", FCVAR_CHEAT, "Spawn eggs in alien encounters" );
ConVar asw_encounter_lights( "asw_encounter_lights", "0.5", FCVAR_CHEAT, "Chance of spawning a light above an egg in encounter rooms" );
ConVar asw_encounter_ambient( "asw_encounter_ambient", "1", FCVAR_CHEAT, "Spawn ambient controller in alien encounters" );
ConVar asw_horde_on_hack( "asw_horde_on_hack", "0", FCVAR_CHEAT, "Spawn a horde when marines start hacking a panel" );

#define MARINE_NEAR_DISTANCE 740.0f

// ==================================================================

// TODO: Notify the director when a horde is all killed?
//			- currently you could try to spawn a 2nd horde while the first is still sitting out in the world

// Debugging!
float flNextDebugSpawningLogTime = 0.0f;
int	nMaxSuppress = 0;


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_Director_NPC::CASW_Director_NPC()
{
	m_pDirector = NULL;
	m_bInitialSpawn = false;
	m_hHordeTarget = NULL;
	m_hHoldoutControl = NULL;
	m_bSpawnedBoss = false;
	CASW_Spawn_Location::CreateSpawnOffsets();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::Init( CASW_Director *pDirector )
{
	// Director.
	m_pDirector = pDirector;
	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::Shutdown()
{
	// Director.
	m_pDirector = NULL;

	// List.
	m_aSpawnCells.Purge();
	m_aVisibleCells.Purge();
	m_aSpawnerCells.Purge();
	m_aSpawnList.Purge();
	m_SpawnNodes.Purge();
	m_aNPCs.Purge();
	m_ActiveGroups.Purge();
	m_HordesToSpawn.PurgeAndDeleteElements();
	m_aSpawners.Purge();
	m_aHoldoutSpawners.Purge();
	m_northCandidateNodes.Purge();
	m_southCandidateNodes.Purge();
#ifdef SHOW_SPAWN_LOCATIONS
	m_DebugLocations.PurgeAndDeleteElements();
#endif
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::LevelInit()
{
	// Free all lists
	m_aCombatArenas.PurgeAndDeleteElements();
	m_aSpawnCells.Purge();
	m_aVisibleCells.Purge();
	m_aSpawnerCells.Purge();
	m_aSpawnList.Purge();
	m_SpawnNodes.Purge();
	m_aNPCs.Purge();
	m_ActiveGroups.Purge();
	m_HordesToSpawn.PurgeAndDeleteElements();
	m_aSpawners.Purge();
	m_aHoldoutSpawners.Purge();
	m_northCandidateNodes.Purge();
	m_southCandidateNodes.Purge();

#ifdef SHOW_SPAWN_LOCATIONS
	m_DebugLocations.PurgeAndDeleteElements();
#endif

	// Initialize variables.
	m_nDirectorFrameCount = 0;
	m_HordeSpawnTimer.Invalidate();
	m_HordeSpawnDelayTimer.Invalidate();
	m_WandererUpdateTimer.Invalidate();
	m_HoldoutWaveTimer.Invalidate();
	m_HoldoutSpawnTimer.Invalidate();
	m_bSpawnedBoss = false;
	m_batchInterval.Invalidate();
	m_CandidateUpdateTimer.Invalidate();

	m_nHoldoutSpawnsRemaining = 0;
	m_nHoldoutSpawnGroup = 0;
	m_bHordesEnabled = true;
	m_bWanderersEnabled = true;

	CAI_ASW_RangedAttackBehavior::LevelInit();

	FindEscapeTriggers();

	// Now the AI network is setup, store valid nodes for spawning aliens
	InitSpawnLocations();

	// create list of spawners
	InitSpawnersList();

	// remove static nospawn volumes
	//CASW_FuncNoSpawns::RemoveStaticVolumes();

	m_WandererUpdateTimer.Start( asw_wanderer_interval.GetFloat() );

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: finds all trigger_multiples linked to asw_objective_escape entities
//-----------------------------------------------------------------------------
void CASW_Director_NPC::FindEscapeTriggers()
{
	m_EscapeTriggers.Purge();

	// go through all escape objectives
	CBaseEntity* pEntity = NULL;
	while ( (pEntity = gEntList.FindEntityByClassname( pEntity, "asw_objective_escape" )) != NULL )
	{
		CASW_Objective_Escape* pObjective = dynamic_cast<CASW_Objective_Escape*>(pEntity);
		if ( !pObjective )
			continue;

		const char *pszEscapeTargetName = STRING( pObjective->GetEntityName() );

		CBaseEntity* pOtherEntity = NULL;
		while ( (pOtherEntity = gEntList.FindEntityByClassname( pOtherEntity, "trigger_multiple" )) != NULL )
		{
			CTriggerMultiple *pTrigger = dynamic_cast<CTriggerMultiple*>( pOtherEntity );
			if ( !pTrigger )
				continue;

			bool bAdded = false;
			CBaseEntityOutput *pOutput = pTrigger->FindNamedOutput( "OnTrigger" );
			if ( pOutput )
			{
				CEventAction *pAction = pOutput->GetFirstAction();
				while ( pAction )
				{
					if ( !Q_stricmp( STRING( pAction->m_iTarget ), pszEscapeTargetName ) )
					{
						bAdded = true;
						m_EscapeTriggers.AddToTail( pTrigger );
						break;
					}
					pAction = pAction->m_pNext;
				}
			}

			if ( !bAdded )
			{
				pOutput = pTrigger->FindNamedOutput( "OnStartTouch" );
				if ( pOutput )
				{
					CEventAction *pAction = pOutput->GetFirstAction();
					while ( pAction )
					{
						if ( !Q_stricmp( STRING( pAction->m_iTarget ), pszEscapeTargetName ) )
						{
							bAdded = true;
							m_EscapeTriggers.AddToTail( pTrigger );
							break;
						}
						pAction = pAction->m_pNext;
					}
				}
			}

		}
	}
	Msg("CASW_Director_NPC::FindEscapeTriggers found %d escape triggers\n", m_EscapeTriggers.Count() );
}


//-----------------------------------------------------------------------------
// Purpose: Generate potential spawn locations from AI nodes
//-----------------------------------------------------------------------------
void CASW_Director_NPC::InitSpawnLocations()
{
	m_SpawnNodes.Purge();
	int iTotalNodes = g_pBigAINet->NumNodes();
	for ( int iNode = 0 ; iNode < iTotalNodes ; iNode++ )
	{
		CAI_Node *pNode = g_pBigAINet->GetNode( iNode );
		if ( !pNode || pNode->GetType() != NODE_GROUND )
			continue;

		CASW_Spawn_Location nodeInfo;
		nodeInfo.SetNode( pNode, HULL_MEDIUMBIG );
		if ( nodeInfo.IsValidSpawnLocation() ) {
			m_SpawnNodes.AddToTail( nodeInfo );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Generate list of all spawners in level
//-----------------------------------------------------------------------------
void CASW_Director_NPC::InitSpawnersList()
{
	for ( int nSpawner = 0; nSpawner < ISpawnerAutoList::AutoList().Count(); ++nSpawner )
	{
		CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ nSpawner ] );	
		if ( !pSpawner->IsEggSpawner() )
		{
			m_aSpawners.AddToTail( pSpawner );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::FirstThink()
{
	VPROF_BUDGET( "CASW_Director_NPC::FirstThink", VPROF_BUDGETGROUP_NPCS );
	PlaceEggsInEncounterRooms();
	InitFixedNPCs();
	InitCombatArenas();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::ReceiveMessage( unsigned int nId, int nParam0, int nParam1 )
{
	switch ( nId )
	{
	case ASW_DIRECTOR_MSG_HOLDOUT_START: { OnHoldoutStart( nParam0 ); break; }
	case ASW_DIRECTOR_MSG_HACKING_START: { OnHackingStart(); break; }
	case ASW_DIRECTOR_MSG_REQUEST_HORDE: { OnRequestHorde( nParam0, nParam1 ); break; }
	case ASW_DIRECTOR_MSG_MARINES_READY_TO_LEAVE: { OnMarinesReadyToLeave(); break; }
	case ASW_DIRECTOR_MSG_ENABLE_HORDES: { m_bHordesEnabled = true; break; }
	case ASW_DIRECTOR_MSG_DISABLE_HORDES: { m_bHordesEnabled = false; break; }
	case ASW_DIRECTOR_MSG_ENABLE_WANDERERS: { m_bWanderersEnabled = true; break; }
	case ASW_DIRECTOR_MSG_DISABLE_WANDERERS: { m_bWanderersEnabled = false; break; }
	default: { break; }
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Start of a Holdout.
//-----------------------------------------------------------------------------
void CASW_Director_NPC::OnHoldoutStart( int nParam0 )
{
	CASW_Holdout_Control *pHoldout = reinterpret_cast<CASW_Holdout_Control*>( nParam0 );

	m_hHoldoutControl = (CBaseEntity*)pHoldout;

	// Want a holdout to start in (min/max) time interval.
	//float flStartTime = GetHoldoutSpawnTime( pHoldout->GetHoldoutType() );

	// initial horde spawn should be quick
	float flStartTime = 5.0f;
	SetHordeTimer( flStartTime );

	m_HoldoutWaveTimer.Invalidate();
	m_HoldoutSpawnTimer.Invalidate();
	m_nHoldoutSpawnsRemaining = 0;
	m_flHoldoutWaveInterval = asw_holdout_wave_interval_max.GetFloat();

	// create a list of the active spawners
	m_aHoldoutSpawners.Purge();
	int nNumSpawners = m_aSpawners.Count();
	for( int nSpawner = 0; nSpawner < nNumSpawners; nSpawner++ )
	{
		if ( pHoldout->HasSpawnGroup( STRING( m_aSpawners[ nSpawner ]->m_SpawnerParams.iszSpawnGroup ) ) )
			m_aHoldoutSpawners.AddToTail( m_aSpawners[ nSpawner ] );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Start Hacking.
//-----------------------------------------------------------------------------
void CASW_Director_NPC::OnHackingStart()
{
	if ( !m_pDirector->InState( ASW_DIRECTOR_STATE_HOLDOUT ) )
	{
		// Want a default(hacking) to start in (min/max) time interval.
		if ( asw_horde_on_hack.GetBool() )
		{
			float flStartTime = GetDefaultSpawnTime();
			SetHordeTimer( flStartTime );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: Start Frenzy.
//-----------------------------------------------------------------------------
void CASW_Director_NPC::OnRequestHorde( int nParam0, int nParam1 )
{
	// Start time.
	float flStartTime = static_cast<float>( nParam0 );
	flStartTime = flStartTime < 0.0f ? 0.0f : flStartTime;
	SetHordeTimer( flStartTime );

	// We have a swarm target?
	if ( nParam1 != -1 )
	{
		m_hHordeTarget = (CBaseEntity*)nParam1;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::DirectorFrameUpdate()
{
	m_nDirectorFrameCount++;
	if ( asw_director_debug.GetBool() )
	{
		int nDebugLine = 2;
		engine->Con_NPrintf( nDebugLine++, "Director state:" );
		if ( m_pDirector->InState( ASW_DIRECTOR_STATE_BLOCKSPAWN ) )
			engine->Con_NPrintf( nDebugLine++, "BLOCKSPAWN" );
		if ( m_pDirector->InState( ASW_DIRECTOR_STATE_HOLDOUT ) )
			engine->Con_NPrintf( nDebugLine++, "HOLDOUT" );
		if ( m_pDirector->InState( ASW_DIRECTOR_STATE_HACKING ) )
			engine->Con_NPrintf( nDebugLine++, "HACKING" );
		if ( m_pDirector->InState( ASW_DIRECTOR_STATE_ESCAPE ) )
			engine->Con_NPrintf( nDebugLine++, "ESCAPE" );
		if ( m_pDirector->InState( ASW_DIRECTOR_STATE_FRENZY ) )
			engine->Con_NPrintf( nDebugLine++, "FRENZY" );

		nDebugLine++;
		engine->Con_NPrintf( nDebugLine++, "Lists:" );
		engine->Con_NPrintf( nDebugLine++, "m_aSpawnList: %d", m_aSpawnList.Count() );
		engine->Con_NPrintf( nDebugLine++, "m_aNPCs: %d", m_aNPCs.Count() );
		engine->Con_NPrintf( nDebugLine++, "m_ActiveGroups: %d", m_ActiveGroups.Count() );
		engine->Con_NPrintf( nDebugLine++, "m_HordesToSpawn: %d", m_HordesToSpawn.Count() );
		engine->Con_NPrintf( nDebugLine++, "m_northCandidateNodes: %d", m_northCandidateNodes.Count() );
		engine->Con_NPrintf( nDebugLine++, "m_southCandidateNodes: %d", m_southCandidateNodes.Count() );
		engine->Con_NPrintf( nDebugLine++, "m_SpawnNodes: %d", m_SpawnNodes.Count() );
		engine->Con_NPrintf( nDebugLine++, "m_aSpawnCells: %d", m_aSpawnCells.Count() );
		engine->Con_NPrintf( nDebugLine++, "m_aVisibleCells: %d", m_aVisibleCells.Count() );	
		engine->Con_NPrintf( nDebugLine++, "m_aSpawnerCells: %d", m_aSpawnerCells.Count() );	
		engine->Con_NPrintf( nDebugLine++, "m_aHoldoutSpawners: %d", m_aHoldoutSpawners.Count() );

		nDebugLine++;
		engine->Con_NPrintf( nDebugLine++, "Timers:" );
		engine->Con_NPrintf( nDebugLine++, "m_HordeSpawnTimer: %f", m_HordeSpawnTimer.GetRemainingTime() );
		engine->Con_NPrintf( nDebugLine++, "m_HordeSpawnDelayTimer: %f", m_HordeSpawnDelayTimer.GetRemainingTime() );
		engine->Con_NPrintf( nDebugLine++, "NextCallHordeTime: %f", ASWDirector()->GetNextCallHordeTime() - gpGlobals->curtime );
		engine->Con_NPrintf( nDebugLine++, "m_WandererUpdateTimer: %f", m_WandererUpdateTimer.GetRemainingTime() );
		engine->Con_NPrintf( nDebugLine++, "m_batchInterval: %f", m_batchInterval.GetRemainingTime() );
		engine->Con_NPrintf( nDebugLine++, "m_HoldoutWaveTimer: %f", m_HoldoutWaveTimer.GetRemainingTime() );
		engine->Con_NPrintf( nDebugLine++, "m_flHoldoutWaveInterval: %f", m_flHoldoutWaveInterval );
		engine->Con_NPrintf( nDebugLine++, "m_HoldoutSpawnTimer: %f", m_HoldoutSpawnTimer.GetRemainingTime() );
		CASW_Holdout_Control *pHoldoutController = GetHoldoutController();
		engine->Con_NPrintf( nDebugLine++, "m_nHoldoutSpawnGroup: %s", ( pHoldoutController != NULL ) ? STRING( pHoldoutController->GetSpawnGroup( m_nHoldoutSpawnGroup ) ) : "" );
		engine->Con_NPrintf( nDebugLine++, "m_nHoldoutSpawnsRemaining: %d", m_nHoldoutSpawnsRemaining );

		nDebugLine++;
		engine->Con_NPrintf( nDebugLine++, "Faction" );
		engine->Con_NPrintf( nDebugLine++, "Marines: %d", CBaseCombatCharacter::GetEntitiesInFaction( FACTION_MARINES )->Count() );
		engine->Con_NPrintf( nDebugLine++, "Aliens: %d", CBaseCombatCharacter::GetEntitiesInFaction( FACTION_ALIENS )->Count() );
		engine->Con_NPrintf( nDebugLine++, "Combine: %d", CBaseCombatCharacter::GetEntitiesInFaction( FACTION_COMBINE )->Count() );
	}

	if ( !asw_director_spawn_npcs.GetBool() )
		return;

	// Have we initialized yet?
	if ( !m_bInitialSpawn )
	{
		InitFixedNPCs();
		if ( !m_bInitialSpawn )
			return;
	}

#ifdef SHOW_SPAWN_LOCATIONS
	for( int i = 0; i < m_DebugLocations.Count(); i++ )
	{
		if ( m_DebugLocations[ i ]->m_Name[ 0 ] )
		{
			NDebugOverlay::Text( m_DebugLocations[ i ]->vCenter, m_DebugLocations[ i ]->m_Name, false, 0.0f );
		}
		else
		{
			NDebugOverlay::Box( m_DebugLocations[ i ]->vCenter, m_DebugLocations[ i ]->vMin, m_DebugLocations[ i ]->vMax, 255, 0, 0, 50, 0.0f );
		}
	}
#endif // #ifdef SHOW_SPAWN_LOCATIONS

	// Don't spawn any further aliens if AI is disabled.
	if ( g_bAIDisabledByUser )		
		return;

	// Spawning is blocked?
	if ( m_pDirector->InState( ASW_DIRECTOR_STATE_BLOCKSPAWN ) )
		return;

	// create a list of potential spawn cells
	GenerateSpawnCells();

	// Director attempts to spawn NPCs.
	SpawnNPCs();

	HandleFixedNPCs();

	// Update NPC sound.
	// TODO: This needs to happen elsewhere!!!!
	UpdateGroupSounds();

	// Update any hordes that need to spawn
	UpdateHordeList();

	// Update the spawn list - all the spawn manager and general spawning will move here!
	UpdateSpawnList();

	UpdateCombatArenas();
}

//-----------------------------------------------------------------------------
// Purpose: Spawn Hordes
//-----------------------------------------------------------------------------
void CASW_Director_NPC::UpdateHordeList()
{
	// update one horde at a time
	if ( m_HordesToSpawn.Count() > 0 )
	{
		SpawnNPCData_t *pHorde = m_HordesToSpawn[0];

		if ( pHorde && pHorde->m_nCount > 0 )
		{		
			if ( pHorde->m_spawnPos.IsValidSpawnLocation() && ( !m_batchInterval.HasStarted() || m_batchInterval.IsElapsed() ) )
			{
				int iSpawned = SpawnNPCBatch( pHorde, 0, 0 );
				if ( asw_director_debug.GetBool() )
				{
					Msg( "  Horde spawning spawned %d %s at %f %f %f", iSpawned, pHorde->m_pSpawnEntry->GetNPCClassname(), VectorExpand( pHorde->m_spawnPos.GetPosition() ) );
				}

				// Log suppression.
				if ( flNextDebugSpawningLogTime < gpGlobals->curtime )
				{
					int nSuppress = pHorde->m_pGroup ? pHorde->m_pGroup->GetNumNPCs() - iSpawned : 0;
					ASWDirector()->DebugLog( 0, "Horde Queue Count(%d) = %d(Max: %d)\n", m_HordesToSpawn.Count(), nSuppress, nMaxSuppress );
					Msg( "Horde Queue Count(%d) = %d(Max: %d)\n", m_HordesToSpawn.Count(), nSuppress, nMaxSuppress );
					nMaxSuppress = MAX( nMaxSuppress, nSuppress );
					flNextDebugSpawningLogTime = gpGlobals->curtime + 0.5f;
				}

				pHorde->m_nCount -= iSpawned;
				if ( pHorde->m_nCount <= 0 )
				{
					m_HordesToSpawn.Remove( 0 );
					delete pHorde;
				}
				else if ( iSpawned == 0 )			// if we failed to spawn any aliens, then try to find a new horde location
				{
					if ( !FindHordePosition( pHorde->m_pSpawnEntry, &pHorde->m_spawnPos ) )		// if we failed to find a new location, just abort this horde
					{
						m_HordesToSpawn.Remove( 0 );
						delete pHorde;
					}
				}
				m_batchInterval.Start( asw_batch_interval.GetFloat() );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Create a Horde and add it to the horde list.
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::AddHorde( IASWSpawnDefinitionEntry *pEntry, int nType, int iHordeSize, CASW_NPC_Horde_Group *pGroup, CASW_Spawn_Location &hordePosition )
{
	CASW_Spawn_Location foundHordePosition;
	bool bFoundBurrowSite = FindBurrowPosition( pEntry, &foundHordePosition );
	if ( !bFoundBurrowSite && !FindHordePosition( pEntry, &foundHordePosition ) )
	{
		Msg("Error: Failed to find horde position\n");
		return false;
	}

	SpawnNPCData_t *pHorde = new SpawnNPCData_t();

	pHorde->m_pSpawnEntry = pEntry;
	pHorde->m_nType = nType;
	pHorde->m_spawnPos = foundHordePosition;
	pHorde->m_nCount = iHordeSize;
	pHorde->m_pGroup = pGroup;
	if ( bFoundBurrowSite )
		pHorde->m_iASWFlags |= ASW_NPC_FLAGS_BURROWED;

	hordePosition = foundHordePosition;

	if ( asw_director_debug.GetBool() )
	{
		CASW_Player *pPlayer = (CASW_Player*)UTIL_GetListenServerHost();
		if ( pPlayer && pPlayer->GetMarine() )
		{
			NDebugOverlay::Line( pHorde->m_spawnPos.GetPosition(), pPlayer->GetMarine()->GetAbsOrigin(), 255, 128, 0, true, 40.0f );
		}
		NDebugOverlay::Cross3D( pHorde->m_spawnPos.GetPosition(), 50.0f, 255, 128, 0, true, 40.0f );
	}
	m_HordesToSpawn.AddToTail( pHorde );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Creates a list of potential spawn locations north and south of the marines 
//-----------------------------------------------------------------------------
void CASW_Director_NPC::UpdateCandidateNodes()
{
	// don't update too frequently
	if ( m_CandidateUpdateTimer.HasStarted() && !m_CandidateUpdateTimer.IsElapsed() )
		return;

	m_CandidateUpdateTimer.Start( asw_candidate_interval.GetFloat() );

	if ( !g_pBigAINet || !g_pBigAINet->NumNodes() )
	{
		Msg("Error: Can't spawn aliens as this map has no node network\n");
		return;
	}

	CASW_Game_Resource *pGameResource = ASWGameResource();
	if ( !pGameResource )
		return;

	Vector vecSouthMarine = vec3_origin;
	Vector vecNorthMarine = vec3_origin;
	for ( int i=0;i<pGameResource->GetMaxMarineResources();i++ )
	{
		CASW_Marine_Resource *pMR = pGameResource->GetMarineResource( i );
		if ( !pMR )
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if ( !pMarine || pMarine->GetHealth() <= 0 )
			continue;

		if ( vecSouthMarine == vec3_origin || vecSouthMarine.y > pMarine->GetAbsOrigin().y )
		{
			vecSouthMarine = pMarine->GetAbsOrigin();
		}
		if ( vecNorthMarine == vec3_origin || vecNorthMarine.y < pMarine->GetAbsOrigin().y )
		{
			vecNorthMarine = pMarine->GetAbsOrigin();
		}
	}
	if ( vecSouthMarine == vec3_origin || vecNorthMarine == vec3_origin )		// no live marines
		return;

	int iNumNodes = m_SpawnNodes.Count();
	m_northCandidateNodes.Purge();
	m_southCandidateNodes.Purge();
	for ( int i=0 ; i<iNumNodes; i++ )
	{
		const CASW_Spawn_Location &nodeInfo = m_SpawnNodes[ i ];
		if ( !nodeInfo.IsValidSpawnLocation() )
			continue;

		Vector vecPos = nodeInfo.GetPosition();

		// find the nearest marine to this node
		float flDistance = 0;
		CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(UTIL_ASW_NearestMarine( vecPos, flDistance ));
		if ( !pMarine )
			return;

		if ( flDistance > asw_horde_max_distance.GetFloat() )
			continue;

		bool bCheckTooNear = !nodeInfo.IsCoveredSpawn();

		if ( bCheckTooNear && flDistance < asw_horde_min_distance.GetFloat() )
			continue;

		/*
		if ( asw_director_threat.GetBool() && ASWDirector() )
		{
			CASW_Threat_Map *pThreatMap = ASWDirector()->GetThreatMap();
			if ( pThreatMap && !ASWDirector()->InState( ASW_DIRECTOR_STATE_HOLDOUT ) )
			{
				float flThreat = pThreatMap->GetThreatLevelAt( vecPos );
				if ( flThreat < asw_director_threat_threshold.GetFloat() )
					continue;
			}
		}	
		*/

		// check node isn't in an exit trigger
		bool bInsideEscapeArea = false;
		for ( int d=0; d<m_EscapeTriggers.Count(); d++ )
		{
			if ( m_EscapeTriggers[d]->CollisionProp()->IsPointInBounds( vecPos ) )
			{
				bInsideEscapeArea = true;
				break;
			}
		}
		if ( bInsideEscapeArea )
			continue;

		if ( vecPos.y >= vecSouthMarine.y )
		{
			m_northCandidateNodes.AddToTail( i );
		}
		if ( vecPos.y <= vecNorthMarine.y )
		{
			m_southCandidateNodes.AddToTail( i );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::FindBurrowPosition( IASWSpawnDefinitionEntry *pEntry, CASW_Spawn_Location *pLocation )
{
	Assert( pLocation );

	if ( asw_horde_debug.GetBool() )
	{
		for ( int i = 0; i < m_aVisibleCells.Count(); i++ )
		{
			for( int j = 0; j < m_aVisibleCells[ i ]->m_aSpawnLocations.Count(); j++ )
			{
				const CASW_Spawn_Location &nodeInfo = m_aVisibleCells[ i ]->m_aSpawnLocations[ j ];
				NDebugOverlay::Box( nodeInfo.GetPosition(), -Vector( 10, 10, 10 ), Vector( 10, 10, 10 ), 0, 128, 128, 255, 30.0f );
			}
		}
	}

	int iHull = HULL_NONE;
	if ( ASWDirector() )
	{
		iHull = ASWDirector()->GetNPCHullTypeFromClass( pEntry->GetNPCClassname() );
	}

	for( int i = 0; i < 10; i++ )
	{
		int iChosenCell = RandomInt( 0, m_aVisibleCells.Count() - 1);
		int iChosenLocation = RandomInt( 0, m_aVisibleCells[ iChosenCell ]->m_aSpawnLocations.Count() - 1);
		const CASW_Spawn_Location &nodeInfo = m_aVisibleCells[ iChosenCell ]->m_aSpawnLocations[ iChosenLocation ];
		if ( TestHordePosition( nodeInfo, asw_horde_min_burrow_distance.GetFloat(), asw_horde_max_burrow_distance.GetFloat(), true, iHull ) )
		{
			if ( asw_horde_debug.GetBool() )
				Msg( "Called by FindBurrowPosition\n" );

			*pLocation = nodeInfo;
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::FindHordePosition( IASWSpawnDefinitionEntry *pEntry, CASW_Spawn_Location *pLocation )
{
	Assert( pLocation );

	// need to find a suitable place from which to spawn a horde
	// this place should:
	//   - be far enough away from the marines so the whole horde can spawn before the marines get there
	//   - should have a clear path to the marines

	UpdateCandidateNodes();

	// decide if the horde is going to come from behind or in front
	bool bNorth = RandomFloat() < 0.7f;
	if ( m_northCandidateNodes.Count() <= 0 )
	{
		bNorth = false;
	}
	else if ( m_southCandidateNodes.Count() <= 0 )
	{
		bNorth = true;
	}

	CUtlVector<int> &candidateNodes = bNorth ? m_northCandidateNodes : m_southCandidateNodes;

	if ( candidateNodes.Count() <= 0 )
		return false;

	// show candidate nodes
	if ( asw_horde_debug.GetBool() )
	{
		for ( int i = 0; i < m_northCandidateNodes.Count(); i++ )
		{
			const CASW_Spawn_Location &nodeInfo = m_SpawnNodes[ m_northCandidateNodes[ i ] ];
			NDebugOverlay::Box( nodeInfo.GetPosition(), -Vector( 10, 10, 10 ), Vector( 10, 10, 10 ), 0, 128, 0, 255, 30.0f );
		}
		for ( int i = 0; i < m_southCandidateNodes.Count(); i++ )
		{
			const CASW_Spawn_Location &nodeInfo = m_SpawnNodes[ m_southCandidateNodes[ i ] ];
			NDebugOverlay::Box( nodeInfo.GetPosition(), -Vector( 10, 10, 10 ), Vector( 10, 10, 10 ), 0, 64, 64, 255, 30.0f );
		}
	}

	int iHull = HULL_NONE;
	if ( ASWDirector() )
	{
		iHull = ASWDirector()->GetNPCHullTypeFromClass( pEntry->GetNPCClassname() );
	}
	int iMaxTries = 10;
	bool bFlipped = false;
	for ( int i=0 ; i<iMaxTries ; i++ )
	{
		if ( !bFlipped && i >= iMaxTries * 0.5f )			// try searching for nodes in the other direction when we fail a certain number of times
		{
			candidateNodes = bNorth ? m_southCandidateNodes : m_northCandidateNodes;
			bFlipped = true;
			if ( candidateNodes.Count() <= 0 )
				return NULL;
		}
		int iChosen = RandomInt( 0, candidateNodes.Count() - 1);
		const CASW_Spawn_Location &nodeInfo = m_SpawnNodes[ candidateNodes[ iChosen ] ];
		if ( TestHordePosition( nodeInfo, 0.0f, asw_horde_max_distance.GetFloat(), bNorth, iHull ) )
		{
			if ( asw_horde_debug.GetBool() )
				Msg( "Called by FindHordePosition\n" );
			*pLocation = nodeInfo;
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::TestHordePosition( const CASW_Spawn_Location &nodeInfo, float fMinMarineDistance, float fMaxMarineDistance, bool bTestDoors, int iHull )
{
	if ( !nodeInfo.IsValidSpawnLocation() )
		return false;

	float flDistance = 0;
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(UTIL_ASW_NearestMarine( nodeInfo.GetPosition(), flDistance ));
	if ( !pMarine )
		return false;

	if ( ( flDistance < fMinMarineDistance ) || ( flDistance > fMaxMarineDistance ) )
		return false;

	// check if there's a route from this node to the marine(s)
	AI_Waypoint_t *pRoute = ASWPathUtils()->BuildRoute( nodeInfo.GetPosition(), pMarine->GetAbsOrigin(), NULL, 100 );
	if ( !pRoute )
	{
		if ( asw_director_debug.GetBool() )
		{
			NDebugOverlay::Line( nodeInfo.GetPosition(), pMarine->GetAbsOrigin(), 255, 0, 0, true, 40.0f );
			NDebugOverlay::Text( nodeInfo.GetPosition(), UTIL_VarArgs( "No route to marine for hull %d", iHull ), false, 40.0f );
		}
		return false;
	}

	bool bResult = true;
	if ( bTestDoors && UTIL_ASW_DoorBlockingRoute( pRoute, true ) )
	{
		bResult  = false;
	}

	if ( asw_horde_debug.GetBool() && bResult )
	{
		float dist = 0;
		for( AI_Waypoint_t *r = pRoute; r->GetNext() != NULL; r = r->GetNext() )
		{
			dist += ( r->GetNext()->GetPos() - r->GetPos() ).Length();
		}
		Msg( "TestHordePosition picked spot %f %f %f which is %f units away, route length %f\n", VectorExpand( nodeInfo.GetPosition() ), flDistance, dist );
	}
	
	ASWPathUtils()->DeleteRoute( pRoute );
	return bResult;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::OnGroupDeleted( CASW_NPC_Group *pGroup )
{
	for ( int i = 0; i < m_HordesToSpawn.Count(); i++ )
	{
		if ( m_HordesToSpawn[i]->m_pGroup == pGroup )
		{
			m_HordesToSpawn[i]->m_pGroup = NULL;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Create an NPC and add it to the global list.  Invoke its script.
//-----------------------------------------------------------------------------
void CASW_Director_NPC::AddNPC( CASW_Alien *pNPC )
{
	// Verify a valid NPC.
	Assert( pNPC );
	if ( !pNPC )
		return;

	// Verify the NPC doesn't exist in the list.
	Assert( m_aNPCs.Find( pNPC ) == -1 );

	// Add the NPC to the list.
	m_aNPCs.AddToTail( pNPC );

	// Does a script file exist for this NPC class?
	char szScriptName[512];
	Q_snprintf( szScriptName, sizeof( szScriptName ), "npc/%s", pNPC->GetClassname() );
	HSCRIPT	hScript = VScriptCompileScript( szScriptName, true );
	if ( !hScript || hScript == INVALID_HSCRIPT )
		return;

	// A script file exists - setup the script load hierarchy.
	Q_snprintf( szScriptName, sizeof( szScriptName ), "npc/npc_base npc/npc_tier_tables npc/%s", pNPC->GetClassname() );
	pNPC->m_iszVScripts = FindPooledString( szScriptName );
	if( pNPC->m_iszVScripts == NULL_STRING )
	{
		pNPC->m_iszVScripts = AllocPooledString( szScriptName );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Destroy and NPC and remove it from the global list.
//-----------------------------------------------------------------------------
void CASW_Director_NPC::RemoveNPC( CASW_Alien *pNPC )
{
	m_aNPCs.FindAndFastRemove( pNPC );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::SpawnNPCs()
{
	// Is the director allowed to spawn?  Or allowed to spawn groups?
	if ( !asw_director_spawn_dynamic_npcs.GetBool() )
		return;

	// Can we currently spawn NPCs?
	if ( CanSpawnHorde() )
	{
		// Create and Spawn NPCs.
		CreateHorde();
	}

	SpawnWanderingNPCs();

	if ( m_pDirector->InState( ASW_DIRECTOR_STATE_HOLDOUT ) )
	{
		SpawnHoldoutNPCs();
	}

	// Update the NPC timers.
	UpdateHordeTimer();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::CanSpawnHorde()
{
	// AI has been disabled?
	if ( g_bAIDisabledByUser )
		return false;

	// Is the director allowed to spawn?  Or allowed to spawn groups?
	if ( !asw_director_spawn_npcs.GetBool() )
		return false;

	if ( !m_bHordesEnabled )
		return false;

	// Wait time has not elapsed yet.
	if ( m_HordeSpawnTimer.HasStarted() && m_HordeSpawnTimer.IsElapsed() )
		return true;

	if ( m_HordeSpawnDelayTimer.HasStarted() )
		return true;
		
	return false;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::CreateHorde()
{
	// Need the mission chooser to be able to create NPCs.
	if ( !missionchooser || !ASWGameResource() )
		return false;

	if ( !m_HordeSpawnDelayTimer.HasStarted() )
	{
		m_HordeSpawnDelayTimer.Start( asw_horde_alert_sound_delay.GetFloat() );
		if ( ASWGameRules() )
		{
			ASWGameRules()->BroadcastSound( "Spawner.Horde" );
		}
		return false;
	}
	
	if ( !m_HordeSpawnDelayTimer.HasStarted() || !m_HordeSpawnDelayTimer.IsElapsed() )
		return false;

	m_HordeSpawnDelayTimer.Invalidate();

	IASWSpawnDefinition *pSpawnDef = missionchooser->SpawnSelection()->GetSpawnDefinition( ASW_NPC_SPAWN_TYPE_SWARM );
	if ( pSpawnDef && pSpawnDef->GetEntryCount() > 0 )
	{
		// TODO: Support more than just the first alien type in the spawn def
		IASWSpawnDefinitionEntry *pEntry = pSpawnDef->GetEntry( 0 );
		if ( !pEntry )
			return false;

		// Get the number of NPCs to spawn.
		int nPlayerCount = ASWGameResource()->GetNumMarines( NULL, true );
		int nMinPerSpawn, nMaxPerSpawn;
		pEntry->GetSpawnCountRange( nMinPerSpawn, nMaxPerSpawn );
		int nNPCCount = RandomInt( nMinPerSpawn, nMaxPerSpawn ) * nPlayerCount;
		nNPCCount = MAX( nNPCCount, 2 );

		// Create a new group.
		CASW_NPC_Horde_Group *pGroup = new CASW_NPC_Horde_Group;
		if ( pGroup )
		{
			// Set target if we have one!
			// HACK!!! For test.
			bool bRunner = ( !V_stricmp( pEntry->GetNPCClassname(), "asw_runner" ) );
			if ( bRunner && m_hHordeTarget.IsValid() )
			{
				pGroup->m_hTarget = m_hHordeTarget;
			}

			CASW_Spawn_Location hordePosition;
			if ( AddHorde( pEntry, ASW_NPC_SPAWN_TYPE_SWARM, nNPCCount, pGroup, hordePosition ) )			
			{
				// Calculate the relative group size.
				pGroup->m_flRelativeGroupSize = ( static_cast<float>( nNPCCount ) / static_cast<float>( nMaxPerSpawn ) );

				if ( asw_director_debug.GetInt() > 0 )
				{
					Msg( "Group created: %d\n", nNPCCount );
				}

				// Setup a secondary group to follow!
				if ( bRunner )
				{
					bool bSecondarySpawn = ( RandomFloat() < asw_director_spawn_secondary_chance.GetFloat() );
					if ( bSecondarySpawn )
					{
						SpawnNPCData_t *pSpawnData = CreateSpawnData();
						if ( pSpawnData )
						{
							IASWSpawnDefinition *pSpawnDef = missionchooser->SpawnSelection()->GetSpawnDefinition( ASW_NPC_SPAWN_TYPE_WANDERER );
							if ( pSpawnDef && pSpawnDef->GetEntryCount() > 0 )
							{
								// TODO: Support more than just the first alien type in the spawn def
								IASWSpawnDefinitionEntry *pEntry = pSpawnDef->GetEntry( 0 );
								pSpawnData->m_pSpawnEntry = pEntry;
								pSpawnData->m_nType = ASW_NPC_SPAWN_TYPE_WANDERER;
								pSpawnData->m_nCount = RandomInt( 2, ( nPlayerCount + 1 ) );
								pSpawnData->m_spawnPos = hordePosition;
								pSpawnData->m_flStartTime = gpGlobals->curtime + RandomFloat( 0.5f, 1.0f );
								pSpawnData->m_pGroup = pGroup;
							}
						}
					}
				}
			}
			else
			{
				if ( asw_director_debug.GetInt() > 0 )
				{
					Msg( "Group failed\n" );
				}
			}		

			// Add group to the list of active groups.
			m_ActiveGroups.AddToTail( pGroup );
		}
	}
	else
	{
		if ( asw_director_debug.GetInt() > 0 )
		{
			Msg( "No spawn definition for group!\n" );
		}
	}

	// Reset spawn timer.
	m_HordeSpawnTimer.Invalidate();

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
// NOTE: This should become the way everything gets spawned!!!
//-----------------------------------------------------------------------------
void CASW_Director_NPC::UpdateSpawnList()
{
	// Do we have anything to spawn?
	int nSpawnCount = m_aSpawnList.Count();
	if ( nSpawnCount <= 0 )
		return;

	if ( !missionchooser || !missionchooser->SpawnSelection() )
		return;

	// Spawn what we can.
	for ( int iSpawn = 0; iSpawn < nSpawnCount; ++iSpawn )
	{
		// Get the current spawn data.
		SpawnNPCData_t *pSpawnData = m_aSpawnList[iSpawn];
		if ( !pSpawnData )
			continue;

		// Check the spawn time (if we have one).
		if ( pSpawnData->m_flStartTime != 0.0f && pSpawnData->m_flStartTime > gpGlobals->curtime )
			continue;

		// Get the spawn type.
		if ( !pSpawnData->m_pSpawnEntry )
			continue;

		// Spawn (as much as we can anyway).
		int nSpawnedCount = SpawnNPCBatch( pSpawnData, 0, 0 );
		if ( !pSpawnData->m_pGroup )
		{
			Warning( "UpdateSpawnList: Spawned NPC batch without a group\n" );
		}
		
		// Did we spawn them all (remove or update)?
		int nSpawnDelta = pSpawnData->m_nCount - nSpawnedCount;
		if ( nSpawnDelta <= 0 )
		{
			DestroySpawnData( pSpawnData );
			iSpawn--;
			nSpawnCount--;
		}
		else
		{
			pSpawnData->m_nCount = nSpawnDelta;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Restarts the wanderer timer
//-----------------------------------------------------------------------------
void CASW_Director_NPC::ResetWandererTimer( void )
{
	m_WandererUpdateTimer.Start( asw_wanderer_interval.GetFloat() );
}

//-----------------------------------------------------------------------------
// Purpose: Spawn wandering NPCs
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::SpawnWanderingNPCs( void )
{
	// Need the mission chooser to be able to create NPCs.
	if ( !missionchooser )
		return false;

	if ( !m_bWanderersEnabled )
		return false;

	// check if the timer has expired
	if ( !m_WandererUpdateTimer.IsElapsed() )
		return false;

	IASWSpawnDefinition *pSpawnDef = missionchooser->SpawnSelection()->GetSpawnDefinition( ASW_NPC_SPAWN_TYPE_WANDERER );
	if ( !pSpawnDef || !pSpawnDef->GetEntryCount() )
		return false;

	// pick a random cell within our spawn list for the group
	CASW_Spawn_Location *pGroupSpawnPos = PickRandomSpawnLocation();
	if ( !pGroupSpawnPos )
	{
		Msg( "Warning: WanderingNPC initialization failure - no valid cell for group!\n" );
	}

	// put all aliens within the wandering group are put in the same NPC group
	CASW_NPC_Group *pGroup = NULL;
	int nSpawned = 0;
	int nSpawners = 0;
	for( int iEntry = 0; iEntry < pSpawnDef->GetEntryCount(); iEntry++ )
	{
		IASWSpawnDefinitionEntry *pEntry = pSpawnDef->GetEntry( iEntry );
		if ( !pEntry )
			continue;

		CASW_Spawner *pSpawner = NULL;
		if ( pSpawnDef->GetEntry( iEntry )->UseSpawners() )
		{
			pSpawner = PickRandomSpawner( pEntry->GetNPCClassname() );
			if ( pSpawner )
			{
				if ( !pSpawner->SpawnAlien( true ) ) 
				{
					pSpawner = NULL;
				}
				else
				{
					nSpawners++;
				}
			}
		}

		if ( !pSpawner && ( pGroupSpawnPos != NULL ) )
		{
			if ( pGroup == NULL )
				pGroup = new CASW_NPC_Group;

			SpawnNPCData_t spawnData;

			spawnData.m_pSpawnEntry = pEntry;
			spawnData.m_nType = ASW_NPC_SPAWN_TYPE_WANDERER;
			int nMinPerSpawn, nMaxPerSpawn;
			pEntry->GetSpawnCountRange( nMinPerSpawn, nMaxPerSpawn );
			spawnData.m_nCount = RandomInt( nMinPerSpawn, nMaxPerSpawn );
			spawnData.m_spawnPos = *pGroupSpawnPos;
			spawnData.m_pGroup = pGroup;

			nSpawned += SpawnNPCBatch( &spawnData, 0, 0 );
		}
	}

	if ( !nSpawned && pGroup )
	{
		delete pGroup;
	}

	Msg( "WanderingNPC spawned %d aliens and %d spawners\n", nSpawned, nSpawners );

	ResetWandererTimer();

	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::SpawnHoldoutNPCs( void )
{
	// check if the timer has expired
	if ( !m_HoldoutWaveTimer.IsElapsed() )
		return false;

	if ( !m_HoldoutSpawnTimer.IsElapsed() )
		return false;

	CASW_Holdout_Control *pHoldoutController = GetHoldoutController();
	if ( !pHoldoutController || !m_aHoldoutSpawners.Count() )
		return false;

	// check if we're at the start of a wave
	if ( m_nHoldoutSpawnsRemaining <= 0 )
	{
		// pick a random spawn group
		int nNumSpawnGroups = pHoldoutController->NumSpawnGroups();
		m_nHoldoutSpawnGroup = RandomInt( 0, nNumSpawnGroups - 1 );
		m_nHoldoutSpawnsRemaining = asw_holdout_spawn_count.GetFloat();
	}

	// pick a random spawner in the spawn group
	bool bSpawned = false;
	int nNumSpawners = m_aHoldoutSpawners.Count();
	int nStartSpawner = RandomInt( 0, nNumSpawners - 1 );
	for( int nSpawnerOffset = 0; nSpawnerOffset < nNumSpawners; nSpawnerOffset++ )
	{
		int nSpawnerNum = ( nStartSpawner + nSpawnerOffset ) % nNumSpawners;
		CASW_Spawner *pSpawner = m_aHoldoutSpawners[ nSpawnerNum ];
		if ( !Q_stricmp( STRING( pSpawner->m_SpawnerParams.iszSpawnGroup ), STRING( pHoldoutController->GetSpawnGroup( m_nHoldoutSpawnGroup ) ) ) )
		{
			if ( pSpawner->SpawnAlien( true ) )
			{
				Msg( "SpawnHoldoutNPCs spawned alien at %s\n", pSpawner->GetEntityNameAsCStr() );
				bSpawned = true;
				break;
			}
		}
	}

	// keep spawning until we run out of aliens
	m_nHoldoutSpawnsRemaining--;
	if ( m_nHoldoutSpawnsRemaining > 0 )
	{
		m_HoldoutSpawnTimer.Start( asw_holdout_spawn_interval.GetFloat() );
		return bSpawned;
	}

	// reduce the interval between waves
	m_flHoldoutWaveInterval = MAX( m_flHoldoutWaveInterval - asw_holdout_wave_interval_change.GetFloat(), asw_holdout_wave_interval_min.GetFloat() );

	// set the timer for the next wave
	m_HoldoutWaveTimer.Start( m_flHoldoutWaveInterval );

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: When the timer goes off - attempt to spawn a group.
// TODO: allow level designer to set these? Scale by mission difficulty?
//-----------------------------------------------------------------------------
void CASW_Director_NPC::UpdateHordeTimer()
{
	// Check to see if we need to set a new time?
	if ( m_HordeSpawnTimer.HasStarted() )
		return;
	
	// Holdout.
	if ( m_pDirector->InState( ASW_DIRECTOR_STATE_HOLDOUT ) )
	{
		float flStartTime = GetHoldoutSpawnTime( m_pDirector->GetHoldoutType() );
		SetHordeTimer( flStartTime );
	}
	else if ( m_pDirector->InState( ASW_DIRECTOR_STATE_FRENZY ) )
	{
		float flStartTime = GetDefaultSpawnTime();
		SetHordeTimer( flStartTime );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::SetHordeTimer( float flStartTime )
{
	// Verify data.
	Assert ( flStartTime >= 0.0f );

	if ( !m_HordeSpawnTimer.HasStarted() )
	{
		if ( asw_director_debug.GetBool() )
		{
			Msg( "CASW_Director_NPC::SetHordeTimer: Start horde group spawn timer to %f\n", flStartTime );
		}
		m_HordeSpawnTimer.Start( flStartTime );
		return;
	}

	float flTimeRemaining = m_HordeSpawnTimer.GetRemainingTime();
	if ( flStartTime < flTimeRemaining )
	{
		if ( asw_director_debug.GetBool() )
		{
			Msg( "CASW_Director_NPC::SetHordeTimer: set horde group spawn timer to %f\n", flStartTime );
		}
		m_HordeSpawnTimer.Start( flStartTime );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Places eggs near fixed NPC encounters
//-----------------------------------------------------------------------------
void CASW_Director_NPC::PlaceEggsInEncounterRooms()
{
	VPROF_BUDGET( "CASW_Director_NPC::PlaceEggsInEncounterRooms", VPROF_BUDGETGROUP_NPCS );

	if ( !missionchooser || !missionchooser->RandomMissions() )
		return;

	IASW_Random_Missions *pRandomMissions = missionchooser->RandomMissions();
	if ( !pRandomMissions->ValidMapLayout() )
		return;

	// get encounters from the map layout
	int iEncounters = missionchooser->RandomMissions()->GetNumEncounters();
	for ( int i = 0; i < iEncounters; i++ )
	{
		IASW_Encounter* pEncounter = missionchooser->RandomMissions()->GetEncounter( i );
		if ( !pEncounter )
			continue;

		Vector vecEncounterPos = pEncounter->GetEncounterPosition();
		float flRadius = pEncounter->GetEncounterRadius();
		CUtlVector<ASWCellData_t*> cellList;
		FindCellsInRadius( vecEncounterPos, flRadius, cellList );

		if ( cellList.Count() <= 0 )
			continue;

		const int iNumEggs = RandomInt( 5, 8 );

		for ( int k = 0; k < iNumEggs; k++ )
		{
			// pick a random cell within our radius
			ASWCellData_t *pChosenCell = NULL;
			for ( int iTries = 0; iTries < 24; iTries++ )
			{
				ASWCellData_t *pCell = cellList[ RandomInt( 0, cellList.Count() - 1 ) ];
				if ( !pCell )
					continue;

				// if cell has no spawn locations, then abort
				if ( pCell->m_aSpawnLocations.Count() <= 0 )
					continue;			

				// pick a random spawn location in this cell
				pChosenCell = pCell;
				break;
			}

			if ( !pChosenCell )
				continue;

			// pick one of the spawn locations in this cell
			CASW_Spawn_Location *pLocation = &pChosenCell->m_aSpawnLocations[ RandomInt( 0, pChosenCell->m_aSpawnLocations.Count() - 1 ) ];
			int iOffset = RandomInt( 0, ASW_NUM_SPAWN_OFFSETS - 1 );
			for ( int p = 0; p < ASW_NUM_SPAWN_OFFSETS; p++ )
			{
				if ( pLocation->CanSpawnAtLocation( ( p + iOffset ) % ASW_NUM_SPAWN_OFFSETS ) )
				{
					Vector vecPos = pLocation->GetPosition( ( p + iOffset ) % ASW_NUM_SPAWN_OFFSETS );
					IASW_Room_Details *pRoom = missionchooser->RandomMissions()->GetRoomDetails( vecPos );
					if ( !pRoom || !pRoom->HasAlienEncounter() )
						continue;

					if ( asw_encounter_eggs.GetBool() )
					{
						CASW_Egg* pEgg = (CASW_Egg *)CreateEntityByName( "asw_egg" );
						pEgg->SetAbsOrigin( vecPos );
						pEgg->SetAbsAngles( QAngle( 0.0f, RandomFloat( 0.0f, 360.0f ), 0.0f ) );
						DispatchSpawn( pEgg );
					}

					// place a decal below the egg
					///trace_t	tr;
					//UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() - Vector( 0, 0, 128 ), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );
					//UTIL_DecalTrace( &tr, "Scorch" );

					// spawn a light facing the egg
					if ( RandomFloat() < asw_encounter_lights.GetFloat() )
					{
						CEnvProjectedTexture* pLight = (CEnvProjectedTexture *)CreateEntityByName( "env_projectedtexture" );
						QAngle ang = vec3_angle;
						ang[ PITCH ] = 90;
						pLight->SetAbsOrigin( vecPos + Vector( 0, 0, 280 ) );
						pLight->SetAbsAngles( ang );

						pLight->KeyValue( "farz", "300" );
						pLight->KeyValue( "lightcolor", "255 255 255 255" );
						pLight->KeyValue( "texturename", "effects/alien_light" );
						pLight->KeyValue( "lightfov", "50.0" );
						pLight->KeyValue( "nearz", "4" );
						pLight->KeyValue( "enableshadows", "0" );
						pLight->KeyValue( "spawnflags", "1" );

						DispatchSpawn( pLight );
					}

					if ( asw_encounter_ambient.GetBool() )
					{
						// lower ambient when near this egg
						CEnvAmbientLight* pAmbient = (CEnvAmbientLight *)CreateEntityByName( "env_ambient_light" );
						pAmbient->SetAbsOrigin( vecPos );
						pAmbient->KeyValue( "fadeInDuration", "0.0" );
						pAmbient->KeyValue( "fadeOutDuration", "0.0" );
						pAmbient->KeyValue( "Color", "0 3 0 255" );
						pAmbient->KeyValue( "minfalloff", "0" );
						pAmbient->KeyValue( "maxfalloff", "512" );

						DispatchSpawn( pAmbient );
					}
					

					break;
				}
			}
		}
	}

	// switch over lights in the rooms with encounters
	/*
	int iNumRooms = pRandomMissions->GetNumRooms();
	for ( int i = 0; i < iNumRooms; i++ )
	{
		IASW_Room_Details *pRoom = pRandomMissions->GetRoomDetails( i );
		if ( !pRoom )
			continue;

		if ( !pRoom->HasAlienEncounter() )
			continue;

		Vector vecMins, vecMaxs;
		pRoom->GetWorldBounds( &vecMins, &vecMaxs );

		// find every light in this room
		CBaseEntity* pEntity = NULL;
		while ((pEntity = gEntList.FindEntityByClassname( pEntity, "env_projectedtexture" )) != NULL)
		{
			CEnvProjectedTexture* pLight = static_cast<CEnvProjectedTexture*>( pEntity );
			Vector vecPos = pLight->GetAbsOrigin();

			if ( vecPos.x >= vecMins.x && vecPos.x <= vecMaxs.x 
					&& vecPos.y >= vecMins.y && vecPos.y <= vecMaxs.y )
			{
				//pSpawner->KeyValue( "lightcolor", "0 255 0 255" );
				pLight->KeyValue( "texturename", "effects/alien_light" );
			}
		}
	}
	*/
}

//-----------------------------------------------------------------------------
// Purpose: Locate all the initial spawner points for groups and store, for 
//   spawn when they come into a player's spawning radius.
//-----------------------------------------------------------------------------
void CASW_Director_NPC::InitFixedNPCs()
{
	VPROF_BUDGET( "CASW_Director_NPC::InitFixedNPCs", VPROF_BUDGETGROUP_NPCS );

	if ( !asw_director_spawn_npcs.GetBool() )
		return;

	// Get map information.
	if ( !missionchooser || !missionchooser->RandomMissions() || !missionchooser->RandomMissions()->ValidMapLayout() )
	{
		//Msg( "Mission Chooser: Error placing starting groups.\n" );
		AssertMsgOnce( false, "Mission Chooser: Error placing starting groups.\n" );
		return;
	}

	// get encounters from the map layout
	int iEncounters = missionchooser->RandomMissions()->GetNumEncounters();
	for ( int i = 0; i < iEncounters; i++ )
	{
		IASW_Encounter* pEncounter = missionchooser->RandomMissions()->GetEncounter( i );
		if ( !pEncounter )
			continue;

		Vector vecEncounterPos = pEncounter->GetEncounterPosition();
		float flRadius = pEncounter->GetEncounterRadius();
		CUtlVector<ASWCellData_t*> cellList;
		FindCellsInRadius( vecEncounterPos, flRadius, cellList );

		CASW_NPC_Group *pGroup = new CASW_NPC_Group;		// all aliens within an encounter are put in the same NPC group

		// go through every entry in every spawn def for this encounter and try to place it near the encounter position
		int iSpawnDefs = pEncounter->GetNumSpawnDefs();
		for ( int k = 0; k < iSpawnDefs; k++ )
		{
			IASWSpawnDefinition *pSpawnDef = pEncounter->GetSpawnDef( k );
			int iEntries = pSpawnDef->GetEntryCount();
			for ( int e = 0; e < iEntries; e++ )
			{
				IASWSpawnDefinitionEntry *pEntry = pSpawnDef->GetEntry( e );

				// pick a random cell and spawn position within our radius
				ASWCellData_t *pChosenCell = NULL;
				CASW_Spawn_Location *pSpawnPos = NULL;

				// pick a random cell within our radius
				for ( int iTries = 0; iTries < 24; iTries++ )
				{
					ASWCellData_t *pCell = cellList[ RandomInt( 0, cellList.Count() - 1 ) ];
					if ( !pCell )
						continue;

					// if cell has no spawn locations, then abort
					if ( pCell->m_aSpawnLocations.Count() <= 0 )
						continue;

					//FIXME: Store hull info in spawn locations?
					// get hull type for this entry
					//Hull_t hull = GetNPCHullTypeFromClass( pEntry->GetNPCClassname() );

					// pick a random spawn location in this cell
					int iStartIndex = RandomInt( 0, pCell->m_aSpawnLocations.Count() - 1);
					for ( int iLoop = 0; iLoop <= pCell->m_aSpawnLocations.Count(); iLoop++ )
					{
						pSpawnPos = &pCell->m_aSpawnLocations[ ( iStartIndex + iLoop ) % pCell->m_aSpawnLocations.Count() ];
						Vector vecPos = pSpawnPos->GetPosition( 0 );
						IASW_Room_Details *pRoom = missionchooser->RandomMissions()->GetRoomDetails( vecPos );
						if ( pRoom && pRoom->HasAlienEncounter() )
							break;
					}
					if ( pSpawnPos == NULL )
						continue;

					pChosenCell = pCell;
					break;
				}

				if ( pChosenCell )
				{
					CreateFixedNPCData( pChosenCell, pEntry, *pSpawnPos, pGroup );
				}
				else
				{
					Msg( "Warning: FixedNPC initialization failure - no valid cell!\n" );
				}
			}
		}
	}

	// Done with initial spawn.
	m_bInitialSpawn = true;
}

#define ASW_DIRECTOR_NPC_FEEDER_RADIUS	384.0f 

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
SpawnNPCData_t *CASW_Director_NPC::AttachToFeederGroupInRadius( const Vector &vecPos, float flRadius )
{
	// Get the cell list in the given radius.
	CUtlVector<ASWCellData_t*> cellList;
	FindCellsInRadius( vecPos, flRadius, cellList );
	
	// Cell list.
	CUtlVector<SpawnNPCData_t*> fixedNPCList;

	// Search the start NPC list for other feeder groups to attach to.
	int nCellCount = cellList.Count();
	for ( int iCell = 0; iCell < nCellCount; ++iCell )
	{
		ASWCellData_t *pCell = cellList[iCell];
		
		int nFixedNPCCount = pCell->m_aFixedNPCList.Count();
		for ( int iNPC = 0; iNPC < nFixedNPCCount; ++iNPC )
		{ 
			SpawnNPCData_t *pNPCData = pCell->m_aFixedNPCList[iNPC];
			if ( pNPCData && pNPCData->m_bIsFeeder )
			{
				fixedNPCList.AddToTail( pNPCData );
			}
		}
	}

	// Nothing to join, spawn away.
	if ( fixedNPCList.Count() == 0 )
		return NULL;

	// Pick one at random.
	int nRandom = RandomInt( 0, fixedNPCList.Count() - 1 );
	fixedNPCList[nRandom]->m_nCount++;
	return fixedNPCList[nRandom];
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
SpawnNPCData_t *CASW_Director_NPC::CreateFixedNPCData( ASWCellData_t *pCell, IASWSpawnDefinitionEntry *pEntry, const CASW_Spawn_Location &spawnPos, CASW_NPC_Group *pGroup )
{
	// Valid cell?
	if ( !pCell )
		return NULL;

	if ( !missionchooser || !missionchooser->SpawnSelection() )
		return NULL;

	// Are we dealing with feeders - special case for now!!!
	// TODO: Figure out a system where this isn't a special case.
	bool bIsFeeder = ( !Q_stricmp( pEntry->GetNPCClassname(), "asw_drone" ) ? true : false );

	// Is there another feeder group with the radius we can attach to?
	if ( bIsFeeder )
	{
		// Attach to a feeder group.
		SpawnNPCData_t *pNPCData = AttachToFeederGroupInRadius( spawnPos.GetPosition(), ASW_DIRECTOR_NPC_FEEDER_RADIUS );
		if ( pNPCData )
			return pNPCData;
	}
	
	// Create a new Start NPC.
	SpawnNPCData_t *pSpawnData = new SpawnNPCData_t;
	if ( !pSpawnData )
		return NULL;

	// Get the spawn definition.
	pSpawnData->m_pSpawnEntry = pEntry;
	pSpawnData->m_nType = ASW_NPC_SPAWN_TYPE_FIXED;
	pSpawnData->m_bIsFeeder = bIsFeeder;
	pSpawnData->m_spawnPos = spawnPos;
	
// 	if ( bIsFeeder )
// 	{
// 		if ( nPlayerCount < 3 )
// 		{
// 			pSpawnData->m_nCount = RandomInt( 1, 2 );
// 		}
// 		else
// 		{
// 			pSpawnData->m_nCount = RandomInt( 2, 3 );
// 		}
// 	}
// 	else
// 	{
		int nMinPerSpawn, nMaxPerSpawn;
		pEntry->GetSpawnCountRange( nMinPerSpawn, nMaxPerSpawn );
		pSpawnData->m_nCount = RandomInt( nMinPerSpawn, nMaxPerSpawn );
//	}

	pSpawnData->m_pGroup = pGroup;

	// Connect it to the cell.
	pCell->m_aFixedNPCList.AddToTail( pSpawnData );
	return pSpawnData;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void DestroyFixedNPCData( ASWCellData_t *pCell, SpawnNPCData_t *pNPCData )
{
	// Valid cell and NPC data.
	if ( !pCell || !pNPCData )
		return;

	// Not doing anything yet!!!
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::FindCellsInRadius( const Vector &vecPos, float flRadius, CUtlVector<ASWCellData_t*> &cellList )
{
	// Get the current cell position.
	int nCellIndex = m_pDirector->GetCellIndexAtPosition( vecPos );
	int nCellX = nCellIndex % m_pDirector->GetCellWidth();
	int nCellY = nCellIndex / m_pDirector->GetCellWidth();

	// Radius in cells.
	int nCellRadiusCount = static_cast<int>( flRadius * ASW_DIRECTOR_OO_CELL_SIZE );

	// Find the start and end in x and y.
	int nStartY = clamp( ( nCellY - nCellRadiusCount ), 0, ( m_pDirector->GetCellHeight() - 1 ) );
	int nEndY = clamp( ( nCellY + nCellRadiusCount ), 0, ( m_pDirector->GetCellHeight() - 1 ) );
	int nStartX = clamp( ( nCellX - nCellRadiusCount ), 0, ( m_pDirector->GetCellWidth() - 1 ) );
	int nEndX = clamp( ( nCellX + nCellRadiusCount ), 0, ( m_pDirector->GetCellWidth() - 1 ) );

	// Fill in the cell list.
	for ( int iCellY = nStartY; iCellY <= nEndY; ++iCellY )
	{
		for ( int iCellX = nStartX; iCellX <= nEndX; ++iCellX )		
		{
			// Does this cell have any data?
			ASWCellData_t *pCell = m_pDirector->GetCell( iCellX, iCellY );
			if ( !pCell )
				continue;

			cellList.AddToTail( pCell );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:Generates a list of cells that are within the spawn radius of the marines.
// Visible cells are marked with the current frame number.
//-----------------------------------------------------------------------------
void CASW_Director_NPC::GenerateSpawnCells()
{
	if ( !ASWGameResource() )
		return;

	// Verify the spawn and visible lists are empty.
	m_aSpawnCells.RemoveAll();
	m_aVisibleCells.RemoveAll();
	m_aSpawnerCells.RemoveAll();

	// Generate the list of visible cells.
	int iMarineResources = ASWGameResource()->GetMaxMarineResources();
	for ( int iMarine = 0; iMarine < iMarineResources; iMarine++ )	
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( iMarine );
		if ( !pMR || !pMR->IsAlive() )
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if ( !pMarine )
			continue;	

		// Get the view radius.
		float flViewRadius = asw_marine_radius_view.GetFloat();
		if ( pMarine->GetCommander() )
		{
			flViewRadius = pMarine->GetCommander()->GetViewRadius();
		}
		float flSpawnerRadius = asw_wanderer_spawn_distance.GetFloat();

		// Number of cells.
		int nViewCells = static_cast<int>( flViewRadius * ASW_DIRECTOR_OO_CELL_SIZE );
		int nSpawnerCells = static_cast<int>( flSpawnerRadius * ASW_DIRECTOR_OO_CELL_SIZE );

		// Get the marine position.
		int nCellIndex = m_pDirector->GetCellIndexAtPosition( pMarine->GetAbsOrigin() );
		int nCellX = nCellIndex % m_pDirector->GetCellWidth();
		int nCellY = nCellIndex / m_pDirector->GetCellWidth();

#if 0	// Debug!
		color32 colorMarine;
		colorMarine.r = 0; colorMarine.g = 255; colorMarine.b = 0; colorMarine.a = 255;
		m_pDirector->DrawCell( nCellIndex, colorMarine );
		NDebugOverlay::Circle( pMarine->GetAbsOrigin(), Vector( 1, 0, 0 ), Vector( 0, 1, 0 ), flViewRadius, 0, 128, 0, 255, true, 0.0f );
		NDebugOverlay::Circle( pMarine->GetAbsOrigin(), Vector( 1, 0, 0 ), Vector( 0, 1, 0 ), flSpawnerRadius, 0, 128, 128, 255, true, 0.0f );
#endif
		int iCellX, iCellY;

		// Mark any cells as visible - we don't spawn into visible cells.
		int nStartY = clamp( ( nCellY - nViewCells ), 0, ( m_pDirector->GetCellHeight() - 1 ) );
		int nEndY = clamp( ( nCellY + nViewCells ), 0, ( m_pDirector->GetCellHeight() - 1 ) );
		int nStartX = clamp( ( nCellX - nViewCells ), 0, ( m_pDirector->GetCellWidth() - 1 ) );
		int nEndX = clamp( ( nCellX + nViewCells ), 0, ( m_pDirector->GetCellWidth() - 1 ) );

		// only check for spawners within these cells
		int nSpawnerStartY = clamp( ( nCellY - nSpawnerCells ), 0, ( m_pDirector->GetCellHeight() - 1 ) );
		int nSpawnerEndY = clamp( ( nCellY + nSpawnerCells ), 0, ( m_pDirector->GetCellHeight() - 1 ) );
		int nSpawnerStartX = clamp( ( nCellX - nSpawnerCells ), 0, ( m_pDirector->GetCellWidth() - 1 ) );
		int nSpawnerEndX = clamp( ( nCellX + nSpawnerCells ), 0, ( m_pDirector->GetCellWidth() - 1 ) );
		
		for ( iCellY = nStartY; iCellY <= nEndY; ++iCellY )
		{
			for ( iCellX = nStartX; iCellX <= nEndX; ++iCellX )		
			{
				ASWCellData_t *pCell = m_pDirector->GetCell( iCellX, iCellY );
				if ( !pCell )
					continue;

				// don't add to the visible list twice
				if ( pCell->m_nVisibleFrame == m_nDirectorFrameCount )
					continue;

				// Tag as visible.
				pCell->m_nVisibleFrame = m_nDirectorFrameCount;

				// Add to visible cells list.
				if ( pCell->m_aSpawnLocations.Count() )
				{
					m_aVisibleCells.AddToTail( pCell );
				}

				// check for spawners
				if ( pCell->m_aSpawners.Count() )
				{
					if ( ( iCellY >= nSpawnerStartY ) && ( iCellY <= nSpawnerEndY ) && ( iCellX >= nSpawnerStartX ) && ( iCellX <= nSpawnerEndX ) )
					{
						m_aSpawnerCells.AddToTail( pCell );
#if 0	// Debug!
						color32 colorMarine;
						colorMarine.r = 0; colorMarine.g = 255; colorMarine.b = 0; colorMarine.a = 255;
						m_pDirector->DrawCell( iCellX, iCellY, colorMarine );
#endif
					}
				}

			}
		}
	}

	// Generate the list of spawnable cells.
	for ( int iMarine = 0; iMarine < iMarineResources; iMarine++ )	
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( iMarine );
		if ( !pMR || !pMR->IsAlive() )
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if ( !pMarine )
			continue;	

		// Get the spawning radius.
		float flSpawnRadius = asw_marine_radius_spawn.GetFloat();
		if ( pMarine->GetCommander() )
		{
			flSpawnRadius = pMarine->GetCommander()->GetSpawnRadius();
		}

		// Number of cells.
		int nSpawnCells = static_cast<int>( flSpawnRadius * ASW_DIRECTOR_OO_CELL_SIZE );

		// Get the marine position.
		int nCellIndex = m_pDirector->GetCellIndexAtPosition( pMarine->GetAbsOrigin() );
		int nCellX = nCellIndex % m_pDirector->GetCellWidth();
		int nCellY = nCellIndex / m_pDirector->GetCellWidth();

		int iCellX, iCellY;

		// Fill in the potential spawn cells.
		int nStartY = clamp( ( nCellY - nSpawnCells ), 0, ( m_pDirector->GetCellHeight() - 1 ) );
		int nEndY = clamp( ( nCellY + nSpawnCells ), 0, ( m_pDirector->GetCellHeight() - 1 ) );
		int nStartX = clamp( ( nCellX - nSpawnCells ), 0, ( m_pDirector->GetCellWidth() - 1 ) );
		int nEndX = clamp( ( nCellX + nSpawnCells ), 0, ( m_pDirector->GetCellWidth() - 1 ) );
		for ( iCellY = nStartY; iCellY <= nEndY; ++iCellY )
		{
			for ( iCellX = nStartX; iCellX <= nEndX; ++iCellX )		
			{
				// Does this cell have any data?
				ASWCellData_t *pCell = m_pDirector->GetCell( iCellX, iCellY );
				if ( !pCell )
					continue;

				// if cell has no spawn locations, then abort
				if ( pCell->m_aSpawnLocations.Count() <= 0 )
					continue;

				// skip visible cells
				if ( !asw_director_spawn_inview.GetBool() && ( pCell->m_nVisibleFrame == m_nDirectorFrameCount ) )
					continue;

				// don't add to the spawn list twice
				if ( pCell->m_nSpawnListFrame == m_nDirectorFrameCount )
					continue;

				// tag as in the spawn list
				pCell->m_nSpawnListFrame = m_nDirectorFrameCount;

				// Add to potential spawn list.
				m_aSpawnCells.AddToTail( pCell );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_Spawn_Location *CASW_Director_NPC::PickRandomSpawnLocation( void ) const
{
	// check if there's somewhere to spawn
	if ( !m_aSpawnCells.Count() )
		return NULL;

	// pick a random cell within our radius
	int nNumCells = m_aSpawnCells.Count();
	int nStartCell = RandomInt( 0, nNumCells - 1 );
	for( int nCellOffset = 0; nCellOffset < nNumCells; nCellOffset++ )
	{
		int nCellNum = ( nStartCell + nCellOffset ) % nNumCells;
		ASWCellData_t *pCell = m_aSpawnCells[ nCellNum ];

		// pick a random spawn location in this cell
		int nNumSpawns = pCell->m_aSpawnLocations.Count();
		int nStartSpawn = RandomInt( 0, nNumSpawns - 1 );
		for( int nSpawnOffset = 0; nSpawnOffset < nNumSpawns; nSpawnOffset++ )
		{
			int nSpawnNum = ( nStartSpawn + nSpawnOffset ) % nNumSpawns;
			CASW_Spawn_Location *pSpawnPos = &pCell->m_aSpawnLocations[ nSpawnNum ];
			if ( CASW_FuncNoSpawns::IsAlienAllowedAt( pSpawnPos->GetPosition() ) )
				return pSpawnPos;
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_Spawner *CASW_Director_NPC::PickRandomSpawner( const char *szAlienClass ) const
{
	// check if there's somewhere to spawn
	if ( !m_aSpawnerCells.Count() )
		return NULL;

	// pick a random cell within our radius
	int nNumCells = m_aSpawnerCells.Count();
	int nStartCell = RandomInt( 0, nNumCells - 1 );
	for( int nCellOffset = 0; nCellOffset < nNumCells; nCellOffset++ )
	{
		int nCellNum = ( nStartCell + nCellOffset ) % nNumCells;
		ASWCellData_t *pCell = m_aSpawnerCells[ nCellNum ];

		// pick a random spawner in this cell
		int nNumSpawners = pCell->m_aSpawners.Count();
		int nStartSpawner = RandomInt( 0, nNumSpawners - 1 );
		for( int nSpawnerOffset = 0; nSpawnerOffset < nNumSpawners; nSpawnerOffset++ )
		{
			int nSpawnerNum = ( nStartSpawner + nSpawnerOffset ) % nNumSpawners;
			CASW_Spawner *pSpawner = pCell->m_aSpawners[ nSpawnerNum ];
			if ( !V_stricmp( szAlienClass, STRING( pSpawner->m_AlienClassName ) ) )
			{
				if ( pSpawner->CanSpawn() )
					return pSpawner;
			}
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::HandleFixedNPCs()
{
	int nSpawnCount = m_aSpawnCells.Count();
	for ( int iSpawn = 0; iSpawn < nSpawnCount; ++iSpawn )
	{
		ASWCellData_t *pCell = m_aSpawnCells[iSpawn];

#if 0	// Debug!!
		if ( pCell->m_aFixedNPCList.Count() )
		{
			color32 color;
			color.r = 255; color.g = 0; color.b = 0; color.a = 255;
			int iCell = m_pDirector->GetCellIndex( pCell );
			Assert( iCell != -1 );
			m_pDirector->DrawCell( iCell, color );
		}
#endif

		int nCellSpawnCount = pCell->m_aFixedNPCList.Count();
		for ( int iCellSpawn = ( nCellSpawnCount - 1 ); iCellSpawn >= 0; --iCellSpawn )
		{
			SpawnNPCData_t *pSpawnData = pCell->m_aFixedNPCList[iCellSpawn];
			if ( pSpawnData )
			{
				SpawnFixedNPCs( pSpawnData );
				delete pSpawnData;
			}
			pCell->m_aFixedNPCList.FastRemove( iCellSpawn );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::SpawnFixedNPCs( SpawnNPCData_t *pSpawnData )
{
	if ( pSpawnData->m_bIsFeeder )
	{
		// Spawn drones feeding around a corpse
		SpawnFeedingGroup( pSpawnData->m_spawnPos, pSpawnData->m_nCount );
	}
	else
	{
		if ( !pSpawnData->m_pGroup )
		{
			pSpawnData->m_pGroup = new CASW_NPC_Group;
		}

		SpawnNPCBatch( pSpawnData, SF_NPC_SHORT_RANGE, ASW_NPC_FLAGS_SLEEP );
	}
}


//-----------------------------------------------------------------------------
// Purpose:  Return spawn interval, based on the type of holdout we're in
//-----------------------------------------------------------------------------
float CASW_Director_NPC::GetHoldoutSpawnTime( CASW_Holdout_t nHoldoutType ) const
{
	if ( nHoldoutType == ASW_HOLDOUT_REGULAR )
	{
		return RandomFloat( asw_group_holdout_interval_min.GetFloat(), asw_group_holdout_interval_max.GetFloat() );
	}

	// finale
	return RandomFloat( asw_group_finale_interval_min.GetFloat(), asw_group_finale_interval_max.GetFloat() );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
float CASW_Director_NPC::GetDefaultSpawnTime() const 
{
	return RandomFloat( asw_group_interval_min.GetFloat(), asw_group_interval_max.GetFloat() );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_Holdout_Control *CASW_Director_NPC::GetHoldoutController( void ) const 
{
	if ( m_pDirector->InState( ASW_DIRECTOR_STATE_HOLDOUT ) )
		return reinterpret_cast<CASW_Holdout_Control*>( m_hHoldoutControl.Get() );
	
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:
// TODO: Move this out of here!  It doesn't belong here!
//-----------------------------------------------------------------------------
void CASW_Director_NPC::UpdateGroupSounds()
{
	// Calculate the horde buildup sound.
	if ( ASWGameResource() )
	{
		// update horde build up sound
		float flTargetGroupVolume = 0;
		if ( m_pDirector->InState( ASW_DIRECTOR_STATE_HOLDOUT ) )
		{
			// No horde buildup volume in these situations!
		}
		else if ( m_HordeSpawnTimer.HasStarted() && m_HordeSpawnTimer.GetRemainingTime() < asw_horde_build_up_time.GetFloat() )
		{
			float flTotalTime = m_HordeSpawnTimer.GetElapsedTime() + m_HordeSpawnTimer.GetRemainingTime();
			if ( flTotalTime < asw_horde_build_up_time.GetFloat() )
			{
				flTargetGroupVolume = clamp( 1.0f - m_HordeSpawnTimer.GetRemainingRatio(), 0, 1.0f );
			}
			else
			{
				flTargetGroupVolume = 1.0f - clamp( m_HordeSpawnTimer.GetRemainingTime() / asw_horde_build_up_time.GetFloat(), 0, 1.0f );
			}
		}
		ASWGameResource()->m_flHordeBuildUpVolume = Approach( flTargetGroupVolume, ASWGameResource()->m_flHordeBuildUpVolume, 0.5f );		
	}

	// Update actual group sound per player.
	for ( int iClient = 1; iClient <= gpGlobals->maxClients; ++iClient )	
	{
		CASW_Player* pPlayer = dynamic_cast<CASW_Player*>( UTIL_PlayerByIndex( iClient ) );
		if ( pPlayer && pPlayer->IsConnected() )
		{
			UpdateGroupSoundsForPlayer( pPlayer );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
// TODO: Move this out of here!  It doesn't belong here!
//-----------------------------------------------------------------------------
void CASW_Director_NPC::UpdateGroupSoundsForPlayer( CASW_Player *pPlayer )
{
	CASW_Marine *pMarine = pPlayer->GetMarine();
	if ( !pMarine )
	{
		pMarine = pPlayer->GetSpectatingMarine();
	}

	if ( !pMarine || ( ASWGameRules() && ASWGameRules()->GetGameState() != ASW_GS_INGAME ) )
	{
		pPlayer->m_flHordeDistance = 0;
		pPlayer->m_flHordeSize = 0;
		return;
	}

	// find the most significant horde for this player
	CASW_NPC_Horde_Group *pChosen = NULL;
	float flChosenScore = 0;
	for ( int iGroup = m_ActiveGroups.Count() - 1; iGroup >= 0 ; --iGroup )
	{
		CASW_NPC_Horde_Group *pGroup = m_ActiveGroups[iGroup];
		bool bHordeEmpty = pGroup->GetNumNPCs() <= 0 && pGroup->GetLargestSize() > 0;
		bool bHordeExpired = gpGlobals->curtime > pGroup->GetCreationTime() + asw_horde_sound_max_duration.GetFloat();
		if ( bHordeEmpty || bHordeExpired )
		{
			// Delete empty groups
			m_ActiveGroups.Remove( iGroup );
			delete pGroup;
			continue;
		}

		float flDist = pGroup->GetGroupPosition().DistTo( pMarine->GetAbsOrigin() );
		flDist = 1.0f - ( flDist / 2048.0f );
		float flScore = pGroup->GetNumNPCs() * flDist;
		if ( !pChosen || flScore > flChosenScore )
		{
			pChosen = m_ActiveGroups[iGroup];
			flChosenScore = flScore;
		}
	}

	if ( !pChosen )
	{
		pPlayer->m_flHordeDistance = 0;
		pPlayer->m_flHordeSize = 0;
		return;
	}

	// TODO: Actually calculate the desired volumes here and send those instead? so evil clients can't make use of these exact positions
	pPlayer->m_flHordeDistance = pChosen->GetGroupPosition().DistTo( pMarine->GetAbsOrigin() );
	pPlayer->m_flHordeSize = pChosen->GetHordeVolume();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CBaseEntity* CASW_Director_NPC::SpawnNPCAt( const char *szNPCClass, int nSpawnType, const Vector &vecPos, const QAngle &angle, int iAddSpawnFlags, CASW_NPC_Group *pGroup, int iASWFlags )
{
	// Suppress alien creation.
	bool bNPCBoss = ( ( iASWFlags & ASW_NPC_FLAGS_BOSS ) != 0 );
	bool bNPCRespawner = ( ( iASWFlags & ASW_NPC_FLAGS_RESPAWNER ) != 0 );
	if ( !( bNPCBoss || bNPCRespawner ) )
	{
		if ( asw_director_max_npcs_in_view.GetInt() < ASWDirector()->NPCInViewCount() )
			return NULL;
	}

	CBaseEntity	*pEntity = NULL;	
	pEntity = CreateEntityByName( szNPCClass );
	if ( !pEntity )
		return NULL;
	CAI_BaseNPC	*pNPC = dynamic_cast<CAI_BaseNPC*>(pEntity);

	if ( pNPC )
	{
		//pNPC->AddSpawnFlags( SF_NPC_FALL_TO_GROUND );
		pNPC->AddSpawnFlags( iAddSpawnFlags );
	}

	CASW_Alien *pAlien = dynamic_cast< CASW_Alien* >( pEntity );
	if ( pAlien )
		pAlien->SetSpawnType( nSpawnType );

	// Strip pitch and roll from the spawner's angles. Pass only yaw to the spawned NPC.
	QAngle angles = angle;
	angles.x = 0.0;
	angles.z = 0.0;	
	pEntity->SetAbsOrigin( vecPos );	
	pEntity->SetAbsAngles( angles );

	IASW_Spawnable_NPC* pSpawnable = dynamic_cast<IASW_Spawnable_NPC*>(pEntity);
	ASSERT(pSpawnable);	
	if ( !pSpawnable )
	{
		Warning("NULL Spawnable Ent in CASW_Director_NPC::SpawnNPCAt - %s\n", szNPCClass );
		UTIL_Remove(pEntity);
		return NULL;
	}

	if ( iASWFlags & ASW_NPC_FLAGS_BURROWED )
	{
		pSpawnable->StartBurrowed( true );
	}

	pEntity->Activate();

	// give our aliens the orders	
	if ( pAlien )
	{
		if ( iAddSpawnFlags & SF_NPC_SHORT_RANGE )
		{
			pAlien->SetMotive( ASW_MOTIVE_HIBERNATE, pEntity->GetAbsOrigin(), NULL );
		}
		else
		{
			pAlien->SetMotive( ASW_MOTIVE_MOVE_TO_NEAREST_MARINE, vec3_origin, NULL );
		}

		if ( iASWFlags & ASW_NPC_FLAGS_SLEEP )
		{
			pAlien->SendBehaviorEvent( NULL, BEHAVIOR_EVENT_SLEEP, 0, true );
		}
	}

	if ( pGroup )
	{
		pGroup->AddNPC( pSpawnable );
	}

	DispatchSpawn( pEntity );

#ifdef SHOW_SPAWN_LOCATIONS
	TSpawnLocation	*pLocation = new TSpawnLocation;

	pLocation->vCenter = vecPos;
	strcpy( pLocation->m_Name, szNPCClass );
	m_DebugLocations.AddToHead( pLocation );
#endif	// #ifdef SHOW_SPAWN_LOCATIONS

	// Check to see if we have a target...if so.  Add it.
	if ( pNPC && pGroup && ( pGroup->m_hTarget.IsValid() ) )
	{
		CBaseEntity *pEntityTarget = pGroup->m_hTarget.Get();
		if ( pEntityTarget )
		{
			pNPC->SetEnemy( pEntityTarget );
			pNPC->UpdateEnemyMemory( pEntityTarget, pEntityTarget->GetAbsOrigin() );
		}
	}

	return pEntity;
}


//-----------------------------------------------------------------------------
// Purpose:
// returns HULL_NONE on failure
// Todo: Figure this out - it is baaaddd!
//-----------------------------------------------------------------------------
Hull_t CASW_Director_NPC::GetNPCHullTypeFromClass( const char *szNPCClass )
{
	if ( !Q_stricmp( szNPCClass, "asw_boomer" ) ) return HULL_LARGE;
	else if ( !Q_stricmp( szNPCClass, "asw_boomer_mini" ) ) return HULL_MEDIUMBIG;
	else if ( !Q_stricmp( szNPCClass, "asw_drone" ) ) return HULL_MEDIUMBIG;
	else if ( !Q_stricmp( szNPCClass, "asw_drone_jumper" ) ) return HULL_MEDIUMBIG;
	else if ( !Q_stricmp( szNPCClass, "asw_drone_uber" ) ) return HULL_LARGE;
	else if ( !Q_stricmp( szNPCClass, "asw_harvester" ) ) return HULL_WIDE_SHORT;
	else if ( !Q_stricmp( szNPCClass, "asw_houndeye" ) ) return HULL_WIDE_SHORT;
	else if ( !Q_stricmp( szNPCClass, "asw_hydra" ) ) return HULL_HUMAN;
	else if ( !Q_stricmp( szNPCClass, "asw_meatbug" ) ) return HULL_MEDIUMBIG;
	else if ( !Q_stricmp( szNPCClass, "asw_meatbug_fast" ) ) return HULL_HUMAN;
	else if ( !Q_stricmp( szNPCClass, "asw_mortar_bug" ) ) return HULL_MEDIUMBIG;
	else if ( !Q_stricmp( szNPCClass, "asw_parasite" ) ) return HULL_TINY;
	else if ( !Q_stricmp( szNPCClass, "asw_parasite_defanged" ) ) return HULL_TINY;
	else if ( !Q_stricmp( szNPCClass, "asw_queen" ) ) return HULL_LARGE_CENTERED;
	else if ( !Q_stricmp( szNPCClass, "asw_runner" ) ) return HULL_MEDIUMBIG;
	else if ( !Q_stricmp( szNPCClass, "asw_shaman" ) ) return HULL_MEDIUM;
	else if ( !Q_stricmp( szNPCClass, "asw_shield_bug" ) ) return HULL_LARGE_CENTERED;
	else if ( !Q_stricmp( szNPCClass, "asw_spitterbug" ) ) return HULL_WIDE_SHORT;
	else if ( !Q_stricmp( szNPCClass, "asw_ranger" ) ) return HULL_MEDIUMBIG;
	else if ( !Q_stricmp( szNPCClass, "asw_antlion" ) ) return HULL_MEDIUMBIG;
	else if ( !Q_stricmp( szNPCClass, "asw_headcrab" ) ) return HULL_TINY;
	else if ( !Q_stricmp( szNPCClass, "asw_headcrab_fast" ) ) return HULL_TINY;
	else if ( !Q_stricmp( szNPCClass, "asw_headcrab_poison" ) ) return HULL_TINY;
	else if ( !Q_stricmp( szNPCClass, "asw_antlion_guard" ) ) return HULL_LARGE;
	else if ( !Q_stricmp( szNPCClass, "asw_combine" ) ) return HULL_HUMAN;

	return HULL_NONE;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::GetNPCBounds( const char *szNPCClass, Vector &vecMins, Vector &vecMaxs )
{
	Hull_t hull = GetNPCHullTypeFromClass( szNPCClass );
	if ( hull != HULL_NONE )
	{
		vecMins = NAI_Hull::Mins( hull );
		vecMaxs = NAI_Hull::Maxs( hull );
		return true;
	}
	else
	{
		return false;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Spawn a group of aliens at the target point.
//-----------------------------------------------------------------------------
int CASW_Director_NPC::SpawnNPCBatch( SpawnNPCData_t *pSpawn, int iAddSpawnFlags, int iASWFlags )
{
	VPROF_BUDGET( "CASW_Director_NPC::SpawnNPCBatch", VPROF_BUDGETGROUP_NPCS );

	unsigned int iSpawned = 0;
	for( int i = 0; ( i < ASW_NUM_SPAWN_OFFSETS ) && ( iSpawned < pSpawn->m_nCount ) ; i++ )
	{
		if ( pSpawn->m_spawnPos.CanSpawnAtLocation( i ) )
		{
			Vector vecPosition = pSpawn->m_spawnPos.GetPosition( i ) + Vector( 0, 0, 32 );
			CBaseEntity *pEnt = SpawnNPCAt( pSpawn->m_pSpawnEntry->GetNPCClassname(), pSpawn->m_nType, vecPosition, QAngle( 0, RandomFloat(0, 360), 0 ), iAddSpawnFlags, pSpawn->m_pGroup, pSpawn->m_iASWFlags | iASWFlags );
			if ( pEnt )
			{
				iSpawned++;
				if ( asw_director_debug.GetBool() )
				{
					NDebugOverlay::Cross3D( vecPosition, 20.0f, 128, 64, 0, true, 40.0f );
				}
			}
		}
	}

	return iSpawned;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::SpawnFeedingGroup( const CASW_Spawn_Location &spawnPos, int nNPCCount )
{
	static const char *corpseModels[] =
	{
		"models/swarmprops/MiscDeco/queenlaircorpsemodel1.mdl",
		"models/swarmprops/MiscDeco/queenlaircorpsemodel2.mdl",
		"models/swarmprops/MiscDeco/queenlaircorpsemodel3.mdl",
		"models/swarmprops/MiscDeco/queenlaircorpsemodel4.mdl"
	};

	CBaseAnimating *pCorpse = (CBaseAnimating*) CreateEntityByName( "prop_dynamic" );
	pCorpse->SetModel( corpseModels[ RandomInt( 0, NELEMS( corpseModels ) - 1 ) ] );
	pCorpse->SetName( AllocPooledString("FeedingCorpse") );
	pCorpse->SetSolid( SOLID_NONE );	
	pCorpse->SetAbsOrigin( spawnPos.GetPosition() );
	pCorpse->SetAbsAngles( QAngle( 90, RandomFloat( 0, 360 ), 0 ) );
	pCorpse->AddSpawnFlags( SF_DYNAMICPROP_NO_VPHYSICS );	
	//pCorpse->AddSpawnFlags( SF_PHYSPROP_MOTIONDISABLED );
	pCorpse->Spawn();
	pCorpse->SetMoveType( MOVETYPE_NONE );

	const char *szAlienClass = "asw_drone";
	Vector vecMins, vecMaxs;
	GetNPCBounds( szAlienClass, vecMins, vecMaxs );

	float flAngle = 360.0f / nNPCCount;
	for ( int i = 0; i < nNPCCount; i++ )
	{
		QAngle dir( 0, flAngle * i , 0 );
		Vector forward;
		AngleVectors( dir, &forward );
		Vector vecSpawnPos = spawnPos.GetPosition() + forward * RandomFloat( 20, 60.0f );
		dir[YAW] += 180.0f;
		//FIXME: this can be done in CASW_Spawn_Location when it is initialized in InitFixedNPCs
		if ( !ValidSpawnPoint( vecSpawnPos, vecMins, vecMaxs, true, 740.0f ) )
			continue;

		// Create a drone.
		CASW_Drone_Advanced *pDrone = dynamic_cast<CASW_Drone_Advanced*>( SpawnNPCAt( szAlienClass, ASW_NPC_SPAWN_TYPE_FIXED, vecSpawnPos, dir, SF_NPC_SHORT_RANGE, NULL, ASW_NPC_FLAGS_FEEDER ) );
		if ( pDrone )
		{
			// Determine whether or not the drone is a screamer.
			pDrone->DetermineScreamer();

			// Set the drone feeding.
			pDrone->SetFood( pCorpse );
		}
	}	
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::LineBlockedByGeometry( const Vector &vecSrc, const Vector &vecEnd )
{
	trace_t tr;
	UTIL_TraceLine( vecSrc,
		vecEnd, MASK_SOLID_BRUSHONLY, 
		NULL, COLLISION_GROUP_NONE, &tr );

	return ( tr.fraction != 1.0f );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::ValidSpawnPoint( const Vector &vecPosition, const Vector &vecMins, const Vector &vecMaxs, bool bCheckGround, float flMarineNearDistance )
{
	if ( !CASW_FuncNoSpawns::IsAlienAllowedAt( vecPosition ) )
		return false;

	// check if we can fit there
	trace_t tr;
	UTIL_TraceHull( vecPosition,
		vecPosition + Vector( 0, 0, 1 ),
		vecMins,
		vecMaxs,
		MASK_NPCSOLID,
		NULL,
		COLLISION_GROUP_NONE,
		&tr );

	if( tr.fraction != 1.0 )
		return false;

	// check there's ground underneath this point
	if ( bCheckGround )
	{
		UTIL_TraceHull( vecPosition + Vector( 0, 0, 1 ),
			vecPosition - Vector( 0, 0, 64 ),
			vecMins,
			vecMaxs,
			MASK_NPCSOLID,
			NULL,
			COLLISION_GROUP_NONE,
			&tr );

		if( tr.fraction == 1.0 )
			return false;
	}

	if ( flMarineNearDistance > 0 )
	{
		CASW_Game_Resource* pGameResource = ASWGameResource();
		float distance = 0.0f;
		for ( int i=0 ; i < pGameResource->GetMaxMarineResources() ; i++ )
		{
			CASW_Marine_Resource* pMR = pGameResource->GetMarineResource(i);
			if ( pMR && pMR->GetMarineEntity() && pMR->GetMarineEntity()->GetHealth() > 0 )
			{
				distance = pMR->GetMarineEntity()->GetAbsOrigin().DistTo( vecPosition );
				if ( distance < flMarineNearDistance )
				{
					return false;
				}
			}
		}
	}

#ifdef SHOW_SPAWN_LOCATIONS
	TSpawnLocation	*pLocation = new TSpawnLocation;

	pLocation->vCenter = vecPosition;
	pLocation->vMin = vecMins;
	pLocation->vMax = vecMaxs;
	pLocation->m_Name[ 0 ] = NULL;
	m_DebugLocations.AddToHead( pLocation );
#endif	// #ifdef SHOW_SPAWN_LOCATIONS

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
SpawnNPCData_t *CASW_Director_NPC::CreateSpawnData()
{	
	SpawnNPCData_t *pSpawnData = new SpawnNPCData_t;
	if ( pSpawnData )
	{
		m_aSpawnList.AddToTail( pSpawnData );
	}

	return pSpawnData;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::DestroySpawnData( SpawnNPCData_t *pSpawnData )
{	
	// Valid spawn data?
	if ( !pSpawnData )
		return;

	// Remove the spawn data from the list.
	m_aSpawnList.FindAndRemove( pSpawnData );

	// Destroy.
	delete pSpawnData;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_NPC::OnMarinesReadyToLeave()
{
	Msg( "CASW_Director_NPC::OnMarinesReadyToLeave\n");
	// check for spawning a boss in the escape room
	if ( !m_bSpawnedBoss )
	{
		SpawnBosses();
		m_bSpawnedBoss = true;
	}
	else
	{
		Msg( "Already spawned boss\n" );
	}
}

//-----------------------------------------------------------------------------
// Purpose:  Spawn a boss in each of the rooms marked with the boss tag
//-----------------------------------------------------------------------------
void CASW_Director_NPC::SpawnBosses()
{
	if ( !missionchooser || !missionchooser->RandomMissions() || !missionchooser->SpawnSelection() )
		return;

	Msg( "CASW_Director_NPC::SpawnBosses" );	

	IASW_Random_Missions *pRandomMissions = missionchooser->RandomMissions();
	if ( !pRandomMissions->ValidMapLayout() )
		return;

	int iNumRooms = pRandomMissions->GetNumRooms();
	for ( int i = 0; i < iNumRooms; i++ )
	{
		IASW_Room_Details *pRoom = pRandomMissions->GetRoomDetails( i );
		if ( pRoom && pRoom->HasTag( "Boss" ) )
		{
			IASWSpawnDefinition *pSpawnDef = missionchooser->SpawnSelection()->GetSpawnDefinition( ASW_NPC_SPAWN_TYPE_BOSS );
			if ( pSpawnDef && pSpawnDef->GetEntryCount() > 0 )
			{
				// TODO: Support more than just the first alien type in the spawn def

				IASWSpawnDefinitionEntry *pEntry = pSpawnDef->GetEntry( 0 );

				Vector vecSpawnPos = vec3_origin;
				Hull_t iHull = GetNPCHullTypeFromClass( pEntry->GetNPCClassname() );
				if ( GetBossSpawnPosition( iHull, pRoom, &vecSpawnPos ) )
				{
					vecSpawnPos += Vector( 0, 0, 10 );	// spawn him slightly off the floor to stop him falling through the floor in some rooms.
					NDebugOverlay::Line( vecSpawnPos + Vector(0, 0, 50), vecSpawnPos, 255, 255, 0, false, 120 );

					QAngle angFacing = vec3_angle;
					CASW_Alien *pBoss = dynamic_cast<CASW_Alien*>( SpawnNPCAt( pEntry->GetNPCClassname(), ASW_NPC_SPAWN_TYPE_BOSS, vecSpawnPos, angFacing ) );
					if ( pBoss )
					{
						pBoss->SetAlienQuality( NPC_QUALITY_ELITE );
					}
				}
				else
				{
					Warning( "Failed to get boss position\n" );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Find a valid spawn position within specified room
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::GetBossSpawnPosition( Hull_t iHull, IASW_Room_Details *pRoom, Vector *pSpawnPos )
{
	if ( !missionchooser || !missionchooser->RandomMissions() || !pRoom )
		return false;

	Vector vecBossRoom = pRoom->WorldSpaceCenter();

	Vector vecMins = NAI_Hull::Mins( iHull );
	Vector vecMaxs = NAI_Hull::Maxs( iHull );

	// walk all nodes trying to find the best one.
	const int iTotalNodes = g_pBigAINet->NumNodes();

	float flBestScore = FLT_MAX;
	const CAI_Node *pBestNode = NULL;
	for ( int iNode = 0 ; iNode < iTotalNodes ; iNode++ )
	{
		CAI_Node *pNode = g_pBigAINet->GetNode( iNode );
		// filters....
		if ( !pNode || pNode->GetType() != NODE_GROUND )
			continue;

		Vector vecNodePos = pNode->GetPosition( iHull );

		if ( !CASW_FuncNoSpawns::IsAlienAllowedAt( vecNodePos ) )
			continue;

		Vector vHereToThere = vecNodePos - vecBossRoom;

		const float flDistToTest = vHereToThere.Length2D();
		if ( flDistToTest < flBestScore )
		{
			// see if there's room at this node
			if ( ValidSpawnPoint( vecNodePos, vecMins, vecMaxs, false ) )
			{
				flBestScore = flDistToTest;
				pBestNode = pNode;
			}
		}
	}

	if ( flBestScore < 0 )
	{
		char buffer[256];
		buffer[0] = 0;
		pRoom->GetFullRoomName( buffer, 256 );
		Warning( "Failed to find boss spawn node for room %s\n", buffer );
	}
	if ( pBestNode )
	{
		*pSpawnPos = pBestNode->GetPosition( iHull );
		return true;
	}
	return false;
}

#if 0
//-----------------------------------------------------------------------------
// Purpose: Use this to check spawners for aliens that 
//-----------------------------------------------------------------------------
bool CASW_Director_NPC::CheckSpawnerNPC( const char *szAlienClass, CBaseEntity *pEnt )
{
	if ( asw_allow_all_aliens.GetBool() )
		return true;

	// if we have the entity, check it's actually an alien, so we don't remove marines, etc.
	if ( pEnt )
	{
		if ( !dynamic_cast< IASW_Spawnable_NPC* >( pEnt ) )
			return true;
	}
	for ( int t = 0; t < ASW_NPC_SPAWN_TYPE_COUNT; t++ )
	{
		for ( int i = 0; i < m_SpawnDefs[t].Count(); i++ )
		{
			if ( m_SpawnDefs[t][i]->ContainsAlienClass( szAlienClass ) )
				return true;
		}
	}
	return false;
}
#endif

#if 0
//-----------------------------------------------------------------------------
// Purpose:  checks all placed aliens and asw_spawners for any alien types that aren't allowed for this spawn set
//-----------------------------------------------------------------------------
void CASW_Director_NPC::SetSpawnerNPC()
{

	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = gEntList.NextEnt( pEntity ) ) != NULL )
	{
		// See if this NPC is allowed in this mission.
		bool bAllowed = true;
		if ( missionchooser )
		{
			if ( !missionchooser->IsAvailableNPC( pEntity->GetClassname() ) )
			{
				bAllowed = false;
			}
		}

		if ( pEntity->IsNPC() && !bAllowed )
		{
			if ( asw_spawn_selection_debug.GetBool() )
			{
				Msg( "[AS] Removing placed alien %d %s\n", pEntity->entindex(), pEntity->GetClassname() );
			}
			UTIL_Remove( pEntity );
		}
	}

	for ( int nSpawner = 0; nSpawner < ISpawnerAutoList::AutoList().Count(); ++nSpawner )
	{
		CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ nSpawner ] );	
		if ( pSpawner )
		{
			if ( !IsAlienAllowedInThisMission( STRING( pSpawner->m_AlienClassName ) ) )
			{
				// default spawners back to drones
				if ( asw_spawn_selection_debug.GetBool() )
				{
					Msg( "[AS] Switching asw_spawner %d from %s to asw_drone\n", pSpawner->entindex(), STRING( pSpawner->m_AlienClassName ) );
				}
				pSpawner->m_AlienClassName = MAKE_STRING( "asw_drone" );
				pSpawner->m_AlienClassNum = 0;
			}
		}
	}
}
#endif

#if 0
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Director_NPC::InitPlacedSpawners()
{
	for ( int nSpawner = 0; nSpawner < ISpawnerAutoList::AutoList().Count(); ++nSpawner )
	{
		CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ nSpawner ] );	

	}
}
#endif

void CASW_Director_NPC::InitCombatArenas()
{
	m_aCombatArenas.PurgeAndDeleteElements();

	if ( !missionchooser || !missionchooser->RandomMissions() )
		return;

	IASW_Random_Missions *pRandomMissions = missionchooser->RandomMissions();
	if ( !pRandomMissions->ValidMapLayout() )
		return;

	// go through every room in the layout marked as a combat arena
	int nRooms = pRandomMissions->GetNumRooms();
	for ( int i = 0; i < nRooms; i++ )
	{
		IASW_Room_Details *pRoom = pRandomMissions->GetRoomDetails( i );
		if ( !pRoom || !pRoom->HasTag( "Combat Arena" ) )
			continue;

		// gather up all spawners in this room
		// TODO: handle spawning multiple combat arenas per room, based on egg clustering

		Vector vecMins, vecMaxs;
		pRoom->GetWorldBounds( &vecMins, &vecMaxs );
		vecMins.z = -FLT_MAX;
		vecMaxs.z = FLT_MAX;

		CASW_Combat_Arena *pArena = NULL;
		
		char buf[MAX_PATH];
		pRoom->GetFullRoomName( buf, MAX_PATH );

		Msg( "Combat Arena Room %d %s:\n", i, buf );

		int iSpawnerCount = 0;
		for ( int nSpawner = 0; nSpawner < ISpawnerAutoList::AutoList().Count(); ++nSpawner )
		{
			CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ nSpawner ] );
			if ( pSpawner )
			{
				Vector vecPos = pSpawner->GetAbsOrigin();
				Msg( " spawner %d pos %f %f %f\n", pSpawner->entindex(), VectorExpand( vecPos ) );
				if ( !vecPos.WithinAABox( vecMins, vecMaxs ) )
					continue;

				if ( pSpawner )
				{
					Msg( "  Ent %d %s classify=%d\n", pSpawner->entindex(), pSpawner->GetClassname(),pSpawner->Classify() );
				}
				if ( !pArena )
				{
					pArena = new CASW_Combat_Arena();
					m_aCombatArenas.AddToTail( pArena );
				}
				pSpawner->SetCombatArena( pArena );
				iSpawnerCount++;
			}
		}

		if ( iSpawnerCount <= 0 )
		{
			Warning( "Combat arena with no spawners in!\n" );
		}
	}
}

ConVar asw_combat_arena_share_dist( "asw_combat_arena_share_dist", "700.0f", FCVAR_CHEAT, "Distance at which combat arena music is shared between marines" );

void CASW_Director_NPC::UpdateCombatArenas()
{
	if ( !ASWGameResource() )
		return;

	int nArenas = m_aCombatArenas.Count();
	for ( int i = 0; i < nArenas; i++ )
	{
		m_aCombatArenas[ i ]->UpdateMarineEngagement();
	}

	for ( int i = 0; i < ASW_MAX_MARINE_RESOURCES; i++ )
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( i );
		if ( !pMR )
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if ( !pMarine )
		{
			pMR->SetActiveCombatArena( false );
			continue;
		}
		
		// is this marine engaged in any combat arena?
		// TODO: Also check if a nearby marine is engaged, so music for nearby marines is the same
		bool bEngaged = false;
		for ( int k = 0; k < nArenas; k++ )
		{
			if ( m_aCombatArenas[ k ]->IsMarineEngaged( i ) )
			{
				bEngaged = true;
				break;
			}
		}
		pMR->SetActiveCombatArena( bEngaged );
	}

	// aggregate engagement
	for ( int i = 0; i < ASW_MAX_MARINE_RESOURCES; i++ )
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( i );
		if ( !pMR || pMR->IsActiveCombatArena() )
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if ( !pMarine )
			continue;

		// see if any other nearby marine is engaged
		for ( int k = 0; k < ASW_MAX_MARINE_RESOURCES; k++ )
		{
			if ( k == i )
				continue;

			CASW_Marine_Resource *pOtherMR = ASWGameResource()->GetMarineResource( k );
			if ( !pOtherMR )
				continue;

			if ( pOtherMR->IsActiveCombatArena() )
			{
				CASW_Marine *pOtherMarine = pOtherMR->GetMarineEntity();
				if ( pOtherMarine && pOtherMarine->GetAbsOrigin().DistTo( pMarine->GetAbsOrigin() ) < asw_combat_arena_share_dist.GetFloat() )
				{
					pMR->SetActiveCombatArena( true );
					break;
				}
			}
		}
	}
};

//-----------------------------------------------------------------------------
// Purpose: creates a batch of aliens at the mouse cursor
//-----------------------------------------------------------------------------
void asw_alien_batch_f( const CCommand& args )
{
	MDLCACHE_CRITICAL_SECTION();

	bool allowPrecache = CBaseEntity::IsPrecacheAllowed();
	CBaseEntity::SetAllowPrecache( true );

	// find spawn point
	CASW_Player* pPlayer = ToASW_Player(UTIL_GetCommandClient());
	if (!pPlayer)
		return;
	CASW_Marine *pMarine = pPlayer->GetMarine();
	if (!pMarine)
		return;
	trace_t tr;
	Vector forward;

	AngleVectors( pMarine->EyeAngles(), &forward );
	UTIL_TraceLine(pMarine->EyePosition(),
		pMarine->EyePosition() + forward * 300.0f,MASK_SOLID, 
		pMarine, COLLISION_GROUP_NONE, &tr );
	if ( tr.fraction != 0.0 )
	{
		// trace to the floor from this spot
		Vector vecSrc = tr.endpos;
		UTIL_TraceLine( vecSrc + Vector(0, 0, 12),
			vecSrc - Vector( 0, 0, 512 ) ,MASK_SOLID, 
			pMarine, COLLISION_GROUP_NONE, &tr );
		tr.endpos.z += 64;

		if ( ASWDirector() && missionchooser )
		{
			SpawnNPCData_t spawnData;
			IASWSpawnDefinition *pSpawnDef = missionchooser->SpawnSelection()->GetSpawnDefinition( ASW_NPC_SPAWN_TYPE_WANDERER );
			if ( pSpawnDef && pSpawnDef->GetEntryCount() > 0 )
			{
				// TODO: Support more than just the first alien type in the spawn def
				spawnData.m_pSpawnEntry = pSpawnDef->GetEntry( 0 );
				spawnData.m_nType = ASW_NPC_SPAWN_TYPE_WANDERER;
				spawnData.m_nCount = 25;
				spawnData.m_spawnPos.SetPosition( tr.endpos, HULL_MEDIUMBIG );
				spawnData.m_pGroup = NULL;

				ASWDirector()->SpawnNPCBatch( &spawnData, 0, 0 );
			}
		}
	}

	CBaseEntity::SetAllowPrecache( allowPrecache );
}

static ConCommand asw_alien_batch("asw_alien_batch", asw_alien_batch_f, "Creates a batch of aliens at the cursor", FCVAR_GAMEDLL | FCVAR_CHEAT);


//-----------------------------------------------------------------------------
// Purpose: Makes the director spawn a horde
//-----------------------------------------------------------------------------
void asw_spawn_horde_f( const CCommand& args )
{
	CASW_Player* pPlayer = ToASW_Player( UTIL_GetCommandClient() );
	if ( !pPlayer )
		return;
	CASW_Marine *pMarine = pPlayer->GetMarine();
	if ( !pMarine )
		return;

	ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_REQUEST_HORDE, RandomInt( 1, 2 ), (int) pMarine );
}

static ConCommand asw_spawn_horde("asw_spawn_horde", asw_spawn_horde_f, "Creates a batch of aliens at the cursor", FCVAR_GAMEDLL | FCVAR_CHEAT);

//=============================================================================
//
// Combat arenas
//
CASW_Combat_Arena::CASW_Combat_Arena()
{
	m_iRoomIndex = -1;
	for ( int i = 0; i < ASW_MAX_MARINE_RESOURCES; i++ )
	{
		m_aMarineEngagement[ i ] = ARENA_NOT_ENGAGED;
	}
}

void CASW_Combat_Arena::UpdateMarineEngagement()
{
	if ( !ASWGameResource() )
		return;

	bool bAtLeastOneMarineEngaged = false;
	bool bAtLeastOneMarinePreviouslyEngaged = false;
	for ( int i = 0; i < ASW_MAX_MARINE_RESOURCES; i++ )
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( i );
		if ( !pMR )
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if ( !pMarine )
			continue;

		// check marine's target slots
		bool bEngaged = false;
		for ( int k = 0; k < NUM_TARGET_SLOT_TYPES && !bEngaged; k++ )
		{
			int nCount = pMarine->GetNumEntitiesTargeting( (TargetSlot_t) k );
			for ( int e = 0; e < nCount; e++ )
			{
				CBaseEntity *pEnemy = pMarine->GetEntityInTargetSlot( (TargetSlot_t) k, e );
				if ( pEnemy && IsAlienClass( pEnemy->Classify() ) )
				{
					CASW_Alien *pAlien = assert_cast< CASW_Alien* >( pEnemy );
					if ( pAlien->GetCombatArena() == this )
					{
						bEngaged = true;
						break;
					}
				}
			}
		}

		if ( bEngaged )
		{
			// when marine is targeted by an alien from this combat arena, we mark him as engaged
			m_aMarineEngagement[ i ] = ARENA_ENGAGED;
			bAtLeastOneMarineEngaged = true;
		}
		else if ( m_aMarineEngagement[ i ] != ARENA_NOT_ENGAGED )
		{
			// if marine is no longer targeted, but was previously, then we track that
			m_aMarineEngagement[ i ] = ARENA_PREVIOUSLY_ENGAGED;
			bAtLeastOneMarinePreviouslyEngaged = true;
		}
	}

	// if all marines are marked as 'previously engaged' but aren't currently targeted, then the combat arena is over
	if ( !bAtLeastOneMarineEngaged && bAtLeastOneMarinePreviouslyEngaged )
	{
		for ( int i = 0; i < ASW_MAX_MARINE_RESOURCES; i++ )
		{
			m_aMarineEngagement[ i ] = ARENA_NOT_ENGAGED;
		}
	}
}

bool CASW_Combat_Arena::IsMarineEngaged( int iMarineResourceIndex )
{
	if ( iMarineResourceIndex < 0 || iMarineResourceIndex >= ASW_MAX_MARINE_RESOURCES )
		return false;

	return m_aMarineEngagement[ iMarineResourceIndex ] > ARENA_NOT_ENGAGED;
}




void asw_spawner_list_f( const CCommand &args )
{
	Msg( "Spawner list has %d entries\n", ISpawnerAutoList::AutoList().Count() );
	for ( int k = 0; k < ISpawnerAutoList::AutoList().Count(); ++k )
	{
		CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ k ] );
		Vector vecPos = pSpawner->GetAbsOrigin();
		Msg( " spawner %d pos %f %f %f\n", pSpawner->entindex(), VectorExpand( vecPos ) );
	}
}

ConCommand asw_spawner_list( "asw_spawner_list", asw_spawner_list_f, "Lists all spawners in the auto list", FCVAR_CHEAT );
