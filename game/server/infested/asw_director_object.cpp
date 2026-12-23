//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Object Director
//
//=============================================================================
#include "cbase.h"
#include "asw_director.h"
#include "asw_gamerules.h"
#include "asw_func_no_spawns.h"
#include "missionchooser/iasw_random_missions.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar asw_director_objects_per_cell( "asw_director_objects_per_cell", "1", FCVAR_CHEAT, "Number of objects placed per tile" );
ConVar asw_director_objects_chance( "asw_director_objects_chance", "0.1", FCVAR_CHEAT, "Chance of an object being placed" );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_Director_Object::CASW_Director_Object()
{
	m_pDirector = NULL;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Object::Init( CASW_Director *pDirector )
{
	// Director.
	m_pDirector = pDirector;
	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Object::Shutdown()
{
	m_pDirector = NULL;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Object::LevelInit()
{
	return true;
};


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Object::FirstThink()
{
	VPROF( "CASW_Director_Object::FirstThink" );

	InitialBarrelSpawn();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Object::ReceiveMessage( unsigned int nId, int nParam0, int nParam1 )
{
	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Places barrels randomly over the map.
//-----------------------------------------------------------------------------
void CASW_Director_Object::InitialBarrelSpawn()
{
	int nCellCount = ASWDirector()->GetCellCount();
	for ( int c = 0; c < nCellCount; c++ )
	{
		ASWCellData_t *pCell = ASWDirector()->GetCell( c );
		if ( !pCell )
			continue;

		Vector vecCenter;
		ASWDirector()->GetCellCenter( c, vecCenter );

		// don't spawn crates in the start room
		IASW_Room_Details* pRoom = missionchooser->RandomMissions()->GetRoomDetails( vecCenter );
		if ( pRoom && ( pRoom->HasTag( "Escape" ) || pRoom->HasTag( "Start" ) ) )
			continue;	

		// try 1 crate in most tiles, 2 in very calm tiles
		int iNumBarrels = asw_director_objects_per_cell.GetInt();

		// go through each spawn location in this cell
		int iSpawnLocations = pCell->m_aSpawnLocations.Count();
		CUtlVector< CASW_Spawn_Location* > candidateLocations( 0, iSpawnLocations );
		for ( int iLoc = 0; iLoc < iSpawnLocations; iLoc++ )
		{
			VPROF( "CASW_Director_Object::InitialBarrelSpawn::Node picking" );

			if ( !pCell->m_aSpawnLocations[ iLoc ].IsValidSpawnLocation() )
				continue;

			Vector pos = pCell->m_aSpawnLocations[ iLoc ].GetPosition( 0 );
			if ( !CASW_FuncNoSpawns::IsLootCrateAllowedAt( pos ) )
				continue;

			candidateLocations.AddToTail( &pCell->m_aSpawnLocations[ iLoc ] );
		}

		if ( candidateLocations.Count() <= 0 )
			continue;

		iNumBarrels = MIN( iNumBarrels, candidateLocations.Count() );

		Vector vecMins = Vector( -30, -30, 0 );
		Vector vecMaxs = Vector( 30, 30, 0 );
		for ( int i = 0 ; i < iNumBarrels ; i++ )
		{
			if ( RandomFloat() > asw_director_objects_chance.GetFloat() )
				continue;

			CASW_Spawn_Location *pLoc = candidateLocations[i];

			Vector vecPos = pLoc->GetPosition( 0 ) + Vector( 0, 0, 5 );

			// check if there's room to spawn a barrel here
			trace_t tr;
			UTIL_TraceHull( vecPos + Vector(0, 0, 1), vecPos, vecMins, vecMaxs, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );

			if ( tr.DidHit() )
				continue;

			// now trace in a random direction to try and push the barrel up against a wall
			Vector vecDir = RandomVector( -1.0f, 1.0f );
			vecDir.z = 0;
			vecDir.NormalizeInPlace();

			UTIL_TraceHull( vecPos, vecPos + vecDir * 300.0f, vecMins, vecMaxs, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );
			if ( tr.DidHit() )
			{
				vecPos = tr.endpos;
			}

			CBaseEntity *pBarrel = CreateEntityByName("asw_barrel_explosive");		// TODO: make a class for explosive barrels
			UTIL_SetOrigin( pBarrel, vecPos + Vector(0, 0, 50) );
			pBarrel->Spawn();

			if ( asw_director_debug.GetBool() )
			{
				NDebugOverlay::Line( vecPos + Vector(0, 0, 50), vecPos, 255, 255, 0, false, 30 );
			}
			break;
		}
	}
}
