#include "cbase.h"
#include "asw_marine_profile.h"
#include "filesystem.h"
#include <KeyValues.h>
#include "asw_util_shared.h"
#include "stringpool.h"
#ifdef CLIENT_DLL
	#include <vgui/ISurface.h>
	#include <vgui/ISystem.h>
	#include <vgui_controls/Panel.h>
	#include "c_asw_game_resource.h"
	#include "c_asw_marine_resource.h"
	#include "asw_persistent_marines.h"
	#include "c_asw_player.h"
	#include "c_user_message_register.h"
#else
	#include "engine/IEngineSound.h"
	#include "SoundEmitterSystem/isoundemittersystembase.h"
	#include "soundchars.h"
	#include "asw_game_resource.h"
	#include "asw_marine_resource.h"
	#include "particle_parse.h"
	#include "asw_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


swarmopedia_data_t g_SwarmopediaData[] =
{
	{ { swarmopedia_entry_t::ENEMY, CLASS_NONE,				1, -1, 0, false }, "swarm/swarmopedia/drone", "Invalid", "Error" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_EGG,			1, -1, 0, false }, "swarm/swarmopedia/egg", "#asw_swarmopedia_egg_name", "#asw_swarmopedia_egg_description", "#asw_swarmopedia_egg_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_SHIELDBUG,	1, -1, 0, false }, "swarm/swarmopedia/shieldbug", "#asw_swarmopedia_shieldbug_name", "#asw_swarmopedia_shieldbug_description", "#asw_swarmopedia_shieldbug_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_SHAMAN,		1, -1, 0, false }, "swarm/swarmopedia/shaman", "#asw_swarmopedia_shaman_name", "#asw_swarmopedia_shaman_description", "#asw_swarmopedia_shaman_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_RUNNER,		1, -1, 0, false }, "swarm/swarmopedia/runner", "#asw_swarmopedia_runner_name", "#asw_swarmopedia_runner_description", "#asw_swarmopedia_runner_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_QUEEN,		1, -1, 0, false }, "swarm/swarmopedia/drone", "#asw_swarmopedia_queen_name", "#asw_swarmopedia_queen_description", "#asw_swarmopedia_queen_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_PARASITE,		1, -1, 0, false }, "swarm/swarmopedia/parasite_defanged", "#asw_swarmopedia_parasite_defanged_name", "#asw_swarmopedia_parasite_defanged_description", "#asw_swarmopedia_parasite_defanged_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_MORTAR_BUG,	1, -1, 0, false }, "swarm/swarmopedia/mortar_bug", "#asw_swarmopedia_mortar_bug_name", "#asw_swarmopedia_mortar_bug_description", "#asw_swarmopedia_mortar_bug_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_MEATBUG,		1, -1, 0, false }, "swarm/swarmopedia/meatbug", "#asw_swarmopedia_meatbug_name", "#asw_swarmopedia_meatbug_description", "#asw_swarmopedia_meatbug_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_HYDRA,		1, -1, 0, false }, "swarm/swarmopedia/drone", "#asw_swarmopedia_hydra_name", "#asw_swarmopedia_hydra_description", "#asw_swarmopedia_hydra_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_HOUNDEYE,		1, -1, 0, false }, "swarm/swarmopedia/houndeye", "#asw_swarmopedia_houndeye_name", "#asw_swarmopedia_houndeye_description", "#asw_swarmopedia_houndeye_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_HARVESTER,	1, -1, 0, false }, "swarm/swarmopedia/harvester", "#asw_swarmopedia_harvester_name", "#asw_swarmopedia_harvester_description", "#asw_swarmopedia_harvester_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_DRONE,		1, -1, 0, false }, "swarm/swarmopedia/drone", "#asw_swarmopedia_drone_name", "#asw_swarmopedia_drone_description", "#asw_swarmopedia_drone_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_BOOMERMINI,	1, -1, 0, false }, "swarm/swarmopedia/boomer_mini", "#asw_swarmopedia_boomer_mini_name", "#asw_swarmopedia_boomer_mini_description", "#asw_swarmopedia_boomer_mini_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_BOOMER,		1, -1, 0, false }, "swarm/swarmopedia/boomer", "#asw_swarmopedia_boomer_name", "#asw_swarmopedia_boomer_description", "#asw_swarmopedia_boomer_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_RANGER,		1, -1, 0, false }, "swarm/swarmopedia/ranger", "#asw_swarmopedia_ranger_name", "#asw_swarmopedia_ranger_description", "#asw_swarmopedia_ranger_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_ANTLION,		1, -1, 0, false }, "swarm/swarmopedia/antlion", "#asw_swarmopedia_antlion_name", "#asw_swarmopedia_antlion_description", "#asw_swarmopedia_antlion_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_HEADCRAB,		1, -1, 0, false }, "swarm/swarmopedia/headcrab", "#asw_swarmopedia_headcrab_name", "#asw_swarmopedia_headcrab_description", "#asw_swarmopedia_headcrab_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_ANTLION_GUARD,		1, -1, 0, false }, "swarm/swarmopedia/antlionguard", "#asw_swarmopedia_antlion_guard_name", "#asw_swarmopedia_antlion_guard_description", "#asw_swarmopedia_antlion_guard_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ASW_COMBINE,		1, -1, 0, false }, "swarm/swarmopedia/combine", "#asw_swarmopedia_combine_name", "#asw_swarmopedia_combine_description", "#asw_swarmopedia_combine_tip" },

	{ { swarmopedia_entry_t::ENEMY, CLASS_ANTLION,		1, -1, 0, false }, "swarm/swarmopedia/drone", "#asw_swarmopedia_antlion_name", "#asw_swarmopedia_antlion_description", "#asw_swarmopedia_antlion_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_ZOMBIE,		1, -1, 0, false }, "swarm/swarmopedia/drone", "#asw_swarmopedia_zombie_name", "#asw_swarmopedia_zombie_description", "#asw_swarmopedia_zombie_tip" },
	{ { swarmopedia_entry_t::ENEMY, CLASS_COMBINE,		1, -1, 0, false }, "swarm/swarmopedia/drone", "#asw_swarmopedia_zombine_name", "#asw_swarmopedia_zombine_description", "#asw_swarmopedia_zombine_tip" },


	// unused alien classes
	//{ { swarmopedia_entry_t::ENEMY, 1, 1, -1, 0, false }, "swarm/swarmopedia/spitter", "#asw_swarmopedia_spitter_name", "#asw_swarmopedia_spitter_description" },
	//{ { swarmopedia_entry_t::ENEMY, 15, 1, -1, 0, false }, "swarm/swarmopedia/drone_uber", "#asw_swarmopedia_drone_uber_name", "#asw_swarmopedia_drone_uber_description" },
	//{ { swarmopedia_entry_t::ENEMY, 16, 1, -1, 0, false }, "swarm/swarmopedia/drone_jumper", "#asw_swarmopedia_drone_jumper_name", "#asw_swarmopedia_drone_jumper_description" },
	//{ { swarmopedia_entry_t::ENEMY, 10, 1, -1, 0, false }, "swarm/swarmopedia/meatbug_fast", "#asw_swarmopedia_meatbug_fast_name", "#asw_swarmopedia_meatbug_fast_description" },
	//{ { swarmopedia_entry_t::ENEMY, 7, 1, -1, 0, false }, "swarm/swarmopedia/parasite", "#asw_swarmopedia_parasite_name", "#asw_swarmopedia_parasite_description" },
	//{ { swarmopedia_entry_t::ENEMY, 8, 1, -1, 0, false }, "swarm/swarmopedia/mortarbug", "#asw_swarmopedia_mortarbug_name", "#asw_swarmopedia_mortarbug_description" },
};

const swarmopedia_data_t *GetSwarmopediaDataForEntry( const swarmopedia_entry_t *pEntry )
{
	swarmopedia_data_t *pFoundData = NULL;
	int nHighestLevel = 0;
	int nHighestQuality = -1;

	for ( int nData = 0; nData < sizeof( g_SwarmopediaData ) / sizeof( swarmopedia_data_t ); ++nData )
	{
		int nLevel = g_SwarmopediaData[ nData ].entry.nLevel;
		int nQuality = g_SwarmopediaData[ nData ].entry.nQuality;

		if ( g_SwarmopediaData[ nData ].entry.nClass == pEntry->nClass && 
			 nLevel <= pEntry->nLevel && nQuality <= pEntry->nQuality && 
			 nLevel >= nHighestLevel && nQuality >= nHighestQuality )
		{
			nHighestLevel = g_SwarmopediaData[ nData ].entry.nLevel;
			nHighestQuality = nQuality;
			pFoundData = &( g_SwarmopediaData[ nData ] );
		}
	}

	if ( !pFoundData )
	{
		return &( g_SwarmopediaData[ 0 ] );
	}

	return pFoundData;
}


#ifndef CLIENT_DLL
ConVar asw_precache_speech("asw_precache_speech", "0", 0, "If set, server will precache all speech files (increases load times a lot!)");
extern ConVar asw_steam_items_debug;
#endif

extern ConVar asw_persistent_marines;


BEGIN_NETWORK_TABLE_NOBASE( CASW_Marine_Profile, DT_ASW_Marine_Profile )
#ifdef CLIENT_DLL
	RecvPropArray3( RECVINFO_ARRAY( m_iSkills ), RecvPropInt( RECVINFO( m_iSkills[0] ) ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_iSelectedSkill ), RecvPropInt( RECVINFO( m_iSelectedSkill[0] ) ) ),	
	RecvPropFloat( RECVINFO( m_flXP ) ),
	RecvPropInt( RECVINFO( m_iMoney ) ),
	RecvPropInt( RECVINFO( m_iSpareSkillPoints ) ),
	RecvPropInt( RECVINFO( m_VoiceType ) ),
	RecvPropInt( RECVINFO( m_iPersistentMarineID ) ),
	RecvPropBool( RECVINFO( m_bFemale ) ),
	RecvPropInt( RECVINFO( m_SkinNum ) ),
	RecvPropInt( RECVINFO( m_iMarineClass ) ),
	RecvPropString( RECVINFO( m_ShortName ) ),
	RecvPropString( RECVINFO( m_ModelName ) ),
	RecvPropInt( RECVINFO( m_iSkillSlots ) ),
	RecvPropInt( RECVINFO( m_iLevel ) ),
#else
	SendPropArray3( SENDINFO_ARRAY3( m_iSkills ), SendPropInt( SENDINFO_ARRAY( m_iSkills ) ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_iSelectedSkill ), SendPropInt( SENDINFO_ARRAY( m_iSelectedSkill ) ) ),
	SendPropFloat( SENDINFO( m_flXP ) ),
	SendPropInt( SENDINFO( m_iMoney ) ),
	SendPropInt( SENDINFO( m_iSpareSkillPoints ) ),
	SendPropInt( SENDINFO( m_VoiceType ) ),
	SendPropInt( SENDINFO( m_iPersistentMarineID ) ),
	SendPropBool( SENDINFO( m_bFemale ) ),
	SendPropInt( SENDINFO( m_SkinNum ) ),
	SendPropInt( SENDINFO( m_iMarineClass ) ),
	SendPropString( SENDINFO( m_ShortName ) ),
	SendPropString( SENDINFO( m_ModelName ) ),
	SendPropInt( SENDINFO( m_iSkillSlots ) ),
	SendPropInt( SENDINFO( m_iLevel ) ),
#endif
END_NETWORK_TABLE()
// ------------------
//      Profiles
// ------------------

CASW_Marine_Profile::CASW_Marine_Profile()
{
	m_nClassTextureID = -1;
	m_iPersistentMarineID = -1;
	SetVoiceType( ASW_VOICE_SARGE );
	m_RankName[0] = 0;
	m_FirstName[0] = 0;
	m_LastName[0] = 0;
	m_NickName[0] = 0;
	SetShortName( "" );
	m_PrefixName[0] = 0;
	m_SuffixName[0] = 0;
	m_Bio[0] = 0;

	m_bNickname = false;
	m_bMiddleInitial = false;
	m_Age = 0;
	m_bFemale = false;
	m_SkinNum = 0;
#ifdef CLIENT_DLL
	m_iPersistentMarineVersion = ASWPersistentMarines()->GetMarineVersion();
	m_LastVoiceType = ASW_VOICE_UNDEFINED;
#endif
	SetVoiceType( ASW_VOICE_SARGE );
	m_bFreshRecruit = false;

	m_iMoney = ASW_MONEY_WAGER_MIN * 2;	// Start with enough to gamble twice

	for (int i=0;i<NUM_CHATTER_LINES;i++)
	{
		m_Chatter[i][0] = '\0';
		m_iChatterCount[i] = 0;
#ifndef CLIENT_DLL
		m_fChatterChance[i] = 1.0f;		
		for (int k=0;k<NUM_SUB_CHATTERS;k++)
		{
			m_fChatterDuration[i][k] = 0;			
		}	
#endif
	}

	SetModelName( "swarm/marine/marine.mdl" );

	for ( int i = 0; i < ASW_MAX_MARINE_SKILLS; i++ )
	{
		SetMarineSkill( i , 0 );
	}
	for ( int i = 0; i < ASW_MAX_SELECTED_SKILLS; i++ )
	{
		SetSelectedSkill( i, INVALID_SKILL_INDEX );
	}
	m_iSkillSlots = 5;
	m_iSpareSkillPoints = 0;
	m_iLevel = 1;
	m_iMarineClass = MARINE_CLASS_UNDEFINED;
#ifdef GAME_DLL
	m_bSteamRequestPending = false;
#endif
}

CASW_Marine_Profile::~CASW_Marine_Profile()
{
}

void CASW_Marine_Profile::LoadTextures()
{
	#ifdef CLIENT_DLL
		char buffer[64];

		if ( GetMarineClass() == MARINE_CLASS_NCO )
			Q_snprintf(buffer, sizeof(buffer), "vgui/swarm/ClassIcons/NCOClassIcon");
		else if ( GetMarineClass() == MARINE_CLASS_SPECIAL_WEAPONS)
			Q_snprintf(buffer, sizeof(buffer ), "vgui/swarm/ClassIcons/SpecialWeaponsClassIcon");
		else if ( GetMarineClass() == MARINE_CLASS_MEDIC )
			Q_snprintf(buffer, sizeof(buffer), "vgui/swarm/ClassIcons/MedicClassIcon");
		else if ( GetMarineClass() == MARINE_CLASS_TECH )
			Q_snprintf(buffer, sizeof(buffer), "vgui/swarm/ClassIcons/TechClassIcon");
		m_nClassTextureID = vgui::surface()->CreateNewTextureID();				
		vgui::surface()->DrawSetTextureFile( m_nClassTextureID, buffer, true, false);
		
	#endif
}

void CASW_Marine_Profile::UpdateSwarmopediaEntry( swarmopedia_entry_t::EntryType nType, int nClass, int nLevel, int nQuality )
{
	swarmopedia_entry_t *pFoundEntry = NULL;

	for ( int nEntry = 0; nEntry < m_SwarmopediaEntries.Count(); ++nEntry )
	{
		swarmopedia_entry_t *pEntry = &(m_SwarmopediaEntries[ nEntry ]);
		if ( pEntry->nType == nType && pEntry->nClass == nClass && pEntry->nLevel == nLevel && pEntry->nQuality == nQuality )	// FIXME: There will probably other diferentiating factors
		{
			pFoundEntry = pEntry;
			break;
		}
	}

	if ( !pFoundEntry )
	{
		int nNewEntry = m_SwarmopediaEntries.AddToTail();
		pFoundEntry = &(m_SwarmopediaEntries[ nNewEntry ]);
		pFoundEntry->nType = nType;
		pFoundEntry->bNew = true;
		pFoundEntry->nClass = nClass;
		pFoundEntry->nLevel = nLevel;	// FIXME: Our enemies need a way of reporting level
		pFoundEntry->nQuality = nQuality;
		pFoundEntry->nCount = 0;
	}

	pFoundEntry->nCount++;

#ifndef CLIENT_DLL
	// HACKHACK: We need to do this in a better way... send this entry data to the client!
	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "ASWSwarmopediaEntry" );
		WRITE_SHORT( m_iPersistentMarineID );
		WRITE_SHORT( nType );
		WRITE_SHORT( nClass );
		WRITE_SHORT( nLevel );
		WRITE_SHORT( nQuality );
	MessageEnd();
#endif
}

void CASW_Marine_Profile::ApplyKeyValues( KeyValues *pKeys )
{
	for (KeyValues *details = pKeys->GetFirstSubKey(); details; details = details->GetNextKey())
	{
		if ( FStrEq( details->GetName(), "Rank" ) )
			Q_snprintf(m_RankName, sizeof(m_RankName), "%s", details->GetString());
		else if ( FStrEq( details->GetName(), "FirstName" ) )
			Q_snprintf(m_FirstName, sizeof(m_FirstName), "%s", details->GetString());					
		else if ( FStrEq( details->GetName(), "LastName" ) )
			Q_snprintf(m_LastName, sizeof(m_LastName), "%s", details->GetString());					
		else if ( FStrEq( details->GetName(), "Bio" ) )
			Q_snprintf(m_Bio, sizeof(m_Bio), "%s", details->GetString());
		else if ( FStrEq( details->GetName(), "NickName" ) )
			Q_snprintf(m_NickName, sizeof(m_NickName), "%s", details->GetString());
		else if ( FStrEq( details->GetName(), "ShortName" ) )
			SetShortName( details->GetString() );
		else if ( FStrEq( details->GetName(), "PrefixName" ) )
			Q_snprintf(m_PrefixName, sizeof(m_PrefixName), "%s", details->GetString());
		else if ( FStrEq( details->GetName(), "SuffixName" ) )
			Q_snprintf(m_SuffixName, sizeof(m_SuffixName), "%s", details->GetString());	
		else if ( FStrEq( details->GetName(), "HasNickname" ) )
			m_bNickname = (details->GetInt() > 0);
		else if ( FStrEq( details->GetName(), "HasMiddleInitial" ) )
			m_bMiddleInitial = (details->GetInt() > 0);
		else if ( FStrEq( details->GetName(), "Voice" ) )
			SetVoiceType( GetASWVoiceType( details->GetString() ) );
		else if ( FStrEq( details->GetName(), "Age" ) )
			m_Age = details->GetInt();
		else if ( FStrEq( details->GetName(), "Female" ) )
			SetFemale(details->GetInt() > 0);
		else if ( FStrEq( details->GetName(), "MarineClass" ) )
			m_iMarineClass = (ASW_Marine_Class) details->GetInt();
		else if ( FStrEq( details->GetName(), "Model" ) )
			SetModelName( details->GetString() );
		else if ( FStrEq( details->GetName(), "Skin" ) )
			m_SkinNum = details->GetInt();
		else if ( FStrEq( details->GetName(), "PersistentID" ) )
			m_iPersistentMarineID = details->GetInt();
		else if ( FStrEq( details->GetName(), "FreshRecruit" ) )
			m_bFreshRecruit = ( details->GetInt() > 0 );
#ifdef CLIENT_DLL
		else if ( FStrEq( details->GetName(), "PersistentMarineVersion" ) )
			m_iPersistentMarineVersion = details->GetInt();
#endif

		// experience
		else if ( FStrEq( details->GetName(), "XP" ) )
		{
			m_flXP = details->GetFloat();
#ifdef CLIENT_DLL
			m_flPrevXP = m_flXP;
#endif
		}
		else if ( FStrEq( details->GetName(), "Money" ) )
		{
			m_iMoney = details->GetInt();
		}
		else if ( FStrEq( details->GetName(), "CompletedMissions" ) )
		{
			m_CompletedMissionIDs.Purge();
			for ( KeyValues *pSubKey = details->GetFirstSubKey(); pSubKey; pSubKey = pSubKey->GetNextKey() )
			{
				if ( FStrEq( pSubKey->GetName(), "Mission" ) )
				{
					m_CompletedMissionIDs.AddToTail( pSubKey->GetInt() );
				}
			}
		}
		else if ( FStrEq( details->GetName(), "SwarmopediaEntries" ) )
		{
			m_SwarmopediaEntries.Purge();
			for ( KeyValues *pSubKey = details->GetFirstSubKey(); pSubKey; pSubKey = pSubKey->GetNextKey() )
			{
				if ( FStrEq( pSubKey->GetName(), "Enemy" ) )
				{
					int nNewEntry = m_SwarmopediaEntries.AddToTail();
					m_SwarmopediaEntries[ nNewEntry ].nType = swarmopedia_entry_t::ENEMY;
					m_SwarmopediaEntries[ nNewEntry ].nClass = pSubKey->GetInt( "ID" );
					m_SwarmopediaEntries[ nNewEntry ].nLevel = pSubKey->GetInt( "Level" );
					m_SwarmopediaEntries[ nNewEntry ].nQuality = pSubKey->GetInt( "Quality" );
					m_SwarmopediaEntries[ nNewEntry ].nCount = pSubKey->GetInt( "Count" );
					m_SwarmopediaEntries[ nNewEntry ].bNew = false;
				}
			}
		}
	}

	m_iSpareSkillPoints = pKeys->GetInt( "SpareSkillPoints" );

	for ( int i = 0; i < ASW_MAX_MARINE_SKILLS; i++ )
	{
#ifdef GAME_DLL
		SetMarineSkill( i, pKeys->GetInt( UTIL_VarArgs( "Skill%d", i ) ) );
#else
		SetMarineSkill( i, pKeys->GetInt( VarArgs( "Skill%d", i ) ) );
#endif
	}

	m_iSkillSlots = pKeys->GetInt( "SkillSlots" );
	for ( int i = 0; i < ASW_MAX_SELECTED_SKILLS; i++ )
	{
#ifdef GAME_DLL
		SetSelectedSkill( i, pKeys->GetInt( UTIL_VarArgs( "SelectedSkill%d", i ), INVALID_SKILL_INDEX  ) );
#else
		SetSelectedSkill( i, pKeys->GetInt( VarArgs( "SelectedSkill%d", i ), INVALID_SKILL_INDEX ) );
#endif
	}
	SetLevel( pKeys->GetInt( "Level" ) );

	InitChatterNames( GetVoiceShortName( GetVoiceType() ) );
	LoadTextures();
}

KeyValues* CASW_Marine_Profile::GetKeyValuesCopy()
{
	KeyValues *pKeys = new KeyValues( "Marine" );

	// fill in all our properties
	pKeys->SetInt( "PersistentID", GetPersistentMarineID() );
	pKeys->SetString( "Rank", m_RankName );
	pKeys->SetString( "FirstName", m_FirstName );
	pKeys->SetString( "LastName", m_LastName );
	pKeys->SetString( "Bio", m_Bio );
	pKeys->SetString( "NickName", m_NickName );
	pKeys->SetString( "ShortName", GetShortName() );
	pKeys->SetString( "PrefixName", m_PrefixName );
	pKeys->SetString( "SuffixName", m_SuffixName );
	pKeys->SetBool( "HasNickname", m_bNickname );
	pKeys->SetBool( "HasMiddleInitial", m_bMiddleInitial);

	pKeys->SetString( "Voice", GetASWVoiceString( GetVoiceType() ) );
	pKeys->SetInt( "Age", m_Age );
	pKeys->SetBool( "Female", IsFemale() );
	pKeys->SetInt( "MarineClass", (int) GetMarineClass() );
	pKeys->SetBool( "FreshRecruit", m_bFreshRecruit );

	pKeys->SetString( "Model", GetModelName() );
	pKeys->SetInt( "Skin", GetSkinNum() );

	pKeys->SetFloat( "XP", GetXP() );
	pKeys->SetInt( "Money", GetMoney() );
	pKeys->SetInt( "Level", GetLevel() );

	pKeys->SetInt( "SpareSkillPoints", m_iSpareSkillPoints );

	for ( int i = 0; i < ASW_MAX_MARINE_SKILLS; i++ )
	{
#ifdef GAME_DLL
		pKeys->SetInt( UTIL_VarArgs( "Skill%d", i ), GetMarineSkill( i ) );
#else
		pKeys->SetInt( VarArgs( "Skill%d", i ), GetMarineSkill( i ) );
#endif
	}

	pKeys->SetInt( "SkillSlots", GetNumSkillSlots() );
	for ( int i = 0; i < ASW_MAX_SELECTED_SKILLS; i++ )
	{
#ifdef GAME_DLL
		pKeys->SetInt( UTIL_VarArgs( "SelectedSkill%d", i ), GetSelectedSkill( i ) );
#else
		pKeys->SetInt( VarArgs( "SelectedSkill%d", i ), GetSelectedSkill( i ) );
#endif
	}

#ifdef CLIENT_DLL
	pKeys->SetInt( "PersistentMarineVersion", m_iPersistentMarineVersion );

	if ( m_CompletedMissionIDs.Count() > 0 )
	{
		KeyValues *pSubKey = new KeyValues( "CompletedMissions" );
		for ( int i = 0; i < m_CompletedMissionIDs.Count(); i++ )
		{
			KeyValues *pMissionKey = new KeyValues( "Mission" );
			pMissionKey->SetStringValue( VarArgs( "%d", m_CompletedMissionIDs[i] ) );
			pSubKey->AddSubKey( pMissionKey );
		}
		pKeys->AddSubKey( pSubKey );
	}

	if ( m_SwarmopediaEntries.Count() > 0 )
	{
		KeyValues *pSubKey = new KeyValues( "SwarmopediaEntries" );
		for ( int i = 0; i < m_SwarmopediaEntries.Count(); i++ )
		{
			swarmopedia_entry_t *pEntry = &(m_SwarmopediaEntries[ i ]);

			if ( pEntry->nType == swarmopedia_entry_t::ENEMY )
			{
				KeyValues *pEntryKey = new KeyValues( "Enemy" );
				pEntryKey->SetInt( "ID", pEntry->nClass );
				pEntryKey->SetInt( "Level", pEntry->nLevel );
				pEntryKey->SetInt( "Quality", pEntry->nQuality );
				pEntryKey->SetInt( "Count", pEntry->nCount );
				pSubKey->AddSubKey( pEntryKey );
			}
		}
		pKeys->AddSubKey( pSubKey );
	}
#endif

	return pKeys;
}

void CASW_Marine_Profile::InitChatterNames(const char *szMarineName)
{
	Q_snprintf(m_Chatter[CHATTER_SELECTION], CHATTER_STRING_SIZE, "%s.Selection", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_SELECTION_INJURED], CHATTER_STRING_SIZE, "%s.InjuredSelection", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_USE], CHATTER_STRING_SIZE, "%s.Use", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_IDLE], CHATTER_STRING_SIZE, "%s.Idle", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_FRIENDLY_FIRE], CHATTER_STRING_SIZE, "%s.FF", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_FIRING_AT_ALIEN], CHATTER_STRING_SIZE, "%s.FiringAtAlien", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_FOLLOW_ME], CHATTER_STRING_SIZE, "%s.FollowMe", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_HOLD_POSITION], CHATTER_STRING_SIZE, "%s.HoldPosition", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_NEED_AMMO], CHATTER_STRING_SIZE, "%s.NeedAmmo", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_NO_AMMO], CHATTER_STRING_SIZE, "%s.NoAmmo", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_MEDIC], CHATTER_STRING_SIZE, "%s.Medic", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_RELOADING], CHATTER_STRING_SIZE, "%s.Reloading", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_SENTRY], CHATTER_STRING_SIZE, "%s.SentryInPlace", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_AMMO], CHATTER_STRING_SIZE, "%s.Ammo", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_MEDKIT], CHATTER_STRING_SIZE, "%s.Medkit", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_THANKS], CHATTER_STRING_SIZE, "%s.Thanks", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_QUESTION], CHATTER_STRING_SIZE, "%s.Question", szMarineName);
	if (GetVoiceType() != ASW_VOICE_SARGE)
		Q_snprintf(m_Chatter[CHATTER_SARGE], CHATTER_STRING_SIZE, "%s.CallSarge", szMarineName);
	if (GetVoiceType() != ASW_VOICE_JAEGER)
		Q_snprintf(m_Chatter[CHATTER_JAEGER], CHATTER_STRING_SIZE, "%s.CallJaeger", szMarineName);
	if (GetVoiceType() != ASW_VOICE_WILDCAT)
		Q_snprintf(m_Chatter[CHATTER_WILDCAT], CHATTER_STRING_SIZE, "%s.CallWildcat", szMarineName);
	if (GetVoiceType() != ASW_VOICE_WOLFE)
		Q_snprintf(m_Chatter[CHATTER_WOLFE], CHATTER_STRING_SIZE, "%s.CallWolfe", szMarineName);
	if (GetVoiceType() != ASW_VOICE_FAITH)
		Q_snprintf(m_Chatter[CHATTER_FAITH], CHATTER_STRING_SIZE, "%s.CallFaith", szMarineName);
	if (GetVoiceType() != ASW_VOICE_BASTILLE)
		Q_snprintf(m_Chatter[CHATTER_BASTILLE], CHATTER_STRING_SIZE, "%s.CallBastille", szMarineName);
	if (GetVoiceType() != ASW_VOICE_CRASH)
		Q_snprintf(m_Chatter[CHATTER_CRASH], CHATTER_STRING_SIZE, "%s.CallCrash", szMarineName);
	if (GetVoiceType() != ASW_VOICE_FLYNN)
		Q_snprintf(m_Chatter[CHATTER_FLYNN], CHATTER_STRING_SIZE, "%s.CallFlynn", szMarineName);
	if (GetVoiceType() != ASW_VOICE_VEGAS)
		Q_snprintf(m_Chatter[CHATTER_VEGAS], CHATTER_STRING_SIZE, "%s.CallVegas", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_SUPPLIES], CHATTER_STRING_SIZE, "%s.Supplies", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_SUPPLIES_AMMO], CHATTER_STRING_SIZE, "%s.SuppliesAmmo", szMarineName);
	if ( GetMarineClass() != MARINE_CLASS_TECH )	// techs don't have these lines
	{
		Q_snprintf(m_Chatter[CHATTER_LOCKED_TERMINAL], CHATTER_STRING_SIZE, "%s.LockedTerminal", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_LOCKED_TERMINAL_CRASH], CHATTER_STRING_SIZE, "%s.LockedTerminalCrash", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_LOCKED_TERMINAL_FLYNN], CHATTER_STRING_SIZE, "%s.LockedTerminalFlynn", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_LOCKED_TERMINAL_VEGAS], CHATTER_STRING_SIZE, "%s.LockedTerminalVegas", szMarineName);
	}
	Q_snprintf(m_Chatter[CHATTER_HOLDING_POSITION], CHATTER_STRING_SIZE, "%s.HoldingPosition", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_HOLDING_NORTH], CHATTER_STRING_SIZE, "%s.HoldingNorth", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_HOLDING_SOUTH], CHATTER_STRING_SIZE, "%s.HoldingSouth", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_HOLDING_EAST], CHATTER_STRING_SIZE, "%s.HoldingEast", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_HOLDING_WEST], CHATTER_STRING_SIZE, "%s.HoldingWest", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_GOT_POINT], CHATTER_STRING_SIZE, "%s.GotPoint", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_GOT_REAR], CHATTER_STRING_SIZE, "%s.GotRear", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_REQUEST_SEAL_DOOR], CHATTER_STRING_SIZE, "%s.RequestSealDoor", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_REQUEST_CUT_DOOR], CHATTER_STRING_SIZE, "%s.RequestCutDoor", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_REQUEST_SHOOT_DOOR], CHATTER_STRING_SIZE, "%s.RequestShootDoor", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_CUTTING_DOOR], CHATTER_STRING_SIZE, "%s.CuttingDoor", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_SEALING_DOOR], CHATTER_STRING_SIZE, "%s.SealingDoor", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_BIOMASS], CHATTER_STRING_SIZE, "%s.Biomass", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_TIME_TO_LEAVE], CHATTER_STRING_SIZE, "%s.TimeToLeave", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_WATCH_OUT], CHATTER_STRING_SIZE, "%s.WatchOut", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_SHIELDBUG], CHATTER_STRING_SIZE, "%s.Shieldbug", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_SHIELDBUG_HINT], CHATTER_STRING_SIZE, "%s.ShieldbugHint", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_PARASITE], CHATTER_STRING_SIZE, "%s.Parasite", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_INFESTED], CHATTER_STRING_SIZE, "%s.BeenInfested", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_EGGS], CHATTER_STRING_SIZE, "%s.SwarmEggs", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_GRENADE], CHATTER_STRING_SIZE, "%s.Grenade", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_ALIEN_TOO_CLOSE], CHATTER_STRING_SIZE, "%s.AlienTooClose", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_MAD_FIRING], CHATTER_STRING_SIZE, "%s.MadFiring", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_BREACHED_DOOR], CHATTER_STRING_SIZE, "%s.BreachedDoor", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_MARINE_DOWN], CHATTER_STRING_SIZE, "%s.MarineDown", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_PAIN_SMALL], CHATTER_STRING_SIZE, "%s.SmallPain", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_PAIN_LARGE], CHATTER_STRING_SIZE, "%s.LargePain", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_DIE], CHATTER_STRING_SIZE, "%s.Dead", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_ON_FIRE], CHATTER_STRING_SIZE, "%s.OnFire", szMarineName);
	if ( GetVoiceType() != ASW_VOICE_JAEGER && GetVoiceType() != ASW_VOICE_FAITH && GetVoiceType() != ASW_VOICE_WOLFE )	// everyone but jaeger/faith/wolfe
		Q_snprintf(m_Chatter[CHATTER_COMPLIMENTS], CHATTER_STRING_SIZE, "%s.Compliments", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_STIM_NOW], CHATTER_STRING_SIZE, "%s.ActivateStims", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_SARGE || GetVoiceType() == ASW_VOICE_WILDCAT || GetVoiceType() == ASW_VOICE_VEGAS )	// sarge, wildcat and vegas only
		Q_snprintf(m_Chatter[CHATTER_IMPATIENCE], CHATTER_STRING_SIZE, "%s.Impatience", szMarineName);

	// don't print the following lines for marines that don't have them
	if ( GetVoiceType() == ASW_VOICE_SARGE )
		Q_snprintf(m_Chatter[CHATTER_COMPLIMENTS_JAEGER], CHATTER_STRING_SIZE, "%s.ComplimentsJaeger", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_JAEGER )
		Q_snprintf(m_Chatter[CHATTER_COMPLIMENTS_SARGE], CHATTER_STRING_SIZE, "%s.ComplimentsSarge", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_WOLFE )
		Q_snprintf(m_Chatter[CHATTER_COMPLIMENTS_WILDCAT], CHATTER_STRING_SIZE, "%s.ComplimentsWildcat", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_WILDCAT )
		Q_snprintf(m_Chatter[CHATTER_COMPLIMENTS_WOLFE], CHATTER_STRING_SIZE, "%s.ComplimentsWolfe", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_WILDCAT)
		Q_snprintf(m_Chatter[CHATTER_COMPLIMENTS_CRASH], CHATTER_STRING_SIZE, "%s.ComplimentsCrash", szMarineName);

	// medics only
	if ( GetVoiceType() == ASW_VOICE_FAITH || GetVoiceType() == ASW_VOICE_BASTILLE )
	{
		Q_snprintf(m_Chatter[CHATTER_HEALING], CHATTER_STRING_SIZE, "%s.Healing", szMarineName);
		if ( GetVoiceType() == ASW_VOICE_BASTILLE )	// bastille only
			Q_snprintf(m_Chatter[CHATTER_MEDS_LOW], CHATTER_STRING_SIZE, "%s.LowOnMeds", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_MEDS_NONE], CHATTER_STRING_SIZE, "%s.NoMeds", szMarineName);
	}

	// techs only
	if ( GetMarineClass() == MARINE_CLASS_TECH )
	{
		Q_snprintf(m_Chatter[CHATTER_HACK_STARTED], CHATTER_STRING_SIZE, "%s.StartedHack", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_HACK_LONG_STARTED], CHATTER_STRING_SIZE, "%s.StartedLongHack", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_HACK_HALFWAY], CHATTER_STRING_SIZE, "%s.HalfwayHack", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_HACK_FINISHED], CHATTER_STRING_SIZE, "%s.FinishedHack", szMarineName);	
		Q_snprintf(m_Chatter[CHATTER_HACK_BUTTON_FINISHED], CHATTER_STRING_SIZE, "%s.FinishedHackButton", szMarineName);			

		if ( GetVoiceType() != ASW_VOICE_VEGAS )
			Q_snprintf(m_Chatter[CHATTER_SCANNER], CHATTER_STRING_SIZE, "%s.Scanner", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_SCANNER_MULTIPLE], CHATTER_STRING_SIZE, "%s.ScannerMultiple", szMarineName);
	}

	if ( GetVoiceType() == ASW_VOICE_SARGE || GetVoiceType() == ASW_VOICE_JAEGER )
		Q_snprintf(m_Chatter[CHATTER_MINE_DEPLOYED], CHATTER_STRING_SIZE, "%s.MineDeployed", szMarineName);

	if ( GetVoiceType() == ASW_VOICE_CRASH || GetVoiceType() == ASW_VOICE_VEGAS )
		Q_snprintf(m_Chatter[CHATTER_SYNUP_SPOTTED], CHATTER_STRING_SIZE, "%s.SynUpSpotted", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_FAITH || GetVoiceType() == ASW_VOICE_BASTILLE )
		Q_snprintf(m_Chatter[CHATTER_SYNUP_REPLY], CHATTER_STRING_SIZE, "%s.SynUpReply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_CRASH )
		Q_snprintf(m_Chatter[CHATTER_CRASH_COMPLAIN], CHATTER_STRING_SIZE, "%s.CrashComplain", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_CRASH || GetVoiceType() == ASW_VOICE_BASTILLE )
		Q_snprintf(m_Chatter[CHATTER_CRASH_COMPLAIN_REPLY], CHATTER_STRING_SIZE, "%s.CrashComplainReply", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_MEDIC_COMPLAIN], CHATTER_STRING_SIZE, "%s.MedicComplain", szMarineName);
	Q_snprintf(m_Chatter[CHATTER_MEDIC_COMPLAIN_REPLY], CHATTER_STRING_SIZE, "%s.MedicComplainReply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_BASTILLE )
		Q_snprintf(m_Chatter[CHATTER_HEALING_CRASH], CHATTER_STRING_SIZE, "%s.HealingCrash", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_CRASH || GetVoiceType() == ASW_VOICE_BASTILLE )
		Q_snprintf(m_Chatter[CHATTER_HEALING_CRASH_REPLY], CHATTER_STRING_SIZE, "%s.HealingCrashReply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_VEGAS )
	{
		Q_snprintf(m_Chatter[CHATTER_TEQUILA_START], CHATTER_STRING_SIZE, "%s.TequilaStart", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_TEQUILA_REPLY_SARGE], CHATTER_STRING_SIZE, "%s.TequilaReplySarge", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_TEQUILA_REPLY_JAEGER], CHATTER_STRING_SIZE, "%s.TequilaReplyJaeger", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_TEQUILA_REPLY_WILDCAT], CHATTER_STRING_SIZE, "%s.TequilaReplyWildcat", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_TEQUILA_REPLY_WOLFE], CHATTER_STRING_SIZE, "%s.TequilaReplyWolfe", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_TEQUILA_REPLY_FAITH], CHATTER_STRING_SIZE, "%s.TequilaReplyFaith", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_TEQUILA_REPLY_BASTILLE], CHATTER_STRING_SIZE, "%s.TequilaBastille", szMarineName);
	}	
	if ( GetVoiceType() != ASW_VOICE_FLYNN )	// all but flynn
		Q_snprintf(m_Chatter[CHATTER_TEQUILA_REPLY], CHATTER_STRING_SIZE, "%s.TequilaReply", szMarineName);
	
	if ( GetVoiceType() == ASW_VOICE_CRASH )	 // crash only
		Q_snprintf(m_Chatter[CHATTER_CRASH_IDLE], CHATTER_STRING_SIZE, "%s.CrashIdle", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_SARGE || GetVoiceType() == ASW_VOICE_JAEGER || GetVoiceType() == ASW_VOICE_BASTILLE )	 // sarge/jaeger/bastille
		Q_snprintf(m_Chatter[CHATTER_CRASH_IDLE_REPLY], CHATTER_STRING_SIZE, "%s.CrashIdleReply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_FAITH || GetVoiceType() == ASW_VOICE_BASTILLE )	// medics only
	{
		Q_snprintf(m_Chatter[CHATTER_SERIOUS_INJURY], CHATTER_STRING_SIZE, "%s.SeriousInjury", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_SERIOUS_INJURY_FOLLOW_UP], CHATTER_STRING_SIZE, "%s.SeriousInjuryFollowUp", szMarineName);
	}	
	Q_snprintf(m_Chatter[CHATTER_SERIOUS_INJURY_REPLY], CHATTER_STRING_SIZE, "%s.SeriousInjuryReply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_JAEGER )	// jaeger only
		Q_snprintf(m_Chatter[CHATTER_STILL_BREATHING], CHATTER_STRING_SIZE, "%s.StillBreathing", szMarineName);
	if ( GetVoiceType() != ASW_VOICE_SARGE && GetVoiceType() != ASW_VOICE_WOLFE && GetVoiceType() != ASW_VOICE_FLYNN )	// everyone but sarge/flynn/wolfe
		Q_snprintf(m_Chatter[CHATTER_STILL_BREATHING_REPLY], CHATTER_STRING_SIZE, "%s.StillBreathingReply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_SARGE )	 // sarge only
		Q_snprintf(m_Chatter[CHATTER_SARGE_IDLE], CHATTER_STRING_SIZE, "%s.SargeIdle", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_SARGE || GetVoiceType() == ASW_VOICE_CRASH )	 // sarge/crash only
		Q_snprintf(m_Chatter[CHATTER_SARGE_IDLE_REPLY], CHATTER_STRING_SIZE, "%s.SargeIdleReply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_CRASH )	 // crash only
		Q_snprintf(m_Chatter[CHATTER_BIG_ALIEN_DEAD], CHATTER_STRING_SIZE, "%s.BigAlienDead", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_CRASH || GetVoiceType() == ASW_VOICE_SARGE )	 // crash/sarge only
		Q_snprintf(m_Chatter[CHATTER_BIG_ALIEN_REPLY], CHATTER_STRING_SIZE, "%s.BigAlienDeadReply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_WILDCAT || GetVoiceType() == ASW_VOICE_WOLFE )	// wildcat/wolfe only
		Q_snprintf(m_Chatter[CHATTER_AUTOGUN], CHATTER_STRING_SIZE, "%s.Autogun", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_SARGE || GetVoiceType() == ASW_VOICE_JAEGER || GetVoiceType() == ASW_VOICE_WILDCAT || GetVoiceType() == ASW_VOICE_WOLFE )	// sarge/jaeger/wildcat/wolfe only
		Q_snprintf(m_Chatter[CHATTER_AUTOGUN_REPLY], CHATTER_STRING_SIZE, "%s.AutogunReply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_WOLFE )	// wolfe only
		Q_snprintf(m_Chatter[CHATTER_WOLFE_BEST], CHATTER_STRING_SIZE, "%s.WolfeBest", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_WILDCAT || GetVoiceType() == ASW_VOICE_WOLFE )	// wildcat/wolfe only
		Q_snprintf(m_Chatter[CHATTER_WOLFE_BEST_REPLY], CHATTER_STRING_SIZE, "%s.WolfeBestReply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_VEGAS ) // vegas only
	{
		Q_snprintf(m_Chatter[CHATTER_FIRST_BLOOD_START], CHATTER_STRING_SIZE, "%s.FirstBloodStart", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_FIRST_BLOOD_WIN], CHATTER_STRING_SIZE, "%s.FirstBloodWin", szMarineName);
	}
	if ( GetVoiceType() == ASW_VOICE_SARGE )	// sarge only
		Q_snprintf(m_Chatter[CHATTER_SARGE_JAEGER_CONV_1], CHATTER_STRING_SIZE, "%s.SargeJaegerConv1", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_SARGE || GetVoiceType() == ASW_VOICE_JAEGER )	// sarge/jaeger only
		Q_snprintf(m_Chatter[CHATTER_SARGE_JAEGER_CONV_1_REPLY], CHATTER_STRING_SIZE, "%s.SargeJaegerConv1Reply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_JAEGER )	// jaeger only
		Q_snprintf(m_Chatter[CHATTER_SARGE_JAEGER_CONV_2], CHATTER_STRING_SIZE, "%s.SargeJaegerConv2", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_SARGE || GetVoiceType() == ASW_VOICE_JAEGER)	// sarge/jaeger only
		Q_snprintf(m_Chatter[CHATTER_SARGE_JAEGER_CONV_2_REPLY], CHATTER_STRING_SIZE, "%s.SargeJaegerConv2Reply", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_WILDCAT ) // wildcat only
		Q_snprintf(m_Chatter[CHATTER_WILDCAT_KILL], CHATTER_STRING_SIZE, "%s.WildcatKillStart", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_WOLFE) // wolfe only
		Q_snprintf(m_Chatter[CHATTER_WOLFE_KILL], CHATTER_STRING_SIZE, "%s.WolfeKillStart", szMarineName);
	if ( GetVoiceType() == ASW_VOICE_WILDCAT || GetVoiceType() == ASW_VOICE_WOLFE )	// wildcat/wofle only
	{
		Q_snprintf(m_Chatter[CHATTER_WILDCAT_KILL_REPLY_AHEAD], CHATTER_STRING_SIZE, "%s.WildcatKillReplyAhead", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_WILDCAT_KILL_REPLY_BEHIND], CHATTER_STRING_SIZE, "%s.WildcatKillReplyBehind", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_WOLFE_KILL_REPLY_AHEAD], CHATTER_STRING_SIZE, "%s.WolfeKillReplyAhead", szMarineName);
		Q_snprintf(m_Chatter[CHATTER_WOLFE_KILL_REPLY_BEHIND], CHATTER_STRING_SIZE, "%s.WolfeKillReplyBehind", szMarineName);
	}
	Q_snprintf(m_Chatter[CHATTER_MISC], CHATTER_STRING_SIZE, "%s.Misc", szMarineName);

	// read speech counts in
	char szKeyName[64];
	char szFileName[128];
	Q_snprintf(szKeyName, sizeof(szKeyName), "%sChatterCount", szMarineName);
	Q_snprintf(szFileName, sizeof(szFileName), "scripts/asw_speech_count_%s.txt", szMarineName);
	KeyValues *pCountKeyValues = new KeyValues( szKeyName );
	if (pCountKeyValues && pCountKeyValues->LoadFromFile(filesystem, szFileName))
	{
		// now go down all the chatters, grabbing the count
		for (int i=0;i<NUM_CHATTER_LINES;i++)
		{
			int iCount = pCountKeyValues->GetInt(m_Chatter[i]);;
			iCount = MIN(iCount, NUM_SUB_CHATTERS);
			m_iChatterCount[i] = iCount;
		}
	}	
	if (pCountKeyValues)
		pCountKeyValues->deleteThis();
		
#ifndef CLIENT_DLL
	// setup chatter chances
	m_fChatterChance[CHATTER_HOLDING_POSITION] = 0.2f;
	m_fChatterChance[CHATTER_HOLDING_NORTH] = 0.2f;
	m_fChatterChance[CHATTER_HOLDING_SOUTH] = 0.2f;
	m_fChatterChance[CHATTER_HOLDING_EAST] = 0.2f;
	m_fChatterChance[CHATTER_HOLDING_WEST] = 0.2f;
	//m_fChatterChance[CHATTER_SYNUP_SPOTTED] = 1.0f;
	m_fChatterChance[CHATTER_HEALING] = 0.5f;

	// read speech durations in
	Q_snprintf(szKeyName, sizeof(szKeyName), "%sChatterDuration", szMarineName);
	Q_snprintf(szFileName, sizeof(szFileName), "scripts/asw_speech_duration_%s.txt", szMarineName);
	KeyValues *pDurationKeyValues = new KeyValues( szKeyName );
	if (pDurationKeyValues->LoadFromFile(filesystem, szFileName))
	{
		// now go down all the chatters, grabbing the count
		for (int i=0;i<NUM_CHATTER_LINES;i++)
		{
			for (int k=0;k<m_iChatterCount[i];k++)
			{
				char chatterbuffer[128];
				Q_snprintf(chatterbuffer, sizeof(chatterbuffer), "%s%d", m_Chatter[i], k);
				m_fChatterDuration[i][k] = pDurationKeyValues->GetFloat(chatterbuffer);
			}
		}
	}
	if (pDurationKeyValues)
		pDurationKeyValues->deleteThis();

#endif

	// clear the lines that some marines don't have
	if ( GetVoiceType() == ASW_VOICE_SARGE )
	{
		m_Chatter[CHATTER_SARGE][0] = '\0';
		m_Chatter[CHATTER_COMPLIMENTS_SARGE][0] = '\0';
		m_Chatter[CHATTER_COMPLIMENTS_WILDCAT][0] = '\0';
		m_Chatter[CHATTER_COMPLIMENTS_WOLFE][0] = '\0';
		m_Chatter[CHATTER_COMPLIMENTS_CRASH][0] = '\0';
	}	
}

#ifndef CLIENT_DLL
bool CASW_Marine_Profile::UploadingPersistentMarine( CASW_Player *pPlayer, const CCommand &args )
{
	const char *pszKey = args[1];
	const char *pszValue = args[2];

	//Msg( "CASW_Marine_Profile::UploadingPersistentMarine %s = %s\n", pszKey, pszValue );

	if ( FStrEq( pszKey, "PersistentID") )
	{
		m_iPersistentMarineID = atoi( pszValue );

		// Need to clean this out when uploading new data
		m_SwarmopediaEntries.RemoveAll();

		// SKILL_TODO:
		//GetSteamID( &ASWGameResource()->m_DynamicProfileCommanderSteamID[iDynamicProfileNum] );
	}
	else if ( FStrEq( pszKey, "ShortName") )
	{
		SetShortName( pszValue );
	}
	else if ( FStrEq( pszKey, "Female") )
	{
		SetFemale( !!atoi( pszValue ) );
	}
	else if ( FStrEq( pszKey, "ModelName") )
	{
		SetModelName( pszValue );
	}
	else if ( FStrEq( pszKey, "Skin") )
	{
		m_SkinNum = atoi( pszValue );
	}
	else if ( FStrEq( pszKey, "MarineClass") )
	{
		m_iMarineClass = (ASW_Marine_Class) atoi( pszValue );
	}
	else if ( FStrEq( pszKey, "VoiceType") )
	{
		SetVoiceType( (ASW_Voice_Type) atoi( pszValue ) );
		InitChatterNames( GetVoiceShortName( GetVoiceType() ) );
		// SKILL_TODO: set 'in use' flag on this profile now?
	}
	else if ( FStrEq( pszKey, "XP") )
	{
		SetXP( atof( pszValue ) );
	}
	else if ( FStrEq( pszKey, "Money") )
	{
		m_iMoney = atoi( pszValue );
	}	
	else if ( FStrEq( pszKey, "Level") )
	{
		SetLevel( atoi( pszValue ) );
	}
	else if ( FStrEq( pszKey, "Skill") || FStrEq( pszKey, "SkillUp") )
	{
		int iSkill = atoi( pszValue );
		int iSkillPoints = atoi( args[3] );
		if ( iSkill >= 0 && iSkill < ASW_MAX_MARINE_SKILLS )
		{
			SetMarineSkill( iSkill, iSkillPoints );
		}
	}
	else if ( FStrEq( pszKey, "SelectedSkill") )
	{
		int iSkillSlot = atoi( pszValue );
		int iSkillID = atoi( args[3] );
		SetSelectedSkill( iSkillSlot, iSkillID );
	}
	else if ( FStrEq( pszKey, "SkillSlots" ) )
	{
		SetNumSkillSlots( atoi( pszValue ) );
	}
	else if ( FStrEq( pszKey, "SpareSkillPoints" ) )
	{
		m_iSpareSkillPoints = atoi( pszValue );
	}
	else if ( FStrEq( pszKey, "SpareSkillPointsUp" ) )
	{
		m_iSpareSkillPoints = atoi( pszValue );
		if ( pPlayer && pPlayer->GetMarine() )
		{
			pPlayer->GetMarine()->OnSkillPointAwarded();
		}
	}
	else if ( FStrEq( pszKey, "FreshRecruit" ) )
	{
		m_bFreshRecruit = !!atoi( pszValue );
	}
	else if ( FStrEq( pszKey, "SwarmopediaEntry" ) )
	{
		int nNewEntry = m_SwarmopediaEntries.AddToHead();

		swarmopedia_entry_t *pEntry = &( m_SwarmopediaEntries[ nNewEntry ] );
		sscanf( pszValue, "%i %i %i %i", &(pEntry->nType), &(pEntry->nClass), &(pEntry->nLevel), &(pEntry->nCount) );
	}

	return true;
}

void CASW_Marine_Profile::PrecacheSpeech(CBaseEntity *pEnt)
{
	if (asw_precache_speech.GetBool())
	{
		for (int i=0;i<NUM_CHATTER_LINES;i++)
		{
			for (int k=0;k<m_iChatterCount[i];k++)
			{
				if (m_Chatter[i][0] != '\0')
				{
					char buffer[128];
					Q_snprintf(buffer, sizeof(buffer), "%s%d", m_Chatter[i], k);
					Msg("Precaching speech %s\n", buffer);
					pEnt->PrecacheScriptSound(buffer);
				}
			}		
		}	
	}

	// precache the model here too
	//pEnt->PrecacheModel(m_ModelName);
}

// saves out a file containing speech durations
void CASW_Marine_Profile::SaveSpeechDurations(CBaseEntity *pEnt)
{
	// precache all speech
	for (int i=0;i<NUM_CHATTER_LINES;i++)
	{
		for (int k=0;k<m_iChatterCount[i];k++)
		{
			if (m_Chatter[i][0] != '\0')
			{
				char chatterbuffer[128];
				Q_snprintf(chatterbuffer, sizeof(chatterbuffer), "%s%d", m_Chatter[i], k);			
				pEnt->PrecacheScriptSound(chatterbuffer);
			}
		}
	}
	// create keyvalues
	char szKeyName[64];
	char szFileName[128];
	Q_snprintf(szKeyName, sizeof(szKeyName), "%sChatterDuration", GetVoiceShortName( GetVoiceType() ) );
	Q_snprintf(szFileName, sizeof(szFileName), "scripts/asw_speech_duration_%s.txt", GetVoiceShortName( GetVoiceType() ) );
	KeyValues *pDurationKeyValues = new KeyValues( szKeyName );
	if (pDurationKeyValues)
	{
		// now go down all the chatters, grabbing the duration
		for (int i=0;i<NUM_CHATTER_LINES;i++)
		{
			for (int k=0;k<m_iChatterCount[i];k++)
			{
				char chatterbuffer[128];
				Q_snprintf(chatterbuffer, sizeof(chatterbuffer), "%s%d", m_Chatter[i], k);
				float duration = 1.0f;
				CSoundParameters params;	
				if ( pEnt->GetParametersForSound( chatterbuffer, params, NULL ) )
				{
					if (!params.soundname[0])
						return;
					
					char* skipped = PSkipSoundChars( params.soundname );
					duration = enginesound->GetSoundDuration( skipped );
					Msg("Duration for sound %s is %f\n", skipped, duration);
				}
				pDurationKeyValues->SetFloat(chatterbuffer, duration);				
			}
		}
	}
	pDurationKeyValues->SaveToFile(filesystem, szFileName);
	if (pDurationKeyValues)
		pDurationKeyValues->deleteThis();
}
#endif

int CASW_Marine_Profile::GetTotalSkillPoints()
{
	int iTotal = 0;
	for ( int i = 0; i < ASW_MAX_MARINE_SKILLS; i++ )
	{
		iTotal += GetMarineSkill( i );
	}
	iTotal += GetSpareSkillPoints();
	return iTotal;
}

int CASW_Marine_Profile::GetMarineSkill( int iSkill )
{
	if ( iSkill < 0 || iSkill >= ASW_MAX_MARINE_SKILLS )
		return 0;

	return m_iSkills[ iSkill ];
}

void CASW_Marine_Profile::SetMarineSkill( int iSkill, int iPoints )
{
	if ( iSkill < 0 || iSkill >= ASW_MAX_MARINE_SKILLS )
		return;

	m_iSkills.Set( iSkill, iPoints );
}

int CASW_Marine_Profile::GetSelectedSkill( int iSkillSlot )
{
	if ( iSkillSlot < 0 || iSkillSlot >= ASW_MAX_SELECTED_SKILLS )
		return 0;

	return m_iSelectedSkill[ iSkillSlot ];
}

void CASW_Marine_Profile::SetSelectedSkill( int iSkillSlot, int iSkillID )
{
	if ( iSkillSlot < 0 || iSkillSlot >= ASW_MAX_SELECTED_SKILLS )
		return;

	m_iSelectedSkill.Set( iSkillSlot, iSkillID );
}

void CASW_Marine_Profile::SetMarineClass( ASW_Marine_Class marineClass )
{
	m_iMarineClass = (int) marineClass;
}

ASW_Marine_Class CASW_Marine_Profile::GetMarineClass()
{
	return (ASW_Marine_Class) m_iMarineClass.Get();
}

const char *g_szMeleeHeads[] =
{
	"models/player/melee/melee.mdl"
};

const char *g_szSpecialWeaponsHeads[] =
{
	"models/player/special_weapons/special_weapons.mdl"
};

const char *g_szTechHeads[] =
{
	"models/player/tech/tech.mdl"
};

const char *g_szBioWeaponsHeads[] =
{
	"models/player/bio_weapons/bio_weapons.mdl"
};



const char* CASW_Marine_Profile::GetHeadModel()
{

	if ( m_iMarineClass == 0 )
	{
		return g_szMeleeHeads[ GetShortName()[0] % NELEMS( g_szMeleeHeads ) ];
	}
	if ( m_iMarineClass == 1 )
	{
		return g_szSpecialWeaponsHeads[ GetShortName()[0] % NELEMS( g_szSpecialWeaponsHeads ) ];
	}
	if ( m_iMarineClass == 2 )
	{
		return g_szBioWeaponsHeads[ GetShortName()[0] % NELEMS( g_szBioWeaponsHeads ) ];
	}
	else 
	{
	  	return g_szTechHeads[ GetShortName()[0] % NELEMS( g_szTechHeads ) ];	
	}
}

void CASW_Marine_Profile::PrecacheHeads( CBaseEntity *pEnt )
{
	for ( int i = 0; i < NELEMS( g_szMeleeHeads ); i++ )
	{
		pEnt->PrecacheModel( g_szMeleeHeads[i] );
	}
	for ( int i = 0; i < NELEMS( g_szSpecialWeaponsHeads ); i++ )
	{
		pEnt->PrecacheModel( g_szSpecialWeaponsHeads[i] );
	}
	for ( int i = 0; i < NELEMS( g_szTechHeads ); i++ )
	{
		pEnt->PrecacheModel( g_szTechHeads[i] );
	}
	for ( int i = 0; i < NELEMS( g_szBioWeaponsHeads ); i++ )
	{
		pEnt->PrecacheModel( g_szBioWeaponsHeads[i] );
	}
}

#ifdef GAME_DLL

//-----------------------------------------------------------------------------
// Purpose: Request this marine's inventory from the steam backend
//-----------------------------------------------------------------------------
void CASW_Marine_Profile::UpdateInventory( CSteamID &commanderSteamID )
{
#if !defined(NO_STEAM)
	if ( m_bSteamRequestPending )
		return;

	if ( GetPersistentMarineID() == -1 || !Inventory() )
		return;

	Inventory()->SetPersistentMarineID( GetPersistentMarineID() );

	if ( steamgameserverapicontext->SteamGameServer() )
	{
		m_bSteamRequestPending = true;
		ASWInventoryManager()->SteamRequestInventory( &m_Inventory, commanderSteamID, this );
	}
#endif
}



void CASW_Marine_Profile::InventoryUpdated( CPlayerInventory *pInventory, EItemRequestResult eResult )
{
	//if ( asw_steam_items_debug.GetBool() )
	//{
		//Msg( "marine %s inventory updated.  PersistentID = %d Bag = %d\n", m_ShortName, GetPersistentMarineID(), Inventory()->GetBag() );
	//}
	m_bSteamRequestPending = false;
}

#endif

ASW_Voice_Type CASW_Marine_Profile::GetVoiceType()
{
	return (ASW_Voice_Type) m_VoiceType.Get();
}

void CASW_Marine_Profile::SetVoiceType( ASW_Voice_Type vt )
{
	m_VoiceType = (int) vt;
}

void CASW_Marine_Profile::SetShortName( const char *szName )
{
	Q_strncpy( m_ShortName.GetForModify(), szName, 32 );
}

void CASW_Marine_Profile::SetModelName( const char *szName )
{
	Q_strncpy( m_ModelName.GetForModify(), szName, 64 );
}

int CASW_Marine_Profile::GetSkillPointsSpentInTree( int iTree )
{
	if ( iTree < 0 || iTree >= ASW_SKILL_TREES_PER_CLASS )
		return 0;

	int iTotal = 0;
	for ( int i = 0; i < ASW_MAX_SKILLS_PER_TREE; i++ )
	{
		iTotal += GetMarineSkill( i + iTree * ASW_MAX_SKILLS_PER_TREE );
	}
	return iTotal;	
}

void CASW_Marine_Profile::SetPersistentMarineID( int iPersistentID )
{
	m_iPersistentMarineID = iPersistentID;
}

extern ConVar asw_marine_health_base;
extern ConVar asw_marine_health_growth;
int CASW_Marine_Profile::GetMaxHealth()
{
	return asw_marine_health_base.GetFloat() + asw_marine_health_base.GetFloat() * asw_marine_health_growth.GetFloat() * ( GetLevel() - 1 );
}

#ifdef CLIENT_DLL
void CASW_Marine_Profile::OnDataChanged( DataUpdateType_t updateType )
{
	if ( updateType == DATA_UPDATE_CREATED )
	{
		if ( ASWGameResource() && GetPersistentMarineID() != -1 )
		{
			CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResourceFromProfile( this );
			if ( pMR && pMR->GetCommander() == C_ASW_Player::GetLocalPlayer() )
			{
				ASWInventoryManager()->GetMarineInventory( GetPersistentMarineID() );		// download the inventory for this marine
			}			
		}
	}
	if ( GetVoiceType() != m_LastVoiceType )
	{
		InitChatterNames( GetVoiceShortName( GetVoiceType() ) );
		m_LastVoiceType = GetVoiceType();
	}
}
#endif

float CASW_Marine_Profile::GetPrevXPLevel()
{
	return CASW_Marine_Profile::GetRequiredXPForLevel( GetLevel() - 1 );
}

float CASW_Marine_Profile::GetNextXPLevel()
{
	return CASW_Marine_Profile::GetRequiredXPForLevel( GetLevel() );
}

// XP curve

float CASW_Marine_Profile::s_flXPForLevel[ ASW_MAX_MARINE_LEVEL ];
float CASW_Marine_Profile::s_flAlienXPScale[ ASW_MAX_CREATURE_LEVEL ];
bool CASW_Marine_Profile::s_bLoadedXPLevels = false;

float CASW_Marine_Profile::GetRequiredXPForLevel( int iLevel )
{
	if ( !s_bLoadedXPLevels )
	{
		LoadXPLevels();
	}
	if ( iLevel <= 0 )
		return 0;

	return s_flXPForLevel[ clamp( iLevel - 1, 0, ASW_MAX_MARINE_LEVEL - 1 ) ];
}

float CASW_Marine_Profile::GetXPScaleForAlien( int iCreatureLevel )
{
	if ( !s_bLoadedXPLevels )
	{
		LoadXPLevels();
	}
	return s_flAlienXPScale[ clamp( iCreatureLevel - 1, 0, ASW_MAX_CREATURE_LEVEL - 1 ) ];
}

void CASW_Marine_Profile::LoadXPLevels()
{
	KeyValues *pKeys = new KeyValues( "XP" );
	if ( pKeys && pKeys->LoadFromFile( g_pFullFileSystem, "resource/swarm/xp.txt" ) )
	{
		char buffer[ 128 ];
		for ( int i = 0; i < ASW_MAX_MARINE_LEVEL; i++ )
		{
			Q_snprintf( buffer, sizeof( buffer ), "MarineXP%d", i + 1 );
			s_flXPForLevel[i] = pKeys->GetFloat( buffer );
		}
		for ( int i = 0; i < ASW_MAX_CREATURE_LEVEL; i++ )
		{
			Q_snprintf( buffer, sizeof( buffer ), "AlienXPScale%d", i + 1 );
			s_flAlienXPScale[i] = pKeys->GetFloat( buffer );
		}
	}

	s_bLoadedXPLevels = true;
}

#ifdef CLIENT_DLL

void __MsgFunc_ASWSwarmopediaEntry( bf_read &msg )
{
	// persistent marine ID
	int nMarineID = msg.ReadShort();

	CASW_Marine_Profile *pProfile = ASWPersistentMarines()->GetPersistentMarineByID( nMarineID );

	if ( !pProfile )
		return;

	swarmopedia_entry_t::EntryType nType = (swarmopedia_entry_t::EntryType)msg.ReadShort();
	int nClass = msg.ReadShort();
	int nLevel = msg.ReadShort();
	int nQuality = msg.ReadShort();

	pProfile->UpdateSwarmopediaEntry( nType, nClass, nLevel, nQuality );
}
USER_MESSAGE_REGISTER( ASWSwarmopediaEntry );

#endif
