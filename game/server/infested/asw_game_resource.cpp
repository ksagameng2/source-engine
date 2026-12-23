#include "cbase.h"
#include "asw_game_resource.h"
#include "asw_objective.h"
#include "asw_marine_resource.h"
#include "asw_scanner_info.h"
#include "asw_player.h"
#include "asw_marine_profile.h"
#include "asw_gamerules.h"
#include "asw_announcer.h"
#include "asw_weapon.h"
#include "asw_ammo_quest_item_shared.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static char s_szLastLeaderNetworkID[ASW_LEADERID_LEN] = {0};

LINK_ENTITY_TO_CLASS( asw_game_resource, CASW_Game_Resource );

extern void SendProxy_String_tToString( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );

IMPLEMENT_SERVERCLASS_ST(CASW_Game_Resource, DT_ASW_Game_Resource)
	SendPropArray3( SENDINFO_ARRAY3(m_MarineResources), SendPropEHandle( SENDINFO_ARRAY(m_MarineResources) ) ),
	SendPropArray3( SENDINFO_ARRAY3(m_Objectives), SendPropEHandle( SENDINFO_ARRAY(m_Objectives) ) ),
	SendPropArray3	( SENDINFO_ARRAY3(m_bPlayerReady), SendPropBool( SENDINFO_ARRAY(m_bPlayerReady) ) ),
	
	SendPropEHandle (SENDINFO(m_Leader) ),
	SendPropInt(SENDINFO(m_iLeaderIndex), 8),
	SendPropEHandle (SENDINFO(m_hScannerInfo) ),
	SendPropBool (SENDINFO(m_bOneMarineEach)),
	SendPropBool (SENDINFO(m_bOneOfEachClass)),
	SendPropInt( SENDINFO( m_iMaxMarines ) ),
	SendPropInt( SENDINFO( m_nQuestItems ) ),
	SendPropInt( SENDINFO( m_iInfestationCuresLeft ) ),

	// player specific medals
	SendPropArray( SendPropString( SENDINFO_ARRAY( m_iszPlayerMedals ), 0, SendProxy_String_tToString ), m_iszPlayerMedals ),

	SendPropArray3( SENDINFO_ARRAY3( m_iKickVotes ), SendPropInt( SENDINFO_ARRAY( m_iKickVotes ), -1, SPROP_UNSIGNED ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_iLeaderVotes ), SendPropInt( SENDINFO_ARRAY( m_iLeaderVotes ), -1, SPROP_UNSIGNED ) ),

	SendPropInt( SENDINFO( m_iTeamMoney ) ),
	SendPropInt( SENDINFO( m_iTeamXP ) ),
	SendPropInt( SENDINFO( m_iObjectiveXP ) ),

	SendPropFloat( SENDINFO(m_fMapGenerationProgress) ),
	SendPropString( SENDINFO(m_szMapGenerationStatus) ),

	SendPropFloat( SENDINFO( m_flHordeBuildUpVolume ), -1, SPROP_CHANGES_OFTEN ),
	
END_SEND_TABLE()

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Game_Resource )
	DEFINE_AUTO_ARRAY( m_MarineResources, FIELD_EHANDLE ),
	DEFINE_AUTO_ARRAY( m_Objectives, FIELD_EHANDLE ),
	DEFINE_AUTO_ARRAY( m_bPlayerReady, FIELD_BOOLEAN ),	
	DEFINE_FIELD( m_Leader, FIELD_EHANDLE ),
	DEFINE_FIELD( m_iLeaderIndex, FIELD_INTEGER ),
	DEFINE_FIELD( m_hScannerInfo, FIELD_EHANDLE ),
	DEFINE_FIELD( m_NumObjectives, FIELD_INTEGER ),
	DEFINE_FIELD( m_iNumMarinesSelected, FIELD_INTEGER ),
	DEFINE_FIELD( m_nQuestItems, FIELD_INTEGER ),
	DEFINE_FIELD( m_iInfestationCuresLeft, FIELD_INTEGER ),
	DEFINE_FIELD( m_iStartingMarineCount, FIELD_INTEGER ),

	DEFINE_FIELD( m_iszPlayerMedals[0], FIELD_STRING ),
	DEFINE_FIELD( m_iszPlayerMedals[1], FIELD_STRING ),
	DEFINE_FIELD( m_iszPlayerMedals[2], FIELD_STRING ),
	DEFINE_FIELD( m_iszPlayerMedals[3], FIELD_STRING ),
	DEFINE_FIELD( m_iszPlayerMedals[4], FIELD_STRING ),
	DEFINE_FIELD( m_iszPlayerMedals[5], FIELD_STRING ),
	DEFINE_FIELD( m_iszPlayerMedals[6], FIELD_STRING ),
	DEFINE_FIELD( m_iszPlayerMedals[7], FIELD_STRING ),
END_DATADESC()

CASW_Game_Resource *g_pASWGameResource = NULL;

CASW_Game_Resource::CASW_Game_Resource()
{
	g_pASWGameResource = this;
	m_iNumEnumeratedMarines = NULL;
	m_iMaxMarines = 4;
	m_bOneMarineEach = true;
	//m_bOneOfEachClass = true;
	m_iNumMarinesSelected = 0;
	for (int i=0;i<ASW_MAX_READY_PLAYERS;i++)
	{
		m_bPlayerReady.Set(i, false);
		m_bPlayerNotReady[ i ] = false;
		m_iKickVotes.Set(i, 0);
		m_iLeaderVotes.Set(i, 0);
	}
	for (int i=0;i<ASW_MAX_MARINE_RESOURCES;i++)
	{
		m_MarineResources.Set(i, NULL);		
	}
	for (int i=0;i<ASW_MAX_OBJECTIVES;i++)
	{
		m_Objectives.Set(i, NULL);
	}
	CASW_Scanner_Info* pScanner = (CASW_Scanner_Info*)CreateEntityByName("asw_scanner_info");
	if (pScanner)
	{
		pScanner->Spawn();
		m_hScannerInfo = pScanner;
	}
}

CASW_Game_Resource::~CASW_Game_Resource()
{
	if (m_hScannerInfo.Get())
		delete m_hScannerInfo.Get();

	if ( g_pASWGameResource == this )
	{
		g_pASWGameResource = NULL;
	}
}

// always send this info to players
int CASW_Game_Resource::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

void CASW_Game_Resource::FindObjectivesOfClass(const char *szClass)
{
	CBaseEntity* pEntity = NULL;
	while ((pEntity = gEntList.FindEntityByClassname( pEntity, szClass )) != NULL)
	{
		//CASW_Objective* pObjective = dynamic_cast<CASW_Objective*>(pEntity);
		m_Objectives.Set(m_NumObjectives, pEntity); //pObjective;
		m_NumObjectives++;
	}
}

void CASW_Game_Resource::FindObjectives()
{
	// search through all entities and populate the objectives array
	m_NumObjectives = 0;

	FindObjectivesOfClass("asw_objective_dummy");
	FindObjectivesOfClass("asw_objective_kill_eggs");
	FindObjectivesOfClass("asw_objective_destroy_goo");
	FindObjectivesOfClass("asw_objective_triggered");
	FindObjectivesOfClass("asw_objective_escape");
	FindObjectivesOfClass("asw_objective_survive");
	FindObjectivesOfClass("asw_objective_countdown");
	FindObjectivesOfClass("asw_objective_kill_aliens");
	FindObjectivesOfClass("asw_objective_counter");
	
	// bubble sort objectives by their Y coord
	CASW_Objective* pObjective;

	for ( int i = 0; i < m_NumObjectives; i++ )
	{
		for ( int j = 0; j < m_NumObjectives - i - 1; j++ )
		{
			CASW_Objective *pObjective1 = GetObjective( j );
			CASW_Objective *pObjective2 = GetObjective( j + 1 );

			if ( pObjective2->m_Priority == pObjective1->m_Priority)
			{
				if ( pObjective2->GetAbsOrigin().y < pObjective1->GetAbsOrigin().y )
				{
					pObjective = pObjective2;
					m_Objectives.Set( j + 1, pObjective1 );
					m_Objectives.Set( j, pObjective );
				}
			}
			else if ( pObjective2->m_Priority < pObjective1->m_Priority )
			{
				pObjective = pObjective2;
				m_Objectives.Set( j + 1, pObjective1 );
				m_Objectives.Set( j, pObjective );
			}
		}
	}
}

void CASW_Game_Resource::AddMarineResource(CASW_Marine_Resource *m)
{
	for (int i=0;i<ASW_MAX_MARINE_RESOURCES;i++)
	{
		if (m_MarineResources[i] == NULL)	// found a free slot
		{
			m_MarineResources.Set(i, m);

			// the above causes strange cases where the client copy of this networked array is incorrect
			// so we flag each element dirty to cause a complete update, which seems to fix the problem
			for (int k=0;k<ASW_MAX_MARINE_RESOURCES;k++)
			{
				m_MarineResources.GetForModify(k);
			}
			return;
		}
	}
	Msg("Couldn't add new mariner esource to list as no free slots\n");
}

void CASW_Game_Resource::DeleteMarineResource(CASW_Marine_Resource *m)
{
	for (int i=0;i<ASW_MAX_MARINE_RESOURCES;i++)
	{
		if (GetMarineResource(i) == m)
		{
			m_MarineResources.Set(i, NULL);
			UTIL_Remove(m);
			// need to shuffle all others up
			for (int k=i;k<(ASW_MAX_MARINE_RESOURCES-1);k++)
			{
				CASW_Marine_Resource *other = GetMarineResource(k+1);
				m_MarineResources.Set(k, other);
				m_MarineResources.Set(k+1, NULL);
			}
		}
	}
	// the above causes strange cases where the client copy of this networked array is incorrect
	// so we flag each element dirty to cause a complete update, which seems to fix the problem
	for (int i=0;i<ASW_MAX_MARINE_RESOURCES;i++)
	{
		m_MarineResources.GetForModify(i);
	}
}

CASW_Scanner_Info* CASW_Game_Resource::GetScannerInfo()
{
	CASW_Scanner_Info* pScanner = dynamic_cast<CASW_Scanner_Info*>(m_hScannerInfo.Get());
	return pScanner;
}

void CASW_Game_Resource::SetLeader(CASW_Player *pPlayer)
{
	// check for auto-readying our old leader
	if (m_Leader.Get() && m_Leader.Get() != pPlayer && ASWGameRules() && m_Leader->m_bRequestedSpectator)
	{
		int iPlayerIndex = m_Leader->entindex() - 1;
		if (ASWGameRules()->GetGameState() == ASW_GS_BRIEFING || ASWGameRules()->GetGameState()==ASW_GS_DEBRIEF)
		{
			// player index is out of range
			if (iPlayerIndex >= 0 && iPlayerIndex < ASW_MAX_READY_PLAYERS)
			{
				Msg("Autoreadying old leader, who wanted to be a spectator\n");
				m_bPlayerReady.Set(iPlayerIndex, true);
			}
		}
	}
	if (!pPlayer)
	{
		m_Leader = NULL;
		m_iLeaderIndex = -1;
		return;
	}
	m_Leader = pPlayer;
	m_iLeaderIndex = pPlayer->entindex();
	
	if (ASWGameRules()->GetGameState() == ASW_GS_BRIEFING || ASWGameRules()->GetGameState()==ASW_GS_DEBRIEF)
	{
		// unready leader
		int iPlayerIndex = m_iLeaderIndex - 1;

		// player index is out of range
		if (iPlayerIndex >= 0 && iPlayerIndex < ASW_MAX_READY_PLAYERS)
		{
			m_bPlayerReady.Set(iPlayerIndex, false);
			m_bPlayerNotReady[ iPlayerIndex ] = false;
		}
	}
}

CASW_Player* CASW_Game_Resource::GetLeader()
{
	return dynamic_cast<CASW_Player*>(m_Leader.Get());
}

CASW_Marine* CASW_Game_Resource::FindMarineByVoiceType( ASW_Voice_Type voice )
{
	int m = GetMaxMarineResources();	
	for (int i=0;i<m;i++)
	{
		if (GetMarineResource(i) && GetMarineResource(i)->GetProfile() && GetMarineResource(i)->GetProfile()->GetVoiceType() == voice)
		{
			return GetMarineResource(i)->GetMarineEntity();
		}
	}
	return NULL;
}

void CASW_Game_Resource::RememberLeaderID()
{
	if (GetLeader())
	{
		SetLastLeaderNetworkID(GetLeader()->GetASWNetworkID());
	}
}

const char* CASW_Game_Resource::GetLastLeaderNetworkID()
{
	return s_szLastLeaderNetworkID;
}

void CASW_Game_Resource::SetLastLeaderNetworkID(const char* szID)
{
	Q_snprintf(s_szLastLeaderNetworkID, sizeof(s_szLastLeaderNetworkID), "%s", szID);
}

int CASW_Game_Resource::GetTotalQuestItems( void )
{
	return CASW_Ammo_Quest_Item::m_nTotalQuestItems + GetNumQuestItems();
}

void CASW_Game_Resource::DropQuestItems( int nNumToDrop )
{
	m_nQuestItems -= nNumToDrop;

	if ( m_nQuestItems < 0 )
	{
		m_nQuestItems = 0;
	}
}

void CASW_Game_Resource::PickupQuestItem( CASW_Weapon *pQuestItem )
{
	m_nQuestItems++;

	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "ASWQuestItemFound" );
		WRITE_STRING( pQuestItem->GetPrintName() );
		WRITE_STRING( pQuestItem->GetEquipIconName() );
	MessageEnd();
}

void CASW_Game_Resource::SetInfestationCuresLeft( int iNumCures ) 
{ 
	if ( iNumCures < m_iInfestationCuresLeft )
	{
		char buf[8];
		Q_snprintf( buf, sizeof(buf)-1, "%d", iNumCures );
		AI_CriteriaSet criteria( "IncapCuresLeft", buf );
		ASWGameRules()->GetAnnouncer()->DispatchResponse( "IncapCureUsed", &criteria );
	}
	m_iInfestationCuresLeft = iNumCures;
}

CON_COMMAND_F( asw_test_loot_stats, "Gives some random XP, Money, and loot then completes the mission.", FCVAR_CHEAT )
{
	ASWGameResource()->IncrementTeamMoney( RandomInt( 150, 2500 ) );
	ASWGameResource()->IncrementTeamXP( RandomInt( 150, 2500 ) );
	//ASWGameResource()->IncrementObjectiveXP( RandomInt( 150, 2500 ) );

	engine->ServerCommand( "asw_mission_complete\n" );
}