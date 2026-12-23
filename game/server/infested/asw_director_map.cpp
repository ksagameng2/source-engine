//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Map Director
//
//=============================================================================
#include "cbase.h"
#include "asw_director.h"
#include "asw_game_resource.h"
#include "missionchooser/iasw_mission_chooser.h"
#include "missionchooser/iasw_random_missions.h"
#include "asw_marine_resource.h"
#include "asw_gamerules.h"
#include "asw_objective_escape.h"
#include "asw_mission_manager.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_Director_Map::CASW_Director_Map()
{
	m_pDirector = NULL;
	m_bFiredEscapeRoom = false;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Map::Init( CASW_Director *pDirector )
{
	// Director.
	m_pDirector = pDirector;
	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Map::Shutdown()
{
	m_pDirector = NULL;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Map::LevelInit()
{
	// Create a director controller.
	if ( !gEntList.FindEntityByClassname( NULL, "asw_director_control" ) )
	{
		CBaseEntity *pControl = CreateEntityByName( "asw_director_control" );
		pControl->SetName( AllocPooledString( "@director" ) );
		pControl->Spawn();
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Map::FirstThink()
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Map::ReceiveMessage( unsigned int nId, int nParam0, int nParam1 )
{
	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Map::DirectorFrameUpdate()
{
	UpdateRooms();
}


//-----------------------------------------------------------------------------
// Purpose:  Randomly generated levels provide data about each room in the level,
//	so we can check here to react to special rooms (tags).
//
// NOTE: Should this be dealt with, within the Director or the Mission Manager???
//-----------------------------------------------------------------------------
void CASW_Director_Map::UpdateRooms()
{
	// Make sure we have a game resource.
	CASW_Game_Resource *pGameResource = ASWGameResource();
	if ( !pGameResource )
		return;

	// Make sure we are in a random mission.
	if ( !missionchooser || !missionchooser->RandomMissions() )
		return;

	// For each marine, find out rooms details and determine game state.
	for ( int iMarine = 0; iMarine < pGameResource->GetMaxMarineResources(); ++iMarine )
	{
		// Get the marine resource.
		CASW_Marine_Resource *pMarineResource = pGameResource->GetMarineResource( iMarine );
		if ( !pMarineResource || !pMarineResource->GetMarineEntity() || pMarineResource->GetMarineEntity()->GetHealth() <= 0 )
			continue;

		// Get the room details.
		IASW_Room_Details *pRoom = missionchooser->RandomMissions()->GetRoomDetails( pMarineResource->GetMarineEntity()->GetAbsOrigin() );
		if ( !pRoom )
			continue;

		// @TODO: Change tag queries to use string_t/AllocPooledString

		// Escape Room.
		if ( !m_bFiredEscapeRoom && pRoom->HasTag( "Escape" ) )
		{
			OnEscapeRoomStart( pMarineResource->GetMarineEntity() );
		}

		// Start Room.
		if ( m_pDirector->InState( ASW_DIRECTOR_STATE_BLOCKSPAWN ) && !pRoom->HasTag( "Start" ) )
		{
			m_pDirector->SendMessage( ASW_DIRECTOR_MSG_BLOCKSPAWN_STOP );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: Called when the first marine enters the escape room
//-----------------------------------------------------------------------------
void CASW_Director_Map::OnEscapeRoomStart( CASW_Marine *pMarine )
{
	// Verify rules and mission manager are available.
	if ( !ASWGameRules() || !ASWGameRules()->GetMissionManager() )
		return;

	// Don't send the escape room output if there are objectives uncompleted.
	CASW_Objective_Escape *pEscape = ASWGameRules()->GetMissionManager()->GetEscapeObjective();
	if ( pEscape && !pEscape->OtherObjectivesComplete() )
		return;

	// Tell all director controls to send an output
	CBaseEntity* pEntity = NULL;
	while ( ( pEntity = gEntList.FindEntityByClassname( pEntity, "asw_director_control" ) ) != NULL )
	{
		CASW_Director_Control* pControl = static_cast<CASW_Director_Control*>( pEntity );
		pControl->OnEscapeRoomStart( pMarine );
	}

	m_bFiredEscapeRoom = true;
}
