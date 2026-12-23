#include "cbase.h"
#include "dota_npc_creep.h"
#include "dota_player.h"
#include "ai_planesolver.h"
#include "ai_basenpc.h"


LINK_ENTITY_TO_CLASS( npc_dota_creep, CDOTA_BaseNPC_Creep );


//-----------------------------------------------------------------------------
// Custom schedules.
//-----------------------------------------------------------------------------
enum
{
	SCHED_CREEP_WALK_PATH = LAST_SHARED_SCHEDULE + 100,
};

enum
{
	TASK_DOTA_CREEP_SET_LANE_GOAL = LAST_SHARED_TASK + 100,
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Creep::Spawn( void )
{
	BaseClass::Spawn();
}

/*
void CDOTA_BaseNPC_Creep::PostNPCInit( void )
{
	
	BaseClass::PostNPCInit();
}

int CDOTA_BaseNPC_Creep::SelectSchedule( void )
{
	if ( GetIdealState() != NPC_STATE_DEAD && GetGoalEnt() )
	{
		if ( GetEnemy() == NULL )
		{
			return SCHED_CREEP_WALK_PATH;
		}
	}

	return BaseClass::SelectSchedule();
}

int	CDOTA_BaseNPC_Creep::TranslateSchedule( int scheduleType )
{
	int i = BaseClass::TranslateSchedule(scheduleType);

	if ( i == SCHED_IDLE_STAND && GetGoalEnt() )
		return SCHED_CREEP_WALK_PATH;

	return i;
}

void CDOTA_BaseNPC_Creep::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask ) 
	{
		case TASK_DOTA_CREEP_SET_LANE_GOAL:
			{
				AI_NavGoal_t nearGoal( GOALTYPE_LOCATION, GetGoalEnt()->GetAbsOrigin(), ACT_RUN, 512 );
				GetNavigator()->SetGoal( nearGoal, AIN_CLEAR_PREVIOUS_STATE );
				TaskComplete();
			}
			break;

		default:
			BaseClass::StartTask( pTask );
			break;
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Creep::UpdateLanePath( void )
{
	if( GetGoalEnt() && GetGoalEnt()->GetNextTarget() )
	{
		float flDist = GetAbsOrigin().DistTo( GetGoalEnt()->GetAbsOrigin() );

		if( flDist <= GetMotor()->MinStoppingDist( 256 ) )
		{
			SetGoalEnt( GetGoalEnt()->GetNextTarget() );

			if ( GetGoalEnt() )
			{
				AI_NavGoal_t nearGoal( GOALTYPE_LOCATION_NEAREST_NODE, GetGoalEnt()->GetAbsOrigin(), ACT_RUN, 256, AIN_LOCAL_SUCCEEED_ON_WITHIN_TOLERANCE );
				GetNavigator()->SetGoal( nearGoal, AIN_CLEAR_PREVIOUS_STATE );
			}
		}
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Creep::GatherConditions( void )
{
	BaseClass::GatherConditions();

	UpdateLanePath();
}

*/

//-----------------------------------------------------------------------------
// Purpose: Precaches all resources this monster needs.
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Creep::Precache( void )
{
	BaseClass::Precache();
}

/*
AI_BEGIN_CUSTOM_NPC( npc_dota_creep, CDOTA_BaseNPC_Creep )

	DECLARE_TASK( TASK_DOTA_CREEP_SET_LANE_GOAL )

	DEFINE_SCHEDULE
	(
		 SCHED_CREEP_WALK_PATH,

		 "	Tasks"
		 "		TASK_DOTA_CREEP_SET_LANE_GOAL	0"
		 "		TASK_RUN_PATH					0"
		 "		TASK_WAIT_FOR_MOVEMENT			0"
		 ""
		 "	Interrupts"
		 "		COND_NEW_ENEMY"
		 "		COND_SEE_ENEMY"	// in deference to scripted schedule where the enemy was slammed, thus no COND_NEW_ENEMY
	 );
	

AI_END_CUSTOM_NPC()*/
