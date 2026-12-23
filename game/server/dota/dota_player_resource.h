//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Entity that propagates general data needed by clients for every player.
//
// $NoKeywords: $
//=============================================================================//

#ifndef DOTA_PLAYER_RESOURCE_H
#define DOTA_PLAYER_RESOURCE_H
#ifdef _WIN32
#pragma once
#endif

#include "shareddefs.h"
#include "player_resource.h"

class CDOTA_PlayerResource : public CPlayerResource
{
	DECLARE_CLASS( CDOTA_PlayerResource, CPlayerResource );
public:
	DECLARE_SERVERCLASS();

	virtual void Spawn( void );
	virtual void UpdatePlayerData( void );

	void SetSelectedHero( int iIndex, const char *pName );
	bool IsHeroSelected( const char *pHeroname );

	void SetPlayerTeamSlot( int iIndex, int iSlot );

protected:

	CNetworkArray( string_t, m_iszSelectedHero, MAX_PLAYERS+1 );
	CNetworkArray( int, m_iPlayerTeamSlot, MAX_PLAYERS+1 );
	CNetworkArray( int, m_iKills, MAX_PLAYERS+1 );
	CNetworkArray( int, m_iDeaths, MAX_PLAYERS+1 );
	CNetworkArray( int, m_iAssists, MAX_PLAYERS+1 );
	CNetworkArray( int, m_iGold, MAX_PLAYERS+1 );
	CNetworkArray( int, m_iLevel, MAX_PLAYERS+1 );
	CNetworkArray( int, m_iRespawnSeconds, MAX_PLAYERS+1 );

};

extern CDOTA_PlayerResource *g_pDOTAPlayerResource;

#endif // DOTA_PLAYER_RESOURCE_H
