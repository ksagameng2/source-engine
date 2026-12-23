//========= Copyright (c) Valve Corporation, All rights reserved. ============//
//
// Purpose: Manages community coop queue for local client player
//
//============================================================================//
#ifndef C_COMMUNITY_COOP_H
#define C_COMMUNITY_COOP_H

#ifdef PORTAL2_PUZZLEMAKER

#include "igamesystem.h"
#include "matchmaking/imatchframework.h"
#include "steam/isteamremotestorage.h"

struct CommunityCoopFileInfo_t
{
	PublishedFileId_t m_nPublishedFileId;
	UGCHandle_t m_hFile;
	UGCHandle_t m_hPreviewFile;
};
typedef CUtlVector< CommunityCoopFileInfo_t > CommunityCoopFileInfoVector_t;

enum CCMState_t
{
	CCM_NONE = 0,
	CCM_WAITING_FOR_DOWNLOAD,
	CCM_WAITING_FOR_RATE_MAP,
	CCM_TRANSITIONING,
	CCM_WAITING_FOR_QUICKPLAY_ENUMERATION,
	CCM_WAITING_FOR_FILE_INFO,
	CCM_SENDING_CLIENT_HISTORY
};

class C_CommunityCoopManager : public CAutoGameSystemPerFrame, public IMatchEventsSink
{
public:
	// IMatchEventSink implementation
	virtual void OnEvent( KeyValues *pEvent );

public:
	C_CommunityCoopManager();

	virtual void PostInit();
	virtual void Shutdown();
	virtual void LevelInitPostEntity();
	virtual void LevelShutdownPostEntity();
	virtual void Update( float frametime );

	// host only
	bool IsInPartnerHistoryQueue( PublishedFileId_t fileID );
	void ClearPartnerHistory();
	bool HasPartnerHistory() const { return m_bHasPartnerHistory; }

	void OnClientReady();
	void OnError();
	void AbortDownload();

	void OnQuickplayReady( const PublishedFileInfo_t *pFileInfo );
	void BroadcastStartDownloadingMap( const PublishedFileInfo_t *pFileInfo, const char* pszFrom = NULL );
	bool HasNextMap() const { return m_bHasNextMap; }

	CUtlString GetCommunityMapName( PublishedFileId_t nCommunityMapID );
	CCMState_t GetCurrentState() const { return m_eCCMState; }

	void Dev_SpewParterHistory()
	{
		DevMsg("THEIR HISTORY-----------\n" );
		for( int i=0; i<m_partnerHistoryQueue.Count(); ++i )
		{
			DevMsg("%llu\n", m_partnerHistoryQueue[i].m_nPublishedFileId );
		}
		DevMsg("-------END THEIR HISTORY\n" );
	}



private:
	void Reset();
	void BroadcastCommunityCoopStart();

	CommunityCoopFileInfo_t m_downloadingMap;
	bool m_bHasNextMap;
	bool m_bHasPartnerHistory;
	float m_flInfoUpdateTime;
	float m_flLastProgressUpdateTime;

	CCMState_t m_eCCMState;

	void OnWaitingForRateMap();
	void OnWaitingForDownload();
	void OnLevelTransition();

	enum TransitionFrom_t
	{
		FROM_MAIN_MENU = 0,
		FROM_RATE_MAP,
		FROM_SKIP_MAP
	};
	TransitionFrom_t m_nTransitionFrom;

	// host only
	CommunityCoopFileInfoVector_t m_partnerHistoryQueue;
};

extern C_CommunityCoopManager g_CommunityCoopManager;

#endif // PORTAL2_PUZZLEMAKER

#endif // C_COMMUNITY_COOP_H
