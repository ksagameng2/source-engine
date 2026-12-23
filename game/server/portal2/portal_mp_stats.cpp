//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Tracks stats for use in game
//
//=============================================================================//

#include "cbase.h"
#include "interfaces/interfaces.h"
#include "matchmaking/idatacenter.h"
#include "matchmaking/imatchframework.h"
#include "portal_mp_stats.h"
#include "fmtstr.h"
#include "utlstringmap.h"
#include "team.h"
#include "player_voice_listener.h"
#include "matchmaking/idatacenter.h"
#include "matchmaking/imatchframework.h"
#include "CegClientWrapper.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
CPortalMPStats::StatContainerList_t* CPortalMPStats::s_StatLists = new CPortalMPStats::StatContainerList_t();
#endif //!defined( _GAMECONSOLE )

BEGIN_NETWORK_TABLE_NOBASE( CPortalMPStats, DT_Portal_MP_Stats )
	SendPropArray3	( SENDINFO_ARRAY3( m_rgPlayerSteps ), SendPropInt( SENDINFO_ARRAY( m_rgPlayerSteps ) ) ),
	SendPropArray3	( SENDINFO_ARRAY3( m_rgPortalsPlaced ), SendPropInt( SENDINFO_ARRAY( m_rgPortalsPlaced ) ) ),
	SendPropArray3	( SENDINFO_ARRAY3( m_rgPortalsTraveled ), SendPropInt( SENDINFO_ARRAY( m_rgPortalsTraveled ) ) ),
	SendPropInt( SENDINFO( m_iTeamTaunts_Hug ) ),
END_NETWORK_TABLE()

IMPLEMENT_NETWORKCLASS( CPortalMPStatsProxy, DT_PortalMPStatsProxy )
LINK_ENTITY_TO_CLASS( portal_mp_stats, CPortalMPStatsProxy );

void* SendProxy_PortalMPStats( const SendProp *pProp, const void *pStructBase, const void *pData, CSendProxyRecipients *pRecipients, int objectID )
{
	CPortalMPStats *pStats = GetPortalMPStats();
	Assert( pStats );
	return pStats;
}

BEGIN_SEND_TABLE( CPortalMPStatsProxy, DT_PortalMPStatsProxy )
SendPropDataTable( "portalmp_stats_data", 0, &REFERENCE_SEND_TABLE( DT_Portal_MP_Stats ), SendProxy_PortalMPStats )
END_SEND_TABLE()

static int GameStat_GetMapNameIndex( char const *szMapName )
{
	int nCounter = 0;
#define CFG( mpcoopmap, ... ) ++ nCounter; if ( !V_stricmp( szMapName, #mpcoopmap ) ) return nCounter;
#include "xlast_portal2/inc_coop_maps.inc"
#undef CFG
	return 0;
}

static const int s_nGameStatVersion = 2;
static const int s_nGameStatsBatchRetryCount = 0;
static const float s_flGameStatsBatchRetryTimeout = 80.0f;

static CPortalMPStats *g_pPortalMPStats = NULL;
CPortalMPStats* GetPortalMPStats( void )
{
	if( g_pPortalMPStats == NULL )
	{
		g_pPortalMPStats = new CPortalMPStats();
	}

	return g_pPortalMPStats;
}

CPortalMPStats::CPortalMPStats( void )
{
	g_pPortalMPStats = this;
	for( int i=0; i<MAX_COOP_PLAYER_STATS; ++i )
	{
		m_rgPlayerSteps.Set( i, 0 );
		m_rgPortalsPlaced.Set( i, 0 );
		m_rgPortalsTraveled.Set( i, 0 );
	}

	memset( m_nPlayerStepsMap, 0, sizeof( m_nPlayerStepsMap ) );
	memset( m_nPortalsPlacedMap, 0, sizeof( m_nPortalsPlacedMap ) );
	memset( m_nPortalsTraveledMap, 0, sizeof( m_nPortalsTraveledMap ) );
	memset( m_nDeathsPerMap, 0, sizeof( m_nDeathsPerMap ) );
	memset( m_vecDeathPosInMap, 0, sizeof( m_vecDeathPosInMap ) );
	memset( m_nTauntsUsedInMap, 0, sizeof( m_nTauntsUsedInMap ) );

	m_iTeamTaunts_Hug = 0;
	m_flTimeToCompleteMap = 0;

	m_nGameType = 0;
	m_nGameMode = 0;
	m_fSystemStartTime = Plat_FloatTime();
	m_nMapsCompleted = 0;

#if !defined( NO_STEAM )
	if ( g_pMatchFramework )
	{
		g_pMatchFramework->GetEventsSubscription()->Subscribe( this );
		InitializeFromMatchSessionSettings();
	}
#endif

	ListenForGameEvent( "server_pre_shutdown" );
}

CPortalMPStats::~CPortalMPStats( void )
{
	g_pPortalMPStats = NULL;

#if !defined( NO_STEAM )
	if ( g_pMatchFramework )
	{
		if ( g_pMatchFramework->GetMatchSystem()  && g_pMatchFramework->GetMatchSystem()->GetDatacenter() && ( m_nGameMode > 0 ) )
		{
			// Send per session stats
			int nMicsUsed = 0;

			for ( int nPlayer = 0; nPlayer < MAX_PLAYERS; ++nPlayer )
			{
				if ( PlayerVoiceListener().GetPlayerLastSpeechTime( nPlayer ) > 0.0f )
				{
					nMicsUsed++;
				}
			}

			KeyValues *kv = new KeyValues( "gamestat_session" );
			KeyValues::AutoDelete autodelete_kv( kv );
			kv->SetInt( "version", s_nGameStatVersion );
			kv->SetUint64( "*mac", 0ull ); // this will be filled out with console MAC-address
			kv->SetInt( "game_type", m_nGameType );
			kv->SetFloat( "game_time", Plat_FloatTime() - m_fSystemStartTime );
			kv->SetInt( "mics_used", nMicsUsed );
			kv->SetInt( "maps_completed", m_nMapsCompleted );
			kv->SetInt( "mapid", GameStat_GetMapNameIndex( gpGlobals->mapname.ToCStr() ) );

			IDatacenterCmdBatch *pBatch = g_pMatchFramework->GetMatchSystem()->GetDatacenter()->CreateCmdBatch();
			pBatch->SetDestroyWhenFinished( true );
			pBatch->SetNumRetriesAllowedPerCmd( s_nGameStatsBatchRetryCount );
			pBatch->SetRetryCmdTimeout( s_flGameStatsBatchRetryTimeout );
			pBatch->AddCommand( kv );
		}

		if ( g_pMatchFramework->GetEventsSubscription() )
		{
			g_pMatchFramework->GetEventsSubscription()->Unsubscribe( this );
		}
	}
#endif
}

void CPortalMPStats::SetStats( int nIndex, int nSteps, int nPortalsPlaced, int nPortalsTraveled )
{
	if ( nIndex < 0 || nIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	m_rgPlayerSteps.GetForModify( nIndex ) = nSteps;
	m_rgPortalsPlaced.GetForModify( nIndex ) = nPortalsPlaced;
	m_rgPortalsTraveled.GetForModify( nIndex ) = nPortalsTraveled;
}

void CPortalMPStats::ClearPerMapStats( void )
{
	memset( m_nPlayerStepsMap, 0, sizeof( m_nPlayerStepsMap ) );
	memset( m_nPortalsPlacedMap, 0, sizeof( m_nPortalsPlacedMap ) );
	memset( m_nPortalsTraveledMap, 0, sizeof( m_nPortalsTraveledMap ) );
	memset( m_nDeathsPerMap, 0, sizeof( m_nDeathsPerMap ) );
	memset( m_vecDeathPosInMap, 0, sizeof( m_vecDeathPosInMap ) );
	memset( m_nTauntsUsedInMap, 0, sizeof( m_nTauntsUsedInMap ) );
	m_flTimeToCompleteMap = 0;

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
	ClearOGSPerMapStats();
#endif //!defined( _GAMECONSOLE )
}

void CPortalMPStats::SetPlayerStepsMap( int nIndex, int nSteps ) 
{ 
	if ( nIndex < 0 || nIndex >= MAX_COOP_PLAYER_STATS ) 
		return;
	
	m_nPlayerStepsMap[nIndex] = nSteps;
}

void CPortalMPStats::SetPlayerPortalsPlacedMap( int nIndex, int nPortals )
{ 
	if ( nIndex < 0 || nIndex >= MAX_COOP_PLAYER_STATS ) 
		return;

	m_nPortalsPlacedMap[nIndex] = nPortals;
}

void CPortalMPStats::SetPlayerPortalsTraveledMap( int nIndex, int nPortals )
{ 
	if ( nIndex < 0 || nIndex >= MAX_COOP_PLAYER_STATS ) 
		return;

	m_nPortalsTraveledMap[nIndex] = nPortals;
}

void CPortalMPStats::SetPlayerDeathsMap( int nIndex, int nDeaths )
{ 
	if ( nIndex < 0 || nIndex >= MAX_COOP_PLAYER_STATS ) 
		return;

	m_nDeathsPerMap[nIndex] = nDeaths;
}


void CPortalMPStats::SetTimeToCompleteMap( float flTime )
{
	m_flTimeToCompleteMap = flTime;
}

// we save these stats when the map changes
void CPortalMPStats::SaveStats( CBaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	KeyValues *kvClientRequest = new KeyValues( "write_stats" );
	kvClientRequest->SetInt( "GAME.stat_player_steps", m_rgPlayerSteps[ iIndex ] );
	kvClientRequest->SetInt( "GAME.stat_portals_placed", m_rgPortalsPlaced[ iIndex ] );
	kvClientRequest->SetInt( "GAME.stat_portals_traveled", m_rgPortalsTraveled[ iIndex ] );

	engine->ClientCommandKeyValues( pPlayer->edict(), kvClientRequest );
}

// we save these stats when the map is marked as complete (lost if disconnected or return to hub, etc)
void CPortalMPStats::SavePerMapStats( CBaseEntity *pPlayer, const char *pchMapName )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

#if defined( NO_STEAM )
	return;
#else
	if ( !g_pMatchFramework || !g_pMatchFramework->GetMatchSystem() || !g_pMatchFramework->GetMatchSystem()->GetDatacenter() )
	{
		DevMsg( "Can't submit PerMap stats, no MatchFramework available.\n" );
		return;
	}

	//Msg( "Time = %f, Steps = %d, Deaths = %d - x=%f, y=%f, z=%f - Times Waved = %d\n", m_flTimeToCompleteMap, m_nPlayerStepsMap[1], m_nDeathsPerMap[1], m_vecDeathPosInMap[1][0].x, m_vecDeathPosInMap[1][0].y, m_vecDeathPosInMap[1][0].z, m_nTauntsUsedInMap[1][0] );
	
	KeyValues *kvStats = new KeyValues( "gamestat_map" );
	KeyValues::AutoDelete autodelete_kv( kvStats );
	
	kvStats->SetInt( "version", s_nGameStatVersion );
	kvStats->SetUint64( "xuid", engine->GetClientXUID( pPlayer->edict() ) );
	kvStats->SetUint64( "*mac", 0ull ); // this will be filled out with console MAC-address

	kvStats->SetInt( "mapid", GameStat_GetMapNameIndex( pchMapName ) );
	kvStats->SetInt( "game_type", m_nGameType );
	kvStats->SetFloat( "game_time", Plat_FloatTime() - m_fSystemStartTime );
	kvStats->SetInt( "maps_completed", m_nMapsCompleted );

	kvStats->SetInt( "step_num", m_nPlayerStepsMap[ iIndex ] );
	kvStats->SetInt( "prtls_pl", m_nPortalsPlacedMap[ iIndex ] );
	kvStats->SetInt( "prtls_tr", m_nPortalsTraveledMap[ iIndex ] );
	kvStats->SetInt( "d_num", m_nDeathsPerMap[ iIndex ] );

	for( int i=0; i < MIN(m_nDeathsPerMap[iIndex], MAX_COOP_DEATH_VECTOR_STATS); ++i )
	{
		kvStats->SetInt( UTIL_VarArgs( "d_%02d_x", i ), (int)m_vecDeathPosInMap[iIndex][ i ].x );
		kvStats->SetInt( UTIL_VarArgs( "d_%02d_y", i ), (int)m_vecDeathPosInMap[iIndex][ i ].y );
		kvStats->SetInt( UTIL_VarArgs( "d_%02d_z", i ), (int)m_vecDeathPosInMap[iIndex][ i ].z );
	}

	if ( m_nTauntsUsedInMap[iIndex][TAUNT_HIGHFIVE] > 0 )
		kvStats->SetInt( "t_highfive", m_nTauntsUsedInMap[iIndex][TAUNT_HIGHFIVE] );

	if ( m_nTauntsUsedInMap[iIndex][TAUNT_WAVE] > 0 )
		kvStats->SetInt( "t_wave", m_nTauntsUsedInMap[iIndex][TAUNT_WAVE] );

	if ( m_nTauntsUsedInMap[iIndex][TAUNT_RPS] > 0 )
		kvStats->SetInt( "t_rps", m_nTauntsUsedInMap[iIndex][TAUNT_RPS] );

	if ( m_nTauntsUsedInMap[iIndex][TAUNT_LAUGH] > 0 )
		kvStats->SetInt( "t_laugh", m_nTauntsUsedInMap[iIndex][TAUNT_LAUGH] );

	if ( m_nTauntsUsedInMap[iIndex][TAUNT_ROBOTDANCE] > 0 )
		kvStats->SetInt( "t_robotdance", m_nTauntsUsedInMap[iIndex][TAUNT_ROBOTDANCE] );

	if ( m_nTauntsUsedInMap[iIndex][TAUNT_CORETEASE] > 0 )
		kvStats->SetInt( "t_coretease", m_nTauntsUsedInMap[iIndex][TAUNT_CORETEASE] );

	if ( m_nTauntsUsedInMap[iIndex][TAUNT_HUG] > 0 )
		kvStats->SetInt( "t_hug", m_nTauntsUsedInMap[iIndex][TAUNT_HUG] );

	if ( m_nTauntsUsedInMap[iIndex][TAUNT_TRICKFIRE] > 0 )
		kvStats->SetInt( "t_trickfire", m_nTauntsUsedInMap[iIndex][TAUNT_TRICKFIRE] );

	kvStats->SetFloat( "time_complete", m_flTimeToCompleteMap );

	IDatacenterCmdBatch *pBatch = g_pMatchFramework->GetMatchSystem()->GetDatacenter()->CreateCmdBatch();
	pBatch->SetDestroyWhenFinished( true );
	pBatch->SetNumRetriesAllowedPerCmd( s_nGameStatsBatchRetryCount );
	pBatch->SetRetryCmdTimeout( s_flGameStatsBatchRetryTimeout );
	pBatch->AddCommand( kvStats );
#endif
}

void CPortalMPStats::IncrementPlayerSteps( CBaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	m_nPlayerStepsMap[iIndex]++;
	m_rgPlayerSteps.GetForModify( iIndex )++;
}


void CPortalMPStats::IncrementPlayerPortals( CBaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	m_nPortalsPlacedMap[iIndex]++;
	m_rgPortalsPlaced.GetForModify( iIndex )++;
}

void CPortalMPStats::IncrementPlayerPortalsTraveled( CBaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	m_nPortalsTraveledMap[iIndex]++;
	m_rgPortalsTraveled.GetForModify( iIndex )++;
}

void CPortalMPStats::IncrementPlayerDeathsMap( CBaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	int iCurrentDeaths = m_nDeathsPerMap[iIndex];
	if ( iCurrentDeaths < MAX_COOP_DEATH_VECTOR_STATS )
	{
		m_vecDeathPosInMap[iIndex][iCurrentDeaths] = pPlayer->GetAbsOrigin();
	}
	m_nDeathsPerMap[iIndex]++;
}

void CPortalMPStats::IncrementPlayerTauntsUsedMap( CBaseEntity *pPlayer, int nTaunt )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	if ( nTaunt < 0 || nTaunt >= MAX_PORTAL2_COOP_TAUNTS )
		return;

	m_nTauntsUsedInMap[iIndex][nTaunt]++;
}

void CPortalMPStats::TeamTauntSuccess( const char *pchTaunt )
{
	if ( !pchTaunt )
	{
		return;
	}

	if ( !V_stricmp( pchTaunt, "teamhug" ) )
	{
		m_iTeamTaunts_Hug++;
	}
}

int CPortalMPStats::GetIndexFromPlayer( CBaseEntity *pPlayer )
{
	if ( !pPlayer )
	{
		return -1;
	}

	CTeam *pPlayerTeam = pPlayer->GetTeam();
	if ( !pPlayerTeam )
	{
		return -1;
	}

	return pPlayerTeam->GetTeamNumber() - TEAM_RED;
}

void CPortalMPStatsProxy::NotifyNetworkStateChanged()
{
	if ( s_pPortalMPStatsProxy )
	{
		s_pPortalMPStatsProxy->NetworkStateChanged();
	}
}

CPortalMPStatsProxy::CPortalMPStatsProxy( void )
{
	if ( s_pPortalMPStatsProxy == NULL )
	{
		s_pPortalMPStatsProxy = this;
	}
}

CPortalMPStatsProxy::~CPortalMPStatsProxy( void )
{
	if ( s_pPortalMPStatsProxy == this )
	{
		s_pPortalMPStatsProxy = NULL;
	}
}

CPortalMPStatsProxy *CPortalMPStatsProxy::s_pPortalMPStatsProxy = NULL;

void CPortalMPStats::InitializeFromMatchSessionSettings()
{
	m_nGameType = 0;
	m_nGameMode = 0;

#if !defined( NO_STEAM )
	IMatchSession *pIMatchSession = g_pMatchFramework ? g_pMatchFramework->GetMatchSession() : NULL;
	if ( pIMatchSession )
	{
		KeyValues *pFullSettings = pIMatchSession->GetSessionSettings();
		if ( pFullSettings )
		{
			if ( XBX_GetNumGameUsers() > 1 )
				m_nGameType = 1;
			else if ( !Q_stricmp( "lan", pFullSettings->GetString( "system/network" ) ) )
				m_nGameType = 2;
			else if ( !Q_stricmp( "friends", pFullSettings->GetString( "game/type" ) ) )
				m_nGameType = 3;
			else if ( !Q_stricmp( "quickmatch", pFullSettings->GetString( "game/type" ) ) )
				m_nGameType = 4;
		}

		if ( !V_stricmp( "coop", pFullSettings->GetString( "game/mode" ) ) || 
			 !V_stricmp( "coop_challenge", pFullSettings->GetString( "game/mode" ) ) ||
			 !V_stricmp( "coop_community", pFullSettings->GetString( "game/mode" ) ) )
		{
			m_nGameMode = 1;
		}
	}
#endif
}

void CPortalMPStats::OnEvent( KeyValues *pEvent )
{
	char const *szEvent = pEvent->GetName();

	if ( !Q_stricmp( "OnMatchSessionUpdate", szEvent ) )
	{
		char const *szState = pEvent->GetString( "state", "" );
		if ( !Q_stricmp( "ready", szState ) || !Q_stricmp( "updated", szState ) )
		{
			InitializeFromMatchSessionSettings();
		}
	}
}

void CPortalMPStats::FireGameEvent( IGameEvent *event )
{
	const char *type = event->GetName();

	if ( Q_strcmp( "server_pre_shutdown", type ) == 0 )
	{
		if ( g_pPortalMPStats )
		{
			delete g_pPortalMPStats;
			g_pPortalMPStats = NULL;
		}
	}
}

CEG_NOINLINE void CPortalMPStats::InitPortalMPStats( void )
{
	if ( g_pPortalMPStats == NULL )
	{
		g_pPortalMPStats = new CPortalMPStats();
	}

	// Create stats entities
	CreateEntityByName( "portal_mp_stats" );
}

CEG_PROTECT_STATIC_MEMBER_FUNCTION( CPortalMPStats_InitPortalMPStats, CPortalMPStats::InitPortalMPStats );

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )

void CPortalMPStats::SubmitOGSEndOfMapStatsForPlayer( CBasePlayer *pPlayer, const char* pszMapName )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		Assert( 0 );
		return;
	}

	m_MapStats.m_PlayerID = engine->GetClientXUID( pPlayer->edict() );
	V_strncpy( m_MapStats.m_MapName, pszMapName, ARRAYSIZE( m_MapStats.m_MapName ) );
	m_MapStats.m_GameType = m_nGameType;
	m_MapStats.m_GameTime = Plat_FloatTime() - m_fSystemStartTime;
	m_MapStats.m_MapsCompleted = m_nMapsCompleted;
	m_MapStats.m_NumSteps = m_nPlayerStepsMap[ iIndex ];
	m_MapStats.m_NumPortalsPlaced = m_nPortalsPlacedMap[ iIndex ];
	m_MapStats.m_NumPortalsTraveled = m_nPortalsTraveledMap[ iIndex ];
	m_MapStats.m_NumDeaths = m_nDeathsPerMap[ iIndex ];
	m_MapStats.m_TimeToComplete = m_flTimeToCompleteMap;

	AddData();

	ClearOGSPerMapStats();
}

void CPortalMPStats::ClearOGSPerMapStats( void )
{
	memset( &m_MapStats, 0, sizeof( m_MapStats ) );
}

void CPortalMPStats::AddData( void )
{
	KeyValues *pKV = new KeyValues( "basedata" );
	if ( !pKV )
		return;

	const char *pzMapName = gpGlobals->mapname.ToCStr();
	pKV->SetString( "MapID", pzMapName );

	// Add any single object based stats
	SubmitStat( m_MapStats );

	// Perform the actual submission
	SubmitGameStats( pKV );

	pKV->deleteThis();

}

void CPortalMPStats::SubmitGameStats( KeyValues *pKV )
{
	int listCount = s_StatLists->Count();
	for( int i=0; i < listCount; ++i )
	{
		// Create a master key value that has stats everybody should share (map name, session ID, etc)
		(*s_StatLists)[i]->SendData(pKV);
		(*s_StatLists)[i]->Clear();
	}
}

#endif //!defined( _GAMECONSOLE )
