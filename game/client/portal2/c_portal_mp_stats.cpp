//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Tracks stats for use in game
//
//=============================================================================//

#include "cbase.h"
#include "c_portal_mp_stats.h"
#include "fmtstr.h"
#include "c_team.h"
#include "portal_mp_gamerules.h"

#include "matchmaking/imatchframework.h"
#include "matchmaking/mm_helpers.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_NETWORK_TABLE_NOBASE( C_PortalMPStats, DT_Portal_MP_Stats )
	RecvPropArray3( RECVINFO_ARRAY( m_rgPlayerSteps ), RecvPropInt( RECVINFO( m_rgPlayerSteps[0] ) ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_rgPortalsPlaced ), RecvPropInt( RECVINFO( m_rgPortalsPlaced[0] ) ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_rgPortalsTraveled ), RecvPropInt( RECVINFO( m_rgPortalsTraveled[0] ) ) ),
	RecvPropInt( RECVINFO( m_iTeamTaunts_Hug ) ),
END_NETWORK_TABLE()

IMPLEMENT_CLIENTCLASS( C_PortalMPStatsProxy, DT_PortalMPStatsProxy, CPortalMPStatsProxy )
//LINK_ENTITY_TO_CLASS( portal_mp_stats, C_PortalMPStatsProxy ); // try this

static C_PortalMPStats *g_pPortalMPClientStats = NULL;
C_PortalMPStats* GetPortalMPStats( void )
{
	if( g_pPortalMPClientStats == NULL )
	{
		g_pPortalMPClientStats = new C_PortalMPStats();
	}
	return g_pPortalMPClientStats;
}

void RecvProxy_PortalMPStats( const RecvProp *pProp, void **pOut, void *pData, int objectID )
{
	C_PortalMPStats *pRules = GetPortalMPStats();
	Assert( pRules );
	*pOut = pRules;
}

BEGIN_RECV_TABLE( C_PortalMPStatsProxy, DT_PortalMPStatsProxy )
RecvPropDataTable( "portalmp_stats_data", 0, 0, &REFERENCE_RECV_TABLE( DT_Portal_MP_Stats ), RecvProxy_PortalMPStats )
END_RECV_TABLE()

C_PortalMPStats::C_PortalMPStats( void )
{
	g_pPortalMPClientStats = this;
}

C_PortalMPStats::~C_PortalMPStats( void )
{
	g_pPortalMPClientStats = NULL;
}

void C_PortalMPStats::RefreshStats( IPlayerLocal *pPlayer, C_BaseEntity *pLocalPlayer )
{
#if !defined( NO_STEAM )
	if ( !pPlayer )
		return;

	int iIndex = GetIndexFromPlayer( pLocalPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	TitleDataFieldsDescription_t const *fields = g_pMatchFramework->GetMatchTitle()->DescribeTitleDataStorage();

	int nSteps = 0;
	int nPortalsPlaced = 0;
	int nPortalsTraveled = 0;

	TitleDataFieldsDescription_t const *fdKey = TitleDataFieldsDescriptionFindByString( fields, "GAME.stat_player_steps" );
	if ( !fdKey )
	{
		Warning( "C_GameInstructor::ReadSaveData failed to read GAME.stat_player_steps\n" );
	}
	else
	{
		nSteps = TitleDataFieldsDescriptionGetValue<int>( fdKey, pPlayer );
	}

	fdKey = TitleDataFieldsDescriptionFindByString( fields, "GAME.stat_portals_placed" );
	if ( !fdKey )
	{
		Warning( "C_GameInstructor::ReadSaveData failed to read GAME.stat_portals_placed\n" );
	}
	else
	{
		nPortalsPlaced = TitleDataFieldsDescriptionGetValue<int>( fdKey, pPlayer );
	}

	fdKey = TitleDataFieldsDescriptionFindByString( fields, "GAME.stat_portals_traveled" );
	if ( !fdKey )
	{
		Warning( "C_GameInstructor::ReadSaveData failed to read GAME.stat_portals_traveled\n" );
	}
	else
	{
		nPortalsTraveled = TitleDataFieldsDescriptionGetValue<int>( fdKey, pPlayer );
	}

	char szCommand[ 64 ];
	V_snprintf( szCommand, sizeof( szCommand ), "mp_stats_data %i %i %i %i", iIndex, nSteps, nPortalsPlaced, nPortalsTraveled );
	engine->ClientCmd( szCommand );
#endif
}

int C_PortalMPStats::GetPlayerSteps( C_BaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return 0;
	}
	return m_rgPlayerSteps.Get( iIndex );
}

int C_PortalMPStats::GetPlayerPortalsPlaced( C_BaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return 0;
	}
	return m_rgPortalsPlaced.Get( iIndex );
}

int C_PortalMPStats::GetPlayerPortalsTraveled( C_BaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return 0;
	}
	return m_rgPortalsTraveled.Get( iIndex );
}

int C_PortalMPStats::GetTeamTaunts_TeamHug( void )
{
	return m_iTeamTaunts_Hug;
}

int C_PortalMPStats::GetIndexFromPlayer( C_BaseEntity *pPlayer )
{
	if ( !pPlayer )
	{
		return -1;
	}

	C_Team *pPlayerTeam = pPlayer->GetTeam();
	if ( !pPlayerTeam )
	{
		return -1;
	}

	return pPlayerTeam->GetTeamNumber() - TEAM_RED;
}


C_PortalMPStatsProxy::C_PortalMPStatsProxy( void )
{
	GetPortalMPStats();
	s_pPortalMPStatsProxy = this;
}

void C_PortalMPStatsProxy::NotifyNetworkStateChanged()
{
	if ( s_pPortalMPStatsProxy )
	{
		s_pPortalMPStatsProxy->NetworkStateChanged();
	}
}

C_PortalMPStatsProxy *C_PortalMPStatsProxy::s_pPortalMPStatsProxy = NULL;

C_PortalMPStatsProxy::~C_PortalMPStatsProxy( void )
{
	if ( s_pPortalMPStatsProxy == this )
	{
		s_pPortalMPStatsProxy = NULL;
	}

	if( g_pPortalMPClientStats )
	{
		delete g_pPortalMPClientStats;
		g_pPortalMPClientStats = NULL;
	}
}
