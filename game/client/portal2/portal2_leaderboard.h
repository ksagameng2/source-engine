//===== Copyright  Valve Corporation, All rights reserved. ======//
//
//  Fetch leaderbaord data for Portal 2
//
//================================================================//
#ifndef PORTAL_LEADERBOARD_H
#define PORTAL_LEADERBOARD_H
#ifdef _WIN32
#pragma once
#endif

#include "utlqueue.h"
#include "portal2_leaderboard_bucketizer.h"

#ifndef NO_STEAM
#include "steam/isteamuserstats.h"
#include "steam/steam_api.h"
#endif

typedef enum
{
	LEADERBOARD_PORTAL,		// lowest portal count
	LEADERBOARD_TIME,		// fastest time
	NUM_LEADERBOARDS
} LeaderboardType;

typedef enum
{
	STAT_BEST,		// best score
	STAT_TARGET,		// one score above yours
	STAT_CURRENT,	// your current best
	NUM_STATS
} StatType_t;

enum
{
	EVENT_NO_CHANGE = 0,
	INITIAL_SCORE,
	EVENT_BEAT_SELF,
	ALMOST_BEAT_FRIEND,
	PASS_FRIEND,
	BEST_PORTALS,
	BEST_TIME,
	EVENT_COUNT
};


typedef struct
{
#if defined( _X360 )
	XUID m_xuid;
	char m_szName[XUSER_NAME_SIZE];
	int m_iControllerIndex;
#elif !defined( NO_STEAM )
	CSteamID m_steamIDUser;
	char m_szName[MAX_PLAYER_NAME_LENGTH];
#else
	XUID m_xuid;
	char m_szName[MAX_PLAYER_NAME_LENGTH];
#endif
	int m_iRank;
	int m_iDisplayRank;
	bool m_bShowRank;
	int m_iAwards;
	int m_iScore;
	bool m_bLocalPlayer;

} PortalLeaderboardItem_t;

typedef CUtlVector< PortalLeaderboardItem_t > PortalLeaderboardItems_t;

class CPortalLeaderboard
{
public:
	CPortalLeaderboard( const char* name );
	~CPortalLeaderboard();

	void UpdateXUIDs( void );

	const char* GetMapName()
	{
		return m_mapName;
	}


	// Get Stats
	const PortalLeaderboardItem_t* GetBestPlayer( LeaderboardType type );		// return player with the best record
	const PortalLeaderboardItem_t* GetPlayerAtIndex( int nIndex, LeaderboardType type );
	int GetCurrentPlayerIndex( LeaderboardType type, int nSlot = 0 );
	int GetWorstPlayerIndex( LeaderboardType type );
	int GetNextTargetIndex( LeaderboardType type );
	const PortalLeaderboardItem_t* GetNextTargetPlayer( LeaderboardType type );	// return player whose rank above you
	const PortalLeaderboardItem_t* GetCurrentBest( LeaderboardType type, int nSlot = 0 );		// return your best record
	const PortalLeaderboardItem_t* GetWorstPlayer( LeaderboardType type );		// return player with the worst record
	// use stat type to determine which of above to use
	const PortalLeaderboardItem_t* GetPlayer( LeaderboardType leaderboardType, StatType_t statType );  

	const PortalLeaderboardItems_t& GetLeaderboardItems( LeaderboardType type ) { return m_leaderboardDataList[type]; }
	CLeaderboardBucketizer* GetBucketizedFriendData( LeaderboardType type );
	CLeaderboardBucketizer* GetBucketizedGlobalData( LeaderboardType type );

	void Update();
#ifdef _X360
	void AsyncLoadCompleted( void );
	XUID GetLocalPlayerXUID( int nSlot );
	int NumXUIDs( void ) { return m_localPlayerXUIDs.Count(); }
#endif

	bool StartSearching( void );
	void CancelCurrentSearch( void );

	bool IsInvalid();
	bool WasIOError();
	bool IsQuerying();

	bool DidPlayerRankUp( LeaderboardType type );
	bool DidPlayerGetCloseToNextFriend( LeaderboardType type );
	bool DidPlayerImproveOwnScore( LeaderboardType type );
	bool DidPlayerScoreBest( LeaderboardType type );
	bool DidPlayerMakeFirstScore( void );

	void SetGladosIsAllowedToSpeak( bool bAllowed );
	bool IsGladosAllowedToSpeak();
	void SetGladosHasSpoken();
	void DoGladosSpokenReaction( char* szGladosLine, int* nLeaderboardIndexToDisplay = NULL );

#ifndef NO_STEAM
	SteamLeaderboard_t GetLeaderboardHandle( LeaderboardType dataType = NUM_LEADERBOARDS );
#endif

	static const char* GetLeaderboardName( LeaderboardType dataType, const char* pchMapName );


private:
	char m_mapName[128];

#if defined( _X360 )
	void AddLeaderboardEntries( XUSER_STATS_READ_RESULTS *pResults );
	void AddLeaderboardEntry( XUSER_STATS_ROW *pRow, int index );
#elif !defined( NO_STEAM )
	void AddLeaderboardEntry( LeaderboardEntry_t *pEntry, int index );
#endif

#ifndef NO_STEAM
	bool SendQuery_FindLeaderboard( void );
#endif

	bool SendQuery_EnumFriends( void );
	bool SendQuery_StatsFriends( void );
	bool SendQuery_StatsGlobalPage( void );

	bool HandleQuery_EnumFriends( void );
	bool HandleQuery_StatsFriends( void );
	bool HandleQuery_StatsGlobalPage( void );

	void SendNextRequestInQueue( void );
	bool IsAQueryPending( void );
	void ClearAsyncData( void );

	int GetCurrentLeaderboardView();

	void BucketizeFriendsData();

#ifndef NO_STEAM
	// Steam callbacks
	void OnFindLeaderboard( LeaderboardFindResult_t *pFindLeaderboardResult, bool bIOFailure );
	CCallResult<CPortalLeaderboard, LeaderboardFindResult_t> m_SteamCallResultCreateLeaderboard;

	void OnLeaderboardDownloadedEntries( LeaderboardScoresDownloaded_t *pLeaderboardScoresDownloaded, bool bIOFailure );
	CCallResult<CPortalLeaderboard, LeaderboardScoresDownloaded_t> m_callResultDownloadEntries;

	void OnLeaderboardDownloadGlobalData( HTTPRequestCompleted_t *arg, bool bFailed );
	CCallResult<CPortalLeaderboard, HTTPRequestCompleted_t> m_callGlobalData;

	void SetLeaderboardHandle( LeaderboardType dataType, SteamLeaderboard_t hLeaderboard );
#endif

#if defined( _X360 )
	CUtlVector< XUID > m_localPlayerXUIDs;
	CUtlVector< XUID > m_friendsXuids;
	XUSER_STATS_SPEC m_spec;
	char m_szLeaderboardViewNameSpec[128];

	int m_iCurrentMapBestTime;

	HANDLE m_hOverlapped;
	XOVERLAPPED m_xOverlapped;
	CUtlBuffer m_bufAsyncReadResults;
#endif

	typedef enum
	{
		QUERY_NONE = 0,
		QUERY_ENUM_FRIENDS,		// requested a list of XUIDS that are the player's xbox LIVE friends ( m_iAsyncQueryData = controller index )
		QUERY_STATS_FRIENDS,	// requested a chunk of data that is the player's friends stats ( m_iAsyncQueryData = controller index )
		QUERY_STATS_GLOBAL_PAGE,		// requested a page of global stats  ( m_iAsyncQueryData = page number )

		// Steam
		QUERY_FIND_LEADERBOARD,	// requesting a handle to a specific leaderboard ( m_iAsyncQueryData = unused )
	} AsyncQueryType;

	bool IsValidDataType( int dataType );

	int m_iPrevSelectedRank;

	typedef struct 
	{
		AsyncQueryType asyncQueryType;
		LeaderboardType leaderboardType;
		int iData;							// same data as m_iAsyncQueryData

		void Init()
		{
			asyncQueryType = QUERY_NONE;
			leaderboardType = NUM_LEADERBOARDS;
			iData = 0;
		}
	} PendingAsyncRequest_t;

	PendingAsyncRequest_t m_pendingRequest;	// The request that we last sent and haven't yet recieved

	CUtlQueue<PendingAsyncRequest_t> m_AsyncQueryQueue;

#if !defined(NO_STEAM)
	SteamLeaderboard_t m_LeaderboardHandles[NUM_LEADERBOARDS];
#endif

	CUtlVector< PortalLeaderboardItem_t > m_leaderboardDataList[NUM_LEADERBOARDS];
	int m_nLocalPlayerIndex[NUM_LEADERBOARDS];

	// Graph data
	CLeaderboardBucketizer* m_friendBuckets[NUM_LEADERBOARDS];
	CLeaderboardBucketizer* m_globalBuckets[NUM_LEADERBOARDS];

	bool m_bIsInvalid;
	bool m_bWasIOError;
	bool m_bGladosAllowedToSpeak;
	bool m_bGladosHasSpoken;
	bool m_bCheated;
	static CUtlVector<char *> m_GladosLines[EVENT_COUNT];
};

#endif // PORTAL_LEADERBOARD_H
