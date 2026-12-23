// dota_behavior_move_to_cast_range.cpp
// Move to a given position
// Michael Booth, July 2009

#include "cbase.h"

#include "dota_npc_base.h"

#include "bot/behavior/abilities/dota_behavior_move_to_cast_range.h"
#include "bot/behavior/abilities/dota_behavior_ability.h"


//-----------------------------------------------------------------------------------------------------
CDOTABehaviorMoveToCastRange::CDOTABehaviorMoveToCastRange( const Vector &whereTo )
{
	m_where = whereTo;
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorMoveToCastRange::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	return Continue();
}

//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorMoveToCastRange::OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )
{
	if ( dynamic_cast<CDOTABehaviorMoveToCastRange*>(interruptingAction) == NULL )
	{
		me->SetCurrentActiveAbility( NULL );
	}

	return Done();
}

	

//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorMoveToCastRange::Update( CDOTA_BaseNPC *me, float interval )
{
	if ( me->GetCurrentActiveAbility() == NULL )
		return Done( "Ability was canceled");

	float fCastRange = me->GetCurrentActiveAbility()->GetCastRange();

	if ( fCastRange == 0.0f || me->GetCurrentActiveAbility()->GetBehavior() == DOTA_ABILITY_BEHAVIOR_NO_TARGET )
	{
		return ChangeTo( new CDOTABehaviorAbility( m_where ), "Has no cast range, so go ahead with cast" );
	}

	if ( !m_path.IsValid() )
	{
		m_path.Build( me->GetAbsOrigin(), m_where, EHANDLE( me ) );
	}

	m_path.Update( me );
	me->GetBodyInterface()->StartAnimation( ACT_DOTA_RUN );

	if ( me->IsRangeLessThan( m_where, fCastRange ) )
	{
		// in range to cast
		return ChangeTo( new CDOTABehaviorAbility( m_where ), "In range to cast on position" );
	}

	return Continue();
}


