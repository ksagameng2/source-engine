//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )

#include "c_portal_gamestats.h"
#include "steamworks_gamestats.h"
#include "gameui_interface.h"
#include "portal_shareddefs.h"
#include "portal_gamerules.h"
#include "portal_mp_gamerules.h"
#include "portal2/basemodpanel.h"

#ifdef PORTAL2_PUZZLEMAKER

#include "puzzlemaker/puzzlemaker.h"

#endif // PORTAL2_PUZZLEMAKER

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

// If you want to collect stats, turn these on.
ConVar ogs_ui_data( "ogs_ui_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );
ConVar ogs_mic_data( "ogs_mic_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );
ConVar ogs_achievement_data( "ogs_achievement_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );

C_CPortalGameStats g_PortalGameStats;
C_CPortalGameStats::StatContainerList_t* C_CPortalGameStats::s_StatLists = new C_CPortalGameStats::StatContainerList_t();

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Hook up the this object to the gamestats driver in the engine and subscribe to the 
*				Match Making events
*		
*/
bool C_CPortalGameStats::Init( void )
{
#ifndef	_GAMECONSOLE
	if ( g_pMatchFramework && g_pMatchFramework->GetEventsSubscription())
	{
		g_pMatchFramework->GetEventsSubscription()->Subscribe( this );
	}
#endif
	gamestats = this; 
	return true; 	
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Need to unsubscribe to the MM events or crashes can occur. This gets called at dll 
*				shutdown so it's not critical, but including for good form.
*		
*/
void C_CPortalGameStats::Shutdown( void )
{
#ifndef	_GAMECONSOLE
	if ( g_pMatchFramework && g_pMatchFramework->GetEventsSubscription() )
	{
		g_pMatchFramework->GetEventsSubscription()->Unsubscribe( this );
	}
#endif
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	This function is what performs the actual stat submission. This should be called once
*				per map.
*		
*/
void C_CPortalGameStats::SubmitGameStats( KeyValues *pKV )
{
	STEAMWORKS_TESTSECRET() ; 

	int listCount = s_StatLists->Count();
	for( int i=0; i < listCount; ++i )
	{
		// Create a master key value that has stats everybody should share (map name, session ID, etc)
		(*s_StatLists)[i]->SendData(pKV);
		(*s_StatLists)[i]->Clear();
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Called by the engine's base stat driver. This is where we can add any map data and 
*				if necessary end the session.
*		
*/
bool C_CPortalGameStats::AddDataForSend( KeyValues *pKV, StatSendType_t sendType )
{
	return false;
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	This will queue up all the data for submission. Any base data that is shared among all
*				the stat tables can be inluded in the "basedata" KeyValue. The data in here needs to not
*				have any uniqueness dependency for the tables in question. If unsure, look at the tables
*				keys that are on the back end (Mike Blaszczak can answer questions).
*		
*/
void C_CPortalGameStats::AddMapData( void )
{
	KeyValues *pKV = new KeyValues( "basedata" );
	if ( !pKV )
		return;

	const char *pzMapName = MapName();
	
	if ( !pzMapName )
		pzMapName = "";

	pKV->SetString( "MapID", pzMapName );

	// Add all the vector based stats
	if ( ogs_ui_data.GetBool() )
	{
		for ( int k=0 ; k < m_AchievementData.Count() ; ++k )
			SubmitStat( m_AchievementData[ k ] );
	}

	if ( ogs_mic_data.GetBool() )
	{
		for ( int k=0 ; k < m_VectorMicUsage.Count() ; ++k )
			SubmitStat( m_VectorMicUsage[ k ] );
	}
	
	if ( ogs_achievement_data.GetBool() )
	{
		for ( int k=0 ; k < m_AchievementData.Count() ; ++k )
			SubmitStat( m_AchievementData[ k ] );
	}

	// Performs the actual stat submission
	SubmitGameStats( pKV );

	// Clear out the stat data
	// SubmitGameStats deletes the allocated data, we don't need to delete here
	m_VectorStuckPlayer.Purge();
	m_VectorUIUsage.Purge();
	m_VectorMicUsage.Purge();
	m_AchievementData.Purge();

	pKV->deleteThis();
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Submit any session specific data here, currently the client only sends Portal2SessionData
*		
*/
void C_CPortalGameStats::AddSessionData( bool bEndSession /*= true*/ )
{
	KeyValues *pKV = new KeyValues( "basedata" );
	if ( !pKV )
		return;

	// CAB: 5-24-11. We've changed when we submit the config data since we'll need to poll each frame
	// to see if the user has stero rendering enabled.
	if ( bEndSession && m_pConfigData )
	{		
		SubmitStat( m_pConfigData );
	}

	if ( m_pSessionData )
	{
		m_pSessionData->m_EndTime = GetSteamWorksSGameStatsUploader().GetTimeSinceEpoch();
		m_pSessionData->m_TotalTime = m_pSessionData->m_EndTime - m_pSessionData->m_StartTime;

		// When the player finishes the game, the script will set this convar. 
		extern ConVar cl_finale_completed;
		m_pSessionData->m_FinishedGame = cl_finale_completed.GetInt();

		SubmitStat( m_pSessionData );
	}
	
	if ( m_pConfigData || m_pSessionData )
	{
		SubmitGameStats( pKV );
	}

	// SubmitGameStats deletes the allocated data, we don't need to delete here
	m_pConfigData = NULL;
	m_pSessionData = NULL;
	
	pKV->deleteThis();
}


//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Initialize game type for Portal2SessionData
*		
*/
void C_CPortalGameStats::SetGameType()
{
	if( !m_pSessionData ) 
		return;

#ifdef PORTAL2_PUZZLEMAKER
	if ( g_pPuzzleMaker->GetActive() )
	{
		m_pSessionData->m_GameType = g_pPuzzleMaker->GetPuzzleInfo().m_bIsCoop ? GAMETYPE_PUZZLEMAKER_COOP_EDITING : GAMETYPE_PUZZLEMAKER_SP_EDITING;
		return;
	}
#endif // PORTAL2_PUZZLEMAKER
	
	if ( IMatchSession *pSession = g_pMatchFramework->GetMatchSession() )
	{
		if ( KeyValues *pSettings = pSession->GetSessionSettings() )
		{
			const char* pszGameMode = pSettings->GetString( "game/mode", "" );
			if ( FStrEq( pszGameMode, "sp" ) )
			{
				if ( FStrEq( pSettings->GetString( "options/play" ), "challenge" ) )
				{
					m_pSessionData->m_GameType = GAMETYPE_CHALLENGE_SP;
					return;
				}
				else if ( BASEMODPANEL_SINGLETON.GetCommunityMapQueueMode() == QUEUEMODE_USER_QUEUE )
				{
					m_pSessionData->m_GameType = GAMETYPE_COMMUNITY_SP;
					return;
				}
				else if ( BASEMODPANEL_SINGLETON.GetCommunityMapQueueMode() == QUEUEMODE_QUICK_PLAY )
				{
					m_pSessionData->m_GameType = GAMETYPE_COMMUNITY_SP_QUICKPLAY;
					return;
				}
				else
				{
					m_pSessionData->m_GameType = GAMETYPE_STANDARD_SP;
					return;
				}
			}
			else if ( FStrEq( pszGameMode, "coop" ) )
			{
				m_pSessionData->m_GameType = GAMETYPE_STANDARD_COOP;
				return;
			}
			else if ( FStrEq( pszGameMode, "coop_challenge" ) )
			{
				m_pSessionData->m_GameType = GAMETYPE_CHALLENGE_COOP;
				return;
			}
			else if ( FStrEq( pszGameMode, "coop_community" ) )
			{
				switch ( BASEMODPANEL_SINGLETON.GetCommunityMapQueueMode() )
				{
				case QUEUEMODE_USER_COOP_QUEUE:
					{
						m_pSessionData->m_GameType = GAMETYPE_COMMUNITY_COOP;
						return;
					}
				case QUEUEMODE_COOP_QUICK_PLAY:
					{
						m_pSessionData->m_GameType = GAMETYPE_COMMUNITY_COOP_QUICKPLAY;
						return;
					}
				}
			}
		}
	}

	AssertMsg(0, "Failed to assign GameType.");
}


//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Used to signal the start of a session. MUST be called at the start of every session.
*				This function calls into the steam works uploader so that it's data can be obtained.
*		
*/
void C_CPortalGameStats::OnSessionStart( void )
{
	if ( !m_bSessionActive )
	{
		Assert( !m_pSessionData );
		m_pSessionData = new SSessionData();

		Assert( !m_pConfigData );
		m_pConfigData = new SConfigStats();

		m_bSessionActive = true;
		GetConfigData();
		GetSteamWorksSGameStatsUploader().StartSession();

		m_pSessionData->m_StartTime = GetSteamWorksSGameStatsUploader().GetTimeSinceEpoch();

		SetGameType();
		
		if ( g_pMatchFramework->GetMatchSystem() && g_pMatchFramework->GetMatchSystem()->GetPlayerManager() )
		{
			IPlayerLocal *pPlayerLocal = g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( 0 );
			m_pSessionData->m_PlayerID = pPlayerLocal->GetXUID();
		}
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Used to signal the end of a session. MUST be called at the end of every session.
*				This function calls into the steam works uploader so that it's data can be obtained.
*		
*/
void C_CPortalGameStats::OnSessionEnd( void )
{
	m_bSessionActive = false;

	GetSteamWorksSGameStatsUploader().EndSession();
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Called at the beginning of every map load. Right now the session start/end logic is here.
*				TODO CAB: Once the MM events are being used we can use that to track the sessions bounds.
*		
*/
void C_CPortalGameStats::Event_LevelInit( void )
{
	// m_pSessionData doesn't get allocated when the user uses "map" command to load a map
	if ( !m_pSessionData )
	{
		return;
	}

	const char *pzMapName = MapName();

	// Only track the start map once
	if ( !m_pSessionData->m_StartMapID[0] )
	{
		V_strncpy( m_pSessionData->m_StartMapID, pzMapName, ARRAYSIZE(m_pSessionData->m_StartMapID) );
	}

	// We always copy the current map as our last map since it guarantees that we can track the ending map easily
	V_strncpy( m_pSessionData->m_EndMapID, pzMapName, ARRAYSIZE(m_pSessionData->m_EndMapID) );
}

void C_CPortalGameStats::Event_LevelShutdown( float flElapsed )
{
	// Send any map specific data we have
	AddMapData();
}

void C_CPortalGameStats::Event_UIEvent(  uint64 xuid, const char* action, uint64 gameFlags, const char *map )
{
	if ( xuid )
	{
		m_VectorUIUsage.AddToTail( new SUIUsage( xuid, action, gameFlags, map ) );
	}
}

void C_CPortalGameStats::Event_MicUsage( int iIndex, float flDuration, float flStartTime )
{
	if ( flDuration == 0.0f )
		return;

	CBasePlayer *pPlayer = UTIL_PlayerByIndex( iIndex );

	if ( !pPlayer )
		return;

	uint64 xuid = 0ull;
	if ( IPlayerLocal *pPlayerLocal = g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( 0 ) )
	{
		xuid = pPlayerLocal->GetXUID();
	}

	// If we still don't have a valid xuid we can exit out now.
	if ( !xuid )
		return;

	Vector pos = pPlayer->GetAbsOrigin();
	Vector look;
	pPlayer->EyeVectors( &look );

	m_VectorMicUsage.AddToTail( new SMicUsage( xuid, flDuration, flStartTime, pos, look ) );
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Checks to see if the user has stereo rendering enabled. 
*		
*/
void C_CPortalGameStats::Update( float frametime )
{
	if ( !m_pConfigData || m_pConfigData->m_StereoRendering || !materials )
		return;
	
	m_pConfigData->m_StereoRendering = materials->IsStereoActiveThisFrame();
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Gathers the data system configuration data for the player. Only happens once per session
*				and at the beginning of the session.
*		
*/
CEG_NOINLINE void C_CPortalGameStats::GetConfigData( void )
{
	extern ConVar in_joystick;
	// Is the gamepad enabled?
	if ( in_joystick.GetInt() )
	{
		m_pConfigData->m_AllowGamepad = true;
	}

	CEG_PROTECT_MEMBER_FUNCTION( C_CPortalGameStats_GetConfigData );

#if !defined( NO_STEAM )
	// Lets get the steam language
	if ( engine && steamapicontext && steamapicontext->SteamApps() && steamapicontext->SteamUtils() )
	{
		// We want to track the country code to help with localization
		const char * countryCode = steamapicontext->SteamUtils()->GetIPCountry();
		if ( countryCode != NULL )
		{
			V_strncpy( m_pConfigData->m_CountryCode, countryCode, ARRAYSIZE( m_pConfigData->m_CountryCode ) );
		}

		engine->GetUILanguage( m_pConfigData->m_TextLanguage, sizeof( m_pConfigData->m_TextLanguage ) );

		// Have steam tell us which audio language we are using
		const char* audioLanguage = steamapicontext->SteamApps()->GetCurrentGameLanguage();
		if ( audioLanguage )
		{
			V_strncpy( m_pConfigData->m_AudioLanguage, audioLanguage, ARRAYSIZE(m_pConfigData->m_AudioLanguage) );
		}
		else
		{
			V_strncpy( m_pConfigData->m_AudioLanguage, "unknown", ARRAYSIZE(m_pConfigData->m_AudioLanguage) );
		}
	}
	else
	{
		V_strncpy( m_pConfigData->m_AudioLanguage, "unknown", ARRAYSIZE(m_pConfigData->m_AudioLanguage) );
		V_strncpy( m_pConfigData->m_TextLanguage, "unknown", ARRAYSIZE(m_pConfigData->m_TextLanguage) );
	}

	static ConVarRef m_pitch("m_pitch");
	static ConVarRef con_enable("con_enable");
	static ConVarRef closecaption("closecaption");
	static ConVarRef cl_colorblind("cl_colorblind");
	static ConVarRef voice_vox("voice_vox");
	static ConVarRef mat_vsync( "mat_vsync" );
	static ConVarRef mat_triplebuffered( "mat_triplebuffered" );

	// Now lets check if "reverse mouse" is enabled
	if ( m_pitch.IsValid() && m_pitch.GetFloat() < 0.0f )
	{
		m_pConfigData->m_ReverseMouse = true;
	}

	// Now lets check if "enable console" is enabled
	if ( con_enable.IsValid() && con_enable.GetBool() )
	{
		m_pConfigData->m_AllowConsole = true;
	}

	// Now lets get our caption value (0,1 or 2)
	if ( cl_colorblind.IsValid() )
	{
		m_pConfigData->m_ColorBlind = cl_colorblind.GetInt();
	}

	// Now lets get our voice communication style
	if ( voice_vox.IsValid() )
	{
		m_pConfigData->m_OpenMic = voice_vox.GetInt();
	}

	// Now lets get the vsync value
	if ( mat_vsync.IsValid() )
	{
		m_pConfigData->m_Vsync = mat_vsync.GetInt();
	}

	// Now lets get the buffering value
	if ( mat_triplebuffered.IsValid() )
	{
		if ( mat_triplebuffered.GetInt() == 1 )
			m_pConfigData->m_BufferingMode = 3;
		if ( mat_triplebuffered.GetInt() == 0 )
			m_pConfigData->m_BufferingMode = 2;
		else
			m_pConfigData->m_BufferingMode = 0;

	}

	m_pConfigData->m_LowViolence = UTIL_IsLowViolence();

	// CAB: 5-24-11, need to delay submission of config data since we want to track if the user ever has stereo rendering enabled.
	// Therefore, we'll submit the config data stats at the end of the session.
	//SubmitStat( m_pConfigData-> );
#endif
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	This is the Match Making event handler and will be used to know why a user is exiting a session.
*				TODO CAB: MM isn't firing these events yet, but once it does we should use them.
*		
*/
#if !defined(_GAMECONSOLE)
void C_CPortalGameStats::OnEvent( KeyValues *pEvent )
{
	char const *szEvent = pEvent->GetName();

	if ( !Q_stricmp( "OnMatchSessionUpdate", szEvent ) )
	{
		// If state is 'closed' then the user is returning to the main menu, thus we need to end our current session
		const char *pzState = pEvent->GetString( "state" );
		if ( !Q_stricmp( "closed", pzState ) )
		{
			AddMapData();
			AddSessionData();
			OnSessionEnd();
		}
	}
	if ( !Q_stricmp( "OnHostChangeLevel", szEvent ) )
	{
		if( m_pSessionData )
		{
			++m_pSessionData->m_NumMapsCompleted;
		}
	}
	else if ( !Q_stricmp( "OnEngineLevelLoadingStarted", szEvent ) )
	{
		IMatchSession *pIMatchSession = g_pMatchFramework->GetMatchSession();
		if ( pIMatchSession )
		{
			// We only want to track 'sessions' that use any method other than the map command to start a map
			// and checking to see if we have a valid matchmaking session does this
			OnSessionStart();

			KeyValues *pFullSettings = pIMatchSession->GetSessionSettings();
			if ( pFullSettings && m_pSessionData )
			{
				if ( XBX_GetNumGameUsers() > 1 )
				{
					m_pSessionData->MatchMakingMethod = 1;
				}
				else if ( !Q_stricmp( "lan", pFullSettings->GetString( "system/network" ) ) )
				{
					m_pSessionData->MatchMakingMethod = 2;
				}
				else if ( !Q_stricmp( "friends", pFullSettings->GetString( "game/type" ) ) )
				{
					m_pSessionData->MatchMakingMethod = 3;
					m_pSessionData->m_PlayingWithFriend = 1;
				}
				else if ( !Q_stricmp( "quickmatch", pFullSettings->GetString( "game/type" ) ) )
				{
					m_pSessionData->MatchMakingMethod = 4;
				}
			}
		}
	}
	else if ( !Q_stricmp( szEvent, "OnPlayerAward" ) )
	{
		if ( g_pMatchFramework->GetMatchSystem() && g_pMatchFramework->GetMatchSystem()->GetPlayerManager() )
		{
			int iCtrlr = pEvent->GetInt( "iController" );
			IPlayerLocal *pPlayerMatch = g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( iCtrlr );
			C_BasePlayer *pPlayerLocal = C_BasePlayer::GetLocalPlayer();		
			if ( !pPlayerLocal || !pPlayerMatch )
				return;

			uint64 playerID =  pPlayerMatch->GetXUID();

			if ( playerID )
			{
				m_AchievementData.AddToTail( new SAchievementData( pEvent->GetString( "award" ), pPlayerLocal->GetAbsOrigin(), playerID ) );
			}
		}
	}
}
#endif

#ifdef PORTAL2_PUZZLEMAKER

void C_CPortalGameStats::StartNewEditorSession( int nGameType )
{
	Assert( !m_pSessionData );
	m_pSessionData = new SSessionData();

	m_pSessionData->m_StartTime = GetSteamWorksSGameStatsUploader().GetTimeSinceEpoch();
	m_pSessionData->m_GameType = nGameType;

	V_strcpy( m_pSessionData->m_StartMapID, MapName() );
	V_strcpy( m_pSessionData->m_EndMapID, MapName() );

	if ( g_pMatchFramework->GetMatchSystem() && g_pMatchFramework->GetMatchSystem()->GetPlayerManager() )
	{
		IPlayerLocal *pPlayerLocal = g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( 0 );
		m_pSessionData->m_PlayerID = pPlayerLocal->GetXUID();
	}
}


void C_CPortalGameStats::Event_PuzzleMakerActivate()
{
	OnSessionStart();
}


void C_CPortalGameStats::Event_PuzzleMakerDeactivate()
{
	if ( m_pSessionData )
	{
		// reset this incase user change session type
		m_pSessionData->m_GameType = g_pPuzzleMaker->GetPuzzleInfo().m_bIsCoop ? GAMETYPE_PUZZLEMAKER_COOP_EDITING : GAMETYPE_PUZZLEMAKER_SP_EDITING;
	}
	AddSessionData();
	OnSessionEnd();
}


void C_CPortalGameStats::Event_PuzzleMakerStartEditing()
{
	AddSessionData( false );
	StartNewEditorSession( g_pPuzzleMaker->GetPuzzleInfo().m_bIsCoop ? GAMETYPE_PUZZLEMAKER_COOP_EDITING : GAMETYPE_PUZZLEMAKER_SP_EDITING );
}


void C_CPortalGameStats::Event_PuzzleMakerStartPreviewing()
{
	bool bCoop = g_pPuzzleMaker->GetPuzzleInfo().m_bIsCoop;
	if ( m_pSessionData )
	{
		// reset this incase user change session type
		m_pSessionData->m_GameType = bCoop ? GAMETYPE_PUZZLEMAKER_COOP_EDITING : GAMETYPE_PUZZLEMAKER_SP_EDITING;
	}
	AddSessionData( false );
	StartNewEditorSession( bCoop ? GAMETYPE_PUZZLEMAKER_COOP_PREVIEWING : GAMETYPE_PUZZLEMAKER_SP_PREVIEWING );
}


CON_COMMAND_F( cl_puzzlemaker_activate, "This is called by puzzlemaker_internal when the editor is activated.", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN )
{
	g_PortalGameStats.Event_PuzzleMakerActivate();
}


CON_COMMAND_F( cl_puzzlemaker_deactivate, "This is called by puzzlemaker_internal when the editor is deactivated.", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN )
{
	g_PortalGameStats.Event_PuzzleMakerDeactivate();
}


CON_COMMAND_F( cl_puzzlemaker_start_editing, "This is called by puzzlemaker_internal when the view is fully in editor mode.", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN )
{
	g_PortalGameStats.Event_PuzzleMakerStartEditing();
}


CON_COMMAND_F( cl_puzzlemaker_start_previewing, "This is called by puzzlemaker_internal when the view is fully in preview mode.", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN )
{
	g_PortalGameStats.Event_PuzzleMakerStartPreviewing();
}

#endif // PORTAL2_PUZZLEMAKER

#endif // _GAMECONSOLE
