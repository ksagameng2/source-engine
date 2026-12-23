#ifndef _INCLUDED_ASW_NPC_GROUP
#define _INCLUDED_ASW_NPC_GROUP
#ifdef _WIN32
#pragma once
#endif

#include "iasw_spawnable_npc.h"

// Collection of NPCs

class CASW_NPC_Group
{
public:
	CASW_NPC_Group();
	virtual ~CASW_NPC_Group();

	virtual void OnNPCKilled( IASW_Spawnable_NPC *pSpawnableNPC );
	virtual void OnNPCDeleted( IASW_Spawnable_NPC *pSpawnableNPC );
	virtual void OnAsleep( IASW_Spawnable_NPC *pSpawnableNPC ) { }		// alien entered sleep state
	virtual void OnAwake( IASW_Spawnable_NPC *pSpawnableNPC ) { }			// alien left sleep state

	virtual void AddNPC( IASW_Spawnable_NPC *pSpawnableNPC );
	virtual void RemoveNPC( IASW_Spawnable_NPC *pSpawnableNPC );

	IASW_Spawnable_NPC* GetNPC( int index );
	int GetNumNPCs() { return m_NPCs.Count(); }
	int GetLargestSize() { return m_iMaxGroupSize; }	// returns the maximum number of NPCs ever in this group

	virtual const Vector& GetGroupPosition();
	float GetCreationTime() { return m_flCreationTime; }

	void SetAutoDelete( bool bAutoDelete ) { m_bAutoDelete = bAutoDelete; }
	bool HasBeenDamagedByMarine() { return m_bDamagedByMarine; }
	void SetDamagedByMarine( bool bDamaged ) { m_bDamagedByMarine = bDamaged; }

	bool IsHorde() { return false; }
	
	// Put this here for now...we need to work out a new spawning data structure...
	EHANDLE m_hTarget;

protected:
	CUtlVector<IASW_Spawnable_NPC*> m_NPCs;
	bool m_bAutoDelete;
	Vector m_vecGroupPosition;
	float m_flGroupPositionTime;
	int m_iMaxGroupSize;				// maximum number of NPCs this group has ever had
	float m_flCreationTime;
	bool m_bDamagedByMarine;			// has any member of this group been damaged by a marine
};


// a spawned horde

class CASW_NPC_Horde_Group : public CASW_NPC_Group
{
public:
	CASW_NPC_Horde_Group();
	virtual ~CASW_NPC_Horde_Group();

	virtual void OnAsleep( IASW_Spawnable_NPC *pSpawnableNPC );
	float GetHordeVolume();
	virtual bool IsHorde() { return true; }

	float m_flRelativeGroupSize;		// hordes use this to store how large the horde is compared to the max allowed on that mission	
	float m_flDestroyGroupTime;
};

#endif // _INCLUDED_ASW_NPC_GROUP