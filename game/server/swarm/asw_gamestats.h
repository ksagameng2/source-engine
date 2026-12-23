//====== Copyright © 1996-2006, Valve Corporation, All rights reserved. =======//
//
// Purpose: 
//
//=============================================================================//
#ifndef ASW_GAMESTATS_H
#define ASW_GAMESTATS_H
#ifdef _WIN32
#pragma once
#endif

#include "GameStats.h"
#include "asw_gamestats_shared.h"
#include "GameEventListener.h"
#include "utlvector.h"

// Forward declarations
class CASW_Player;
class CASW_Marine;
struct FailAdviceMessageStatus_t;
class CASW_BurnInfo;

//=============================================================================
//
// Class for tracking per-campaign server side stats
//
class CASWCampaignStatTracker : public IGameStatTracker
{
public:
	// Events
	void Event_LevelInit( void );
	void Event_LevelShutdown( float flElapsed );
	void Event_MarineKilled( CASW_Marine *pMarine, const CTakeDamageInfo &info );
	void Event_MarineTookDamage( CASW_Marine *pMarine, const CTakeDamageInfo &info );
	void Event_MarineBreadcrumb( CASW_Marine *pMarine );
	void Event_MarineReloading( CASW_Marine *pMarine, const char *szWeaponClass );
	void Event_MarineTookPickup( CASW_Marine *pMarine, const char *szPickupClass, const char *szDroppedClass );
	void Event_AlienSpawned( CBaseEntity *pAlien );
	void Event_AlienKilled( CBaseEntity *pAlien, const CTakeDamageInfo &info );
	void Event_MissionStarted();
	void Event_MissionComplete( bool bSuccess );

private:

	// Retrieve the static list of stat containers
	virtual StatContainerList_t* GetStatContainerList();

	// Send all of the accumulated stats for the current mission
	void SendCampaignStats( void );

	// Reset all mission stats
	void ResetCampaignStats( void );

	// Submit all the marine stats for send
	virtual void SubmitGameStats( void );

	// A static list of all the stat containers, one for each data structure being tracked
	static StatContainerList_t * s_StatLists;
};
//=============================================================================


//=============================================================================
//
// Class for tracking per-mission server side stats
//
class CASWMissionStatTracker : public IGameStatTracker
{
public:
	CASWMissionStatTracker();

	// Events
	void Event_LevelInit( void );
	void Event_LevelShutdown( float flElapsed );
	void Event_MarineKilled( CASW_Marine *pMarine, const CTakeDamageInfo &info );
	void Event_MarineTookDamage( CASW_Marine *pMarine, const CTakeDamageInfo &info );
	void Event_MarineBreadcrumb( CASW_Marine *pMarine );
	void Event_MarineReloading( CASW_Marine *pMarine, CBaseEntity *pWeapon );
	void Event_MarineTookPickup( CASW_Marine *pMarine, CBaseEntity *pPickupClass, CBaseEntity *pDroppedClass );
	void Event_AlienSpawned( CBaseEntity *pAlien );
	void Event_AlienKilled( CBaseEntity *pAlien, const CTakeDamageInfo &info );
	void Event_AlienTookDamage( CBaseEntity *pAlien, const CTakeDamageInfo &info );
	void Event_EntityBurned( CBaseEntity *pEntity, float fTotalDamage, CBaseEntity *pBurningWeapon = NULL );
	void Event_MissionStarted( void );
	void Event_MissionComplete(  bool bSuccess, int iFinalFailAdvice, const FailAdviceMessageStatus_t *pFailStatus  );
	void Event_MarineHealed( CASW_Marine *pMarine, int amount );
	void Event_MarineWeaponFired( const CBaseEntity *pWeapon );
	void Event_MarinesSpawned( void );
	void OnSessionStart( void );
	void OnSessionEnd( void );

	// Send all of the accumulated stats for the current mission
	virtual void SubmitGameStats( KeyValues *pKV );

private:

	// Stats tracked once per mission, tracks various non-damaging weapon stats
	struct ItemMissionStats_t
	{
		ItemMissionStats_t();

		byte			AmmoDistributed[ASW_AMMO_BAG_SLOTS];		// ( Ammo Bag )Ammo distribution counts for each ammo type




		BEGIN_STAT_TABLE( "ASWItemMissionStats" )
		END_STAT_TABLE()
	};

	// Stats tracked per-weapon
	struct DamagingWeaponStats_t
	{
		DamagingWeaponStats_t();

		byte			WeaponClass;								// Which weapon the stats are for
		byte			Accuracy;									// Total accuracy of this weapon for the mission
		float			MaxDamage;									// The highest peak damage the weapon has done
		float			MinDamage;									// The lowest peak damage the weapon has done
		float			AvgDamage;
		float			MaxFFDamage;								// Peak FF damage done
		float			MinFFDamage;								// Low peak FF damage done
		float			AvgFFDamage;
		float			TotalDamage;								// The total amount of damage done for the mission
		float			TotalFFDamage;								// The amount of friendly fire done
		short			TotalKills;								// Total number of kills for the weapon
		short			ShotsFired;								// Total shots fired
		short			ShotsHitEnemies;							// Total shots that hit enemies
		short			ShotsHitFriends;							// Total shots that hit friends

		BEGIN_STAT_TABLE( "ASWWeaponStats" )
			REGISTER_STAT( WeaponClass )
			REGISTER_STAT( Accuracy )
			REGISTER_STAT( MaxDamage )
			REGISTER_STAT( MinDamage )
			REGISTER_STAT( AvgDamage )
			REGISTER_STAT( MaxFFDamage )
			REGISTER_STAT( MinFFDamage )
			REGISTER_STAT( AvgFFDamage )
			REGISTER_STAT( TotalDamage )
			REGISTER_STAT( TotalFFDamage )
			REGISTER_STAT( TotalKills )
			REGISTER_STAT( ShotsFired )
			REGISTER_STAT( ShotsHitEnemies )
			REGISTER_STAT( ShotsHitFriends )
		END_STAT_TABLE()
	};
	// Keep a list of all weapons used in the mission
	typedef CUtlVector< DamagingWeaponStats_t* > WeaponStatsList_t;

	// information about the selected marines
	struct MarineStats_t
	{
		byte			MarineProfile;								// which marine this is
		byte			StartingEquips[ASW_MAX_EQUIP_SLOTS];		// Starting marine equip info
		byte			MarineSkill[ASW_NUM_MARINE_SKILLS];		// marine skill points at start of mission (after briefing)
		char			HostNameID[32];								// The players steam name
		bool			TakenWoundDamage;
		bool			HealthHalved;
		short			TotalKills;										// how many aliens he's killed
		byte			Accuracy;									// from 1-100
		float			FriendlyFireDamage;
		float			DamageTaken;
		short			ShotsFired;
		float			ClassSpecific;								// aliens burned/health healed/fast hacks
		byte			SkillPointsAwarded;
		bool			MissionSuccess;								// True if the marine lived to the end of the mission, FALSE if not

		BEGIN_STAT_TABLE( "ASWMarineMissionStats" )
			REGISTER_STAT( MarineProfile )
			REGISTER_STAT_ARRAY( StartingEquips )
			REGISTER_STAT_ARRAY( MarineSkill )
			REGISTER_STAT_STRING( HostNameID )
			REGISTER_STAT( TakenWoundDamage )
			REGISTER_STAT( HealthHalved )
			REGISTER_STAT( TotalKills )
			REGISTER_STAT( Accuracy )
			REGISTER_STAT( FriendlyFireDamage )
			REGISTER_STAT( DamageTaken )
			REGISTER_STAT( ShotsFired )
			REGISTER_STAT( ClassSpecific )
			REGISTER_STAT( SkillPointsAwarded )
			REGISTER_STAT( MissionSuccess )
		END_STAT_TABLE()
	};
	// Keep a list of all marines in the mission
	typedef CUtlVector< MarineStats_t* > MarineStatsList_t;

	// stats for the whole team, per attempt
	struct TeamMissionStats_t
	{	
		float			TimeTaken;
		short			TotalKills;
		byte			Retries;
		byte			NumPlayers;									// at start of mission
		bool			Campaign;
		byte			Difficulty;
		byte			Skill;
		byte			MaxPlayers;
		char			HostNameID[32];								// The hosts steam name
		float			BriefTime;									// How long was the team in the briefing screen?

		inline void ResetTeamStats( void )
		{
			TimeTaken = 0.0f;
			TotalKills = 0;
			Retries = 0;
			NumPlayers = 0;
			Campaign = 0;
			Difficulty = 0;
			Skill = 0;
			MaxPlayers = 0;
			Q_strcpy( HostNameID, "UNKNOWN");
			BriefTime = 0.0f;
		}

		BEGIN_STAT_TABLE( "ASWTeamMissionStats" )
			REGISTER_STAT( TimeTaken )
			REGISTER_STAT( TotalKills )
			REGISTER_STAT( Retries )
			REGISTER_STAT( NumPlayers )
			REGISTER_STAT( Campaign )
			REGISTER_STAT( Difficulty )
			REGISTER_STAT( Skill )
			REGISTER_STAT( MaxPlayers )
			REGISTER_STAT_STRING( HostNameID )
			REGISTER_STAT( BriefTime )
		END_STAT_TABLE()
	};

	// Retrieve the static list of stat containers
	virtual StatContainerList_t* GetStatContainerList( void );

	// Reset all mission stats
	void ResetMissionStats( void );

	// Add any remaining mission stats before send
	void AddEndOfMissionStats( bool bSuccess );

	// Get marine stats by profile
	MarineStats_t* GetMarineStats( int marineProfile );

	// Get weapon stats by class
	DamagingWeaponStats_t* GetWeaponStats( Class_T weaponClass );

	// Submit all the marine stats for send
	void SubmitMarineStats( void );

	// Submit all the weapon stats for send
	void SubmitWeaponStats( void );

	// Clear the list of marine stats
	void ClearMarineStats( void );

	void ClearWeaponStats( void );

	MarineStatsList_t m_MarineStats;
	WeaponStatsList_t m_WeaponStats;
	TeamMissionStats_t m_TeamStats;

	// A static list of all the stat containers, one for each data structure being tracked
	static StatContainerList_t * s_StatLists;

	bool m_bIsTrackingEnabled;
};
//=============================================================================

//=============================================================================
//
// Infested Game Stats Class
//
class CASWGameStats : public CBaseGameStats, public CGameEventListener, public CAutoGameSystem
{
public:

	// Constructor/Destructor.
	CASWGameStats( void );
	~CASWGameStats( void );

	virtual void Clear( void );
	virtual bool UseOldFormat() { return false; }
	virtual bool AddDataForSend( KeyValues *pKV, StatSendType_t sendType );
	virtual bool Init( void );

	// Events. Forwarded to Mission Tracker and Campaign Tracker as needed.
	virtual void Event_LevelInit( void );
	virtual void Event_LevelShutdown( float flElapsed );

	void Event_MarineKilled( CASW_Marine *pMarine, const CTakeDamageInfo &info );
	void Event_MarineTookDamage( CASW_Marine *pMarine, const CTakeDamageInfo &info );
	void Event_MarineBreadcrumb( CASW_Marine *pMarine );
	void Event_MarineReloading( CASW_Marine *pMarine, CBaseEntity *pWeapon );
	void Event_MarineTookPickup( CASW_Marine *pMarine, CBaseEntity *pPickupClass, CBaseEntity *pDroppedClass );
	void Event_AlienSpawned( CBaseEntity *pAlien );
	void Event_AlienKilled( CBaseEntity *pAlien, const CTakeDamageInfo &info );
	void Event_AlienTookDamage( CBaseEntity *pAlien, const CTakeDamageInfo &info );
	void Event_EntityBurned( CBaseEntity *pEntity, float fTotalDamage, CBaseEntity *pBurningWeapon = NULL );
	void Event_MissionStarted( void );
	void Event_MissionComplete( bool bSuccess, int iFinalFailAdvice, const FailAdviceMessageStatus_t *pFailStatus );
	void Event_MarineHealed( CASW_Marine *pMarine, int amount );
	void Event_MarineWeaponFired( const CBaseEntity *pWeapon );
	void Event_MarinesSpawned( void );

	void OnSessionStart( void );
	void OnSessionEnd( void );

	virtual void FireGameEvent( IGameEvent * event );

	void PrintGamestatsMemoryUsage( void );

private:
	CASWMissionStatTracker m_MissionStatTracker;
};

// Utility functions
//int GetStatsClassForEquip( int iEquipIndex, bool bExtra );
//int GetStatsClassForMarine( int iMarineProfileIndex );

extern CASWGameStats CASW_GameStats;

#endif // ASW_GAMESTATS_H
