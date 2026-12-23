//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )

#include "portal_gamestats.h"
#include "steamworks_gamestats.h"
#include "gameinterface.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

// If you want to collect stats, turn these on.
ConVar ogs_portal_data( "ogs_portal_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );
ConVar ogs_puzzle_data( "ogs_puzzle_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );
ConVar ogs_stuck_data( "ogs_stuck_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );
ConVar ogs_fizzled_data( "ogs_fizzled_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );
ConVar ogs_catapult_data( "ogs_catapult_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );
ConVar ogs_tractor_data( "ogs_tractor_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );
ConVar ogs_death_data( "ogs_death_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );
ConVar ogs_taunt_data( "ogs_taunt_data", "0", FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN );

CPortalGameStats g_PortalGameStats;
CPortalGameStats::StatContainerList_t* CPortalGameStats::s_StatLists = new CPortalGameStats::StatContainerList_t();

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Hook up the this object to the gamestats driver in the engine and subscribe to the 
*				Match Making events
*		
*/
bool CPortalGameStats::Init( void )
{
#ifndef	_X360
	if ( g_pMatchFramework && g_pMatchFramework->GetEventsSubscription())
	{
		g_pMatchFramework->GetEventsSubscription()->Subscribe( this );
	}
#endif
	gamestats = this; 
	return true; 	
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Need to unsubscribe to the MM events or crashes can occur. This gets called at dll 
*				shutdown so it's not critical, but including for good form.
*		
*/
void CPortalGameStats::Shutdown( void )
{
#ifndef	_X360
	if ( g_pMatchFramework && g_pMatchFramework->GetEventsSubscription() )
	{
		g_pMatchFramework->GetEventsSubscription()->Unsubscribe( this );
	}
#endif
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Tracks when portals are fired, regardless if they are successfull.
*		
*/
void CPortalGameStats::Event_PortalPlacement( CPortal_Player *pPlayer, const Vector &ptAttemptedPosition, char iSuccessCode, bool secondaryPortal )
{
	if ( pPlayer )
	{
		uint64 playerID = engine->GetClientXUID( pPlayer->edict() );

		if ( playerID )
		{
			m_PortalData.AddToTail( new SPortalData(pPlayer->GetAbsOrigin(),ptAttemptedPosition,iSuccessCode,!secondaryPortal, playerID ) );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Tracks when a player is considered 'stuck'.
*		
*/
void CPortalGameStats::Event_PlayerStuck( CPortal_Player *pPlayer )
{
	if ( pPlayer )
	{
		Vector pos = pPlayer->GetAbsOrigin();
		uint64 playerID = engine->GetClientXUID( pPlayer->edict() );

		// Need to have a valid player ID
		if ( playerID )
		{

			FOR_EACH_VEC( m_StuckData, hh )
			{
				if ( m_StuckData[hh]->m_PlayerID == playerID && m_StuckData[hh]->m_StuckPosition == pos )
					return;
			}

			m_StuckData.AddToTail( new SStuckPlayers( pos, playerID ) );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Tracks when a player dies. 
*		
*/
void CPortalGameStats::Event_PlayerDeath( CPortal_Player *pPlayer )
{
	if ( pPlayer )
	{
		Vector pos = pPlayer->GetAbsOrigin();
		uint64 playerID = engine->GetClientXUID( pPlayer->edict() );

		// Need to have a valid player ID, otherwise, the data in the DB will be worthless since we won't be able to link it back to a player.
		if ( playerID )
		{
			m_DeathData.AddToTail( new SDeaths( pos, playerID ) );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Tracks when a player taunts. 
*		
*/
void CPortalGameStats::Event_PlayerTaunt( CPortal_Player *pPlayer, const char* taunt )
{
	if ( pPlayer )
	{
		Vector pos = pPlayer->GetAbsOrigin();
		uint64 playerID = engine->GetClientXUID( pPlayer->edict() );

		if ( playerID )
		{
			m_TauntData.AddToTail( new STaunts( pos, playerID, taunt ) );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Tracks the catapult use for a target launch.
*		
*/
void CPortalGameStats::Event_Catapult_LaunchByTarget( CPortal_Player *pPlayer, Vector &launchVector )
{
	if ( pPlayer )
	{
		uint64 playerID = engine->GetClientXUID( pPlayer->edict() );

		if ( playerID )
		{
			m_CatapultData.AddToTail( new SCatapultData( playerID, launchVector, false) );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Tracks the catapult use for a direction launch.
*		
*/
void CPortalGameStats::Event_Catapult_LaunchByDirection( CPortal_Player *pPlayer, Vector &launchDirection )
{
	if ( pPlayer )
	{
		uint64 playerID = engine->GetClientXUID( pPlayer->edict() );
		
		if ( playerID )
		{
			m_CatapultData.AddToTail( new SCatapultData( playerID, launchDirection, true) );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Tracks the tractor beam useage. This is called when a tractor beam changes due to a portal.
*		
*/
void CPortalGameStats::Event_TractorBeam_Project( const Vector &originPosition, const Vector &forwardVec, CPortal_Player *pPlayer )
{
	if ( pPlayer )
	{
		uint64 playerID = engine->GetClientXUID( pPlayer->edict() );
		
		if ( playerID )
		{
			m_TractorBeamData.AddToTail( new STractorBeamData( originPosition, forwardVec, playerID ) );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Tracks objects that get fizzled (using the itemID) and if possible the player who held 
*				the item.
*		
*/
void CPortalGameStats::Event_OnFizzled( uint32 itemID, const Vector &position, CPortal_Player *pPlayer )
{
	if ( pPlayer )
	{
		uint64 playerID = engine->GetClientXUID( pPlayer->edict() );
		
		if ( playerID )
		{
			m_FizzledData.AddToTail( new SFizzledData( itemID, position, playerID ) );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Tracks the damage dealt from turrets
*		
*/
void CPortalGameStats::Event_TurretDamage( float damage )
{
	if ( m_pCurrentPuzzle )
	{
		m_pCurrentPuzzle->m_DamageFromTurrets += (int)damage;
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Called when a player goes through a portal.
*		
*/
void CPortalGameStats::Event_PortalTeleport( CPortal_Player *pPlayer )
{
	if ( m_pCurrentPuzzle )
	{
		++m_pCurrentPuzzle->m_PortalJumps;
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Called when any cube is spawned.
*		
*/
void CPortalGameStats::Event_CubeSpawn( void )
{
	if ( m_pCurrentPuzzle )
	{
		++m_pCurrentPuzzle->m_CubeSpawn;
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Called when security camera's are detached from walls
*		
*/
void CPortalGameStats::Event_CameraDetach( void )
{
	if ( m_pCurrentPuzzle )
	{
		++m_pCurrentPuzzle->m_CamerasDetached;
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	This function is what performs the actual stat submission. This should be called once
*				per map.
*		
*/
void CPortalGameStats::SubmitGameStats( KeyValues *pKV )
{
	int listCount = s_StatLists->Count();
	for( int i=0; i < listCount; ++i )
	{
		// Create a master key value that has stats everybody should share (map name, session ID, etc)
		(*s_StatLists)[i]->SendData(pKV);
		(*s_StatLists)[i]->Clear();
	}
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Called by the engine's base stat driver. This is where we can add any map data and 
*				if necessary end the session.
*		
*/
bool CPortalGameStats::AddDataForSend( KeyValues *pKV, StatSendType_t sendType )
{
	return false;
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Called at the beginning of every map load. Right now the session start/end logic is here.
*				TODO CAB: Once the MM events are being used we can use that to track the sessions bounds.
*		
*/
void CPortalGameStats::Event_LevelInit( void )
{
	Assert( !m_pCurrentPuzzle );
	m_pCurrentPuzzle = new SPuzzleData();
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Called at the end of every map, but before the map is unloaded. Only used to track 
*				the total time spent in the map.
*		
*/
void CPortalGameStats::Event_LevelShutdown( float flElapsed )
{
	if ( m_pCurrentPuzzle )
	{
		m_pCurrentPuzzle->m_Time += (int)flElapsed;
	}

	// Send the map specific data
	AddMapData();
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	This will queue up all the data for submission. Any base data that is shared among all
*				the stat tables can be inluded in the "basedata" KeyValue. The data in here needs to not
*				have any uniqueness dependency for the tables in question. If unsure, look at the tables
*				keys that are on the back end (Mike Blaszczak can answer questions).
*		
*/
void CPortalGameStats::AddMapData( void )
{
	KeyValues *pKV = new KeyValues( "basedata" );
	if ( !pKV )
		return;

	const char *pzMapName = gpGlobals->mapname.ToCStr();
	pKV->SetString( "MapID", pzMapName );

	// Add any single object based stats
	if ( m_pCurrentPuzzle )
	{
		SubmitStat( m_pCurrentPuzzle );
	}	

	// Add all the vector based stats
	if ( ogs_portal_data.GetBool() )
	{
		for ( int k=0 ; k < m_PortalData.Count() ; ++k )
			SubmitStat( m_PortalData[ k ] );
	}

	if ( ogs_stuck_data.GetBool() )
	{
		for ( int k=0 ; k < m_StuckData.Count() ; ++k )
			SubmitStat( m_StuckData[ k ] );
	}

	if ( ogs_fizzled_data.GetBool() )
	{
		for ( int k=0 ; k < m_FizzledData.Count() ; ++k )
			SubmitStat( m_FizzledData[ k ] );
	}

	if ( ogs_catapult_data.GetBool() )
	{
		for ( int k=0 ; k < m_CatapultData.Count() ; ++k )
			SubmitStat( m_CatapultData[ k ] );
	}

	if ( ogs_tractor_data.GetBool() )
	{
		for ( int k=0 ; k < m_TractorBeamData.Count() ; ++k )
			SubmitStat( m_TractorBeamData[ k ] );
	}

	if ( ogs_death_data.GetBool() )
	{
		for ( int k=0 ; k < m_DeathData.Count() ; ++k )
			SubmitStat( m_DeathData[ k ] );
	}

	if ( ogs_taunt_data.GetBool() )
	{
		for ( int k=0 ; k < m_TauntData.Count() ; ++k )
			SubmitStat( m_TauntData[ k ] );
	}

	// Perform the actual submission
	SubmitGameStats( pKV );

	// Clear out the per map stats
	// SubmitGameStats deletes the allocated data, we don't need to delete here
	m_PortalData.Purge();
	m_StuckData.Purge();
	m_FizzledData.Purge();
	m_CatapultData.Purge();
	m_TractorBeamData.Purge();
	m_DeathData.Purge();
	m_TauntData.Purge();
	m_pCurrentPuzzle = NULL;

	pKV->deleteThis();
}

//-------------------------------------------------------------------------------------------------
/**
*	Purpose:	Submit any session specific data here, currently the server does not have any
*		
*/
void CPortalGameStats::AddSessionData( void )
{
}

void CPortalGameStats::OnSessionStart( void )
{
	if ( !m_bSessionActive )
	{
		m_bSessionActive = true;
		GetSteamWorksSGameStatsUploader().StartSession();
	}
}

void CPortalGameStats::OnSessionEnd( void )
{
	m_bSessionActive = false;
	GetSteamWorksSGameStatsUploader().EndSession();
}

#if !defined(_X360)
void CPortalGameStats::OnEvent( KeyValues *pEvent )
{
	char const *szEvent = pEvent->GetName();

	if ( !Q_stricmp( "OnMatchSessionUpdate", szEvent ) )
	{
		// If state is 'closed' then the user is returning to the main menu, thus we need to end our current session
		const char *pzState = pEvent->GetString( "state" );
		if ( !Q_stricmp( "closed", pzState ) )
		{
			AddMapData();
			AddSessionData();
			OnSessionEnd();
		}
	}
	else if ( !Q_stricmp( "OnEngineLevelLoadingStarted", szEvent ) )
	{
		// We only want to track 'sessions' that use any method other than the map command to start a map
		// and checking to see if we have a valid matchmaking session does this
		IMatchSession *pIMatchSession = g_pMatchFramework->GetMatchSession();
		if ( pIMatchSession )
		{
			OnSessionStart();
		}
	}
}
#endif

#endif

