// dota_behavior_ability_cast.cpp
// Doing the hand-waving invokation of the spell. At the end of this action, the actual ability effects are applied.
// Michael Booth, July 2009

#include "cbase.h"
#include "dota_npc_base.h"

#include "bot/behavior/abilities/dota_behavior_ability.h"
#include "bot/behavior/abilities/casting/dota_behavior_ability_cast.h"
#include "bot/behavior/abilities/casting/dota_behavior_ability_charge.h"


//-----------------------------------------------------------------------------------------------------
CDOTABehaviorAbilityCast::CDOTABehaviorAbilityCast( float flTime )
{
	m_flAbilityCastTime = flTime;
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorAbilityCast::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	m_timer.Start( m_flAbilityCastTime );

	me->SetPlaybackRate( 0.0 );

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorAbilityCast::Update( CDOTA_BaseNPC *me, float interval )
{
	if ( m_timer.IsElapsed() )
	{
		return Done();
	}

	if ( me->IsAllowedToCast() == false || me->GetCurrentActiveAbility()->ContinueCasting() == false )
		return Done();

	return Continue();
}


void CDOTABehaviorAbilityCast::OnCastTimeEnds( CDOTA_BaseNPC *me )
{
	if (  m_timer.IsElapsed() && me->IsAllowedToCast() )
	{
		me->GetCurrentActiveAbility()->EndCasting();
	}
	else 
	{
		me->GetCurrentActiveAbility()->Interrupted();
	}

	me->SetPlaybackRate( 1.0 );

	me->SetCurrentActiveAbility( NULL );
}

//-----------------------------------------------------------------------------------------------------
void CDOTABehaviorAbilityCast::OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction )
{
	OnCastTimeEnds( me );
}
