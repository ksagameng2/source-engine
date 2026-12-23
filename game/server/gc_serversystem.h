//=========== Copyright (c), Valve Corporation, All rights reserved. ==========
//
//
//
//=============================================================================
#ifndef GC_SERVERSYSTEM_H
#define GC_SERVERSYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "gcsdk/gcclient.h"
#include "gcsdk/gcmsg.h"
#include "gc_user.h"

//=============================================================================
//
//	Client GC System.
//
//=============================================================================
class CGCServerSystem : public CAutoGameSystemPerFrame
{
	DECLARE_CLASS_GAMEROOT( CGCServerSystem, CAutoGameSystem );

public:

	// Constructor/Destructor
	CGCServerSystem();
	~CGCServerSystem();

	// Init/Shutdown
	virtual void PostInit();
	virtual void LevelInitPreEntity();
	virtual void LevelShutdownPostEntity();
	virtual void Shutdown();

	// Updates
	virtual void PreClientUpdate();

	// GC Users
	void Register( IGCUser *pUser );

	// GC Messages
	bool BSendMessage( uint32 unMsgType, const uint8 *pubData, uint32 cubData );
	bool BSendMessage( const GCSDK::CGCMsgBase& msg );
	bool BSendMessage( const GCSDK::IProtoBufMsg& msg );

	// GC SOCache
	GCSDK::CGCClientSharedObjectCache *GetSOCache( const CSteamID &steamID );
	GCSDK::CGCClientSharedObjectCache *FindOrAddSOCache( const CSteamID &steamID );

	// GC Client
	GCSDK::CGCClient *GetGCClient();

	// Steam
	void Activate();
	STEAM_GAMESERVER_CALLBACK( CGCServerSystem, OnLogonSuccess, SteamServersConnected_t, m_CallbackLogonSuccess );

protected:

	void SetupGC();
	virtual void InitGC();
	virtual void PreInitGC() {}
	virtual void PostInitGC() {}

private:

	bool m_bInittedGC;
	GCSDK::CGCClient m_GCClient;
	CUtlVector<IGCUser*> m_GCUsers;
};


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline GCSDK::CGCClient *CGCServerSystem::GetGCClient()
{
	return &m_GCClient;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline bool CGCServerSystem::BSendMessage( uint32 unMsgType, const uint8 *pubData, uint32 cubData )
{
	return m_GCClient.BSendMessage( unMsgType, pubData, cubData );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline bool CGCServerSystem::BSendMessage( const GCSDK::CGCMsgBase& msg )									
{ 
	return m_GCClient.BSendMessage( msg ); 
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline bool CGCServerSystem::BSendMessage( const GCSDK::IProtoBufMsg& msg )									
{ 
	return m_GCClient.BSendMessage( msg ); 
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline GCSDK::CGCClientSharedObjectCache *CGCServerSystem::GetSOCache( const CSteamID &steamID )
{
	return m_GCClient.FindSOCache( steamID, false );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline GCSDK::CGCClientSharedObjectCache *CGCServerSystem::FindOrAddSOCache( const CSteamID &steamID )
{
	return m_GCClient.FindSOCache( steamID, true );
}


// GCClientSystem
CGCServerSystem *GCClientSystem();

#endif // GC_SERVER_H

