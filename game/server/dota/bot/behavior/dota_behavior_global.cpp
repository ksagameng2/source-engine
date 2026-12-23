// dota_behavior_global.cpp
// Top-level behavior to handle global events
// Michael Booth, July 2009

#include "cbase.h"

#include "dota_npc_base.h"
#include "bot/behavior/dota_behavior_global.h"
#include "bot/behavior/dota_behavior_idle.h"
#include "bot/behavior/dota_behavior_invade.h"
#include "bot/behavior/dota_behavior_die.h"

//-----------------------------------------------------------------------------------------------------
Action< CDOTA_BaseNPC > *CDOTABehavior::InitialContainedAction( CDOTA_BaseNPC *me )
{
	if ( me->GetInitialGoalEntity() )
	{
		return new CDOTABehaviorInvade;
	}

	return new CDOTABehaviorIdle;
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC >	CDOTABehavior::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehavior::Update( CDOTA_BaseNPC *me, float interval )
{
	return Continue();
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehavior::OnKilled( CDOTA_BaseNPC *me, const CTakeDamageInfo &info )
{
	return TryChangeTo( new CDOTABehaviorDie, RESULT_CRITICAL, "I died" );
}


