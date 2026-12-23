//========= Copyright (c) Valve LLC, All rights reserved. ============
//
//=============================================================================

#include "cbase.h"
#include <vgui/ILocalize.h>
#include "dota_bot.h"
#include "dota_bot_commander.h"
#include "dota_npc_hero.h"
#include "dota_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar dota_commander_debug( "dota_commander_debug", "0", FCVAR_CHEAT );

const char pszLaneStartNames[6][64] = 
{
	"lane_top_pathcorner_goodguys_1",
	"lane_mid_pathcorner_goodguys_1",
	"lane_bot_pathcorner_goodguys_1",
	"lane_top_pathcorner_badguys_1",
	"lane_mid_pathcorner_badguys_1",
	"lane_bot_pathcorner_badguys_1"
};

const char *GetLaneStartNodeName( int iLane, int iTeam )
{
	if ( iLane == DOTA_LANE_NONE )
		return "";

	return pszLaneStartNames[ iLane - DOTA_LANE_TOP + (  iTeam == DOTA_TEAM_GOODGUYS ? 0 : 3 ) ];
}

//=============================================================================

static CBasePlayer *s_debugPlayer = NULL;

void AddDebugTextLine( float x, float y, int iLine, const char *text, int r, int g, int b, int a, float deltaT )
{
	UTIL_LogPrintf( "%3.2f: Commander debug: %s.\n", gpGlobals->curtime, text );

	if ( s_debugPlayer )
	{
		UTIL_MessageText( s_debugPlayer, text );
	}
	else
	{
		NDebugOverlay::ScreenText( x, y  + iLine * 0.012f , text, r, g, b, a, deltaT );
	}
}

//-----------------------------------------------------------------------------

CON_COMMAND_F( dota_commander_report, "Prints a snapshot of the commander's state", FCVAR_CHEAT )
{
	s_debugPlayer = UTIL_GetCommandClient();
	if ( s_debugPlayer )
	{
		DOTAPlayerCommanderSystem()->DrawDebug();
	}
	s_debugPlayer = NULL;
}


//=============================================================================

static CDOTA_PlayerCommander g_DOTAPlayerCommander;

CDOTA_PlayerCommander *DOTAPlayerCommanderSystem()
{
	return &g_DOTAPlayerCommander;
}

//=============================================================================

bool CDOTA_PlayerCommander::Init()
{
	m_GoodGuys.Init( DOTA_TEAM_GOODGUYS );
	m_BadGuys.Init( DOTA_TEAM_BADGUYS );

	return true;
}

//-----------------------------------------------------------------------------

void CDOTA_PlayerCommander::Shutdown()
{
	m_GoodGuys.Shutdown();
	m_BadGuys.Shutdown();
}

//-----------------------------------------------------------------------------

void CDOTA_PlayerCommander::LevelShutdownPreEntity()
{
	m_GoodGuys.LevelShutdownPreEntity();
	m_BadGuys.LevelShutdownPreEntity();
}

//-----------------------------------------------------------------------------

void CDOTA_PlayerCommander::LevelInitPostEntity()
{
	m_GoodGuys.LevelInitPostEntity();
	m_BadGuys.LevelInitPostEntity();
}

//-----------------------------------------------------------------------------

void CDOTA_PlayerCommander::FrameUpdatePreEntityThink()
{
	if ( dota_commander_debug.GetBool() )
	{
		DrawDebug();
	}

	m_GoodGuys.Think();
	m_BadGuys.Think();
}

//-----------------------------------------------------------------------------

static const char pszLaneStrings[DOTA_LANE_MAX][64] = 
{
	"None",
	"Top",
	"Middle",
	"Bottom",
};

void CDOTA_PlayerCommander::DrawDebug()
{
	int iLine = 6;

	AddDebugTextLine( 0.01f, 0.01f, iLine++, "GOOD GUYS\n", 255, 255, 255, 255, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	m_GoodGuys.DrawDebug( &iLine );
	AddDebugTextLine( 0.01f, 0.01f, iLine++, "\n", 255, 255, 255, 255, NDEBUG_PERSIST_TILL_NEXT_SERVER );

	AddDebugTextLine( 0.01f, 0.01f, iLine++, "BAD GUYS\n", 255, 255, 255, 255, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	m_BadGuys.DrawDebug( &iLine );
	AddDebugTextLine( 0.01f, 0.01f, iLine++, "\n", 255, 255, 255, 255, NDEBUG_PERSIST_TILL_NEXT_SERVER );

	for ( int i = 0; i < 6; i++ )
	{
		CBaseEntity *pNode = gEntList.FindEntityByName( NULL, pszLaneStartNames[i] );
		CBaseEntity *pNextNode = pNode ? pNode->GetNextTarget() : NULL;

		while ( pNode && pNextNode && ( pNode != pNextNode ) )
		{
			NDebugOverlay::Line( pNode->GetAbsOrigin(), pNextNode->GetAbsOrigin(), 255, 0, 0, true, NDEBUG_PERSIST_TILL_NEXT_SERVER );

			pNode = pNextNode;
			pNextNode = pNode->GetNextTarget();
		}
	}

}

//-----------------------------------------------------------------------------

void CDOTA_PlayerCommander::RegisterPlayer( CDOTAPlayer *pPlayer )
{
	CDOTA_TeamCommander *pTeamCommander = NULL;
	
	if ( pPlayer->GetAssignedHero()->GetTeamNumber() == DOTA_TEAM_GOODGUYS )
		pTeamCommander = &m_GoodGuys;

	if ( pPlayer->GetAssignedHero()->GetTeamNumber() == DOTA_TEAM_BADGUYS )
		pTeamCommander = &m_BadGuys;

	IDOTA_Hero_State *pHeroState = NULL;
	if ( pPlayer->IsFakeClient() )
		pHeroState = new CDOTA_Bot( pPlayer, pTeamCommander );
	else
		pHeroState = new CDOTA_Human( pPlayer, pTeamCommander );

	pTeamCommander->RegisterHero( pHeroState );
}

//=============================================================================

void CDOTA_TeamCommander::Init( int iTeam )
{
	m_iTeam = iTeam;
}

//-----------------------------------------------------------------------------

void CDOTA_TeamCommander::Shutdown()
{
	for ( int i = 0; i < m_HeroList.Count(); i++ )
	{
		delete m_HeroList[i];
	}

	m_HeroList.RemoveAll();
}

//-----------------------------------------------------------------------------

void CDOTA_TeamCommander::LevelShutdownPreEntity()
{
	for ( int i = 0; i < m_HeroList.Count(); i++ )
	{
		delete m_HeroList[i];
	}
	m_HeroList.RemoveAll();
}

//-----------------------------------------------------------------------------

void CDOTA_TeamCommander::LevelInitPostEntity()
{
	for ( int i = DOTA_LANE_TOP; i <= DOTA_LANE_BOTTOM; i++ )
	{
		// Find the total length of the lane @TODO: This should be cached off since it's static.
		CBaseEntity *pNode = gEntList.FindEntityByName( NULL, GetLaneStartNodeName( i, m_iTeam ) );
		CBaseEntity *pNextNode = pNode ? pNode->GetNextTarget() : NULL;

		float fTotalLaneLength = 0.0f;

		while ( pNode && pNextNode && ( pNode != pNextNode ) )
		{
			fTotalLaneLength += ( pNextNode->GetAbsOrigin() - pNode->GetAbsOrigin() ).Length2D();

			pNode = pNextNode;
			pNextNode = pNode->GetNextTarget();
		}

		m_LaneLengths[ i ] = fTotalLaneLength;
	}
}

//-----------------------------------------------------------------------------

void CDOTA_TeamCommander::RegisterHero( IDOTA_Hero_State *pHeroState )
{
	UnregisterHero( pHeroState->GetHero() );

	m_HeroList.AddToTail( pHeroState );
}

//-----------------------------------------------------------------------------

void CDOTA_TeamCommander::UnregisterHero( CDOTA_BaseNPC_Hero *pHero )
{
	for ( int i = 0; i < m_HeroList.Count(); i++ )
	{
		if ( m_HeroList[i]->GetHero() == pHero )
		{
			delete m_HeroList[i];
			m_HeroList.Remove( i );
			return;
		}
	}
}

//-----------------------------------------------------------------------------

void CDOTA_TeamCommander::Think()
{
	VPROF_BUDGET( "CDOTA_TeamCommander::Think", "DOTA::AI" );

	// Only bother doing the think if we have any bot players
	bool bAnyBots = false;
	for ( int i = 0; i < GetNumHeroes(); i++ )
	{
		if ( !GetHeroState( i )->IsHuman() )
		{
			bAnyBots = true;
			break;
		}
	}
	if ( !bAnyBots )
		return;

	// Evaluate our lane assignments

	// @TODO: Right now this just tries to even out lane assignments, it will need
	// to become much smarter in the future:
	// - Pair up appropriate heroes
	// - Understand a lane push
	// - Determine who's a good soloer
	// - Handle trips back to the fountain by other bots
	
	for ( int i = 0; i < GetNumHeroes(); i++ )
	{
		if ( GetHeroState( i )->IsHuman() )
			continue;

		IDOTA_Hero_State *pHeroState = GetHeroState( i );
		DOTA_LANE prevAssignment = pHeroState->GetLaneAssignment();

		// If we're assigned to an overpopulated lane, clear our assignment
		if ( m_LaneAssignments[ pHeroState->GetLaneAssignment() ].Count() >= 2 )
		{
			pHeroState->SetLaneAssignment( DOTA_LANE_NONE );
		}

		// If we're not assigned a lane...
		if ( pHeroState->GetLaneAssignment() == DOTA_LANE_NONE )
		{
			// See if there are lanes with no one assigned to them
			for ( int j = DOTA_LANE_TOP; j <= DOTA_LANE_BOTTOM; j++ )
			{
				if ( m_LaneAssignments[ j ].Count() == 0 )
				{
					pHeroState->SetLaneAssignment( (DOTA_LANE)j );
					break;
				}
			}
		}
	
		// If we're still not assigned a lane...
		if ( pHeroState->GetLaneAssignment() == DOTA_LANE_NONE )
		{
			// Assign to the lane we're already in
			pHeroState->SetLaneAssignment( pHeroState->GetCurrentLane() );
		}

		// If we're still not assigned a lane...
		if ( pHeroState->GetLaneAssignment() == DOTA_LANE_NONE )
		{
			// Stick with whatever we were assigned with before
			pHeroState->SetLaneAssignment( prevAssignment );
		}

		// If we're still not assigned a lane...
		if ( pHeroState->GetLaneAssignment() == DOTA_LANE_NONE )
		{
			// Just pick one at random
			int iNewLane = RandomInt( DOTA_LANE_TOP, DOTA_LANE_BOTTOM );

			pHeroState->SetLaneAssignment( (DOTA_LANE)iNewLane );
		}
	}

	// Allow each bot to think
	for ( int i = 0; i < GetNumHeroes(); i++ )
	{
		GetHeroState(i)->Think();
	}
}

//-----------------------------------------------------------------------------

DOTA_LANE CDOTA_TeamCommander::FindCurrentLane(  CDOTA_BaseNPC_Hero *pHero )
{
	VPROF_BUDGET( "CDOTA_TeamCommander::FindCurrentLane", "DOTA::AI" );

	const float kLaneNodeProximity = 1200;

	DOTA_LANE lane = DOTA_LANE_NONE;
	float fAmt = 0.0f;
	FindClosestLane( pHero->GetAbsOrigin(), kLaneNodeProximity, &lane, &fAmt );

	return lane;
}

//-----------------------------------------------------------------------------

void CDOTA_TeamCommander::FindClosestLane( const Vector &vLoc, float fMaxDist, DOTA_LANE *pLane, float *pAmountAlongLane )
{
	VPROF_BUDGET( "CDOTA_TeamCommander::FindClosestLane", "DOTA::AI" );

	float fBestLaneDistance = 99999999.0f;
	float fBestDistanceAlongLane = 0.0f;
	DOTA_LANE iBestLane = DOTA_LANE_NONE;

	*pLane = DOTA_LANE_NONE;
	if ( pAmountAlongLane ) *pAmountAlongLane = 0.0f;

	for ( int i = DOTA_LANE_TOP; i <= DOTA_LANE_BOTTOM; i++ )
	{
		CBaseEntity *pNode = gEntList.FindEntityByName( NULL, GetLaneStartNodeName( i, m_iTeam ) );
		CBaseEntity *pNextNode = pNode ? pNode->GetNextTarget() : NULL;

		float fNodeDistAlongLane = 0.0f;
		float fNextNodeDistAlongLane = 0.0f;
	
		while ( pNode && pNextNode && ( pNode != pNextNode ) )
		{
			Vector vLaneSegment = pNextNode->GetAbsOrigin() - pNode->GetAbsOrigin();
			Vector vStartToLoc = vLoc - pNode->GetAbsOrigin();
			Vector vEndToLoc = vLoc - pNextNode->GetAbsOrigin();

			fNextNodeDistAlongLane = fNodeDistAlongLane + vLaneSegment.Length2D();

			Vector vLaneSegmentNormalized = vLaneSegment.Normalized();

			float fDistanceToLane = 99999999.0f;
			float fDistanceAlongLane = 0.0f;

			if ( DotProduct( vLaneSegmentNormalized, vStartToLoc ) < 0.0f ) // off the front end of the segment
			{
				fDistanceToLane = ( pNode->GetAbsOrigin() - vLoc ).Length2D();
				fDistanceAlongLane = fNodeDistAlongLane;
			}
			else if ( DotProduct( vLaneSegmentNormalized, vEndToLoc ) > 0.0f ) // off the back end of the segment
			{
				fDistanceToLane = ( pNextNode->GetAbsOrigin() - vLoc ).Length2D();
				fDistanceAlongLane = fNextNodeDistAlongLane;
			}		
			else // mid-segment
			{
				float fProjectionOntoLane = DotProduct( vLaneSegmentNormalized, vStartToLoc );
				Vector vToLane = vStartToLoc - vLaneSegmentNormalized * fProjectionOntoLane;

				fDistanceToLane = vToLane.Length2D();
				fDistanceAlongLane = fNodeDistAlongLane + fProjectionOntoLane;
			}

			if ( ( fDistanceToLane < fMaxDist ) && ( fDistanceToLane < fBestLaneDistance ) )
			{
				iBestLane = (DOTA_LANE)i;
				fBestLaneDistance = fDistanceToLane;
				fBestDistanceAlongLane = fDistanceAlongLane;
			}

			pNode = pNextNode;
			pNextNode = pNode->GetNextTarget();
			fNodeDistAlongLane = fNextNodeDistAlongLane;
		}
	}

	if ( iBestLane != DOTA_LANE_NONE )
	{
		*pLane = iBestLane;
		if ( pAmountAlongLane ) *pAmountAlongLane = fBestDistanceAlongLane / m_LaneLengths[ *pLane ];
	}
}

//-----------------------------------------------------------------------------

Vector CDOTA_TeamCommander::FindLocationAlongLane( DOTA_LANE lane, float fAmountAlongLane, float fDistanceDelta )
{
	Vector location;

	float fTargetDistance = ( fAmountAlongLane * m_LaneLengths[ lane ] ) + fDistanceDelta;

	CBaseEntity *pNode = gEntList.FindEntityByName( NULL, GetLaneStartNodeName( lane, m_iTeam ) );
	CBaseEntity *pNextNode = pNode ? pNode->GetNextTarget() : NULL;

	float fNodeDistAlongLane = 0.0f;
	float fNextNodeDistAlongLane = 0.0f;

	// Off the front of the lane
	if ( pNode && fTargetDistance < 0.0f )
	{
		return pNode->GetAbsOrigin();
	}

	// Iterate through segments looking for our target distance
	while ( pNode && pNextNode && ( pNode != pNextNode ) )
	{
		float fSegmentLength = ( pNextNode->GetAbsOrigin() - pNode->GetAbsOrigin() ).Length2D();
		fNextNodeDistAlongLane = fNodeDistAlongLane + fSegmentLength;

		if ( ( fNodeDistAlongLane < fTargetDistance ) && ( fNextNodeDistAlongLane > fTargetDistance ) )
		{
			float fAmountAlongSegment = ( fTargetDistance - fNodeDistAlongLane ) / fSegmentLength;
			return ( pNode->GetAbsOrigin() + ( ( pNextNode->GetAbsOrigin() - pNode->GetAbsOrigin() ) * fAmountAlongSegment ) );
		}

		pNode = pNextNode;
		pNextNode = pNode->GetNextTarget();
		fNodeDistAlongLane = fNextNodeDistAlongLane;
	}

	// Off the end of the lane
	if ( pNode )
	{
		return pNode->GetAbsOrigin();
	}

	Warning( "Failed to find location along path!  DOTA_LANE: %d, AmountAlongLane: %2.2f, DistanceDelta: %2.2f\n", lane, fAmountAlongLane, fDistanceDelta );
	return Vector( 0, 0, 0 );

}

//-----------------------------------------------------------------------------

void CDOTA_TeamCommander::DrawDebug( int *pLine )
{
	for ( int i = 0; i < GetNumHeroes(); i++ )
	{
		wchar_t *pWideName = g_pVGuiLocalize->Find( GetHeroState(i)->GetHero()->GetUnitName() );
		char nameBuffer[1024];
		g_pVGuiLocalize->ConvertUnicodeToANSI( pWideName, nameBuffer, 1024 );

		DOTA_LANE lane = DOTA_LANE_NONE;
		float amt = 0.0f;
		FindClosestLane( GetHeroState( i )->GetHero()->GetAbsOrigin(), 9999999.0f, &lane, &amt );

		AddDebugTextLine( 0.01f, 0.01f, (*pLine)++, CFmtStr( "  %s%s\n", nameBuffer, GetHeroState(i)->IsHuman() ? "" : " (BOT)",  GetHeroState(i)->GetHero()->IsAlive() ? "" : " DEAD" ), 255, 255, 0, 255, NDEBUG_PERSIST_TILL_NEXT_SERVER );
		AddDebugTextLine( 0.01f, 0.01f, (*pLine)++, CFmtStr( "     Lane:     %s\n", pszLaneStrings[ GetHeroState(i)->GetCurrentLane() ] ), 200, 200, 200, 255, NDEBUG_PERSIST_TILL_NEXT_SERVER );
		AddDebugTextLine( 0.01f, 0.01f, (*pLine)++, CFmtStr( "     Amt:      %2.2f\n", amt ), 200, 200, 200, 255, NDEBUG_PERSIST_TILL_NEXT_SERVER );

		if ( !GetHeroState( i )->IsHuman() )
		{
			AddDebugTextLine( 0.01f, 0.01f, (*pLine)++, CFmtStr( "     Assigned: %s\n", pszLaneStrings[ GetHeroState(i)->GetLaneAssignment() ] ), 200, 200, 200, 255, NDEBUG_PERSIST_TILL_NEXT_SERVER );
		}

		AddDebugTextLine( 0.01f, 0.01f, (*pLine)++, "\n", 255, 255, 255, 255, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	}
}

//-----------------------------------------------------------------------------
