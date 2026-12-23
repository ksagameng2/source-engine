//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#include "cbase.h"
#include <time.h>

#if !defined( _GAMECONSOLE )

#include "portal2_research_data_tracker.h"
#include "portal_player.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

#define RESEARCH_FILE_NAME "portal2_research_data.csv"
static ConVar record_research_data( "record_research_data", "0", FCVAR_NONE, "In challenge and editor maps, output research data to portal2_research_data.csv if enabled" );

CPortal2ResearchDataTracker g_Portal2ResearchDataTracker;


bool CPortal2ResearchDataTracker::Init()
{
#if !defined( NO_STEAM )
	if ( g_pMatchFramework && g_pMatchFramework->GetEventsSubscription())
	{
		g_pMatchFramework->GetEventsSubscription()->Subscribe( this );
	}
#endif

	ResetResearchData();

	return true;
}


void CPortal2ResearchDataTracker::Shutdown( void )
{
#if !defined( NO_STEAM )
	if ( g_pMatchFramework && g_pMatchFramework->GetEventsSubscription() )
	{
		g_pMatchFramework->GetEventsSubscription()->Unsubscribe( this );
	}
#endif
}


void CPortal2ResearchDataTracker::LevelInitPostEntity()
{
	BeginRecordResearchData();
}


void CPortal2ResearchDataTracker::OnEvent( KeyValues *pEvent )
{
	char const *szEvent = pEvent->GetName();

	if ( !Q_stricmp( "OnMatchSessionUpdate", szEvent ) )
	{
		// If state is 'closed' then the user is returning to the main menu, thus we need to end our current session
		const char *pzState = pEvent->GetString( "state" );
		if ( !Q_stricmp( "closed", pzState ) )
		{
			Event_PlayerGaveUp();
		}
	}
}


//Called when the player quit the level (only work for challenge and editor maps)
void CPortal2ResearchDataTracker::Event_PlayerGaveUp()
{
	WriteResearchDataToFile( false );
	ResetResearchData();
}


// Called when the player reaches the end of the level (only work for challenge and editor maps)
void CPortal2ResearchDataTracker::Event_LevelCompleted()
{
	WriteResearchDataToFile( true );
	ResetResearchData();
}


void CPortal2ResearchDataTracker::IncrementPortalFired( CPortal_Player* pPortalPlayer )
{
	int nStatIndex = GetStatIndex( pPortalPlayer );
	m_nPortalFired[nStatIndex]++;
}


void CPortal2ResearchDataTracker::IncrementStepsTaken( CPortal_Player* pPortalPlayer )
{
	int nStatIndex = GetStatIndex( pPortalPlayer );
	m_nStepsTaken[nStatIndex]++;
}


void CPortal2ResearchDataTracker::IncrementDeath( CPortal_Player* pPortalPlayer )
{
	int nStatIndex = GetStatIndex( pPortalPlayer );
	m_nDeaths[nStatIndex]++;
}


void CPortal2ResearchDataTracker::SetPlayerName( CPortal_Player* pPortalPlayer )
{
	int nStatIndex = GetStatIndex( pPortalPlayer );
	Q_snprintf( m_pszName[nStatIndex], sizeof( m_pszName[nStatIndex] ), pPortalPlayer->GetPlayerName() );
}


void CPortal2ResearchDataTracker::ResetResearchData()
{
	V_memset( m_nPortalFired, 0, sizeof( m_nPortalFired ) );
	V_memset( m_nStepsTaken, 0, sizeof( m_nStepsTaken ) );
	V_memset( m_nDeaths, 0, sizeof( m_nDeaths ) );

	// clear name
	V_memset( m_pszName[0], 0, sizeof( m_pszName[0] ) );
	V_memset( m_pszName[1], 0, sizeof( m_pszName[1] ) );
}


bool CPortal2ResearchDataTracker::ShouldResetStartTime()
{
	if ( GameRules()->IsMultiplayer() )
	{
		for ( int i=0; i<MAX_COOP_PLAYER_STATS; ++i )
		{
			if ( m_nDeaths[i] )
			{
				return false;
			}
		}
	}
	else
	{
		if ( m_nDeaths[0] )
		{
			return false;
		}
	}

	return true;
}


int CPortal2ResearchDataTracker::GetStatIndex( CPortal_Player* pPortalPlayer )
{
	if ( GameRules()->IsMultiplayer() )
	{
		return pPortalPlayer->GetTeamNumber() == TEAM_BLUE ? 0 : 1;
	}
	else
	{
		return 0;
	}
}


void CPortal2ResearchDataTracker::BeginRecordResearchData()
{
	if ( ShouldResetStartTime() )
	{
		Plat_GetLocalTime( &m_levelStartLocalTime );
	}

	m_bWritten = false;
}


// output research data to portal2_research_data.csv
void CPortal2ResearchDataTracker::WriteResearchDataToFile( bool bLevelCompleted )
{
	if ( !record_research_data.GetBool() || m_bWritten )
	{
		return;
	}

	const char* pFileName = RESEARCH_FILE_NAME;
	bool bFileExists = g_pFullFileSystem->FileExists( pFileName );

	// append this survey result as a row in the existing table
	FileHandle_t handle = g_pFullFileSystem->Open( pFileName, "a" );
	if ( g_pFullFileSystem->IsOk( handle ) == false )
	{
		Warning( "Failed to write to survey file '%s'\n", pFileName );
		return;
	}

	if ( !bFileExists )
	{
		g_pFullFileSystem->FPrintf( handle, "Name,Date,Level,Completed Level,Start Time,End Time, Elapsed Time(seconds), Portals Fired, Steps Taken, Deaths\n" );
	}

	char pszMap[64];
	Q_FileBase( STRING( gpGlobals->mapname ), pszMap, sizeof( pszMap ) );

	char pszDate[32];
	Q_snprintf( pszDate, sizeof( pszDate ), "%02i-%02i-%i", m_levelStartLocalTime.tm_mon + 1, m_levelStartLocalTime.tm_mday, m_levelStartLocalTime.tm_year + 1900 );

	char pszStartTime[32];
	Q_snprintf( pszStartTime, sizeof( pszStartTime ), "%02i:%02i:%02i", m_levelStartLocalTime.tm_hour, m_levelStartLocalTime.tm_min, m_levelStartLocalTime.tm_sec );

	struct tm levelEndLocalTime;
	Plat_GetLocalTime( &levelEndLocalTime );
	char pszEndTime[32];
	Q_snprintf( pszEndTime, sizeof( pszEndTime ), "%02i:%02i:%02i", levelEndLocalTime.tm_hour, levelEndLocalTime.tm_min, levelEndLocalTime.tm_sec );

	// elapsed time in seconds
	int nElapsedTime = int( Plat_timegm( &levelEndLocalTime ) - Plat_timegm( &m_levelStartLocalTime ) );

	for( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		int nStatIndex = i-1;
		const char* pName = m_pszName[nStatIndex];
		int nPortalsFired = m_nPortalFired[nStatIndex];
		int nStepsTaken = m_nStepsTaken[nStatIndex];
		int nDeaths = m_nDeaths[nStatIndex];

		// playername, mapname, date, time of submission, time played that bsp
		g_pFullFileSystem->FPrintf( handle, "%s,%s,%s,%i,%s,%s,%i,%i,%i,%i\n", pName, pszDate, pszMap, bLevelCompleted, pszStartTime, pszEndTime, nElapsedTime, nPortalsFired, nStepsTaken, nDeaths );
	}

	g_pFullFileSystem->Close( handle );

	m_bWritten = true;
}


#endif // !defined( _GAMECONSOLE )
