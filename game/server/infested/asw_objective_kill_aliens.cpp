#include "cbase.h"
#include "asw_objective_kill_aliens.h"
#include "asw_alien.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_objective_kill_aliens, CASW_Objective_Kill_Aliens );

BEGIN_DATADESC( CASW_Objective_Kill_Aliens )
	DEFINE_KEYFIELD( m_iTargetKills, FIELD_INTEGER,	"NumKills" ),
	DEFINE_KEYFIELD( m_AlienClassNum, FIELD_INTEGER, "AlienClass" ),
	DEFINE_FIELD( m_iCurrentKills, FIELD_INTEGER ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST(CASW_Objective_Kill_Aliens, DT_ASW_Objective_Kill_Aliens)
	SendPropInt		(SENDINFO(m_AlienClassNum)),
	SendPropInt		(SENDINFO(m_iTargetKills)),
	SendPropInt		(SENDINFO(m_iCurrentKills)),
END_SEND_TABLE()

CASW_Objective_Kill_Aliens::CASW_Objective_Kill_Aliens()
{
	m_iCurrentKills = 0;	// how many aliens killed so far
}


CASW_Objective_Kill_Aliens::~CASW_Objective_Kill_Aliens()
{
}

void CASW_Objective_Kill_Aliens::AlienKilled(CBaseEntity* pAlien)
{
	// check it's the right class
	if (!pAlien || IsObjectiveComplete())
		return;

	switch (m_AlienClassNum)
	{
		case 14: if (!FClassnameIs(pAlien, "asw_meatbug_large")) { return; } break;
		case 13: if (!FClassnameIs(pAlien, "asw_boomer_fast")) { return; } break;
		case 12: if (!FClassnameIs(pAlien, "asw_boomer")) { return; } break;
		case 11: if (!FClassnameIs(pAlien, "asw_meatbug_fast")) { return; } break;
		case 10: if (!FClassnameIs(pAlien, "asw_meatbug")) { return; } break;
		case 9:	// any alien
		{
			if ( !dynamic_cast<CASW_Alien*>( pAlien ) )
			{
				return;
			}
		}
		break;
		case 8:	// any drone
		{
			if (!FClassnameIs(pAlien, "asw_simple_drone")
				&& !FClassnameIs(pAlien, "asw_drone_jumper")
				&& !FClassnameIs(pAlien, "asw_drone"))
				return;
		}
		break;
		case 7: if (!FClassnameIs(pAlien, "asw_simple_drone")) { return; } break;
		case 6: if (!FClassnameIs(pAlien, "asw_harvester")) { return; } break;
		case 5: if (!FClassnameIs(pAlien, "asw_drone_jumper")) { return; } break;
		case 4: if (!FClassnameIs(pAlien, "asw_grub")) { return; } break;
		case 3: if (!FClassnameIs(pAlien, "asw_shieldbug")) { return; } break;
		case 2: if (!FClassnameIs(pAlien, "asw_parasite")) { return; } break;
		case 1: if (!FClassnameIs(pAlien, "UNKNOWN")) { return; } break;
		case 0: if (!FClassnameIs(pAlien, "asw_drone")) { return; } break;	
		default: return; break;
	}			

	m_iCurrentKills++;
	Advance();
	if ( m_iCurrentKills >= m_iTargetKills )
	{
		SetComplete( true );
	}
	else
	{
		CReliableBroadcastRecipientFilter filter;
		UserMessageBegin( filter, "ShowObjectives" );
			WRITE_FLOAT( 5.0f );
		MessageEnd();
	}
}

AI_CriteriaSet * CASW_Objective_Kill_Aliens::GatherObjectiveCriteria( AI_CriteriaSet *pCriteria )
{
	BaseClass::GatherObjectiveCriteria( pCriteria );
	AppendCompletionStageCriteria( pCriteria, m_iTargetKills, m_iCurrentKills );
	return pCriteria;
}