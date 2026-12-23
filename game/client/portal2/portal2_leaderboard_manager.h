//===== Copyright  Valve Corporation, All rights reserved. ======//
//
//  Fetch leaderbaord data for Portal 2
//
//================================================================//
#ifndef PORTAL_LEADERBOARD_MANAGER_H
#define PORTAL_LEADERBOARD_MANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "utlstringmap.h"
#include "utlqueue.h"
#include "portal2_leaderboard.h"
#include "igamesystem.h"
#include "matchmaking/imatchframework.h"

class CPortalLeaderboardManager : public CAutoGameSystemPerFrame, public IMatchEventsSink
{
public:
	CPortalLeaderboardManager( const char* name );
	~CPortalLeaderboardManager();

	virtual char const *Name()
	{
		return "PortalLeaderboardManager";
	}

	virtual bool Init();
	virtual void LevelShutdownPostEntity();
	virtual void Shutdown();

	// Gets called each frame
	virtual void Update( float frametime );

	CPortalLeaderboard* GetLeaderboard( const char* mapName );
	void CleanupLeaderboard();

	KeyValues* GetChallengeMapsFromChapter( uint32 nChapter, bool bCoop = false );

	static const char *GetTempScoresMap( void ) { return m_szTempScoresMap; }
	static void SetTempScoresMap( const char *pMap ) { V_strncpy( m_szTempScoresMap, pMap, sizeof( m_szTempScoresMap ) ); }

	// IMatchEventsSink
public:
	virtual void OnEvent( KeyValues *pEvent );

private:
	bool LoadChallengeMapList();

	CUtlStringMap< CPortalLeaderboard* > m_leaderboards;
	CPortalLeaderboard* m_pCurrentLeaderbaord;

	KeyValues* m_pKVChallengeMapNames;

	static char m_szTempScoresMap[ MAX_PATH ];
};


CPortalLeaderboardManager* PortalLeaderboardManager();

#endif // PORTAL_LEADERBOARD_MANAGER_H
