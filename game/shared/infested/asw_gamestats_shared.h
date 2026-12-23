//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================
#ifndef ASW_GAMESTATS_SHARED_H
#define ASW_GAMESTATS_SHARED_H
#ifdef _WIN32
#pragma once
#endif
#include "cbase.h"
#include "tier1/utlvector.h"
#include "tier1/utldict.h"
#include "shareddefs.h"
#include "asw_shareddefs.h"
#include "asw_marine_skills.h"

enum ASWGameStatsVersions_t
{
	ASW_GAMESTATS_FILE_VERSION = 001,
	ASW_GAMESTATS_MAGIC = 0xDEADBEEF
};

enum ASWGameStatsLumpIds_t
{
	ASWSTATS_LUMP_VERSION = 1,
	ASWSTATS_LUMP_MAPHEADER,
	ASWSTATS_LUMP_MARINE_KILLED,
	ASWSTATS_LUMP_MARINE_DAMAGED,	
	ASWSTATS_LUMP_BREADCRUMBS,
	ASWSTATS_LUMP_ITEM_DROPS,
	ASWSTATS_LUMP_ALIEN_SPAWNS,
	ASWSTATS_LUMP_ALIEN_DEATHS,
	ASWSTATS_LUMP_MARINES,
	ASWSTATS_LUMP_MISSION,
	ASWSTATS_LUMP_ROOMS,
	ASWSTATS_LUMP_ENDTAG,
	MAX_LUMP_COUNT
};

struct ASW_Gamestats_Version_t
{
	int m_iMagic;			// always ASW_GAMESTATS_MAGIC
	int m_iVersion;
};

//=============================================================================
//
// ASW Game Level Stats Data
//
struct ASW_Gamestats_LevelStats_t
{
public:

	ASW_Gamestats_LevelStats_t();
	~ASW_Gamestats_LevelStats_t();
	ASW_Gamestats_LevelStats_t( const ASW_Gamestats_LevelStats_t &stats );

	// Level start and end
	void Init( const char *pszMapName, int nIPAddr, short nPort, float flStartTime );
	void InitMissionFilename( const char *pszMapName );
	void Shutdown( float flEndTime );
public:

	// Level header data.
	struct LevelHeader_t
	{
		static const unsigned short LumpId = ASWSTATS_LUMP_MAPHEADER;	// Lump ids.
		char			m_szMissionFilename[128];
		unsigned int	m_nIPAddr;									// IP Address of the server - 4 bytes stored as an int.
		unsigned short	m_nPort;									// Port the server is using.
		int				m_iTotalTime;								// time taken on that map
	};

	// Player deaths.
	struct MarineDeathsLump_t
	{
		static const unsigned short LumpId = ASWSTATS_LUMP_MARINE_KILLED;	// Lump ids.
		float			fTime;										// Time of the event
		short			nPosition[3];								// Position of death.
		byte			iAttackerClass;								// class of the attacker
		uint32			unCommanderSteamID;
		byte			bKO;
	};

	// Player damage.
	struct MarineTookDamageLump_t
	{
		static const unsigned short LumpId = ASWSTATS_LUMP_MARINE_DAMAGED;	// Lump ids.
		float			fTime;										// Time of the event
		short			nMarinePosition[3];
		short			nAttackerPosition[3];						// Position of attacker.
		byte			iAttackerClass;								// class of the attacker
		short			iDamage;									// Total damage.
		uint32			unCommanderSteamID;
	};

	// Breadcrumb trail of marine position/health over time
	struct BreadcrumbLump_t
	{
		static const unsigned short LumpId = ASWSTATS_LUMP_BREADCRUMBS;	// Lump ids.
		float			fTime;										// Time of the event
		short			nMarinePosition[3];
		unsigned short	iHealth;
		uint32			unCommanderSteamID;
	};

	// stores each item that dropped and who picked it up, if anyone did
	struct ItemDropsLump_t
	{
		static const unsigned short LumpId = ASWSTATS_LUMP_ITEM_DROPS;	// Lump ids.
		float			fTime;										// Time of the event
		short			nItemPosition[3];
		uint32			unCommanderSteamID;
		signed char		iDropSource;
		byte			iDropSourceClass;
		signed char		iDropSourceQuality;
		short int		iItemDefinitionID;
		byte			iItemLevel;
		signed char		iItemQuality;
		// TODO: attribute IDs + values
		byte			iNumAttribs;

		globalindex_t	iItemGlobalIndex;		// not saved
	};

	struct AlienSpawnsLump_t
	{
		static const unsigned short LumpId = ASWSTATS_LUMP_ALIEN_SPAWNS;	// Lump ids.
		float			fTime;										// Time of the event
		short			nPosition[3];
		byte			iAlienClass;
		byte			iAlienQuality;
		byte			iAlienSpawnType;
	};
	
	struct AlienDeathsLump_t
	{
		static const unsigned short LumpId = ASWSTATS_LUMP_ALIEN_DEATHS;	// Lump ids.
		float			fTime;										// Time of the event
		short			nPosition[3];
		byte			iAlienClass;
		byte			iAttackerClass;								// class of whoever killed this alien
		byte			iAlienQuality;
		byte			iAlienSpawnType;
	};

	// information about the selected marines
	struct MarinesLump_t
	{
		static const unsigned short LumpId = ASWSTATS_LUMP_MARINES;	// Lump ids.
		uint32			unCommanderSteamID;
		char			szCommanderName[32];
		byte			iMarineClass;
		signed char		iAbility[4];			// ability index for abilities taken into the mission

		// weapons taken into the mission
		short int		iItemDefinitionID[2];
		byte			iItemLevel[2];
		signed char		iItemQuality[2];

		byte			iLevel;
		int				iExperienceEarned;		// XP earned this mission
		short			iMoneyEarned;

		short			nKills;										// how many aliens he's killed
		short			nFriendlyFireDamage;
		short			nDamageTaken;
		short			nShotsFired;
		byte			iSkillPointsAwarded;

		// TODO: Number of skill points marine has spent in each ability?
	};

	// stats for the whole team, per attempt
	struct MissionLump_t
	{
		static const unsigned short LumpId = ASWSTATS_LUMP_MISSION;	// Lump ids.
 
		float			flTotalTime;
		float			flBriefingTime;
		float			flMissionTime;
		short			nKills;
		short			nRetryNum;
		byte			iNumPlayers;							// at start of mission
		byte			iDifficulty;
		byte			iMaxPlayers;
		bool			bSuccess;
	};


	struct RoomLump_t
	{
		static const unsigned short LumpId = ASWSTATS_LUMP_ROOMS;	// Lump ids.

		char			szRoomName[128];
		int				iPosX;
		int				iPosY;
		int				iSizeX;
		int				iSizeY;
	};

	// Data.
	LevelHeader_t						m_Header;						// Level header.
	CUtlVector<MarineDeathsLump_t>		m_aMarineDeaths;				// Vector of marine deaths.
	CUtlVector<MarineTookDamageLump_t>	m_aMarineTookDamage;			// Vector of marine damage.	
	CUtlVector<BreadcrumbLump_t>		m_aBreadcrumbs;					// trail of marine movements
	CUtlVector<ItemDropsLump_t>			m_aItemDrops;
	CUtlVector<AlienSpawnsLump_t>		m_aAlienSpawns;
	CUtlVector<AlienDeathsLump_t>		m_aAlienDeaths;
	CUtlVector<MarinesLump_t>			m_aMarines;
	CUtlVector<MissionLump_t>			m_aMission;						// data about the whole team, per attempt
	CUtlVector<RoomLump_t>				m_aRooms;

	// Temporary data.
	bool							m_bInitialized;		// Has the map Map Stat Data been initialized.
	float							m_flRoundStartTime;

	// converts entity classnames into a stat index number used by the above lumps
	static int GetStatsClass( const char *szClassname, const char *szTargetname = NULL);
};

//=============================================================================


// reported stats structure that contains all stats data uploaded from Infested server to Steam.  Note that this
// code will be shared between Infested server and processgamestats, which cracks the data file on the back end
struct ASWReportedStats_t
{
	ASWReportedStats_t();
	~ASWReportedStats_t();
	void Clear();
	ASW_Gamestats_LevelStats_t	*FindOrAddMapStats( const char *szMapName );
#ifdef GAME_DLL
	void AppendCustomDataToSaveBuffer( CUtlBuffer &SaveBuffer );
	bool LoadCustomDataFromBuffer( CUtlBuffer &LoadBuffer );
#endif 

	bool													m_bValidData;
	ASW_Gamestats_LevelStats_t								*m_pCurrentGame;
	CUtlVector<ASW_Gamestats_LevelStats_t*>					m_MapStats;
};

#endif // ASW_GAMESTATS_SHARED_H
