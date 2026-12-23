// dota_behavior_ability_channel.cpp
// Ongoing, continuous effects of an ability that is currently active

#include "cbase.h"
#include "dota_npc_base.h"

#include "bot/behavior/abilities/dota_behavior_ability.h"
#include "bot/behavior/abilities/casting/dota_behavior_ability_channel.h"


//-----------------------------------------------------------------------------------------------------
CDOTABehaviorAbilityChannel::CDOTABehaviorAbilityChannel( float flTime )
{
	m_flAbilityChannelDuration = flTime;
}

//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorAbilityChannel::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	m_timer.Start( m_flAbilityChannelDuration );
	me->GetBodyInterface()->StartAnimation( (Activity)(ACT_DOTA_FIRST_CHANNEL_ANIMATION + me->GetCurrentActiveAbility()->GetAbilityIndex()) );

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorAbilityChannel::Update( CDOTA_BaseNPC *me, float interval )
{
	if ( m_timer.IsElapsed() )
	{
		return Done();
	}

	if ( me->IsAllowedToCast() == false )
		return Done();

	if ( me->GetCursorCastTarget() && me->GetCursorCastTarget()->IsAlive() == false )
		return Done( "Channel Target is dead!" );

	return Continue();
}

void CDOTABehaviorAbilityChannel::OnChannelEnd( CDOTA_BaseNPC *me )
{
	if ( BehaviorExecuted() )
	{
		if ( me->GetCurrentActiveAbility()  )
		{	
			me->GetCurrentActiveAbility()->EndChannel();
		}
	}
	
	me->SetCurrentActiveAbility( NULL );
}

//-----------------------------------------------------------------------------------------------------
void CDOTABehaviorAbilityChannel::OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction )
{
	// invoked when we leave this action for any reason

	OnChannelEnd( me );
}
