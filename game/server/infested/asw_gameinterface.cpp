//====== Copyright © 1996-2003, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "gameinterface.h"
#include "mapentities.h"
#include "asw_shareddefs.h"

// -------------------------------------------------------------------------------------------- //
// Mod-specific CServerGameClients implementation.
// -------------------------------------------------------------------------------------------- //

void CServerGameClients::GetPlayerLimits( int& minplayers, int& maxplayers, int &defaultMaxPlayers ) const
{
	minplayers = defaultMaxPlayers = ASW_MAX_PLAYERS;	// force multiplayer
	maxplayers = ASW_MAX_PLAYERS;
}

// -------------------------------------------------------------------------------------------- //
// Mod-specific CServerGameDLL implementation.
// -------------------------------------------------------------------------------------------- //

void CServerGameDLL::LevelInit_ParseAllEntities( const char *pMapEntities )
{
	UTIL_PrecacheOther( "asw_egg" );
	UTIL_PrecacheOther( "asw_marine" );
	// precache enemies used in the random maps
	UTIL_PrecacheOther( "asw_drone" );
	UTIL_PrecacheOther( "asw_shield_bug" );
	UTIL_PrecacheOther( "asw_mortar_bug" );
	UTIL_PrecacheOther( "asw_meatbug" );
	UTIL_PrecacheOther( "asw_boomer" );
	UTIL_PrecacheOther( "asw_meatbug_large" );
	UTIL_PrecacheOther( "asw_meatbug_fast" );
  	UTIL_PrecacheOther( "asw_boomer_fast" );
	UTIL_PrecacheOther( "asw_harvester" );
	UTIL_PrecacheOther( "asw_parasite" );
	UTIL_PrecacheOther( "asw_director_control" );
	UTIL_PrecacheOther( "asw_houndeye" );
	UTIL_PrecacheOther( "asw_hydra" );
	UTIL_PrecacheOther( "asw_blob_tiny" );
	UTIL_PrecacheOther( "asw_ranger" );
	UTIL_PrecacheOther( "asw_antlion" );
	UTIL_PrecacheOther( "asw_headcrab" );
	UTIL_PrecacheOther( "asw_headcrab_fast" );
	UTIL_PrecacheOther( "asw_headcrab_poison" );
	UTIL_PrecacheOther( "asw_antlion_guard" );
	UTIL_PrecacheOther( "asw_zombie" );
	UTIL_PrecacheOther( "asw_zombie_fast" );
	UTIL_PrecacheOther( "asw_zombie_grenade" );
	UTIL_PrecacheOther( "asw_combine" );
}

