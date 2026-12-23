//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ====
//
// Purpose: DOTA gamerules.
//
//=============================================================================

#include "cbase.h"
#include "ammodef.h"
#include "dota_shareddefs.h"
#include "dota_gamerules.h"
#include "particle_parse.h"
#include "particles/particles.h"
#include "vscript_shared.h"
#include "coordsize.h"
#include "filesystem.h"
#include "matchmaking/imatchframework.h"

#ifdef CLIENT_DLL

	#include "dota_soundenvelope_manager.h"

#else
	#include "player.h"
	#include "game.h"
	#include "gamerules.h"
	#include "teamplay_gamerules.h"
	#include "player.h"
	#include "voice_gamemgr.h"
	#include "globalstate.h"
	#include "dota_team.h"
	#include "dota_npc_base.h"
	#include "dota_projectile.h"
	#include "vscript/ivscript.h"
	#include "collisionutils.h"
	#include "dota_utils.h"
	#include "dota_npc_hero.h"
	#include "ai_basenpc.h"
	#include "ai_localnavigator.h"
	#include "ai_network.h"
	#include "ai_node.h"
	#include "ai_link.h"
	#include "props.h"
	#include "dota_player_resource.h"
	#include "dota_player.h"
	#include "dota_npc_building.h"
	#include "dota_gridnav.h"
	#include "dota_npc_shop.h"
#endif

#include "debugoverlay_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar dota_shop_range( "dota_shop_range", "800.0", FCVAR_CHEAT | FCVAR_REPLICATED, "Range at which you're considered to be 'at' a home/side/secret shop" );
ConVar dota_time_of_day_rate( "dota_time_of_day_rate", "0.01", FCVAR_CHEAT | FCVAR_REPLICATED, "Rate at which time of day changes relative to game seconds" );

#define DOTA_GAMERULES_SCRIPT "dota_gamerules"

#define DOTA_GOLD_TICK_TIME 0.875
#define DOTA_GOLD_PER_TICK 1

#define DOTA_PRE_GAME_TIME 120.0
#define DOTA_CREEP_SPAWN_INTERVAL 30.0

#define DOTA_SIEGE_WAVE_INTERVAL 7
#define DOTA_EXTRA_MELEE_INTERVAL 999
#define DOTA_EXTRA_RANGED_SIEGE_TIME 2699

#define DOTA_MELEE_UNITS_PER_WAVE 3
#define DOTA_RANGED_UNITS_PER_WAVE 1
#define DOTA_SIEGE_UNITS_PER_WAVE 1

#define DOTA_UNIT_UPGRADE_INTERVAL 450
#define DOTA_UNIT_UPGRADE_MAX 30

#define DOTA_MELEE_UPGRADE_DAMAGE 1
#define DOTA_MELEE_UPGRADE_HEALTH 10

#define DOTA_RANGED_UPGRADE_DAMAGE 2
#define DOTA_RANGED_UPGRADE_HEALTH 10

#define DOTA_MELEE_UPGRADE_DAMAGE_UPGRADED 2
#define DOTA_MELEE_UPGRADE_HEALTH_UPGRADED 19

#define DOTA_RANGED_UPGRADE_DAMAGE_UPGRADED 3
#define DOTA_RANGED_UPGRADE_HEALTH_UPGRADED 18

#define SPAWNER_LANE_TOP 0
#define SPAWNER_LANE_MID 1
#define SPAWNER_LANE_BOT 2
#define SIDE_GOOD 0
#define SIDE_BAD 1

#define UPGRADED_NONE 0
#define UPGRADED_BAD_BOT_MELEE 1
#define UPGRADED_BAD_BOT_RANGE 2
#define UPGRADED_BAD_MID_MELEE 4
#define UPGRADED_BAD_MID_RANGE 8
#define UPGRADED_BAD_TOP_MELEE 16
#define UPGRADED_BAD_TOP_RANGE 32
#define UPGRADED_GOOD_BOT_MELEE 64
#define UPGRADED_GOOD_BOT_RANGE 128
#define UPGRADED_GOOD_MID_MELEE 256
#define UPGRADED_GOOD_MID_RANGE 512
#define UPGRADED_GOOD_TOP_MELEE 1024
#define UPGRADED_GOOD_TOP_RANGE 2048

#define MEGA UPGRADED_GOOD_BOT_MELEE | UPGRADED_GOOD_BOT_RANGE | UPGRADED_GOOD_MID_MELEE | UPGRADED_GOOD_MID_RANGE | UPGRADED_GOOD_TOP_MELEE | UPGRADED_GOOD_TOP_RANGE


REGISTER_GAMERULES_CLASS( CDOTAGamerules );

#ifdef CLIENT_DLL
BEGIN_NETWORK_TABLE_NOBASE( CDOTA_EntityRedirect, DT_DOTA_EntityRedirect )
	RecvPropEHandle( RECVINFO( m_hEntity ) ),
	RecvPropEHandle( RECVINFO( m_hHighlightEntity ) ),
	RecvPropEHandle( RECVINFO( m_hSelectionEntity ) ),
END_NETWORK_TABLE()
#else
BEGIN_NETWORK_TABLE_NOBASE( CDOTA_EntityRedirect, DT_DOTA_EntityRedirect )
	SendPropEHandle( SENDINFO( m_hEntity ) ),
	SendPropEHandle( SENDINFO( m_hHighlightEntity ) ),
	SendPropEHandle( SENDINFO( m_hSelectionEntity ) ),
END_NETWORK_TABLE()
#endif

#ifdef CLIENT_DLL
BEGIN_NETWORK_TABLE_NOBASE( CDOTAGamerules, DT_DOTAGamerules )
	RecvPropArray3( RECVINFO_ARRAY( m_EntityRedirects ), RecvPropDataTable( RECVINFO_DT( m_EntityRedirects[0] ), 0, &REFERENCE_RECV_TABLE( DT_DOTA_EntityRedirect ) ) ),
	RecvPropEHandle( RECVINFO( m_hGoodGuyFountain ) ),
	RecvPropEHandle( RECVINFO( m_hBadGuyFountain ) ),
	RecvPropEHandle( RECVINFO( m_hGoodGuyShop ) ),
	RecvPropEHandle( RECVINFO( m_hBadGuyShop ) ),
	RecvPropEHandle( RECVINFO( m_hSideShop1 ) ),
	RecvPropEHandle( RECVINFO( m_hSideShop2 ) ),
	RecvPropEHandle( RECVINFO( m_hSecretShop1 ) ),
	RecvPropEHandle( RECVINFO( m_hSecretShop2 ) ),
	RecvPropFloat( RECVINFO( m_fTimeOfDay ) ),
END_NETWORK_TABLE()
#else
BEGIN_NETWORK_TABLE_NOBASE( CDOTAGamerules, DT_DOTAGamerules )
	SendPropArray3( SENDINFO_ARRAY3( m_EntityRedirects ), SendPropDataTable( SENDINFO_DT( m_EntityRedirects ), &REFERENCE_SEND_TABLE( DT_DOTA_EntityRedirect ) ) ),	
	SendPropEHandle( SENDINFO( m_hGoodGuyFountain ) ),
	SendPropEHandle( SENDINFO( m_hBadGuyFountain ) ),
	SendPropEHandle( SENDINFO( m_hGoodGuyShop ) ),
	SendPropEHandle( SENDINFO( m_hBadGuyShop ) ),
	SendPropEHandle( SENDINFO( m_hSideShop1 ) ),
	SendPropEHandle( SENDINFO( m_hSideShop2 ) ),
	SendPropEHandle( SENDINFO( m_hSecretShop1 ) ),
	SendPropEHandle( SENDINFO( m_hSecretShop2 ) ),
	SendPropFloat( SENDINFO( m_fTimeOfDay ), 32, SPROP_CHANGES_OFTEN ),
END_NETWORK_TABLE()
#endif


LINK_ENTITY_TO_CLASS( dota_gamerules, CDOTAGamerulesProxy );
IMPLEMENT_NETWORKCLASS_ALIASED( DOTAGamerulesProxy, DT_DOTAGamerulesProxy )

ConVar dota_camera_fov( "dota_camera_fov", "65", FCVAR_DEVELOPMENTONLY | FCVAR_CHEAT | FCVAR_REPLICATED );

ConVar suitcharger( "suitcharger", "0", FCVAR_DEVELOPMENTONLY | FCVAR_CHEAT | FCVAR_REPLICATED );

#ifdef CLIENT_DLL
	void RecvProxy_DOTAGamerules( const RecvProp *pProp, void **pOut, void *pData, int objectID )
	{
		CDOTAGamerules *pRules = DOTAGameRules();
		Assert( pRules );
		*pOut = pRules;
	}

	BEGIN_RECV_TABLE( CDOTAGamerulesProxy, DT_DOTAGamerulesProxy )
		RecvPropDataTable( "dota_gamerules_data", 0, 0, &REFERENCE_RECV_TABLE( DT_DOTAGamerules ), RecvProxy_DOTAGamerules )
	END_RECV_TABLE()
#else
	void* SendProxy_DOTAGamerules( const SendProp *pProp, const void *pStructBase, const void *pData, CSendProxyRecipients *pRecipients, int objectID )
	{
		CDOTAGamerules *pRules = DOTAGameRules();
		Assert( pRules );
		pRecipients->SetAllRecipients();
		return pRules;
	}

	BEGIN_SEND_TABLE( CDOTAGamerulesProxy, DT_DOTAGamerulesProxy )
		SendPropDataTable( "dota_gamerules_data", 0, &REFERENCE_SEND_TABLE( DT_DOTAGamerules ), SendProxy_DOTAGamerules )
	END_SEND_TABLE()
#endif

#ifdef CLIENT_DLL


#endif

void PrecacheParticleFileAndSystems( const char *pParticleSystemFile );
void PrecacheGameSoundsFile( const char *pSoundFile );

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : iDmgType - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
int CDOTAGamerules::Damage_GetTimeBased( void )
{
	return BaseClass::Damage_GetTimeBased();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : iDmgType - 
// Output :		bool
//-----------------------------------------------------------------------------
bool CDOTAGamerules::Damage_IsTimeBased( int iDmgType )
{
	return BaseClass::Damage_IsTimeBased( iDmgType );
}

CBaseEntity *CDOTAGamerules::GetEntityHighlightRedirect( CBaseEntity *pEntity )
{
	if ( pEntity == NULL )
		return NULL;

	for ( int i = 0; i < MAX_ENTITY_REDIRECTS; i++ )
	{
		CBaseEntity *pRedirectEntity =  m_EntityRedirects[i].m_hEntity;
		if ( pRedirectEntity == pEntity )
		{
			return m_EntityRedirects[i].m_hHighlightEntity;
		}		
	}

	return pEntity;
}

CBaseEntity *CDOTAGamerules::GetEntitySelectionRedirect( CBaseEntity *pEntity )
{
	if ( pEntity == NULL )
		return NULL;

	for ( int i = 0; i < MAX_ENTITY_REDIRECTS; i++ )
	{
		CBaseEntity *pRedirectEntity =  m_EntityRedirects[i].m_hEntity;
		if ( pRedirectEntity == pEntity )
		{
			return m_EntityRedirects[i].m_hSelectionEntity;
		}		
	}

	return pEntity;
}

float DistanceBetweenEntities( CBaseEntity *pEnt1, CBaseEntity *pEnt2 )
{
	if ( pEnt1 == NULL || pEnt2 == NULL )
		return -1.0f;

	return ( pEnt1->GetAbsOrigin() - pEnt2->GetAbsOrigin() ).Length();
}

bool CDOTAGamerules::IsInRangeOfShop( CDOTA_BaseNPC *pNPC,  DOTA_SHOP_TYPE iShopType )
{
	if ( pNPC->GetOwnerEntity() == NULL )
		return false;

	switch ( iShopType )
	{
		case DOTA_SHOP_HOME:
		{
			if ( ( pNPC->GetOwnerEntity()->GetTeamNumber() == DOTA_TEAM_GOODGUYS ) && 
				 ( DistanceBetweenEntities( pNPC, m_hGoodGuyShop ) < dota_shop_range.GetFloat() ) )
			{
				return true;
			}

			if ( ( pNPC->GetOwnerEntity()->GetTeamNumber() == DOTA_TEAM_BADGUYS ) && 
			   ( DistanceBetweenEntities( pNPC, m_hBadGuyShop ) < dota_shop_range.GetFloat() ) )
			{
				return true;
			}

			return false;
		}

		case DOTA_SHOP_SIDE:
		{
			return ( DistanceBetweenEntities( pNPC, m_hSideShop1 ) < dota_shop_range.GetFloat() ) ||
				   ( DistanceBetweenEntities( pNPC, m_hSideShop2 ) < dota_shop_range.GetFloat() );
		}

		case DOTA_SHOP_SECRET:
		{
			return ( DistanceBetweenEntities( pNPC, m_hSecretShop1 ) < dota_shop_range.GetFloat() ) ||
				   ( DistanceBetweenEntities( pNPC, m_hSecretShop2 ) < dota_shop_range.GetFloat() );
		}
	}

	return false;
}

bool CDOTAGamerules::IsInRangeOfFountain( CDOTA_BaseNPC *pNPC )
{
	if ( pNPC->GetOwnerEntity()->GetTeamNumber() == DOTA_TEAM_GOODGUYS )
	{
		return DistanceBetweenEntities( pNPC, m_hGoodGuyFountain ) < dota_shop_range.GetFloat();
	}
	else
	{
		return DistanceBetweenEntities( pNPC, m_hBadGuyFountain ) < dota_shop_range.GetFloat();
	}
}

CBaseEntity *CDOTAGamerules::GetFountain( int iTeam )
{
	if ( iTeam == DOTA_TEAM_GOODGUYS )
	{
		return m_hGoodGuyFountain;
	}
	else if ( iTeam == DOTA_TEAM_BADGUYS )
	{
		return m_hBadGuyFountain;
	}
	
	return NULL;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : Returns true on success, false on failure
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------

char *sTeamNames[] =
{
	"Unassigned",
	"Spectator",
};

CDOTAGamerules::CDOTAGamerules()
{
#ifdef GAME_DLL
	g_Teams.Purge();	// just in case

	// Create the team managers
	int i;
	for ( i = 0; i < 2; i++ )	// Unassigned and Spectators
	{
		CDOTATeam *pTeam = static_cast<CDOTATeam*>(CreateEntityByName( "dota_team" ));
		pTeam->Init( sTeamNames[i], i );

		g_Teams.AddToTail( pTeam );
	}

	CDOTATeam *pTeam = static_cast<CDOTATeam*>(CreateEntityByName( "dota_team" ));
	pTeam->Init( "good guys", DOTA_TEAM_GOODGUYS );

	g_Teams.AddToTail( pTeam );

	pTeam = static_cast<CDOTATeam*>(CreateEntityByName( "dota_team" ));
	pTeam->Init( "bad guys", DOTA_TEAM_BADGUYS );

	g_Teams.AddToTail( pTeam );

	m_reconnectinfos.RemoveAll();
#endif

	// Key Values.
	m_pHeroesKeyValues = NULL;
	m_pUnitsKeyValues = NULL;
	m_pAbilitiesKeyValues = NULL;


	m_flGoldTime = 0.0;
	m_nGameState = DOTA_GAMERULES_STATE_PRE_GAME;
	m_flCreepSpawntime = 0.0;
	m_flGameStartTime = DOTA_PRE_GAME_TIME;
	m_iWaves = 0;
	m_iLaneState = 0;
	m_iUpgradePower = 0;
	m_iCreepUpgradeState = 0;

	LoadKeyValuesFiles();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : Returns true on success, false on failure
//-----------------------------------------------------------------------------
bool CDOTAGamerules::Init()
{
	// This is server-only
	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDOTAGamerules::Shutdown()
{
	DestroyKeyValuesFiles();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : Returns true on success, false on failture
//-----------------------------------------------------------------------------
bool CDOTAGamerules::LoadKeyValuesFiles()
{
	DestroyKeyValuesFiles();

	// Create a key values buffer and load the heroes file.
	m_pHeroesKeyValues = new KeyValues( "DOTAHeroes" );
	if ( !m_pHeroesKeyValues )
	{
		Warning( "Failed to create a DOTA heroes key value buffer.\n" );
		return false;
	}

	if ( !m_pHeroesKeyValues->LoadFromFile( ( IBaseFileSystem* )filesystem, DOTA_HERO_HEROES_FILE, "GAME" ) )
	{
		Warning( "Failed to load %s!\n", DOTA_HERO_HEROES_FILE );
		return false;
	}

	// Create a key values buffer and load the heroes file.
	m_pUnitsKeyValues = new KeyValues( "DOTAUnits" );
	if ( !m_pUnitsKeyValues )
	{
		Warning( "Failed to create a DOTA units key value buffer.\n" );
		return false;
	}

	if ( !m_pUnitsKeyValues->LoadFromFile( ( IBaseFileSystem* )filesystem, DOTA_HERO_UNITS_FILE, "GAME" ) )
	{
		Warning( "Failed to load %s!\n", DOTA_HERO_UNITS_FILE );
		return false;
	}

	// Create a key values buffer and load the abilities file.
	m_pAbilitiesKeyValues = new KeyValues( "DOTAAbilities" );
	if ( !m_pAbilitiesKeyValues )
	{
		Warning( "Failed to create a DOTA abilities key value buffer.\n" );
		return false;
	}

	if ( !m_pAbilitiesKeyValues->LoadFromFile( ( IBaseFileSystem* )filesystem, DOTA_ABILITIES_FILE, "GAME" ) )
	{
		Warning( "Failed to load %s!\n", DOTA_ABILITIES_FILE );
		return false;
	}
	if ( !m_pAbilitiesKeyValues->LoadFromFile( ( IBaseFileSystem* )filesystem, DOTA_ITEMS_FILE, "GAME" ) )
	{
		Warning( "Failed to load %s!\n", DOTA_ITEMS_FILE );
		return false;
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDOTAGamerules::DestroyKeyValuesFiles()
{
	// Destroy the heroes key values data.
	if ( m_pHeroesKeyValues )
	{
		m_pHeroesKeyValues->deleteThis();
		m_pHeroesKeyValues = NULL;
	}

	// Destroy the abilities key values data.
	if ( m_pAbilitiesKeyValues )
	{
		m_pAbilitiesKeyValues->deleteThis();
		m_pAbilitiesKeyValues = NULL;
	}

	// Destroy the neutrals key values data.
	if ( m_pUnitsKeyValues )
	{
		m_pUnitsKeyValues->deleteThis();
		m_pUnitsKeyValues = NULL;
	}
}

#ifdef CLIENT_DLL //{

#else //}{

	//HSCRIPT Thinker_Create( HSCRIPT hCaster, HSCRIPT hAbility, const char *pScriptName, HSCRIPT hTable, Vector vOrigin, int iTeam, bool bExactPosition );

	extern bool		g_fGameOver;

	class CVoiceGameMgrHelper : public IVoiceGameMgrHelper
	{
	public:
		virtual bool		CanPlayerHearPlayer( CBasePlayer *pListener, CBasePlayer *pTalker, bool &bProximity )
		{	
			if ( pListener->InSameTeam( pTalker ) )
				return true;

			return false;
		}
	};
	CVoiceGameMgrHelper g_VoiceGameMgrHelper;
	IVoiceGameMgrHelper *g_pVoiceGameMgrHelper = &g_VoiceGameMgrHelper;
	
	//-----------------------------------------------------------------------------
	// Purpose: called each time a player uses a "cmd" command
	// Input  : *pEdict - the player who issued the command
	//			Use engine.Cmd_Argv,  engine.Cmd_Argv, and engine.Cmd_Argc to get 
	//			pointers the character string command.
	//-----------------------------------------------------------------------------
	bool CDOTAGamerules::ClientCommand( CBaseEntity *pEdict, const CCommand &args )
	{
		if( BaseClass::ClientCommand( pEdict, args ) )
			return true;

		CBasePlayer *pPlayer = (CBasePlayer *) pEdict;

		if ( pPlayer->ClientCommand( args ) )
			return true;

		return false;
	}

	//-----------------------------------------------------------------------------
	// Purpose: Player has just spawned. Equip them.
	//-----------------------------------------------------------------------------
	void CDOTAGamerules::PlayerSpawn( CBasePlayer *pPlayer )
	{
		CDOTAPlayer *pDOTAPlayer = ToDOTAPlayer( pPlayer );

		for( int i = 0; i < m_reconnectinfos.Count(); i ++ )
		{
			if ( m_reconnectinfos[i].m_PlayerID == pDOTAPlayer->GetSteamIDAsUInt64() )
			{
				CDOTA_BaseNPC *pNPC = ToDOTABaseNPC( UTIL_EntityByIndex( m_reconnectinfos[i].m_iUnitControlled ) );

				pDOTAPlayer->ChangeTeam( m_reconnectinfos[i].m_iTeam );
				pDOTAPlayer->SetAssignedHero( pNPC );
				pNPC->SetControllableByPlayer( pPlayer->entindex() );
				g_pDOTAPlayerResource->SetSelectedHero( pPlayer->entindex(), pNPC->GetUnitName() );
				pNPC->SetOwnerEntity( pDOTAPlayer );
				pDOTAPlayer->SetGold( m_reconnectinfos[i].m_iGold );
				pDOTAPlayer->UpdateBotExistence();
				m_reconnectinfos.Remove( i );
				return;
			}
		}

		// New connection
		if ( IMatchSession *pMatchSession = g_pMatchFramework->GetMatchSession() )
		{
			KeyValues *pSettings = g_pMatchFramework->GetMatchSession()->GetSessionSettings();

			// Then assign unassigned players to the whichever side needs it more
			for( int iMachineCounter = 0; iMachineCounter != 64; ++iMachineCounter )
			{
				char szKey[128];
				Q_snprintf( szKey, sizeof( szKey ), "members/machine%d", iMachineCounter );

				KeyValues *pMachineKey = pSettings->FindKey( szKey );
				if( !pMachineKey )
					break;

				for( int iPlayerCounter = 0; iPlayerCounter != 64; ++iPlayerCounter )
				{
					Q_snprintf( szKey, sizeof( szKey ), "player%d", iPlayerCounter );
					KeyValues *pPlayerKey = pMachineKey->FindKey( szKey );
					if( !pPlayerKey )
						break;

					if ( pPlayerKey->GetUint64( "xuid" ) == pDOTAPlayer->GetSteamIDAsUInt64() )
					{
						if ( Q_stricmp( "goodguys", pPlayerKey->GetString( "game/team", "" ) ) == 0 )
						{
							pDOTAPlayer->ChangeTeam( DOTA_TEAM_GOODGUYS );
						}
						else
						{
							pDOTAPlayer->ChangeTeam( DOTA_TEAM_BADGUYS );
						}

						int iGoldAdjust = pPlayerKey->GetInt( "goldadjust", 0 );
						pDOTAPlayer->ModifyGoldInPurse( iGoldAdjust );
					}
				}
			}
		}
	}

	void InitBodyQue(void)
	{

	}

	//-----------------------------------------------------------------------------
	// Purpose: make a body que entry for the given ent so the ent can be respawned elsewhere
	// GLOBALS ASSUMED SET:  g_eoBodyQueueHead
	//-----------------------------------------------------------------------------
	void CopyToBodyQue( CBaseAnimating *pCorpse ) 
	{

	}

	bool CDOTAGamerules::ClientConnected( edict_t *pEntity, const char *pszName, const char *pszAddress, char *reject, int maxrejectlen )
	{
		return BaseClass::ClientConnected( pEntity, pszName, pszAddress, reject, maxrejectlen );
	}

	void CDOTAGamerules::ClientDisconnected( edict_t *pClient )
	{
		CDOTAPlayer *pPlayer = ToDOTAPlayer( GetContainingEntity( pClient ) );

		if( pPlayer && pPlayer->GetAssignedHero() )
		{
			CDOTA_ReconnectInfo info;

			info.m_iGold = pPlayer->GetGoldInPurse();
			info.m_iTeam = pPlayer->GetTeamNumber();
			info.m_PlayerID = pPlayer->GetSteamIDAsUInt64();
			info.m_iUnitControlled = pPlayer->GetAssignedHero()->entindex();
			m_reconnectinfos.AddToTail( info );

			( (CDOTA_BaseNPC *)pPlayer->GetAssignedHero())->ResetPlayerControls();
		}
	
		BaseClass::ClientDisconnected( pClient );
	}

	void CDOTAGamerules::DefineCombatProficiencies( void )
	{
		ResetCombatTypeProficiency();

		//HEROES
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_HERO, DOTA_NPC_COMBAT_CLASS_HERO, 100 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_HERO, DOTA_NPC_COMBAT_CLASS_MELEE, 100 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_HERO, DOTA_NPC_COMBAT_CLASS_RANGE, 100 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_HERO, DOTA_NPC_COMBAT_CLASS_MECHANICAL, 50 );

		//MELEE UNITS
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_MELEE, DOTA_NPC_COMBAT_CLASS_HERO, 75 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_MELEE, DOTA_NPC_COMBAT_CLASS_MELEE, 100 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_MELEE, DOTA_NPC_COMBAT_CLASS_RANGE, 100 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_MELEE, DOTA_NPC_COMBAT_CLASS_MECHANICAL, 70 );

		//RANAGE UNITS
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_RANGE, DOTA_NPC_COMBAT_CLASS_HERO, 50 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_RANGE, DOTA_NPC_COMBAT_CLASS_MELEE, 150 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_RANGE, DOTA_NPC_COMBAT_CLASS_RANGE, 150 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_RANGE, DOTA_NPC_COMBAT_CLASS_MECHANICAL, 35 );

		//MECHANICAL UNITS
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_MECHANICAL, DOTA_NPC_COMBAT_CLASS_HERO, 60 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_MECHANICAL, DOTA_NPC_COMBAT_CLASS_MELEE, 130 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_MECHANICAL, DOTA_NPC_COMBAT_CLASS_RANGE, 130 );
		DefineCombatTypeProficiency( DOTA_NPC_COMBAT_CLASS_MECHANICAL, DOTA_NPC_COMBAT_CLASS_MECHANICAL, 150 );

	}


	//------------------------------------------------------------------------------
	// Purpose : Initialize all default class relationships
	// Input   :
	// Output  :
	//------------------------------------------------------------------------------
	void CDOTAGamerules::InitDefaultAIRelationships( void )
	{
		DefineCombatProficiencies();
	}

	void CDOTAGamerules::AddEntityRedirect( CBaseEntity *pEntity, CBaseEntity *pHighlightEntity, CBaseEntity *pSelectionEntity )
	{
		for ( int i = 0; i < MAX_ENTITY_REDIRECTS; i++ )
		{
			CBaseEntity *pRedirectEntity = m_EntityRedirects[i].m_hEntity;
			if ( pRedirectEntity == NULL )
			{
				m_EntityRedirects.GetForModify(i).m_hEntity = pEntity ;
				m_EntityRedirects.GetForModify(i).m_hHighlightEntity = pHighlightEntity;
				m_EntityRedirects.GetForModify(i).m_hSelectionEntity = pSelectionEntity;
				return;
			}
		}

		Warning( "Attempted to add Entity Redirect but all slots are full!\n" );
	}

	void CDOTAGamerules::RemoveEntityRedirect( CBaseEntity *pEntity )
	{
		for ( int i = 0; i < MAX_ENTITY_REDIRECTS; i++ )
		{
			CBaseEntity *pRedirectEntity = m_EntityRedirects[i].m_hEntity;
			if ( pRedirectEntity == pEntity )
			{
				m_EntityRedirects.GetForModify(i).m_hEntity = NULL;
				m_EntityRedirects.GetForModify(i).m_hHighlightEntity = NULL;
				m_EntityRedirects.GetForModify(i).m_hSelectionEntity = NULL;
			}
		}
	}

	static void ScriptDispatchEffect( const char *pParticleName, HSCRIPT hEntity )
	{
		DispatchParticleEffect( pParticleName, PATTACH_ABSORIGIN_FOLLOW, ToEnt( hEntity ), 0 );
	}

	static void ScriptDispatchEffectLink( const char *pParticleName, HSCRIPT hEntity, HSCRIPT hOtherEntity )
	{
		DispatchParticleEffectLink( pParticleName, PATTACH_ABSORIGIN_FOLLOW, ToEnt( hEntity ), ToEnt( hOtherEntity ),  0 );
	}

	static void ScriptDispatchEffectLinkAttachment( const char *pParticleName, HSCRIPT hEntity, const char *pszAttachmentName1, HSCRIPT hOtherEntity )
	{
		int iAttachment1 = -1;
		CBaseEntity *pEntity = ToEnt( hEntity );
		if ( pEntity && pEntity->GetBaseAnimating() )
		{
			// Find the attachment point index
			iAttachment1 = pEntity->GetBaseAnimating()->LookupAttachment( pszAttachmentName1 );
			if ( iAttachment1 == -1 )
			{
				Warning("Model '%s' doesn't have attachment '%s' to attach particle system '%s' to.\n", STRING(pEntity->GetBaseAnimating()->GetModelName()), pszAttachmentName1, pParticleName );
				return;
			}
		}

		DispatchParticleEffectLink( pParticleName, PATTACH_POINT_FOLLOW, ToEnt( hEntity ), ToEnt( hOtherEntity ), iAttachment1 );
	}

	static void ScriptDispatchEffectPosition( const char *pParticleName, Vector vOrigin )
	{
		DispatchParticleEffect( pParticleName, vOrigin, vec3_angle );
	}

	static void ScriptDispatchEffectPositionLink( const char *pParticleName, Vector vOrigin, Vector vOrigin2 )
	{
		DispatchParticleEffect( pParticleName, vOrigin, vOrigin2, vec3_angle );
	}

	static void ScriptStopEffectOnEntity( const char *pParticleName,  HSCRIPT hEnt )
	{
		StopParticleEffect( ToEnt( hEnt ), pParticleName );
	}

	Vector FindClearPositionForUnit( HSCRIPT hUnit, Vector vSpot )
	{
		Vector vReturn;
		FindClearSpaceForUnit( ToEnt( hUnit ), vSpot, vReturn );

		return vReturn;
	}


	Vector FindClearRandomPositionAroundUnit( HSCRIPT hUnit, HSCRIPT hTargetUnit )
	{
		CDOTA_BaseNPC *pTargetNPC = ToDOTABaseNPC( ToEnt( hTargetUnit ) );
		CDOTA_BaseNPC *pNPC = ToDOTABaseNPC( ToEnt( hUnit ) );

		if ( pTargetNPC == NULL || pNPC == NULL )
			return vec3_origin;

		float flBoundingRadius = pTargetNPC->GetUnitCollisionRadius();

		QAngle angles;
		angles[YAW] = RandomFloat( 0, 359 );

		Vector vForward;
		AngleVectors( angles, &vForward );
		Vector vFinalPos = pTargetNPC->GetAbsOrigin() + vForward * ( flBoundingRadius + pNPC->GetUnitCollisionRadius() );
		
		return FindClearPositionForUnit( hUnit, vFinalPos );
	}

	

	void Script_PrecacheModel( const char *pModelname )
	{
		int iIndex = engine->PrecacheModel( pModelname );
		CBaseEntity::PrecacheModelComponents( iIndex );
	}

	HSCRIPT Script_CreateUnit( const char *pszScriptName, Vector vOrigin )
	{
		CDOTA_BaseNPC *pNPC = DOTA_Character_ScriptSpawn( pszScriptName, vOrigin );

		Vector vReturnPosition;
		

		if ( pNPC )
		{
			if ( FindClearSpaceForUnit( pNPC, vOrigin, vReturnPosition ) )
			{
				pNPC->SetAbsOrigin( vReturnPosition );
			}
		}

		return ToHScript( pNPC );
	}

	void CreateGroupOfUnits( const char *pszScriptName, Vector vOrigin, int iCount, HSCRIPT entities )
	{
		CUtlVector < EHANDLE > Units;

		for( int i = 0; i < iCount; i++ )
		{
			CDOTA_BaseNPC *pUnit = DOTA_Character_ScriptSpawn( pszScriptName, vOrigin );

			if ( pUnit )
			{
				char szEntName[256];
	
				V_strncpy( szEntName, STRING( pUnit->GetEntityName() ), ARRAYSIZE(szEntName) );
				char *pAmpersand = V_strrchr( szEntName, '&' );
				if ( pAmpersand )
					*pAmpersand = 0;

				g_pScriptVM->SetValue( entities, szEntName, ToHScript( pUnit ) );

				Units.AddToTail( pUnit );
			}
		}

		for ( int nUnit = 0; nUnit < Units.Count(); ++nUnit )
		{
			CBaseEntity *pUnit = Units[nUnit].Get();
			Vector vUnitPos = pUnit->GetAbsOrigin();
			int nTileX = g_GridNav.WorldToGridPosX( vUnitPos.x );
			int nTileY = g_GridNav.WorldToGridPosY( vUnitPos.y );
			int nSpawnTileX, nSpawnTileY;
			CFindClosePassableCellPhysicalFilter filter( pUnit );
			g_GridNav.FindClosePassableCell( nTileX, nTileY, nTileX, nTileY, nSpawnTileX, nSpawnTileY, &filter );

			pUnit->SetAbsOrigin( filter.m_vReturnPosition );
		}
	}

	void EmitSound( const char *pszSoundName )
	{
		CBroadcastRecipientFilter filter;

		UserMessageBegin( filter, "SendAudio" );
			WRITE_STRING( pszSoundName ); 
		MessageEnd();
	}

	HSCRIPT GetGameRulesScope( void )
	{
		return DOTAGameRules()->GetScriptScope();
	}

	void ScriptAddEntityRedirect( HSCRIPT hEntity, HSCRIPT hHighlightEntity, HSCRIPT hSelectionEntity )
	{
		if ( DOTAGameRules() )
		{
			DOTAGameRules()->AddEntityRedirect( ToEnt( hEntity), ToEnt( hHighlightEntity ), ToEnt( hSelectionEntity ) );
		}
	}

	void ScriptRemoveEntityRedirect( HSCRIPT hEntity )
	{
		if ( DOTAGameRules() )
		{
			DOTAGameRules()->RemoveEntityRedirect( ToEnt( hEntity) );
		}
	}

	Vector ScriptFindClearSpaceForUnit( HSCRIPT hEntity, Vector vPos )
	{
		Vector vReturn;
		FindClearSpaceForUnit( ToEnt( hEntity ), vPos, vReturn );

		return vReturn;
	}

	//------------------------------------------------------------------------------
	// Purpose : Return classify text for classify type
	// Input   :
	// Output  :
	//------------------------------------------------------------------------------
	const char* CDOTAGamerules::AIClassText(int classType)
	{
		switch (classType)
		{
			case CLASS_NONE:			return "CLASS_NONE";
			default:					return "MISSING CLASS in ClassifyText()";
		}
	}

	void CDOTAGamerules::PlayerThink( CBasePlayer *pPlayer )
	{
	}

	void CDOTAGamerules::Think( void )
	{
		BaseClass::Think();

		m_fTimeOfDay += gpGlobals->frametime * dota_time_of_day_rate.GetFloat();
		while ( m_fTimeOfDay > 1.0f )
		{
			m_fTimeOfDay -= 1.0f;
		}

		if ( m_OnThink )
		{
			m_ScriptScope.Call( m_OnThink );
		}
		GameThink();
	}

	void CDOTAGamerules::CallScriptFunction( const char *pszScriptFunc )
	{
		HSCRIPT ScriptFunc = m_ScriptScope.LookupFunction( pszScriptFunc );

		m_ScriptScope.Call( ScriptFunc );
		m_ScriptScope.ReleaseFunction( ScriptFunc );
	}

#endif //} !CLIENT_DLL

	bool IsClient( void )
	{
#ifdef CLIENT_DLL
		return true;
#else
		return false;
#endif
	}

	bool IsServer( void )
	{
#ifdef CLIENT_DLL
			return false;
#else
			return true;
#endif
	}

	Vector ScriptCalcClosestPointOnLine( Vector P, Vector vLineA, Vector vLineB )
	{
		Vector vClosest;
		CalcClosestPointOnLine( P, vLineA, vLineB, vClosest );

	/*	NDebugOverlay::Box( P, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), 255, 0, 0, 255, 1 );
		debugoverlay->AddBoxOverlay( vLineA, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), vec3_angle, 0, 255, 0, 255, 1 );
		debugoverlay->AddBoxOverlay( vLineB, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), vec3_angle, 0, 0, 255, 255, 1 );
		debugoverlay->AddBoxOverlay( vClosest, Vector( -8, -8, -8 ), Vector( 8, 8, 8 ), vec3_angle, 255, 255, 255, 255, 1 );*/

		return vClosest;
	}

	void CDOTAGamerules::RegisterScriptFunctions( void )
	{
		VScriptRunScript( "utils", false );

		ScriptRegisterFunctionNamed( g_pScriptVM, IsClient, "IsClient", "Is this script running on the client" );
		ScriptRegisterFunctionNamed( g_pScriptVM, IsServer, "IsServer", "Is this script running on the server" );


#ifdef GAME_DLL
	
		ScriptRegisterFunctionNamed( g_pScriptVM, Projectile_Create, "CreateProjectile", "Creates a Projectile" );
		ScriptRegisterFunctionNamed( g_pScriptVM, Projectile_Homing_Create, "CreateHomingProjectile", "Creates a homing Projectile" );
		//ScriptRegisterFunctionNamed( g_pScriptVM, Thinker_Create, "CreateThinker", "Creates a Thinker entity" );

		ScriptRegisterFunctionNamed( g_pScriptVM, ScriptDispatchEffect, "ParticleEffect", "Creates a particle effect" );
		ScriptRegisterFunctionNamed( g_pScriptVM, ScriptDispatchEffectPosition, "ParticleEffectPosition", "Creates a particle effect at a location" );
		ScriptRegisterFunctionNamed( g_pScriptVM, ScriptDispatchEffectPositionLink, "ParticleEffectPositionLink", "Creates a particle effect at a location" );
		ScriptRegisterFunctionNamed( g_pScriptVM, ScriptDispatchEffectLink, "ParticleEffectLink", "Creates a particle effect that links between two entities" );
		ScriptRegisterFunctionNamed( g_pScriptVM, ScriptDispatchEffectLinkAttachment, "ParticleEffectLinkAttachment", "Creates a particle effect that links between two entities with an attachment" );
		ScriptRegisterFunctionNamed( g_pScriptVM, ScriptStopEffectOnEntity, "StopParticleEffect", "Stops a particle effect on an entity" );
		ScriptRegisterFunctionNamed( g_pScriptVM, ScriptCalcClosestPointOnLine, "CalcClosestPointOnLine", "Returns the closest point on a line" );
		ScriptRegisterFunctionNamed( g_pScriptVM, FindClearPositionForUnit, "FindClearPositionForUnit", "Finds a clear spot that this unit can fit in" );
		ScriptRegisterFunctionNamed( g_pScriptVM, FindClearRandomPositionAroundUnit, "FindClearRandomPositionAroundUnit", "Finds a clear spot that around a unit that this unit can fit in" );
		
		ScriptRegisterFunctionNamed( g_pScriptVM, Script_PrecacheModel, "PrecacheModel", "Precaches a Model" );

		ScriptRegisterFunctionNamed( g_pScriptVM, Script_CreateUnit, "CreateUnit", "Creates an NPC using a script and a position" );

		ScriptRegisterFunctionNamed( g_pScriptVM, PrecacheParticleSystem, "PrecacheParticleSystem", "Precaches a particle system" );

		ScriptRegisterFunctionNamed( g_pScriptVM, EmitSound, "EmitSound", "Emit Sound" );
		ScriptRegisterFunctionNamed( g_pScriptVM, CreateGroupOfUnits, "CreateGroupOfUnits", "Creates a group of units" );

		ScriptRegisterFunctionNamed( g_pScriptVM, UTIL_ScriptSendEventMessage, "SendEventMessage", "Sends an overhead message to the client" );
		ScriptRegisterFunctionNamed( g_pScriptVM, GetGameRulesScope, "GetGameRulesScope", "Gets the gamerules script" );

		ScriptRegisterFunctionNamed( g_pScriptVM, PrecacheParticleFileAndSystems, "PrecacheParticleFile", "Precaches a particle file and all its systems" );
		ScriptRegisterFunctionNamed( g_pScriptVM, PrecacheGameSoundsFile, "PrecacheGameSoundsFile", "Precaches a game sound files and all the items inside" );

		ScriptRegisterFunctionNamed( g_pScriptVM, ScriptAddEntityRedirect, "AddEntityRedirect", "Creates a highlight and selection redirect for an entity." );
		ScriptRegisterFunctionNamed( g_pScriptVM, ScriptRemoveEntityRedirect, "RemoveEntityRedirect", "Removes a highlight and selection redirect for an entity." );

		ScriptRegisterFunctionNamed( g_pScriptVM, ScriptFindClearSpaceForUnit, "FindClearSpaceForUnit", "Returns a valid location for a unit" );

#else

#endif

		BaseClass::RegisterScriptFunctions();
	}



// ------------------------------------------------------------------------------------ //
// Shared CDOTAGamerules implementation.
// ------------------------------------------------------------------------------------ //
bool CDOTAGamerules::ShouldCollide( int collisionGroup0, int collisionGroup1 )
{	
	return BaseClass::ShouldCollide( collisionGroup0, collisionGroup1 ); 
}



void CDOTAGamerules::LevelInitPreEntity()
{
	BaseClass::LevelInitPreEntity();

#ifdef GAME_DLL
/*	m_hScript = DOTA_VScriptCompileScript( DOTA_GAMERULES_SCRIPT, true );

	if ( m_hScript && m_hScript != INVALID_HSCRIPT )
	{
		m_ScriptScope.Init( "dota_gamerules_scope" );
		m_ScriptScope.Run( m_hScript );
	}

	m_OnThink = m_ScriptScope.LookupFunction( "OnThink" );*/
#endif
}


void CDOTAGamerules::LevelInitPostEntity()
{
#ifdef GAME_DLL
	// Find both the fountains
		CBaseEntity *pFountain = NULL;
	while ( ( pFountain = gEntList.FindEntityByClassname( pFountain, "ent_dota_fountain" ) ) != NULL )
	{
		if ( pFountain->GetTeamNumber() == DOTA_TEAM_GOODGUYS )
		{
			m_hGoodGuyFountain = pFountain;
		}
		else
		{
			m_hBadGuyFountain = pFountain;
		}
	}

	// Find all the shops
	CBaseEntity *pEnt = NULL;
	while ( ( pEnt = gEntList.FindEntityByClassname( pEnt, "ent_dota_shop" ) ) != NULL )
	{
		CDOTA_BaseNPC_Shop *pShop = dynamic_cast< CDOTA_BaseNPC_Shop * >( pEnt );
		switch ( pShop->GetShopType() )
		{
			case DOTA_SHOP_HOME:
			{
				if ( pShop->GetDistanceToEntity( m_hGoodGuyFountain ) < pShop->GetDistanceToEntity( m_hBadGuyFountain ) )
					m_hGoodGuyShop = pShop;
				else
					m_hBadGuyShop = pShop;

				break;
			}

			case DOTA_SHOP_SIDE:
			{
				if ( m_hSideShop1 == NULL )
					m_hSideShop1 = pShop;
				else
					m_hSideShop2 = pShop;

				break;
			}

			case DOTA_SHOP_SECRET:
			{
				if ( m_hSecretShop1 == NULL )
					m_hSecretShop1 = pShop;
				else
					m_hSecretShop2 = pShop;

				break;
			}
		}
	}
#endif
}

void CDOTAGamerules::LevelShutdownPreEntity()
{
	BaseClass::LevelShutdownPreEntity();

#ifdef CLIENT_DLL
	DOTASoundEnvelopeManager()->Shutdown();
#else
	m_hGoodGuyFountain = NULL;
	m_hBadGuyFountain = NULL;

	m_hGoodGuyShop = NULL;
	m_hBadGuyShop = NULL;
	m_hSideShop1 = NULL;
	m_hSideShop2 = NULL;
	m_hSecretShop1 = NULL;
	m_hSecretShop2 = NULL;

	m_ScriptScope.ReleaseFunction( m_OnThink );
	m_ScriptScope.Term();
#endif
}

#ifndef CLIENT_DLL
void CDOTAGamerules::CreateStandardEntities()
{
	g_pDOTAPlayerResource = (CDOTA_PlayerResource*)CBaseEntity::Create( "dota_player_manager", vec3_origin, vec3_angle );
	g_pDOTAPlayerResource->AddEFlags( EFL_KEEP_ON_RECREATE_ENTITIES );

	CBaseEntity *pEnt = CBaseEntity::Create( "dota_gamerules", vec3_origin, vec3_angle );
	Assert( pEnt );
	pEnt->SetName( AllocPooledString("dota_gamerules" ) );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CDOTAGamerules::GetChatFormat( bool bTeamOnly, CBasePlayer *pPlayer )
{
	if ( !pPlayer )  // dedicated server output
	{
		return NULL;
	}

	const char *pszFormat = NULL;

	// team only
	if ( bTeamOnly == true )
	{
		if ( pPlayer->GetTeamNumber() == TEAM_SPECTATOR )
		{
			pszFormat = "DOTA_Chat_Spec";
		}
		else
		{
			if ( pPlayer->IsAlive() == false )
			{
				pszFormat = "DOTA_Chat_Team_Dead";
			}
			else
			{
				pszFormat = "DOTA_Chat_Team";
			}
		}
	}
	// everyone
	else
	{	
		if ( pPlayer->GetTeamNumber() == TEAM_SPECTATOR )
		{
			pszFormat = "DOTA_Chat_AllSpec";	
		}
		else
		{
			pszFormat = "DOTA_Chat_All";
		}
	}

	return pszFormat;
}


#endif//CLIENT_DLL

// ------------------------------------------------------------------------------------ //
// Global functions.
// ------------------------------------------------------------------------------------ //
CAmmoDef *GetAmmoDef()
{
	static CAmmoDef def;
	static bool bInitted = false;
	
	if ( !bInitted )
	{
		bInitted = true;
	}

	return &def;
}

void CDOTAGamerules::ClientCommandKeyValues( edict_t *pEntity, KeyValues *pKeyValues )
{
#ifdef GAME_DLL

	CDOTAPlayer *pPlayer = ( CDOTAPlayer * )CBaseEntity::Instance( pEntity );

	if ( pPlayer == NULL )
		return;

	char const *szCommand = pKeyValues->GetName();

	if ( FStrEq( szCommand, "CameraPosition" ) )
	{
		// Player is communicating camera position
		Vector vPlayerPos = pPlayer->GetAbsOrigin();
		vPlayerPos.x = pKeyValues->GetFloat( "x" );
		vPlayerPos.y = pKeyValues->GetFloat( "y" );
		pPlayer->SetAbsOrigin( vPlayerPos );
	}
	else if ( FStrEq( szCommand, "MapLine" ) )
	{
		// Player is drawing on the minimap
		CTeamRecipientFilter filterbroadcast( pPlayer->GetTeamNumber() );
		filterbroadcast.RemoveRecipientByPlayerIndex( pPlayer->entindex() );
		int X = pKeyValues->GetInt( "x" );
		int Y = pKeyValues->GetInt( "y" );

		UserMessageBegin( filterbroadcast, "MapLine" );
			WRITE_SHORT( pPlayer->entindex() );
			WRITE_SBITLONG( X, COORD_INTEGER_BITS-1 );
			WRITE_SBITLONG( Y, COORD_INTEGER_BITS-1 );
			WRITE_BOOL( pKeyValues->GetBool( "initial") );
		MessageEnd();
	}
	else if ( FStrEq( szCommand, "MapPing" ) )
	{
		// Player is pinging
		int x = pKeyValues->GetInt( "x" );
		int y = pKeyValues->GetInt( "y" );

		CTeamRecipientFilter filterbroadcast( pPlayer->GetTeamNumber() );
		filterbroadcast.RemoveRecipientByPlayerIndex( pPlayer->entindex() );

		UserMessageBegin( filterbroadcast, "LocationPing" );
			WRITE_SHORT( pPlayer->entindex() );
			WRITE_SBITLONG( x, COORD_INTEGER_BITS-1 );
			WRITE_SBITLONG( y, COORD_INTEGER_BITS-1 );
		MessageEnd();
	}
	else if ( FStrEq( szCommand, "preconnectdata" ) )
	{
		const char *teamName = pKeyValues->GetString( "team" );

		Msg( "Joining %s\n", teamName );
	}

#endif
}

bool CDOTAGamerules::GetCreepUpgradeState( int upgrade)
{
	return ( m_iCreepUpgradeState & upgrade ) == upgrade;
}

#ifdef GAME_DLL

void CDOTAGamerules::SpawnCreeps_Upgrade( CDOTA_BaseNPC *pNPC, int damage_upgrade, int health_upgrade, int side )
{
	if ( pNPC == NULL )
		return;

	int iInterval = floor( GetDOTATime() / DOTA_UNIT_UPGRADE_INTERVAL );

	if ( side == SIDE_GOOD ) 
	{
		if ( GetCreepUpgradeState( UPGRADED_BAD_BOT_MELEE | UPGRADED_BAD_BOT_RANGE | UPGRADED_BAD_MID_MELEE | UPGRADED_BAD_MID_RANGE | UPGRADED_BAD_TOP_MELEE | UPGRADED_BAD_TOP_RANGE ) )
		{
			iInterval = DOTA_UNIT_UPGRADE_MAX;
		}
	}

	if ( side == SIDE_BAD ) 
	{
		if ( GetCreepUpgradeState( UPGRADED_GOOD_BOT_MELEE | UPGRADED_GOOD_BOT_RANGE | UPGRADED_GOOD_MID_MELEE | UPGRADED_GOOD_MID_RANGE | UPGRADED_GOOD_TOP_MELEE | UPGRADED_GOOD_TOP_RANGE ) )
		{
			iInterval = DOTA_UNIT_UPGRADE_MAX;
		}
	}

	if( iInterval > 0 )
	{
		//Replace the damage values for this NPC with the right level.
		pNPC->KeyValueFromFloat( "max_health", pNPC->GetMaxHealth() + ( health_upgrade * iInterval ) );
		pNPC->KeyValueFromFloat( "health", pNPC->GetMaxHealth() );

		pNPC->KeyValueFromFloat( "min_damage", pNPC->GetBaseDamageMin() + ( damage_upgrade * iInterval ) );
		pNPC->KeyValueFromFloat( "max_damage", pNPC->GetBaseDamageMax() + ( damage_upgrade * iInterval ) );
	}
}

void CDOTAGamerules::SpawnCreeps_Helper( CDOTA_NPCSpawner *spawner, int damage_upgrade, int health_upgrade, int iUnits, int side, char* script )
{
	if ( spawner == NULL )
		return;
	
	CDOTA_BaseNPC *pNPC;
	
	for ( int i = 0; i<iUnits; i++ )
	{
		pNPC = spawner->SpawnUnitFromScript( script );
		if ( damage_upgrade > 0 )
			SpawnCreeps_Upgrade( pNPC, damage_upgrade, health_upgrade, side );
	}
}
void CDOTAGamerules::SpawnCreeps()
{

	int iWaveSiege;
	int iSiegeCount = DOTA_SIEGE_UNITS_PER_WAVE + (GetDOTATime() > DOTA_EXTRA_RANGED_SIEGE_TIME ? 1 : 0);
	int iRangeCount = DOTA_RANGED_UNITS_PER_WAVE + ( GetDOTATime() > DOTA_EXTRA_RANGED_SIEGE_TIME ? 1 : 0);
	int iMeleeCount = DOTA_MELEE_UNITS_PER_WAVE + floor( GetDOTATime() / DOTA_EXTRA_MELEE_INTERVAL );
	
	CDOTA_NPCSpawner *spawner ;
	m_iWaves++;
	iWaveSiege = m_iWaves % 7;
	const char *pszGoodSpawns[] =
	{
		"npc_dota_spawner_good_top","npc_dota_spawner_good_mid","npc_dota_spawner_good_bot"
	};
	const char *pszBadSpawns[] =
	{
		"npc_dota_spawner_bad_top","npc_dota_spawner_bad_mid","npc_dota_spawner_bad_bot"
	};
	int iGoodMeleeUpgradeStates[] = 
	{
		UPGRADED_GOOD_TOP_MELEE, UPGRADED_GOOD_MID_MELEE, UPGRADED_GOOD_BOT_MELEE
	};
	int iGoodRangeUpgradeStates[] = 
	{
		UPGRADED_GOOD_TOP_RANGE, UPGRADED_GOOD_MID_RANGE, UPGRADED_GOOD_BOT_RANGE
	};
	int iBadMeleeUpgradeStates[] = 
	{
		UPGRADED_BAD_TOP_MELEE, UPGRADED_BAD_MID_MELEE, UPGRADED_BAD_BOT_MELEE
	};
	int iBadRangeUpgradeStates[] = 
	{
		UPGRADED_BAD_TOP_RANGE, UPGRADED_BAD_MID_RANGE, UPGRADED_BAD_BOT_RANGE
	};


	for (int i = 0; i<3; i++)
	{
		/////////////////
		// Good Creeps //
		/////////////////
		spawner = (CDOTA_NPCSpawner*) gEntList.FindEntityByClassname( NULL, pszGoodSpawns[i] );

		if ( iWaveSiege == 0)
		{
			SpawnCreeps_Helper( spawner, -1, -1, iSiegeCount, SIDE_GOOD, "npc_dota_goodguys_siege" );
		}
		if ( GetCreepUpgradeState( iGoodRangeUpgradeStates[i] ) ) 
		{
			SpawnCreeps_Helper( spawner, DOTA_RANGED_UPGRADE_DAMAGE_UPGRADED, DOTA_RANGED_UPGRADE_HEALTH_UPGRADED, iRangeCount, SIDE_GOOD, "npc_dota_creep_goodguys_ranged_upgraded" );	
		}
		else
		{
			SpawnCreeps_Helper( spawner, DOTA_RANGED_UPGRADE_DAMAGE, DOTA_RANGED_UPGRADE_HEALTH, iRangeCount, SIDE_GOOD, "npc_dota_creep_goodguys_ranged" );	
		}
		if ( GetCreepUpgradeState( iGoodMeleeUpgradeStates[i] ) ) 
		{
			SpawnCreeps_Helper( spawner, DOTA_MELEE_UPGRADE_DAMAGE_UPGRADED, DOTA_RANGED_UPGRADE_HEALTH_UPGRADED, iMeleeCount, SIDE_GOOD, "npc_dota_creep_goodguys_melee_upgraded" );
		}
		else
		{
			SpawnCreeps_Helper( spawner, DOTA_MELEE_UPGRADE_DAMAGE, DOTA_RANGED_UPGRADE_HEALTH, iMeleeCount, SIDE_GOOD, "npc_dota_creep_goodguys_melee" );
		}


		////////////////
		// Bad Creeps //
		////////////////
		spawner = (CDOTA_NPCSpawner*) gEntList.FindEntityByClassname( NULL, pszBadSpawns[i] );

		if ( iWaveSiege == 0)
		{
			SpawnCreeps_Helper( spawner, -1, -1, iSiegeCount, SIDE_BAD, "npc_dota_badguys_siege" );
		}
		if ( GetCreepUpgradeState( iBadRangeUpgradeStates[i] ) ) 
		{
			SpawnCreeps_Helper( spawner, DOTA_RANGED_UPGRADE_DAMAGE_UPGRADED, DOTA_RANGED_UPGRADE_HEALTH_UPGRADED, iRangeCount, SIDE_BAD, "npc_dota_creep_badguys_ranged_upgraded" );	
		}
		else
		{
			SpawnCreeps_Helper( spawner, DOTA_RANGED_UPGRADE_DAMAGE, DOTA_RANGED_UPGRADE_HEALTH, iRangeCount, SIDE_BAD, "npc_dota_creep_badguys_ranged" );	
		}
		if ( GetCreepUpgradeState( iBadMeleeUpgradeStates[i] ) ) 
		{
			SpawnCreeps_Helper( spawner, DOTA_MELEE_UPGRADE_DAMAGE_UPGRADED, DOTA_RANGED_UPGRADE_HEALTH_UPGRADED, iMeleeCount, SIDE_BAD, "npc_dota_creep_badguys_melee_upgraded" );
		}
		else
		{
			SpawnCreeps_Helper( spawner, DOTA_MELEE_UPGRADE_DAMAGE, DOTA_RANGED_UPGRADE_HEALTH, iMeleeCount, SIDE_BAD, "npc_dota_creep_badguys_melee" );
		}
	}
}



void CDOTAGamerules::SetFirstTowerState()
{
	CDOTA_BaseNPC_Building *tower = NULL;

	while ( ( tower = (CDOTA_BaseNPC_Building*) gEntList.FindEntityByClassname( tower, "npc_dota_building" ) ) != NULL )
	{
		if ( tower->IsVulnerableOnCreepSpawn() )
			tower->RemoveModifierByName("modifier_invulnerable");
	}
}

void CDOTAGamerules::DeliverGoldToPlayers( )
{
	if ( m_flGoldTime > GetDOTATime() )
		return;

	CUtlVector<EHANDLE> entities;
	FindUnitsInRadius( TEAM_ANY, Vector( 0, 0, 0 ), FIND_UNITS_EVERYWHERE, &entities, FIND_GET_ALL_HEROES );

	for ( int i = 0; i < entities.Count(); i++ )
	{
		CDOTA_BaseNPC_Hero *pUnit = (CDOTA_BaseNPC_Hero*)entities[i].Get();
		pUnit->ModifyGoldPurse( DOTA_GOLD_PER_TICK );
	}

	m_flGoldTime = GetDOTATime() + DOTA_GOLD_TICK_TIME;
}

void CDOTAGamerules::AddCreepUpgradeState( int upgrade )
{
	m_iCreepUpgradeState = m_iCreepUpgradeState | upgrade;
}

#endif

void CDOTAGamerules::ForceGameStart()
{
	m_flGameStartTime = 0.0;
}

void CDOTAGamerules::ForceCreepSpawn()
{
	m_flCreepSpawntime = 0.0;
}

float CDOTAGamerules::GetDOTATime()
{
	return MAX( 0, gpGlobals->curtime - m_flGameStartTime );
}

void CDOTAGamerules::GameThink()
{
	switch ( m_nGameState )
	{
	case DOTA_GAMERULES_STATE_PRE_GAME:
		{
			// Waiting for the game to start
			if( gpGlobals->curtime < m_flGameStartTime )
				return;

			m_nGameState = DOTA_GAMERULES_STATE_GAME_IN_PROGRESS;

			#ifdef GAME_DLL
			EmitSound( "General.GameStart" );
			SetFirstTowerState();
			#endif

			break;
		}

	case DOTA_GAMERULES_STATE_GAME_IN_PROGRESS:
		{
			#ifdef GAME_DLL
			DeliverGoldToPlayers();
			if ( GetDOTATime() >= m_flCreepSpawntime )
			{
				SpawnCreeps();
				m_flCreepSpawntime = GetDOTATime() + DOTA_CREEP_SPAWN_INTERVAL;
			}
			#endif
			break;
		}
	}
}