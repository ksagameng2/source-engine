//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//
#ifndef __PLAYTEST_CLOUD_MGR_H__
#define __PLAYTEST_CLOUD_MGR_H__

#if defined( PORTAL2_PUZZLEMAKER )

#include "igamesystem.h"
#include "matchmaking/imatchframework.h"
#include "tier1/utlqueue.h"

//-----------------------------------------------------------------------------
// Responsible for kicking off the precaching of resources
//-----------------------------------------------------------------------------
class CPlaytestCloudMgr : public CAutoGameSystemPerFrame, public IMatchEventsSink
{
	// Inherited from IGameSystem
public:
	virtual char const *Name() { return "PrecacheRegister"; }
	virtual bool IsPerFrame() { return false; }
	virtual bool Init();
	virtual void PostInit();
	virtual void Shutdown();
	virtual void LevelInitPreEntity() {}
	virtual void LevelInitPostEntity() {}
	virtual void LevelShutdownPreEntity() {}
	virtual void LevelShutdownPostEntity() {}
	virtual void OnSave() {}
	virtual void OnRestore() {}
	virtual void SafeRemoveIfDesired() {}

	// Gets called each frame
	virtual void Update( float frametime );

	// Other public methods
public:
	// constructor, destructor
	CPlaytestCloudMgr();
	virtual ~CPlaytestCloudMgr();

	// IMatchEventsSink
public:
	virtual void OnEvent( KeyValues *pEvent );

private:
	// do we need to check for demo deletions?
	bool m_bCheckDemos;
#if !defined( NO_STEAM )
	// published file deletion
	CUtlQueue< UGCHandle_t > m_vDemoDeletions;
	UGCHandle_t m_nActiveDeletion;

	// get data on UGC set for delete
	CCallResult<CPlaytestCloudMgr, RemoteStorageDownloadUGCResult_t> m_callbackUGCDownload;
	void Steam_OnUGCDownload( RemoteStorageDownloadUGCResult_t *pResult, bool bError );
#endif
};


//-----------------------------------------------------------------------------
// Singletons
//-----------------------------------------------------------------------------
extern CPlaytestCloudMgr *g_pPlaytestCloudMgr;

#endif // PORTAL2_PUZZLEMAKER

#endif //__PLAYTEST_CLOUD_MGR_H__
