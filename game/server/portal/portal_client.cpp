//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
/*

===== portal_client.cpp ========================================================

  Portal client/server game specific stuff

*/

#include "cbase.h"
#include "portal_player.h"
#include "portal_gamerules.h"
#include "gamerules.h"
#include "teamplay_gamerules.h"
#include "entitylist.h"
#include "physics.h"
#include "game.h"
#include "player_resource.h"
#include "engine/ienginesound.h"

#include "paint_bot_temp.h"
#include "paint_database.h"

#include "tier0/vprof.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

void Host_Say( edict_t *pEdict, bool teamonly );

extern bool			g_fGameOver;


/*
===========
ClientPutInServer

called each time a player is spawned into the game
============
*/
void ClientPutInServer( edict_t *pEdict, const char *playername )
{
	// Allocate a CBasePlayer for pev, and call spawn
	CPortal_Player *pPlayer = CPortal_Player::CreatePlayer( "player", pEdict );
	pPlayer->PlayerData()->netname = AllocPooledString( playername );
}


void ClientActive( edict_t *pEdict, bool bLoadGame )
{
	CBaseEntity *pInst = pEdict ? CBaseEntity::Instance( pEdict ) : NULL;
	CPortal_Player *pPlayer = dynamic_cast< CPortal_Player* >( pInst );
	Assert( pPlayer );
	if ( !pPlayer )
	{
		return;
	}

	pPlayer->InitialSpawn();

	if ( !bLoadGame )
	{
		DispatchSpawn( pPlayer );
		pPlayer->Activate();
	}
}


void ClientFullyConnect( edict_t *pEntity )
{
	CPortal_Player *pPortalPlayer = ToPortalPlayer( pEntity->GetIServerEntity()->GetBaseEntity() );
	if ( pPortalPlayer )
	{
		PaintDatabase.SendPaintDataTo( pPortalPlayer );
		pPortalPlayer->OnFullyConnected();
	}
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

//-----------------------------------------------------------------------------
// Purpose: Given a player and optional name returns the entity of that 
//			classname that the player is nearest facing
//			
// Input  :
// Output :
//-----------------------------------------------------------------------------
CBaseEntity* FindEntity( edict_t *pEdict, char *classname)
{
	// If no name was given set bits based on the picked
	if (FStrEq(classname,"")) 
	{
		CBasePlayer *pPlayer = static_cast<CBasePlayer*>(GetContainingEntity(pEdict));
		if ( pPlayer )
		{
			return pPlayer->FindPickerEntityClass( classname );
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Precache game-specific models & sounds
//-----------------------------------------------------------------------------
PRECACHE_REGISTER_BEGIN( GLOBAL, ClientGamePrecache )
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
			((CPortal_Player *)pEdict)->CreateCorpse();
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

	gpGlobals->teamplay = (teamplay.GetInt() != 0);

	// run all paint bots
	Bot_RunAll();
}

//=========================================================
// instantiate the proper game rules object
//=========================================================
void InstallGameRules()
{
	if ( !IsGameRulesMultiplayer() )
	{
		CreateGameRulesObject( "CPortalGameRules" );
	}
	else
	{
		CreateGameRulesObject( "CPortalMPGameRules" );
	}
}


class CRemoteBugHelper : public CAutoGameSystem
{
public:
	virtual char const *Name() { return "RemoteBugHelper"; }

	virtual bool Init() 
	{
		char pszFilePath[ MAX_PATH ];
		Q_snprintf( pszFilePath, sizeof( pszFilePath ), "scripts/remotebugips.txt" );

		m_pKV = new KeyValues( "RemoteMachineIPs" );

		if ( !m_pKV->LoadFromFile( g_pFullFileSystem, pszFilePath, "GAME" ) )
		{
			m_pKV = NULL;
		}

		return true;
	}

	virtual void Shutdown()
	{
		if ( m_pKV )
		{
			m_pKV->deleteThis();
		}
	}

	KeyValues *m_pKV;
};

static CRemoteBugHelper g_RemoteDebugHelper;


void RemoteBugOnUsage()
{
	Msg( "\nTo start a remote bug on a viper machine, type 'viper_bug <machinealias>' where <machinealias> is one of the machine names in scripts/remotebugips.txt\n" );
	
	Msg( "Valid machine aliases are:\n" );
	KeyValues *pMachines = g_RemoteDebugHelper.m_pKV;
	if ( pMachines )
	{
		KeyValues *pEntry = NULL;
		for ( pEntry = pMachines->GetFirstSubKey(); pEntry; pEntry = pEntry->GetNextKey() )
		{
			if ( pEntry->GetName() )
			{
				Msg( "%s\n", pEntry->GetName() );		
			}
		}
	}
}

CON_COMMAND( viper_bug, "Starts a remote bug on machine aliased <name>. See scripts/remotebugids.txt for alias list.\n")
{
	if ( args.ArgC() != 2 )
	{
		RemoteBugOnUsage();
		return;
	}

	KeyValues *pMachines = g_RemoteDebugHelper.m_pKV;
	if ( pMachines )
	{
		KeyValues *pEntry = NULL;
		CUtlString strIP;
		bool bFound = false;
		for ( pEntry = pMachines->GetFirstSubKey(); pEntry; pEntry = pEntry->GetNextKey() )
		{
			if ( V_stricmp( pEntry->GetName(), args[1] ) == 0 )
			{
				strIP = pEntry->GetString();	
				bFound = true;
				break;
			}
		}

		if ( bFound == false  )
		{
			Warning( "No machine named %s in scripts/remotebugips.txt\n", args[1] );
			RemoteBugOnUsage();
			return;
		}

		char buf[512];
		V_snprintf( buf, sizeof( buf ), "rcon_address %s\n", strIP.Get() ); 
		engine->ServerCommand( buf );
		engine->ServerCommand( "rcon_password p2\n" );
		engine->ServerCommand( "remote_bug\n" );
	}
}