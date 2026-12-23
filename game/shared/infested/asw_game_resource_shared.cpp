#include "cbase.h"
#include "asw_marine_skills.h"
#include "collisionutils.h"
#ifdef CLIENT_DLL
	#include "c_asw_game_resource.h"
	#include "c_asw_marine_resource.h"
	#include "c_asw_marine.h"
	#include "c_playerresource.h"
	#include "c_asw_player.h"
	#include "c_asw_objective.h"
	#define CASW_Objective C_ASW_Objective
	#include "engine/ivdebugoverlay.h"
#else
	#include "asw_marine_resource.h"
	#include "asw_marine.h"
	#include "asw_game_resource.h"
	#include "asw_objective.h"
	#include "player_resource.h"
	#include "asw_player.h"
#endif

#include "asw_marine_profile.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
extern ConVar asw_debug_clientside_avoidance;
#endif

bool CASW_Game_Resource::AreThereOtherPlayers( int iPlayerEntIndex )
{
	// drop it down one since player ent indices start at 1, instead of 0
	iPlayerEntIndex--;

	for ( int i = 0; i < ASW_MAX_READY_PLAYERS; i++ )
	{
#ifdef CLIENT_DLL
		if ( g_PR->IsConnected( i + 1 ) && i != iPlayerEntIndex )
		{
			return true;
		}
#else
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i + 1 );

		// if they're not connected, skip them
		if (!pPlayer || !pPlayer->IsConnected())
		{
			continue;
		}

		// if they're not ready and not the leader checking
		if ( i != iPlayerEntIndex )
		{
			return true;
		}
#endif
	}

	return false;
}

bool CASW_Game_Resource::AreAllPlayersReady()
{
	for (int i=0;i<ASW_MAX_READY_PLAYERS;i++)
	{
		// found a connected player who isn't ready?
#ifdef CLIENT_DLL
		if ( g_PR->IsConnected(i+1) && !m_bPlayerReady[i] )
			return false;
#else
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i + 1 );
		// if they're not connected, skip them
		if ( !pPlayer || !pPlayer->IsConnected() )
		{
			continue;
		}

		// if they're not ready and not the leader checking
		if ( !m_bPlayerReady[i] )
		{
			return false;
		}
#endif
	}
	return true;
}

bool CASW_Game_Resource::AreAllOtherPlayersReady(int iPlayerEntIndex)
{
	// drop it down one since player ent indices start at 1, instead of 0
	iPlayerEntIndex--;

	for (int i=0;i<ASW_MAX_READY_PLAYERS;i++)
	{
		// found a connected player who isn't ready?
#ifdef CLIENT_DLL
		if (g_PR->IsConnected(i+1) && !m_bPlayerReady[i] && i!=iPlayerEntIndex)
			return false;
#else
		CBasePlayer *pPlayer = UTIL_PlayerByIndex(i + 1);
		// if they're not connected, skip them
		if (!pPlayer || !pPlayer->IsConnected())
		{
			continue;
		}

		// if they're not ready and not the leader checking
		if (!m_bPlayerReady[i] && i!=iPlayerEntIndex)
		{
			return false;
		}
#endif
	}
	return true;
}

bool CASW_Game_Resource::IsPlayerReady(CASW_Player *pPlayer)
{
	if (!pPlayer)
		return false;

	int i = pPlayer->entindex() -1 ;
	if (i<0 || i>ASW_MAX_READY_PLAYERS-1)
		return false;

	return m_bPlayerReady[i];
}

bool CASW_Game_Resource::IsPlayerReady(int iPlayerEntIndex)
{
	int i = iPlayerEntIndex -1 ;
	if (i<0 || i>ASW_MAX_READY_PLAYERS-1)
		return false;

	return m_bPlayerReady[i];
}

int CASW_Game_Resource::CountAllAliveMarines( void )
{
	int m = GetMaxMarineResources();
	int iMarines = 0;
	for ( int i = 0; i < m; i++ )
	{
		CASW_Marine_Resource *pMR = GetMarineResource( i );
		if ( !pMR )
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if ( !pMarine )
			continue;

		if ( pMR->GetHealthPercent() > 0 && pMarine->IsAlive() )
		{
			iMarines++;
		}
	}
	return iMarines;
}

int CASW_Game_Resource::CountAllMarinesAliveOrDead( void )
{
	int m = GetMaxMarineResources();
	int iMarines = 0;
	for ( int i = 0; i < m; i++ )
	{
		CASW_Marine_Resource *pMR = GetMarineResource( i );
		if ( pMR )
		{
			iMarines++;
		}
	}
	return iMarines;
}

// uses the marine list to quickly find all marines within a box
int CASW_Game_Resource::EnumerateMarinesInBox(Vector &mins, Vector &maxs)
{
	m_iNumEnumeratedMarines = 0;
	for (int i=0;i<GetMaxMarineResources();i++)
	{
		CASW_Marine_Resource *pMR = GetMarineResource(i);
		if (!pMR)
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if (!pMarine)
			continue;

#ifdef CLIENT_DLL
		if (asw_debug_clientside_avoidance.GetBool())
		{
			Vector mid = (pMarine->WorldAlignMins() + pMarine->WorldAlignMaxs()) / 2.0f;
			Vector omin = pMarine->WorldAlignMins() - mid;
			Vector omax = pMarine->WorldAlignMaxs() - mid;
			debugoverlay->AddBoxOverlay( mid, omin, omax, vec3_angle, 0, 0, 255, true, 0 );
		}
#endif

		Vector omins = pMarine->WorldAlignMins() + pMarine->GetAbsOrigin();
		Vector omaxs = pMarine->WorldAlignMaxs() + pMarine->GetAbsOrigin();
		if (IsBoxIntersectingBox(mins, maxs, omins, omaxs))
		{
			m_pEnumeratedMarines[m_iNumEnumeratedMarines] = pMR->GetMarineEntity();
			m_iNumEnumeratedMarines++;
			if (m_iNumEnumeratedMarines >=12)
				break;
		}
	}
	return m_iNumEnumeratedMarines;
}

CASW_Marine * CASW_Game_Resource::EnumeratedMarine(int i)
{
	if (i<0 || i>=m_iNumEnumeratedMarines)
		return NULL;

	return m_pEnumeratedMarines[i];
}

// returns true if at least one marine has been selected
bool CASW_Game_Resource::AtLeastOneMarine()
{
	int m = GetMaxMarineResources();
	for (int i=0;i<m;i++)
	{
		if (GetMarineResource(i))
		{				
			return true;
		}
	}
	return false;
}

// returns how many marines this player has selected
int CASW_Game_Resource::GetNumMarines(CASW_Player *pPlayer, bool bAliveOnly)
{
	int m = GetMaxMarineResources();
	int iMarines = 0;
	for (int i=0;i<m;i++)
	{
		if ( GetMarineResource(i) && ( pPlayer == NULL || GetMarineResource(i)->GetCommander() == pPlayer ) )
		{
			if (!bAliveOnly || GetMarineResource(i)->GetHealthPercent() > 0)
				iMarines++;
		}
	}
	return iMarines;
}

CASW_Marine_Resource* CASW_Game_Resource::GetFirstMarineResourceForPlayer( CASW_Player *pPlayer )
{
	for ( int i=0; i < GetMaxMarineResources(); i++ )
	{
		CASW_Marine_Resource *pMR = GetMarineResource(i);
		if (!pMR)
			continue;

		if ( pMR->GetCommander() == pPlayer )
			return pMR;
	}
	return NULL;
}

int CASW_Game_Resource::GetMarineResourceIndex( CASW_Marine_Resource *pMR )
{
	if ( !pMR )
		return -1; 

	for ( int i=0; i < GetMaxMarineResources(); i++ )
	{
		if ( pMR == GetMarineResource( i ) )
			return i;
	}
	return -1;
}

CASW_Objective* CASW_Game_Resource::GetObjective( int i )
{
	if ( i < 0 || i >= ASW_MAX_OBJECTIVES )
		return NULL;

	return static_cast<CASW_Objective*>( m_Objectives.Get( i ).Get() );
}

CASW_Marine_Resource* CASW_Game_Resource::GetMarineResource( int i )
{
	if ( i < 0 || i >= ASW_MAX_MARINE_RESOURCES )
		return NULL;

	return static_cast<CASW_Marine_Resource*>( m_MarineResources.Get( i ).Get() );
}

CASW_Marine_Profile* CASW_Game_Resource::GetMarineProfile( int iMarineResourceIndex )
{
	CASW_Marine_Resource* pMR = GetMarineResource( iMarineResourceIndex );
	if ( !pMR )
		return NULL;

	return pMR->GetProfile();
}


CASW_Marine_Resource* CASW_Game_Resource::GetMarineResourceFromProfile( CASW_Marine_Profile *pProfile )
{
	for ( int i=0; i < GetMaxMarineResources(); i++ )
	{
		CASW_Marine_Resource *pMR = GetMarineResource(i);
		if ( pMR && pMR->GetProfile() == pProfile )
			return pMR;
	}
	return NULL;
}