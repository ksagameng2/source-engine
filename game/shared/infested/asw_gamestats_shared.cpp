//====== Copyright © 1996-2006, Valve Corporation, All rights reserved. =======//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#ifdef GAME_DLL
#include "GameStats.h"
#endif
#include "asw_gamestats_shared.h"
#include "missionchooser/iasw_mission_chooser_source.h"
#include "missionchooser/iasw_random_missions.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
// Input  :  - 
//-----------------------------------------------------------------------------
ASW_Gamestats_LevelStats_t::ASW_Gamestats_LevelStats_t()
{
	m_bInitialized = false;
	m_flRoundStartTime = 0.0f;	
	m_Header.m_iTotalTime = 0;
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
// Input  :  - 
//-----------------------------------------------------------------------------
ASW_Gamestats_LevelStats_t::~ASW_Gamestats_LevelStats_t()
{
	m_aMarineDeaths.Purge();
	m_aMarineTookDamage.Purge();
	m_aBreadcrumbs.Purge();
	m_aItemDrops.Purge();
	m_aAlienSpawns.Purge();
	m_aAlienDeaths.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: Copy constructor
// Input  :  - 
//-----------------------------------------------------------------------------
ASW_Gamestats_LevelStats_t::ASW_Gamestats_LevelStats_t( const ASW_Gamestats_LevelStats_t &stats )
{
	m_bInitialized		= stats.m_bInitialized;
	m_flRoundStartTime	= stats.m_flRoundStartTime;
	m_Header			= stats.m_Header;
	m_aMarineDeaths		= stats.m_aMarineDeaths;
	m_aMarineTookDamage	= stats.m_aMarineTookDamage;
	m_aBreadcrumbs		= stats.m_aBreadcrumbs;
	m_aItemDrops		= stats.m_aItemDrops;
	m_aAlienSpawns		= stats.m_aAlienSpawns;
	m_aAlienDeaths		= stats.m_aAlienDeaths;
	m_aMarines			= stats.m_aMarines;
	m_aMission			= stats.m_aMission;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pszMapName - 
//			nIPAddr - 
//			nPort - 
//			flStartTime - 
//-----------------------------------------------------------------------------
void ASW_Gamestats_LevelStats_t::Init( const char *pszMapName, int nIPAddr, short nPort, float flStartTime  )
{
	InitMissionFilename( pszMapName );
	
	m_Header.m_nIPAddr = nIPAddr;
	m_Header.m_nPort = nPort;
	
	// Start the level timer.
	m_flRoundStartTime = flStartTime;
}

void ASW_Gamestats_LevelStats_t::InitMissionFilename( const char *pszMapName )
{
	Q_strncpy( m_Header.m_szMissionFilename, pszMapName, sizeof( m_Header.m_szMissionFilename ) );

	// replace mapname with the filename if we have it
	if ( missionchooser && missionchooser->RandomMissions() )
	{
		IASW_Random_Missions *pRandomMissions = missionchooser->RandomMissions();
		if ( pRandomMissions )
		{
			KeyValues *pGenerationOptions = pRandomMissions->GetGenerationOptions();
			if ( pGenerationOptions )
			{
				Q_snprintf( m_Header.m_szMissionFilename, sizeof( m_Header.m_szMissionFilename ), "%s", pGenerationOptions->GetString( "Filename" ) );
				Q_RemoveDotSlashes( m_Header.m_szMissionFilename );
				Q_strlower( m_Header.m_szMissionFilename );
			}
		}
	}
	Msg( "InitMissionFilename %s set to %s\n", pszMapName ? pszMapName : "NULL", m_Header.m_szMissionFilename ? m_Header.m_szMissionFilename : "NULL" );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : flEndTime - 
//-----------------------------------------------------------------------------
void ASW_Gamestats_LevelStats_t::Shutdown( float flEndTime )
{
}

struct StatClass_t
{
	int iStatID;
	const char *szEntityClass;
	const char *szEntityName;
};

static StatClass_t s_StatsClasses[]={
	{ 0,	"unknown", "" },

	{ 10,	"asw_barrel_radioactive", "" }, 
	{ 11,	"prop_physics", "" },					{ 11,	"physics_prop", "" },

	{ 12,	"asw_alien_goo", "" },
	{ 13,	"UNKNOWN", "" },
	{ 14,	"asw_drone", "" },
	{ 15,	"asw_drone_jumper", "" },
	{ 16,	"asw_harvester", "" }, 
	{ 17,	"asw_parasite", "" }, 
	{ 18,	"asw_parasite_defanged", "" },
	{ 19,	"asw_shield_bug", "" },
	{ 20,	"asw_meatbug", "" }, 
	{ 21,	"asw_queen", "" }, 
	{ 22,	"asw_shaman", "" }, 
	{ 23,	"asw_blob_tiny", "" }, 
	{ 24,	"asw_hydra", "" }, 
	{ 25,	"asw_houndeye", "" }, 
	{ 26,	"asw_meatbug_large", "" }, 
	{ 27,	"asw_boomer_mini", "" }, 
	{ 28,	"asw_boomer", "" }, 
	{ 29,	"asw_meatbug_fast", "" }, 
	{ 30,	"asw_grub", "" }, 
	{ 31,	"asw_queen", "" }, 
	{ 32,	"asw_runner", "" }, 
	{ 33,	"asw_mortar_bug", "" }, 
	{ 34,	"asw_flock", "" },
	{ 35,	"asw_flock_leader", "" },
	{ 36,	"asw_ranger", "" },
	{ 37,	"asw_antlion", "" },
	{ 38,	"asw_headcrab", "" },
	{ 39,	"asw_headcrab_fast", "" },
	{ 40,	"asw_headcrab_poison", "" },
	{ 41,	"asw_antlion_guard", "" },
	{ 42,	"asw_combine", "" },


	// Weapons and pickups for those weapons resolve to the same stat ID
	{ 50,	"asw_weapon_rifle", "" },
	{ 51,	"asw_weapon_prifle", "" },
	{ 52,	"asw_weapon_autogun", "" },
	{ 53,	"asw_weapon_shotgun", "" },
	{ 54,	"asw_weapon_vindicator", "" },
	{ 55,	"asw_weapon_flamer", "" },
	{ 56,	"asw_weapon_pistol", "" },
	{ 57,	"asw_weapon_railgun", "" },
	{ 58,	"asw_weapon_pdw", "" },
	{ 59,	"asw_weapon_grenades", "" },	
	{ 60,	"asw_weapon_medkit", "" },
	{ 61,	"asw_weapon_medical_satchel", "" },
	{ 62,	"asw_weapon_sentry", "" },
	{ 63,	"asw_weapon_stim", "" },
	{ 64,	"asw_weapon_flares", "" },
	{ 65,	"asw_weapon_mines", "" },
	{ 66,	"asw_weapon_flashlight", "" },
	{ 67,	"asw_weapon_welder", "" },
	{ 68,	"asw_weapon_ammo_bag", "" },
	{ 69,	"asw_weapon_mining_laser", "" },
	{ 70,	"asw_weapon_chainsaw", "" },
	{ 71,	"asw_weapon_fire_extinguisher", "" },
	{ 72,	"asw_weapon_welder", "" },

	{ 100,	"asw_ammo_rifle", "" },				
	{ 101,	"asw_ammo_autogun", "" },			
	{ 102,	"asw_ammo_shotgun", "" },				
	{ 103,	"asw_ammo_fuel", "" },	
	{ 104,	"asw_ammo_railgun", "" },			
	{ 105,	"asw_ammo_pistol", "" },			
	{ 106,	"asw_ammo_pdw", "" },			
	{ 107,	"asw_ammo_explosive", "" },	
};

int ASW_Gamestats_LevelStats_t::GetStatsClass( const char *szClassname, const char *szTargetname)
{
	if ( szClassname == NULL )
		return 0;

	int num_classes = NELEMS(s_StatsClasses);
	
	for (int i=0;i<num_classes;i++)
	{
		if ( Q_stricmp( szClassname, s_StatsClasses[i].szEntityClass ) )
			continue;
		
		if ( szTargetname && Q_strlen( s_StatsClasses[i].szEntityName ) > 0 && Q_stricmp( szTargetname, s_StatsClasses[i].szEntityName ) )
			continue;

		return s_StatsClasses[i].iStatID;
	}

	//Msg("Failed to get stats class for class=%s name=%s\n", szClassname, szTargetname);
	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: constructor
//-----------------------------------------------------------------------------
ASWReportedStats_t::ASWReportedStats_t()
{
	Clear();
	m_bValidData = false;
	m_pCurrentGame = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: destructor
//-----------------------------------------------------------------------------
ASWReportedStats_t::~ASWReportedStats_t()
{
	if ( m_pCurrentGame )
	{
		delete m_pCurrentGame;
		m_pCurrentGame = NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clears data
//-----------------------------------------------------------------------------
void ASWReportedStats_t::Clear()
{
	m_pCurrentGame = NULL;
	m_MapStats.PurgeAndDeleteElements();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *szMapName - 
// Output : ASW_Gamestats_LevelStats_t
//-----------------------------------------------------------------------------
ASW_Gamestats_LevelStats_t *ASWReportedStats_t::FindOrAddMapStats( const char *szMapName )
{
	ASW_Gamestats_LevelStats_t *pNew = new ASW_Gamestats_LevelStats_t();
	m_MapStats.AddToTail( pNew );
	
	return pNew;
}

#ifdef GAME_DLL
//-----------------------------------------------------------------------------
// Purpose: Saves data to buffer
//-----------------------------------------------------------------------------
void ASWReportedStats_t::AppendCustomDataToSaveBuffer( CUtlBuffer &SaveBuffer )
{
	// save a version lump at beginning of file
	ASW_Gamestats_Version_t versionLump;
	versionLump.m_iMagic = ASW_GAMESTATS_MAGIC;
	versionLump.m_iVersion = ASW_GAMESTATS_FILE_VERSION;
	CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_VERSION, 1, sizeof( versionLump ), &versionLump );

	// Save data per map.
	for ( int iMap =  0; iMap < m_MapStats.Count(); iMap++ )
	{
		// Get the current map.
		ASW_Gamestats_LevelStats_t *pCurrentMap = m_MapStats[iMap];
		Assert( pCurrentMap );

		// Write out the lumps.
		CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_MAPHEADER, 1, sizeof( ASW_Gamestats_LevelStats_t::LevelHeader_t ), static_cast<void*>( &pCurrentMap->m_Header ) );

		CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_MISSION, pCurrentMap->m_aMission.Count(), sizeof( ASW_Gamestats_LevelStats_t::MissionLump_t ), static_cast<void*>( pCurrentMap->m_aMission.Base() ) );
		CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_MARINE_KILLED, pCurrentMap->m_aMarineDeaths.Count(), sizeof( ASW_Gamestats_LevelStats_t::MarineDeathsLump_t ), static_cast<void*>( pCurrentMap->m_aMarineDeaths.Base() ) );
		CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_MARINE_DAMAGED, pCurrentMap->m_aMarineTookDamage.Count(), sizeof( ASW_Gamestats_LevelStats_t::MarineTookDamageLump_t ), static_cast<void*>( pCurrentMap->m_aMarineTookDamage.Base() ) );
		CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_BREADCRUMBS, pCurrentMap->m_aBreadcrumbs.Count(), sizeof( ASW_Gamestats_LevelStats_t::BreadcrumbLump_t ), static_cast<void*>( pCurrentMap->m_aBreadcrumbs.Base() ) );
		CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_ITEM_DROPS, pCurrentMap->m_aItemDrops.Count(), sizeof( ASW_Gamestats_LevelStats_t::ItemDropsLump_t ), static_cast<void*>( pCurrentMap->m_aItemDrops.Base() ) );
		CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_ALIEN_SPAWNS, pCurrentMap->m_aAlienSpawns.Count(), sizeof( ASW_Gamestats_LevelStats_t::AlienSpawnsLump_t ), static_cast<void*>( pCurrentMap->m_aAlienSpawns.Base() ) );
		CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_ALIEN_DEATHS, pCurrentMap->m_aAlienDeaths.Count(), sizeof( ASW_Gamestats_LevelStats_t::AlienDeathsLump_t ), static_cast<void*>( pCurrentMap->m_aAlienDeaths.Base() ) );
		CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_MARINES, pCurrentMap->m_aMarines.Count(), sizeof( ASW_Gamestats_LevelStats_t::MarinesLump_t ), static_cast<void*>( pCurrentMap->m_aMarines.Base() ) );
		CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_ROOMS, pCurrentMap->m_aRooms.Count(), sizeof( ASW_Gamestats_LevelStats_t::RoomLump_t ), static_cast<void*>( pCurrentMap->m_aRooms.Base() ) );
	}

	// Append an end tag to verify we've reached end of file and data was sane.  (Sometimes we receive stat files that start sane but become filled
	// with garbage partway through.)
	CBaseGameStats::AppendLump( MAX_LUMP_COUNT, SaveBuffer, ASWSTATS_LUMP_ENDTAG, 1, sizeof( versionLump ), &versionLump );
}

//-----------------------------------------------------------------------------
// Purpose: Loads data from buffer
//-----------------------------------------------------------------------------
bool ASWReportedStats_t::LoadCustomDataFromBuffer( CUtlBuffer &LoadBuffer )
{
	// read the version lump of beginning of file and verify version
	bool bGotEndTag = false;
	unsigned short iLump = 0;
	unsigned short iLumpCount = 0;
	if ( !CBaseGameStats::GetLumpHeader( MAX_LUMP_COUNT, LoadBuffer, iLump, iLumpCount ) )
		return false;
	if ( iLump != ASWSTATS_LUMP_VERSION )
	{
		Msg( "Didn't find version header.  Expected lump type ASWSTATS_LUMP_VERSION, got lump type %d.  Skipping file.\n", iLump );
		return false;
	}
	ASW_Gamestats_Version_t versionLump;
	CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( versionLump ), &versionLump );
	if ( versionLump.m_iMagic != ASW_GAMESTATS_MAGIC )
	{
		Msg( "Incorrect magic # in version header.  Expected %x, got %x.  Skipping file.\n", ASW_GAMESTATS_MAGIC, versionLump.m_iMagic );
		return false;
	}
	if ( versionLump.m_iVersion != ASW_GAMESTATS_FILE_VERSION )
	{
		Msg( "Mismatched file version.  Expected file version %d, got %d. Skipping file.\n", ASW_GAMESTATS_FILE_VERSION, versionLump.m_iVersion  );
		return false;
	}

	ASW_Gamestats_LevelStats_t *pCurrentGame = NULL;

	// read all the lumps in the file
	while( CBaseGameStats::GetLumpHeader( MAX_LUMP_COUNT, LoadBuffer, iLump, iLumpCount ) )
	{
		switch ( iLump )
		{
		case ASWSTATS_LUMP_MAPHEADER: 
			{
				ASW_Gamestats_LevelStats_t::LevelHeader_t header;
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( ASW_Gamestats_LevelStats_t::LevelHeader_t ), &header );

				// quick sanity check on some data -- we get some stat files that start out OK but are corrupted later in the file
				if ( header.m_iTotalTime < 0 )
					return false;

				// if there's no interesting data, skip this file.  (Need to have server not send it in this case.)
				if ( header.m_iTotalTime == 0 )
					return false;

				pCurrentGame = FindOrAddMapStats( header.m_szMissionFilename );
				if ( pCurrentGame )
				{
					pCurrentGame->m_Header = header;
				}
				break; 
			}
		case ASWSTATS_LUMP_MARINE_KILLED:
			{
				CUtlVector<ASW_Gamestats_LevelStats_t::MarineDeathsLump_t> playerDeaths;

				playerDeaths.SetCount( iLumpCount );
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( ASW_Gamestats_LevelStats_t::MarineDeathsLump_t ), static_cast<void*>( playerDeaths.Base() ) );
				if ( pCurrentGame )
				{
					pCurrentGame->m_aMarineDeaths = playerDeaths;
				}
				break;
			}
		case ASWSTATS_LUMP_MARINE_DAMAGED:
			{
				CUtlVector<ASW_Gamestats_LevelStats_t::MarineTookDamageLump_t> playerDamage;

				playerDamage.SetCount( iLumpCount );
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( ASW_Gamestats_LevelStats_t::MarineTookDamageLump_t ), static_cast<void*>( playerDamage.Base() ) );
				if ( pCurrentGame )
				{
					pCurrentGame->m_aMarineTookDamage = playerDamage;
				}
				break;
			}
		case ASWSTATS_LUMP_BREADCRUMBS:
			{
				CUtlVector<ASW_Gamestats_LevelStats_t::BreadcrumbLump_t> breadcrumb;

				breadcrumb.SetCount( iLumpCount );
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( ASW_Gamestats_LevelStats_t::BreadcrumbLump_t ), static_cast<void*>( breadcrumb.Base() ) );
				if ( pCurrentGame )
				{
					pCurrentGame->m_aBreadcrumbs = breadcrumb;
				}
				break;
			}
		case ASWSTATS_LUMP_ITEM_DROPS:
			{
				CUtlVector<ASW_Gamestats_LevelStats_t::ItemDropsLump_t> item_drops;

				item_drops.SetCount( iLumpCount );
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( ASW_Gamestats_LevelStats_t::ItemDropsLump_t ), static_cast<void*>( item_drops.Base() ) );
				if ( pCurrentGame )
				{
					pCurrentGame->m_aItemDrops = item_drops;
				}
				break;
			}
		case ASWSTATS_LUMP_ALIEN_SPAWNS:
			{
				CUtlVector<ASW_Gamestats_LevelStats_t::AlienSpawnsLump_t> spawns;

				spawns.SetCount( iLumpCount );
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( ASW_Gamestats_LevelStats_t::AlienSpawnsLump_t ), static_cast<void*>( spawns.Base() ) );
				if ( pCurrentGame )
				{
					pCurrentGame->m_aAlienSpawns = spawns;
				}
				break;
			}
		case ASWSTATS_LUMP_ALIEN_DEATHS:
			{
				CUtlVector<ASW_Gamestats_LevelStats_t::AlienDeathsLump_t> deaths;

				deaths.SetCount( iLumpCount );
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( ASW_Gamestats_LevelStats_t::AlienDeathsLump_t ), static_cast<void*>( deaths.Base() ) );
				if ( pCurrentGame )
				{
					pCurrentGame->m_aAlienDeaths = deaths;
				}
				break;
			}
		case ASWSTATS_LUMP_MARINES:
			{
				CUtlVector<ASW_Gamestats_LevelStats_t::MarinesLump_t> marines;

				marines.SetCount( iLumpCount );
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( ASW_Gamestats_LevelStats_t::MarinesLump_t ), static_cast<void*>( marines.Base() ) );
				if ( pCurrentGame )
				{
					pCurrentGame->m_aMarines = marines;
				}
				break;
			}
		case ASWSTATS_LUMP_MISSION:
			{
				CUtlVector<ASW_Gamestats_LevelStats_t::MissionLump_t> team;

				team.SetCount( iLumpCount );
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( ASW_Gamestats_LevelStats_t::MissionLump_t ), static_cast<void*>( team.Base() ) );
				if ( pCurrentGame )
				{
					pCurrentGame->m_aMission = team;
				}
				break;
			}
		case ASWSTATS_LUMP_ROOMS:
			{
				CUtlVector<ASW_Gamestats_LevelStats_t::RoomLump_t> rooms;

				rooms.SetCount( iLumpCount );
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( ASW_Gamestats_LevelStats_t::RoomLump_t ), static_cast<void*>( rooms.Base() ) );
				if ( pCurrentGame )
				{
					pCurrentGame->m_aRooms = rooms;
				}
				break;
			}
		case ASWSTATS_LUMP_ENDTAG:
			{
				// check that end tag is valid -- should be version lump again
				ASW_Gamestats_Version_t versionLump;
				CBaseGameStats::LoadLump( LoadBuffer, iLumpCount, sizeof( versionLump ), &versionLump );
				if ( versionLump.m_iMagic != ASW_GAMESTATS_MAGIC )
				{
					Msg( "Incorrect magic # in version header.  Expected %x, got %x.  Skipping file.\n", ASW_GAMESTATS_MAGIC, versionLump.m_iMagic );
					return false;
				}
				if ( versionLump.m_iVersion != ASW_GAMESTATS_FILE_VERSION )
				{
					Msg( "Mismatched file version.  Expected file version %d, got %d. Skipping file.\n", ASW_GAMESTATS_FILE_VERSION, versionLump.m_iVersion  );
					return false;
				}
				bGotEndTag = true;
				break;
			}

		}
	}

	return bGotEndTag;
}
#endif
