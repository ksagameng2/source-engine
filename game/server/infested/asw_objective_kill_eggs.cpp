#include "cbase.h"
#include "asw_objective_kill_eggs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_objective_kill_eggs, CASW_Objective_Kill_Eggs );

BEGIN_DATADESC( CASW_Objective_Kill_Eggs )
	DEFINE_KEYFIELD( m_iTargetKills, FIELD_INTEGER,	"NumEggs" ),
	DEFINE_FIELD( m_iCurrentKills, FIELD_INTEGER ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST(CASW_Objective_Kill_Eggs, DT_ASW_Objective_Kill_Eggs)	
	SendPropInt		(SENDINFO(m_iTargetKills)),
	SendPropInt		(SENDINFO(m_iCurrentKills)),
END_SEND_TABLE()

CASW_Objective_Kill_Eggs::CASW_Objective_Kill_Eggs()
{
	m_iCurrentKills = 0;	// how many eggs killed so far
}


CASW_Objective_Kill_Eggs::~CASW_Objective_Kill_Eggs()
{
}

void CASW_Objective_Kill_Eggs::EggKilled( CASW_Egg* pEgg, CBaseEntity *pKiller )
{
	if ( IsObjectiveComplete() )
		return;

	m_iCurrentKills++;
	Advance();
	if ( m_iCurrentKills >= m_iTargetKills )
	{
		SetComplete( true, pKiller );
	}
	else
	{
		CReliableBroadcastRecipientFilter filter;
		UserMessageBegin( filter, "ShowObjectives" );
			WRITE_FLOAT( 5.0f );
		MessageEnd();
	}
}

AI_CriteriaSet * CASW_Objective_Kill_Eggs::GatherObjectiveCriteria( AI_CriteriaSet *pCriteria )
{
	BaseClass::GatherObjectiveCriteria( pCriteria );
	AppendCompletionStageCriteria( pCriteria, m_iTargetKills, m_iCurrentKills );
	return pCriteria;
}