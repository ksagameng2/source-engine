//====== Copyright © 1996-2009, Valve Corporation, All rights reserved. =======//
//
// Purpose:	Call Group AI Behavior
//
//=============================================================================//
#include "cbase.h"
#include "beam_shared.h"
#include "ai_motor.h"
#include "asw_ai_behavior_call_group.h"
#include "ai_hint.h"
#include "ai_navigator.h"
#include "ai_memory.h"
#include "asw_alien.h"
#include "particle_parse.h"
#include "particles/particles.h"
#include "asw_director.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "effect_dispatch_data.h"
#include "te_effect_dispatch.h"
#include "ndebugoverlay.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ASW_AI_BEHAVIOR_CALL_GROUP_SCREAM_NAME  "ASW_Drone.Screamer"

BEGIN_DATADESC( CAI_ASW_CallGroupBehavior )
END_DATADESC();

LINK_BEHAVIOR_TO_CLASSNAME( CAI_ASW_CallGroupBehavior );


//------------------------------------------------------------------------------
// Purpose: Constructor
//------------------------------------------------------------------------------
CAI_ASW_CallGroupBehavior::CAI_ASW_CallGroupBehavior()
{
	m_bScreamed = false;
	m_flSeeRadiusSq = 600.0;
	m_flSeeRadiusSq *= m_flSeeRadiusSq;
}


//------------------------------------------------------------------------------
// Purpose: Constructor
//------------------------------------------------------------------------------
CAI_ASW_CallGroupBehavior::~CAI_ASW_CallGroupBehavior()
{
	StopParticleEffects( GetOuter() );
}


//------------------------------------------------------------------------------
// Purpose: Function to set up parameters.
// Input  : szKeyName - the name of the key
//			szValue - the value to be set
// Output : returns true if we handled this key
//------------------------------------------------------------------------------
bool CAI_ASW_CallGroupBehavior::KeyValue( const char *szKeyName, const char *szValue )
{
	if ( V_stricmp( szKeyName, "see_radius" ) == 0 )
	{
		m_flSeeRadiusSq = ( atoi( szValue ) != 0 );
		m_flSeeRadiusSq *= m_flSeeRadiusSq;
		return true;
	}

	return BaseClass::KeyValue( szKeyName, szValue );
}


//------------------------------------------------------------------------------
// Purpose: Precache any additional assets this behavior needs.w
//------------------------------------------------------------------------------
void CAI_ASW_CallGroupBehavior::Precache( void )
{
	BaseClass::Precache();
	GetOuter()->PrecacheScriptSound( ASW_AI_BEHAVIOR_CALL_GROUP_SCREAM_NAME );
}


//------------------------------------------------------------------------------
// Purpose: Determines if we can use this behavior currently.
// Output : returns true if this behavior is able to run
//------------------------------------------------------------------------------
bool CAI_ASW_CallGroupBehavior::CanSelectSchedule()
{
	if ( !GetOuter()->IsInterruptable() )
		return false;

	if ( HasCondition( COND_CALL_GROUP_SCREAM ) )
		return true;

	return BaseClass::CanSelectSchedule();
}


//------------------------------------------------------------------------------
// Purpose: Sets / clears conditions for when the behavior is active.  this is
//			generally a larger set of conditions to interrupt any tasks.
//------------------------------------------------------------------------------
void CAI_ASW_CallGroupBehavior::GatherConditions()
{
	BaseClass::GatherConditions();
}


//------------------------------------------------------------------------------
// Purpose: Sets / clears conditions for when the behavior is not active.  this is 
//			mainly to have a smaller set of conditions to wake up the behavior.
//------------------------------------------------------------------------------
void CAI_ASW_CallGroupBehavior::GatherConditionsNotActive()
{
	// Only allow this behavior to trigger once.
	if ( m_bScreamed )
		return;

	BaseClass::GatherConditionsNotActive();
}


//------------------------------------------------------------------------------
// Purpose: general purpose routine to collect conditions used both during active
//			and non-active states of the behavior.
//------------------------------------------------------------------------------
void CAI_ASW_CallGroupBehavior::GatherCommonConditions()
{
	BaseClass::GatherCommonConditions();

	// RJ - should this be in in non-active?

	// Can we see a player.
	Vector vecSegment;

	AIEnemiesIter_t iter;
	for( AI_EnemyInfo_t *pEMemory = GetEnemies()->GetFirst( &iter ); pEMemory != NULL; pEMemory = GetEnemies()->GetNext( &iter ) )
	{
		CBaseEntity	*pEntity = pEMemory->hEnemy;

		VectorSubtract( pEntity->GetAbsOrigin(), GetOuter()->GetAbsOrigin(), vecSegment );
		if ( vecSegment.Length2DSqr() < m_flSeeRadiusSq )
		{
			// Simple LOS check.
			if ( GetOuter()->FVisible( pEntity ) )
			{
//				NDebugOverlay::Box( GetOuter()->GetAbsOrigin(), Vector( -15, -15, 0 ), Vector( 15, 15, 30 ), 255, 0, 0, 255, 2.0f );
				SetCondition( COND_CALL_GROUP_SCREAM );
			}
		}
	}
}


//------------------------------------------------------------------------------
// Purpose: routine called to start when a task initially starts
// Input  : pTask - the task structure
//------------------------------------------------------------------------------
void CAI_ASW_CallGroupBehavior::StartTask( const Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_CALL_GROUP_START_SOUND:
		{
			GetOuter()->EmitSound( ASW_AI_BEHAVIOR_CALL_GROUP_SCREAM_NAME );

			CASW_Alien *pNPC = dynamic_cast<CASW_Alien*>( GetOuter() );
			if ( pNPC )
			{
				pNPC->SetScreaming( true );
			}

			break;
		}
	case TASK_CALL_GROUP_SPAWN:
		{
			ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_REQUEST_HORDE, RandomInt( 3, 5 ) );
//			GetOuter()->StopSound( ASW_AI_BEHAVIOR_CALL_GROUP_SCREAM_NAME );
			ClearCondition( COND_CALL_GROUP_SCREAM );

			CASW_Alien *pNPC = dynamic_cast<CASW_Alien*>( GetOuter() );
			if ( pNPC )
			{
				pNPC->SetScreaming( false );
			}

			break;
		}
	default:
		{
			BaseClass::StartTask( pTask );
			break;
		}
	}
}


//------------------------------------------------------------------------------
// Purpose:
//------------------------------------------------------------------------------
void CAI_ASW_CallGroupBehavior::RunTask( const Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_CALL_GROUP_START_SOUND:
		{
			// Just a trigger.
			TaskComplete();
			break;
		}
	case TASK_CALL_GROUP_SPAWN:
		{
			// Just a trigger.
			TaskComplete();
			break;
		}
	default:
		{
			BaseClass::RunTask( pTask );
			break;
		}
	}
}


//------------------------------------------------------------------------------
// Purpose: routine called to select what schedule we want to run
// Output : returns the schedule id of the schedule we want to run
//------------------------------------------------------------------------------
int CAI_ASW_CallGroupBehavior::SelectSchedule()
{
	if ( HasCondition( COND_CALL_GROUP_SCREAM ) )
	{
		return SCHED_CALL_GROUP_SCREAM;
	}

	return BaseClass::SelectSchedule();
}


//------------------------------------------------------------------------------
// Purpose:
//------------------------------------------------------------------------------
void CAI_ASW_CallGroupBehavior::OnStartSchedule( int scheduleType )
{
	// Only go into this schedule/state once and make.
	if ( scheduleType == SCHED_CALL_GROUP_SCREAM )
	{
		m_bScreamed = true;
	}

	BaseClass::OnStartSchedule( scheduleType );
}


AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_ASW_CallGroupBehavior )

	DECLARE_CONDITION( COND_CALL_GROUP_SCREAM )

	DECLARE_TASK( TASK_CALL_GROUP_START_SOUND )
	DECLARE_TASK( TASK_CALL_GROUP_SPAWN )

	//===============================================
	//===============================================
	DEFINE_SCHEDULE
	(
		 SCHED_CALL_GROUP_SCREAM,
		 "	Tasks"
		 "		TASK_STOP_MOVING				0"
		 "      TASK_CALL_GROUP_START_SOUND		0"
		 "		TASK_SET_ACTIVITY				ACTIVITY:ACT_IDLE_ANGRY"
		 "		TASK_WAIT						5.0"
		 "      TASK_CALL_GROUP_SPAWN			0"
		 ""
		 "	Interrupts"
	);

AI_END_CUSTOM_SCHEDULE_PROVIDER()

#include "tier0/memdbgoff.h"
