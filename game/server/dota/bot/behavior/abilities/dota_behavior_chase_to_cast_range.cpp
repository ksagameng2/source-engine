// dota_behavior_chase_to_cast_range.cpp
// Chase down an enemy until we're in range to cast our ability
// Michael Booth, July 2009

#include "cbase.h"
#include "dota_npc_base.h"

#include "bot/behavior/abilities/dota_behavior_chase_to_cast_range.h"
#include "bot/behavior/abilities/dota_behavior_ability.h"


//-----------------------------------------------------------------------------------------------------
CDOTABehaviorChaseToCastRange::CDOTABehaviorChaseToCastRange( CBaseEntity *victim )
{
	m_victim = victim;
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorChaseToCastRange::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	m_repathTimer.Invalidate();

	return Continue();
}

//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorChaseToCastRange::OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )
{
	if ( dynamic_cast<CDOTABehaviorChaseToCastRange*>(interruptingAction) == NULL )
	{
		me->SetCurrentActiveAbility( NULL );
	}
	
	return Done();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorChaseToCastRange::Update( CDOTA_BaseNPC *me, float interval )
{
	if ( me->GetCurrentActiveAbility() == NULL )
	{
		return Done( "No Ability" );
	}

	if ( m_victim == NULL || !m_victim->IsAlive() )
	{
		me->SetCurrentActiveAbility( NULL );
		return Done( "Victim is gone" );
	}

	int iCastRange = me->GetCurrentActiveAbility()->GetCastRange();

	if ( iCastRange > 0 )
	{
		if ( !me->IsEntityInRange( m_victim, iCastRange ) )
		{
			if ( m_repathTimer.IsElapsed() )
			{
				m_path.Build( me->GetAbsOrigin(), m_victim->GetAbsOrigin(), EHANDLE( me ) );

				m_repathTimer.Start( RandomFloat( 0.2f, 0.5f ) );
			}

			m_path.Update( me );
		}
	}

	if ( iCastRange == 0.0f || me->IsEntityInRange( m_victim, iCastRange ) )
	{
		return ChangeTo( new CDOTABehaviorAbility( m_victim ), "Close enough to cast on entity" );
	}
	else
	{
		me->GetBodyInterface()->StartAnimation( ACT_DOTA_RUN );
	}

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorChaseToCastRange::OnContact( CDOTA_BaseNPC *me, CBaseEntity *other, CGameTrace *result )
{
	if ( other == NULL )
	{
		m_path.Rebuild( me->GetAbsOrigin(), EHANDLE( me ) );
	}
	return TryContinue();
}
