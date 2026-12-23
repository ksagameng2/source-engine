// dota_behavior_ability_charge.cpp
// Effect of spell has begun, spell is building up power
// Michael Booth, July 2009

#include "cbase.h"
#include "dota_npc_base.h"

#include "bot/behavior/abilities/dota_behavior_ability.h"
#include "bot/behavior/abilities/casting/dota_behavior_ability_charge.h"
#include "bot/behavior/abilities/casting/dota_behavior_ability_channel.h"


//-----------------------------------------------------------------------------------------------------
CDOTABehaviorAbilityCharge::CDOTABehaviorAbilityCharge( float flTime )
{
	m_flAbilityChargeTime = flTime;
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorAbilityCharge::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	m_timer.Start( m_flAbilityChargeTime );
	m_flAbilityChargeStartTime = gpGlobals->curtime;

	//This should change to an actual animation.
	me->SetPlaybackRate( 0.0 );

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorAbilityCharge::Update( CDOTA_BaseNPC *me, float interval )
{
	if ( m_timer.IsElapsed() )
	{
		return Done();
	}

	if ( me->IsAllowedToCast() == false )
		return Done();

	return Continue();
}

void CDOTABehaviorAbilityCharge::OnChargeEnd( CDOTA_BaseNPC *me )
{
	if ( me->GetCurrentActiveAbility() && BehaviorExecuted() )
	{	
		float flFactor = RemapValClamped( gpGlobals->curtime - m_flAbilityChargeStartTime, 0, m_flAbilityChargeTime, 0.0, 1.0 );

		me->GetCurrentActiveAbility()->SetChargeFactor( flFactor );
		me->GetCurrentActiveAbility()->EndCharge();
	}

	me->SetPlaybackRate( 1.0 );
	me->SetCurrentActiveAbility( NULL );
}

//-----------------------------------------------------------------------------------------------------
void CDOTABehaviorAbilityCharge::OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction )
{
	// invoked when we leave this action for any reason
	// @TODO Put ability effects here

	OnChargeEnd( me );
}
