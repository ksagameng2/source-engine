//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//


#include "cbase.h"
#include "playtest_cloud_mgr.h"
#include "ugc_utils.h"
//#include "tier1/KeyValues.h"

#if !defined( _X360 ) && !defined( _PS3 )
#include "gc_clientsystem.h"
#include "econ_gcmessages.h"
#endif

#include "interfaces/interfaces.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if defined( PORTAL2_PUZZLEMAKER )

//-----------------------------------------------------------------------------
// Singletons
//-----------------------------------------------------------------------------
static CPlaytestCloudMgr	s_PlaytestCloudMgr;
CPlaytestCloudMgr *g_pPlaytestCloudMgr = &s_PlaytestCloudMgr;


bool CPlaytestCloudMgr::Init()
{
	return true;
}


void CPlaytestCloudMgr::PostInit()
{
	// Subscribe to event notifications
	g_pMatchFramework->GetEventsSubscription()->Subscribe( this );
}


void CPlaytestCloudMgr::Shutdown()
{
	// Unsubscribe from event notifications
	g_pMatchFramework->GetEventsSubscription()->Unsubscribe( this );
}


void CPlaytestCloudMgr::OnEvent( KeyValues *pEvent )
{
	char const *pEventName = pEvent->GetName();

#if !defined( NO_STEAM )
	if ( !V_stricmp( "OnDeletionListReceived", pEventName ) )
	{
		// get the ugchandles 
		for ( KeyValues *pKVHandles = pEvent->GetFirstSubKey(); pKVHandles; pKVHandles = pKVHandles->GetNextKey() )
		{
			m_vDemoDeletions.Insert( pKVHandles->GetUint64( "ugcHandle" ) );
		}
	}
#endif
}


void CPlaytestCloudMgr::Update( float frametime )
{
	// Disable for the moment
	return;

#if !defined( NO_STEAM )
	if ( m_bCheckDemos )
	{

		if ( steamapicontext && steamapicontext->SteamUser() && steamapicontext->SteamUser()->BLoggedOn() && steamapicontext->SteamMatchmaking() )
		{
			CSteamID authorID;
			if ( steamapicontext && steamapicontext->SteamUser() )
			{
				authorID = steamapicontext->SteamUser()->GetSteamID();
			}
			// ask the GC for demoHandles for our steamID that have been marked for deletion
			GCSDK::CProtoBufMsg<CMsgPlaytestRetrieveDemoHandles> msgDemo( k_EMsgGCPlaytestRetrieveMarkedForDeleteDemos );
			msgDemo.Body().set_author_id( authorID.GetAccountID() );
			GCClientSystem()->BSendMessage( msgDemo );
			m_bCheckDemos = false;

			Log_Msg( LOG_WORKSHOP, "[CPlaytestCloudMgr] Update:: Sending GC PlaytestRetrieveDemoHandles Message for AuthorID: %llu\n",
				authorID.ConvertToUint64() );
		}
	}

	// if we have deletions to process and are ready to start on the next one
	if ( m_nActiveDeletion == 0 && m_vDemoDeletions.Count() )
	{
		Log_Msg( LOG_WORKSHOP, "[CPlaytestCloudMgr] Update:: Beginning UGCDownload on Handle: %llu\n",
			m_nActiveDeletion );
		m_nActiveDeletion = m_vDemoDeletions.RemoveAtTail();

		if ( steamapicontext && steamapicontext->SteamRemoteStorage() )
		{
			SteamAPICall_t hSteamAPICall = steamapicontext->SteamRemoteStorage()->UGCDownload( m_nActiveDeletion );
			m_callbackUGCDownload.Set( hSteamAPICall, this, &CPlaytestCloudMgr::Steam_OnUGCDownload );
		}
	}
#endif // NO_STEAM
}


#if !defined( NO_STEAM )
void CPlaytestCloudMgr::Steam_OnUGCDownload( RemoteStorageDownloadUGCResult_t *pResult, bool bError )
{
	// Make sure we got back the file we were expecting
	Assert( pResult->m_hFile == m_nActiveDeletion );

	// one way or another, done with this request
	m_nActiveDeletion = 0;

	// Completed.  Did we succeed?
	if ( bError || pResult->m_eResult != k_EResultOK )
	{
		Warning( "Download of file from cloud failed!\n" );
		Log_Msg( LOG_WORKSHOP, "[CPlaytestCloudMgr] Steam_OnUGCDownload:: Failed to download Handle: %llu\n",
			pResult->m_hFile );
		return;
	}

	char *pResultName = pResult->m_pchFileName;

	if ( !steamapicontext || !steamapicontext->SteamRemoteStorage() )
	{
		return;
	}

#if !defined( NO_STEAM )
	ISteamRemoteStorage *pRemoteStorage = steamapicontext->SteamRemoteStorage();

	// store the name
	if ( pRemoteStorage->FileExists( pResultName ) )
	{
		if ( !pRemoteStorage->FileDelete( pResultName ) )
		{
			DevMsg( "Unable to delete file %s from cloud.\n", pResultName );
			Log_Msg( LOG_WORKSHOP, "[CPlaytestCloudMgr] Steam_OnUGCDownload:: Unable to delete Remote Storage File %s\n", pResultName );
		}
		else
		{
			Log_Msg( LOG_WORKSHOP, "[CPlaytestCloudMgr] Steam_OnUGCDownload:: Deletion of Remote Storage File %s successful.\n"
				"Sending GC PlaytestRemoveDemo message for Handle: %llu\n",
				pResultName, pResult->m_hFile );
			// remove from the GC
			GCSDK::CProtoBufMsg<CMsgPlaytestRemoveDemo> msgDemo( k_EMsgGCPlaytestRemoveDemo );
			msgDemo.Body().set_ugc_handle( pResult->m_hFile );
			GCClientSystem()->BSendMessage( msgDemo );
		}
	}
	else
	{
		Log_Msg( LOG_WORKSHOP, "[CPlaytestCloudMgr] Steam_OnUGCDownload:: Remote Storage File %s does not exist!\n", pResultName );
	}
#endif // !NO_STEAM
}


CPlaytestCloudMgr::CPlaytestCloudMgr()
{
	m_nActiveDeletion = 0;
	m_bCheckDemos = true;
}


CPlaytestCloudMgr::~CPlaytestCloudMgr()
{
	m_vDemoDeletions.Purge();
}


//-----------------------------------------------------------------------------
// Purpose: Receive messages to do with retrieving demo files to delete from cloud
//-----------------------------------------------------------------------------
class CGCPlaytestRetrieveMarkedForDeleteDemosResponse : public GCSDK::CGCClientJob
{
public:
	CGCPlaytestRetrieveMarkedForDeleteDemosResponse( GCSDK::CGCClient *pClient ) : GCSDK::CGCClientJob( pClient ) {}

	virtual bool BYieldingRunGCJob( GCSDK::IMsgNetPacket *pNetPacket )
	{		
		GCSDK::CProtoBufMsg<CMsgPlaytestRetrieveDemoHandlesResponse> msg( pNetPacket );

#if !defined( NO_STEAM )

		if ( !steamapicontext || !steamapicontext->SteamRemoteStorage() )
		{
			return false;
		}

		ISteamRemoteStorage *pRemoteStorage = steamapicontext->SteamRemoteStorage();
		if ( pRemoteStorage )
		{
			KeyValues *pKV = new KeyValues( "OnDeletionListReceived" );
			// loop thru retrieved handles
			int nHandleCount = msg.Body().ugc_handle_size();
			for ( int i = 0; i < nHandleCount; ++i )
			{
				KeyValues *pHandleKV = pKV->CreateNewKey();
				pHandleKV->SetUint64( "ugcHandle", msg.Body().ugc_handle( i ) );
			}

			Log_Msg( LOG_WORKSHOP, "[CPlaytestCloudMgr] RetrieveMarkedForDeleteDemosResponse:: Demos to delete: %d\nSending OnDeletionListReceived event.\n",
				nHandleCount );

			/*DevMsg( "RetrieveMarkedForDeleteDemosResponse:\n" );
			KeyValuesDumpAsDevMsg( pKV );*/

			g_pMatchFramework->GetEventsSubscription()->BroadcastEvent( pKV );

		}

#endif
		return true;
	}
};

GC_REG_JOB( GCSDK::CGCClient, CGCPlaytestRetrieveMarkedForDeleteDemosResponse, "CGCPlaytestRetrieveMarkedForDeleteDemosResponse", k_EMsgGCPlaytestRetrieveMarkedForDeleteDemosResponse, GCSDK::k_EServerTypeGCClient );

#endif // !NO_STEAM

#endif // PORTAL2_PUZZLEMAKER
