//====== Copyright © 1996-2006, Valve Corporation, All rights reserved. =======//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "asw_gamerules.h"
#include "asw_gamestats.h"
#include "usermessages.h"
#include "player_resource.h"
#include "team.h"
#include "hl2orange.spa.h"
#include "asw_marine.h"
#include "asw_marine_profile.h"
#include "asw_game_resource.h"
#include "asw_marine_resource.h"
#include "asw_debrief_stats.h"
#include "asw_player.h"
#include "asw_equipment_list.h"
#include "ivrenderview.h"
#include "asw_alien.h"
#include "asw_weapon.h"
#include "missionchooser/iasw_mission_chooser.h"
#include "missionchooser/iasw_random_missions.h"

// Must run with -gamestats to be able to turn on/off stats with ConVar below.
static ConVar asw_stats_track( "asw_stats_track", "1", FCVAR_ARCHIVE, "Turn on//off Infested stats tracking." );
static ConVar asw_stats_verbose( "asw_stats_verbose", "0", FCVAR_NONE, "Turn on//off verbose logging of stats." );
static ConVar asw_stats_nogameplaycheck( "asw_stats_nogameplaycheck", "0", FCVAR_NONE , "Disable normal check for valid gameplay, send stats regardless." );
extern ConVar asw_difficulty_adjust;

// max stats recorded per list
#define MAX_STATS_REPORTED 8000

CASWGameStats CASW_GameStats;


byte GetLight( CASW_Marine *pMarine )
{
	if ( !pMarine )
		return 255;

	return pMarine->m_iLightLevel;
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
// Input  :  - 
//-----------------------------------------------------------------------------
CASWGameStats::CASWGameStats()
{
	gamestats = this;
	m_bAddedEndOfMissionStats = false;
	Clear();	
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
// Input  :  - 
//-----------------------------------------------------------------------------
CASWGameStats::~CASWGameStats()
{
	Clear();
}

//-----------------------------------------------------------------------------
// Purpose: Clear out game stats
// Input  :  - 
//-----------------------------------------------------------------------------
void CASWGameStats::Clear( void )
{
	m_reportedStats.Clear();
}

//-----------------------------------------------------------------------------
// Purpose: Adds our data to the gamestats data that gets uploaded.
//			Returns true if we added data, false if we didn't
//-----------------------------------------------------------------------------
bool CASWGameStats::AddDataForSend( KeyValues *pKV, StatSendType_t sendType )
{
	// we only have data to send at level shutdown
	if ( sendType != STATSEND_LEVELSHUTDOWN )
		return false;

	// do we have anything to report?
	if ( !m_reportedStats.m_bValidData )
		return false;

	// Save data per map.

	CUtlVector<ASW_Gamestats_LevelStats_t*> &MapStats = m_reportedStats.m_MapStats;
	Assert( MapStats.Count() <= 1 );

	for ( int iMap = 0; iMap < MapStats.Count(); iMap++ )
	{
		// Get the current map.
		ASW_Gamestats_LevelStats_t *pCurrentMap = MapStats[iMap];
		Assert( pCurrentMap );
//#ifdef CLIENT_DLL
		//pCurrentMap->InitMissionFilename( engine->GetLevelName() );
//#else
		//pCurrentMap->InitMissionFilename( gpGlobals->mapname.ToCStr() );
//#endif
		pKV->SetString( "MissionName", pCurrentMap->m_Header.m_szMissionFilename );

		KeyValues *pKVData = NULL;

		for ( int i = 0; i < pCurrentMap->m_aMission.Count(); i++ )
		{
			ASW_Gamestats_LevelStats_t::MissionLump_t &lump = pCurrentMap->m_aMission[i];

			pKVData = new KeyValues( "asw_mission" );

			pKVData->SetInt( "BriefingTime", (int) lump.flBriefingTime );
			pKVData->SetInt( "MissionTime", (int) lump.flMissionTime );
			pKVData->SetInt( "TotalTime", (int) lump.flTotalTime );
			pKVData->SetInt( "Kills", lump.nKills );
			pKVData->SetInt( "RetryNum", lump.nRetryNum );
			pKVData->SetInt( "NumPlayers", lump.iNumPlayers );
			pKVData->SetInt( "Difficulty", lump.iDifficulty );
			pKVData->SetInt( "MaxPlayers", lump.iMaxPlayers );
			pKVData->SetBool( "Success", lump.bSuccess );

			pKV->AddSubKey( pKVData );
		}

		// save deaths
		for ( int i = 0; i < pCurrentMap->m_aMarineDeaths.Count(); i++ )
		{
			ASW_Gamestats_LevelStats_t::MarineDeathsLump_t &lump = pCurrentMap->m_aMarineDeaths[i];

			pKVData = new KeyValues( "asw_deaths" );

			pKVData->SetInt( "Time", (int) lump.fTime );
			pKVData->SetInt( "X", lump.nPosition[0] );
			pKVData->SetInt( "Y", lump.nPosition[1] );
			pKVData->SetInt( "Z", lump.nPosition[2] );
			pKVData->SetInt( "AttackerClass", lump.iAttackerClass );
			pKVData->SetInt( "SteamID", lump.unCommanderSteamID );
			pKVData->SetInt( "KO", lump.bKO );
			
			pKV->AddSubKey( pKVData );
		}

		for ( int i = 0; i < pCurrentMap->m_aMarineTookDamage.Count(); i++ )
		{
			ASW_Gamestats_LevelStats_t::MarineTookDamageLump_t &lump = pCurrentMap->m_aMarineTookDamage[i];

			pKVData = new KeyValues( "asw_damage" );

			pKVData->SetInt( "Time", (int) lump.fTime );
			pKVData->SetInt( "X", lump.nMarinePosition[0] );
			pKVData->SetInt( "Y", lump.nMarinePosition[1] );
			pKVData->SetInt( "Z", lump.nMarinePosition[2] );
			pKVData->SetInt( "AttackerX", lump.nAttackerPosition[0] );
			pKVData->SetInt( "AttackerY", lump.nAttackerPosition[1] );
			pKVData->SetInt( "AttackerZ", lump.nAttackerPosition[2] );
			pKVData->SetInt( "AttackerClass", lump.iAttackerClass );
			pKVData->SetInt( "Damage", lump.iDamage );
			pKVData->SetInt( "SteamID", lump.unCommanderSteamID );

			pKV->AddSubKey( pKVData );
		}


		for ( int i = 0; i < pCurrentMap->m_aBreadcrumbs.Count(); i++ )
		{
			ASW_Gamestats_LevelStats_t::BreadcrumbLump_t &lump = pCurrentMap->m_aBreadcrumbs[i];

			pKVData = new KeyValues( "asw_breadcrumb" );

			pKVData->SetInt( "Time", (int) lump.fTime );
			pKVData->SetInt( "X", lump.nMarinePosition[0] );
			pKVData->SetInt( "Y", lump.nMarinePosition[1] );
			pKVData->SetInt( "Z", lump.nMarinePosition[2] );
			pKVData->SetInt( "Health", lump.iHealth );
			pKVData->SetInt( "SteamID", lump.unCommanderSteamID );

			pKV->AddSubKey( pKVData );
		}

		for ( int i = 0; i < pCurrentMap->m_aItemDrops.Count(); i++ )
		{
			ASW_Gamestats_LevelStats_t::ItemDropsLump_t &lump = pCurrentMap->m_aItemDrops[i];

			pKVData = new KeyValues( "asw_item_drop" );

			pKVData->SetInt( "Time", (int) lump.fTime );
			pKVData->SetInt( "X", lump.nItemPosition[0] );
			pKVData->SetInt( "Y", lump.nItemPosition[1] );
			pKVData->SetInt( "Z", lump.nItemPosition[2] );
			pKVData->SetInt( "SteamID", lump.unCommanderSteamID );
			pKVData->SetInt( "DropSource", lump.iDropSource );		// TODO: Crate/alien class/quality? (might need more bytes)
			pKVData->SetInt( "DropSourceClass", lump.iDropSourceClass );
			pKVData->SetInt( "DropSourceQuality", lump.iDropSourceQuality );
			pKVData->SetInt( "ItemDefinition", lump.iItemDefinitionID );
			pKVData->SetInt( "NumAttribs", lump.iNumAttribs );
			pKVData->SetInt( "ItemLevel", lump.iItemLevel );
			pKVData->SetInt( "ItemQuality", lump.iItemQuality );
			// TODO: attribute IDs + values

			pKV->AddSubKey( pKVData );
		}

		for ( int i = 0; i < pCurrentMap->m_aAlienSpawns.Count(); i++ )
		{
			ASW_Gamestats_LevelStats_t::AlienSpawnsLump_t &lump = pCurrentMap->m_aAlienSpawns[i];

			pKVData = new KeyValues( "asw_alienspawns" );

			pKVData->SetInt( "Time", (int) lump.fTime );
			pKVData->SetInt( "X", lump.nPosition[0] );
			pKVData->SetInt( "Y", lump.nPosition[1] );
			pKVData->SetInt( "Z", lump.nPosition[2] );
			pKVData->SetInt( "AlienClass", lump.iAlienClass );
			pKVData->SetInt( "AlienQuality", lump.iAlienQuality );
			pKVData->SetInt( "AlienSpawnType", lump.iAlienSpawnType );

			pKV->AddSubKey( pKVData );
		}

		for ( int i = 0; i < pCurrentMap->m_aAlienDeaths.Count(); i++ )
		{
			ASW_Gamestats_LevelStats_t::AlienDeathsLump_t &lump = pCurrentMap->m_aAlienDeaths[i];

			pKVData = new KeyValues( "asw_aliendeaths" );

			pKVData->SetInt( "Time", (int) lump.fTime );
			pKVData->SetInt( "X", lump.nPosition[0] );
			pKVData->SetInt( "Y", lump.nPosition[1] );
			pKVData->SetInt( "Z", lump.nPosition[2] );
			pKVData->SetInt( "AlienClass", lump.iAlienClass );
			pKVData->SetInt( "AlienQuality", lump.iAlienQuality );
			pKVData->SetInt( "AttackerClass", lump.iAttackerClass );
			pKVData->SetInt( "AlienSpawnType", lump.iAlienSpawnType );

			pKV->AddSubKey( pKVData );
		}

		for ( int i = 0; i < pCurrentMap->m_aMarines.Count(); i++ )
		{
			ASW_Gamestats_LevelStats_t::MarinesLump_t &lump = pCurrentMap->m_aMarines[i];

			pKVData = new KeyValues( "asw_marines" );

			pKVData->SetInt( "SteamID", lump.unCommanderSteamID );
			pKVData->SetString( "Commander", lump.szCommanderName );
			pKVData->SetInt( "MarineClass", lump.iMarineClass );
			pKVData->SetInt( "Ability0", lump.iAbility[0] );
			pKVData->SetInt( "Ability1", lump.iAbility[1] );
			pKVData->SetInt( "Ability2", lump.iAbility[2] );
			pKVData->SetInt( "Ability3", lump.iAbility[3] );
			pKVData->SetInt( "ItemDefinitionID0", lump.iItemDefinitionID[0] );
			pKVData->SetInt( "ItemDefinitionID1", lump.iItemDefinitionID[1] );
			pKVData->SetInt( "ItemLevel0", lump.iItemLevel[0] );
			pKVData->SetInt( "ItemLevel1", lump.iItemLevel[1] );
			pKVData->SetInt( "ItemQuality0", lump.iItemQuality[0] );
			pKVData->SetInt( "ItemQuality1", lump.iItemQuality[1] );

			//for ( int k=0;k<ASW_NUM_MARINE_SKILLS;k++ )
			//{
				//pKVData->SetInt( UTIL_VarArgs("MarineSkill%d", k) , lump.iMarineSkill[k] );
			//}

			pKVData->SetInt( "Level", lump.iLevel  );
			pKVData->SetInt( "ExperienceEarned", lump.iExperienceEarned );
			pKVData->SetInt( "MoneyEarned", lump.iMoneyEarned );
			pKVData->SetInt( "Kills", lump.nKills );
			pKVData->SetInt( "FriendlyFire", lump.nFriendlyFireDamage );
			pKVData->SetInt( "Damage", lump.nDamageTaken );
			pKVData->SetInt( "Shots", lump.nShotsFired );
			pKVData->SetInt( "SkillPointsAwarded", lump.iSkillPointsAwarded );

			pKV->AddSubKey( pKVData );
		}

		for ( int i = 0; i < pCurrentMap->m_aRooms.Count(); i++ )
		{
			ASW_Gamestats_LevelStats_t::RoomLump_t &lump = pCurrentMap->m_aRooms[i];

			pKVData = new KeyValues( "asw_rooms" );

			pKVData->SetString( "RoomName", lump.szRoomName );
			pKVData->SetInt( "X", lump.iPosX );
			pKVData->SetInt( "Y", lump.iPosY );
			pKVData->SetInt( "W", lump.iSizeX );
			pKVData->SetInt( "H", lump.iSizeY );

			pKV->AddSubKey( pKVData );
		}

		
	}

	// clear stats since we've now reported these
	m_reportedStats.Clear();

	return true;

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CASWGameStats::Init( void )
{
	//ListenForGameEvent( "teamplay_game_over" );	
	m_bAddedEndOfMissionStats = false;

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Event handler
//-----------------------------------------------------------------------------
void CASWGameStats::FireGameEvent( IGameEvent *event )
{
	//const char *pEventName = event->GetName();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASWGameStats::Event_LevelInit( void )
{
	ClearCurrentGameData();

	// Get the host ip and port.
	int nIPAddr = 0;
	short nPort = 0;
	ConVar *hostip = cvar->FindVar( "hostip" );
	if ( hostip )
	{
		nIPAddr = hostip->GetInt();
	}			

	ConVar *hostport = cvar->FindVar( "hostip" );
	if ( hostport )
	{
		nPort = hostport->GetInt();
	}			

	m_reportedStats.m_pCurrentGame->Init( STRING( gpGlobals->mapname ), nIPAddr, nPort, gpGlobals->curtime );
	m_reportedStats.m_bValidData = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASWGameStats::Event_LevelShutdown( float flElapsed )
{
	if ( m_reportedStats.m_pCurrentGame )
	{
		flElapsed = gpGlobals->curtime - m_reportedStats.m_pCurrentGame->m_flRoundStartTime;
		m_reportedStats.m_pCurrentGame->m_Header.m_iTotalTime += (int) flElapsed;
	}
	
	// add current game data in to data for this level
	AddGameData();
}

//LevelShutdownPreEntity

//-----------------------------------------------------------------------------
// Purpose: Adds data from current game
//-----------------------------------------------------------------------------
void CASWGameStats::AddGameData()
{
	// get current game data
	ASW_Gamestats_LevelStats_t *game = m_reportedStats.m_pCurrentGame;
	if ( !game || !asw_stats_track.GetBool() || !ASWGameRules() )
		return;
		
	CASW_Game_Resource *pGameResource = ASWGameResource();
	if ( !pGameResource )
		return;

	int iNumMarines = pGameResource->GetMaxMarineResources();
	int iTotalKills = 0;
	for (int i=0;i<iNumMarines;i++)
	{
		CASW_Marine_Resource *pMR = pGameResource->GetMarineResource( i );
		if ( !pMR )
			continue;

		iTotalKills += pMR->m_iAliensKilled.Get();		
	}
	//float fTimeTaken = gpGlobals->curtime - ASWGameRules()->m_fMissionStartedTime;

	// check they actually started the mission and aren't on the campaign map/outro
	//bool bIsRealGameplay = ( ASWGameRules()->GetGameState() >= ASW_GS_INGAME && ASWGameRules()->GetGameState() <= ASW_GS_DEBRIEF && iTotalKills > 0 && fTimeTaken > 60.0f ); 

	// TODO: Re-enable stats sending from clients when we want to check perf/hardware, etc.
#ifdef GAME_DLL
	bool bIsRealGameplay = ( !Q_strnicmp( STRING( gpGlobals->mapname ), "gridrandom", 10 ) )	// only send stats from maps launched from the mission grid
								&& ( asw_difficulty_adjust.GetInt() == 0 )						// don't send stats if playing with a custom difficulty
								&& ( iTotalKills > 10 );

	Msg( "STATS: RealGameplay=%d mapname=%s difficulty_adjust=%d kills=%d\n", bIsRealGameplay, STRING( gpGlobals->mapname ), asw_difficulty_adjust.GetInt(), iTotalKills );
	if ( bIsRealGameplay || asw_stats_nogameplaycheck.GetInt() )
	{
		AddEndOfMissionStats();

		m_reportedStats.m_bValidData = true;
	}
#endif
	ClearCurrentGameData();
}

//-----------------------------------------------------------------------------
// Purpose: Clears data for current game
//-----------------------------------------------------------------------------
void CASWGameStats::ClearCurrentGameData()
{
	if ( m_reportedStats.m_pCurrentGame )
	{
		m_reportedStats.m_MapStats.AddToTail( m_reportedStats.m_pCurrentGame );
	}
	m_reportedStats.m_pCurrentGame = new ASW_Gamestats_LevelStats_t;
}

void CASWGameStats::Event_MarineKilled( CASW_Marine *pMarine, const CTakeDamageInfo &info, bool bKO )
{
	if ( !pMarine )
		return;

	ASW_Gamestats_LevelStats_t::MarineDeathsLump_t lump;
	lump.fTime = gpGlobals->curtime;

	// set the location of the event
	const Vector &Position = pMarine->GetAbsOrigin();
	lump.nPosition[ 0 ] = static_cast<int>( Position.x );
	lump.nPosition[ 1 ] = static_cast<int>( Position.y );
	lump.nPosition[ 2 ] = static_cast<int>( Position.z );


	CBaseEntity *pKiller = info.GetAttacker();
	lump.iAttackerClass = ASW_Gamestats_LevelStats_t::GetStatsClass( pKiller ? pKiller->GetClassname() : NULL, pKiller ? STRING(pKiller->GetEntityName()) : NULL );

	CSteamID steamID;
	if ( pMarine->GetCommander() )
	{
		pMarine->GetCommander()->GetSteamID( &steamID );
	}
	lump.unCommanderSteamID = steamID.IsValid() ? steamID.GetAccountID() : 0;
	lump.bKO = bKO;

	// add it to the list
	ASW_Gamestats_LevelStats_t *map = m_reportedStats.m_pCurrentGame;
	if ( map && map->m_aMarineDeaths.Count() < MAX_STATS_REPORTED )
	{
		map->m_aMarineDeaths.AddToTail( lump );
	}
}

void CASWGameStats::Event_MarineTookDamage( CASW_Marine *pMarine, const CTakeDamageInfo &info )
{
	if ( !pMarine )
		return;

	ASW_Gamestats_LevelStats_t::MarineTookDamageLump_t lump;
	lump.fTime = gpGlobals->curtime;

	// set the location of the event
	const Vector &Position = pMarine->GetAbsOrigin();
	lump.nMarinePosition[ 0 ] = static_cast<int>( Position.x );
	lump.nMarinePosition[ 1 ] = static_cast<int>( Position.y );
	lump.nMarinePosition[ 2 ] = static_cast<int>( Position.z );

	CBaseEntity *pAttacker = info.GetAttacker();
	if ( pAttacker )
	{
		lump.iAttackerClass = ASW_Gamestats_LevelStats_t::GetStatsClass( pAttacker->GetClassname(), STRING(pAttacker->GetEntityName()) );

		const Vector &APosition = pAttacker->GetAbsOrigin();
		lump.nAttackerPosition[ 0 ] = static_cast<int>( APosition.x );
		lump.nAttackerPosition[ 1 ] = static_cast<int>( APosition.y );
		lump.nAttackerPosition[ 2 ] = static_cast<int>( APosition.z );
	}
	else
	{

		lump.nAttackerPosition[ 0 ] = lump.nAttackerPosition[ 1 ] = lump.nAttackerPosition[ 2 ] = 0;
		lump.iAttackerClass = 0;
	}

	lump.iDamage = static_cast<int>( info.GetDamage() );
	CSteamID steamID;
	if ( pMarine->GetCommander() )
	{
		pMarine->GetCommander()->GetSteamID( &steamID );
	}
	lump.unCommanderSteamID = steamID.IsValid() ? steamID.GetAccountID() : 0;

	// add it to the list
	ASW_Gamestats_LevelStats_t *map = m_reportedStats.m_pCurrentGame;
	if ( map && map->m_aMarineTookDamage.Count() < MAX_STATS_REPORTED )
	{
		map->m_aMarineTookDamage.AddToTail( lump );
	}
}

void CASWGameStats::Event_MarineBreadcrumb( CASW_Marine *pMarine )
{
	if ( !pMarine )
		return;

	ASW_Gamestats_LevelStats_t::BreadcrumbLump_t lump;
	lump.fTime = gpGlobals->curtime;

	// set the location of the event
	const Vector &Position = pMarine->GetAbsOrigin();
	lump.nMarinePosition[ 0 ] = static_cast<int>( Position.x );
	lump.nMarinePosition[ 1 ] = static_cast<int>( Position.y );
	lump.nMarinePosition[ 2 ] = static_cast<int>( Position.z );
	lump.iHealth = MAX( 0, pMarine->GetHealth() );

	CSteamID steamID;
	if ( pMarine->GetCommander() )
	{
		pMarine->GetCommander()->GetSteamID( &steamID );
	}
	lump.unCommanderSteamID = steamID.IsValid() ? steamID.GetAccountID() : 0;

	// add it to the list
	ASW_Gamestats_LevelStats_t *map = m_reportedStats.m_pCurrentGame;
	if ( map && map->m_aBreadcrumbs.Count() < MAX_STATS_REPORTED )
	{
		map->m_aBreadcrumbs.AddToTail( lump );
	}
}

void CASWGameStats::Event_AlienSpawned( CASW_Alien *pAlien )
{
	if ( !pAlien )
		return;

	ASW_Gamestats_LevelStats_t::AlienSpawnsLump_t lump;
	lump.fTime = gpGlobals->curtime;

	// set the location of the event
	const Vector &Position = pAlien->GetAbsOrigin();
	lump.nPosition[ 0 ] = static_cast<int>( Position.x );
	lump.nPosition[ 1 ] = static_cast<int>( Position.y );
	lump.nPosition[ 2 ] = static_cast<int>( Position.z );

	lump.iAlienClass = ASW_Gamestats_LevelStats_t::GetStatsClass( pAlien->GetClassname() );
	lump.iAlienQuality = (int) pAlien->GetAlienQuality();
	lump.iAlienSpawnType = (byte) pAlien->GetSpawnType();

	// add it to the list
	ASW_Gamestats_LevelStats_t *map = m_reportedStats.m_pCurrentGame;
	if ( map && map->m_aAlienSpawns.Count() < MAX_STATS_REPORTED )
	{
		map->m_aAlienSpawns.AddToTail( lump );
	}
}

void CASWGameStats::Event_AlienKilled( CASW_Alien *pAlien, const CTakeDamageInfo &info )
{
	if ( !pAlien )
		return;

	ASW_Gamestats_LevelStats_t::AlienDeathsLump_t lump;
	lump.fTime = gpGlobals->curtime;

	// set the location of the event
	const Vector &Position = pAlien->GetAbsOrigin();
	lump.nPosition[ 0 ] = static_cast<int>( Position.x );
	lump.nPosition[ 1 ] = static_cast<int>( Position.y );
	lump.nPosition[ 2 ] = static_cast<int>( Position.z );

	lump.iAlienClass = ASW_Gamestats_LevelStats_t::GetStatsClass( pAlien->GetClassname() );
	lump.iAttackerClass = ASW_Gamestats_LevelStats_t::GetStatsClass( info.GetAttacker() ? info.GetAttacker()->GetClassname() : NULL );
	lump.iAlienQuality = (int) pAlien->GetAlienQuality();
	lump.iAlienSpawnType = (byte) pAlien->GetSpawnType();

	// add it to the list
	ASW_Gamestats_LevelStats_t *map = m_reportedStats.m_pCurrentGame;
	if ( map && map->m_aAlienDeaths.Count() < MAX_STATS_REPORTED )
	{
		map->m_aAlienDeaths.AddToTail( lump );
	}
}

void CASWGameStats::Event_MissionStarted()
{

}

void CASWGameStats::Event_MissionComplete( bool bSuccess )
{

}

int CASWGameStats::GetStatsClassForEquip( int iEquipIndex, bool bExtra )
{
	if ( !ASWEquipmentList() )
		return 0;

	CASW_EquipItem *pItem = NULL;
	if ( bExtra )
	{
		pItem = ASWEquipmentList()->GetExtra( iEquipIndex );
	}
	else
	{
		pItem = ASWEquipmentList()->GetRegular( iEquipIndex );
	}
	
	if ( !pItem )
	{
		Msg(" Failed to get EquipItem for weapon %d extra %d\n", iEquipIndex, bExtra );
		return 0;
	}

	return ASW_Gamestats_LevelStats_t::GetStatsClass( STRING( pItem->m_EquipClass ) );
}

void CASWGameStats::AddEndOfMissionStats()
{
	// don't add stats twice for one mission
	if ( m_bAddedEndOfMissionStats )
		return;

	CASW_Game_Resource *pGameResource = ASWGameResource();
	if ( !pGameResource )
		return;

	ASW_Gamestats_LevelStats_t *map = m_reportedStats.m_pCurrentGame;
	if ( !map )
		return;

	int iNumMarines = pGameResource->GetMaxMarineResources();
	int iTotalKills = 0;

#ifdef CLIENT_DLL
		map->InitMissionFilename( engine->GetLevelName() );
#else
		map->InitMissionFilename( gpGlobals->mapname.ToCStr() );
#endif

	for (int i=0;i<iNumMarines;i++)
	{
		CASW_Marine_Resource * RESTRICT pMR = pGameResource->GetMarineResource( i );
		if ( !pMR )
			continue;

		CASW_Marine_Profile * RESTRICT pProfile = pMR->GetProfile();
		if ( !pProfile )
			continue;

		// CASW_Player *pCommander = pMR->GetCommander();
		CASW_Marine * RESTRICT pMarine = pMR->GetMarineEntity();

		ASW_Gamestats_LevelStats_t::MarinesLump_t lump;
		const CSteamID &steamID = pMR->GetCommanderSteamID();
		lump.unCommanderSteamID = steamID.IsValid() ? steamID.GetAccountID() : 0;

		int iMarineClass = (int) pProfile->GetMarineClass();
		if ( iMarineClass < 0  || iMarineClass > 127 )
		{
			iMarineClass = 120;
		}
		lump.iMarineClass = (byte) iMarineClass;
		for ( int i = 0; i < 4; i++ )
		{
			lump.iAbility[i] = pProfile->GetSelectedSkill( i );
		}
		// TODO: store weapons taken into the mission outside of the marine entity, so we can track this even when marines die
		for ( int w = 0; w < 2; w++ )
		{
			lump.iItemDefinitionID[ w ] = 0;
			lump.iItemLevel[ w ] = 0;
			lump.iItemQuality[ w ] = 0;
		}

		if ( pMarine )
		{
			for ( int w = 0; w < 2; w++ )
			{
				CASW_Weapon *pWeapon = pMarine->GetASWWeapon( GetStartInventoryEquipSlot() + w );
				if ( pWeapon && pWeapon->GetAttributeContainer()->GetItem() )
				{
					CScriptCreatedItem *pItem = pWeapon->GetAttributeContainer()->GetItem();
					lump.iItemDefinitionID[ w ] = (short int) pItem->GetStaticData()->m_iID;
					lump.iItemLevel[ w ] = (byte) pItem->GetItemLevel();
					lump.iItemQuality[ w ] = (signed char) pItem->GetItemQuality();
				}
			}
		}

		lump.iLevel = pProfile->GetLevel();
		Q_snprintf( lump.szCommanderName, sizeof( lump.szCommanderName ), pMR->GetCommander() ? pMR->GetCommander()->GetPlayerName() : "None" );
		lump.iExperienceEarned = pMR->m_TimelineXPTotal.Count() > 0 ? pMR->m_TimelineXPTotal.GetValue( pMR->m_TimelineXPTotal.Count() - 1 ) : 0;
		lump.nKills = pMR->m_TimelineKillsTotal.Count() > 0 ? pMR->m_TimelineKillsTotal.GetValue( pMR->m_TimelineKillsTotal.Count() - 1 ) : 0;
		lump.iMoneyEarned = pMR->m_TimelineMoneyTotal.Count() > 0 ? pMR->m_TimelineMoneyTotal.GetValue( pMR->m_TimelineMoneyTotal.Count() - 1 ) : 0;
		iTotalKills += lump.nKills;
		lump.nFriendlyFireDamage = 0;	// TODO
		lump.nDamageTaken = 0;			// TODO
		lump.iSkillPointsAwarded = 0;	// TODO

		lump.nShotsFired = pMR->m_iShotsFired.Get();

		// TODO: Number of skill points marine has spent in each ability?
		//for (int k=0;k<ASW_NUM_MARINE_SKILLS;k++)
		//{
			//lump.iMarineSkill[k] = 0;
		//}

		// add it to the list
		if ( map->m_aMarines.Count() < MAX_STATS_REPORTED )
		{
			map->m_aMarines.AddToTail( lump );
		}
	}

	ASW_Gamestats_LevelStats_t::MissionLump_t lump;
	lump.flMissionTime = gpGlobals->curtime - ASWGameRules()->m_fMissionStartedTime;
	lump.flBriefingTime = ASWGameRules()->m_fMissionStartedTime - map->m_flRoundStartTime;
	lump.flTotalTime = gpGlobals->curtime - map->m_flRoundStartTime;
	lump.nKills = iTotalKills;
	lump.nRetryNum = 0;
	lump.bSuccess = ASWGameRules()->GetMissionSuccess();

	if ( missionchooser && missionchooser->RandomMissions() && missionchooser->RandomMissions()->ValidMapLayout() )
	{
		IASW_Random_Missions *pRandomMissions = missionchooser->RandomMissions();
		int iNumRooms = pRandomMissions->GetNumRooms();
		Vector vecWorldMins, vecWorldMaxs;
		for (int i=0;i<iNumRooms;i++)
		{
			IASW_Room_Details* pRoom = missionchooser->RandomMissions()->GetRoomDetails( i );
			if ( pRoom )
			{
				ASW_Gamestats_LevelStats_t::RoomLump_t lump;

				pRoom->GetWorldBounds( &vecWorldMins, &vecWorldMaxs );

				lump.iPosX = (int) vecWorldMins.x;
				lump.iPosY = (int) vecWorldMins.y;
				lump.iSizeX = (int) (vecWorldMaxs.x - vecWorldMins.x);
				lump.iSizeY = (int) (vecWorldMaxs.y - vecWorldMins.y);

				pRoom->GetFullRoomName( lump.szRoomName, sizeof( lump.szRoomName ) );
				Q_FixSlashes( lump.szRoomName, '/' );				

				// add it to the list
				if ( map->m_aRooms.Count() < MAX_STATS_REPORTED )
				{
					map->m_aRooms.AddToTail( lump );
				}
			}
		}
	}

	

	// count players
	lump.iNumPlayers = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
	{
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

		if ( pOtherPlayer && pOtherPlayer->IsConnected())
			lump.iNumPlayers++;
	}
	lump.iDifficulty = ASWGameRules()->GetMissionDifficulty();
	lump.iMaxPlayers = gpGlobals->maxClients;

	// add it to the list
	if ( map->m_aMission.Count() < MAX_STATS_REPORTED )
	{
		map->m_aMission.AddToTail( lump );
	}
}

void CASWGameStats::Event_ItemDropped( CBaseEntity *pSource, ASW_Drop_Source_t DropSource, const Vector &vecDropPosition,
									  uint64 itemID, uint32 iEntityLevel, EItemQuality iEntityQuality, uint32 iItemDefinitionIndex, uint32 iNumAttribs )
{
	ASW_Gamestats_LevelStats_t::ItemDropsLump_t lump;
	lump.fTime = gpGlobals->curtime;

	// set the location of the event
	lump.nItemPosition[ 0 ] = static_cast<int>( vecDropPosition.x );
	lump.nItemPosition[ 1 ] = static_cast<int>( vecDropPosition.y );
	lump.nItemPosition[ 2 ] = static_cast<int>( vecDropPosition.z );

	lump.unCommanderSteamID = 0;
	lump.iDropSource = (int) DropSource;
	lump.iDropSourceClass = ASW_Gamestats_LevelStats_t::GetStatsClass( pSource ? pSource->GetClassname() : NULL );
	lump.iDropSourceQuality = 0;
	CASW_Alien *pAlien = dynamic_cast< CASW_Alien* >( pSource );
	if ( pAlien )
	{
		lump.iDropSourceQuality = pAlien->GetAlienQuality();
	}
	lump.iItemGlobalIndex = itemID;
	lump.iItemLevel = (byte) iEntityLevel;
	lump.iItemQuality = (int) iEntityQuality;
	lump.iItemDefinitionID = (short int) iItemDefinitionIndex;
	// TODO: attribute IDs + values
	lump.iNumAttribs = (byte) iNumAttribs;
	
	// add it to the list
	ASW_Gamestats_LevelStats_t *map = m_reportedStats.m_pCurrentGame;
	if ( map && map->m_aItemDrops.Count() < MAX_STATS_REPORTED )
	{
		map->m_aItemDrops.AddToTail( lump );
	}
}

void CASWGameStats::Event_ItemClaimed( CSteamID &steamID, CScriptCreatedItem *pItem )
{
	// find this item in our list of tracked items		
	ASW_Gamestats_LevelStats_t *map = m_reportedStats.m_pCurrentGame;
	if ( !map || !pItem )
		return;

	uint64 itemID = pItem->GetGlobalIndex();

	for ( int i = 0; i < map->m_aItemDrops.Count(); i++ )
	{
		ASW_Gamestats_LevelStats_t::ItemDropsLump_t &lump = map->m_aItemDrops[ i ];
		if ( lump.iItemGlobalIndex == itemID )
		{
			bool bMatch = true;
			if ( itemID == 0 )
			{
				// If it's not a persistent item from Steam, then we match against the first item of the same level/quality/def.
				// This assumes our non-steam items are ammo/quest items.  If non-steam items become randomly generated items, this code will potentially match up the wrong items
				bMatch = ( lump.iItemDefinitionID == ( short int )pItem->GetItemIndex() && lump.iItemLevel == pItem->GetItemLevel() && lump.iItemQuality == pItem->GetItemQuality() );
			}
			if ( bMatch )
			{
				lump.unCommanderSteamID = steamID.IsValid() ? steamID.GetAccountID() : 0;
				break;
			}
		}
	}
}

bool CASWGameStats::ShouldSendDataOnLevelShutdown()
{
	// servers send data at every level change and clients don't.
	// however, because a local listen server stores its stats on the client,
	// store the client's stats when it's local to a server.
#ifdef GAME_DLL
	return true;
#elif defined(CLIENT_DLL)
	return engine->IsClientLocalToActiveServer();
#else
#error("This file is neither server nor client; WTF?")
#endif
}