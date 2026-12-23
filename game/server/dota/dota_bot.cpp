	//========= Copyright © 1996-2005, Valve LLC, All rights reserved. ============
//
// Main bot system for dota npcs
//
//=============================================================================
#include "cbase.h"
#include "dota_player.h"
#include "dota_bot.h"
#include "dota_bot_commander.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar dota_bot_disable( "dota_bot_disable", "0", FCVAR_CHEAT );

//=============================================================================

CDOTA_Bot::CDOTA_Bot( CDOTAPlayer *pPlayer, CDOTA_TeamCommander *pTeamCommander )
{
	m_pPlayer = pPlayer;
	m_pTeamCommander = pTeamCommander;

	m_pHero = m_pPlayer->GetAssignedHero();

	m_CurrentLane = DOTA_LANE_NONE;
	m_fAggression = 0.0f;

	m_Assignment = DOTA_LANE_NONE;

	m_fLaneEvaluationTime = 0.0f;
}

//-----------------------------------------------------------------------------

void CDOTA_Bot::Init()
{
	m_pTeamCommander->m_LaneAssignments[ DOTA_LANE_NONE ].AddToTail( this );
}

//-----------------------------------------------------------------------------

void CDOTA_Bot::SetLaneAssignment( DOTA_LANE assignment )
{
	if ( assignment != m_Assignment )
	{
		m_pTeamCommander->m_LaneAssignments[ GetLaneAssignment() ].FindAndFastRemove( this );
		m_pTeamCommander->m_LaneAssignments[ assignment ].AddToTail( this );
	}

	m_Assignment = assignment;
}

//-----------------------------------------------------------------------------

void CDOTA_Bot::Think()
{
	VPROF_BUDGET( "CDOTA_Bot::Think", "DOTA::AI" );

	if ( m_pPlayer->GetAssignedHero() == NULL || !m_pPlayer->GetAssignedHero()->IsAlive() )
		return;

	if ( dota_bot_disable.GetBool() )
		return;

	m_CurrentLane = m_pTeamCommander->FindCurrentLane( GetHero() );
	m_fAggression = 0.0f;

	if ( gpGlobals->curtime > m_fLaneEvaluationTime )
	{
		m_fLaneEvaluationTime = gpGlobals->curtime + RandomFloat(0.5f, 0.8f );

		CBaseEntity *pFountain = m_pHero->GetFountain();

		// If we're not assigned to a lane, head to the fountain
		if ( GetLaneAssignment() == DOTA_LANE_NONE )
		{
			if ( pFountain )
			{
				MoveTo( pFountain->GetAbsOrigin() );
			}
		}
		else
		{
			// If we're below 30% health, head to the fountain
			if ( ( ( m_pHero->GetHealth() * 100 ) / m_pHero->GetMaxHealth() ) < 40 )
			{
				if ( pFountain )
				{
					MoveTo( pFountain->GetAbsOrigin() );
				}
			}
			else
			{
				// If we're hurt and near a fountain, stay there
				if ( ( m_pHero->GetHealth() < m_pHero->GetMaxHealth() ) && m_pHero->IsInRangeOfFountain() )
				{
					if ( pFountain )
					{
						MoveTo( pFountain->GetAbsOrigin() );
					}
				}
				else
				{
					// Otherwise head to the skirmish point of the lane to which we're assigned
					Vector skirmishPoint = GetLaneSkirmishPoint( GetLaneAssignment() );

					if ( ( skirmishPoint - m_pHero->GetAbsOrigin() ).Length2D() > 300.0f )
					{
						MoveTo( skirmishPoint );
					}

				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

void CDOTA_Bot::MoveTo( const Vector &location )
{
	//NDebugOverlay::Line( location, location + Vector(0,0,50), 0, 255, 0, true, 1.0f );
	//NDebugOverlay::Line( m_pHero->GetAbsOrigin(), location, 200, 255, 0, true, 1.0f );
	
	//Msg("MoveTo: %2.2f %2.2f\n", location.x, location.y );

	CUnitOrders newOrders;
	newOrders.Reset();

	newOrders.m_nUnits.AddToTail( m_pHero->entindex() );
	newOrders.m_nOrderType = DOTA_UNIT_ORDER_MOVE_TO_POSITION;
	newOrders.m_vPosition = location;

	DOTA_ExecuteOrders( newOrders );
}

//-----------------------------------------------------------------------------

Vector CDOTA_Bot::GetLaneSkirmishPoint( DOTA_LANE lane )
{
	CDOTABaseNPCCollector roster( FIND_ALLIED | FIND_BASIC, m_pHero->GetTeamNumber() );
	TheNextBots().ForEachBot( roster );

	float fFurthestCreep = 0.0f;

	for ( int i = 0; i < roster.m_who.Count(); i++ )
	{
		CDOTA_BaseNPC *pNPC = roster.m_who[i];

		DOTA_LANE creepLane;
		float fCreepAmt;
		m_pTeamCommander->FindClosestLane( pNPC->GetAbsOrigin(), 1200.0f, &creepLane, &fCreepAmt );

		if ( ( creepLane == lane ) && ( fCreepAmt > fFurthestCreep ) )
		{
			fFurthestCreep = fCreepAmt;
		}
	}

	bool bRetreatSome = ( m_pHero->GetMostRecentDamageTime() > ( gpGlobals->curtime - 2.0f ) );
	
	return m_pTeamCommander->FindLocationAlongLane( lane, fFurthestCreep, -m_pHero->GetAttackRange() - ( bRetreatSome ? 500.0f : 0.0f ) );
}

//=============================================================================

CDOTA_Human::CDOTA_Human( CDOTAPlayer *pPlayer, CDOTA_TeamCommander *pTeamCommander )
{
	m_pPlayer = pPlayer;
	m_pTeamCommander = pTeamCommander;

	m_pHero = m_pPlayer->GetAssignedHero();

	m_CurrentLane = DOTA_LANE_NONE;
	m_fAggression = 0.0f;
}

//-----------------------------------------------------------------------------

void CDOTA_Human::Init()
{
	m_pTeamCommander->m_LaneAssignments[ DOTA_LANE_NONE ].AddToTail( this );
}

//-----------------------------------------------------------------------------

void CDOTA_Human::Think()
{
	DOTA_LANE newLane = m_pTeamCommander->FindCurrentLane( m_pHero );

	if ( newLane != m_CurrentLane )
	{
		m_pTeamCommander->m_LaneAssignments[ m_CurrentLane ].FindAndFastRemove( this );
		m_pTeamCommander->m_LaneAssignments[ newLane ].AddToTail( this );
	}


	m_CurrentLane = m_pTeamCommander->FindCurrentLane( m_pHero );
	m_fAggression = 0.0f;
}

//-----------------------------------------------------------------------------

void CDOTA_Human::SetLaneAssignment( DOTA_LANE assignment )
{
	Warning( "SetLaneAssignment called on a human player!\n" );
}

DOTA_LANE CDOTA_Human::GetLaneAssignment() const
{
	// Humans are considered "assigned" to whatever lane they're currently in
	return GetCurrentLane();
}

//=============================================================================
