//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Game rules for Half-Life 2.
//
//=============================================================================//

#ifndef DOTA_GAMERULES_H
#define DOTA_GAMERULES_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#include "c_dota_npc_base.h"
#else
	#include "dota_npc_base.h"
#endif

#include "gamerules.h"
#include "teamplay_gamerules.h"
#include "dota_shareddefs.h"

#ifdef GAME_DLL
	#include "dota_npc_spawner.h"
	#include "dota_npc_building.h"
#endif

#define DOTA_HERO_HEROES_FILE "scripts/npc/npc_heroes.txt"
#define DOTA_HERO_HEROES_FILE_VERSION 1
#define DOTA_HERO_UNITS_FILE "scripts/npc/npc_units.txt"
#define DOTA_HERO_UNITS_FILE_VERSION 1
#define DOTA_ABILITIES_FILE "scripts/npc/npc_abilities.txt"
#define DOTA_ABILITIES_FILE_VERSION 1
#define DOTA_ITEMS_FILE "scripts/npc/items.txt"
#define DOTA_ITEMS_FILE_VERSION 1


#define MAX_ENTITY_REDIRECTS 16

#ifdef CLIENT_DLL
	#define CDOTAGamerules C_DOTAGamerules
	#define CDOTAGamerulesProxy C_DOTAGamerulesProxy
	#define CDOTA_EntityRedirect C_DOTA_EntityRedirect
#endif

class CDOTAGamerulesProxy : public CGameRulesProxy
{
public:
	DECLARE_CLASS( CDOTAGamerulesProxy, CGameRulesProxy );
	DECLARE_NETWORKCLASS();
};

enum DOTA_GameState
{
	DOTA_GAMERULES_STATE_PRE_GAME = 0,
	DOTA_GAMERULES_STATE_GAME_IN_PROGRESS,
};

class CDOTA_ReconnectInfo
{
public:
	uint64	m_PlayerID;
	int		m_iTeam;
	int		m_iUnitControlled;
	int		m_iGold;
};

class CDOTA_EntityRedirect
{
public:

	DECLARE_EMBEDDED_NETWORKVAR();
	DECLARE_CLASS_NOBASE( CDOTA_EntityRedirect );

	CNetworkHandle( CBaseEntity, m_hEntity );

	CNetworkHandle( CBaseEntity, m_hHighlightEntity );
	CNetworkHandle( CBaseEntity, m_hSelectionEntity );
};

class CDOTAGamerules : public CTeamplayRules
{
public:
	DECLARE_CLASS( CDOTAGamerules, CTeamplayRules );

	CDOTAGamerules();
	virtual ~CDOTAGamerules() {}
	// Damage Query Overrides.
	virtual bool			Damage_IsTimeBased( int iDmgType );
	// TEMP:
	virtual int				Damage_GetTimeBased( void );
	
	virtual bool			ShouldCollide( int collisionGroup0, int collisionGroup1 );

	virtual bool Init();
	virtual void Shutdown();

	virtual void ClientCommandKeyValues( edict_t *pEntity, KeyValues *pKeyValues );
		
#ifndef CLIENT_DLL
	virtual void			CreateStandardEntities();
	virtual const char		*GetChatFormat( bool bTeamOnly, CBasePlayer *pPlayer );
	virtual bool ClientConnected( edict_t *pEntity, const char *pszName, const char *pszAddress, char *reject, int maxrejectlen );
	virtual void ClientDisconnected( edict_t *pClient );

	void					CallScriptFunction( const char *pszScriptFunc );
#endif

	virtual void			LevelInitPreEntity();
	virtual void			LevelInitPostEntity();
	virtual void			LevelShutdownPreEntity();


	virtual void RegisterScriptFunctions( void );

	CBaseEntity *GetEntityHighlightRedirect( CBaseEntity *pEntity );
	CBaseEntity *GetEntitySelectionRedirect( CBaseEntity *pEntity );

	bool IsInRangeOfFountain( CDOTA_BaseNPC *pNPC );
	bool IsInRangeOfShop( CDOTA_BaseNPC *pNPC, DOTA_SHOP_TYPE iShopType );

	CBaseEntity *GetFountain( int iTeam );

	// Key Values Data (Heroes, Abilities, etc...)
	KeyValues *GetHeroesKeyValues()					{ return m_pHeroesKeyValues; }
	KeyValues *GetUnitsKeyValues()					{ return m_pUnitsKeyValues; }
	KeyValues *GetAbilitiesKeyValues()				{ return m_pAbilitiesKeyValues; }

	float GetTimeOfDay()	{ return m_fTimeOfDay; }
	float GetDOTATime();
	void GameThink();
	#ifdef GAME_DLL
		void SpawnCreeps();
		void SpawnCreeps_Helper( CDOTA_NPCSpawner *spawner, int damage_upgrade, int health_upgrade, int iUnits, int side, char* script );
		void SpawnCreeps_Upgrade( CDOTA_BaseNPC *spawner, int damage_upgrade, int health_upgrade, int side );
		void SetFirstTowerState( );
		void DeliverGoldToPlayers( );
		void AddCreepUpgradeState( int upgrade );
	#endif
	void ForceGameStart();
	void ForceCreepSpawn();
	bool GetCreepUpgradeState( int upgrade);

private:

	float m_flGoldTime;
	unsigned short m_nGameState;
	float m_flCreepSpawntime;
	float m_flGameStartTime;
	int m_iWaves;
	int m_iLaneState;
	int m_iUpgradePower;
	int m_iCreepUpgradeState;

	bool LoadKeyValuesFiles();
	void DestroyKeyValuesFiles();

	CNetworkArray( CDOTA_EntityRedirect, m_EntityRedirects, MAX_ENTITY_REDIRECTS );

	// Cached shop entities
	CNetworkHandle( CBaseEntity, m_hGoodGuyShop );
	CNetworkHandle( CBaseEntity, m_hBadGuyShop );
	CNetworkHandle( CBaseEntity, m_hSideShop1 );
	CNetworkHandle( CBaseEntity, m_hSideShop2 );
	CNetworkHandle( CBaseEntity, m_hSecretShop1 );
	CNetworkHandle( CBaseEntity, m_hSecretShop2 );

	CNetworkHandle( CBaseEntity, m_hGoodGuyFountain );
	CNetworkHandle( CBaseEntity, m_hBadGuyFountain );

	CNetworkVar( float, m_fTimeOfDay ); // 0.0 and 1.0 is midnight, 0.5 is noon

	// Key values files.
	KeyValues	*m_pHeroesKeyValues;
	KeyValues	*m_pUnitsKeyValues;
	KeyValues	*m_pAbilitiesKeyValues;

#ifdef CLIENT_DLL

	DECLARE_CLIENTCLASS_NOBASE(); // This makes datatables able to access our private vars.

#else

	DECLARE_SERVERCLASS_NOBASE(); // This makes datatables able to access our private vars.

	virtual void			Think( void );

	virtual bool			ClientCommand( CBaseEntity *pEdict, const CCommand &args );
	virtual void			PlayerSpawn( CBasePlayer *pPlayer );

	virtual void			InitDefaultAIRelationships( void );
	virtual const char*		AIClassText(int classType);

	virtual const char *GetGameDescription( void ) { return "Defense of the Ancients"; }

	// Ammo
	virtual void			PlayerThink( CBasePlayer *pPlayer );

	void					DefineCombatProficiencies( void );

	HSCRIPT GetScriptScope( void ) { return m_ScriptScope; }
	
public:

	void AddEntityRedirect( CBaseEntity *pEntity, CBaseEntity *pHighlightEntity, CBaseEntity *pSelectionEntity );
	void RemoveEntityRedirect( CBaseEntity *pEntity );

private:

	int						DefaultFOV( void ) { return 70; }

	HSCRIPT	m_hScript;
	CScriptScope m_ScriptScope;
	HSCRIPT	m_OnThink;
	CUtlVector< CDOTA_ReconnectInfo > m_reconnectinfos;

#endif
};


//-----------------------------------------------------------------------------
// Gets us at the DOTA game rules
//-----------------------------------------------------------------------------
inline CDOTAGamerules* DOTAGameRules()
{
	return static_cast<CDOTAGamerules*>(g_pGameRules);
}

extern ConVar dota_camera_fov;

#endif // DOTA_GAMERULES_H
