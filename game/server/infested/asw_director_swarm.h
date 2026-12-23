//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Swarm Director
//
//=============================================================================
#ifndef ASW_DIRECTOR_SWARM_H
#define ASW_DIRECTOR_SWARM_H
#ifdef _WIN32
#pragma once
#endif

class CASW_Director;
class CASW_Swarm_Group;
class CASW_Swarm_NPC;
class CASW_Swarm_MovementNode;
class CASW_Swarm_GroupInstance;

//=============================================================================
//
// CASW_Director_Swarm
//
class CASW_Director_Swarm
{
public:
	// Constructor.
	CASW_Director_Swarm();
	~CASW_Director_Swarm();

	// Initialization/Shutdown.
	bool Init( CASW_Director *pDirector );
	void Clear( );
	void Shutdown();
	bool LevelInit();
	void FirstThink();

	// Message.
	bool ReceiveMessage( unsigned int nId, int nParam0 = 0, int nParam1 = 0 );

	// Update.
	void DirectorPreFrameUpdate()		{}
	void DirectorFrameUpdate();

	void AddInstance( CASW_Swarm_GroupInstance *pInstance );

private:
	void HandleRandomSpawn( );

	void ParseKeyValues( KeyValues *pKeyValuesData, CUtlString szName );
	void ReadSwarmDirectory( CUtlString sPath, CUtlString sRelativePath = ""  );
	void InitSwarmFiles();

private:

	// Director.
	CASW_Director		*m_pDirector;

	float				m_LastSpawnTime;

	CUtlMap< CUtlString, CASW_Swarm_Group * >	m_SwarmGroups;
	CUtlVector< CASW_Swarm_GroupInstance * >	m_SwarmInstances;
};

class CASW_Swarm_NPCInstance
{
public:
			CASW_Swarm_NPCInstance( ) { }
			~CASW_Swarm_NPCInstance( );

	bool	GetNextLocation( Vector &vLocation, Activity &WhichActivity );

	CASW_Swarm_GroupInstance	*m_SwarmGroupInstance;
	CASW_Swarm_NPC				*m_NPC;
	CASW_Swarm_MovementNode		*m_CurrentNode;
};

#endif // ASW_DIRECTOR_SWARM_H
