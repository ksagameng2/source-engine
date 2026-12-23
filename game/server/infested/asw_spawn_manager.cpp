#include "cbase.h"
#include "asw_spawn_manager.h"
#include "asw_marine.h"
#include "asw_marine_resource.h"
#include "asw_game_resource.h"
#include "iasw_spawnable_npc.h"
#include "asw_player.h"
#include "ai_network.h"
#include "ai_waypoint.h"
#include "ai_node.h"
#include "asw_director.h"
#include "asw_util_shared.h"
#include "asw_path_utils.h"
#include "asw_trace_filter_doors.h"
#include "asw_objective_escape.h"
#include "triggers.h"
#include "ai_hint.h"
#include "asw_npc_group.h"
#include "asw_alien.h"
#include "asw_colonist.h"
#include "props_shared.h"
#include "props.h"
#include "asw_drone_advanced.h"
#include "asw_threat_map.h"
#include "asw_func_no_spawns.h"
#include "tier0/vprof.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CASW_Spawn_Manager g_Spawn_Manager;
CASW_Spawn_Manager* ASWSpawnManager() { return &g_Spawn_Manager; }

#define CANDIDATE_ALIEN_HULL 11		// TODO: have this use the hull of the alien type we're spawning a horde of?
#define MARINE_NEAR_DISTANCE 740.0f

extern ConVar asw_director_debug;
extern ConVar asw_director_threat_threshold;
extern ConVar asw_director_max_npcs_in_view;
ConVar asw_horde_min_distance("asw_horde_min_distance", "800", FCVAR_CHEAT, "Minimum distance away from the marines the horde can spawn" );
ConVar asw_horde_max_distance("asw_horde_max_distance", "1500", FCVAR_CHEAT, "Maximum distance away from the marines the horde can spawn" );
ConVar asw_max_alien_batch("asw_max_alien_batch", "10", FCVAR_CHEAT, "Max number of aliens spawned in a horde batch" );
ConVar asw_batch_interval("asw_batch_interval", "5", FCVAR_CHEAT, "Time between successive batches spawning in the same spot");
ConVar asw_candidate_interval("asw_candidate_interval", "1.0", FCVAR_CHEAT, "Interval between updating candidate spawning nodes");
ConVar asw_spawn_manager_threat( "asw_spawn_manager_threat", "1", FCVAR_CHEAT, "If set, the spawn manager won't spawn aliens in low threat levels" );

// TODO: Notify the director when a horde is all killed?
//			- currently you could try to spawn a 2nd horde while the first is still sitting out in the world

CASW_Spawn_Manager::CASW_Spawn_Manager()
{
	Init();
}

CASW_Spawn_Manager::~CASW_Spawn_Manager()
{

}

void CASW_Spawn_Manager::Init()
{
	m_HordesToSpawn.PurgeAndDeleteElements();
	m_batchInterval.Invalidate();
	m_CandidateUpdateTimer.Invalidate();

	m_northCandidateNodes.Purge();
	m_southCandidateNodes.Purge();

	// This needs to move to LevelInit!
	FindEscapeTriggers();
}

// finds all trigger_multiples linked to asw_objective_escape entities
void CASW_Spawn_Manager::FindEscapeTriggers()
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
	Msg("Spawn manager found %d escape triggers\n", m_EscapeTriggers.Count() );
}

void CASW_Spawn_Manager::InitNodeList()
{
	m_SpawnNodes.Purge();
	int iTotalNodes = g_pBigAINet->NumNodes();
	for ( int iNode = 0 ; iNode < iTotalNodes ; iNode++ )
	{
		CAI_Node *pNode = GetNetwork()->GetNode( iNode );
		if ( !pNode || pNode->GetType() != NODE_GROUND )
			continue;

		CASW_Spawn_Location nodeInfo;
		nodeInfo.SetNode( pNode, HULL_MEDIUMBIG );
		if ( nodeInfo.IsValidSpawnLocation() ) {
			m_SpawnNodes.AddToTail( nodeInfo );
		}
	}

	//CASW_FuncNoSpawns::RemoveStaticVolumes();
}

// Debugging!
float flNextDebugSpawningLogTime = 0.0f;
int	nMaxSuppress = 0;

void CASW_Spawn_Manager::Update()
{
	// update one horde at a time
	if ( m_HordesToSpawn.Count() > 0 )
	{
		CASW_Horde_Info *pHorde = m_HordesToSpawn[0];

		if ( pHorde && pHorde->m_iHordeToSpawn > 0 )
		{		
			if ( pHorde->m_hordePosition.IsValidSpawnLocation() && ( !m_batchInterval.HasStarted() || m_batchInterval.IsElapsed() ) )
			{
				int iSpawned = 0;
				if ( ASWDirector() )
				{
					iSpawned = ASWDirector()->SpawnNPCBatch( pHorde->m_szAlienClass, pHorde->m_iHordeToSpawn, pHorde->m_hordePosition, MARINE_NEAR_DISTANCE, pHorde->m_pGroup );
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

				pHorde->m_iHordeToSpawn -= iSpawned;
				if ( pHorde->m_iHordeToSpawn <= 0 )
				{
					m_HordesToSpawn.Remove( 0 );
					delete pHorde;
				}
				else if ( iSpawned == 0 )			// if we failed to spawn any aliens, then try to find a new horde location
				{
					if ( !FindHordePosition( pHorde->m_szAlienClass, &pHorde->m_hordePosition ) )		// if we failed to find a new location, just abort this horde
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


bool CASW_Spawn_Manager::AddHorde( const char *szAlienClass, int iHordeSize, CASW_NPC_Horde_Group *pGroup, CASW_Spawn_Location &hordePosition )
{
	CASW_Spawn_Location foundHordePosition;
	if ( !FindHordePosition( szAlienClass, &foundHordePosition ) )
	{
		Msg("Error: Failed to find horde position\n");
		return false;
	}

	CASW_Horde_Info *pHorde = new CASW_Horde_Info();

	pHorde->m_hordePosition = foundHordePosition;
	pHorde->m_iHordeToSpawn = iHordeSize;
	pHorde->m_pGroup = pGroup;
	Q_strncpy( pHorde->m_szAlienClass, szAlienClass, 64 );	

	hordePosition = pHorde->m_hordePosition;

	if ( asw_director_debug.GetBool() )
	{
		NDebugOverlay::Cross3D( pHorde->m_hordePosition.GetPosition(), 50.0f, 255, 128, 0, true, 40.0f );
	}
	m_HordesToSpawn.AddToTail( pHorde );
	
	return true;
}

CAI_Network* CASW_Spawn_Manager::GetNetwork()
{
	return g_pBigAINet;
}

void CASW_Spawn_Manager::UpdateCandidateNodes()
{
	// don't update too frequently
	if ( m_CandidateUpdateTimer.HasStarted() && !m_CandidateUpdateTimer.IsElapsed() )
		return;

	m_CandidateUpdateTimer.Start( asw_candidate_interval.GetFloat() );

	if ( !GetNetwork() || !GetNetwork()->NumNodes() )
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
		if ( asw_spawn_manager_threat.GetBool() && ASWDirector() )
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

bool CASW_Spawn_Manager::FindHordePosition( const char *szAlienClass, CASW_Spawn_Location *hordePosition )
{
	Assert( hordePosition );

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

	int iHull = HULL_NONE;
	if ( ASWDirector() )
	{
		iHull = ASWDirector()->GetNPCHullTypeFromClass( szAlienClass );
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
		const CASW_Spawn_Location &nodeInfo = m_SpawnNodes[ iChosen ];
		if ( !nodeInfo.IsValidSpawnLocation() )
			continue;

		float flDistance = 0;
		CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(UTIL_ASW_NearestMarine( nodeInfo.GetPosition(), flDistance ));
		if ( !pMarine )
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
			continue;
		}

		if ( bNorth && UTIL_ASW_DoorBlockingRoute( pRoute, true ) )
		{
			ASWPathUtils()->DeleteRoute( pRoute );
			continue;
		}
		
		*hordePosition = nodeInfo;
		ASWPathUtils()->DeleteRoute( pRoute );
		return true;
	}

	return false;
}

int CASW_Spawn_Manager::GetHordeToSpawn()
{
	int iAliens = 0;
	for ( int i = 0; i < m_HordesToSpawn.Count(); i++ )
	{
		iAliens += m_HordesToSpawn[i]->m_iHordeToSpawn;
	}
	return iAliens;
}

void CASW_Spawn_Manager::OnGroupDeleted( CASW_NPC_Group *pGroup )
{
	for ( int i = 0; i < m_HordesToSpawn.Count(); i++ )
	{
		if ( m_HordesToSpawn[i]->m_pGroup == pGroup )
		{
			m_HordesToSpawn[i]->m_pGroup = NULL;
		}
	}
}




// creates a batch of aliens at the mouse cursor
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
		
		if ( ASWDirector() )
		{
			CASW_Spawn_Location spawnLocation;
			spawnLocation.SetPosition( tr.endpos, HULL_MEDIUMBIG );
			ASWDirector()->SpawnNPCBatch( "asw_drone", 25, spawnLocation );
		}
	}
	
	CBaseEntity::SetAllowPrecache( allowPrecache );
}
static ConCommand asw_alien_batch("asw_alien_batch", asw_alien_batch_f, "Creates a batch of aliens at the cursor", FCVAR_GAMEDLL | FCVAR_CHEAT);
