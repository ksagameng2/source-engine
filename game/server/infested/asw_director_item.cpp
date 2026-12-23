//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Item Director
//
//=============================================================================
#include "cbase.h"
#include "asw_director.h"
#include "asw_gamerules.h"
#include "asw_func_no_spawns.h"
#include "missionchooser/iasw_random_missions.h"
#include "asw_game_resource.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar asw_random_weapons;
ConVar asw_random_crates("asw_random_crates", "30", FCVAR_CHEAT, "Spawn this many random item crates in the map");
ConVar asw_random_crates_outside_dead_ends( "asw_random_crates_outside_dead_ends", "0.2", FCVAR_CHEAT, "Chance of crates being allowed outside of dead ends" );
ConVar asw_director_crates_chance( "asw_director_crates_chance", "0.04", FCVAR_CHEAT, "Chance of a crate being spawned" );		// was 0.25
ConVar asw_director_crates_per_cell( "asw_director_crates_per_cell", "1", FCVAR_CHEAT, "Crates per cell" );
ConVar asw_director_coop_crates_chance( "asw_director_coop_crates_chance", "0.10", FCVAR_CHEAT, "Chance that any given item_crate will be a cooperative-use crate requiring two people" );		// was 0.25
ConVar asw_director_coop_crates_singleplayer( "asw_director_coop_crates_singleplayer", "0", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY, "Allow coop crates to be spawned in even a single player game." );
ConVar asw_director_treasure_room_multiplier( "asw_director_treasure_room_multiplier", "10", FCVAR_CHEAT, "Amount to increase the probability of crate spawning for treasure rooms." );


//-----------------------------------------------------------------------------
// Purpose: Constructor.
//-----------------------------------------------------------------------------
CASW_Director_Item::CASW_Director_Item()
{
	m_pDirector = NULL;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Item::Init( CASW_Director *pDirector )
{
	// Director.
	m_pDirector = pDirector;
	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Item::Shutdown()
{
	m_pDirector = NULL;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Item::LevelInit()
{
	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Item::FirstThink()
{
	VPROF( "CASW_Director_Item::FirstThink" );

	if ( asw_random_weapons.GetBool() && asw_random_crates.GetInt() > 0 )
	{
		InitialItemCrateSpawn();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Item::ReceiveMessage( unsigned int nId, int nParam0, int nParam1 )
{
	return true;
}

static CBaseEntity *SpawnItemCrate( const Vector &vecPos )
{
	CBaseEntity *pCrate = CreateEntityByName("asw_item_crate");	
	UTIL_SetOrigin( pCrate, vecPos + Vector(0, 0, 50) );
	pCrate->Spawn();
	return pCrate;
}

static CBaseEntity *SpawnItemCoopCrate( const Vector &vecPos )
{
	CBaseEntity * RESTRICT pCrate = CreateEntityByName("asw_item_crate_multi");	
	QAngle qFacingCamera( 0, -45, 0 );

	Vector vorigin = vecPos + Vector(0, 0, 50);
	UTIL_SetOrigin( pCrate, vorigin );
	pCrate->SetAbsAngles(qFacingCamera);

	pCrate->Spawn();

	return pCrate;
}


//-----------------------------------------------------------------------------
// Purpose: Places item crates randomly over the map.
// TODO: Optimization opportunity: make candidateNodes initialized once, outside
//		 the inner loop. Hoist the non-positionally dependent filtering to be once
//		 per func call. Filter afterwards, and then select randomly from the filtered
//		 list.
//-----------------------------------------------------------------------------
void CASW_Director_Item::InitialItemCrateSpawn()
{
	VPROF("CASW_Director_Item::InitialItemCrateSpawn");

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

		float flTreasureMultiplier = 1.0f;
		if ( pRoom && pRoom->HasTag( "Treasure" ) )
		{
			flTreasureMultiplier = asw_director_treasure_room_multiplier.GetFloat();
		}

		// try 1 crate in most tiles, 2 in very calm tiles
		int iNumCrates = asw_director_crates_per_cell.GetInt();

		// go through each spawn location in this cell
		int iSpawnLocations = pCell->m_aSpawnLocations.Count();
		CUtlVector< CASW_Spawn_Location* > candidateLocations( 0, iSpawnLocations );
		for ( int iLoc = 0; iLoc < iSpawnLocations; iLoc++ )
		{
			VPROF( "CASW_Director_Item::InitialItemCrateSpawn::Node picking" );

			if ( !pCell->m_aSpawnLocations[ iLoc ].IsValidSpawnLocation() )
				continue;

			Vector pos = pCell->m_aSpawnLocations[ iLoc ].GetPosition( 0 );
			if ( !CASW_FuncNoSpawns::IsLootCrateAllowedAt( pos ) )
				continue;

			candidateLocations.AddToTail( &pCell->m_aSpawnLocations[ iLoc ] );
		}

		if ( candidateLocations.Count() <= 0 )
			continue;

		enum 
		{
			kItemCrate = 0,
			kCoopItemCrate = 1,
			kCRATETYPE_MAX
		} iCrateType ;

		// the different crates have slightly different extents
		const Vector vecMinsStatic[kCRATETYPE_MAX] = { Vector( -30, -30, 0 ), Vector( -40, -40, 0 ) };
		const Vector vecMaxsStatic[kCRATETYPE_MAX] = { Vector( 30, 30, 0 ), Vector( 40, 40, 0 ) };

		// how many crates will we spawn?
		// The old algorithm here started with a maximum possible number of crates N ( iNumCrates )
		// and iterated over the candidate nodes with i = 0..N. Each node had a probability P ( asw_director_crates_chance ) 
		// that a crate would be spawned on it. This resulted in an average expected value 
		// of N*P many crates, but of course we'd sometimes get a little more and sometimes a 
		// little less.
		// To get a better distribution of crates I've changed this so that we precalculate the
		// total number of crates to drop, M, and then select M nodes at random from the
		// probability distribution.
		// The likelyhood that N many trials of an event with probability P will hit follows 
		// a binomial distribution with mean N*P and standard deviation sqrt(N * P * (1 - P))
		// I map this onto a gaussian random variable as a convenient approximation.
		{
			const float fP = MIN( 1.0f, asw_director_crates_chance.GetFloat() * flTreasureMultiplier ); 
			const float fNP = fP * iNumCrates;					     
			iNumCrates = floor( RandomGaussianFloat( fNP, FastSqrtEst( fNP * ( 1 - fP ) ) + 0.5f ) ); // turns floor into round
		}

		iNumCrates = MIN( iNumCrates, candidateLocations.Count() );

		for ( int i = 0 ; i < iNumCrates ; i++ )
		{
			VPROF( "CASW_Director_Item::InitialItemCrateSpawn::Crate spawning" );

			if ( ASWGameResource()->GetNumMarines() > 1 || asw_director_coop_crates_singleplayer.GetBool() )
			{
				iCrateType = RandomFloat() > asw_director_coop_crates_chance.GetFloat() ? kItemCrate : kCoopItemCrate;
			}
			else
			{
				iCrateType = kItemCrate;
			}
			const Vector &vecMins = vecMinsStatic[iCrateType];
			const Vector &vecMaxs = vecMaxsStatic[iCrateType];

			int iRandomLocationIndex = RandomInt( 0, candidateLocations.Count() - 1 );

			// pick a random node from the candidates, and cull it out afterwards.
			// (technically this may cull nodes that later go on to be rejected 
			//  but we don't want those to be candidates anyway)
			CASW_Spawn_Location *pLoc = candidateLocations[iRandomLocationIndex];
			candidateLocations.FastRemove( iRandomLocationIndex );

			Vector vecPos = pLoc->GetPosition( 0 ) + Vector( 0, 0, 5 );

			// check if there's room to spawn a crate here
			trace_t tr;
			UTIL_TraceHull( vecPos + Vector(0, 0, 1), vecPos, vecMins, vecMaxs, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );

			if ( tr.DidHit() )
				continue;

			// now trace in a random direction to try and push the crate up against a wall
			Vector vecDir = RandomVector( -1.0f, 1.0f );
			vecDir.z = 0;
			vecDir.NormalizeInPlace();

			UTIL_TraceHull( vecPos, vecPos + vecDir * 300.0f, vecMins, vecMaxs, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );
			if ( tr.DidHit() )
			{
				vecPos = tr.endpos;
			}

			if ( iCrateType == kItemCrate  )
			{
				SpawnItemCrate( vecPos );
			}
			else
			{
				SpawnItemCoopCrate( vecPos );
			}

			if ( asw_director_debug.GetBool() )
			{
				NDebugOverlay::Line( vecPos + Vector(0, 0, 50), vecPos, 255, 255, 0, false, 30 );
			}
			break;
		}
	}
}
