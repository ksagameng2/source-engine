//====== Copyright � 1996-2006, Valve Corporation, All rights reserved. =======//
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
#include "asw_weapon.h"
#include "asw_marine_profile.h"
#include "asw_game_resource.h"
#include "asw_marine_resource.h"
#include "asw_campaign_save.h"
#include "asw_debrief_stats.h"
#include "asw_player.h"
#include "asw_equipment_list.h"
#include "ivrenderview.h"
#include "fmtstr.h"
#include "asw_fail_advice.h"
#include "asw_rifle_grenade.h"
#include "asw_flamer_projectile.h"
#include "steamworks_gamestats.h"
#include "asw_burning.h"
#include "gameinterface.h"

// Must run with -gamestats to be able to turn on/off stats with ConVar below.
static ConVar asw_stats_track( "asw_stats_track", "0", FCVAR_ARCHIVE, "Turn on//off Infested stats tracking." );
static ConVar asw_stats_verbose( "asw_stats_verbose", "0", FCVAR_NONE, "Turn on//off verbose logging of stats." );
static ConVar asw_stats_nogameplaycheck( "asw_stats_nogameplaycheck", "0", FCVAR_NONE , "Disable normal check for valid gameplay, send stats regardless." );
extern ConVar steamworks_immediate_upload;
extern ConVar steamworks_show_uploads;

static void PrintGamestatsMemoryUsage( void )
{
	Msg( "--------------------------GAMESTATS MEMORY USAGE-----------------------------\n" );
	CASW_GameStats.PrintGamestatsMemoryUsage();
	Msg( "-----------------------------------------------------------------------------\n" );
}

static ConCommand ASW_PrintGamestatsMemoryUsage( "ASW_PrintGamestatsMemoryUsage", PrintGamestatsMemoryUsage, "Print details about gamestats memory usage", FCVAR_DEVELOPMENTONLY );

CASWGameStats CASW_GameStats;

// max stats recorded per list
#define MAX_STATS_REPORTED 8000


byte GetLight( CASW_Marine *pMarine )
{
	if ( !pMarine )
		return 255;

	return pMarine->m_iLightLevel;
}

//-----------------------------------------------------------------------------
// Purpose: Helper function to get class information for a weapon from damage info
//-----------------------------------------------------------------------------
Class_T GetWeaponClassFromDamageInfo( const CTakeDamageInfo& info)
{
	CBaseEntity* pAttacker = info.GetAttacker();
	CBaseEntity* pInflictor = info.GetInflictor();
	CBaseEntity* pWeapon = info.GetWeapon();
	
	if( !pWeapon )
	{
		DevMsg( CFmtStr("GAMESTATS ERROR: No weapon info. Attacker: %s\tInflictor: %s.\n", pAttacker ? pAttacker->GetClassname() : "NONE", pInflictor ? pInflictor->GetClassname() : "NONE" ) );
		return ( Class_T )CLASS_ASW_UNKNOWN;
	}

	return pWeapon->Classify();
}

//-----------------------------------------------------------------------------
// Purpose: Determines whether the specified damage was done by a marine
//-----------------------------------------------------------------------------
bool WasDamagedByMarine( const CTakeDamageInfo &info )
{
	CBaseEntity *pAttacker = info.GetAttacker();

	if( !pAttacker )
		return false;

	if( pAttacker->Classify() == CLASS_ASW_MARINE ||
		pAttacker->Classify() == CLASS_ASW_SENTRY_FLAMER ||
		pAttacker->Classify() == CLASS_ASW_SENTRY_CANNON ||
		pAttacker->Classify() == CLASS_ASW_SENTRY_FREEZE ||
		pAttacker->Classify() == CLASS_ASW_SENTRY_GUN )
		return true;

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Get the maximum value for a stat
//-----------------------------------------------------------------------------
template < typename T >
T GetMaxStat( const T &currentValue, const T &newValue )
{
	if( currentValue == 0 )
		return newValue;

	return MAX( currentValue , newValue );
}

//-----------------------------------------------------------------------------
// Purpose: Get the minimum value for a stat
//-----------------------------------------------------------------------------
template < typename T >
T GetMinStat( const T &currentValue, const T &newValue )
{
	if( currentValue == 0 )
		return newValue;

	return MIN( currentValue , newValue );
}

// Static data
CASWMissionStatTracker::StatContainerList_t* CASWMissionStatTracker::s_StatLists = new CASWMissionStatTracker::StatContainerList_t();

//-----------------------------------------------------------------------------
// Purpose: Level Init event
//-----------------------------------------------------------------------------
CASWMissionStatTracker::CASWMissionStatTracker()
: m_bIsTrackingEnabled( false )
{
}

//-----------------------------------------------------------------------------
// Purpose: Level Init event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_LevelInit( void )
{
	//OnSessionStart();
}

//-----------------------------------------------------------------------------
// Purpose: Level Shutdown Event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_LevelShutdown( float flElapsed )
{
	// check they actually started the mission and aren't on the campaign map/outro
	bool bIsRealGameplay = ( ASWGameRules()->GetGameState() >= ASW_GS_INGAME && ASWGameRules()->GetGameState() <= ASW_GS_DEBRIEF && flElapsed > 60.0f ); 

	if( !bIsRealGameplay )
		return;

	// End the session
	OnSessionEnd();
}

//-----------------------------------------------------------------------------
// Purpose: Marine Killed event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_MarineKilled( CASW_Marine *pMarine, const CTakeDamageInfo &info )
{
	// Player deaths.
	struct MarineDeathsStats_t
	{
		float			Time;										// Time of the event
		Vector			MarinePosition;									// MarinePosition of death.
		byte			AttackerClass;								// class of the attacker
		byte			MarineProfile;								// which marine this is
		byte			LightLevel;								// how much light is on the marine

		BEGIN_STAT_TABLE( "ASWMarineDeath" )
			REGISTER_STAT( Time );
			REGISTER_STAT( MarinePosition );
			REGISTER_STAT( AttackerClass );
			REGISTER_STAT( MarineProfile );
		END_STAT_TABLE()
	};

	MarineDeathsStats_t stat;
	stat.Time = gpGlobals->curtime;

	stat.MarinePosition = pMarine->GetAbsOrigin();

	CBaseEntity *pKiller = info.GetAttacker();
	stat.AttackerClass = pKiller ? pKiller->Classify() : NULL;

	stat.MarineProfile = pMarine->GetMarineProfile()->m_ProfileIndex;
	stat.LightLevel = GetLight( pMarine );

	// Set the marine's MissionComplete to false
	MarineStats_t *pMarineStats = GetMarineStats( pMarine->GetMarineProfile()->m_ProfileIndex );
	if( pMarineStats )
	{
		pMarineStats->MissionSuccess = false;
	}

	SubmitStat( stat );
}

//-----------------------------------------------------------------------------
// Purpose: Marine Took Damage event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_MarineTookDamage( CASW_Marine *pMarine, const CTakeDamageInfo &info )
{
	// Player damage.
	struct MarineTookDamageStats_t
	{
		float			Time;										// Time of the event
		Vector			MarinePosition;							// AlienPosition of the marine
		Vector			AttackerPosition;							// AlienPosition of attacker.
		byte			AttackerClass;								// class of the attacker
		short			Damage;									// Total damage.
		byte			MarineProfile;								// which marine this is
		byte			LightLevel;								// how much light is on the marine

		BEGIN_STAT_TABLE( "ASWMarineTookDamage" )
			REGISTER_STAT( Time )
			REGISTER_STAT( MarinePosition )
			REGISTER_STAT( AttackerPosition )
			REGISTER_STAT( AttackerClass )
			REGISTER_STAT( Damage )
			REGISTER_STAT( MarineProfile )
			REGISTER_STAT( LightLevel )
		END_STAT_TABLE()
	};

	MarineTookDamageStats_t stat;
	stat.Time = gpGlobals->curtime;

	// set the location of the event
	stat.MarinePosition = pMarine->GetAbsOrigin();

	CBaseEntity *pAttacker = info.GetAttacker();
	if ( pAttacker )
	{
		stat.AttackerClass = pAttacker ? pAttacker->Classify() : NULL;
		stat.AttackerPosition = pAttacker->GetAbsOrigin();
	}
	else
	{
		stat.AttackerPosition.Zero();
		stat.AttackerClass = 0;
	}

	stat.Damage = static_cast<int>( info.GetDamage() );
	stat.MarineProfile = pMarine->GetMarineProfile()->m_ProfileIndex;
	stat.LightLevel = GetLight( pMarine );

	SubmitStat( stat );

	// Track the total amount of damage taken by the marine
	CASW_Marine_Profile *pProfile = pMarine->GetMarineProfile();
	if( pProfile )
	{
		MarineStats_t* pMarineStats = GetMarineStats( pProfile->m_ProfileIndex );
		if( pMarineStats )
		{
			pMarineStats->DamageTaken += info.GetDamage();
		}
	}

	// Next, if the damage dealer was a marine, track weapon friendly fire stats
	if( WasDamagedByMarine( info ) )
	{
		// Get the weapon stats for the inflictor weapon
		DamagingWeaponStats_t* pWeaponStats = GetWeaponStats( GetWeaponClassFromDamageInfo( info ) );
		if( pWeaponStats )
		{
			pWeaponStats->TotalFFDamage += info.GetDamage();
			pWeaponStats->MaxFFDamage = GetMaxStat( pWeaponStats->MaxFFDamage, info.GetDamage() );
			pWeaponStats->MinFFDamage = GetMinStat( pWeaponStats->MinFFDamage, info.GetDamage() );
			pWeaponStats->ShotsHitFriends++;
		}
	}

}

//-----------------------------------------------------------------------------
// Purpose: Creates a trail of marine positions
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_MarineBreadcrumb( CASW_Marine *pMarine )
{
	// Breadcrumb trail of marine positions over time
	struct BreadcrumbStats_t
	{
		float			Time;										// Time of the event
		Vector			MarinePosition;
		byte			MarineProfile;								// which marine this is

		BEGIN_STAT_TABLE( "ASWMarineBreadcrumb" )
			REGISTER_STAT( Time )
			REGISTER_STAT( MarinePosition )
			REGISTER_STAT( MarineProfile )
		END_STAT_TABLE()
	};

	BreadcrumbStats_t stat;

	stat.Time = gpGlobals->curtime;

	// set the location of the event
	stat.MarinePosition = pMarine->GetAbsOrigin();

	stat.MarineProfile = pMarine->GetMarineProfile()->m_ProfileIndex;

	SubmitStat( stat );

}

//-----------------------------------------------------------------------------
// Purpose: Marine Reload event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_MarineReloading( CASW_Marine *pMarine, CBaseEntity *pWeapon )
{
	// Reload locations
	struct ReloadStats_t
	{
		float			Time;										// Time of the event
		Vector			MarinePosition;
		byte			MarineProfile;								// which marine this is
		byte			WeaponClass;								// which weapon it is

		BEGIN_STAT_TABLE( "ASWMarineReload" )
			REGISTER_STAT( Time )
			REGISTER_STAT( MarinePosition )
			REGISTER_STAT( MarineProfile )
			REGISTER_STAT( WeaponClass )
		END_STAT_TABLE()
	};

	ReloadStats_t stat;
	stat.Time = gpGlobals->curtime;

	// set the location of the event
	stat.MarinePosition = pMarine->GetAbsOrigin();

	stat.MarineProfile = pMarine->GetMarineProfile()->m_ProfileIndex;
	stat.WeaponClass = pWeapon ? pWeapon->Classify() : NULL;

	SubmitStat(stat);
}

//-----------------------------------------------------------------------------
// Purpose: Marine Pickup event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_MarineTookPickup( CASW_Marine *pMarine, CBaseEntity *pPickupClass, CBaseEntity *pDroppedClass )
{
	// Pickup locations
	struct PickupStats_t
	{
		float			Time;										// Time of the event
		Vector			MarinePosition;							// AlienPosition of the event
		byte			MarineProfile;								// which marine this is
		byte			PickupClass;								// which weapon they picked up
		byte			DroppedClass;								// which weapon they dropped, if any

		BEGIN_STAT_TABLE( "ASWMarinePickup" )
			REGISTER_STAT( Time )
			REGISTER_STAT( MarinePosition )
			REGISTER_STAT( MarineProfile )
			REGISTER_STAT( PickupClass )
			REGISTER_STAT( DroppedClass )
		END_STAT_TABLE()
	};

	PickupStats_t stat;
	stat.Time = gpGlobals->curtime;

	// set the location of the event 
	stat.MarinePosition = pMarine->GetAbsOrigin();

	stat.MarineProfile = pMarine->GetMarineProfile()->m_ProfileIndex;
	stat.PickupClass = pPickupClass ? pPickupClass->Classify() : NULL;
	stat.DroppedClass = pDroppedClass ? pDroppedClass->Classify() : NULL;

	SubmitStat( stat );
}

//-----------------------------------------------------------------------------
// Purpose: Alien Spawn event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_AlienSpawned( CBaseEntity *pAlien )
{
	struct AlienSpawnStats_t
	{
		float			Time;										// Time of the event
		Vector			AlienPosition;
		byte			AlienClass;

		BEGIN_STAT_TABLE( "ASWAlienSpawn" )
			REGISTER_STAT( Time )
			REGISTER_STAT( AlienPosition )
			REGISTER_STAT( AlienClass )
		END_STAT_TABLE()
	};

	AlienSpawnStats_t stat;
	stat.Time = gpGlobals->curtime;

	// set the location of the event
	stat.AlienPosition = pAlien->GetAbsOrigin();

	stat.AlienClass = pAlien ? pAlien->Classify() : NULL;

	SubmitStat( stat );
}

//-----------------------------------------------------------------------------
// Purpose: Alien Killed event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_AlienKilled( CBaseEntity *pAlien, const CTakeDamageInfo &info )
{
	struct AlienDeathsStats_t
	{
		float			Time;										// Time of the event
		Vector			AlienPosition;									// AlienPosition of death
		byte			AlienClass;
		byte			AttackerClass;								// class of whoever killed this alien

		BEGIN_STAT_TABLE( "ASWAlienDeath" )
			REGISTER_STAT( Time )
			REGISTER_STAT( AlienPosition )
			REGISTER_STAT( AlienClass )
			REGISTER_STAT( AttackerClass )
		END_STAT_TABLE()
	};

	AlienDeathsStats_t stat;
	stat.Time = gpGlobals->curtime;
	stat.AlienPosition = pAlien->GetAbsOrigin();
	stat.AlienClass = pAlien ? pAlien->Classify() : NULL;
	stat.AttackerClass = info.GetAttacker() ? info.GetAttacker()->Classify() : NULL ;

	SubmitStat( stat );

	// Track kill stats for the weapon
	DamagingWeaponStats_t *pStats = GetWeaponStats( GetWeaponClassFromDamageInfo( info ) );
	if( pStats )
	{
		pStats->TotalKills++;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Alien took damage event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_AlienTookDamage( CBaseEntity *pAlien, const CTakeDamageInfo &info )
{
	// Get the weapon stats for the inflictor weapon
	DamagingWeaponStats_t* pWeaponStats = GetWeaponStats( GetWeaponClassFromDamageInfo( info ) );
	if( pWeaponStats )
	{
		pWeaponStats->TotalDamage += info.GetDamage();
		pWeaponStats->MaxDamage = GetMaxStat( pWeaponStats->MaxDamage, info.GetDamage() );
		pWeaponStats->MinDamage = GetMinStat( pWeaponStats->MinDamage, info.GetDamage() );
		pWeaponStats->ShotsHitEnemies++;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Alien was burned
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_EntityBurned( CBaseEntity *pEntity, float fTotalDamage, CBaseEntity *pBurningWeapon /*= NULL */ )
{
	// Get stats for the burning weapon
	DamagingWeaponStats_t * pWeaponstats = GetWeaponStats( pBurningWeapon->Classify() );
	if( pWeaponstats )
	{
		//float totalDamage = info.m_fDamagePerInterval * info.m_fBurnInterval
	}
}

//-----------------------------------------------------------------------------
// Purpose: Start of mission event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_MissionStarted( void )
{
	// Enable tracking
	m_bIsTrackingEnabled = true;

	OnSessionStart();

	ResetMissionStats();

	// Set mission briefing time
	m_TeamStats.BriefTime = gpGlobals->curtime - ASWGameRules()->m_fBriefingStartedTime;
}

//-----------------------------------------------------------------------------
// Purpose: End of mission event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_MissionComplete( bool bSuccess, int iFinalFailAdvice, const FailAdviceMessageStatus_t *pFailStatus )
{
	// Track fail advice
	struct FailAdviceStats_t
	{
		byte			FailAdviceUsed;							// Fail Advice tracking for Jeep
		byte			FailAdvicePoints[ ASW_FAIL_ADVICE_TOTAL ];
		byte			FailAdvicePointsLastRound[ ASW_FAIL_ADVICE_TOTAL ];
		byte			FailAdviceData[ ASW_FAIL_ADVICE_TOTAL ];

		BEGIN_STAT_TABLE( "ASWFailAdvice" )
			REGISTER_STAT( FailAdviceUsed )
			REGISTER_STAT_ARRAY( FailAdvicePoints )
			REGISTER_STAT_ARRAY( FailAdvicePointsLastRound )
			REGISTER_STAT_ARRAY( FailAdviceData )
		END_STAT_TABLE()
	};

	FailAdviceStats_t *stat = new FailAdviceStats_t();
	stat->FailAdviceUsed = iFinalFailAdvice;

	// Fill up the fail data arrays
	for( unsigned i=0; i < ASW_FAIL_ADVICE_TOTAL; ++i )
	{
		stat->FailAdvicePoints[ i ] = pFailStatus[ i ].nPoints;
		stat->FailAdvicePointsLastRound[ i ] = pFailStatus[ i ].nPointsLastRound;
		stat->FailAdviceData[ i ] = pFailStatus[ i ].nData;
	}

	SubmitStat( stat );

	// Accumulate all of the mission stats
	AddEndOfMissionStats( bSuccess );

	// End the session
	OnSessionEnd();
}

//-----------------------------------------------------------------------------
// Purpose: Marine Healed event
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_MarineHealed( CASW_Marine *pMarine, int amount )
{
	struct MarineHealedStats_t
	{
		float		Time;
		Vector		MarinePosition;
		byte		HealAmount;

		BEGIN_STAT_TABLE( "ASWMarineHealed" )
			REGISTER_STAT( Time )
			REGISTER_STAT( MarinePosition )
			REGISTER_STAT( HealAmount )
		END_STAT_TABLE()
	};

	MarineHealedStats_t stat;
	stat.Time = gpGlobals->curtime;
	stat.MarinePosition = pMarine->GetAbsOrigin();
	stat.HealAmount = amount;

	SubmitStat( stat );
}

//-----------------------------------------------------------------------------
// Purpose: Get a static list of all gamestats containers.
//-----------------------------------------------------------------------------
IGameStatTracker::StatContainerList_t* CASWMissionStatTracker::GetStatContainerList( void )
{
	return s_StatLists;
}

//-----------------------------------------------------------------------------
// Purpose: Send all per-mission stats to the SQL server.
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::SubmitGameStats( KeyValues *pKV )
{
	int listCount = s_StatLists->Count();
	for( int i=0; i < listCount; ++i )
	{
		// Create a master key value that has stats everybody should share (map name, session ID, etc)
		(*s_StatLists)[i]->SendData(pKV);
		(*s_StatLists)[i]->Clear();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clear any accumulated mission stats
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::ResetMissionStats( void )
{
	// For each stat structure, clear all submitted stats
	int listCount = s_StatLists->Count();
	for( int i=0; i < listCount; ++i )
	{
		( *s_StatLists )[i]->Clear();
	}

	// Clear the marine stats
	ClearMarineStats();

	// Clear the weapon stats
	ClearWeaponStats();

	// Clear the team stats
	m_TeamStats.ResetTeamStats();
}

//-----------------------------------------------------------------------------
// Purpose: Adds stats tracked at the end of each mission
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::AddEndOfMissionStats( bool bSuccess )
{
	// Calculate and submit any remaining stats
	//TODO: Some of this might need cleaning up
	if( !ASWGameRules() )
		return;

	// Update marine stats
	CASW_Game_Resource *pGameResource = ASWGameResource();
	if ( !pGameResource )
		return;

	int iNumMarines = pGameResource->GetMaxMarineResources();

	CASW_Campaign_Save *pCampaign = ASWGameRules()->IsCampaignGame() ? ASWGameRules()->GetCampaignSave() : NULL;
	CASW_Debrief_Stats *pDebriefStats = ASWGameRules()->m_hDebriefStats.Get();

	int iTotalKills = 0;

	for (int i=0;i<iNumMarines;i++)
	{
		CASW_Marine_Resource *pMR = pGameResource->GetMarineResource( i );
		if ( !pMR )
			continue;

		CASW_Marine_Profile *pProfile = pMR->GetProfile();
		if ( !pProfile )
			continue;

		MarineStats_t* pMarineStats = GetMarineStats( pMR->m_MarineProfileIndex.Get() );
		ASSERT( pMarineStats != NULL );

		pMarineStats->TotalKills = pMR->m_iAliensKilled.Get();
		iTotalKills += pMarineStats->TotalKills;

		float acc = 0;
		if ( pMR->m_iPlayerShotsFired > 0 )
		{				
			acc = float( pMR->m_iPlayerShotsFired - pMR->m_iPlayerShotsMissed ) / float( pMR->m_iPlayerShotsFired );
			acc *= 100.0f;
		}
		pMarineStats->Accuracy = (int) acc;
		pMarineStats->TakenWoundDamage = pMR->m_bTakenWoundDamage.Get();
		pMarineStats->HealthHalved = pMR->m_bHealthHalved.Get();
		pMarineStats->ShotsFired = pMR->m_iShotsFired.Get();
		pMarineStats->FriendlyFireDamage = pMR->m_fFriendlyFireDamageDealt;

		if ( pProfile->GetMarineClass() == MARINE_CLASS_TECH )
		{
			pMarineStats->ClassSpecific = pMR->m_iFastDoorHacks + pMR->m_iFastComputerHacks;
		}
		else if ( pProfile->GetMarineClass() == MARINE_CLASS_MEDIC )
		{
			pMarineStats->ClassSpecific = pMR->m_iMedicHealing;
		}
		else if ( pProfile->GetMarineClass() == MARINE_CLASS_NCO )
		{
			pMarineStats->ClassSpecific = pMR->m_iMineKills;
		}
		else
		{
			pMarineStats->ClassSpecific = 0;
		}

		if ( pCampaign )
		{
			for (int k=0;k<ASW_NUM_MARINE_SKILLS;k++)
			{
				pMarineStats->MarineSkill[k] = pCampaign->m_iMarineSkill[pMR->m_MarineProfileIndex.Get()][k];
			}
			pMarineStats->SkillPointsAwarded = pDebriefStats ? pDebriefStats->m_iSkillPointsAwarded[i] : 0;
		}
		else
		{
			for ( int k=0;k<ASW_NUM_MARINE_SKILLS;k++ )
			{
				pMarineStats->MarineSkill[k] = pProfile->m_iSingleMissionSkills[k];
			}
			pMarineStats->SkillPointsAwarded = 0;
		}
	}

	// Send marine stats
	SubmitMarineStats();

	// Submit the weapon stats
	SubmitWeaponStats();

	// Update team stats
	m_TeamStats.TimeTaken = gpGlobals->curtime - ASWGameRules()->m_fMissionStartedTime;
	m_TeamStats.TotalKills = iTotalKills;
	m_TeamStats.Retries = pCampaign ? pCampaign->GetRetries() : 0;

	// count players
	m_TeamStats.NumPlayers = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
	{
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

		if ( pOtherPlayer && pOtherPlayer->IsConnected())
			m_TeamStats.NumPlayers++;
	}
	m_TeamStats.Campaign = ( pCampaign != NULL );
	m_TeamStats.Skill = ASWGameRules()->GetSkillLevel();
	m_TeamStats.Difficulty = ASWGameRules()->GetMissionDifficulty();
	m_TeamStats.MaxPlayers = gpGlobals->maxClients;

	CBasePlayer* pHost = UTIL_GetListenServerHost();
	if( pHost )
		Q_strcpy( m_TeamStats.HostNameID, pHost->GetPlayerName() );
	else
		Q_strcpy( m_TeamStats.HostNameID, "UNKNOWN");

	// Send team stats
	SubmitStat( m_TeamStats );
}

//-----------------------------------------------------------------------------
// Purpose: Retrieve stats for a marine by profile
//-----------------------------------------------------------------------------
CASWMissionStatTracker::MarineStats_t* CASWMissionStatTracker::GetMarineStats( int marineProfile )
{
	// If the profile exists, return it
	int listCount = m_MarineStats.Count();
	for( int i=0; i<listCount; ++i )
	{
		if( m_MarineStats[i]->MarineProfile == marineProfile )
			return m_MarineStats[i];
	}

	// Otherwise, the profile doesn't exist, so add it to the list and return it
	MarineStats_t* pStats = new MarineStats_t();
	pStats->MarineProfile = marineProfile;
	m_MarineStats.AddToTail(pStats);
	return pStats;
}

CASWMissionStatTracker::DamagingWeaponStats_t* CASWMissionStatTracker::GetWeaponStats( Class_T weaponClass )
{
	// First, make sure the weapon class is actually a weapon
	if( ! IsWeaponClass( weaponClass ) )
		return NULL;

	// If the weapon stat exists, return it
	int listCount = m_WeaponStats.Count();
	for( int i=0; i<listCount; ++i )
	{
		if( m_WeaponStats[i]->WeaponClass == weaponClass )
			return m_WeaponStats[i];
	}

	// Otherwise, the profile doesn't exist, so add it to the list and return it
	DamagingWeaponStats_t* pStats = new DamagingWeaponStats_t();
	pStats->WeaponClass = weaponClass;
	m_WeaponStats.AddToTail(pStats);
	return pStats;
}

//-----------------------------------------------------------------------------
// Purpose: Clears and deletes the list of marine stats.
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::ClearMarineStats( void )
{
	m_MarineStats.PurgeAndDeleteElements();
}

//-----------------------------------------------------------------------------
// Purpose: Clears and deletes the list of marine stats.
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::ClearWeaponStats( void )
{
	m_WeaponStats.PurgeAndDeleteElements();
}

//-----------------------------------------------------------------------------
// Purpose: Submits a stat table per marine
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::SubmitMarineStats( void )
{
	// Submit each marine stat, then clear the list
	int listCount = m_MarineStats.Count();
	for( int i=0; i<listCount; ++i )
	{
		SubmitStat( m_MarineStats[ i ] );
	}
	m_MarineStats.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: Submits a stat table per weapon
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::SubmitWeaponStats( void )
{
	// Submit each marine stat, then clear the list
	int listCount = m_WeaponStats.Count();
	for( int i=0; i<listCount; ++i )
	{
			// Calculate weapon accuracy
		if( m_WeaponStats[i]->ShotsFired > 0 )
			m_WeaponStats[ i ]->Accuracy =  m_WeaponStats[ i ]->ShotsHitEnemies / m_WeaponStats[ i ]->ShotsFired  * 100.0f;

		// Calculate average weapon damage
		if( m_WeaponStats[i]->ShotsHitEnemies > 0 )
			m_WeaponStats[ i ]->AvgDamage = m_WeaponStats[ i ]->TotalDamage / m_WeaponStats[ i ]->ShotsHitEnemies;

		// Calculate average FF damage
		if( m_WeaponStats[i]->ShotsHitFriends > 0 )
			m_WeaponStats[ i ]->AvgFFDamage = m_WeaponStats[ i ]->TotalFFDamage / m_WeaponStats[ i ]->ShotsHitFriends;

		SubmitStat( m_WeaponStats[ i ] );
	}
	m_WeaponStats.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: Fired whenever a marine shoots a weapon
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::Event_MarineWeaponFired( const CBaseEntity *pWeapon )
{
	DamagingWeaponStats_t *pStats = GetWeaponStats( const_cast<CBaseEntity*>( pWeapon )->Classify() );
	if( pStats )
	{
		pStats->ShotsFired++;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Performs all tasks pertinent to the start of a mission session
// Input  :  - 
//-----------------------------------------------------------------------------
void CASWMissionStatTracker::OnSessionStart( void )
{
	// If stat tracking is disabled, re-enable it
	if( m_bIsTrackingEnabled )
	{
		// End the steamworks gamestats session
		GetSteamWorksSGameStatsUploader().OnSessionStart();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Performs all tasks pertinent to the end of a mission session
// Input  :  - 
//-----------------------------------------------------------------e------------
void CASWMissionStatTracker::OnSessionEnd( void )
{
	if( !m_bIsTrackingEnabled )
		return;

	extern ConVar developer;

	// If stat tracking is disabled or we're in developer mode don't send anything
	if( asw_stats_track.GetBool() && developer.GetInt() == 0 )
	{

		// Make sure the session is going
		GetSteamWorksSGameStatsUploader().OnSessionStart();

		// Send off the mission stats
		KeyValues *pKVMaster = new KeyValues("unnamed");
		pKVMaster->SetString("MapID", STRING( gpGlobals->mapname ) );
		SubmitGameStats( pKVMaster );

		// Set steamworks gamestats exit status
		GetSteamWorksSGameStatsUploader().SetExitStatus(k_EGameStatsExitReturnToMainMenu);

		// End the steamworks gamestats session
		GetSteamWorksSGameStatsUploader().OnSessionEnd();
	}
	// Disable tracking
	m_bIsTrackingEnabled = false;

}

//-----------------------------------------------------------------------------
// Purpose: Performs all tasks pertinent marines spawning in
// Input  :  - 
//-----------------------------------------------------------------e------------
void CASWMissionStatTracker::Event_MarinesSpawned( void )
{
	// Track information available at the start of the mission, per marine
	CASW_Game_Resource *pGameResource = ASWGameResource();
	if ( !pGameResource )
		return;

	int iNumMarines = pGameResource->GetMaxMarineResources();

	for ( int i=0; i<iNumMarines; ++i)
	{
		CASW_Marine_Resource *pMR = pGameResource->GetMarineResource( i );
		if ( !pMR )
			continue;

		MarineStats_t* pMarineStats = GetMarineStats( pMR->m_MarineProfileIndex.Get() );
		ASSERT( pMarineStats != NULL );
		pMarineStats->MissionSuccess = true;

		// Set the player name
		CASW_Player *pPlayer = pMR->GetCommander();
		if( pPlayer )
		{
			Q_strcpy( pMarineStats->HostNameID, pPlayer->GetPlayerName() );	
		}
		else
			Q_strcpy( pMarineStats->HostNameID, "UNKNOWN");

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if(!pMarine)
			continue;

		// Get starting equip information
		CASW_Weapon *pWeaponPrimary = pMarine->GetASWWeapon( ASW_INVENTORY_SLOT_PRIMARY );
		CASW_Weapon *pWeaponSecondary = pMarine->GetASWWeapon( ASW_INVENTORY_SLOT_SECONDARY );
		CASW_Weapon *pWeaponExtra = pMarine->GetASWWeapon( ASW_INVENTORY_SLOT_EXTRA );
		if( pWeaponPrimary )
			pMarineStats->StartingEquips[ 0 ] = pWeaponPrimary->Classify();
		if( pWeaponSecondary )
			pMarineStats->StartingEquips[ 1 ] = pWeaponSecondary->Classify();
		if( pWeaponExtra )
			pMarineStats->StartingEquips[ 2 ] = pWeaponExtra->Classify();


		// 		for( int j=0; j<ASW_MAX_EQUIP_SLOTS; ++j )
		// 		{
		// 			pMarineStats->StartingEquips[ j ] = pMR->m_iWeaponsInSlots[ j ];
		// 		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
// Input  :  - 
//-----------------------------------------------------------------------------
CASWGameStats::CASWGameStats( void )
{
	gamestats = this;
	Clear();	
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
// Input  :  - 
//-----------------------------------------------------------------------------
CASWGameStats::~CASWGameStats( void )
{
	Clear();
}

//-----------------------------------------------------------------------------
// Purpose: Clear out game stats
// Input  :  - 
//-----------------------------------------------------------------------------
void CASWGameStats::Clear( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Adds our data to the gamestats data that gets uploaded.
//			Returns true if we added data, false if we didn't
//-----------------------------------------------------------------------------
bool CASWGameStats::AddDataForSend( KeyValues *pKV, StatSendType_t sendType )
{
	ASSERT( pKV != NULL );

	// we only have data to send at level shutdown
	if ( sendType != STATSEND_LEVELSHUTDOWN )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CASWGameStats::Init( void )
{
	ListenForGameEvent( "player_fullyjoined" );
	steamworks_show_uploads.SetValue( true );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Event handler
//-----------------------------------------------------------------------------
void CASWGameStats::FireGameEvent( IGameEvent *event )
{
// 	// Init steamworks gamestats
// 	if( FStrEq( event->GetName() , "player_fullyjoined" ) )
// 	{
// 		GetSteamWorksSGameStatsUploader().OnSessionStart();
// 	}
}

//-----------------------------------------------------------------------------
// Purpose: Forward level init events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_LevelInit( void )
{
	// Start a game server in Steam
	OnSessionStart();
	m_MissionStatTracker.Event_LevelInit();
}

//-----------------------------------------------------------------------------
// Purpose: Forward level shutdown events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_LevelShutdown( float flElapsed )
{
	m_MissionStatTracker.Event_LevelShutdown( flElapsed );
	OnSessionEnd();

#if !defined (_GAMECONSOLE) && !defined (NO_STEAM) 
	// Close the server.dll steam interfaces
	Steam3Server().Shutdown();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Forward marine death events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_MarineKilled( CASW_Marine *pMarine, const CTakeDamageInfo &info )
{
	if( !pMarine )
		return;

	m_MissionStatTracker.Event_MarineKilled( pMarine, info );
}

//-----------------------------------------------------------------------------
// Purpose: Forward marine took damage events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_MarineTookDamage( CASW_Marine *pMarine, const CTakeDamageInfo &info )
{
	if( !pMarine )
		return;

	m_MissionStatTracker.Event_MarineTookDamage( pMarine, info );
}

//-----------------------------------------------------------------------------
// Purpose: Forward marine breadcrumb events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_MarineBreadcrumb( CASW_Marine *pMarine )
{
	if( !pMarine )
		return;

	m_MissionStatTracker.Event_MarineBreadcrumb( pMarine );
}

//-----------------------------------------------------------------------------
// Purpose: Forward marine reloading events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_MarineReloading( CASW_Marine *pMarine, CBaseEntity *pWeapon )
{
	if( !pMarine || !pWeapon )
		return;

	m_MissionStatTracker.Event_MarineReloading( pMarine, pWeapon );
}

//-----------------------------------------------------------------------------
// Purpose: Forward marine pickup events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_MarineTookPickup( CASW_Marine *pMarine, CBaseEntity *pPickupClass, CBaseEntity *pDroppedClass )
{
	if( !pMarine )
		return;

	m_MissionStatTracker.Event_MarineTookPickup( pMarine, pPickupClass, pDroppedClass );
}

//-----------------------------------------------------------------------------
// Purpose: Forward alien spawn events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_AlienSpawned( CBaseEntity *pAlien )
{
	if( !pAlien )
		return;

	m_MissionStatTracker.Event_AlienSpawned( pAlien );
}

//-----------------------------------------------------------------------------
// Purpose: Forward alien death events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_AlienKilled( CBaseEntity *pAlien, const CTakeDamageInfo &info )
{
	if( !pAlien )
		return;

	m_MissionStatTracker.Event_AlienKilled( pAlien, info );
}

//-----------------------------------------------------------------------------
// Purpose: Forward alien took damage events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_AlienTookDamage( CBaseEntity *pAlien, const CTakeDamageInfo &info )
{
	if( !pAlien )
		return;

	m_MissionStatTracker.Event_AlienTookDamage( pAlien, info );
}

//-----------------------------------------------------------------------------
// Purpose: Forward alien burned events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_EntityBurned( CBaseEntity *pEntity, float fTotalDamage, CBaseEntity *pBurningWeapon /*= NULL */ )
{
	if( !pEntity || !pBurningWeapon )
		return;

	m_MissionStatTracker.Event_EntityBurned( pEntity, fTotalDamage, pBurningWeapon );
}

//-----------------------------------------------------------------------------
// Purpose: Forward mission start events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_MissionStarted( void )
{
	OnSessionStart();
	m_MissionStatTracker.Event_MissionStarted();
}

//-----------------------------------------------------------------------------
// Purpose: Forward mission end events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_MissionComplete( bool bSuccess, int iFinalFailAdvice, const FailAdviceMessageStatus_t *pFailStatus )
{
	m_MissionStatTracker.Event_MissionComplete( bSuccess, iFinalFailAdvice, pFailStatus );
	OnSessionEnd();
}

//-----------------------------------------------------------------------------
// Purpose: Forward marine healed events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_MarineHealed( CASW_Marine *pMarine, int amount )
{
	if( !pMarine )
		return;

	m_MissionStatTracker.Event_MarineHealed( pMarine, amount );
}

//-----------------------------------------------------------------------------
// Purpose: Print stat tracker memory usage
//-----------------------------------------------------------------------------
void CASWGameStats::PrintGamestatsMemoryUsage( void )
{
	m_MissionStatTracker.PrintGamestatMemoryUsage();
}

//-----------------------------------------------------------------------------
// Purpose: Forward Marine Shot Weapon events to stat trackers
//-----------------------------------------------------------------------------
void CASWGameStats::Event_MarineWeaponFired( const CBaseEntity *pWeapon )
{
	m_MissionStatTracker.Event_MarineWeaponFired( pWeapon );
}

//-----------------------------------------------------------------------------
// Purpose: Handles the start of a new steamworks gamestats session
//-----------------------------------------------------------------------------
void CASWGameStats::OnSessionStart( void )
{
	// Begin a steamworks gamestats session
	//GetSteamWorksSGameStatsUploader().OnSessionStart();
}

//-----------------------------------------------------------------------------
// Purpose: Handles the end of a new steamworks gamestats session
//-----------------------------------------------------------------------------
void CASWGameStats::OnSessionEnd( void )
{
	// End the steamworks gamestats session
	//GetSteamWorksSGameStatsUploader().OnSessionEnd();
}

//-----------------------------------------------------------------------------
// Purpose: Alert stat trackers of marines spawning in
//-----------------------------------------------------------------------------
void CASWGameStats::Event_MarinesSpawned( void )
{
	m_MissionStatTracker.Event_MarinesSpawned();
}

CASWMissionStatTracker::DamagingWeaponStats_t::DamagingWeaponStats_t()
: WeaponClass( 0 )
, Accuracy( 0 )
, MaxDamage( 0 )
, MinDamage( 0 )
, AvgDamage( 0 )
, MaxFFDamage( 0 )
, MinFFDamage( 0 )
, AvgFFDamage( 0 )
, TotalDamage( 0 )
, TotalFFDamage( 0 )
, TotalKills( 0 )
, ShotsFired( 0 )
, ShotsHitEnemies( 0 )
, ShotsHitFriends( 0 )
{
}

CASWMissionStatTracker::ItemMissionStats_t::ItemMissionStats_t()
{
}