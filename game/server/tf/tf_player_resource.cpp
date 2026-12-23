//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: TF's custom CPlayerResource
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "tf_player.h"
#include "player_resource.h"
#include "tf_player_resource.h"
#include "tf_gamestats.h"
#include "tf_gamerules.h"
#include <coordsize.h>

// Datatable
IMPLEMENT_SERVERCLASS_ST( CTFPlayerResource, DT_TFPlayerResource )
	SendPropArray3( SENDINFO_ARRAY3( m_iTotalScore ), SendPropInt( SENDINFO_ARRAY( m_iTotalScore ), 12, SPROP_UNSIGNED ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_iMaxHealth ), SendPropInt( SENDINFO_ARRAY( m_iMaxHealth ), 10, SPROP_UNSIGNED ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_iPlayerClass ), SendPropInt( SENDINFO_ARRAY( m_iPlayerClass ), 5, SPROP_UNSIGNED ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( tf_player_manager, CTFPlayerResource );

CTFPlayerResource::CTFPlayerResource( void )
{
	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFPlayerResource::UpdatePlayerData( void )
{
	int i;

	BaseClass::UpdatePlayerData();

	for ( i = 1 ; i <= gpGlobals->maxClients; i++ )
	{
		CTFPlayer *pPlayer = (CTFPlayer*)UTIL_PlayerByIndex( i );
		
		if ( pPlayer && pPlayer->IsConnected() )
		{			
			PlayerStats_t *pPlayerStats = CTF_GameStats.FindPlayerStats( pPlayer );
			if ( pPlayerStats ) 
			{
				localplayerscoring_t *pData = pPlayer->m_Shared.GetScoringData();

				pData->m_iTeleports = pPlayerStats->statsAccumulated.m_iStat[TFSTAT_TELEPORTS];
				int iHealthPointsHealed = (int) pPlayerStats->statsAccumulated.m_iStat[TFSTAT_HEALING];
				// send updated healing data every 10 health points, and round off what we send to nearest
				// 10 points
				int iHealPointsDelta = abs( iHealthPointsHealed - pData->m_iHealPoints );
				if ( iHealPointsDelta > 10 )
				{
					pData->m_iHealPoints = ( iHealthPointsHealed / 10 ) * 10;
				}
				pData->m_iInvulns = pPlayerStats->statsAccumulated.m_iStat[TFSTAT_INVULNS];
				pData->m_iKillAssists = pPlayerStats->statsAccumulated.m_iStat[TFSTAT_KILLASSISTS];
				pData->m_iCaptures = pPlayerStats->statsAccumulated.m_iStat[TFSTAT_CAPTURES];
				pData->m_iDefenses = pPlayerStats->statsAccumulated.m_iStat[TFSTAT_DEFENSES];
				pData->m_iDominations = pPlayerStats->statsAccumulated.m_iStat[TFSTAT_DOMINATIONS];
				pData->m_iRevenge = pPlayerStats->statsAccumulated.m_iStat[TFSTAT_REVENGE];
				pData->m_iBuildingsDestroyed = pPlayerStats->statsAccumulated.m_iStat[TFSTAT_BUILDINGSDESTROYED];
				pData->m_iHeadshots = pPlayerStats->statsAccumulated.m_iStat[TFSTAT_HEADSHOTS];
				pData->m_iBackstabs = pPlayerStats->statsAccumulated.m_iStat[TFSTAT_BACKSTABS];
			}					

			m_iMaxHealth.Set( i, pPlayer->GetMaxHealth() );
			m_iPlayerClass.Set( i, pPlayer->GetPlayerClass()->GetClassIndex() );

			int iTotalScore = CTFGameRules::CalcPlayerScore( &pPlayerStats->statsAccumulated );

			m_iTotalScore.Set( i, iTotalScore );
		}
	}
}

void CTFPlayerResource::Spawn( void )
{
	int i;

	for ( i = 0; i < MAX_PLAYERS + 1; i++ )
	{
		m_iTotalScore.Set( i, 0 );
		m_iMaxHealth.Set( i, TF_HEALTH_UNDEFINED );
		m_iPlayerClass.Set( i, TF_CLASS_UNDEFINED );
	}

	BaseClass::Spawn();
}

//-----------------------------------------------------------------------------
// Purpose: Gets a value from an array member
//-----------------------------------------------------------------------------
int CTFPlayerResource::GetTotalScore( int iIndex )
{
	CTFPlayer *pPlayer = (CTFPlayer*)UTIL_PlayerByIndex( iIndex );

	if ( pPlayer && pPlayer->IsConnected() )
	{	
		return m_iTotalScore[iIndex];
	}

	return 0;
}
