// dota_behavior_ability.cpp
// Abilty casting behavior, contains sub-actions for each step of casting
// Michael Booth, July 2009

#include "cbase.h"

#include "bot/behavior/abilities/dota_behavior_ability.h"
#include "bot/behavior/dota_behavior_action_phase.h"


//-----------------------------------------------------------------------------------------------------
CDOTABehaviorAbility::CDOTABehaviorAbility( const Vector &whereTo )
{
	m_where = whereTo;
	m_who = NULL;
	m_isEntityTarget = false;
}


//-----------------------------------------------------------------------------------------------------
CDOTABehaviorAbility::CDOTABehaviorAbility( CBaseEntity *who )
{
	m_where = who->GetAbsOrigin();
	m_who = who;
	m_isEntityTarget = true;
}


//-----------------------------------------------------------------------------------------------------
/**
 * Return the child action to start inside of us when we start up
 */
Action< CDOTA_BaseNPC > *CDOTABehaviorAbility::InitialContainedAction( CDOTA_BaseNPC *me )
{
	return new CDOTABehaviorActionPhase( false );
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorAbility::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorAbility::Update( CDOTA_BaseNPC *me, float interval )
{
	if ( m_who.Get() != NULL )
	{
		m_where = m_who->GetAbsOrigin();
	}

	// face our target
	me->GetLocomotionInterface()->FaceTowards( m_where );

	if ( GetActiveChildAction() == NULL )
	{
		// internal actions have finished
		return Done( "Casting complete" );
	}

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
void CDOTABehaviorAbility::OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction )
{
}

