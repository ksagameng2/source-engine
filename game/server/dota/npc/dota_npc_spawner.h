#ifndef DOTA_NPC_SPAWNER_H
#define DOTA_NPC_SPAWNER_H
#ifdef _WIN32
#pragma once
#endif

#include "dota_npc_base.h"

class CDOTA_NPCSpawner : public CPointEntity
{
	DECLARE_CLASS( CDOTA_NPCSpawner, CPointEntity );
public:

	// script description
	DECLARE_ENT_SCRIPTDESC();
	DECLARE_DATADESC();

	virtual void Spawn( void );
	virtual void Precache( void );

	void	InputSpawnNPCFromScript( inputdata_t &inputdata );

	CDOTA_BaseNPC *SpawnUnitFromScript( const char *pszScriptName );

	int GetSpawnerLane( void );
protected:

	string_t m_szNPCScriptName;
	string_t m_szNPCName;
	string_t m_szNPCFirstWaypoint;
	int m_iSpawnerLane;
};

#endif //DOTA_NPC_SPAWNER_H