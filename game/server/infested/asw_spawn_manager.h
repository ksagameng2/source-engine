#ifndef _INCLUDED_ASW_SPAWN_MANAGER_H
#define _INCLUDED_ASW_SPAWN_MANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_spawn_location.h"

class CAI_Network;
class CTriggerMultiple;
struct AI_Waypoint_t;
class CASW_Marine ;
class CASW_NPC_Horde_Group;
class CASW_NPC_Group;

// The spawn manager can spawn aliens and groups of aliens

class CASW_Horde_Info
{
public:
	CASW_Horde_Info()
	{
		Init();
	}

	void Init()
	{
		m_hordePosition.Init();
		m_iHordeToSpawn = 0;
		m_szAlienClass[0] = 0;
		m_pGroup = NULL;
	}
	CASW_Spawn_Location m_hordePosition;
	int m_iHordeToSpawn;
	char m_szAlienClass[64];
	CASW_NPC_Horde_Group* m_pGroup;
};

class CASW_Spawn_Manager
{
public:
	CASW_Spawn_Manager();
	~CASW_Spawn_Manager();

	void Init();
	void InitNodeList();
	void Update();
	bool AddHorde( const char *szAlienClass, int iHordeSize, CASW_NPC_Horde_Group* pGroup, CASW_Spawn_Location &hordePosition );			// creates a large pack of aliens somewhere near the marines

	int GetHordeToSpawn();
	CAI_Network* GetNetwork();

	virtual void OnGroupDeleted( CASW_NPC_Group *pGroup );

private:

	void UpdateCandidateNodes();
	bool FindHordePosition( const char *szAlienClass, CASW_Spawn_Location *hordePosition );
	void FindEscapeTriggers();

	CountdownTimer m_batchInterval;
	int m_iAliensToSpawn;

	CUtlVector<CASW_Horde_Info *> m_HordesToSpawn;

	// maintaining a list of possible nodes to spawn aliens from
	CUtlVector<int> m_northCandidateNodes;
	CUtlVector<int> m_southCandidateNodes;
	CountdownTimer m_CandidateUpdateTimer;

	typedef CHandle<CTriggerMultiple> TriggerMultiple_t;
	CUtlVector<TriggerMultiple_t> m_EscapeTriggers;

	CUtlVector<CASW_Spawn_Location> m_SpawnNodes;				// list of all nodes in the network that could potentially be used for spawning (i.e. all nodes not within static no spawn volumes)
};

CASW_Spawn_Manager* ASWSpawnManager();

#endif // _INCLUDED_ASW_SPAWN_MANAGER_H