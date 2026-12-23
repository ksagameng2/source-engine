//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Tracks stats for use in game
//
//=============================================================================//

#ifndef PORTAL_MP_STATS_H
#define PORTAL_MP_STATS_H

#include "baseentity.h"
#include "igamesystem.h"
#include "gameeventlistener.h"
#include "portal_mp_gamerules.h"
#include "matchmaking/imatchevents.h"

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
	#include "steamworks_gamestats.h"
	#include "../shared/portal/portal_gamestats_shared.h"
#endif //!defined( _GAMECONSOLE )

#define MAX_COOP_PLAYER_STATS 2
#define MAX_COOP_DEATH_VECTOR_STATS 10

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
struct SMPMapStats : public BaseStatData 
{
	SMPMapStats () { m_bUseGlobalData = false; }

	uint64	m_PlayerID;
	char    m_MapName[64];
	uint8	m_GameType;
	float	m_GameTime;
	float	m_TimeToComplete;
	uint32	m_MapsCompleted;
	uint32	m_NumSteps;	
	uint32	m_NumPortalsPlaced;
	uint32	m_NumPortalsTraveled;
	uint32	m_NumDeaths;

	BEGIN_STAT_TABLE( "P2MPMapStats" )
		REGISTER_STAT_STRING_NAMED( m_MapName, "MapID" )
		REGISTER_STAT_NAMED( m_PlayerID, "PlayerID" )
		REGISTER_STAT_NAMED( m_GameType, "GameType" )
		REGISTER_STAT_NAMED( m_GameTime, "GameTime" )
		REGISTER_STAT_NAMED( m_TimeToComplete, "TimeToComplete" )
		REGISTER_STAT_NAMED( m_MapsCompleted, "MapsCompleted" )
		REGISTER_STAT_NAMED( m_NumSteps, "NumSteps" )
		REGISTER_STAT_NAMED( m_NumPortalsPlaced, "NumPortalsPlaced" )
		REGISTER_STAT_NAMED( m_NumPortalsTraveled, "NumPortalsTraveled" )
		REGISTER_STAT_NAMED( m_NumDeaths, "NumDeaths" )
	END_STAT_TABLE()
};
#endif //!defined( _GAMECONSOLE )

class CPortalMPStatsProxy : public CBaseEntity
{
public:
	DECLARE_CLASS( CPortalMPStatsProxy, CBaseEntity );
	DECLARE_NETWORKCLASS();
	
	CPortalMPStatsProxy( void );
	~CPortalMPStatsProxy( void );

	virtual int UpdateTransmitState()
	{
		return SetTransmitState( FL_EDICT_ALWAYS );
	}

	// CPortalMPStats chains its NetworkStateChanged calls to here, since this
	// is the actual entity that will send the data.
	static void NotifyNetworkStateChanged();

private:

	static CPortalMPStatsProxy *s_pPortalMPStatsProxy;
};

class CPortalMPStats : public CAutoGameSystem, CGameEventListener, public IMatchEventsSink
#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
	, public IGameStatTracker
#endif
{
public:
	DECLARE_CLASS_GAMEROOT( CPortalMPStats, CAutoGameSystem );
	DECLARE_SERVERCLASS_NOBASE();

	CPortalMPStats( void );
	~CPortalMPStats( void );

	// IMatchEventSink implementation
	virtual void OnEvent( KeyValues *pEvent );

	virtual void FireGameEvent( IGameEvent *event );

	static void InitPortalMPStats( void );

	// Stat functions
	void SetStats( int nIndex, int nSteps, int nPortalsPlaced, int nPortalsTraveled );
	
	void ClearPerMapStats( void );
	void SetPlayerStepsMap( int nIndex, int nSteps );
	void SetPlayerPortalsPlacedMap( int nIndex, int nPortals );
	void SetPlayerPortalsTraveledMap( int nIndex, int nPortals );
	void SetPlayerDeathsMap( int nIndex, int nDeaths );

	// this time is the same for both players
	void SetTimeToCompleteMap( float flTime );
	void SaveStats( CBaseEntity *pPlayer );
	void SavePerMapStats( CBaseEntity *pPlayer, const char *pchName );
	void IncrementPlayerSteps( CBaseEntity *pPlayer );
	void IncrementPlayerPortals( CBaseEntity *pPlayer );
	void IncrementPlayerPortalsTraveled( CBaseEntity *pPlayer );
	void IncrementPlayerDeathsMap( CBaseEntity *pPlayer );
	void IncrementPlayerTauntsUsedMap( CBaseEntity *pPlayer, int nTaunt );
	void TeamTauntSuccess( const char *pchTaunt );

	void IncrementMapsCompleted( void ) { m_nMapsCompleted++; }

	// This function is here for our CNetworkVars.
	inline void NetworkStateChanged()
	{
		// Forward the call to the entity that will send the data.
		CPortalMPStatsProxy::NotifyNetworkStateChanged();
	}

	inline void NetworkStateChanged( void *pVar )
	{
		// Forward the call to the entity that will send the data.
		CPortalMPStatsProxy::NotifyNetworkStateChanged();
	}

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
	void SubmitOGSEndOfMapStatsForPlayer( CBasePlayer *pPlayer, const char* pszMapName );

	virtual StatContainerList_t* GetStatContainerList( void )
	{
		return s_StatLists;
	}
#endif //!defined( _GAMECONSOLE )

private:

	int GetIndexFromPlayer( CBaseEntity *pPlayer );
	void InitializeFromMatchSessionSettings();

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
	void ClearOGSPerMapStats( void );
	virtual void SubmitGameStats( KeyValues *pKV );
	virtual void AddData( void );
#endif //!defined( _GAMECONSOLE )

private:
	// Stats per player (aggregate) stored in profile
	CNetworkArray( int, m_rgPlayerSteps, MAX_COOP_PLAYER_STATS );
	CNetworkArray( int, m_rgPortalsPlaced, MAX_COOP_PLAYER_STATS );
	CNetworkArray( int, m_rgPortalsTraveled, MAX_COOP_PLAYER_STATS );
	// Stats for the team
	CNetworkVar( int, m_iTeamTaunts_Hug );

	// Sent at the end of completing a map
	int		m_nPlayerStepsMap[MAX_COOP_PLAYER_STATS];
	int		m_nPortalsPlacedMap[MAX_COOP_PLAYER_STATS];
	int		m_nPortalsTraveledMap[MAX_COOP_PLAYER_STATS];
	int		m_nDeathsPerMap[MAX_COOP_PLAYER_STATS];
	Vector	m_vecDeathPosInMap[ MAX_COOP_PLAYER_STATS ][ MAX_COOP_DEATH_VECTOR_STATS ];
	int		m_nTauntsUsedInMap[MAX_COOP_PLAYER_STATS][MAX_PORTAL2_COOP_TAUNTS];
	// this time is the same for both players
	float	m_flTimeToCompleteMap;

	// Session stats
	int m_nGameType, m_nGameMode;
	float m_fSystemStartTime;
	int m_nMapsCompleted;

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM ) 
	// OGS table structs
	SMPMapStats m_MapStats;

	// A static list of all the stat containers, one for each data structure being tracked
	static StatContainerList_t * s_StatLists;
#endif //!defined( _GAMECONSOLE )
};

CPortalMPStats* GetPortalMPStats( void );

#endif // #ifndef PORTAL_MP_STATS_H
