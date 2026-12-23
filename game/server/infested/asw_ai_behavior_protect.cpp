//====== Copyright © 1996-2009, Valve Corporation, All rights reserved. =======//
//
// Purpose:	Protection AI Behavior
//
//=============================================================================//
#include "cbase.h"
#include "asw_ai_behavior_protect.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


BEGIN_DATADESC( CAI_ASW_ProtectBehavior )
	DEFINE_FIELD( m_vecProtectPoint, FIELD_VECTOR ),
	DEFINE_FIELD( m_flProtectDist, FIELD_FLOAT ),
	DEFINE_FIELD( m_flProtectDistSqr, FIELD_FLOAT ),
	DEFINE_FIELD( m_bSomethingToProtect, FIELD_BOOLEAN ),
END_DATADESC();

LINK_BEHAVIOR_TO_CLASSNAME( CAI_ASW_ProtectBehavior );

//------------------------------------------------------------------------------
// Purpose: Constructor
//------------------------------------------------------------------------------
CAI_ASW_ProtectBehavior::CAI_ASW_ProtectBehavior()
{
	m_vecProtectPoint.Init();
	m_bSomethingToProtect = false;
	SetProtectDistance( 512.0f );
}


//------------------------------------------------------------------------------
// Purpose: Function to set up parameters
// Input  : szKeyName - the name of the key
//			szValue - the value to be set
// Output : returns true of we handled this key
//------------------------------------------------------------------------------
bool CAI_ASW_ProtectBehavior::KeyValue( const char *szKeyName, const char *szValue )
{
	if ( strcmpi( szKeyName, "range" ) == 0 )
	{
		m_flProtectDistSqr = atof( szValue );
		m_flProtectDistSqr = ( m_flProtectDistSqr * m_flProtectDistSqr );
		return true;
	}

	return BaseClass::KeyValue( szKeyName, szValue );
}


//------------------------------------------------------------------------------
// Purpose: Precaches any additional assets this behavior needs.
//------------------------------------------------------------------------------
void CAI_ASW_ProtectBehavior::Precache( void )
{
	BaseClass::Precache();
}


//------------------------------------------------------------------------------
// Purpose: Initialize the behavior.
//------------------------------------------------------------------------------
void CAI_ASW_ProtectBehavior::Init()
{
	// This on a valid NPC?
	CASW_Alien *pNPC = static_cast<CASW_Alien*>( GetOuter() );
	if ( !pNPC )
		return;
}


//------------------------------------------------------------------------------
// Purpose: Sets/clears conditions for when the behavior is not active.  This is 
//			mainly to have a smaller set of conditions to wake up the behavior.
//------------------------------------------------------------------------------
void CAI_ASW_ProtectBehavior::GatherConditionsNotActive()
{
	// Check to see if we have something to protect.
	if ( m_bSomethingToProtect )
	{
		// This on a valid NPC?
		CASW_Alien *pNPC = static_cast<CASW_Alien*>( GetOuter() );
		if ( pNPC )
		{
			// Check to see if we are out of our protection range.
			Vector vecSegment = m_vecProtectPoint - pNPC->GetAbsOrigin();
			float flDeltaSqr = vecSegment.Length2DSqr();
			if ( flDeltaSqr > m_flProtectDistSqr )
			{
				// We are too far away.  Set the appropriate condition.
				SetCondition( COND_PROTECT_TOO_FAR );
			}
		}
	}

	BaseClass::GatherConditionsNotActive();
}


//------------------------------------------------------------------------------
// Purpose: Routine called to start when a task initially starts.
// Input  : pTask - the task structure
//------------------------------------------------------------------------------
void CAI_ASW_ProtectBehavior::StartTask( const Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_PROTECT_SET_PATH:
		{
			// Do we have a spot to move to?
			if ( !m_bSomethingToProtect )
			{
				TaskFail( FAIL_NO_TARGET );
				break;
			}

			// Move toward our protection spot.
			AI_NavGoal_t goal( GOALTYPE_LOCATION, m_vecProtectPoint, ACT_WALK, 50.0f, AIN_YAW_TO_DEST | AIN_LOCAL_SUCCEEED_ON_WITHIN_TOLERANCE, AIN_DEF_TARGET );
			GetNavigator()->SetGoal( goal, AIN_NO_PATH_TASK_FAIL );

			// lower alien's sight range when he retreats, so he loses his enemy
			CASW_Alien *pAlien = assert_cast<CASW_Alien*>( GetOuter() );
			pAlien->SetSightRange( ASW_SIGHT_RANGE_SHORT );
			if ( pAlien->GetEnemy() )
			{
				pAlien->ClearEnemyMemory();
				pAlien->SetEnemy( NULL );
			}

//			bool bResult = GetNavigator()->SetGoal( goal, AIN_NO_PATH_TASK_FAIL );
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
// Purpose: Routine called every frame when a task is running.
// Input  : pTask - the task structure
//------------------------------------------------------------------------------
void CAI_ASW_ProtectBehavior::RunTask( const Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_PROTECT_SET_PATH:
		{
			if ( GetNavigator()->GetGoalType() == GOALTYPE_NONE )
			{
				TaskComplete();
			}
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
// Purpose: Determines if we can use this behavior currently.
// Output : returns true if this behavior is able to run
//------------------------------------------------------------------------------
bool CAI_ASW_ProtectBehavior::CanSelectSchedule()
{
	if ( !GetOuter()->IsInterruptable() )
		return false;

	if ( !HasCondition( COND_PROTECT_TOO_FAR ) )
		return false;

	return BaseClass::CanSelectSchedule();
}


//------------------------------------------------------------------------------
// Purpose: Routine called to select what schedule we want to run.
// Output : returns the schedule id of the schedule we want to run
//------------------------------------------------------------------------------
int CAI_ASW_ProtectBehavior::SelectSchedule()
{
	if ( HasCondition( COND_PROTECT_TOO_FAR ) )
	{
		return SCHED_PROTECT_MOVE_TO_PROTECTION_SPOT;
	}

	return BaseClass::SelectSchedule();
}


AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_ASW_ProtectBehavior )

	// Protect specific tasks.
	DECLARE_TASK( TASK_PROTECT_SET_PATH )

	// Protect specific schedules.
	//===============================================
	DEFINE_SCHEDULE
	(
		SCHED_PROTECT_MOVE_TO_PROTECTION_SPOT,
		"	Tasks"
		"		TASK_PROTECT_SET_PATH				0"
		"		TASK_SET_ACTIVITY					ACTIVITY:ACT_IDLE"
		""
		"	Interrupts"
		""
	);


AI_END_CUSTOM_SCHEDULE_PROVIDER()
