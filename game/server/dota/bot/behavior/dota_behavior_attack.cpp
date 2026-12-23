// dota_behavior_attack.cpp
// Actually attack an in-range enemy
// Michael Booth, July 2009

#include "cbase.h"
#include "dota_npc_base.h"

#include "bot/behavior/dota_behavior_attack.h"


//-----------------------------------------------------------------------------------------------------
CDOTABehaviorAttack::CDOTABehaviorAttack( CDOTA_BaseNPC *victim, CDOTA_AttackRecord *record )
{
	m_victim = victim;
	m_pRecord = record;
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorAttack::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	me->PerformAttack( m_pRecord );

	m_backSwingTimer.Start( me->GetRemainingSequenceDuration() );

	me->SetAttacking( true );

	return Continue();
}

ActionResult< CDOTA_BaseNPC > CDOTABehaviorAttack::OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )	
{ 
	return Done( "Attack is being suspended so we're done"); 
}

void CDOTABehaviorAttack::OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction )
{
	me->SetAttacking( false );
}

//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorAttack::Update( CDOTA_BaseNPC *me, float interval )
{
	if ( m_victim == NULL )
	{
		return Done( "Target no longer valid" );
	}

	me->GetLocomotionInterface()->FaceTowards( m_victim->GetAbsOrigin() );

	if ( m_backSwingTimer.IsElapsed() )
	{
		return Done( "Done Attacking - Backswing" );
	}

	return Continue();
}
