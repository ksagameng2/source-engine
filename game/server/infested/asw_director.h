//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Director.
//
//=============================================================================
#ifndef ASW_DIRECTOR_H
#define ASW_DIRECTOR_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "asw_spawn_location.h"
#include "asw_director_item.h"
#include "asw_director_map.h"
#include "asw_director_npc.h"
#include "asw_director_object.h"
#include "asw_director_swarm.h"
#include "asw_threat_map.h"
#include "filesystem.h"

class CAI_Node;
class IASW_Room_Details;

// Director Game States.
#define ASW_DIRECTOR_STATE_BLOCKSPAWN		0x0001
#define ASW_DIRECTOR_STATE_HOLDOUT			0x0002
#define ASW_DIRECTOR_STATE_HACKING			0x0004
#define ASW_DIRECTOR_STATE_ESCAPE			0x0008
#define ASW_DIRECTOR_STATE_FRENZY			0x0010				// spawn continuous hordes

// Director Messaging.
enum
{
	ASW_DIRECTOR_MSG_HOLDOUT_START		= 1,
	ASW_DIRECTOR_MSG_HOLDOUT_STOP,
	ASW_DIRECTOR_MSG_HACKING_START,
	ASW_DIRECTOR_MSG_HACKING_STOP,
	ASW_DIRECTOR_MSG_BLOCKSPAWN_START,
	ASW_DIRECTOR_MSG_BLOCKSPAWN_STOP,
	ASW_DIRECTOR_MSG_FRENZY_START,
	ASW_DIRECTOR_MSG_FRENZY_STOP,
	ASW_DIRECTOR_MSG_SWARMER_TEST,		// First parameter is a ( const char * ) of the swarm name
	ASW_DIRECTOR_MSG_SWARMER_RELOAD,
	ASW_DIRECTOR_MSG_MARINES_READY_TO_LEAVE,	// Marines have completed all objectives except the 'escape' objective
	ASW_DIRECTOR_MSG_REQUEST_HORDE,
	ASW_DIRECTOR_MSG_ENABLE_HORDES,
	ASW_DIRECTOR_MSG_DISABLE_HORDES,
	ASW_DIRECTOR_MSG_ENABLE_WANDERERS,
	ASW_DIRECTOR_MSG_DISABLE_WANDERERS,

	ASW_DIRECTOR_MSG_MAX				// Maximum number of messages
};

// Director debugging convars.
extern ConVar asw_director_debug;

// Director Spatial Partition - Cells.
#define ASW_DIRECTOR_CELL_SIZE				128
#define ASW_DIRECTOR_OO_CELL_SIZE			0.0078125f

enum EASWCellFlags
{
	ASW_CELL_FLAG_PASSABLE			= 0x00000001,
	ASW_CELL_FLAG_SPACE_TO_SPAWN	= 0x00000002,
};

struct ASWCellData_t
{
	int								m_nIndex;
	int								m_nVisibleFrame;
	int								m_nSpawnListFrame;
	int								m_nVisibleListFrame;
	unsigned int					m_Flags;

	CUtlVector<CASW_Spawn_Location>	m_aSpawnLocations;
	CUtlVector<CASW_Spawner*>		m_aSpawners;
	CUtlVector<IASW_Room_Details*>	m_aRooms;
	CUtlVector<SpawnNPCData_t*>		m_aFixedNPCList;

	ASWCellData_t()
	{
		m_nVisibleFrame = 0;
		m_nSpawnListFrame = 0;
		m_Flags = 0;
	}
};


//=============================================================================
//
// Alien Swarm Director.
//
class CASW_Director : public CAutoGameSystemPerFrame
{
public:

	// Creation/Destruction.
	CASW_Director();
	~CASW_Director();

	// Initialization/Shutdown.
	virtual bool Init();	
	virtual void Shutdown();
	virtual void LevelInitPostEntity();

	// Messages.
	bool SendMessage( unsigned int nId, int nParam0 = -1, int nParam1 = -1 );

	// State.
	void SetState( unsigned int nState )				{ m_nDirectorState |= nState; }
	void ClearState( unsigned int nState )				{ m_nDirectorState &= ~nState; }
	bool InState( unsigned int nState )					{ return ( ( m_nDirectorState & nState ) != 0 ); }	

	// Updates.
	virtual void FrameUpdatePreEntityThink();
	virtual void FrameUpdatePostEntityThink();

	// Threat.
	inline CASW_Threat_Map *GetThreatMap();

	// NPCs.
	int	GetNPCListCount()								{ return m_DirectorNPC.GetNPCCount(); }
	CASW_Alien *GetNPCFromList( int nIndex )			{ return m_DirectorNPC.GetNPC( nIndex ); }
	void AddNPCToList( CASW_Alien *pNPC )				{ m_DirectorNPC.AddNPC( pNPC ); }
	void RemoveNPCFromList( CASW_Alien *pNPC )			{ m_DirectorNPC.RemoveNPC( pNPC ); }
	int NPCInViewCount();
	// Note: These a lot of these will go away when I get all the spawning fixed.
	CBaseEntity *SpawnNPCAt( const char *szNPCClass, int nSpawnType, const Vector &vecPos, const QAngle &angle, int iAddSpawnFlags = 0, CASW_NPC_Group *pGroup = NULL, int iASWFlags = 0 )	{ return m_DirectorNPC.SpawnNPCAt( szNPCClass, nSpawnType, vecPos, angle, iAddSpawnFlags, pGroup, iASWFlags ); }
	int SpawnNPCBatch( SpawnNPCData_t *pSpawn, int iAddSpawnFlags, int iASWFlags ) { return m_DirectorNPC.SpawnNPCBatch( pSpawn, iAddSpawnFlags, iASWFlags ); }
	bool GetNPCBounds( const char *szNPCClass, Vector &vecMins, Vector &vecMaxs )	{ return m_DirectorNPC.GetNPCBounds( szNPCClass, vecMins, vecMaxs); }
	Hull_t GetNPCHullTypeFromClass( const char *szNPCClass )	{ return m_DirectorNPC.GetNPCHullTypeFromClass( szNPCClass ); }
	bool ValidSpawnPoint( const Vector &vecPosition, const Vector &vecMins, const Vector &vecMaxs, bool bCheckGround = true, float flMarineNearDistance = 0 ) { return m_DirectorNPC.ValidSpawnPoint( vecPosition, vecMins, vecMaxs, bCheckGround, flMarineNearDistance ); }
	void ResetWandererTimer( void ) { m_DirectorNPC.ResetWandererTimer(); }

	// 2D Partition. 
	int GetCellCount() { return m_nCellWidth * m_nCellHeight; }
	int GetCellWidth() { return m_nCellWidth; }
	int GetCellHeight() { return m_nCellHeight; }
	ASWCellData_t *GetCell( int nCellIndex );
	ASWCellData_t *GetCell( int nX, int nY );
	ASWCellData_t *GetCellAtPosition( const Vector &vecPos );
	int GetCellIndex( ASWCellData_t *pCell );
	int GetCellIndex( int nX, int nY ) { return ( nX + ( nY * m_nCellWidth ) ); }
	int GetCellIndexAtPosition( const Vector &vecPos );
	void GetCellOffsets( int nCellIndex, int &nX, int nY );
	void GetCellMinAndMax( int nX, int nY, Vector &vecMin, Vector &vecMax );
	void GetCellMinAndMax( int nCellIndex, Vector &vecMin, Vector &vecMax );
	void GetCellCenter( int nCellIndex, Vector &vecCenter );

	void DrawCell( int nX, int nY, color32 &color ) { DrawCell( GetCellIndex( nX, nY ), color ); }
	void DrawCell( int iCell, color32 &color );

	// NPC Group callback
	void OnNPCGroupDeleted( CASW_NPC_Group *pGroup ) { m_DirectorNPC.OnGroupDeleted( pGroup ); }

	// Logging.
	void DebugLog( int nLevel, const char *fmt, ... );

	// holdout
	CASW_Holdout_t GetHoldoutType() { return m_nHoldoutType; }

	// next time at which aliens are allowed to call a horde
	void SetNextCallHordeTime( float flTime ) { m_flNextRequestHordeTime = flTime; }
	float GetNextCallHordeTime() { return m_flNextRequestHordeTime; }

private:

	// Sub-Directors.
	CASW_Director_Item *DirectorItem()			{ return &m_DirectorItem; }
	CASW_Director_Map *DirectorMap()			{ return &m_DirectorMap; }
	CASW_Director_NPC *DirectorNPC()			{ return &m_DirectorNPC; }
	CASW_Director_Object *DirectorObject()		{ return &m_DirectorObject; }
	CASW_Director_Swarm *DirectorSwarm()		{ return &m_DirectorSwarm; }

	// Messages.
	void OnHoldoutStart( int nParam0 );
	void OnHoldoutStop();
	void OnHackingStart();
	void OnHackingStop();
	void OnBlockSpawnStart();
	void OnBlockSpawnStop();
	void OnFrenzyStart( int nParam0, int nParam1 );			// nParam0 = time delay to start, nParam1 = entity to target (if any)
	void OnFrenzyStop();

	// Updates.
	void UpdateTimers();

	// Initialization.
	void FirstThink();

private:

	// 2D Partition.
	bool CreateCells();
	ASWCellData_t *AllocateCell( int nX, int nY );
	ASWCellData_t *AllocateCellAtPosition( const Vector &vecPos );
	void PopulateCellsSpawnLocations( const Vector &vecWorldMins, const Vector &vecWorldMaxs );
	void PopulateCellsSpawners( const Vector &vecWorldMins, const Vector &vecWorldMaxs );
	void FloodFill_r( Vector vPosition );
	void PopulatePassableCells( const Vector &vecWorldMins, const Vector &vecWorldMaxs );
	void PopulateCellsRooms();
	void DrawDebugCells();
	
private:

	// State.
	unsigned int m_nDirectorState;

	// Threat.
	CASW_Threat_Map *m_pThreatMap;
	bool m_bLowThreatArea;

	// Timers.
	float m_flHoldoutTime;
	float m_flFrenzyTime;

	// Sub-Directors.
	CASW_Director_NPC m_DirectorNPC;
	CASW_Director_Map m_DirectorMap;
	CASW_Director_Item m_DirectorItem;
	CASW_Director_Object m_DirectorObject;
	CASW_Director_Swarm m_DirectorSwarm;

	// Initialization.
	bool m_bFirstThink;

	// 2D Partition
	Vector m_vecCellMin;
	Vector m_vecCellMax;
	int m_nCellWidth;
	int m_nCellHeight;
	CUtlVector<ASWCellData_t*> m_aCells;

	// View.
	int	m_nViewTestCount;

	// Logging.
	FileHandle_t m_hLogFile;
	Vector m_vHullMin;
	Vector m_vHullMax;

	// Holdout type
	CASW_Holdout_t m_nHoldoutType;

	// aliens calling swarms
	float m_flNextRequestHordeTime;
};


//-----------------------------------------------------------------------------
// Purpose: Return the threat map.
//-----------------------------------------------------------------------------
inline CASW_Threat_Map *CASW_Director::GetThreatMap() 
{ 
	Assert( m_pThreatMap != NULL );
	return m_pThreatMap; 
}

CASW_Director *ASWDirector();

#endif // ASW_DIRECTOR_H