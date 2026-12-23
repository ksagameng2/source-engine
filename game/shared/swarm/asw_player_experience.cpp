#include "cbase.h"

#ifdef CLIENT_DLL
	#define CASW_Equip_Req C_ASW_Equip_Req 
	#include "c_asw_player.h"
	#include "c_asw_marine.h"
	#include "c_asw_game_resource.h"
	#include "c_asw_marine_resource.h"
	#include "asw_input.h"
	#include "c_asw_weapon.h"
	#include "c_asw_game_resource.h"
	#include "clientmode_asw.h"
	#include "c_asw_objective.h"
	#include "c_asw_debrief_stats.h"
	#include "asw_hud_objective.h"	
	#include "asw_equip_req.h"
#ifndef _GAMECONSOLE
	#include "steam/isteamuserstats.h"
	#include "steam/isteamfriends.h"
	#include "steam/isteamutils.h"
	#include "steam/steam_api.h"
#endif
	#define CASW_Marine C_ASW_Marine
	#define CASW_Marine_Resource C_ASW_Marine_Resource
	#define CASW_Weapon C_ASW_Weapon
	#define CASW_Debrief_Stats C_ASW_Debrief_Stats
	#define CASW_Objective C_ASW_Objective	
#else
	#include "player.h"
	#include "asw_player.h"
	#include "asw_marine.h"
	#include "asw_marine_resource.h"
	#include "asw_weapon.h"
	#include "asw_objective.h"
	#include "asw_debrief_stats.h"
#ifndef _GAMECONSOLE
	#include "steam/isteamgameserverstats.h"
	#include "gameinterface.h"
#endif
#endif
#include "asw_gamerules.h"
#include "asw_shareddefs.h"
#include "asw_weapon_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


// Experience levels

int g_iLevelExperience[ ASW_NUM_EXPERIENCE_LEVELS ]=
{
	0,
	1000,
	2100,
	3300,
	4600,
	6000,
	7500,
	9100,
	10800,
	12600,
	14500,
	16500,
	18600,
	20800,
	23100,
	25500,
	28000,
	30600,
	33400,
	36400,
	39600,
	43000,
	46600,
	50400,
	54400,
	58600,
	63000,
	67600,
	72400,
	77400
};

int g_iXPAward[ ASW_NUM_XP_TYPES ]=
{
	1000, // ASW_XP_MISSION,
	50, // ASW_XP_KILLS,
	100, // ASW_XP_TIME,
	100, // ASW_XP_FRIENDLY_FIRE,
	100, // ASW_XP_DAMAGE_TAKEN,
 	50, // ASW_XP_HEALING,
 	50, // ASW_XP_HACKING
};

#define ASW_MISSION_XP_AWARD_ON_FAILURE 750					// XP award divided up between objectives

// Weapon unlocks

struct ASW_Weapon_Unlock
{
	ASW_Weapon_Unlock( const char *szWeaponClass, int iLevel )
	{
		m_pszWeaponClass = szWeaponClass;
		m_iLevel = iLevel;
	}
	const char *m_pszWeaponClass;
	int m_iLevel;					// player level needed to unlock
};

// Keep Equipment.res in the same order as this

ASW_Weapon_Unlock g_WeaponUnlocks[]=
{
	ASW_Weapon_Unlock( "asw_weapon_normal_armor",				1 ),
	ASW_Weapon_Unlock( "asw_weapon_pdw",						2 ),
	ASW_Weapon_Unlock( "asw_weapon_buff_grenade",				3 ),
	ASW_Weapon_Unlock( "asw_weapon_sentry_freeze",				4 ),
	ASW_Weapon_Unlock( "asw_weapon_hornet_barrage",				5 ),
	ASW_Weapon_Unlock( "asw_weapon_tesla_gun",					6 ),
	ASW_Weapon_Unlock( "asw_weapon_laser_mines",				7 ),
	ASW_Weapon_Unlock( "asw_weapon_railgun",					8 ),
	ASW_Weapon_Unlock( "asw_weapon_stim",						9 ),
	ASW_Weapon_Unlock( "asw_weapon_flamer",						10 ),
	ASW_Weapon_Unlock( "asw_weapon_tesla_trap",					11 ),
	ASW_Weapon_Unlock( "asw_weapon_heal_gun",					12 ),
	ASW_Weapon_Unlock( "asw_weapon_freeze_grenades",			13 ),
	ASW_Weapon_Unlock( "asw_weapon_mining_laser",				14 ),
	ASW_Weapon_Unlock( "asw_weapon_electrified_armor",			15 ),
	ASW_Weapon_Unlock( "asw_weapon_chainsaw",					16 ),
	ASW_Weapon_Unlock( "asw_weapon_grenades",					17 ),
	ASW_Weapon_Unlock( "asw_weapon_sentry_flamer",				18 ),
	ASW_Weapon_Unlock( "asw_weapon_bait",						19 ),
	ASW_Weapon_Unlock( "asw_weapon_minigun",					20 ),
	ASW_Weapon_Unlock( "asw_weapon_flashlight",					21 ),
	ASW_Weapon_Unlock( "asw_weapon_sniper_rifle",				22 ),
	ASW_Weapon_Unlock( "asw_weapon_night_vision",				23 ),
	ASW_Weapon_Unlock( "asw_weapon_sentry_cannon",				24 ),
	ASW_Weapon_Unlock( "asw_weapon_mines",						25 ),
	ASW_Weapon_Unlock( "asw_weapon_grenade_launcher",			26 ),
};

// given an Experience total, this tells you the player's level
int LevelFromXP( int iExperience )
{
	if ( iExperience == 0 )
		return 0;

	for ( int i = 0; i < NELEMS( g_iLevelExperience ); i++ )
	{
		if ( iExperience < g_iLevelExperience[ i ] )
		{
			return i;
		}
	}
	return NELEMS( g_iLevelExperience );
}

// this will return either the cumulative total XP for a particular level,
// or it will return the XP needed to level up (the difference between XP for the specified level and the next)
int XPForLevel( int iLevel, bool bTotal )
{
	Assert( iLevel > 0 && iLevel <= NELEMS( g_iLevelExperience ) );
	if ( bTotal )
	{
		return g_iLevelExperience[ iLevel - 1 ];
	}
	if ( iLevel == NELEMS( g_iLevelExperience ) )
	{
		return -1;		// at the level cap
	}
	return g_iLevelExperience[ iLevel + 1 ] - g_iLevelExperience[ iLevel ];
}

void CASW_Player::CalculateEarnedXP()
{
	for ( int i = 0; i < ASW_NUM_XP_TYPES; i++ )
	{
		m_iEarnedXP[ i ] = 0;
	}

	// no XP if you don't have a marine resource
	if ( !ASWGameResource() || !ASWGameResource()->GetFirstMarineResourceForPlayer( this ) )
		return;

	int iNumObjectives = 0;
	int iNumObjectivesComplete = 0;
	float flPartialScale = 1.0f;	// this is used to scale XP rewards that should be small if you've only completed part of the mission
	if ( ASWGameRules()->GetMissionSuccess() )
	{
		// XP for completing the mission
		m_iEarnedXP[ ASW_XP_MISSION ] = g_iXPAward[ ASW_XP_MISSION ];
	}
	else
	{
		// if failed the mission, award XP per completed objective		
		for ( int i = 0; i < ASW_MAX_OBJECTIVES; i++ )
		{
			CASW_Objective *pObjective = ASWGameResource()->GetObjective( i );
			if ( pObjective )
			{
				iNumObjectives++;
				if ( pObjective->IsObjectiveComplete() )
				{
					iNumObjectivesComplete++;
				}
			}
		}
		if ( iNumObjectives > 0 )
		{
			flPartialScale = ( (float) iNumObjectivesComplete / (float) iNumObjectives );
			m_iEarnedXP[ ASW_XP_MISSION ] += ASW_MISSION_XP_AWARD_ON_FAILURE * flPartialScale;			
		}
		else
		{
			flPartialScale = 0.0f;
		}
	}

	// query debrief stats to see how much XP we should award based on performance
	CASW_Debrief_Stats *pDebrief = GetDebriefStats();
	if ( pDebrief )
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetFirstMarineResourceForPlayer( this );
		if ( pMR )
		{
			int iMarineIndex = ASWGameResource()->GetMarineResourceIndex( pMR );
			if ( iMarineIndex != -1 )
			{
				// XP per kill, capped
				m_iEarnedXP[ ASW_XP_KILLS ] = pDebrief->GetKills( iMarineIndex );
				m_iEarnedXP[ ASW_XP_KILLS ] = ( clamp<int>( m_iEarnedXP[ ASW_XP_KILLS ], 0, 100 ) / 100.0f ) * g_iXPAward[ ASW_XP_KILLS ];

				// FF
				m_iEarnedXP[ ASW_XP_FRIENDLY_FIRE ] = 50 - pDebrief->GetFriendlyFire( iMarineIndex );
				m_iEarnedXP[ ASW_XP_FRIENDLY_FIRE ] = ( clamp<int>( m_iEarnedXP[ ASW_XP_FRIENDLY_FIRE ], 0, 50 ) / 50.0f ) * g_iXPAward[ ASW_XP_FRIENDLY_FIRE ];
				m_iEarnedXP[ ASW_XP_FRIENDLY_FIRE ] = flPartialScale * m_iEarnedXP[ ASW_XP_FRIENDLY_FIRE ];

				// damage taken
				m_iEarnedXP[ ASW_XP_DAMAGE_TAKEN ] = 50 - pDebrief->GetDamageTaken( iMarineIndex );
				m_iEarnedXP[ ASW_XP_DAMAGE_TAKEN ] = ( clamp<int>( m_iEarnedXP[ ASW_XP_DAMAGE_TAKEN ], 0, 50 ) / 50.0f ) * g_iXPAward[ ASW_XP_DAMAGE_TAKEN ];
				m_iEarnedXP[ ASW_XP_DAMAGE_TAKEN ] = flPartialScale * m_iEarnedXP[ ASW_XP_DAMAGE_TAKEN ];

				// healing
				m_iEarnedXP[ ASW_XP_HEALING ] = pDebrief->GetHealthHealed( iMarineIndex );
				m_iEarnedXP[ ASW_XP_HEALING ] = ( clamp<int>( m_iEarnedXP[ ASW_XP_HEALING ], 0, 200 ) / 200.0f ) * g_iXPAward[ ASW_XP_HEALING ];

				// hacking
				m_iEarnedXP[ ASW_XP_HACKING ] = pDebrief->GetFastHacks( iMarineIndex );
				m_iEarnedXP[ ASW_XP_HACKING ] = ( clamp<int>( m_iEarnedXP[ ASW_XP_HACKING ], 0, 2 ) / 2.0f ) * g_iXPAward[ ASW_XP_HACKING ];
			}

			// time
			int speedrun_time = pDebrief->GetSpeedrunTime();

			// award full XP if you get less than the speedrun_time
			// TODO: tiers of speedrunning? via medals with xp bonus?
			if ( pDebrief->GetTimeTaken() < speedrun_time )
			{
				m_iEarnedXP[ ASW_XP_TIME ] = g_iXPAward[ ASW_XP_TIME ];
			}
			else
			{
				const float flMaxTime = 3 * 60;	// max of 3 minutes over
				float flReduction = ( pDebrief->GetTimeTaken() - speedrun_time ) / flMaxTime;
				flReduction = 1.0f - clamp<int>( flReduction, 0.0f, 1.0f );
				m_iEarnedXP[ ASW_XP_TIME ] = g_iXPAward[ ASW_XP_TIME ] * flReduction;
			}
			m_iEarnedXP[ ASW_XP_TIME ] = flPartialScale * m_iEarnedXP[ ASW_XP_TIME ];
		}
	}

	for ( int i = 0; i < ASW_XP_TOTAL; i++ )
	{
		m_iEarnedXP[ ASW_XP_TOTAL ] += m_iEarnedXP[ i ];
	}
}


int CASW_Player::GetLevel()
{
	return LevelFromXP( GetExperience() );
}


int CASW_Player::GetLevelBeforeDebrief()
{
	return LevelFromXP( GetExperienceBeforeDebrief() );
}

void CASW_Player::RequestExperience()
{
#if !defined(NO_STEAM)

#ifdef CLIENT_DLL
	Assert( steamapicontext->SteamUserStats() );
	if ( steamapicontext->SteamUserStats() )
	{
		if ( IsLocalPlayer( this ) )
		{
			steamapicontext->SteamUserStats()->RequestCurrentStats();
		}
		else
		{
			player_info_t pi;
			if ( engine->GetPlayerInfo( entindex(), &pi ) && pi.friendsID )
			{
				CSteamID steamID( pi.friendsID, 1, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual );
				steamapicontext->SteamUserStats()->RequestUserStats( steamID );
			}
		}
		m_bPendingSteamStats = true;
		m_flPendingSteamStatsStart = gpGlobals->curtime;
	}	
#else
	Assert( Steam3Server().SteamGameServerStats() );
	if ( Steam3Server().SteamGameServerStats() )
	{
		CSteamID steamID;
		if ( GetSteamID( &steamID ) )
		{
			SteamAPICall_t hSteamAPICall = Steam3Server().SteamGameServerStats()->RequestUserStats( steamID );
			if ( hSteamAPICall != 0 )
			{
				m_CallbackGSStatsReceived.Set( hSteamAPICall, this, &CASW_Player::Steam_OnGSStatsReceived );
			}
		}
		m_bPendingSteamStats = true;
		m_flPendingSteamStatsStart = gpGlobals->curtime;
	}
#endif

#endif
}

void CASW_Player::AwardExperience()
{
#ifdef CLIENT_DLL
	if ( !GetClientModeASW() || GetClientModeASW()->HasAwardedExperience() || !ASWGameRules() || !ASWGameResource() )
		return;
#else
	if ( m_bHasAwardedXP || !ASWGameRules() || !ASWGameResource() )
		return;
#endif

	if ( IsGameConsole() )
		return;
	
	m_iExperienceBeforeDebrief = m_iExperience;

	CalculateEarnedXP();

	Msg( "%s: AwardExperience: Pre XP is %d\n", IsServerDll() ? "S" : "C", m_iExperience );

	m_iExperience += m_iEarnedXP[ ASW_XP_TOTAL ];

#ifdef CLIENT_DLL
	if ( IsLocalPlayer() )
	{
		#if !defined(NO_STEAM)
		// only upload if Steam is running
		if ( steamapicontext->SteamUserStats() )
		{
			

			steamapicontext->SteamUserStats()->SetStat( "experience", m_iExperience );
			steamapicontext->SteamUserStats()->StoreStats();
		}
		#endif	// NO_STEAM
		GetClientModeASW()->SetAwardedExperience();
	}
#else
	m_bHasAwardedXP = true;
#endif

	Msg( "%s: Awarded %d XP for player %s (total is now %d)\n", IsServerDll() ? "S" : "C", m_iEarnedXP[ ASW_XP_TOTAL ], GetPlayerName(), m_iExperience );
}

#ifdef CLIENT_DLL
ConVar asw_unlock_all_weapons( "asw_unlock_all_weapons", "0", FCVAR_NONE, "If enabled, all weapons will be available in the briefing" );

int CASW_Player::GetWeaponLevelRequirement( const char *szWeaponClass )
{
	for ( int i = 0; i < NELEMS( g_WeaponUnlocks ); i++ )
	{
		if ( !Q_stricmp( szWeaponClass, g_WeaponUnlocks[ i ].m_pszWeaponClass ) )
		{
			return g_WeaponUnlocks[ i ].m_iLevel;
		}
	}
	return -1;
}

bool CASW_Player::IsWeaponUnlocked( const char *szWeaponClass )
{
	if ( asw_unlock_all_weapons.GetBool() )
		return true;

	if ( C_ASW_Equip_Req::ForceWeaponUnlocked( szWeaponClass ) )
		return true;

	int iPlayerLevel = GetLevel();
	int iWeaponReq = GetWeaponLevelRequirement( szWeaponClass );

	if ( iWeaponReq == -1 )
	{
		// if it's not in the list of unlocked weapons, assume it's unlocked by default
		return true;
	}

	return iWeaponReq <= iPlayerLevel;
}

const char* CASW_Player::GetNextWeaponClassUnlocked()
{
	int iPlayerLevel = GetLevel();
	for ( int i = 0; i < NELEMS( g_WeaponUnlocks ); i++ )
	{
		Msg( "GetNextWeaponClassUnlocked: player level = %d weapon %s level = %d\n", iPlayerLevel, g_WeaponUnlocks[ i ].m_pszWeaponClass, g_WeaponUnlocks[ i ].m_iLevel );
		if ( g_WeaponUnlocks[ i ].m_iLevel > iPlayerLevel )
		{
			return g_WeaponUnlocks[ i ].m_pszWeaponClass;
		}
	}
	return "";
}

#if !defined(NO_STEAM)
//-----------------------------------------------------------------------------
// Purpose: called when stat download is complete
//-----------------------------------------------------------------------------
void CASW_Player::Steam_OnUserStatsReceived( UserStatsReceived_t *pUserStatsReceived )
{
	Assert( steamapicontext->SteamUserStats() );
	if ( !steamapicontext->SteamUserStats() )
		return;

	if ( pUserStatsReceived->m_eResult != k_EResultOK )
	{
		Msg( "CASW_Player: failed to download stats from Steam, EResult %d\n", pUserStatsReceived->m_eResult );
		Msg( " m_nGameID = %I64u\n", pUserStatsReceived->m_nGameID );
		Msg( " SteamID = %I64u\n", pUserStatsReceived->m_steamIDUser.ConvertToUint64() );
		m_bPendingSteamStats = false;
		return;
	}

	CSteamID steamID;
	if ( IsLocalPlayer() )
	{
		steamID = steamapicontext->SteamUser()->GetSteamID();
	}
	else
	{
		player_info_t pi;
		if ( !engine->GetPlayerInfo( entindex(), &pi ) )
			return;

		if ( !pi.friendsID )
			return;
			
		CSteamID steamIDForPlayer( pi.friendsID, 1, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual );
		steamID = steamIDForPlayer;
	}
	if ( steamID != pUserStatsReceived->m_steamIDUser )
		return;

	if ( steamapicontext->SteamUserStats()->GetUserStat( steamID, "experience", &m_iExperience ) )
	{
		m_bPendingSteamStats = false;
	}
	else
	{
		Msg( "Error retrieving experience stat for player %s.\n", GetPlayerName() );
	}
}

void CASW_Player::Steam_OnUserStatsStored( UserStatsStored_t *pUserStatsStored )
{
	if ( !IsLocalPlayer( this ) )
		return;

	if ( k_EResultOK != pUserStatsStored->m_eResult )
	{
		DevMsg( "CASW_Player: failed to upload stats to Steam, EResult %d\n", pUserStatsStored->m_eResult );
		steamapicontext->SteamUserStats()->GetStat( "experience", &m_iExperience );
	} 
}
#endif

void asw_debug_xp_f()
{
	C_ASW_Player *pPlayer = C_ASW_Player::GetLocalASWPlayer();
	if ( pPlayer )
	{
		Msg( "Local player Level = %d\n", pPlayer->GetLevel() );
		Msg( "Local player XP = %d\n", pPlayer->GetExperience() );
		Msg( "Local player earned XP = %d\n", pPlayer->GetEarnedXP( ASW_XP_TOTAL ) );
	}
}
ConCommand asw_debug_xp( "asw_debug_xp", asw_debug_xp_f, "Lists XP details for local player", FCVAR_NONE );

#else
// SERVER
#if !defined(NO_STEAM)

void CASW_Player::Steam_OnGSStatsReceived( GSStatsReceived_t *pGSStatsReceived, bool bError )
{
	Assert( Steam3Server().SteamGameServerStats() );
	if ( !Steam3Server().SteamGameServerStats() )
		return;

	if ( pGSStatsReceived->m_eResult != k_EResultOK )
	{
		Msg( "CASW_Player: Server failed to download stats from Steam, EResult %d\n", pGSStatsReceived->m_eResult );
		//Msg( " SteamID = %I64u\n", pGSStatsReceived->m_steamIDUser.ConvertToUint64() );
		m_bPendingSteamStats = false;
		return;
	}

	CSteamID steamIDForPlayer;
	if ( !GetSteamID( &steamIDForPlayer ) )
		return;
	
	if ( steamIDForPlayer != pGSStatsReceived->m_steamIDUser )
		return;

	if ( Steam3Server().SteamGameServerStats()->GetUserStat( steamIDForPlayer, "experience", &m_iExperience ) )
	{
		m_bPendingSteamStats = false;
	}
	else
	{
		Msg( "Server error retrieving experience stat for player %s.\n", GetPlayerName() );
	}
}
#endif	// NO_STEAM
#endif