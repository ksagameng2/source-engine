//=========== Copyright (c), Valve Corporation, All rights reserved. ==========
//
//
//
//=============================================================================
#include "cbase.h"
#include "gc_clientsystem.h"
#include "econ_item_system.h"

//
// TODO: NO_STEAM support!
//

// Client GC System.
static CGCClientSystem s_CGCClientSystem;
CGCClientSystem *GCClientSystem()
{
	return &s_CGCClientSystem;
}

//-----------------------------------------------------------------------------
// Purpose: Constructor.
//-----------------------------------------------------------------------------
CGCClientSystem::CGCClientSystem() : m_GCClient( NULL, false )
{
	m_bInittedGC = false;
	m_GCUsers.Purge();
}


//-----------------------------------------------------------------------------
// Purpose: Destructor.
//-----------------------------------------------------------------------------
CGCClientSystem::~CGCClientSystem()
{
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pUser - 
//-----------------------------------------------------------------------------
void CGCClientSystem::Register( IGCUser *pUser )
{
	// Have we already registered?
	if ( m_GCUsers.Find( pUser ) != -1 )
		return;

	m_GCUsers.AddToTail( pUser );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCClientSystem::PostInit()
{
	// Call into the BaseClass.
	CAutoGameSystemPerFrame::PostInit();

	// Install callback to be notified when our steam logged on status changes.
	ClientSteamContext().InstallCallback( UtlMakeDelegate( this, &CGCClientSystem::SteamLoggedOnCallback ) );

	// If we're already logged on, then init the GC immediately.
	if ( ClientSteamContext().BLoggedOn() )
	{
		SetupGC();
	}
	else
	{
		AssertMsg( 0, "No Steam logged on for GC setup!" );
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &loggedOnState - 
//-----------------------------------------------------------------------------
void CGCClientSystem::SteamLoggedOnCallback( const SteamLoggedOnChange_t &loggedOnState )
{
	// Check to see if we just logged in and init if so.
	if ( loggedOnState.bLoggedOn && !loggedOnState.bPreviousLoggedOn )
	{
		SetupGC();
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCClientSystem::LevelInitPreEntity()
{
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCClientSystem::LevelShutdownPostEntity()
{
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCClientSystem::Shutdown()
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

	// Shutdown the GC.
	m_GCClient.Uninit();

	// Clear out the GC temporary text buffers.
	GCSDK::UninitTempTextBuffers();

	// Reset the init flag.
	m_bInittedGC = false;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGCClientSystem::SetupGC()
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
void CGCClientSystem::InitGC()
{
	// Check to see if we have already initialized the GCClient.
	if ( m_bInittedGC )
		return;

	// Get the SteamGameCoordinator and initialize the GCClient
	HSteamUser hSteamUser = SteamAPI_GetHSteamUser();
	HSteamPipe hSteamPipe = SteamAPI_GetHSteamPipe();
	void *pGenericInterface = SteamClient()->GetISteamGenericInterface( hSteamUser, hSteamPipe, STEAMGAMECOORDINATOR_INTERFACE_VERSION );

	ISteamGameCoordinator *pGameCoordinator = static_cast<ISteamGameCoordinator*>( pGenericInterface );
	if ( pGameCoordinator )
	{
		m_GCClient.BInit( pGameCoordinator );

		// Initialized the GCClient
		m_bInittedGC = true;
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : frametime - 
//-----------------------------------------------------------------------------
void CGCClientSystem::Update( float frametime )
{
	// Tick.
	m_GCClient.BMainLoop( k_nThousand, (uint64)( frametime * 1000000.0f ) );
}

