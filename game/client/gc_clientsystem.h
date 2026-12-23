//=========== Copyright (c), Valve Corporation, All rights reserved. ==========
//
//
//
//=============================================================================
#ifndef GC_CLIENTSYSTEM_H
#define GC_CLIENTSYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "clientsteamcontext.h"
#if !defined( NO_STEAM )
#include "gcsdk/gcclientsdk.h"
#else
namespace GCSDK
{
	class CGCMsgBase;
	class IProtoBufMsg;
	class CGCClientSharedObjectCache;
	class CGCClient;
}
#endif
#include "gc_user.h"

//=============================================================================
//
//	Client GC System.
//
//=============================================================================
class CGCClientSystem : public CAutoGameSystemPerFrame
{
	DECLARE_CLASS_GAMEROOT( CGCClientSystem, CAutoGameSystem );

public:

	// Constructor/Destructor.
	CGCClientSystem();
	~CGCClientSystem();

	// Init/Shutdown.
	virtual void PostInit();
	virtual void LevelInitPreEntity();
	virtual void LevelShutdownPostEntity();
	virtual void Shutdown();
	
	// Updates.
	virtual void Update( float frametime );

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

protected:

	void SetupGC();
	virtual void InitGC();
	virtual void PreInitGC() {}
	virtual void PostInitGC() {}

private:

	void SteamLoggedOnCallback( const SteamLoggedOnChange_t &loggedOnState );

private:

	bool m_bInittedGC;
#if !defined( NO_STEAM )
	GCSDK::CGCClient m_GCClient;
#endif
	CUtlVector<IGCUser*> m_GCUsers;

	friend class CGCClientSystemJob;
};


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline GCSDK::CGCClient *CGCClientSystem::GetGCClient()
{
#if !defined( NO_STEAM )
	return &m_GCClient;
#else
	return NULL;
#endif
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline bool CGCClientSystem::BSendMessage( uint32 unMsgType, const uint8 *pubData, uint32 cubData )
{
#if !defined( NO_STEAM )
	return m_GCClient.BSendMessage( unMsgType, pubData, cubData );
#else
	return false;
#endif
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline bool CGCClientSystem::BSendMessage( const GCSDK::CGCMsgBase& msg )									
{ 
#if !defined( NO_STEAM )
	return m_GCClient.BSendMessage( msg ); 
#else
	return false;
#endif
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline bool CGCClientSystem::BSendMessage( const GCSDK::IProtoBufMsg& msg )									
{ 
#if !defined( NO_STEAM )
	return m_GCClient.BSendMessage( msg ); 
#else
	return false;
#endif
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline GCSDK::CGCClientSharedObjectCache *CGCClientSystem::GetSOCache( const CSteamID &steamID )
{
#if !defined( NO_STEAM )
	return m_GCClient.FindSOCache( steamID, false );
#else
	return NULL;
#endif
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
inline GCSDK::CGCClientSharedObjectCache *CGCClientSystem::FindOrAddSOCache( const CSteamID &steamID )
{
#if !defined( NO_STEAM )
	return m_GCClient.FindSOCache( steamID, true );
#else
	return NULL;
#endif
}


CGCClientSystem *GCClientSystem();

#endif // GC_CLIENTSYSTEM_H

