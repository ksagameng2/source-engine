//========= Copyright (c) Valve Corporation, All rights reserved. ============//
//
// Purpose: Manages community coop queue for local client player
//
//============================================================================//

#include "cbase.h"

#ifdef PORTAL2_PUZZLEMAKER

#include "portal_mp_gamerules.h"
#include "portal2/basemodpanel.h"
#include "c_user_message_register.h"
#include "c_community_coop.h"
#include "portal2/uigamedata.h"
#include "gameui_interface.h"
#include "portal2/vgenericwaitscreen.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar cm_community_debug_spew;
extern Color rgbaCommunityDebug;
ConVar cl_communitycoop_progress_throttle_rate( "cl_communitycoop_progress_throttle_rate", "0.3f" );

C_CommunityCoopManager g_CommunityCoopManager;


// ============================================================================
//
//  Handles waiting for the quickplay enumeration to complete
//
// ============================================================================
class CCM_WaitForDownloadOperation : public IMatchAsyncOperation
{
public:
	virtual bool IsFinished() { return false; }
	virtual AsyncOperationState_t GetState() { return AOS_RUNNING; }
	virtual uint64 GetResult() { return 0ull; }
	virtual void Release() { Assert( 0 ); }
	virtual void Abort()
	{
		g_CommunityCoopManager.AbortDownload();
	}

public:
	CCM_WaitForDownloadOperation() {}
	IMatchAsyncOperation * Prepare() { return this; }
}
g_CCM_WaitForDownloadOperation;

// ============================================================================
//
//  Checks state of enumeration to ensure that results have come back
//
// ============================================================================
class CCM_WaitForDownloadMapCallback : public BaseModUI::IWaitscreenCallbackInterface
{
public:

	CCM_WaitForDownloadMapCallback( void ) : m_bFinished( false ) { }

	virtual void OnThink()
	{
		if ( m_bFinished ) 
			return;

		m_bFinished = g_CommunityCoopManager.GetCurrentState() != CCM_WAITING_FOR_DOWNLOAD;
	}

	BaseModUI::IWaitscreenCallbackInterface *Prepare( void ) 
	{
		Assert( g_CommunityCoopManager.GetCurrentState() == CCM_WAITING_FOR_DOWNLOAD );
		m_bFinished = false; 
		return this; 
	}

private:
	bool	m_bFinished;
}
g_CCM_WaitForDownloadMapCallback;


void OpenWaitForDownloadMapDialog()
{
	BASEMODPANEL_SINGLETON.CloseAllWindows();

	// Throw up a "waiting for file download" wait screen
	KeyValues *pSettings = new KeyValues( "WaitScreen" );
	KeyValues::AutoDelete autodelete_pSettings( pSettings );
	pSettings->SetPtr( "options/asyncoperation", g_CCM_WaitForDownloadOperation.Prepare() );
	pSettings->SetPtr( "options/waitscreencallback", g_CCM_WaitForDownloadMapCallback.Prepare() );

	BaseModUI::CUIGameData::Get()->CloseWaitScreen( NULL, NULL );

	// We're still downloading, so stall while it works
	BaseModUI::CUIGameData::Get()->OpenWaitScreen( "#PORTAL2_WaitScreen_DownloadingPuzzle", 1.f, pSettings );
}


C_CommunityCoopManager::C_CommunityCoopManager()
{
	Reset();
}


void C_CommunityCoopManager::PostInit()
{
	// Subscribe to event notifications
	g_pMatchFramework->GetEventsSubscription()->Subscribe( this );
}


void C_CommunityCoopManager::Shutdown()
{
	// Subscribe to event notifications
	g_pMatchFramework->GetEventsSubscription()->Unsubscribe( this );
}


void C_CommunityCoopManager::LevelInitPostEntity()
{
	// set client voting_state to has_not_vote
	if ( IMatchSession *pIMatchSession = g_pMatchFramework->GetMatchSession() )
	{
		// check progress from both players
		KeyValues* pSettings = pIMatchSession->GetSessionSettings();
		int numMachines = pSettings->GetInt( "members/numMachines", 0 );
		if ( numMachines > 1 )
		{
			KeyValues *kvProgress = new KeyValues( "Portal2::ClientCommunityVotingState" );
			kvProgress->SetString( "run", "all" );
			kvProgress->SetUint64( "clxuid", g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( XBX_GetUserId( 0 ) )->GetXUID() );
			kvProgress->SetString( "voting_state", "has_not_voted" );
			pIMatchSession->Command( KeyValues::AutoDeleteInline( kvProgress ) );

			kvProgress = new KeyValues( "Portal2::ClientWorkshopDownloadProgress" );
			kvProgress->SetString( "run", "all" );
			kvProgress->SetUint64( "clxuid", g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( XBX_GetUserId( 0 ) )->GetXUID() );
			kvProgress->SetFloat( "workshop_map_progress", 0.f );
			pIMatchSession->Command( KeyValues::AutoDeleteInline( kvProgress ) );
		}
	}
	
	Reset();
}


void C_CommunityCoopManager::LevelShutdownPostEntity()
{
	Reset();
}


void C_CommunityCoopManager::OnWaitingForRateMap()
{
	// check progress from both players
	KeyValues* pSettings = g_pMatchFramework->GetMatchSession()->GetSessionSettings();

	int numMachines = pSettings->GetInt( "members/numMachines", 0 );
	if ( numMachines < 2 )
	{
		OnError();
		return;
	}

	bool bWaitingForRateMap = false;
	for ( int k = 0; k < numMachines; ++ k )
	{
		KeyValues *pMachine = pSettings->FindKey( CFmtStr( "members/machine%d", k ) );
		int numPlayers = pMachine->GetInt( "numPlayers" );
		for ( int j = 0; j < numPlayers; ++ j )
		{
			KeyValues *pPlayer = pMachine->FindKey( CFmtStr( "player%d", j ) );

			if ( KeyValues *kv_ui_state = pPlayer->FindKey( "game/voting_state" ) )
			{
				bWaitingForRateMap |= FStrEq( kv_ui_state->GetString(), "has_not_voted" );
			}
		}
	}

	if ( !bWaitingForRateMap )
	{
		m_eCCMState = CCM_WAITING_FOR_DOWNLOAD;

		OpenWaitForDownloadMapDialog();
	}
}


void C_CommunityCoopManager::OnWaitingForDownload()
{
	// See if it's ready to go
	UGCFileRequestStatus_t status = WorkshopManager().GetUGCFileRequestStatus( m_downloadingMap.m_hFile );	
	float flProgress = WorkshopManager().GetUGCFileDownloadProgress( m_downloadingMap.m_hFile );

	switch( status )
	{
	case UGCFILEREQUEST_ERROR:
		{
			//DISCONNECT
			Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] OnWaitingForDownload - UGCFILEREQUEST_ERROR\n" );
			OnError();
			return;
		}
	case UGCFILEREQUEST_READY:
		{
			// Move this up in priority to clear other requests
			WorkshopManager().PromoteUGCFileRequestToTop( m_downloadingMap.m_hFile );
		}
		break;
	case UGCFILEREQUEST_FINISHED:
		{
			flProgress = 1.f;

			// Set the mapID on the client here.  This makes sure we have the correct
			// steam badge and map name during level transition
			if( !engine->IsClientLocalToActiveServer() )
			{
				BASEMODPANEL_SINGLETON.SetCurrentCommunityMapID( m_downloadingMap.m_nPublishedFileId );
			}
		}
		break;

	default:
		break;
	}

	IMatchSession *pIMatchSession = g_pMatchFramework->GetMatchSession();

	if ( gpGlobals->curtime - m_flLastProgressUpdateTime > cl_communitycoop_progress_throttle_rate.GetFloat() )
	{
		KeyValues *kvProgress = new KeyValues( "Portal2::ClientWorkshopDownloadProgress" );
		kvProgress->SetString( "run", "all" );
		kvProgress->SetUint64( "clxuid", g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( XBX_GetUserId( 0 ) )->GetXUID() );
		kvProgress->SetFloat( "workshop_map_progress", flProgress );

		pIMatchSession->Command( KeyValues::AutoDeleteInline( kvProgress ) );

		m_flLastProgressUpdateTime = gpGlobals->curtime;
	}

	// check progress from both players
	KeyValues* pSettings = pIMatchSession->GetSessionSettings();

	int numMachines = pSettings->GetInt( "members/numMachines", 0 );
	if ( numMachines < 2 )
	{
		Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] OnWaitingForDownload - numMachine < 2 somehow\n" );
		OnError();
		return;
	}

	flProgress = 1.f;
	for ( int k = 0; k < numMachines; ++ k )
	{
		KeyValues *pMachine = pSettings->FindKey( CFmtStr( "members/machine%d", k ) );
		int numPlayers = pMachine->GetInt( "numPlayers" );
		for ( int j = 0; j < numPlayers; ++ j )
		{
			KeyValues *pPlayer = pMachine->FindKey( CFmtStr( "player%d", j ) );
			float flPlayerProgress = pPlayer->GetFloat( "game/workshop_map_progress" );
			flProgress = MIN( flProgress, flPlayerProgress );
		}
	}

	// Get progress from both players and update the spinner here
	BaseModUI::CUIGameData::Get()->UpdateWaitPanel( m_downloadingMap.m_hFile, flProgress );
	BaseModUI::CUIGameData::Get()->UpdateWaitPanel( "#PORTAL2_WaitScreen_DownloadingPuzzle", 1.0f );

	if ( flProgress == 1.f )
	{
		m_eCCMState = CCM_TRANSITIONING;
	}
}


void C_CommunityCoopManager::OnLevelTransition()
{
	switch ( m_nTransitionFrom )
	{
	case FROM_MAIN_MENU:
		{
			// wait screen dialog
			if ( IMatchSession *pIMatchSession = g_pMatchFramework->GetMatchSession() )
			{
				const char* pszMapName = pIMatchSession->GetSessionSystemData()->GetString( "game/map" );
				if( !pszMapName || !pszMapName[0] )
				{
					if ( !FStrEq( "host", pIMatchSession->GetSessionSystemData()->GetString( "type", "host" ) ) )
					{
						Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] OnLevelTransition - client is ready to start [%s]\n", pszMapName );
						BASEMODPANEL_SINGLETON.OnClientReady();
					}
					else
					{
						CUtlString strMapName = GetCommunityMapName( BASEMODPANEL_SINGLETON.GetCurrentCommunityMapID() );
						Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] OnLevelTransition - host starting map [%s]\n", strMapName.Get() );
						// The host needs to update the map that the players will be going to
						KeyValues *pSettings = new KeyValues( "update" );
						KeyValues::AutoDelete autodelete( pSettings );
						pSettings->SetString( "update/game/map", strMapName.Get() );

						pIMatchSession->UpdateSessionSettings( pSettings );

						if( cm_community_debug_spew.GetBool() ) DevMsg( "Updating map to: %s", strMapName.Get() );
					}
				}
				else
				{
					const char* pszName = FStrEq( "host", pIMatchSession->GetSessionSystemData()->GetString( "type", "host" ) ) ? "host" : "client";
					Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] OnLevelTransition - no map name on the [%s]\n", pszName );
				}
			}
		}
		break;
	case FROM_SKIP_MAP:
	case FROM_RATE_MAP:
		{
			// start playing transition movie
			engine->ExecuteClientCmd( "playvideo_end_level_transition p2_menu01 2" );

			if ( engine->IsClientLocalToActiveServer() )
			{
				// Save this for later reference
				BASEMODPANEL_SINGLETON.SetCurrentCommunityMapID( m_downloadingMap.m_nPublishedFileId );

				const char* pszCommand = CFmtStr( "mp_select_level %s", GetCommunityMapName( m_downloadingMap.m_nPublishedFileId ).Get() );
				if( cm_community_debug_spew.GetBool() ) DevMsg( "Transitioning to map: %s\n", pszCommand );
				engine->ServerCmd( pszCommand );
			}
		}
		break;
	default:
		Assert( 0 );
	}

	m_eCCMState = CCM_NONE;
}


void C_CommunityCoopManager::Update( float frametime )
{
	// We only want to run if we're playing through the coop queue or coop quick play
	if(	!BASEMODPANEL_SINGLETON.IsCommunityCoop() )
	{
		return;
	}

	if ( IMatchSession *pIMatchSession = g_pMatchFramework->GetMatchSession() )
	{
		switch ( m_eCCMState )
		{
		case CCM_WAITING_FOR_RATE_MAP:
			{
				OnWaitingForRateMap();
			}
			break;
		case CCM_WAITING_FOR_DOWNLOAD:
			{
				OnWaitingForDownload();
			}
			break;
		case CCM_TRANSITIONING:
			{
				OnLevelTransition();
			}
			break;
		case CCM_WAITING_FOR_FILE_INFO:
			{
				PublishedFileId_t currentID = BASEMODPANEL_SINGLETON.GetCurrentCommunityMapID();
				const PublishedFileInfo_t* pInfo = WorkshopManager().GetPublishedFileInfoByID( currentID );
				// If no pInfo, that means there's no unplayed maps with the given quickplay playlist
				if( !pInfo )
				{
					if( gpGlobals->curtime - m_flInfoUpdateTime > 5.f )
					{
						if( cm_community_debug_spew.GetBool() ) ConColorMsg( rgbaCommunityDebug, "Info timed out waiting for ID %llu.  DISCONNECT!\n", currentID );
						g_pMatchFramework->GetEventsSubscription()->BroadcastEvent( new KeyValues( "OnMatchSessionUpdate", "state", "error", "error", "nopuzzle" ) );
						Reset();

						Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] CCM_WAITING_FOR_FILE_INFO - Failed\n" );
					}

					return;
				}

				if( cm_community_debug_spew.GetBool() ) ConColorMsg( rgbaCommunityDebug, "FileInfo recieved for %llu.  Starting download...\n", currentID );

				Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] CCM_WAITING_FOR_FILE_INFO - Success\n" );

				BroadcastStartDownloadingMap( pInfo );
				m_eCCMState = CCM_WAITING_FOR_DOWNLOAD;
			}
			break;
		case CCM_SENDING_CLIENT_HISTORY:
			{
				Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] Sending Client History\n" );
				OnClientReady();
			}
			break;
		}
	}
}


bool C_CommunityCoopManager::IsInPartnerHistoryQueue( PublishedFileId_t fileID )
{
	for ( int i=0; i<m_partnerHistoryQueue.Count(); ++i )
	{
		if ( m_partnerHistoryQueue[i].m_nPublishedFileId == fileID )
		{
			return true;
		}
	}

	return false;
}


void C_CommunityCoopManager::ClearPartnerHistory()
{
	m_partnerHistoryQueue.Purge();
}


void C_CommunityCoopManager::OnClientReady()
{	
	if( m_eCCMState != CCM_SENDING_CLIENT_HISTORY )
	{
		if( cm_community_debug_spew.GetBool() ) ConColorMsg( rgbaCommunityDebug,"Begin sending client history\n");
	}

	m_eCCMState = CCM_SENDING_CLIENT_HISTORY;

	// send history queue to the server if needed
	if ( BASEMODPANEL_SINGLETON.QueueHistoryReady() )
	{
		if( cm_community_debug_spew.GetBool() ) ConColorMsg( rgbaCommunityDebug,"Queue history ready. Sending...\n");
		// partner client sends history info to the host for quickplay
		KeyValues *kvHistoryQueue = new KeyValues( "CommunityCoopPartnerHistoryInfo" );
		kvHistoryQueue->SetString( "run", "host" );

		int nCoopCount = 0;
		// Handle all of our community maps we know about
		unsigned int nNumHistory = BASEMODPANEL_SINGLETON.GetNumQueueHistoryEntries();
		if ( nNumHistory )
		{
			
			for ( unsigned int i = 0; i < nNumHistory; i++ )
			{
				const PublishedFileInfo_t *pResult = BASEMODPANEL_SINGLETON.GetQueueHistoryEntry( i );
				if ( pResult == NULL )
				{
					// FIXME: Handle this error case!
					continue;
				}

				if ( pResult->HasTag( "Cooperative" ) )
				{
					nCoopCount++;
					KeyValues *pPublishedFileInfoKey = new KeyValues( "PublishedFileInfo" );
					pPublishedFileInfoKey->SetUint64(  "PublishedFileID", pResult->m_nPublishedFileId );
					pPublishedFileInfoKey->SetUint64(  "FileHandle", pResult->m_hFile );
					pPublishedFileInfoKey->SetUint64(  "PreviewFileHandle", pResult->m_hPreviewFile );

					kvHistoryQueue->AddSubKey( pPublishedFileInfoKey );
				}

				// Send every 10 maps
				if( nCoopCount == 10 )
				{
					nCoopCount = 0;
					// Send a small chunk
					g_pMatchFramework->GetMatchSession()->Command( kvHistoryQueue );
					kvHistoryQueue->deleteThis();

					kvHistoryQueue = new KeyValues( "CommunityCoopPartnerHistoryInfo" );
					kvHistoryQueue->SetString( "run", "host" );
				}
			}
		}

		if( cm_community_debug_spew.GetBool() ) DevMsg("History send complete\n");
		// Send our last remaining history if we have any
		if( nCoopCount )
		{
			g_pMatchFramework->GetMatchSession()->Command( kvHistoryQueue );
		}
		// Clean up
		kvHistoryQueue->deleteThis();

		kvHistoryQueue = new KeyValues( "CommunityCoopPartnerHistoryInfoComplete" );
		kvHistoryQueue->SetString( "run", "host" );
		g_pMatchFramework->GetMatchSession()->Command( KeyValues::AutoDeleteInline( kvHistoryQueue ) );

		m_eCCMState = CCM_NONE;
	} // history ready
}


void C_CommunityCoopManager::OnEvent( KeyValues *pEvent )
{
	// We only want to run if we're playing through the coop queue or coop quick play
	bool bIsCommunityCoop = ( BASEMODPANEL_SINGLETON.IsCommunityCoop() );

	char const *szEvent = pEvent->GetName();

	IMatchSession *pIMatchSession = g_pMatchFramework->GetMatchSession();
	if ( !pIMatchSession )
		return;

	if ( FStrEq( szEvent, "Command::CommunityCoopStart" ) )
	{
		BASEMODPANEL_SINGLETON.SetCommunityMapQueueMode( FStrEq( pEvent->GetString( "mode" ), "coop" ) ? QUEUEMODE_USER_COOP_QUEUE : QUEUEMODE_COOP_QUICK_PLAY );
	}
	else if ( FStrEq( szEvent, "Command::CommunityCoopPartnerHistoryInfo" ) ) // host only
	{
		Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] Receives Partner's History - In Progress\n" );
		FOR_EACH_TRUE_SUBKEY( pEvent, pSubKey )
		{
			if ( FStrEq( pSubKey->GetName(), "PublishedFileInfo" ) )
			{
				m_partnerHistoryQueue.AddToTail();
				CommunityCoopFileInfo_t& info = m_partnerHistoryQueue.Tail();

				info.m_nPublishedFileId	= pSubKey->GetUint64( "PublishedFileID" );
				info.m_hFile			= pSubKey->GetUint64( "FileHandle" );
				info.m_hPreviewFile		= pSubKey->GetUint64( "PreviewFileHandle" );
			}
		}

		if( cm_community_debug_spew.GetBool() ) ConColorMsg( rgbaCommunityDebug, "Client history info recieved.  History count at %d\n", m_partnerHistoryQueue.Count() );
	}
	else if ( FStrEq( szEvent, "Command::CommunityCoopPartnerHistoryInfoComplete" ) ) // host only
	{
		Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] Receives Partner's History - Completed\n" );
		if( cm_community_debug_spew.GetBool() ) ConColorMsg( rgbaCommunityDebug, "Client history COMPLETE!\n" );
		BroadcastCommunityCoopStart();
	
		switch( BASEMODPANEL_SINGLETON.GetCommunityMapQueueMode() )
		{
		case QUEUEMODE_USER_COOP_QUEUE:
			{
				BroadcastStartDownloadingMap( BASEMODPANEL_SINGLETON.GetCommunityMapByFileID( BASEMODPANEL_SINGLETON.GetCurrentCommunityMapID() ) );
			}
			break;
		case QUEUEMODE_COOP_QUICK_PLAY:
			{
				m_bHasPartnerHistory = true;
				m_eCCMState = CCM_WAITING_FOR_FILE_INFO;
				m_flInfoUpdateTime = gpGlobals->curtime;

				if( cm_community_debug_spew.GetBool() ) ConColorMsg( rgbaCommunityDebug, "PartnerHistory acquired! Querying for quickplay maps.\n" );
#if !defined (_GAMECONSOLE)
				BASEMODPANEL_SINGLETON.QueryForQuickPlayMaps();
#endif

				// Open a waitscreen while we wait for the puzzles to get enumerated
				BaseModUI::CUIGameData::Get()->OpenWaitScreen( "#PORTAL2_EditorMenu_WaitForQuickPlayResults", 1.f, NULL );
			}
			break;
		}
	}
	else if ( FStrEq( szEvent, "Command::CommunityCoopStartDownloadingMap" ) )
	{
		m_downloadingMap.m_nPublishedFileId	= pEvent->GetUint64( "PublishedFileID" );
		m_downloadingMap.m_hFile			= pEvent->GetUint64( "FileHandle" );
		m_downloadingMap.m_hPreviewFile		= pEvent->GetUint64( "PreviewFileHandle" );

		const char* pszFrom = pEvent->GetString( "from" );
		m_nTransitionFrom = FROM_MAIN_MENU;
		m_eCCMState = CCM_WAITING_FOR_DOWNLOAD;
		bool bShouldShowDownloadDialog = true;
		if ( FStrEq( pszFrom, "SkipMapDialog" ) )
		{
			m_nTransitionFrom = FROM_SKIP_MAP;
		}
		else if ( FStrEq( pszFrom, "RateMapDialog" ) )
		{
			bShouldShowDownloadDialog = false;
			m_nTransitionFrom = FROM_RATE_MAP;
			m_eCCMState = CCM_WAITING_FOR_RATE_MAP;
		}

		if ( bShouldShowDownloadDialog )
		{
			OpenWaitForDownloadMapDialog();
		}

		CCommunityMapCoopRequest *pRequest = new CCommunityMapCoopRequest( m_downloadingMap.m_nPublishedFileId, m_downloadingMap.m_hFile, m_downloadingMap.m_hPreviewFile );
		if( cm_community_debug_spew.GetBool() ) ConColorMsg( rgbaCommunityDebug, "Begin downloading map %llu\n", pRequest->GetTargetID() );
		WorkshopManager().AddFileInfoQuery( pRequest, true );
	}
	else if ( bIsCommunityCoop && FStrEq( szEvent, "OnRequestMapRating" ) )
	{
		// host receives this event from coop elevators
		// now we broadcast to both players to bring up the rate map ui
		const PublishedFileInfo_t *pNextMapInfo = BASEMODPANEL_SINGLETON.GetNextCommunityMapInQueueBasedOnQueueMode();
		KeyValues *kvActivateRateMap = new KeyValues( "ActivateRateMapUI" );
		kvActivateRateMap->SetString( "run", "all" );
		kvActivateRateMap->SetBool( "has_next_map", pNextMapInfo != NULL );
		g_pMatchFramework->GetMatchSession()->Command( KeyValues::AutoDeleteInline( kvActivateRateMap ) );

		BroadcastStartDownloadingMap( pNextMapInfo, "RateMapDialog" );

		m_eCCMState = CCM_WAITING_FOR_RATE_MAP;
	}
	else if ( FStrEq( szEvent, "Command::ActivateRateMapUI" ) )
	{
		m_bHasNextMap = pEvent->GetBool( "has_next_map" );

		BASEMODPANEL_SINGLETON.CloseAllWindows();
		engine->ExecuteClientCmd( "gameui_activate" );
		GameUI().PreventEngineHideGameUI();

		// CBaseModFrame *pFrame = CBaseModPanel::GetSingleton().OpenWindow( WT_RATEMAP, NULL );
		KeyValues *kvParams = new KeyValues( "Settings" );
		kvParams->SetBool( "options/allowskiptonextlevel", true );
		BASEMODPANEL_SINGLETON.OpenWindow( BaseModUI::WT_RATEMAP, NULL, true, kvParams );

		m_eCCMState = CCM_WAITING_FOR_RATE_MAP;
	}
	else if ( FStrEq( szEvent, "Command::CancelSkipMap" ) )
	{
		m_eCCMState = CCM_NONE;
	}
}


void C_CommunityCoopManager::Reset()
{
	m_nTransitionFrom = FROM_MAIN_MENU;
	m_eCCMState = CCM_NONE;
	m_bHasNextMap = false;
	m_bHasPartnerHistory = false;
	m_flInfoUpdateTime = 0.f;
	m_flLastProgressUpdateTime = 0.f;
}


void C_CommunityCoopManager::BroadcastStartDownloadingMap( const PublishedFileInfo_t *pFileInfo, const char* pszFrom /*= NULL*/ )
{
	// broadcast startdownload here
	if ( !pFileInfo )
	{
		Log_Msg( LOG_WORKSHOP, "[CCommunityCoop] BroadcastStartDownloadingMap - Failed: no file info\n" );
		Assert( pFileInfo );
		// shutdown the session?
		return;
	}

	KeyValues *kvStartDownloadingMap = new KeyValues( "CommunityCoopStartDownloadingMap" );
	kvStartDownloadingMap->SetString( "run", "all" );
	kvStartDownloadingMap->SetUint64( "PublishedFileID", pFileInfo->m_nPublishedFileId );
	kvStartDownloadingMap->SetUint64( "FileHandle", pFileInfo->m_hFile );
	kvStartDownloadingMap->SetUint64( "PreviewFileHandle", pFileInfo->m_hPreviewFile );

	if ( pszFrom )
	{
		kvStartDownloadingMap->SetString( "from", pszFrom );
	}

	g_pMatchFramework->GetMatchSession()->Command( KeyValues::AutoDeleteInline( kvStartDownloadingMap ) );
}


void C_CommunityCoopManager::BroadcastCommunityCoopStart()
{
	KeyValues* kvCommunityCoopStart = new KeyValues( "CommunityCoopStart" );
	KeyValues::AutoDelete autodelete_pKV( kvCommunityCoopStart );

	kvCommunityCoopStart->SetString( "run", "all" );

	switch( BASEMODPANEL_SINGLETON.GetCommunityMapQueueMode() )
	{
	case QUEUEMODE_USER_COOP_QUEUE:
		{
			kvCommunityCoopStart->SetString( "mode", "coop" );
			g_pMatchFramework->GetMatchSession()->Command( kvCommunityCoopStart );
			break;
		}
	case QUEUEMODE_COOP_QUICK_PLAY:
		{
			kvCommunityCoopStart->SetString( "mode", "quickplay" );
			g_pMatchFramework->GetMatchSession()->Command( kvCommunityCoopStart );
			break;
		}
	default:
		Assert(0);
	}
}


CUtlString C_CommunityCoopManager::GetCommunityMapName( PublishedFileId_t nCommunityMapID )
{
	Assert( nCommunityMapID != 0 );

	const PublishedFileInfo_t* pFileInfo = WorkshopManager().GetPublishedFileInfoByID( nCommunityMapID );
	if ( !pFileInfo )
	{
		Assert( pFileInfo );
		return "";
	}

	char pchFileName[128];
	V_StripExtension( V_GetFileName( pFileInfo->m_pchFileName ), pchFileName, ARRAYSIZE( pchFileName ) );
	CUtlString strPath( CFmtStr( "workshop/%llu/%s", pFileInfo->m_hFile, pchFileName ) );

	return strPath;
}


void C_CommunityCoopManager::OnError()
{
	if ( IMatchSession *pMatchSession = g_pMatchFramework->GetMatchSession() )
	{
		// Closing an active session results in disconnecting from the game.
		g_pMatchFramework->CloseSession();
	}
	else
	{
		// On PC people can be playing via console bypassing matchmaking
		// and required session settings, so to leave game duplicate
		// session closure with an extra "disconnect" command.
		engine->ExecuteClientCmd( "disconnect" );
	}

	BASEMODPANEL_SINGLETON.CloseAllWindows();
	BASEMODPANEL_SINGLETON.OpenFrontScreen();
	Reset();
}


void C_CommunityCoopManager::AbortDownload()
{
	m_eCCMState = CCM_NONE;

	BASEMODPANEL_SINGLETON.CloseAllWindows();
	GameUI().AllowEngineHideGameUI();
	GameUI().HideGameUI();

	KeyValues *kvSkipCancelCommand = new KeyValues( "CancelSkipMap" );
	kvSkipCancelCommand->SetString( "run", "all" );

	g_pMatchFramework->GetMatchSession()->Command( KeyValues::AutoDeleteInline( kvSkipCancelCommand ) );
}

#endif // PORTAL2_PUZZLEMAKER
