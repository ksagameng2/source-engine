#include "cbase.h"
#include "asw_objective_escape.h"
#include "asw_game_resource.h"
#include "asw_marine_resource.h"
#include "asw_marine.h"
#include "triggers.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar asw_objective_escape_countdown( "asw_objective_escape_countdown", "30", FCVAR_CHEAT, "Marines have this many seconds to escape after the StartCountdown input to this objective is fired." );

LINK_ENTITY_TO_CLASS( asw_objective_escape, CASW_Objective_Escape );

IMPLEMENT_SERVERCLASS_ST(CASW_Objective_Escape, DT_ASW_Objective_Escape)
	SendPropFloat(SENDINFO(m_fCountdownFinishTime), 0, SPROP_NOSCALE ),
END_SEND_TABLE()


BEGIN_DATADESC( CASW_Objective_Escape )
	DEFINE_FIELD( m_hTrigger, FIELD_EHANDLE ),
	DEFINE_INPUTFUNC( FIELD_VOID, "MarineInEscapeArea", InputMarineInEscapeArea ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StartCountdown", InputStartCountdown ),

	DEFINE_THINKFUNC(OnCountdownExpire),
END_DATADESC()


// dummy objectives are complete automatically
CASW_Objective_Escape::CASW_Objective_Escape() : CASW_Objective(), m_fCountdownFinishTime(-1)
{
	m_hTrigger = NULL;
}


CASW_Objective_Escape::~CASW_Objective_Escape()
{
}

void CASW_Objective_Escape::InputMarineInEscapeArea( inputdata_t &inputdata )
{
	CBaseTrigger* pTrig = dynamic_cast<CBaseTrigger*>(inputdata.pCaller);
	if (!pTrig)
	{
		Msg("Error: Escape objective input called by something that wasn't a trigger\n");
		return;
	}
	if (pTrig != GetTrigger() && GetTrigger()!= NULL)
	{
		Msg("Error: Escape objective input called by two different triggers.  Only 1 escape area is allowed per map.\n");
		return;
	}
	m_hTrigger = pTrig;

	CheckEscapeStatus();
}

void CASW_Objective_Escape::CheckEscapeStatus()
{
	if ( OtherObjectivesComplete() && AllLiveMarinesInExit() )
	{
		SetComplete( true );
	}
}

// are all other non-optional objectives complete?
bool CASW_Objective_Escape::OtherObjectivesComplete()
{
	if ( !ASWGameResource() )
		return false;
	
	CASW_Game_Resource* pGameResource = ASWGameResource();
	for (int i=0;i<12;i++)
	{
		CASW_Objective* pObjective = pGameResource->GetObjective(i);
		// if another objective isn't optional and isn't complete, then we're not ready to escape
		if (pObjective && pObjective!=this
			&& !pObjective->IsObjectiveOptional() && !pObjective->IsObjectiveComplete())
		{
			return false;
		}
	}
	return true;
}

bool CASW_Objective_Escape::AllLiveMarinesInExit()
{
	if ( !ASWGameResource() ||!GetTrigger() )
		return false;
	
	CASW_Game_Resource* pGameResource = ASWGameResource();
	for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
	{
		CASW_Marine_Resource* pMR = pGameResource->GetMarineResource(i);
		if ( pMR && pMR->GetHealthPercent() > 0 &&
			 pMR->GetMarineEntity() && 
			!pMR->GetMarineEntity()->m_bKnockedOut )
		{
			// we've got a live marine, check if he's in the exit area
			if ( !GetTrigger()->IsTouching(pMR->GetMarineEntity()) )
				return false;	// a live marine isn't in the exit zone
		}
	}
	return true;
}

CBaseTrigger* CASW_Objective_Escape::GetTrigger()
{
	return dynamic_cast<CBaseTrigger*>(m_hTrigger.Get());
}

int CASW_Objective_Escape::CountMarinesInExit()
{
	Assert( ASWGameResource() );
	Assert( GetTrigger() );
	if ( !ASWGameResource() ||!GetTrigger() )
		return 0;

	int numMarinesInExit = 0;

	CASW_Game_Resource* pGameResource = ASWGameResource();
	for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
	{
		CASW_Marine_Resource* pMR = pGameResource->GetMarineResource(i);
		if ( pMR && pMR->GetHealthPercent() > 0 &&
			pMR->GetMarineEntity() && 
			!pMR->GetMarineEntity()->m_bKnockedOut )
		{
			// we've got a live marine, check if he's in the exit area
			if ( GetTrigger()->IsTouching(pMR->GetMarineEntity()) )
			{
				++numMarinesInExit;
			}
		}
	}

	return numMarinesInExit;	
}

void CASW_Objective_Escape::OnCountdownExpire()
{
	SetThink(NULL);
	Assert( IsCountingDown() );
	ResetCountdown();
	EndLevel();
}

// Called when the countdown expires. Makes the level finished,
// but penalizes any player that wasn't in the end zone.
void CASW_Objective_Escape::EndLevel()
{
	if ( IsObjectiveComplete() )
	{
		AssertMsg( !IsObjectiveComplete(), "Escape objective called EndLevel() but it was already complete" );
		return;
	}
	// KO every marine that's not in the exit zone so that they don't get to keep
	// their loots
	CASW_Game_Resource* pGameResource = ASWGameResource();
	CBaseTrigger *pTrigger = GetTrigger();
	for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
	{
		CASW_Marine_Resource* RESTRICT pMR = pGameResource->GetMarineResource(i);
		if ( pMR && pMR->GetHealthPercent() > 0 &&
			 pMR->GetMarineEntity() && 
			!pMR->GetMarineEntity()->m_bKnockedOut )
		{
			// we've got a live marine, check if he's in the exit area
			if ( pTrigger && !pTrigger->IsTouching( pMR->GetMarineEntity( )) )
			{
				pMR->GetMarineEntity()->SetKnockedOut(true);
			}
		}
	}

	SetComplete( true );
}

void CASW_Objective_Escape::ResetCountdown()
{
	if ( !IsCountingDown() )
		return;

	// RemoveCountdownUI();
	m_fCountdownFinishTime = -1;
}

void CASW_Objective_Escape::SetComplete( bool bComplete, CBaseEntity *pCompletor )
{
	if ( bComplete )
	{
		ResetCountdown();
	}	

	return BaseClass::SetComplete( bComplete, pCompletor );
}

AI_CriteriaSet * CASW_Objective_Escape::GatherObjectiveCriteria( AI_CriteriaSet *pCriteria )
{
	static const CUtlSymbol sMarinesInExit  = AI_CriteriaSet::ComputeCriteriaSymbol( "MarinesInExit" );

	BaseClass::GatherObjectiveCriteria( pCriteria );
	char buf[32];
	Q_snprintf( buf, 32, "%d", CountMarinesInExit() );
	pCriteria->AppendCriteria( sMarinesInExit, buf );

	return pCriteria;
}

void CASW_Objective_Escape::InputStartCountdown( inputdata_t &inputdata )
{
	if ( IsCountingDown() )
	{
		Warning( "Escape objective received redundant InputStartCountdown\n" );
	}

	float finishTime = gpGlobals->curtime + asw_objective_escape_countdown.GetFloat();
	m_fCountdownFinishTime = finishTime;
	// DisplayCountdownUI();
	SetThink( &CASW_Objective_Escape::OnCountdownExpire );
	SetNextThink( m_fCountdownFinishTime );
}
