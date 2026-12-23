#ifndef ASWSPAWNER_H
#define ASWSPAWNER_H
#ifdef _WIN32
#pragma once
#endif

#include "baseflex.h"
#include "iasw_spawnable_npc.h"

class CASW_Alien;
class CASW_Egg;
class CASW_Combat_Arena;

DECLARE_AUTO_LIST( ISpawnerAutoList );

class CASW_Spawner : public CBaseFlex, public ISpawnerAutoList
{
public:
	DECLARE_CLASS( CASW_Spawner, CBaseFlex );
	DECLARE_DATADESC();

	CASW_Spawner();
	virtual ~CASW_Spawner();
	virtual void Spawn();
	virtual void Precache();
	virtual void UpdateOnRemove( void );	
	virtual void InitAlienClassName();
	virtual int DrawDebugTextOverlays();
	void TransferChildren();
	void PrintDebugInfo();
	virtual Class_T Classify() { return (Class_T) CLASS_ASW_SPAWNER; }

	//CASW_SimpleAI* SpawnSimpleAI();
	CBaseEntity* SpawnAlien( bool bInfinite );
	void RemoveObstructingProps( CBaseEntity *pChild );	
	bool CheckForSpawnObstacles();
	bool CanSpawn();
	CBaseEntity* GetOrderTarget();
	bool MoveSpawnableTo(IASW_Spawnable_NPC* pAlien, CBaseEntity* pGoalEnt, bool bIgnoreMarines);
	CBaseEntity* FindNearestMarine(CBaseEntity* pFrom, float &marine_distance);
	virtual void SpawnerThink();
	virtual void WaitForMarinesThink();
	virtual const Vector& GetSpawnPosition() { return GetAbsOrigin(); }

	Vector GetAlienMins();	// get the hull mins for the type of alien we're spawning
	Vector GetAlienMaxs();	// get the hull maxs for the type of alien we're spawning

	// ISpawnerAutoList
	IMPLEMENT_AUTO_LIST_GET();

	int GetPopulationGroupCount( void );
	int GetMaxPopulation( void );
	int GetCurrentPopulation( void );

	// various notifies
	void SpawnedAllAliens();
	void AlienKilled( CBaseEntity *pVictim );
	void MissionStart(); // called by gamerules when mission begins

	// Director.
	bool IsDirectorControlled()			{ return ( m_nSpawnerState == SST_DirectorControl ); }
	void DirectorActivate();

	// ============================
	// properties set by the mapper
	// ============================	

	SpawnerParams_t m_SpawnerParams;

	enum SpawnerState_t
	{
		SST_StartSpawningWhenMissionStart,
		SST_WaitForInputs,
		SST_DirectorControl,

		// hidden from level designer
		SST_Spawning,
		SST_Finished,
		SST_WaitForMarines,
	};
	SpawnerState_t m_nSpawnerState;
	
	// spawn if a marine is inside this radius or not?
	bool	m_bSpawnIfMarinesAreNear;
	float	m_flWaitForMarinesDistance;

	bool m_bStartBurrowed;
	bool m_bCheckSpawnIsClear;

	string_t m_AlienClassName; // classname of the NPC(s) that will be created.

	bool IsValidOnThisSkillLevel();
	int m_iMinSkillLevel;
	int m_iMaxSkillLevel;

	

	void SetSpawnerState(SpawnerState_t newState);

	// ============================
	// internal stuff
	// ============================
	CUtlVector< EHANDLE > m_LiveAliens;

	int m_bCurrentlySpawningUber;	// if we're spawning an uber alien this time round

	bool IsEggSpawner( void ) { return ( m_hEggSpawner.Get() != NULL ); }
	CHandle<CASW_Egg>	m_hEggSpawner;

	CBaseEntity* GetAlienOrderTarget();
	EHANDLE m_hAlienOrderTarget;

	// outputs

	COutputEvent m_OnAllSpawned;
	COutputEvent m_OnSpawned;
	COutputEvent m_OnAllSpawnedDead;
	COutputEvent m_OnDirectorActivate;

	// inputs

	void InputSpawnAlien( inputdata_t &inputdata );
	void InputStartSpawning( inputdata_t &inputdata );
	void InputStopSpawning( inputdata_t &inputdata );
	void InputToggleSpawning( inputdata_t &inputdata );

	// some stats tracking for uber spawns
	static int s_iFailedUberSpawns;
	static int s_iUberDronesSpawned;
	static int s_iNormalDronesSpawned;

	CASW_Combat_Arena* GetCombatArena() { return m_pCombatArena; }
	void SetCombatArena( CASW_Combat_Arena *pArena ) { m_pCombatArena = pArena; }

private:
	CASW_Combat_Arena	*m_pCombatArena;		// set if this spawner is part of a combat arena
};

#define ASW_SF_ALWAYS_INFINITE 1
#define ASW_SF_NO_UBER 2
#define ASW_SF_NEVER_SLEEP 4

// scales up alien amounts (but makes them weaker)
void ASW_ApplyCarnage_f(float fScaler);

#endif /* ASWSPAWNER_H */