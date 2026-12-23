#ifndef GAMEUISYSTEMMGR_COMPAT_H
#define GAMEUISYSTEMMGR_COMPAT_H

class KeyValues;
class IGameUISystem
{
public:
	int GetScriptHandle() const { return 0; }
	void ExecuteScript( KeyValues * ) {}
};
class IGameUIScreenController;

class IGameUIScreenControllerFactory
{
public:
	int GetControllerInstancesCount() const { return 0; }
	IGameUIScreenController *GetControllerInstance( int ) { return 0; }
};

class IGameUIScreenController
{
public:
	void BroadcastEventToScreens( KeyValues * ) {}
};

class IGameUISystemMgr
{
public:
	void ReleaseAllGameUIScreens() {}
	void SetGameUIVisible( bool ) {}
	IGameUISystem *LoadGameUIScreen( KeyValues * ) { return 0; }
	IGameUIScreenControllerFactory *GetScreenControllerFactory( const char * ) { return 0; }
	void RunFrame() {}
};

extern IGameUISystemMgr *g_pGameUISystemMgr;

#endif
