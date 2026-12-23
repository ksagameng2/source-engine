//===== Copyright  Valve Corporation, All rights reserved. ======//
//
//  Fetch leaderbaord data for Portal 2
//
//================================================================//
#include "cbase.h"

#include "portal2_leaderboard.h"

// Uncomment this to generate global leaderboard res files for x360
// #define BUILD_GLOBAL_LEADERBOARD_RES

#ifdef BUILD_GLOBAL_LEADERBOARD_RES
#include "filesystem.h"
#endif // BUILD_GLOBAL_LEADERBOARD_RES

#ifdef _X360
#include "EngineInterface.h"
#include "ixboxsystem.h"
#include "gameui_util.h"
#include "filesystem.h"
#include "gameui/portal2/uigamedata.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// This should live somewhere else
#ifndef NO_STEAM
static ConVar cl_steam_universe( "cl_steam_universe", "0", FCVAR_DEVELOPMENTONLY, "0:public, 1:beta, 2:dev" );

static const char* GetWEBAPIURL( const char* pchInterface, const char* pchMethod, const char* pchParams )
{
	const AppId_t appID = engine->GetAppID();
	static char s_pchURL[512];
	switch ( cl_steam_universe.GetInt() )
	{
	case 0: // public
		V_strncpy( s_pchURL, VarArgs( "http://api.steampowered.com/%s_%d/%s/v0001/%s&appid=%d", pchInterface, appID, pchMethod, pchParams, appID ), sizeof( s_pchURL ) );
		break;
	case 1: // beta
		DevWarning( "cl_steam_universe not set to Public! DO NOT SHIP THIS WAY!!\n" );
		V_strncpy( s_pchURL, VarArgs( "http://api-beta.steampowered.com/%s_%d/%s/v0001/%s&appid=%d", pchInterface, appID, pchMethod, pchParams, appID ), sizeof( s_pchURL ) );
		break;
	case 2: // dev
		DevWarning( "cl_steam_universe not set to Public! DO NOT SHIP THIS WAY!!\n" );
		V_strncpy( s_pchURL, VarArgs( "http://localhost:8282/%s_%d/%s/v0001/%s&appid=%d", pchInterface, appID, pchMethod, pchParams, appID ), sizeof( s_pchURL ) );
		break;
	default: //public
		V_strncpy( s_pchURL, VarArgs( "http://api.steampowered.com/%s_%d/%s/v0001/%s&appid=%d", pchInterface, appID, pchMethod, pchParams, appID ), sizeof( s_pchURL ) );
		break;
	}

	return s_pchURL;
}
#endif

extern int g_nPortalScoreTempUpdate;
extern int g_nTimeScoreTempUpdate;
extern int g_nPortalScoreTempMostRecent;
extern int g_nTimeScoreTempMostRecent;


CUtlVector<char *> CPortalLeaderboard::m_GladosLines[EVENT_COUNT];


CPortalLeaderboard::CPortalLeaderboard( const char* name )
{
	V_strncpy( m_mapName, name, sizeof( m_mapName ) );
	V_memset( m_nLocalPlayerIndex, -1, sizeof( m_nLocalPlayerIndex ) );

	for ( int i=0; i<NUM_LEADERBOARDS; ++i )
	{
		m_friendBuckets[i] = NULL;
		m_globalBuckets[i] = NULL;
	}

#if defined( _X360 )
	m_hOverlapped = NULL;
	memset( &m_xOverlapped, 0, sizeof( m_xOverlapped ) );

	// initialize the spec
	ZeroMemory( &m_spec, sizeof(m_spec) );
	ZeroMemory( m_szLeaderboardViewNameSpec, sizeof( m_szLeaderboardViewNameSpec ) );
#endif

	ClearAsyncData();

	m_bIsInvalid = false;
	m_bWasIOError = false;
	m_bGladosAllowedToSpeak = false;
	m_bGladosHasSpoken = false;

	m_bCheated = false;

	if ( m_GladosLines[EVENT_NO_CHANGE].Count() == 0 )
	{
		m_GladosLines[EVENT_NO_CHANGE].AddToTail( "vo/glados/dlc1_leaderboard21.wav" ); //"[unimpressed] Maybe I was wrong about you."
		m_GladosLines[EVENT_NO_CHANGE].AddToTail( "vo/glados/dlc1_leaderboard09.wav" ); //"You're getting worse."
	}

	if ( m_GladosLines[EVENT_BEAT_SELF].Count() == 0 )
	{
		m_GladosLines[EVENT_BEAT_SELF].AddToTail( "vo/glados/dlc1_leaderboard22.wav" ); //"You've beaten your own record. That's a low bar, but you managed to gently tip-toe over it."
		m_GladosLines[EVENT_BEAT_SELF].AddToTail( "vo/glados/dlc1_leaderboard08.wav" ); //"You've beaten your own record."
	}

	if ( m_GladosLines[INITIAL_SCORE].Count() == 0 )
	{
		m_GladosLines[INITIAL_SCORE].AddToTail( "vo/glados/dlc1_leaderboard23.wav" ); //"Very not completely bad."
		m_GladosLines[INITIAL_SCORE].AddToTail( "vo/glados/dlc1_leaderboard06.wav" ); //"Impressive."
		m_GladosLines[INITIAL_SCORE].AddToTail( "vo/glados/dlc1_leaderboard04.wav" ); //"Good."
		m_GladosLines[INITIAL_SCORE].AddToTail( "vo/glados/dlc1_leaderboard03.wav" ); //"Congratulations."
		m_GladosLines[INITIAL_SCORE].AddToTail( "vo/glados/dlc1_leaderboard02.wav" ); //"Well done."
		m_GladosLines[INITIAL_SCORE].AddToTail( "vo/glados/dlc1_leaderboard01.wav" ); //"That was genuinely mildly impressive."
	}

	if ( m_GladosLines[PASS_FRIEND].Count() == 0 )
	{
		m_GladosLines[PASS_FRIEND].AddToTail( "vo/glados/dlc1_leaderboard10.wav" ); //"You have a new rank."
		m_GladosLines[PASS_FRIEND].AddToTail( "vo/glados/dlc1_leaderboard11.wav" ); //"You have a new, better rank
	}

	if ( m_GladosLines[ALMOST_BEAT_FRIEND].Count() == 0 )
	{
		m_GladosLines[ALMOST_BEAT_FRIEND].AddToTail( "vo/glados/dlc1_leaderboard15.wav" ); //"You almost beat your friend's record. But you didn't. It might be easier just to find new friends."
		m_GladosLines[ALMOST_BEAT_FRIEND].AddToTail( "vo/glados/dlc1_leaderboard14.wav" ); //"You almost beat your friend's record. Almost. I want to stress that."
	}

	if ( m_GladosLines[BEST_PORTALS].Count() == 0 )
	{
		m_GladosLines[BEST_PORTALS].AddToTail( "vo/glados/dlc1_leaderboard19.wav" ); //"You're better than everyone. For now."
		m_GladosLines[BEST_PORTALS].AddToTail( "vo/glados/dlc1_leaderboard18.wav" ); //"You used less portals than anyone."
	}

	if ( m_GladosLines[BEST_TIME].Count() == 0 )
	{
		m_GladosLines[BEST_TIME].AddToTail( "vo/glados/dlc1_leaderboard19.wav" ); //"You're better than everyone. For now."
		m_GladosLines[BEST_TIME].AddToTail( "vo/glados/dlc1_leaderboard17.wav" ); //"You are faster than everyone."
	}
}


CPortalLeaderboard::~CPortalLeaderboard()
{
	ClearAsyncData();

	for ( int i=0; i<NUM_LEADERBOARDS; ++i )
	{
		m_leaderboardDataList[i].Purge();

		if ( m_friendBuckets[i] )
		{
			delete m_friendBuckets[i];
			m_friendBuckets[i] = NULL;
		}
		
		if ( m_globalBuckets[i] )
		{
			delete m_globalBuckets[i];
			m_globalBuckets[i] = NULL;
		}
	}
}

void CPortalLeaderboard::UpdateXUIDs( void )
{
#ifdef _X360
	m_localPlayerXUIDs.RemoveAll();

	// store the xuids of the local players
	for ( uint idx = 0; idx < XBX_GetNumGameUsers(); ++ idx )
	{
		int iUserId = XBX_GetUserId( idx );

		// omit guests
		if ( BaseModUI::CUIGameData::Get()->IsGuestOrOfflinePlayerWhenSomePlayersAreOnline( idx ) )
			continue;

		// omit local profiles and silver accounts
		IPlayerLocal *player = g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( iUserId );
		if ( !player )
			continue;

		if ( player->GetOnlineState() == IPlayer::STATE_OFFLINE )
			continue;

		XUID xuid = 0ull;
		XUserGetXUID( iUserId, &xuid );

		m_localPlayerXUIDs.AddToTail( xuid );

		for ( int i = 0; i < ARRAYSIZE( m_leaderboardDataList ); ++i )
		{
			for ( int j = 0; j < m_leaderboardDataList[ i ].Count(); ++j )
			{
				if ( xuid == m_leaderboardDataList[ i ][ j ].m_xuid )
				{
					m_leaderboardDataList[ i ][ j ].m_bLocalPlayer = true;
				}
			}
		}
	}
#endif
}


const PortalLeaderboardItem_t* CPortalLeaderboard::GetBestPlayer( LeaderboardType type )
{
	if ( m_leaderboardDataList[type].Count() )
	{
		return &m_leaderboardDataList[type].Head();
	}

	return NULL;
}

const PortalLeaderboardItem_t* CPortalLeaderboard::GetPlayerAtIndex( int nIndex, LeaderboardType type )
{
	if ( nIndex >= 0 &&  m_leaderboardDataList[type].Count() > nIndex )
	{
		return &m_leaderboardDataList[type][nIndex];
	}

	return NULL;
}

int CPortalLeaderboard::GetCurrentPlayerIndex( LeaderboardType type, int nSlot /*= 0*/ )
{
#ifdef _X360
	bool bMultipleXUIDs = ( m_localPlayerXUIDs.Count() > 1 );
#endif

	int nCount = m_leaderboardDataList[type].Count();
	for ( int i = 0; i < nCount; ++i )
	{
		if ( m_leaderboardDataList[type][i].m_bLocalPlayer )
		{
#ifdef _X360
			if ( bMultipleXUIDs && m_localPlayerXUIDs[ nSlot ] != m_leaderboardDataList[type][i].m_xuid )
			{
				continue;
			}
#endif

			return i;
		}
	}
	
	// no local player found
	return -1;
}

int CPortalLeaderboard::GetNextTargetIndex( LeaderboardType type )
{
	if ( m_leaderboardDataList[type].Count() && m_nLocalPlayerIndex[type] >= 0 )
	{
		int nextTargetIndex =  m_nLocalPlayerIndex[type] > 0 ? m_nLocalPlayerIndex[type] - 1 : m_nLocalPlayerIndex[type];
		while ( nextTargetIndex > 1 )
		{
			if ( m_leaderboardDataList[type][nextTargetIndex].m_iScore < m_leaderboardDataList[type][ m_nLocalPlayerIndex[type] ].m_iScore  )
			{
				break;
			}
			nextTargetIndex--;
		}
		return nextTargetIndex;
	}
	return -1;
}

const PortalLeaderboardItem_t* CPortalLeaderboard::GetNextTargetPlayer( LeaderboardType type )
{
	if ( m_leaderboardDataList[type].Count() && m_nLocalPlayerIndex[type] >= 0 )
	{
		int nextTargetIndex = m_nLocalPlayerIndex[type] > 0 ? m_nLocalPlayerIndex[type] - 1 : m_nLocalPlayerIndex[type];
		return &m_leaderboardDataList[type][nextTargetIndex];
	}

	return NULL;
}


const PortalLeaderboardItem_t* CPortalLeaderboard::GetCurrentBest( LeaderboardType type, int nSlot /*= 0*/ )
{
	int nIndex = GetCurrentPlayerIndex( type, nSlot );
	if ( nIndex == -1 )
		return NULL;

	return &m_leaderboardDataList[type][ nIndex ];
}


const PortalLeaderboardItem_t* CPortalLeaderboard::GetWorstPlayer( LeaderboardType type )
{
	if ( m_leaderboardDataList[type].Count() )
	{
		return &m_leaderboardDataList[type].Tail();
	}

	return NULL;
}


int CPortalLeaderboard::GetWorstPlayerIndex( LeaderboardType type )
{
	/*if ( m_leaderboardDataList[type].Count() )
	{
		return m_leaderboardDataList[type].Tail().m_iRank;
	}*/
	return m_leaderboardDataList[type].Count() - 1; //-1;
}

void CPortalLeaderboard::Update()
{
	if ( IsAQueryPending() )
	{
#if defined( _X360 )
		if ( XHasOverlappedIoCompleted( &m_xOverlapped ) )
		{
			AsyncLoadCompleted();
		}
#endif
	}
	else
	{
		SendNextRequestInQueue();
	}
}


//////////////////////////////////////////////////////////////////////////
// QUERY STATS
//////////////////////////////////////////////////////////////////////////

extern ConVar leaderboard_duplicate_entries;

#if defined( _X360 )

void CPortalLeaderboard::AddLeaderboardEntries( XUSER_STATS_READ_RESULTS *pResults )
{
	// leaderboard entries handle will be invalid once we return from this function. Copy all data now.
	m_leaderboardDataList[m_pendingRequest.leaderboardType].Purge();
	m_nLocalPlayerIndex[m_pendingRequest.leaderboardType] = -1;

	if ( !( pResults->dwNumViews <= 0 || !pResults->pViews ) )
	{
		const int iDups = leaderboard_duplicate_entries.GetInt();
		int nCurrent = 0;

		for ( unsigned int i = 0; i < pResults->pViews->dwNumRows; i++ )
		{
			if ( pResults->pViews->pRows[i].dwRank != 0 )
			{
				for ( int j = 0; j < iDups; j++ )
				{
					m_leaderboardDataList[m_pendingRequest.leaderboardType].AddToTail();
					AddLeaderboardEntry( &pResults->pViews->pRows[i], nCurrent );
					nCurrent++;
				}
			}
		}

		BucketizeFriendsData();
	}
	
	//SortListItems();
}

extern ConVar ui_leaderboard_allow_cached_time;

void CPortalLeaderboard::AddLeaderboardEntry( XUSER_STATS_ROW *pRow, int index )
{
	if ( !pRow )
		return;

	//
	// Fill in basic information from Xbox LIVE leaderboard row
	//
	PortalLeaderboardItem_t &data = m_leaderboardDataList[m_pendingRequest.leaderboardType][index];

	data.m_xuid = pRow->xuid;
	Q_strncpy( data.m_szName, pRow->szGamertag, XUSER_NAME_SIZE );

	data.m_iRank = pRow->dwRank;
	data.m_iDisplayRank = data.m_iRank;
	data.m_iScore = pRow->i64Rating;

	static CGameUIConVarRef cl_names_debug( "cl_names_debug" );
	if ( cl_names_debug.GetInt() )
	{
		Q_strcpy( data.m_szName, "WWWWWWWWWWWWWWW" );
		data.m_iRank += 2222222;
		data.m_iDisplayRank += 2222222;
	}

	//
	// Detect a local player's controller index
	//
	data.m_bLocalPlayer = false;
	data.m_iControllerIndex = 0;

	int nPlayerIndex = m_localPlayerXUIDs.Find( data.m_xuid );

	if ( nPlayerIndex != m_localPlayerXUIDs.InvalidIndex() )
	{
		data.m_bLocalPlayer = true;

		int iController = XBX_GetUserId( nPlayerIndex );

		data.m_iControllerIndex = iController;
	}

	//
	// Use local leaderboard data if it is available and better
	//
	if ( ui_leaderboard_allow_cached_time.GetBool() &&
		 data.m_bLocalPlayer &&
		 data.m_iControllerIndex >= 0 && data.m_iControllerIndex < XUSER_MAX_COUNT )
	{
		if ( IPlayerLocal *pLocalPlayer = g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( data.m_iControllerIndex ) )
		{
			// Prepare the leaderboard request
			KeyValues *pLeaderboardRequest = new KeyValues( "CPortalLeaderboard" );
			KeyValues::AutoDelete autodelete( pLeaderboardRequest );

			KeyValues *pLeaderboardData = new KeyValues( m_szLeaderboardViewNameSpec );
			pLeaderboardRequest->AddSubKey( pLeaderboardData );

			pLeaderboardData->SetUint64( "besttime", data.m_iScore );	// fetching "besttime" field

			pLocalPlayer->GetLeaderboardData( pLeaderboardRequest );
			uint64 uiLocalTime = pLeaderboardData->GetUint64( "besttime" );
			if ( uiLocalTime > data.m_iScore )
			{
				DevWarning( "Using cached leaderboard value %llu > %llu for player %s (%llx)!\n",
					uiLocalTime, pRow->i64Rating, data.m_szName, data.m_xuid );
				data.m_iScore = uiLocalTime;
			}
		}
	}

	//
	// Analyze the leaderboard data for awards
	//
	/*int iTimeInSeconds = data.m_iTimeInHundredths / 100;

	if ( iTimeInSeconds >= HOLDOUT_MEDAL_TIME_GOLD )
	{
		data.m_iAwards = HOLDOUT_MEDAL_GOLD;

		if ( data.m_iRank == 1 )
		{
			data.m_iAwards = HOLDOUT_MEDAL_PLATINUM;
		}
	}
	else if ( iTimeInSeconds >= HOLDOUT_MEDAL_TIME_SILVER )
	{
		data.m_iAwards = HOLDOUT_MEDAL_SILVER;
	}
	else if ( iTimeInSeconds >= HOLDOUT_MEDAL_TIME_BRONZE )
	{
		data.m_iAwards = HOLDOUT_MEDAL_BRONZE;
	}
	else*/
	{
		data.m_iAwards = -1;
	}

	if ( data.m_bLocalPlayer )
	{
		m_nLocalPlayerIndex[m_pendingRequest.leaderboardType] = index;
	}
}


//=============================================================================
void CPortalLeaderboard::AsyncLoadCompleted( void )
{
	Assert( IsAQueryPending() == true );
	Assert( m_bufAsyncReadResults.Size() != NULL || m_pendingRequest.asyncQueryType == QUERY_STATS_GLOBAL_PAGE );

	bool bSuccess = false;

	switch( m_pendingRequest.asyncQueryType )
	{
	case QUERY_ENUM_FRIENDS:
		bSuccess = HandleQuery_EnumFriends();
		break;

	case QUERY_STATS_FRIENDS:
		bSuccess = HandleQuery_StatsFriends();
		break;

	case QUERY_STATS_GLOBAL_PAGE:
		bSuccess = HandleQuery_StatsGlobalPage();
		break;

	default:
		Assert( 0 );
		break;
	}

	// if there is something else in the queue, send that request now
	SendNextRequestInQueue();
}

XUID CPortalLeaderboard::GetLocalPlayerXUID( int nSlot )
{
	if ( m_localPlayerXUIDs.Count() <= 0 )
		return 0ull;

	if ( nSlot >= m_localPlayerXUIDs.Count() )
	{
		// These aren't actually the exact slot numbers because of guests and non active players
		return m_localPlayerXUIDs[ 0 ];
	}

	return m_localPlayerXUIDs[ nSlot ];
}

#endif	// _X360

#if !defined( NO_STEAM )

void CPortalLeaderboard::AddLeaderboardEntry( LeaderboardEntry_t *pEntry, int index )
{
	if ( !pEntry )
		return;

	PortalLeaderboardItem_t &data = m_leaderboardDataList[m_pendingRequest.leaderboardType][index];

	data.m_iRank = data.m_iDisplayRank = pEntry->m_nGlobalRank;
	data.m_iScore = pEntry->m_nScore; // portal, time

	/*int iTimeInSeconds = data.m_iScore / 100;

	if ( iTimeInSeconds >= HOLDOUT_MEDAL_TIME_GOLD )
	{
		data.m_iAwards = HOLDOUT_MEDAL_GOLD;
	}
	else if ( iTimeInSeconds >= HOLDOUT_MEDAL_TIME_SILVER )
	{
		data.m_iAwards = HOLDOUT_MEDAL_SILVER;
	}
	else if ( iTimeInSeconds >= HOLDOUT_MEDAL_TIME_BRONZE )
	{
		data.m_iAwards = HOLDOUT_MEDAL_BRONZE;
	}
	else*/
	{
		data.m_iAwards = -1;
	}

	data.m_steamIDUser = pEntry->m_steamIDUser;
	Q_strncpy( data.m_szName, steamapicontext->SteamFriends()->GetFriendPersonaName( data.m_steamIDUser ), MAX_PLAYER_NAME_LENGTH );

	data.m_bLocalPlayer = false;

	// TODO: am i the local player

	/*
	player_info_t pi;
	if ( engine->GetPlayerInfo( entindex(), &pi ) && ( pi.friendsID ) )
	{
		const CSteamID steamIDForPlayer( pi.friendsID, 1, GetSteamUniverse(), k_EAccountTypeIndividual );

		*pID = steamIDForPlayer;
		return true;
	}

	int index = m_localPlayerXUIDs.Find( data.m_xuid );

	if ( index != m_localPlayerXUIDs.InvalidIndex() )
	{
		data.m_bLocalPlayer = true;
	}
	*/

	CSteamID localSteamID = steamapicontext->SteamUser()->GetSteamID();
	data.m_bLocalPlayer = localSteamID.GetAccountID() == pEntry->m_steamIDUser.GetAccountID();

	if ( data.m_bLocalPlayer )
	{
		m_nLocalPlayerIndex[m_pendingRequest.leaderboardType] = index;
	}
}

#endif // !defined( NO_STEAM )


#if !defined( NO_STEAM )

//=============================================================================
SteamLeaderboard_t CPortalLeaderboard::GetLeaderboardHandle( LeaderboardType dataType )
{
	if ( dataType == NUM_LEADERBOARDS )
	{
		dataType = m_pendingRequest.leaderboardType;
	}

	// make a mapping of map contexts to leaderboard handles
	if ( IsValidDataType( dataType ) )
	{
		return m_LeaderboardHandles[ dataType ];
	}

	return (SteamLeaderboard_t)0;
}

//=============================================================================
void CPortalLeaderboard::SetLeaderboardHandle( LeaderboardType dataType, SteamLeaderboard_t hLeaderboard )
{
	if ( IsValidDataType( dataType ) )
	{
		m_LeaderboardHandles[dataType] = hLeaderboard;
	}
}

//=============================================================================
bool CPortalLeaderboard::SendQuery_FindLeaderboard( void )
{
	//DevMsg( 1, "SendQuery_FindLeaderboard\n" );
	SteamLeaderboard_t hLeaderboard = GetLeaderboardHandle();

	if ( hLeaderboard != 0 )
	{
		//DevMsg( 1, "- leaderboard already loaded\n" );

		// already have this board

		ClearAsyncData();

		SendNextRequestInQueue();
		return true;
	}

	//DevMsg( 1, "- finding leaderboard\n" );

	const char* szLeaderboardName = GetLeaderboardName( m_pendingRequest.leaderboardType, m_mapName );

	SteamAPICall_t hSteamAPICall = steamapicontext->SteamUserStats()->FindLeaderboard( szLeaderboardName );
	if ( hSteamAPICall != 0 )
	{
		m_SteamCallResultCreateLeaderboard.Set( hSteamAPICall, this, &CPortalLeaderboard::OnFindLeaderboard );
		return true;
	}

	return false;
}

//=============================================================================
// Callback for QUERY_FIND_LEADERBOARD
//=============================================================================
void CPortalLeaderboard::OnFindLeaderboard( LeaderboardFindResult_t *pFindLeaderboardResult, bool bIOFailure )
{
	//DevMsg( 1, "OnFindLeaderboard\n" );

	m_bWasIOError = bIOFailure;

	// see if we encountered an error during the call
	if ( !pFindLeaderboardResult->m_bLeaderboardFound || bIOFailure )
	{
		ClearAsyncData();

		// remove queued queries
		m_AsyncQueryQueue.RemoveAll();

		m_bIsInvalid = true;

		return;
	}

	// check to see which leaderboard handle we just retrieved
	const char *pszReturnedName = steamapicontext->SteamUserStats()->GetLeaderboardName( pFindLeaderboardResult->m_hSteamLeaderboard );

	for ( int i=0; i<NUM_LEADERBOARDS; ++i )
	{
		LeaderboardType type = (LeaderboardType)i;
		if ( !Q_strcmp( pszReturnedName, GetLeaderboardName( type, m_mapName ) ) )
		{
			Assert( pFindLeaderboardResult->m_hSteamLeaderboard != 0 );

			SetLeaderboardHandle( type, pFindLeaderboardResult->m_hSteamLeaderboard );
		}
	}

	ClearAsyncData();

	SendNextRequestInQueue();
}

#endif // !defined( NO_STEAM )


//=============================================================================
const char* CPortalLeaderboard::GetLeaderboardName( LeaderboardType dataType, const char* pchMapName )
{
	static char pchLeaderboardName[256];
	switch ( dataType )
	{
	case LEADERBOARD_PORTAL:
		{
			Q_snprintf( pchLeaderboardName, sizeof( pchLeaderboardName ), "challenge_portals_%s", pchMapName );
		}
		break;
	case LEADERBOARD_TIME:
		{
			Q_snprintf( pchLeaderboardName, sizeof( pchLeaderboardName ), "challenge_besttime_%s", pchMapName );
		}
		break;
	default:
		Q_snprintf( pchLeaderboardName, sizeof( pchLeaderboardName ), "" );
		Assert(0);
	}
	return pchLeaderboardName;
}



//=============================================================================
int CPortalLeaderboard::GetCurrentLeaderboardView( void )
{
#if defined( _X360 )
	KeyValues *kvView = g_pMatchFramework->GetMatchTitle()->DescribeTitleLeaderboard( GetLeaderboardName( m_pendingRequest.leaderboardType, m_mapName ) );
	KeyValues::AutoDelete autodelete_kvView( kvView );
	return kvView->GetInt( ":id" );

#endif

	return 0;
}


void CPortalLeaderboard::SendNextRequestInQueue( void )
{
	if ( m_AsyncQueryQueue.Count() == 0 )
	{
		// nothing left to load
		return;
	}

	Assert( !IsAQueryPending() );

#ifdef _X360
	Assert( !m_hOverlapped );
	Assert( !m_bufAsyncReadResults.Size() );

	if ( !BaseModUI::CUIGameData::Get()->AnyUserConnectedToLIVE() )
	{
		ClearAsyncData();
		return;
	}
#endif

	m_pendingRequest = m_AsyncQueryQueue.RemoveAtHead();

	bool bSuccess = false;

	switch( m_pendingRequest.asyncQueryType )
	{
	case QUERY_ENUM_FRIENDS:
		bSuccess = SendQuery_EnumFriends();
		break;

	case QUERY_STATS_FRIENDS:
		bSuccess = SendQuery_StatsFriends();
		break;

	case QUERY_STATS_GLOBAL_PAGE:
		bSuccess = SendQuery_StatsGlobalPage();
		break;

#if !defined( NO_STEAM )

	case QUERY_FIND_LEADERBOARD:
		bSuccess = SendQuery_FindLeaderboard();
		break;

#endif // !defined( NO_STEAM )

	default:
		Assert( 0 );
		break;
	}	

	if ( !bSuccess )
	{
		m_pendingRequest.Init();
	}
}


void CPortalLeaderboard::ClearAsyncData( void )
{
#ifdef _X360
	// release the async handle
	if ( !XHasOverlappedIoCompleted( &m_xOverlapped ) )
	{
		XCancelOverlapped( &m_xOverlapped );
		memset( &m_xOverlapped, 0, sizeof( m_xOverlapped ) );
	}

	if ( m_hOverlapped )
	{
		CloseHandle( m_hOverlapped );
		m_hOverlapped = NULL;
	}

	m_bufAsyncReadResults.Purge();
#endif

	// clear the query data
	m_pendingRequest.Init();
}


void CPortalLeaderboard::BucketizeFriendsData()
{
	if ( m_friendBuckets[ m_pendingRequest.leaderboardType ] )
	{
		delete m_friendBuckets[ m_pendingRequest.leaderboardType ];
		m_friendBuckets[ m_pendingRequest.leaderboardType ] = NULL;
	}

	uint32 unEntries = m_leaderboardDataList[m_pendingRequest.leaderboardType].Count();
	if ( unEntries == 0 )
		return;

	const int32 nMaxScore = ( m_pendingRequest.leaderboardType == LEADERBOARD_PORTAL ) ? LEADERBOARD_MAX_PORTAL_COUNT : LEADERBOARD_MAX_COMPLETE_TIME;

	int32 nMin = m_leaderboardDataList[m_pendingRequest.leaderboardType][0].m_iScore;
	int32 nMax = m_leaderboardDataList[m_pendingRequest.leaderboardType][ unEntries - 1 ].m_iScore;

	nMin = clamp( nMin, 0, nMaxScore );
	nMax = clamp( nMax, 0, nMaxScore );

	CLeaderboardBucketizer *pBuckets = new CLeaderboardBucketizer();
	pBuckets->Init( 0, unEntries );
	pBuckets->SetRange( nMin, nMax );
	for ( uint32 i=0; i<unEntries; ++i )
	{
		pBuckets->BucketizeScore( m_leaderboardDataList[m_pendingRequest.leaderboardType][i].m_iScore );
	}

	m_friendBuckets[ m_pendingRequest.leaderboardType ] = pBuckets;
}


//=============================================================================
bool CPortalLeaderboard::SendQuery_EnumFriends()
{
#if defined( _X360 )
	DevMsg( 1, "SendQuery_EnumFriends\n" );

	int iController = m_pendingRequest.iData;

	// initialize the spec
	ZeroMemory( &m_spec, sizeof(m_spec) );

	// The rating is the same as the time, so we don't need to retrieve any other columns
	m_spec.dwNumColumnIds = 0;
	m_spec.dwViewId = GetCurrentLeaderboardView();

	Assert( !m_hOverlapped );

	DWORD dwBufferSize = 0;
	DWORD ret = xonline->XFriendsCreateEnumerator( iController, 0, 100, &dwBufferSize, &m_hOverlapped );
	if ( ret == ERROR_SUCCESS )
	{
		m_bufAsyncReadResults.EnsureCapacity( dwBufferSize );
		ret = XEnumerate( m_hOverlapped, m_bufAsyncReadResults.Base(), dwBufferSize, NULL, &m_xOverlapped );
	}

	if ( ret != ERROR_IO_PENDING )
	{
		ClearAsyncData();
		return false;
	}

#endif // _X360

	return true;
}


//=============================================================================
bool CPortalLeaderboard::SendQuery_StatsFriends()
{
	//DevMsg( 1, "SendQuery_StatsFriends\n" );

#if defined( _X360 )
	Assert( m_hOverlapped == NULL );

	if ( m_friendsXuids.Count() == 0 )
	{
		return false;
	}

	DWORD dwBufferSize = 0;
	DWORD ret = XUserReadStats( 0, m_friendsXuids.Count(), m_friendsXuids.Base(), 1, &m_spec, &dwBufferSize, NULL, &m_xOverlapped );
	if ( ret == ERROR_INSUFFICIENT_BUFFER )
	{
		m_bufAsyncReadResults.EnsureCapacity( dwBufferSize );
		ret = XUserReadStats( 0, m_friendsXuids.Count(), m_friendsXuids.Base(), 1, &m_spec, &dwBufferSize, ( PXUSER_STATS_READ_RESULTS ) m_bufAsyncReadResults.Base(), &m_xOverlapped );
	}
	if ( ret != ERROR_IO_PENDING )
	{
		ClearAsyncData();
		return false;
	}

	return true;

#elif !defined( NO_STEAM )
	// Steam friends query
	SteamLeaderboard_t hLeaderboard = GetLeaderboardHandle();

	if ( hLeaderboard != 0 )
	{
		// load the specified leaderboard data. We only display k_nMaxLeaderboardEntries entries at a time
		SteamAPICall_t hSteamAPICall = steamapicontext->SteamUserStats()->DownloadLeaderboardEntries( hLeaderboard, k_ELeaderboardDataRequestFriends, 0, 0 );

		if ( hSteamAPICall )
		{
			// Register for the async callback
			m_callResultDownloadEntries.Set( hSteamAPICall, this, &CPortalLeaderboard::OnLeaderboardDownloadedEntries );

			return true;
		}
	}

	return false;
#else
	Assert( false ); // not yet implemented for this platform; return value undefined
	return false;
#endif
}


bool CPortalLeaderboard::SendQuery_StatsGlobalPage( void )
{
#ifndef NO_STEAM
	// Send an HTTP request for the file
	ISteamHTTP *pHTTP = steamapicontext->SteamHTTP();
	if ( !pHTTP )
	{
		Warning( "Can't get ISteamHTTP to get global graph data\n");
		return false;
	}

	const char* pchLeaderboardName = GetLeaderboardName( m_pendingRequest.leaderboardType, m_mapName );
	const char* pchFormat = "format=vdf"; // vdf == KeyValues format
	char pchParams[512];
	V_strncpy( pchParams, VarArgs( "?leaderboardName=%s&%s", pchLeaderboardName, pchFormat ), sizeof( pchParams ) );
	const char* pchURL = GetWEBAPIURL( "IPortal2Leaderboards", "GetBucketizedData", pchParams );

	HTTPRequestHandle hReq = pHTTP->CreateHTTPRequest( k_EHTTPMethodGET, pchURL );
	Assert( pHTTP->SetHTTPRequestNetworkActivityTimeout( hReq, 10 ) );
	SteamAPICall_t hCall;
	if ( !pHTTP->SendHTTPRequest( hReq, &hCall ) )
	{
		Warning( "Failed to get global graph data from %s\n", pchURL );
		return false;
	}

	m_callGlobalData.Set( hCall, this, &CPortalLeaderboard::OnLeaderboardDownloadGlobalData );
#endif

	return true;
}


#if !defined( NO_STEAM )

// If in future we want to read the stats off this entry, see LeaderboardExtraStats_t layout in client.dll
#define LEADERBOARD_PAGE_SIZE 100

void CPortalLeaderboard::OnLeaderboardDownloadedEntries( LeaderboardScoresDownloaded_t *pLeaderboardScoresDownloaded, bool bIOFailure )
{
	if ( bIOFailure || !pLeaderboardScoresDownloaded )
	{
		ClearAsyncData();

		m_bIsInvalid = true;

		return;
	}

	//DevMsg( 1, "OnLeaderboardDownloadedEntries\n" );

	LeaderboardEntry_t leaderboardEntry;

	// leaderboard entries handle will be invalid once we return from this function. Copy all data now.
	m_leaderboardDataList[m_pendingRequest.leaderboardType].Purge();
	m_nLocalPlayerIndex[m_pendingRequest.leaderboardType] = -1;

	int iEntries = MIN( pLeaderboardScoresDownloaded->m_cEntryCount, LEADERBOARD_PAGE_SIZE );
	const int iDups = leaderboard_duplicate_entries.GetInt();
	m_leaderboardDataList[m_pendingRequest.leaderboardType].SetCount( iEntries * iDups );
	for ( int i=0; i<iEntries; i++ )
	{
		//LeaderboardExtraStats_t stats;
		//memset( &stats, 0, sizeof(stats) );

		if ( steamapicontext->SteamUserStats()->GetDownloadedLeaderboardEntry( pLeaderboardScoresDownloaded->m_hSteamLeaderboardEntries, i, &leaderboardEntry, NULL, 0 ) )
		{
			for ( int j=0;j<leaderboard_duplicate_entries.GetInt();j++ )
			{
				AddLeaderboardEntry( &leaderboardEntry, i * iDups + j );
			}
		}
	}

	//SortListItems();

	BucketizeFriendsData();

	ClearAsyncData();
}


#ifdef BUILD_GLOBAL_LEADERBOARD_RES

void WriteLeaderboardToFile( const char* path, const char* mapName, CLeaderboardBucketizer* pBucket, LeaderboardType type )
{
	const char* pchLeaderboardName = CPortalLeaderboard::GetLeaderboardName( type, mapName );

	char fullpath[MAX_PATH];
	Q_snprintf( fullpath, sizeof( fullpath ), "%s%s.res", path, pchLeaderboardName );
	Q_FixSlashes( fullpath );
	Q_strlower( fullpath );

	KeyValuesAD pKVBuckets( "bucketizedData" );
	pBucket->SmoothValues();
	if ( pBucket->GetKeyValues( pKVBuckets ) )
	{
		CUtlBuffer buf( 0, 0, CUtlBuffer::TEXT_BUFFER );

		pKVBuckets->RecursiveSaveToFile( buf, 0 );
		bool bWriteSuccess = filesystem->WriteFile( fullpath, NULL, buf );

		if ( !bWriteSuccess )
		{
			DevMsg("Failed to create global leaderboard: %s\n", fullpath );
		}
	}
}


static const char* GetLeaderboardOutputPath()
{
	static char path[MAX_PATH];
	const char* pathID = "GAME";
	filesystem->RelativePathToFullPath( ".", pathID, path, sizeof( path ) );
	V_strncat( path, ".\\portal2_dlc1\\resource\\global_leaderboard\\", sizeof(path) );
	filesystem->CreateDirHierarchy( path, pathID );

	return path;
}

#endif // BUILD_GLOBAL_LEADERBOARD_RES


void CPortalLeaderboard::OnLeaderboardDownloadGlobalData( HTTPRequestCompleted_t *arg, bool bFailed )
{
	if ( m_globalBuckets[ m_pendingRequest.leaderboardType ] )
	{
		delete m_globalBuckets[ m_pendingRequest.leaderboardType ];
		m_globalBuckets[ m_pendingRequest.leaderboardType ] = NULL;
	}

	ISteamHTTP *pHTTP = steamapicontext->SteamHTTP();
	Assert( pHTTP );
	if ( !pHTTP )
	{
		m_bWasIOError = true;
		m_bIsInvalid = true;
		return;
	}

	if ( arg->m_eStatusCode != k_EHTTPStatusCode200OK )
	{
		Warning( "Failed to get leaderboard global data: HTTP status %d\n", arg->m_eStatusCode );

		bFailed = true;
	}
	else
	{
		if ( !arg->m_bRequestSuccessful )
		{
			bFailed = true;
		}
		if ( !bFailed )
		{
			uint32 unBodySize;
			if ( !pHTTP->GetHTTPResponseBodySize( arg->m_hRequest, &unBodySize ) )
			{
				Assert( false );
				bFailed = true;
			}
			else
			{
				CUtlBuffer bufRawData;
				bufRawData.SetBufferType( true, true );
				bufRawData.SeekPut( CUtlBuffer::SEEK_HEAD, unBodySize );

				if ( pHTTP->GetHTTPResponseBodyData( arg->m_hRequest, (uint8*)bufRawData.Base(), bufRawData.TellPut() ) )
				{
					KeyValues *pKV = new KeyValues( "bucketizedData" );
					if ( pKV->LoadFromBuffer( NULL, bufRawData ) )
					{
						uint32 nBuckets = pKV->GetInt( "bucketCount", 0 );
						uint32 unMin = pKV->GetInt( "min", 0 );
						uint32 unMax = pKV->GetInt( "max", 0 );
						uint32 unNumEntries = pKV->GetInt( "numEntries", 0 );

						LeaderboardBuckets_t globalBuckets;
						globalBuckets.EnsureCount( nBuckets );

						KeyValues *pKVBuckets = pKV->FindKey( "buckets" );
						KeyValues *pKVBucket = pKVBuckets->GetFirstSubKey();
						for ( uint32 i=0; i<nBuckets && pKVBucket != NULL; ++i, pKVBucket = pKVBucket->GetNextKey() )
						{
							uint32 nPlayerCount = pKVBucket->GetInt( "playerCount", 0 );

							globalBuckets[i] = nPlayerCount;
						}

						CLeaderboardBucketizer *pBuckets = new CLeaderboardBucketizer();
						pBuckets->Init( 0, unNumEntries );
						pBuckets->SetRange( unMin, unMax );
						pBuckets->CopyData( globalBuckets );
						m_globalBuckets[ m_pendingRequest.leaderboardType ] = pBuckets;

#ifdef BUILD_GLOBAL_LEADERBOARD_RES
						WriteLeaderboardToFile( GetLeaderboardOutputPath(), GetMapName(), pBuckets, m_pendingRequest.leaderboardType );
#endif // BUILD_GLOBAL_LEADERBOARD_RES
					}
					else
					{
						Warning( "Error parsing KeyValues for CPortalLeaderboard::OnLeaderboardDownloadGlobalData.\n" );
					}
				}
				else
				{
					bFailed = true;
				}
			}
		}

		if ( bFailed )
		{
			Warning( "Failed to get leaderboard global data: HTTP status %d\n", arg->m_eStatusCode );
		}
	}

	pHTTP->ReleaseHTTPRequest( arg->m_hRequest );

	ClearAsyncData();

	if ( bFailed )
	{
		m_bWasIOError = true;
		m_bIsInvalid = true;
	}
}


#endif


//=============================================================================
bool CPortalLeaderboard::HandleQuery_EnumFriends( void )
{
#if defined( _X360 )
	DevMsg( 1, "HandleQuery_EnumFriends\n" );

	// read the list of XUIDS!
	// if we got some xuids to query for stats, queue it up

	//int iController = m_pendingRequest.iData;

	DWORD iFriendsRead = 0;
	XGetOverlappedResult( &m_xOverlapped, &iFriendsRead, false );

	XONLINE_FRIEND *pFriends = ( XONLINE_FRIEND * )m_bufAsyncReadResults.Base();

	m_friendsXuids.RemoveAll();

	if ( iFriendsRead > 0 && pFriends != NULL )
	{
		// copy off the xuids into an array we can pass around
		for ( uint i=0; i<iFriendsRead; i++ )
		{
			m_friendsXuids.AddToTail( pFriends[i].xuid );
		}
	}

	// add the xuids of the local players if they are not duplicates
	for ( int i=0; i<m_localPlayerXUIDs.Count(); i++ )
	{
		if ( m_friendsXuids.Find( m_localPlayerXUIDs.Element(i) ) == m_friendsXuids.InvalidIndex() )
		{
			m_friendsXuids.AddToTail( m_localPlayerXUIDs.Element(i) );
		}
	}

	// if we have no friend records, remove the friend query job from the queue
	if ( m_friendsXuids.Count() == 0 && m_AsyncQueryQueue.Count() != 0 && m_AsyncQueryQueue.Head().asyncQueryType == QUERY_STATS_FRIENDS )
	{
		m_AsyncQueryQueue.RemoveAtHead();
	}

	ClearAsyncData();

#endif // _X360

	return true;
}


//=============================================================================
bool CPortalLeaderboard::HandleQuery_StatsFriends( void )
{
#if defined( _X360 )
	DevMsg( 1, "HandleQuery_StatsFriends\n" );

	//int iController = m_pendingRequest.iData;	// the controller index from the previous query

	XUSER_STATS_READ_RESULTS *pResults = ( XUSER_STATS_READ_RESULTS * )m_bufAsyncReadResults.Base();

	if ( !pResults )
	{
		ClearAsyncData();
		return true;
	}

	AddLeaderboardEntries( pResults );

	ClearAsyncData();
#endif // _X360

	return true;
}


bool CPortalLeaderboard::HandleQuery_StatsGlobalPage( void )
{
#ifdef _X360
	DevMsg( 1, "HandleQuery_StatsGlobalPage\n" );

	if ( m_globalBuckets[ m_pendingRequest.leaderboardType ] )
	{
		delete m_globalBuckets[ m_pendingRequest.leaderboardType ];
		m_globalBuckets[ m_pendingRequest.leaderboardType ] = NULL;
	}

	const char* pchLeaderboardName = GetLeaderboardName( m_pendingRequest.leaderboardType, m_mapName );

	char fullpath[MAX_PATH];
	Q_snprintf( fullpath, sizeof( fullpath ), "resource/global_leaderboard/%s.res", pchLeaderboardName );
	Q_FixSlashes( fullpath );
	Q_strlower( fullpath );

	KeyValuesAD pKV("globalLeaderboard");
	if ( pKV->LoadFromFile( filesystem, fullpath, "GAME" ) )
	{
		m_globalBuckets[ m_pendingRequest.leaderboardType ] = new CLeaderboardBucketizer();
		m_globalBuckets[ m_pendingRequest.leaderboardType ]->ProcessLeaderboardEntries( pKV );
	}

	ClearAsyncData();

#endif
	
	return true;
}


bool CPortalLeaderboard::IsValidDataType( int dataType )
{
	return dataType >= 0 && dataType < NUM_LEADERBOARDS;
}


bool CPortalLeaderboard::IsAQueryPending()
{
	return m_pendingRequest.asyncQueryType != QUERY_NONE;
}


//=============================================================================
bool CPortalLeaderboard::StartSearching( void )
{
	m_bIsInvalid = false;
	CancelCurrentSearch();

#if !defined(NO_STEAM)
	// clear out old handles
	V_memset( m_LeaderboardHandles, 0, sizeof( m_LeaderboardHandles ) );
#endif

	m_iPrevSelectedRank = -1;

	PendingAsyncRequest_t request;

#if defined( _X360 )
	int iUserSlot = -1;

	// show the friends of the player who pushed the last button
	for ( DWORD iSlot = 0; iSlot < XBX_GetNumGameUsers(); ++iSlot )
	{
#ifdef _GAMECONSOLE
		if ( !BaseModUI::CUIGameData::Get()->IsGuestOrOfflinePlayerWhenSomePlayersAreOnline( iSlot ) )
#endif
		{
			iUserSlot = iSlot;
			break;
		}
	}

	if ( iUserSlot == -1 )
	{
		return false;
	}

	int iController = XBX_GetUserId( iUserSlot );

	request.iData = iController;
	for ( int i=0; i<NUM_LEADERBOARDS; ++i )
	{
		request.leaderboardType = (LeaderboardType)i;

		request.asyncQueryType = QUERY_ENUM_FRIENDS;
		m_AsyncQueryQueue.Insert( request );
		request.asyncQueryType = QUERY_STATS_FRIENDS;
		m_AsyncQueryQueue.Insert( request );
		request.asyncQueryType = QUERY_STATS_GLOBAL_PAGE;
		m_AsyncQueryQueue.Insert( request );
	}

	// this will be followed by queries of the friends' stats, and the rank 1 time.

#elif !defined( NO_STEAM )
	// STEAM CPortalLeaderboard
	for ( int i=0; i<NUM_LEADERBOARDS; ++i )
	{
		request.asyncQueryType = QUERY_FIND_LEADERBOARD;
		request.leaderboardType = (LeaderboardType)i;
		request.iData = 0;
		m_AsyncQueryQueue.Insert( request );
		request.asyncQueryType = QUERY_STATS_FRIENDS;
		m_AsyncQueryQueue.Insert( request );
		request.asyncQueryType = QUERY_STATS_GLOBAL_PAGE;
		m_AsyncQueryQueue.Insert( request );
	}

#endif 

	SendNextRequestInQueue();

	return true;
}


void CPortalLeaderboard::CancelCurrentSearch( void )
{
	ClearAsyncData();

	// remove all queued queries
	m_AsyncQueryQueue.RemoveAll();
}


bool CPortalLeaderboard::IsInvalid()
{
	return m_bIsInvalid;
}

bool CPortalLeaderboard::WasIOError()
{
	return m_bWasIOError;
}


bool CPortalLeaderboard::IsQuerying()
{
	return m_AsyncQueryQueue.Count() != 0 || m_pendingRequest.asyncQueryType != QUERY_NONE;
}

void CPortalLeaderboard::DoGladosSpokenReaction( char* szGladosLine, int* nLeaderboardIndexToDisplay )
{
	SetGladosIsAllowedToSpeak( false );
	SetGladosHasSpoken();

	// Figure out what glados should say
	int nTimeEvent = EVENT_NO_CHANGE; // No change by default
	int nPortalEvent = EVENT_NO_CHANGE;
	int nImprovedLeaderboardIndex = LEADERBOARD_TIME;

	if ( DidPlayerImproveOwnScore( LEADERBOARD_TIME ) )
	{
		// If our time is better than the best time
		if( DidPlayerScoreBest( LEADERBOARD_TIME ) )
		{
			nTimeEvent = BEST_TIME;
		}
		else if( DidPlayerMakeFirstScore() )
		{
			nTimeEvent = INITIAL_SCORE;
		}
		// If our rank changed (it's only allowed to get better)
		else if( DidPlayerRankUp( LEADERBOARD_TIME ) )
		{
			nTimeEvent = PASS_FRIEND;
		}
		// If we were within 5 seconds of our next highest friend and our rank didn't change
		else if( DidPlayerGetCloseToNextFriend( LEADERBOARD_TIME ) )
		{
			nTimeEvent = ALMOST_BEAT_FRIEND;
		}
		// Beat our time but nothing else remarkable
		else
		{
			nTimeEvent = EVENT_BEAT_SELF;
		}
	}

	if( DidPlayerImproveOwnScore( LEADERBOARD_PORTAL ) )
	{
		// Best portals?
		if( DidPlayerScoreBest( LEADERBOARD_PORTAL ) )
		{
			nPortalEvent = BEST_PORTALS;
		}
		else if( DidPlayerMakeFirstScore() )
		{
			nPortalEvent = INITIAL_SCORE;
		}
		else if( DidPlayerRankUp( LEADERBOARD_PORTAL ) )
		{	
			nPortalEvent = PASS_FRIEND;
		}
		// If we were within 2 portals of our next highest friend and our rank didn't change
		else if( DidPlayerGetCloseToNextFriend( LEADERBOARD_PORTAL ) )
		{
			nPortalEvent = ALMOST_BEAT_FRIEND;
		}
		else 
		{
			nPortalEvent = EVENT_BEAT_SELF;
		}
	}


	int nChosenEvent;
	// Choose which stat to talk about.  When importance of each event is the same, we prefer to mention
	// the portal change, since they were probably trying to optimize their portal score
	if( nPortalEvent > nTimeEvent )
	{
		nChosenEvent = nPortalEvent;
		nImprovedLeaderboardIndex = LEADERBOARD_PORTAL;
	}
	else
	{
		nChosenEvent = nTimeEvent;
		nImprovedLeaderboardIndex = LEADERBOARD_TIME;
	}	

	// Pull out the string we want
	char* szChosenGladosLine = m_GladosLines[ nChosenEvent ][ RandomInt(0, m_GladosLines[ nChosenEvent ].Count() - 1)];
	// Speak!
	//vgui::surface()->PlaySound( szChosenGladosLine );
	V_strcpy( szGladosLine,szChosenGladosLine );

	if( nLeaderboardIndexToDisplay )
	{
		*nLeaderboardIndexToDisplay = nImprovedLeaderboardIndex;
	}

}

void CPortalLeaderboard::SetGladosIsAllowedToSpeak( bool bAllowed )
{
	m_bGladosAllowedToSpeak = bAllowed;
}

bool CPortalLeaderboard::IsGladosAllowedToSpeak()
{
	return (m_bGladosAllowedToSpeak && !m_bGladosHasSpoken);
}

void CPortalLeaderboard::SetGladosHasSpoken()
{
	m_bGladosHasSpoken = true;
}

bool CPortalLeaderboard::DidPlayerScoreBest( LeaderboardType type )
{
	const PortalLeaderboardItem_t *pData = GetBestPlayer( type );
	Assert( pData );
	if( pData )
	{
		if( type == LEADERBOARD_TIME )
		{
			return (g_nTimeScoreTempMostRecent < pData->m_iScore);
		}
		else
		{
			return (g_nPortalScoreTempMostRecent < pData->m_iScore);
		} 
	}
	return false;
}

bool CPortalLeaderboard::DidPlayerRankUp( LeaderboardType type )
{
	const PortalLeaderboardItem_t *pData = GetNextTargetPlayer( type );
	int nNextFriendScore = -INT_MAX; // Unbeatable score
	if( pData )
	{
		nNextFriendScore = pData->m_iScore;
	}

	if( type == LEADERBOARD_TIME )
	{
		// Is your new score higher than your next highest ranked friend's score?
		// This implies that you have ranked up.
		return (g_nTimeScoreTempMostRecent <= nNextFriendScore);
	}
	else
	{
		return (g_nPortalScoreTempMostRecent <= nNextFriendScore);
	} 
}

bool CPortalLeaderboard::DidPlayerGetCloseToNextFriend( LeaderboardType type )
{
	const PortalLeaderboardItem_t *pData = GetNextTargetPlayer( type );
	int nNextFriendScore = -INT_MAX; // Unbeatable score
	if( pData )
	{
		nNextFriendScore = pData->m_iScore;
	}

	if( type == LEADERBOARD_TIME )
	{
		// Is your score within 5 seconds (500ms) of your next highest ranked friend?
		int nDiff = g_nTimeScoreTempMostRecent - nNextFriendScore;
		return ( nDiff <= 500 && nDiff >= 0 );
	}
	else
	{
		// Is your score within 2 portals of your next highest ranked friend?
		int nDiff = g_nPortalScoreTempMostRecent - nNextFriendScore;
		return (nDiff <= 2 && nDiff >= 0);
	}
}

bool CPortalLeaderboard::DidPlayerImproveOwnScore( LeaderboardType type )
{
	const PortalLeaderboardItem_t *pData = GetCurrentBest( type );
	int nStartingScore = -INT_MAX; // Unbeatable
	if( pData )
	{
		nStartingScore = pData->m_iScore;
	}
	else // No previous score, so yea...we did improve our score
	{
		return true;
	}

	if( type == LEADERBOARD_TIME )
	{
		// Is your time better than your original score?
		return g_nTimeScoreTempMostRecent < nStartingScore;
	}
	else
	{
		return g_nPortalScoreTempMostRecent < nStartingScore;
	}
}

bool CPortalLeaderboard::DidPlayerMakeFirstScore( void )
{
	const PortalLeaderboardItem_t *pData = GetCurrentBest( LEADERBOARD_TIME );
	// If we have data, then we've played before
	if( pData )
	{
		return false;
	}

	return true;
}


const PortalLeaderboardItem_t* CPortalLeaderboard::GetPlayer( LeaderboardType leaderboardType, StatType_t statType )
{
	switch ( statType )
	{
	case STAT_BEST:
		return GetBestPlayer( leaderboardType );
		break;
	case STAT_TARGET:
		return GetNextTargetPlayer( leaderboardType );
		break;
	default:
	case STAT_CURRENT:
		return GetCurrentBest( leaderboardType );
		break;
	}
}


CLeaderboardBucketizer* CPortalLeaderboard::GetBucketizedFriendData( LeaderboardType type )
{
	return m_friendBuckets[type];
}


CLeaderboardBucketizer* CPortalLeaderboard::GetBucketizedGlobalData( LeaderboardType type )
{
	return m_globalBuckets[type];
}
