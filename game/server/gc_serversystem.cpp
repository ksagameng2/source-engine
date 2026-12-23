//=========== Copyright (c), Valve Corporation, All rights reserved. ==========
//
//
//
//=============================================================================
#include "cbase.h"
#include "gc_serversystem.h"
#include "econ_item_system.h"

//
// TODO: NO_STEAM support!
//

// Client GC System.
static CGCServerSystem s_CGCServerSystem;
CGCServerSystem *GCClientSystem()
{
	return &s_CGCServerSystem;
}

//-----------------------------------------------------------------------------
// Purpose: Constructor.
//-----------------------------------------------------------------------------
CGCServerSystem::CGCServerSystem() : m_CallbackLogonSuccess( this, &CGCServerSystem::OnLogonSuccess ), m_GCClient( NULL, true )
{
	m_bInittedGC = false;
	m_GCUsers.Purge();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pLogonSuccess - 
//-----------------------------------------------------------------------------
void CGCServerSystem::OnLogonSuccess( SteamServersConnected_t *pLogonSuccess )
{
	SetupGC();
}


//-----------------------------------------------------------------------------
// Purpose: Destructor.
//-----------------------------------------------------------------------------
CGCServerSystem::~CGCServerSystem()
{
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCServerSystem::PostInit()
{
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCServerSystem::LevelInitPreEntity()
{
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCServerSystem::LevelShutdownPostEntity()
{
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCServerSystem::Shutdown()
{
	// Shutdown the users
	int nUserCount = m_GCUsers.Count();
	for ( int iUser = 0; iUser < nUserCount; ++iUser )
	{
		if ( m_GCUsers[iUser] )
		{
			m_GCUsers[iUser]->ShutdownGC();
		}
	}
	m_GCUsers.Purge();

	// In the server, the steam interface is lost & regained over level changes.
	// So on shutdown, we clear our user items handler so we find it again next time we try, 
	// when the interface is reconnected.
	m_GCClient.Uninit();

	// Reset the init flag.
	m_bInittedGC = false;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pUser - 
//-----------------------------------------------------------------------------
void CGCServerSystem::Register( IGCUser *pUser )
{
	// Have we already registered?
	if ( m_GCUsers.Find( pUser ) != -1 )
		return;

	m_GCUsers.AddToTail( pUser );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCServerSystem::SetupGC()
{
	int nUserCount = m_GCUsers.Count();

	// Pre-Init.
	PreInitGC();
	for ( int iUser = 0; iUser < nUserCount; ++iUser )
	{
		if ( m_GCUsers[iUser] )
		{
			m_GCUsers[iUser]->PreInitGC();
		}
	}

	// Init.
	InitGC();
	for ( int iUser = 0; iUser < nUserCount; ++iUser )
	{
		if ( m_GCUsers[iUser] )
		{
			m_GCUsers[iUser]->InitGC();
		}
	}

	// Post-Init.
	PostInitGC();
	for ( int iUser = 0; iUser < nUserCount; ++iUser )
	{
		if ( m_GCUsers[iUser] )
		{
			m_GCUsers[iUser]->PostInitGC();
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCServerSystem::InitGC()
{
	// Check to see if we have already initialized the GCClient
	if ( m_bInittedGC )
		return;

	// Make sure we were able to successfully init Steam
	if ( !g_pSteamClientGameServer )
		return;

	// Get the SteamGameCoordinator and initialize the GCClient
	ISteamGameCoordinator *pGameCoordinator = static_cast<ISteamGameCoordinator*>( g_pSteamClientGameServer->GetISteamGenericInterface( SteamGameServer_GetHSteamUser(), SteamGameServer_GetHSteamPipe(), STEAMGAMECOORDINATOR_INTERFACE_VERSION ) );
	if ( pGameCoordinator )
	{
		m_GCClient.BInit( pGameCoordinator );

		// Initialized the GCClient
		m_bInittedGC = true;
	}
}


//-----------------------------------------------------------------------------
// Purpose: Called when a gameserver connects to steam.
//-----------------------------------------------------------------------------
void CGCServerSystem::Activate()
{
	SetupGC();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCServerSystem::PreClientUpdate()	
{ 
	m_GCClient.BMainLoop( k_nThousand, ( uint64 )( gpGlobals->frametime * 1000000.0f ) ); 	
}
