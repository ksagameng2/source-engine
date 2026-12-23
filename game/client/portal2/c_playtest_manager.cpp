//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
//===============================================================================

#include "cbase.h"

#if defined( PORTAL2_PUZZLEMAKER )

#include "gameui/portal2/vcommunitymapdialog.h"
#include "gameui/portal2/vgenericconfirmation.h"
#include "FileSystem.h"
#include "gameui/portal2/basemodui.h"
#include "gc_clientsystem.h"
#include "econ_gcmessages.h"
#include "rtime.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


ConVar sv_record_playtest( "sv_record_playtest", "0", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY, "Indicates that we want to record a playtest demo." );
ConVar sv_playtest_basename( "sv_playtest_basename", "", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY );
ConVar sv_playtest_increment( "sv_playtest_increment", "0", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY );

static const float MIN_HUD_TIME = 3.0f;
static const float MAX_WAIT_TIME = 10.0f;


class C_PlaytestManager : public C_BaseEntity
{
	DECLARE_CLASS( C_PlaytestManager, C_BaseEntity );
	DECLARE_CLIENTCLASS();
public:
	C_PlaytestManager( void );
	virtual void Spawn( void );
	virtual void OnPreDataChanged( DataUpdateType_t updateType );
	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual void ClientThink( void );

private:

	void StartRecording();
	void StopRecording();
	void StopRecordingAbrupt();

	bool IsDemoActive();
	bool ShouldRecordDemo();

	void StartCloudProcess( void );
	void StartDemoUpload( void );
	void SetupUpload( const char *pDemoFileName );

	void RemoveLocalDemoFile( const char *pDemoFileName );
	void ExitToMenu( void );

#if !defined( NO_STEAM )
	bool UpdateFileRequest( const char *lpszFilename );

	CSteamID							m_AuthorSteamID;
#endif

	bool								m_bUploadDemo;
	bool								m_bPrevUploadState;
	bool								m_bAbruptStop;
	float								m_flMinHUDTime;
	float								m_flMaxWaitForUploadTime;


	// data for clouding demos
	CUtlQueue< CUtlString >				m_vDemoUploadRequests;

	UGCHandle_t							m_mapHandle;

};


IMPLEMENT_CLIENTCLASS_DT( C_PlaytestManager, DT_PlaytestManager, CPlaytestManager )
	RecvPropBool( RECVINFO( m_bUploadDemo ) ),
	RecvPropBool( RECVINFO( m_bAbruptStop ) ),
END_RECV_TABLE()


static void LeaveGameOkCallback()
{
	// close the waiting ui
	BASEMODPANEL_SINGLETON.CloseAllWindows();

	// open the menu
	KeyValues *pRateMapData = new KeyValues( "OnRequestMapRating" );
	pRateMapData->SetBool( "PlaytestMode", true );
	//KeyValuesDumpAsDevMsg( pRateMapData );
	g_pMatchFramework->GetEventsSubscription()->BroadcastEvent( pRateMapData );
}


C_PlaytestManager::C_PlaytestManager( void ) : m_bUploadDemo( false ), m_bAbruptStop( false ),
                   m_bPrevUploadState( false ), m_flMinHUDTime( -1.0f ), m_flMaxWaitForUploadTime( -1.0f )//, m_ulAuthorSteamID( 0 )
{
}


void C_PlaytestManager::Spawn( void )
{
	BaseClass::Spawn();
}


void C_PlaytestManager::OnPreDataChanged( DataUpdateType_t updateType )
{
	m_bPrevUploadState = m_bUploadDemo;
}


void C_PlaytestManager::OnDataChanged( DataUpdateType_t updateType )
{

	if ( m_bUploadDemo && !m_bPrevUploadState )
	{
		StartCloudProcess();
	}

}

#if !defined( NO_STEAM )

//-----------------------------------------------------------------------------
// Purpose: Keep track of our demo upload and do work when it finishes
//	Return: Whether or not the file request is complete
//-----------------------------------------------------------------------------
bool C_PlaytestManager::UpdateFileRequest( const char *lpszFilename )
{
	// Get the status of our upload
	UGCFileRequestStatus_t status = BASEMODPANEL_SINGLETON.GetUGCFileRequestStatusByFilename( lpszFilename );
	if ( status == UGCFILEREQUEST_FINISHED )
	{
		/*char szHandle[32];
		V_snprintf( szHandle, sizeof(szHandle), "%llu", pFileRequest->fileRequest.GetCloudHandle() );
		Assert( V_strlen( szHandle ) <= 16  );
		DevMsg( "DemoUGCHandle: %llu\n", pFileRequest->fileRequest.GetCloudHandle() );*/

		Log_Msg( LOG_WORKSHOP, "[C_PlaytestManager] UpdateFileRequest:: File %s has a status of Finished.\n", lpszFilename );
		
		UGCHandle_t hDemoHandle = BASEMODPANEL_SINGLETON.GetUGCFileHandleByFilename( lpszFilename );

		// tell the GC about the demo file
		GCSDK::CProtoBufMsg<CMsgPlaytestReportDemo>	msgDemo( k_EMsgGCPlaytestReportDemo );
		msgDemo.Body().set_author_id( m_AuthorSteamID.GetAccountID() );
		msgDemo.Body().set_ugc_handle( hDemoHandle );
		msgDemo.Body().set_map_id( BASEMODPANEL_SINGLETON.GetCurrentCommunityMapID() );
		msgDemo.Body().set_map_file_id( m_mapHandle );
		
		CSteamID steamID;
		if ( steamapicontext && steamapicontext->SteamUser() )
		{
			steamID = steamapicontext->SteamUser()->GetSteamID();
		}
		
		msgDemo.Body().set_player_id( steamID.GetAccountID() );
		GCClientSystem()->BSendMessage( msgDemo );

		Log_Msg( LOG_WORKSHOP, "[C_PlaytestManager] UpdateFileRequest:: GC PlaytestReportDemo Message sent:\n"
					"AuthorID: %u  PlayerID: %u UGCHandle: %llu  MapID: %llu  MapFileID: %llu\n",
					m_AuthorSteamID.GetAccountID(), steamID.GetAccountID(), hDemoHandle,
					BASEMODPANEL_SINGLETON.GetCurrentCommunityMapID(), m_mapHandle );

		// Tell the file request manager that we don't need to keep data about this anymore
		BASEMODPANEL_SINGLETON.DeleteUGCFileRequest( hDemoHandle );

		// remove the local file on disk
		RemoveLocalDemoFile( lpszFilename );
		
		return true;
	}
	else if ( status == UGCFILEREQUEST_ERROR )
	{
		Warning("An error occurred while attempting to upload a file to the UGC server!\n");
		Log_Error( LOG_WORKSHOP, "[C_PlaytestManager] UpdateFileRequest:: File %s has a status of ERROR.\n", lpszFilename );
		
		return true;
	}

	// Still more work to do here
	return false;
}

#endif


void C_PlaytestManager::ClientThink( void )
{
	if ( m_vDemoUploadRequests.Count() )
	{
		bool bDone = UpdateFileRequest( m_vDemoUploadRequests.Tail() );
		if ( bDone )
		{
			m_vDemoUploadRequests.RemoveAtTail();
			
			// if there are any more upload requests
			if ( m_vDemoUploadRequests.Count() )
			{
				// reset max wait time as we're seeing progress
				m_flMaxWaitForUploadTime = gpGlobals->curtime + MAX_WAIT_TIME;
			}
			else
			{
				// just clear the timeout
				m_flMaxWaitForUploadTime = -1.0f;
			}
			
		}

		// if we've exceeded the max time we want to wait for uploads
		// (i.e. something has probably gone wrong on the cloud side of things)
		if ( m_flMaxWaitForUploadTime > 0 && gpGlobals->curtime >= m_flMaxWaitForUploadTime )
		{
			// replace the spinner with a warning message
			GameUI().PreventEngineHideGameUI();
			BASEMODPANEL_SINGLETON.CloseAllWindows();
			BaseModUI::GenericConfirmation* confirmation = 
				static_cast< BaseModUI::GenericConfirmation* >( BASEMODPANEL_SINGLETON.OpenWindow( BaseModUI::WT_GENERICCONFIRMATION, NULL, true ) );

			BaseModUI::GenericConfirmation::Data_t data;

			data.pWindowTitle = "#PORTAL2_CommunityPuzzle_EndPlaytest";
			data.pMessageText = "#PORTAL2_CommunityPuzzle_ErrorUploadingPlaytestMsg";
			
			data.bOkButtonEnabled = true;
			data.pOkButtonText = "#PORTAL2_ButtonAction_Exit";
			data.pfnOkCallback = &LeaveGameOkCallback;

			confirmation->SetUsageData(data);
		}
	}
	else if ( m_flMinHUDTime > 0 && ( gpGlobals->curtime >= m_flMinHUDTime ) )
	{
		sv_playtest_basename.SetValue( "" );
		sv_playtest_increment.SetValue( 0 );
		m_flMinHUDTime = -1.0f;
		ExitToMenu();
		return;
	}

	SetNextClientThink( gpGlobals->curtime + 0.01 );
}


void C_PlaytestManager::StartCloudProcess()
{
	// capture the current map's author
	Log_Msg( LOG_WORKSHOP, "[C_PlaytestManager] StartCloudProcess has begun.\n" );
#if !defined( NO_STEAM )
	PublishedFileId_t nMapID = BASEMODPANEL_SINGLETON.GetCurrentCommunityMapID();
	// get the map info
	const PublishedFileInfo_t *pMapInfo = BASEMODPANEL_SINGLETON.GetCommunityMapByFileID( nMapID );
	if ( pMapInfo )
	{
		// Get the author's steamID
		m_AuthorSteamID.SetFromUint64( pMapInfo->m_ulSteamIDOwner );
		
		// Get the map's handle
		m_mapHandle = pMapInfo->m_hFile;

		Log_Msg( LOG_WORKSHOP, "[C_PlaytestManager] StartCloudProcess:: MapID: %llu  Author's ID: %u  Map Handle: %llu\n",
			nMapID, m_AuthorSteamID.GetAccountID(), m_mapHandle );

		StartDemoUpload();
	}
#endif
}


void C_PlaytestManager::SetupUpload( const char *pDemoFileName )
{
	// If the file is there, start to upload it
	if ( g_pFullFileSystem->FileExists( pDemoFileName ) )
	{
		Log_Msg( LOG_WORKSHOP, "[C_PlaytestManager] SetupUpload:: FileName: %s\n", pDemoFileName );

		// Request the upload
		if ( BASEMODPANEL_SINGLETON.CreateFileUploadRequest( pDemoFileName, "playtests", pDemoFileName ) )
		{
			char szFilename[MAX_PATH];
			V_SafeComposeFilename( "playtests", pDemoFileName, szFilename, ARRAYSIZE( szFilename ) );

			// Save this so we can monitor its progress
			m_vDemoUploadRequests.Insert( szFilename );
		}
		else
		{
			// FIXME: JDW - LOG THIS - Somehow our request was rejected!
			Assert( 0 );
		}
	}
	else
	{
		Log_Msg( LOG_WORKSHOP, "[C_PlaytestManager] SetupUpload:: FileName: %s does not exist.\n", pDemoFileName );
	}
}


void C_PlaytestManager::StartDemoUpload( void )
{
	int32 totalBytes, availableBytes;
#if !defined ( NO_STEAM )
	if ( steamapicontext->SteamRemoteStorage()->GetQuota( &totalBytes, &availableBytes ) == false )
	{
		DevMsg( "Steam Cloud does not appear to be available!\n" );
		return;
	}
	else
	{
		Log_Msg( LOG_WORKSHOP, "[C_PlaytestManager] StartDemoUpload:: GetQuota: %d Total Bytes, %d Available Bytes.\n",
			totalBytes, availableBytes );
		//DevMsg( "GetQuota:\n%d Total Bytes\n%d Available Bytes\n", totalBytes, availableBytes );
	}
#endif


	// iterate thru the amount of demos we have to upload
	int nNumDemos = sv_playtest_increment.GetInt();
	Log_Msg( LOG_WORKSHOP, "[C_PlaytestManager] StartDemoUpload:: %d demos to upload.\n", nNumDemos );
	for ( int i = 1; i <= nNumDemos; ++i )
	{
		// get the current file name
		char szPlaytestName[ MAX_PATH ];
		V_snprintf( szPlaytestName, sizeof( szPlaytestName ), "%s_%d.dem", sv_playtest_basename.GetString(), i );
		SetupUpload( szPlaytestName );
	}

	// mark that we're busy uploading
	if ( m_vDemoUploadRequests.Count() > 0 )
	{
		SetNextClientThink( gpGlobals->curtime + 0.01 );
	}

	// open the waiting ui
	GameUI().ActivateGameUI();
	BaseModUI::CBaseModFrame *pInGameMenu = BASEMODPANEL_SINGLETON.OpenWindow( BaseModUI::WT_INGAMEMAINMENU, NULL, true );
	BASEMODPANEL_SINGLETON.OpenWindow( BaseModUI::WT_PLAYTESTUPLOADWAIT, pInGameMenu, true );
	m_flMinHUDTime = gpGlobals->curtime + MIN_HUD_TIME;
	m_flMaxWaitForUploadTime = gpGlobals->curtime + MAX_WAIT_TIME;
}


void C_PlaytestManager::RemoveLocalDemoFile( const char *pDemoFileName )
{
	// find the .dem file on disk and nuke it
	g_pFullFileSystem->RemoveFile( pDemoFileName );
	Log_Msg( LOG_WORKSHOP, "[C_PlaytestManager] RemoveLocalDemoFile:: Local File %s has been removed.\n", pDemoFileName );
}


void C_PlaytestManager::ExitToMenu( void )
{
	// close the waiting ui
	BASEMODPANEL_SINGLETON.CloseAllWindows();

	// open the menu
	KeyValues *pRateMapData = new KeyValues( "OnRequestMapRating" );
	pRateMapData->SetBool( "PlaytestMode", true );
	//KeyValuesDumpAsDevMsg( pRateMapData );
	g_pMatchFramework->GetEventsSubscription()->BroadcastEvent( pRateMapData );
}

class CCommunityMapGameSystem : public CAutoGameSystem
{
public:

	CCommunityMapGameSystem( void ) : CAutoGameSystem( "CCommunityMapGameSystem" ) { }

	virtual void LevelInitPostEntity( void )
	{
		// Send a message to the GC that we've begun a map		
		PublishedFileId_t nMapID = BASEMODPANEL_SINGLETON.GetCurrentCommunityMapID();
		if ( nMapID != 0 )
		{
			CRTime::UpdateRealTime();
			RTime32 currentTime = CRTime::RTime32TimeCur();
			Log_Msg( LOG_WORKSHOP, "[AddQueueHistoryEntry] Added entry for (%llu)\n", nMapID );

			BASEMODPANEL_SINGLETON.MarkCommunityMapPlayedTime( nMapID, currentTime );
		}
	}
};

CCommunityMapGameSystem g_CommunityMapGameSystem;

#endif // PORTAL2_PUZZLEMAKER
