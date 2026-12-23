//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Tracks stats for use in game
//
//=============================================================================//

#ifndef C_PORTAL_MP_STATS_H
#define C_PORTAL_MP_STATS_H


#include "igamesystem.h"
#include "c_baseentity.h"


#define MAX_COOP_PLAYER_STATS 2


class IPlayerLocal;


class C_PortalMPStatsProxy : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_PortalMPStatsProxy, C_BaseEntity );
	DECLARE_NETWORKCLASS();

	C_PortalMPStatsProxy( void );
	~C_PortalMPStatsProxy( void );

	// CPortalMPStats chains its NetworkStateChanged calls to here, since this
	// is the actual entity that will send the data.
	static void NotifyNetworkStateChanged();

private:

	static C_PortalMPStatsProxy *s_pPortalMPStatsProxy;
};


class C_PortalMPStats : public CAutoGameSystem
{
public:
	DECLARE_CLASS_GAMEROOT( C_PortalMPStats, CAutoGameSystem );
	DECLARE_CLIENTCLASS_NOBASE();

	C_PortalMPStats( void );
	~C_PortalMPStats( void );

	void RefreshStats( IPlayerLocal *pPlayer, C_BaseEntity *pLocalPlayer );

	int GetPlayerSteps( C_BaseEntity *pPlayer );
	int GetPlayerPortalsPlaced( C_BaseEntity *pPlayer );
	int GetPlayerPortalsTraveled( C_BaseEntity *pPlayer );

	int GetTeamTaunts_TeamHug( void );

	// This function is here for our CNetworkVars.
	inline void NetworkStateChanged()
	{
		// Forward the call to the entity that will send the data.
		C_PortalMPStatsProxy::NotifyNetworkStateChanged();
	}

	inline void NetworkStateChanged( void *pVar )
	{
		// Forward the call to the entity that will send the data.
		C_PortalMPStatsProxy::NotifyNetworkStateChanged();
	}

private:

	int GetIndexFromPlayer( C_BaseEntity *pPlayer );

private:
	// Stats per player
	CNetworkArray( int, m_rgPlayerSteps, MAX_COOP_PLAYER_STATS );
	CNetworkArray( int, m_rgPortalsPlaced, MAX_COOP_PLAYER_STATS );
	CNetworkArray( int, m_rgPortalsTraveled, MAX_COOP_PLAYER_STATS );

	// Stats for the team
	CNetworkVar( int, m_iTeamTaunts_Hug );
};

typedef C_PortalMPStats CPortalMPStats;

CPortalMPStats* GetPortalMPStats( void );

#endif // #ifndef C_PORTAL_MP_STATS_H