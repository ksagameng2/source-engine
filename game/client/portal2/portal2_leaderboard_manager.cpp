//===== Copyright  Valve Corporation, All rights reserved. ======//
//
//  Fetch leaderboard data for Portal 2
//
//================================================================//
#include "cbase.h"

#include "portal2_leaderboard_manager.h"
#include "filesystem.h"

#ifdef _X360
#include "EngineInterface.h"
#include "gameui_util.h"
#include "gameui/portal2/uigamedata.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


char CPortalLeaderboardManager::m_szTempScoresMap[ MAX_PATH ] = "";


CPortalLeaderboardManager g_PortalLeaderboardManager( "PortalLeaderboardManager" );


CPortalLeaderboardManager* PortalLeaderboardManager()
{
	return &g_PortalLeaderboardManager;
}


CPortalLeaderboardManager::CPortalLeaderboardManager( const char* name ) : CAutoGameSystemPerFrame( name )
{
	m_pCurrentLeaderbaord = NULL;
	m_pKVChallengeMapNames = NULL;
}


CPortalLeaderboardManager::~CPortalLeaderboardManager()
{
	m_leaderboards.PurgeAndDeleteElements();
	m_pCurrentLeaderbaord = NULL;

	m_pKVChallengeMapNames->deleteThis();
	m_pKVChallengeMapNames = NULL;
}


bool CPortalLeaderboardManager::Init()
{
#if !defined( NO_STEAM )
	Assert( g_pMatchFramework );
	if ( g_pMatchFramework )
	{
		g_pMatchFramework->GetEventsSubscription()->Subscribe( this );
	}
#endif

	LoadChallengeMapList();

	return true;
}


void CPortalLeaderboardManager::LevelShutdownPostEntity()
{
	CleanupLeaderboard();
}

void CPortalLeaderboardManager::Shutdown()
{
#if !defined( NO_STEAM )
	if ( g_pMatchFramework )
	{
		g_pMatchFramework->GetEventsSubscription()->Unsubscribe( this );
	}
#endif
}


void CPortalLeaderboardManager::Update( float frametime )
{
	if ( m_pCurrentLeaderbaord )
	{
		m_pCurrentLeaderbaord->Update();
	}
}


CPortalLeaderboard* CPortalLeaderboardManager::GetLeaderboard( const char* mapName )
{
	// if there's no player signed in, don't get leaderboard
#if !defined( NO_STEAM )
	if ( !( steamapicontext && steamapicontext->SteamUser() && steamapicontext->SteamUser()->BLoggedOn() && steamapicontext->SteamMatchmaking() ) )
#elif defined( _X360 )
	if ( !BaseModUI::CUIGameData::Get()->AnyUserConnectedToLIVE() ) // If either player is online with LIVE, that's good enough because the session is still established
#endif
	{
		return NULL;
	}

	// if some leaderbaord is querying, don't do anything
	if ( m_pCurrentLeaderbaord && m_pCurrentLeaderbaord->IsQuerying() )
	{
		return NULL;
	}

	int index = m_leaderboards.Find( mapName );
	if ( index == m_leaderboards.InvalidIndex() )
	{
		index = m_leaderboards.AddString( mapName );
		m_leaderboards[index] = new CPortalLeaderboard( mapName );
		m_leaderboards[index]->StartSearching();
	}

	m_pCurrentLeaderbaord = m_leaderboards[index];

	return m_pCurrentLeaderbaord;
}


void CPortalLeaderboardManager::CleanupLeaderboard()
{
	m_leaderboards.PurgeAndDeleteElements();
	m_pCurrentLeaderbaord = NULL;
}


KeyValues* CPortalLeaderboardManager::GetChallengeMapsFromChapter( uint32 nChapter, bool bCoop /*= false*/ )
{
	if ( !m_pKVChallengeMapNames )
	{
		return NULL;
	}

	const char* pchMode = bCoop ? "coop" : "sp";
	KeyValues* pKVMode = m_pKVChallengeMapNames->FindKey( pchMode );
	KeyValues* pKVChapter = pKVMode->FindKey( VarArgs( "chapter_%d", nChapter ) );

	return pKVChapter;
}


// IMatchEventsSink
void CPortalLeaderboardManager::OnEvent( KeyValues *pEvent )
{
	char const *szName = pEvent->GetName();

	if ( !Q_stricmp( "OnProfilesChanged", szName ) )
	{
		CleanupLeaderboard();
		SetTempScoresMap( "" );
	}
}


bool CPortalLeaderboardManager::LoadChallengeMapList()
{
	Assert( m_pKVChallengeMapNames == NULL );

	m_pKVChallengeMapNames = new KeyValues( "challenge_maplist" );
	bool bSuccess = m_pKVChallengeMapNames->LoadFromFile( filesystem, "challenge_maplist.txt" );

	if ( !bSuccess )
	{
		m_pKVChallengeMapNames->deleteThis();
		m_pKVChallengeMapNames = NULL;
	}

	return bSuccess;
}
