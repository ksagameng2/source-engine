//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: Paint client/server game specific stuff
//
// $NoKeywords: $
//
//=============================================================================//

#include "cbase.h"
#include "paint_sp_gamerules.h"
#include "paint_mp_gamerules.h"
#include "gamerules.h"
#include "paint_player.h"
#include "paint_bot_temp.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


/*
===========
ClientPutInServer

called each time a player is spawned into the game
============
*/
void ClientPutInServer( edict_t *pEdict, const char *playername )
{
	// Allocate a CBasePlayer for pev, and call spawn
	CPaint_Player *pPlayer = CPaint_Player::CreatePlayer( "player", pEdict );
	pPlayer->PlayerData()->netname = AllocPooledString( playername );
}


void ClientActive( edict_t *pEdict, bool bLoadGame )
{
	CPaint_Player *pPlayer = dynamic_cast< CPaint_Player* >( CBaseEntity::Instance( pEdict ) );
	Assert( pPlayer );

	pPlayer->InitialSpawn();

	if ( !bLoadGame )
	{
		pPlayer->Spawn();
	}
}


void ClientFullyConnect( edict_t *pEntity )
{

}


//-----------------------------------------------------------------------------
// Purpose: Precache game-specific models & sounds
//-----------------------------------------------------------------------------
PRECACHE_REGISTER_BEGIN( GLOBAL, ClientGamePrecache )
PRECACHE( MODEL, "models/player.mdl");
PRECACHE( MODEL, "models/gibs/agibs.mdl" );
PRECACHE( MODEL, "models/weapons/v_hands.mdl");

PRECACHE( GAMESOUND, "HUDQuickInfo.LowAmmo" );
PRECACHE( GAMESOUND, "HUDQuickInfo.LowHealth" );

PRECACHE( GAMESOUND, "Missile.ShotDown" );
PRECACHE( GAMESOUND, "Bullets.DefaultNearmiss" );
PRECACHE( GAMESOUND, "Bullets.GunshipNearmiss" );
PRECACHE( GAMESOUND, "Bullets.StriderNearmiss" );

PRECACHE( GAMESOUND, "Geiger.BeepHigh" );
PRECACHE( GAMESOUND, "Geiger.BeepLow" );

PRECACHE( MODEL, "models/portals/portal1.mdl" );
PRECACHE( MODEL, "models/portals/portal2.mdl" );
PRECACHE_REGISTER_END()

void ClientGamePrecache( void )
{
}


// called by ClientKill and DeadThink
void respawn( CBaseEntity *pEdict, bool fCopyCorpse )
{
	if (gpGlobals->coop || gpGlobals->deathmatch)
	{
		if ( fCopyCorpse )
		{
			// make a copy of the dead body for appearances sake
			((CPaint_Player *)pEdict)->CreateCorpse();
		}

		// respawn player
		pEdict->Spawn();
	}
	else
	{       // restart the entire server
		engine->ServerCommand("reload\n");
	}
}

void GameStartFrame( void )
{
	VPROF("GameStartFrame()");
	if ( g_fGameOver )
		return;

	Bot_RunAll();
}


/*
===============
const char *GetGameDescription()

Returns the descriptive name of this .dll.  E.g., Half-Life, or Team Fortress 2
===============
*/
const char *GetGameDescription()
{
	if ( g_pGameRules ) // this function may be called before the world has spawned, and the game rules initialized
		return g_pGameRules->GetGameDescription();
	else
		return "Half-Life 2";
}


void InstallGameRules()
{
	if( gpGlobals->maxClients == 1 )
	{	
		CreateGameRulesObject("CPaintSPGameRules");
	}
	else
	{
		CreateGameRulesObject("CPaintMPGameRules");
	}
}


// this client just hit the ground after a fall. How much damage?
float FlPlayerFallDamage( CBasePlayer *pPlayer )
{
	return 0;
}


// can this player take damage from this attacker?
bool  FPlayerCanTakeDamage( CBasePlayer *pPlayer, CBaseEntity *pAttacker )
{
	return TRUE;
}
