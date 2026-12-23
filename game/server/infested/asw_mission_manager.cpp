#include "cbase.h"
#include "asw_objective.h"
#include "asw_game_resource.h"
#include "asw_mission_manager.h"
#include "asw_gamerules.h"
#include "asw_marine_resource.h"
#include "asw_marine_speech.h"
#include "asw_marine.h"
#include "asw_objective_escape.h"
// for spawning boss
#include "asw_director.h"
#include "asw_threat_map.h"
#include "missionchooser/iasw_mission_chooser.h"
#include "missionchooser/iasw_random_missions.h"
#include "ai_network.h"
#include "ai_node.h"
#include "asw_func_no_spawns.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_mission_manager, CASW_Mission_Manager );


BEGIN_DATADESC( CASW_Mission_Manager )
	
END_DATADESC()


CASW_Mission_Manager::CASW_Mission_Manager()
{
	m_bDoneLeavingChatter = false;
	m_bSpawnedBoss = false;
	m_bTotalObjectives = 0;
}


CASW_Mission_Manager::~CASW_Mission_Manager()
{
}

bool CASW_Mission_Manager::CheckMissionComplete()
{
	bool bFailed = false;
	bool bSuccess = true;
	bool bAtLeastOneObjective = false;

	// notify all objectives about this event
	if ( !ASWGameResource() )
		return false;

	int iIncomplete = 0;
	int iNumObjectives = 0;
	bool bEscapeIncomplete = false;
	for ( int i=0; i < ASW_MAX_OBJECTIVES; i++ )  // 12 is max number of objectives 
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		if ( pObjective )
		{
			bAtLeastOneObjective = true;
			iNumObjectives++;
			if ( !pObjective->IsObjectiveComplete() && !pObjective->IsObjectiveOptional() )
			{
				bSuccess = false;
				iIncomplete++;
				if ( iIncomplete == 1 && !m_bDoneLeavingChatter )
				{
					CASW_Objective_Escape *pEscape = dynamic_cast<CASW_Objective_Escape*>( pObjective );
					if ( pEscape )
						bEscapeIncomplete = true;
				}
			}
			if ( pObjective->IsObjectiveFailed() )
			{
				bFailed = true;					
			}
		}
	}

	if ( AllMarinesDead() )
		bFailed = true;
	

	if ( bSuccess && bAtLeastOneObjective )
	{
		MissionSuccess();
		return true;
	}
	else if (bFailed)
	{
		MissionFail();
		return true;
	}
	else
	{
		if (bEscapeIncomplete && iIncomplete)
		{
			// make a marine do the 'time to leave' speech
			if ( ASWGameResource() )
			{
				CASW_Game_Resource *pGameResource = ASWGameResource();
				// count how many live marines we have
				int iNearby = 0;
				for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
				{
					CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
					CASW_Marine *pMarine = pMR ? pMR->GetMarineEntity() : NULL;
					if (pMarine && pMarine->GetHealth() > 0)
								iNearby++;
				}
				int iChatter = random->RandomInt(0, iNearby-1);
				for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
				{
					CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
					CASW_Marine *pMarine = pMR ? pMR->GetMarineEntity() : NULL;
					if (pMarine && pMarine->GetHealth() > 0)
					{
						if (iChatter <= 0)
						{
							pMarine->GetMarineSpeech()->QueueChatter(CHATTER_TIME_TO_LEAVE, gpGlobals->curtime + 3.0f, gpGlobals->curtime + 6.0f);
							break;
						}
						iChatter--;
					}
				}
			}
			m_bDoneLeavingChatter = true;

			ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_MARINES_READY_TO_LEAVE );
		}
	}
	return false;
}

void CASW_Mission_Manager::AlienKilled(CBaseEntity* pAlien)
{
	// notify all objectives about this event
	if ( !ASWGameResource() )
		return;

	for ( int i=0; i < ASW_MAX_OBJECTIVES; i++ )
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		if (pObjective)
			pObjective->AlienKilled(pAlien);
	}
}

void CASW_Mission_Manager::MarineKilled(CASW_Marine* pMarine)
{
	// notify all objectives about this event
	if ( !ASWGameResource() )
		return;

	for ( int i=0; i < ASW_MAX_OBJECTIVES; i++ )
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		if (pObjective)
			pObjective->MarineKilled(pMarine);
	}

	// check if our mission is over (from all the marines dying)
	CheckMissionComplete();
}


void CASW_Mission_Manager::MarineKOed(CASW_Marine *pMarine)
{
	// check if our mission is over (from all the marines dying)
	CheckMissionComplete();
}

void CASW_Mission_Manager::EggKilled( CASW_Egg* pEgg, CBaseEntity *pKiller )
{
	// notify all objectives about this event
	if ( !ASWGameResource() )
		return;

	for ( int i = 0; i < ASW_MAX_OBJECTIVES; i++ )
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		if ( pObjective )
		{
			pObjective->EggKilled( pEgg );
		}
	}
}

void CASW_Mission_Manager::GooKilled( CASW_Alien_Goo* pGoo, CBaseEntity *pKiller )
{
	// notify all objectives about this event
	if ( !ASWGameResource() )
		return;

	//Msg("Mission manager sees Alien Goo killed!\n");

	for ( int i = 0; i < ASW_MAX_OBJECTIVES; i++ )
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		if ( pObjective )
		{
			pObjective->GooKilled( pGoo );
		}
	}
}

void CASW_Mission_Manager::MissionStarted(void)
{
	// notify all objectives about this event
	if ( !ASWGameResource() )
		return;

	for ( int i=0; i < ASW_MAX_OBJECTIVES; i++ )
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		if (pObjective)
			pObjective->MissionStarted();
	}

	CheckMissionComplete();
}

// marines screwed up
void CASW_Mission_Manager::MissionFail(void)
{
	// notify all objectives about this event
	if (!ASWGameRules() || !ASWGameResource()
		|| ASWGameRules()->GetGameState() == ASW_GS_DEBRIEF)
		return;

	for ( int i=0; i < ASW_MAX_OBJECTIVES; i++ )
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		if (pObjective)
			pObjective->MissionFail();
	}
	//  tell the game rules the mission is over
	ASWGameRules()->MissionComplete(false);
}

// marines have succeeded in finishing the mission! yay
void CASW_Mission_Manager::MissionSuccess(void)
{
	// notify all objectives about this event
	if (!ASWGameRules() || !ASWGameResource()
		|| ASWGameRules()->GetGameState() == ASW_GS_DEBRIEF)
		return;

	for ( int i=0; i < ASW_MAX_OBJECTIVES; i++ )
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		if (pObjective)
			pObjective->MissionSuccess();
	}
	//  tell the game rules the mission is over
	ASWGameRules()->MissionComplete(true);
}


bool CASW_Mission_Manager::AllMarinesDead()
{
	if (!ASWGameRules() || !ASWGameResource())
		return false;

	// can't be all dead if we haven't left briefing yet!
	if (ASWGameRules()->GetGameState() < ASW_GS_INGAME)
		return false;

	// can't be all dead if no marine resources are present (i.e. no marines were selected)
	if ( ASWGameResource()->GetNumMarines( NULL ) <= 0 )
		return false;

	int iMax = ASWGameResource()->GetMaxMarineResources();
	for ( int i=0; i < iMax; i++ )
	{
		CASW_Marine_Resource * RESTRICT pMarineResource = ASWGameResource()->GetMarineResource(i);
		if (  pMarineResource && 
			  pMarineResource->GetHealthPercent() > 0 &&
			  pMarineResource->GetMarineEntity()      &&
			 !pMarineResource->GetMarineEntity()->m_bKnockedOut &&
			 !pMarineResource->GetMarineEntity()->IsIncap() )
		{
			return false;	// we have a live marine, so they're not all dead
		}
	}
	return true;  // arg all dead!
}

void CASW_Mission_Manager::CheatCompleteMission()
{
	Msg("CheatCompleteMission\n");
	// notify all objectives about this event
	if ( !ASWGameResource() )
		return;

	for ( int i = 0; i < ASW_MAX_OBJECTIVES; i++ )
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		if ( pObjective )
		{
			pObjective->SetComplete( true );
		}
	}
	CheckMissionComplete();
}

void CASW_Mission_Manager::LevelInitPostEntity()
{
	if ( !ASWGameResource() )
		return;

	m_bTotalObjectives = 0;

	for ( int i=0; i < ASW_MAX_OBJECTIVES; i++ )
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		// just count the total number of objectives
		if ( pObjective && !pObjective->m_bDummy )
			m_bTotalObjectives++;
	}

	for ( int i=0; i < ASW_MAX_OBJECTIVES; i++ )
	{
		CASW_Objective* pObjective = ASWGameResource()->GetObjective(i);
		// once we have the total number of objectives, have the objective do its LevelInitPost
		// so it can calculate how much experince it should present based on the mission total
		if (pObjective)
			pObjective->LevelInitPostEntity();
	}
}

CASW_Objective_Escape* CASW_Mission_Manager::GetEscapeObjective()
{
	if ( m_hEscapeObjective.Get() )
		return m_hEscapeObjective.Get();

	for ( int i=0; i < ASW_MAX_OBJECTIVES; i++ )  // 12 is max number of objectives 
	{
		CASW_Objective_Escape *pEscape = dynamic_cast<CASW_Objective_Escape*>( ASWGameResource()->GetObjective( i ) );
		if ( pEscape )
		{
			m_hEscapeObjective = pEscape;
			return pEscape;
		}
	}
	return NULL;
}