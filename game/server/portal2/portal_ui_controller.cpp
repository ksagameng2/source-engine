//========= Copyright © 1996-2011, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//
#include "cbase.h"

#include "portal_ui_controller.h"
#include "portal_player.h"
#include "portal_mp_gamerules.h"
#include "matchmaking/imatchframework.h"
#include "eventqueue.h"
#include "portal2_research_data_tracker.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static const float LEADERBOARD_DELAY_SECONDS = 3.5f;


// HACK HACK!! temp server entity that exist with the player to control vgui element on the client
class CPortalStatsController : public CPointEntity
{
public:
	DECLARE_CLASS( CPortalStatsController, CPointEntity );
	DECLARE_DATADESC()

	CPortalStatsController();
	~CPortalStatsController();

	virtual void Spawn();
	virtual void Think();

	// Don't carry these across a transition, they are recreated.
	virtual int	ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	void LevelStart( float fDisplayTime );
	void LevelEnd( float fDisplayTime );

	void SetPlayersReady( void ) { m_bPlayersReady = true; }

private:
	void OnLevelStart( inputdata_t &inputdata );
	void OnLevelEnd( inputdata_t &inputdata );

	float m_flTransitionTime;
	float m_flLeaderboardSpawnTime;
	bool m_bPlayersReady;
};


static CPortalStatsController *g_pPlayerPortalStatsController = NULL;


BEGIN_DATADESC( CPortalStatsController )

	DEFINE_INPUTFUNC( FIELD_FLOAT, "OnLevelStart", OnLevelStart ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "OnLevelEnd", OnLevelEnd ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( portal_stats_controller, CPortalStatsController );


CPortalStatsController::CPortalStatsController()
{
	m_flTransitionTime = -1.0f;
	m_flLeaderboardSpawnTime = -1.0f;
	m_bPlayersReady = false;
}

CPortalStatsController::~CPortalStatsController()
{
	g_pPlayerPortalStatsController = NULL;
}


void CPortalStatsController::Spawn()
{
	BaseClass::Spawn();

	m_flTransitionTime = -1.0f;

	//HACKHACK: This is to fix a bug where the challenge mode panel doesn't show up in the incinerator level
	if( !V_strcmp( STRING( gpGlobals->mapname ), "sp_a2_intro" ) ||
		!V_strcmp( STRING( gpGlobals->mapname ), "sp_a4_speed_tb_catch" ) )
	{
		//We add the output to display the leaderboard manually since the function in the script doesn't get called in this map
		variant_t value;
		value.SetFloat( 3.0f );
		g_EventQueue.AddEvent( this, "OnLevelStart", value, 3.0f, this, this );
	}
}


void CPortalStatsController::Think()
{
	if ( !UTIL_GetLocalPlayerOrListenServerHost() )
	{
		return;
	}

	bool bNeedsThink = false;

	if ( UTIL_GetLocalPlayerOrListenServerHost()->GetBonusChallenge() <= 0 && m_flTransitionTime != -1.0f )
	{
		bNeedsThink = true;

		// transition to the next level
		if ( m_flTransitionTime < gpGlobals->curtime )
		{
			CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, "@transition_script" );
			if ( !pEntity )
			{
				pEntity = gEntList.FindEntityByName( NULL, "script_check_finish_game" );	// Final level in coop
				if ( !pEntity )
				{
					CBaseEntity *pTempEntity = gEntList.FindEntityByClassname( NULL, "logic_script" );
					while ( pTempEntity )
					{
						if ( V_stristr( pTempEntity->GetEntityName().ToCStr(), "transition_script" ) )	// DLC levels
						{
							pEntity = pTempEntity;
							break;
						}
						pTempEntity = gEntList.FindEntityByClassname( pTempEntity, "logic_script" );;
					}
				}
			}

			if ( pEntity )
			{
				pEntity->RunScript( "RealTransitionFromMap()" );
				m_flTransitionTime = -1.0f;
				UTIL_Remove( this );
				return;
			}
		}
	}

	if ( m_flLeaderboardSpawnTime >= 0.0f )
	{
		bNeedsThink = true;

		if ( m_flLeaderboardSpawnTime < gpGlobals->curtime && m_bPlayersReady )
		{
			for ( int i = 1; i <= gpGlobals->maxClients; ++i )
			{
				CPortal_Player *pPortalPlayer = ToPortalPlayer( UTIL_PlayerByIndex( i ) );
				if ( pPortalPlayer && pPortalPlayer->IsFullyConnected() )
				{
					engine->ClientCommand( pPortalPlayer->edict(), "+leaderboard 4" ); // 4 == Start of level
				}
			}
			//engine->ClientCommand( UTIL_GetLocalPlayerOrListenServerHost()->edict(), "+leaderboard 4" ); // 4 == Start of level
			m_flLeaderboardSpawnTime = -1.0f;
			return;
		}
	}

	if ( bNeedsThink )
	{
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}


static void ShowPortalLeaderboard( float flTime, bool bEndOfLevel )
{
	//
	// Tells the client to display leaderboard for specified amount of time
	//
	if ( UTIL_GetLocalPlayerOrListenServerHost()->GetBonusChallenge() > 0 )
	{
		char szCommand[32];
		if ( IsPC() )
		{
			V_snprintf( szCommand, sizeof( szCommand ), "leaderboard_open %i", bEndOfLevel ? 1 : 0 );
		}
		else
		{
			V_snprintf( szCommand, sizeof( szCommand ), "+leaderboard %i", bEndOfLevel ? 2 : 0 );
		}

		for ( int i = 1; i <= gpGlobals->maxClients; ++i )
		{
			CPortal_Player *pPortalPlayer = ToPortalPlayer( UTIL_PlayerByIndex( i ) );
			if ( pPortalPlayer && pPortalPlayer->IsFullyConnected() )
			{
				engine->ClientCommand( pPortalPlayer->edict(), "%s", szCommand );
			}
		}
	}
}


static void ReadLeaderboard()
{
	//
	// Read clients leaderboard data
	//
	KeyValues *pLeaderboardData = new KeyValues( "read_leaderboard" );
	// KeyValues::AutoDelete autodelete( pLeaderboardData ); -- will be deleted by UTIL_SendClientCommandKVToPlayer

	const char* mapName = gpGlobals->mapname.ToCStr();

	KeyValues *pBestTime = new KeyValues( CFmtStr( "challenge_besttime_%s", mapName ) );
	// Set default best time
	pBestTime->SetInt( ":refresh", 1 );
	pBestTime->SetUint64( "besttime", ~0ull );


	KeyValues *pPortals = new KeyValues( CFmtStr( "challenge_portals_%s", mapName ) );
	// Set default portals
	pPortals->SetInt( ":refresh", 1 );
	pPortals->SetUint64( "portals", ~0ull );


	// add data to leaderboard
	pLeaderboardData->AddSubKey( pBestTime );
	pLeaderboardData->AddSubKey( pPortals );

	// send command to engine to process before getting values to the client
	UTIL_SendClientCommandKVToPlayer( pLeaderboardData );
}


static void WriteLeaderboard()
{
	int nTime = -1;

	for( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CPortal_Player *pPortalPlayer = ToPortalPlayer( UTIL_PlayerByIndex( i ) );
		if ( pPortalPlayer )
		{
			if ( nTime == -1 )
			{
				// Only grab the first player's time so they end up exactly the same
				// time in hundredths unit
				nTime = (int)( pPortalPlayer->NumSecondsTaken() * 100 );
			}
			int nPortals = ( PortalMPGameRules() ? PortalMPGameRules()->GetNumPortalsPlaced() : pPortalPlayer->NumPortalsPlaced() );

			//
			// Write clients leaderboard data
			//
			KeyValues *pLeaderboardData = new KeyValues( "write_leaderboard" );
			// KeyValues::AutoDelete autodelete( pLeaderboardData ); -- will be deleted by UTIL_SendClientCommandKVToPlayer

			const char* mapName = gpGlobals->mapname.ToCStr();

			KeyValues *pBestTime = new KeyValues( CFmtStr( "challenge_besttime_%s", mapName ) );
			// Set best time
			pBestTime->SetUint64( "besttime", nTime );

			KeyValues *pPortals = new KeyValues( CFmtStr( "challenge_portals_%s", mapName ) );
			// Set best portals
			pPortals->SetUint64( "portals", nPortals );

			// add data to leaderboard
			pLeaderboardData->AddSubKey( pBestTime );
			pLeaderboardData->AddSubKey( pPortals );

			UTIL_SendClientCommandKVToPlayer( pLeaderboardData, pPortalPlayer );

			CReliableBroadcastRecipientFilter player;
			player.AddRecipient( pPortalPlayer );

			UserMessageBegin( player, "ScoreboardTempUpdate" );
				WRITE_LONG( nPortals );
				WRITE_LONG( nTime );
			MessageEnd();
		}
	}	
}


void CPortalStatsController::LevelStart( float flDisplayTime )
{
	if ( UTIL_GetLocalPlayerOrListenServerHost()->GetBonusChallenge() > 0 )
	{
		ReadLeaderboard();
	}

	m_flLeaderboardSpawnTime = LEADERBOARD_DELAY_SECONDS;
	SetNextThink( gpGlobals->curtime + 0.1f );

	if ( !GameRules()->IsSavingAllowed() )
	{
		static ConVarRef map_wants_save_disable( "map_wants_save_disable" );
		map_wants_save_disable.SetValue( 1 );
	}
	
	m_flTransitionTime = -1.f;
}


void CPortalStatsController::LevelEnd( float flDisplayTime )
{
	float flTime = flDisplayTime;
	
	// If we're in challenge mode
	if( UTIL_GetLocalPlayerOrListenServerHost()->GetBonusChallenge() > 0 )
	{
		// Check if cheats were enabled during the session
		// Assume true, because if their session dropped we don't want to show a confusing cheated message
		bool bAllowed = true;

#if !defined( NO_STEAM )
		IMatchSession *pIMatchSession = g_pMatchFramework->GetMatchSession();
		if ( pIMatchSession && pIMatchSession->GetSessionSettings() )
		{
			bAllowed = !pIMatchSession->GetSessionSettings()->GetBool( "game/sv_cheats" );
		}
#endif

		if ( bAllowed )
		{
#if !defined( NO_STEAM )
			if ( pIMatchSession )
			{
				WriteLeaderboard();
			}
#endif
			ShowPortalLeaderboard( flDisplayTime, true );
		}
		else
		{
			//Session had cheats enabled
			CReliableBroadcastRecipientFilter filter;
			filter.AddAllPlayers();
			UserMessageBegin( filter, "ChallengeModeCheatSession" );
			MessageEnd();
		}
	}
	else
	{
		flTime = 0.0f;
	}
	
	m_flTransitionTime = gpGlobals->curtime + flTime;

	SetNextThink( gpGlobals->curtime + 0.1f );
}

void CPortalStatsController::OnLevelStart( inputdata_t &inputdata )
{
	if (  UTIL_GetLocalPlayerOrListenServerHost()->GetBonusChallenge() > 0 )
	{
		CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, "@transition_script" );
		if ( pEntity )
		{
			//char szScriptCommand[ 64 ];
			//V_snprintf( szScriptCommand, sizeof( szScriptCommand ), " TransitionReady ()", iEventType );
			pEntity->RunScript( "TransitionReady ()", " TransitionReady" );
		}

	}
	LevelStart( inputdata.value.Float() );
}


void CPortalStatsController::OnLevelEnd( inputdata_t &inputdata )
{
	LevelEnd( inputdata.value.Float() );
}


CPortal_UI_Controller g_portal_ui_controller( "Portal_UI_Controller" );


CPortal_UI_Controller::CPortal_UI_Controller( char const *name ) : CAutoGameSystem( name )
{
}


CPortal_UI_Controller::~CPortal_UI_Controller()
{
}


void ResetAllPlayersStats( void )
{
	for( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CPortal_Player *pPortalPlayer = ToPortalPlayer( UTIL_PlayerByIndex( i ) );
		if ( pPortalPlayer )
		{
			pPortalPlayer->ResetThisLevelStats();
		}
	}
}

void ChallengePlayersReady( void )
{
	g_pPlayerPortalStatsController->SetPlayersReady();
}


void CPortal_UI_Controller::LevelInitPostEntity()
{
	ResetAllPlayersStats();

	if ( !g_pPlayerPortalStatsController )
	{
		g_pPlayerPortalStatsController = static_cast< CPortalStatsController* >( CreateEntityByName( "portal_stats_controller" ) );
		DispatchSpawn( g_pPlayerPortalStatsController );
	}
}


void CPortal_UI_Controller::LevelShutdownPreEntity()
{
	if ( g_pPlayerPortalStatsController )
	{
		UTIL_Remove( g_pPlayerPortalStatsController );
		g_pPlayerPortalStatsController = NULL;
	}
}

void CPortal_UI_Controller::OnLevelStart( float flDisplayTime /*= 5.0f*/ )
{
	if ( g_pPlayerPortalStatsController )
	{
		g_pPlayerPortalStatsController->LevelStart( flDisplayTime );
	}
}

void CPortal_UI_Controller::OnLevelEnd( float flDisplayTime /*= 5.0f*/ )
{
	if ( g_pPlayerPortalStatsController )
	{
		g_pPlayerPortalStatsController->LevelEnd( flDisplayTime );
#if !defined( _GAMECONSOLE )
		g_Portal2ResearchDataTracker.Event_LevelCompleted();
#endif // !defined( _GAMECONSOLE )
	}
}
