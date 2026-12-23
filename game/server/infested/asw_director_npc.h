//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm NPC Director
//
//=============================================================================
#ifndef ASW_DIRECTOR_NPC_H
#define ASW_DIRECTOR_NPC_H
#ifdef _WIN32
#pragma once
#endif

#include "missionchooser/iasw_spawn_selection.h"
#include "asw_spawn_location.h"
#include "asw_director_control.h"

class CASW_Director;
class CASW_Alien;
class CASW_Spawner;
class CASW_Player;
class CASW_NPC_Horde_Group;
class CASW_NPC_Group;
struct ASWCellData_t;
class IASW_Room_Details;
class CTriggerMultiple;
class CASW_Holdout_Control;

//=============================================================================
//
// Spawn Data.
//

struct SpawnNPCData_t
{
	IASWSpawnDefinitionEntry *	m_pSpawnEntry;
	unsigned int				m_nType;
	unsigned int				m_nCount;
	CASW_Spawn_Location			m_spawnPos;
	CASW_NPC_Group *			m_pGroup;
	float						m_flStartTime;
	int							m_iASWFlags;
	bool						m_bIsFeeder;


	SpawnNPCData_t()
	{
		Init();
	}

	void Init()
	{
		m_nType = ASW_NPC_SPAWN_TYPE_ANY;
		m_pSpawnEntry = NULL;
		m_nCount = 0;
		m_spawnPos.Init();
		m_pGroup = NULL;
		m_flStartTime = 0.0f;
		m_iASWFlags = 0;
		m_bIsFeeder = FALSE;
	}
};

#define ASW_NPC_FLAGS_NONE					0x0000
#define ASW_NPC_FLAGS_RESPAWNER				0x0001
#define ASW_NPC_FLAGS_FEEDER				0x0002
#define ASW_NPC_FLAGS_BOSS					0x0004
#define ASW_NPC_FLAGS_BURROWED				0x0008
#define ASW_NPC_FLAGS_SLEEP					0x0010


//=============================================================================
//
// Debugging.
//
//#define SHOW_SPAWN_LOCATIONS	1

#ifdef SHOW_SPAWN_LOCATIONS

typedef struct SSpawnLocation
{
	Vector		vCenter, vMin, vMax;
	char		m_Name[ 64 ];
} TSpawnLocation;

#endif // SHOW_SPAWN_LOCATIONS

//=============================================================================
//
// Combat arenas
//
class CASW_Combat_Arena
{
public:
	CASW_Combat_Arena();

	void UpdateMarineEngagement();
	bool IsMarineEngaged( int iMarineResourceIndex );

	// room index of the central room for this combat arena (NOTE: Arenas could potentially span multiple rooms)
	int m_iRoomIndex;		

	// bounds of this combat arena
	Vector m_vecMins;
	Vector m_vecMaxs;

	enum Arena_Engagement_t
	{
		ARENA_NOT_ENGAGED,
		ARENA_ENGAGED,
		ARENA_PREVIOUSLY_ENGAGED,
	};

	Arena_Engagement_t m_aMarineEngagement[ ASW_MAX_MARINE_RESOURCES ];
};

//=============================================================================
//
// CASW_Director_NPC
//
class CASW_Director_NPC
{
public:
	// Constructor.
	CASW_Director_NPC();

	// Initialization/Shutdown.
	bool Init( CASW_Director *pDirector );
	void Shutdown();
	bool LevelInit();
	void FirstThink();

	// Message.
	bool ReceiveMessage( unsigned int nId, int nParam0 = 0, int nParam1 = 0 );

	// Group callback
	virtual void OnGroupDeleted( CASW_NPC_Group *pGroup );

	// Update.
	void DirectorPreFrameUpdate()	{}
	void DirectorFrameUpdate();

	// NPCs.
	int	GetNPCCount( )									{ return m_aNPCs.Count(); }
	CASW_Alien *GetNPC( int nIndex )					{ return m_aNPCs[nIndex]; }
	void AddNPC( CASW_Alien *pNPC );
	void RemoveNPC( CASW_Alien *pNPC );
	void ResetWandererTimer( void );

	// A bunch of these will go private when this is fully cleaned up!
	CBaseEntity *SpawnNPCAt( const char* szNPCClass, int nSpawnType, const Vector& vecPos, const QAngle &angle, int iAddSpawnFlags = 0, CASW_NPC_Group *pGroup = NULL, int iASWFlags = 0 );
	int SpawnNPCBatch( SpawnNPCData_t *pSpawn, int iAddSpawnFlags, int iASWFlags );
	bool GetNPCBounds( const char *szNPCClass, Vector &vecMins, Vector &vecMaxs );
	Hull_t GetNPCHullTypeFromClass( const char *szNPCClass );
	bool ValidSpawnPoint( const Vector &vecPosition, const Vector &vecMins, const Vector &vecMaxs, bool bCheckGround = true, float flMarineNearDistance = 0 );

private:

	// Level init.
	void FindEscapeTriggers();
	void InitSpawnLocations();
	void InitCombatArenas();

	// Message Handlers.
	void OnHoldoutStart( int nParam0 );
	void OnHackingStart();
	void OnRequestHorde( int nParam0, int nParam1 );			// nParam0 = time delay to start, nParam1 = entity to target (if any)
	void OnMarinesReadyToLeave();

	// NPCs - Dynamic(Swarms, etc...)
	bool CanSpawnHorde();
	bool CreateHorde();
	void SpawnNPCs();
	void SpawnBosses();

	void UpdateHordeTimer();
	void SetHordeTimer( float flDuration );

	void GenerateSpawnCells();
	CASW_Spawn_Location *PickRandomSpawnLocation( void ) const;
	CASW_Spawner *PickRandomSpawner( const char *szAlienClass ) const;

	// NPCs Level Creation Time.
	void InitFixedNPCs();
	void HandleFixedNPCs();
	void SpawnFixedNPCs( SpawnNPCData_t *pSpawnData );
	SpawnNPCData_t *CreateFixedNPCData( ASWCellData_t *pCell, IASWSpawnDefinitionEntry *pEntry, const CASW_Spawn_Location &spawnPos, CASW_NPC_Group *pGroup );
	void DestroyFixedNPCData( ASWCellData_t *pCell, SpawnNPCData_t *pNPCData );
	SpawnNPCData_t *AttachToFeederGroupInRadius( const Vector &vecPos, float flRadius );
	void SpawnFeedingGroup( const CASW_Spawn_Location &spawnPos, int nNPCCount );
	void PlaceEggsInEncounterRooms();

	bool LineBlockedByGeometry( const Vector &vecSrc, const Vector &vecEnd );

	// TODO: NPC Sound - NEEDS TO MOVE!!!
	void UpdateGroupSounds();
	void UpdateGroupSoundsForPlayer( CASW_Player *pPlayer );

	// Helpers.
	float GetHoldoutSpawnTime( CASW_Holdout_t nHoldoutType ) const;
	float GetDefaultSpawnTime() const;
	CASW_Holdout_Control *GetHoldoutController( void ) const;

	// Hordes
	void UpdateHordeList();
	bool AddHorde( IASWSpawnDefinitionEntry *pEntry, int nType, int iHordeSize, CASW_NPC_Horde_Group* pGroup, CASW_Spawn_Location &hordePosition );			// creates a large pack of aliens somewhere near the marines
	void UpdateCandidateNodes();
	bool FindBurrowPosition( IASWSpawnDefinitionEntry *pEntry, CASW_Spawn_Location *pLocation );
	bool FindHordePosition( IASWSpawnDefinitionEntry *pEntry, CASW_Spawn_Location *pLocation );
	bool TestHordePosition( const CASW_Spawn_Location &nodeInfo, float fMinMarineDistance, float fMaxMarineDistance, bool bTestDoors, int iHull );

	// Spawn.
	SpawnNPCData_t *CreateSpawnData();
	void DestroySpawnData( SpawnNPCData_t *pSpawnData );
	void UpdateSpawnList();

	// Wanderers.
	bool SpawnWanderingNPCs( void );

	// Holdout NPCs
	void InitSpawnersList();
	bool SpawnHoldoutNPCs( void );

	// Cells.
	void FindCellsInRadius( const Vector &vecPos, float flRadius, CUtlVector<ASWCellData_t*> &cellList );

	// boss spawning
	bool GetBossSpawnPosition( Hull_t iHull, IASW_Room_Details *pRoom, Vector *pSpawnPos );			// find a valid spawn position within specified room

	// Combat Arenas
	void UpdateCombatArenas();

private:

	// Link to Main Director.
	CASW_Director	*m_pDirector;
	int				m_nDirectorFrameCount;

	// Cells.
	CUtlVector<ASWCellData_t*>	m_aSpawnCells;			// cells that have spawn locations in and are guaranteed not visible
	CUtlVector<ASWCellData_t*>	m_aVisibleCells;		// cells that are potentially visible
	CUtlVector<ASWCellData_t*>	m_aSpawnerCells;		// potentially visible cells with spawners in them

	// Spawn.
	bool m_bInitialSpawn;
	CUtlVector<SpawnNPCData_t*>	m_aSpawnList;			// list of NPCs to spawn during a frame
	CUtlVector<CASW_Spawn_Location> m_SpawnNodes;		// list of all nodes in the network that could potentially be used for spawning (i.e. all nodes not within static no spawn volumes)

	// NPCs.
	CUtlVector<CASW_Alien*>	m_aNPCs;	// List of all NPCs in the world.

	// Wanderers.
	CountdownTimer m_WandererUpdateTimer;
	bool m_bWanderersEnabled;

	// Horde.
	CountdownTimer m_HordeSpawnTimer;
	CountdownTimer m_HordeSpawnDelayTimer;
	CUtlVector<CASW_NPC_Horde_Group*> m_ActiveGroups;
	CountdownTimer m_batchInterval;
	CUtlVector<SpawnNPCData_t *> m_HordesToSpawn;
	bool m_bHordesEnabled;

	// Swarm.
	EHANDLE	m_hHordeTarget;

	// Holdout
	CUtlVector<CASW_Spawner*>	m_aSpawners;		// List of all spawners in world.
	CUtlVector<CASW_Spawner*>	m_aHoldoutSpawners;	// List of all active holdout spawners
	EHANDLE	m_hHoldoutControl;
	float m_flHoldoutWaveInterval;
	CountdownTimer m_HoldoutWaveTimer;
	CountdownTimer m_HoldoutSpawnTimer;
	int m_nHoldoutSpawnsRemaining;
	int m_nHoldoutSpawnGroup;

	// boss spawning
	bool m_bSpawnedBoss;

#ifdef SHOW_SPAWN_LOCATIONS
	CUtlVector< TSpawnLocation * > m_DebugLocations;
#endif // SHOW_SPAWN_LOCATIONS

	// maintaining a list of possible nodes to spawn aliens from
	CUtlVector<int> m_northCandidateNodes;
	CUtlVector<int> m_southCandidateNodes;
	CountdownTimer m_CandidateUpdateTimer;
	typedef CHandle<CTriggerMultiple> TriggerMultiple_t;
	CUtlVector<TriggerMultiple_t> m_EscapeTriggers;

	// combat arenas
	CUtlVector<CASW_Combat_Arena*> m_aCombatArenas;
};

#endif // ASW_DIRECTOR_NPC_H
