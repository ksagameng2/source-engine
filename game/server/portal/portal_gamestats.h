//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#if !defined( PORTAL_GAMESTATS_H ) && !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
#define PORTAL_GAMESTATS_H
#ifdef _WIN32
#pragma once
#endif

#include "gamestats.h"
#include "gameeventlistener.h"
#include "../shared/portal/portal_gamestats_shared.h"
#include "portal_player.h"

#ifndef	_X360
#include "matchmaking/imatchframework.h"
#endif

struct SPuzzleData : public BaseStatData 
{
	SPuzzleData()
	{
		Reset();
	}

	void Reset( void )
	{
		m_CamerasDetached = m_PortalJumps = m_DamageFromTurrets = m_RespawnCount = m_CubeSpawn = m_Time = 0;
	}

	uint32	m_CamerasDetached;
	uint32	m_PortalJumps;
	uint32	m_DamageFromTurrets;
	uint32	m_RespawnCount; // Can the player restart and maintain map play? If not, then we will need to count the number of repawns by the number of consecutive map entries
	uint32	m_CubeSpawn;
	uint32	m_Time;

	BEGIN_STAT_TABLE( "P2PuzzleData" )
		REGISTER_STAT( m_CamerasDetached )
		REGISTER_STAT( m_PortalJumps )
		REGISTER_STAT( m_DamageFromTurrets )
		REGISTER_STAT( m_RespawnCount )
		REGISTER_STAT( m_CubeSpawn )
		REGISTER_STAT( m_Time )
	END_STAT_TABLE()
};

struct SFizzledData : public BaseStatData 
{
	SFizzledData( uint32 itemID, const Vector &position, uint64 playerID ) : m_ItemID(itemID), m_Position(position), m_PlayerID(playerID) {}
	uint32	m_ItemID;
	Vector	m_Position;
	uint64	m_PlayerID;

	BEGIN_STAT_TABLE( "P2FizzledData" )
		REGISTER_STAT( m_ItemID )
		REGISTER_STAT_POSITION( m_Position )
		REGISTER_STAT( m_PlayerID )
	END_STAT_TABLE()
};

struct SCatapultData : public BaseStatData 
{
	SCatapultData( uint64 playerID, const Vector &position, bool launchByDirection ) : m_CatapultPosition(position), m_PlayerID(playerID), m_bLaunchByDirection(launchByDirection) {}

	Vector	m_CatapultPosition;
	uint64	m_PlayerID;
	bool	m_bLaunchByDirection;

	BEGIN_STAT_TABLE( "P2CatapultData" )
		REGISTER_STAT( m_bLaunchByDirection )
		REGISTER_STAT_POSITION( m_CatapultPosition )
		REGISTER_STAT( m_PlayerID )
	END_STAT_TABLE()
};

struct STractorBeamData : public BaseStatData 
{
	STractorBeamData( const Vector &originPosition, const Vector &forwardVector, uint64 playerID ) : m_OriginPosition(originPosition), m_ForwardVector(forwardVector), m_PlayerID(playerID) {}

	Vector	m_OriginPosition;
	Vector	m_ForwardVector;
	uint64	m_PlayerID;

	BEGIN_STAT_TABLE( "P2TractorData" )
		REGISTER_STAT_POSITION( m_OriginPosition )
		REGISTER_STAT_POSITION( m_ForwardVector )
		REGISTER_STAT( m_PlayerID )
	END_STAT_TABLE()
};

struct SPortalData : public BaseStatData 
{
	SPortalData( const Vector &playerPos, const Vector &portalPos, char success, bool secondary, uint64 playerID ) : m_PlayerPosition(playerPos), m_PortalPosition(portalPos), m_Successfull(success), m_BluePortal(secondary), m_PlayerID(playerID) {}
	Vector	m_PlayerPosition;
	Vector	m_PortalPosition;
	bool	m_BluePortal;
	char	m_Successfull;
	uint64	m_PlayerID;

	BEGIN_STAT_TABLE( "P2PortalData" )
		REGISTER_STAT_POSITION( m_PlayerPosition )
		REGISTER_STAT_POSITION( m_PortalPosition )
		REGISTER_STAT( m_BluePortal )
		REGISTER_STAT( m_Successfull )
		REGISTER_STAT( m_PlayerID )
	END_STAT_TABLE()
};



struct SStuckPlayers : public BaseStatData 
{
	SStuckPlayers( const Vector pos, uint64 playerID ) : m_StuckPosition(pos), m_PlayerID(playerID) {}
	Vector	m_StuckPosition;
	uint64	m_PlayerID;

	BEGIN_STAT_TABLE( "P2StuckData" )
		REGISTER_STAT_POSITION( m_StuckPosition )
		REGISTER_STAT( m_PlayerID )
	END_STAT_TABLE()
};

struct SDeaths : public BaseStatData 
{
	SDeaths ( const Vector pos, uint64 playerID ) : m_Position( pos ), m_PlayerID(playerID) {}

	uint64	m_PlayerID;
	Vector	m_Position;

	BEGIN_STAT_TABLE( "P2Deaths" )
		REGISTER_STAT_NAMED( m_PlayerID, "PlayerID" )
		REGISTER_STAT_POSITION_NAMED( m_Position, "Position" )
	END_STAT_TABLE()
};

struct STaunts : public BaseStatData 
{
	STaunts ( const Vector pos, uint64 playerID, const char* taunt ) : m_Position( pos ), m_PlayerID(playerID) 
	{
		if ( taunt )
			V_strncpy( m_TauntName, taunt, ARRAYSIZE( m_TauntName ) );
		else
			V_strncpy( m_TauntName, "unnamed", ARRAYSIZE( m_TauntName ) );
	}

	uint64	m_PlayerID;
	Vector	m_Position;
	char	m_TauntName[64];

	BEGIN_STAT_TABLE( "P2TauntUsage" )
		REGISTER_STAT_NAMED( m_PlayerID, "PlayerID" )
		REGISTER_STAT_POSITION_NAMED( m_Position, "Position" )
		REGISTER_STAT_STRING_NAMED( m_TauntName, "TauntID" )
	END_STAT_TABLE()
};

typedef CUtlVector< SFizzledData* > VectorFizzledData;
typedef CUtlVector< SCatapultData* > VectorCatapultData;
typedef CUtlVector< STractorBeamData* > VectorTractorBeamData;
typedef CUtlVector< SPortalData* > VectorPortalData;
typedef CUtlVector< SStuckPlayers* > VectorStuckData;
typedef CUtlVector< SDeaths* > VectorDeathData;
typedef CUtlVector< STaunts* > VectorTauntsData;

class CPortalGameStats : public CBaseGameStats, public CGameEventListener, public CAutoGameSystem, public IGameStatTracker
#if !defined(_X360)
	, public IMatchEventsSink
#endif
{
public:

	// Constructor/Destructor.
	CPortalGameStats( void )
	{
		m_bSessionActive = false;
		m_pCurrentPuzzle = NULL;
	}

	virtual ~CPortalGameStats( void )
	{
	}

#if !defined(_X360)
	virtual void OnEvent( KeyValues *pEvent );
#endif

	virtual void Event_LevelInit( void );
	virtual void Event_LevelShutdown( float flElapsed );


	virtual bool UseOldFormat() { return false; }
	virtual bool AddDataForSend( KeyValues *pKV, StatSendType_t sendType );
	virtual bool ShouldSendDataOnLevelShutdown() { return true; }
	virtual bool ShouldSendDataOnAppShutdown() { return true; }
	virtual void OnSessionStart( void );
	virtual void OnSessionEnd( void );
	virtual bool Init( void );
	virtual void Shutdown( void );
	virtual void FireGameEvent( IGameEvent * event ) { }
	void Event_PortalPlacement( CPortal_Player *pPlayer, const Vector &ptAttemptedPosition, char iSuccessCode, bool secondaryPortal );
	void Event_PlayerJump( const Vector &ptStartPosition, const Vector &vStartVelocity ) {}
	void Event_PlayerUsed( const Vector &ptTraceStart, const Vector &vTraceDelta, CBaseEntity *pUsedEntity ) {}
	void Event_PlayerStuck( CPortal_Player *pPlayer );
	void Event_Catapult_LaunchByTarget( CPortal_Player *pPlayer, Vector &launchVector );
	void Event_Catapult_LaunchByDirection( CPortal_Player *pPlayer, Vector &launchDirection );
	void Event_TractorBeam_Project( const Vector &originPosition, const Vector &forwardVec, CPortal_Player *pPlayer );
	void Event_OnFizzled( uint32 itemID, const Vector &position, CPortal_Player *pPlayer );
	void Event_TurretDamage( float damage );
	void Event_PortalTeleport( CPortal_Player *pPlayer );
	void Event_CubeSpawn( void );
	void Event_CameraDetach( void );
	void Event_PlayerDeath( CPortal_Player *pPlayer );
	void Event_PlayerTaunt( CPortal_Player *pPlayer, const char* taunt );
	void AddMapData( void );
	void AddSessionData( void );
	virtual void SubmitGameStats( KeyValues *pKV );

	virtual StatContainerList_t* GetStatContainerList( void )
	{
		return s_StatLists;
	}
private:

	// A static list of all the stat containers, one for each data structure being tracked
	static StatContainerList_t * s_StatLists;

	VectorFizzledData			m_FizzledData;
	VectorCatapultData			m_CatapultData;
	VectorTractorBeamData		m_TractorBeamData;
	VectorPortalData			m_PortalData;
	VectorStuckData				m_StuckData;
	VectorDeathData				m_DeathData;
	VectorTauntsData			m_TauntData;
	SPuzzleData					*m_pCurrentPuzzle;
	bool						m_bSessionActive;
};

extern CPortalGameStats g_PortalGameStats;

#endif
