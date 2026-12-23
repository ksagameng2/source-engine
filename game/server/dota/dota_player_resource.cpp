//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Entity that propagates general data needed by clients for every player.
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "player.h"
#include "dota_player_resource.h"
#include "dota_player.h"
#include <coordsize.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Datatable
IMPLEMENT_SERVERCLASS_ST(CDOTA_PlayerResource, DT_DOTA_PlayerResource )
	SendPropArray3( SENDINFO_ARRAY3( m_iszSelectedHero ), SendPropStringT( SENDINFO_ARRAY( m_iszSelectedHero ) ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_iPlayerTeamSlot ), SendPropInt( SENDINFO_ARRAY( m_iPlayerTeamSlot ) ) ),
	SendPropArray3( SENDINFO_ARRAY3(m_iKills), SendPropInt( SENDINFO_ARRAY(m_iKills), 16 ) ),
	SendPropArray3( SENDINFO_ARRAY3(m_iDeaths), SendPropInt( SENDINFO_ARRAY(m_iDeaths), 12 ) ),
	SendPropArray3( SENDINFO_ARRAY3(m_iAssists), SendPropInt( SENDINFO_ARRAY(m_iAssists), 16 ) ),
	SendPropArray3( SENDINFO_ARRAY3(m_iGold), SendPropInt( SENDINFO_ARRAY(m_iGold), 16, SPROP_UNSIGNED ) ),
	SendPropArray3( SENDINFO_ARRAY3(m_iLevel), SendPropInt( SENDINFO_ARRAY(m_iLevel), 8, SPROP_UNSIGNED ) ),
	SendPropArray3( SENDINFO_ARRAY3(m_iRespawnSeconds), SendPropInt( SENDINFO_ARRAY(m_iRespawnSeconds), 16 ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( dota_player_manager, CDOTA_PlayerResource );

CDOTA_PlayerResource *g_pDOTAPlayerResource;

void CDOTA_PlayerResource::Spawn( void )
{
	BaseClass::Spawn();

	for ( int i=0; i < MAX_PLAYERS+1; i++ )
	{
		m_iPlayerTeamSlot.Set( i, 0 );
		m_iKills.Set( i, 0 );
		m_iDeaths.Set( i, 0 );
		m_iAssists.Set( i, 0 );
		m_iGold.Set( i, 0 );
		m_iLevel.Set( i, 0 );
		m_iRespawnSeconds.Set( i, 0 );
	}
}

void CDOTA_PlayerResource::UpdatePlayerData( void )
{
	BaseClass::UpdatePlayerData();

	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		Assert( i < MAX_PLAYERS );

		CBasePlayer *pPlayer = (CBasePlayer*)UTIL_PlayerByIndex( i );
		if ( pPlayer && pPlayer->IsConnected() )
		{
			CDOTAPlayer *pDOTAPlayer = ToDOTAPlayer( pPlayer );
			if ( pDOTAPlayer )
			{
				CDOTA_BaseNPC_Hero *pHero = pDOTAPlayer->GetAssignedHero();
				if ( pHero )
				{
					m_iKills.Set(i, pHero->GetKills() );
					m_iDeaths.Set(i, pHero->GetDeaths() );
					m_iAssists.Set(i, pHero->GetAssists() );
					m_iGold.Set(i, pDOTAPlayer->GetGoldInPurse() );
					m_iLevel.Set(i, pHero->GetLevel() );
					m_iRespawnSeconds.Set(i, pHero->IsAlive() ? 0 : (int)pHero->GetTimeUntilRespawn() );
				}
			}
		}
	}
}

void CDOTA_PlayerResource::SetSelectedHero( int iIndex, const char *pName )
{
	m_iszSelectedHero.Set( iIndex, AllocPooledString( pName ) );
}

bool CDOTA_PlayerResource::IsHeroSelected( const char *pHeroname )
{
	char filename[ 512 ];
	Q_StripExtension( pHeroname, filename, sizeof( filename ) );

	for( int i = 1; i < MAX_PLAYERS + 1; i++ )
	{
		if ( FStrEq( STRING( m_iszSelectedHero[i] ), filename ) )
			return true;
	}

	return false;
}

void CDOTA_PlayerResource::SetPlayerTeamSlot( int iIndex, int iSlot )
{
	m_iPlayerTeamSlot.Set( iIndex, iSlot );
}