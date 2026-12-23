// dota_behavior_idle.h
// Standing around, doing nothing, looking for enemies to attack
// Michael Booth, July 2009

#include "cbase.h"
#include "dota_npc_base.h"
#include "dota_base_ability.h"
#include "bot/behavior/abilities/dota_behavior_ability.h"
#include "bot/behavior/dota_behavior_idle.h"
#include "bot/behavior/dota_behavior_invade.h"
#include "bot/behavior/dota_behavior_chase.h"
#include "bot/behavior/dota_behavior_move_to.h"
#include "bot/behavior/abilities/dota_behavior_chase_to_cast_range.h"
#include "bot/behavior/abilities/dota_behavior_move_to_cast_range.h"

ConVar dota_behavior_idle_update_rate( "dota_behavior_idle_update_rate", "5", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );

//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorIdle::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	me->SetUnitAction( DOTA_UNIT_ACTION_IDLE );

	me->SetAbsVelocity( Vector( 0,0,0 ) );

	me->GetBodyInterface()->StartAnimation( ACT_DOTA_IDLE );

	m_bRestartIdle = false;

	m_iNextUpdateFrame = -1;

	Update( me, 0.0f );

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorIdle::Update( CDOTA_BaseNPC *me, float interval )
{
	VPROF_BUDGET( "CDOTABehaviorIdle::Update", "DOTA::AI" );

	if ( gpGlobals->framecount >= m_iNextUpdateFrame )
	{
		// acquire enemies
		CDOTA_BaseNPC *pBestEnemy = me->GetBestEnemy( me->GetAcquisitionRange() );

		// Check threat range if we have nearby enemies. Non-towers prefer units in threat range
		if ( pBestEnemy && me->GetUnitRelationshipClass() != DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER )
		{
			CDOTA_BaseNPC *pThreatRangeBestEnemy = me->GetBestEnemy( me->GetThreatRange() );
			if ( pThreatRangeBestEnemy )
			{
				pBestEnemy = pThreatRangeBestEnemy;
			}			
		}

		if ( pBestEnemy )
		{
			me->SetTarget( pBestEnemy );

			return SuspendFor( new CDOTABehaviorChase( CDOTABehaviorChase::CHASE_IF_IN_ACQUISITION_RANGE ), "Enemy acquired" );
		}

		m_iNextUpdateFrame = gpGlobals->framecount + dota_behavior_idle_update_rate.GetInt();
	}

	if ( m_bRestartIdle == true )
	{
		 me->GetBodyInterface()->StartAnimation( ACT_DOTA_IDLE );
		 m_bRestartIdle = false;
	}

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorIdle::OnResume( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )
{
	me->SetUnitAction( DOTA_UNIT_ACTION_IDLE );

	me->SetAbsVelocity( Vector( 0,0,0 ) );
	me->m_anglediff = 0.0f;

	me->GetBodyInterface()->StartAnimation( ACT_DOTA_IDLE );

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorIdle::OnCommandApproach( CDOTA_BaseNPC *me, const Vector &pos, float range )
{
	return TrySuspendFor( new CDOTABehaviorMoveTo( pos ), RESULT_TRY, "Commanded to move to a position" );
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorIdle::OnCommandApproach( CDOTA_BaseNPC *me, CBaseEntity *entity )
{
	if ( entity->MyNextBotPointer() )
	{
		me->SetTarget( ToDOTABaseNPC( entity ) );
		return TrySuspendFor( new CDOTABehaviorChase( CDOTABehaviorChase::CHASE_FOREVER, false ), RESULT_IMPORTANT, "Commanded to chase an entity" );
	}

	// assume the entity is a path_corner from a debug command
	me->SetInitialGoalEntity( entity );
	return TrySuspendFor( new CDOTABehaviorInvade, RESULT_TRY, "Commanded to follow a path_corner" );
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorIdle::OnCommandAttack( CDOTA_BaseNPC *me, CBaseEntity *entity )
{
	if ( entity->MyNextBotPointer() )
	{
		me->SetTarget( ToDOTABaseNPC( entity ) );
		return TrySuspendFor( new CDOTABehaviorChase( CDOTABehaviorChase::CHASE_FOREVER ), RESULT_IMPORTANT, "Commanded to attack an entity" );
	}

	return TryContinue();
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorIdle::OnCastAbilityOnPosition( CDOTA_BaseNPC *me, CDOTABaseAbility *ability, const Vector &pos )
{
	/*if ( me->GetCurrentActiveAbility()->GetCastRange() == 0 || me->IsRangeLessThan( pos, me->GetCurrentActiveAbility()->GetCastRange() ) )
	{
		// in range to cast
		return TrySuspendFor( new CDOTABehaviorAbility( pos ), RESULT_IMPORTANT, "In range to cast on position" );
	}*/

	return TrySuspendFor( new CDOTABehaviorMoveToCastRange( pos ), RESULT_IMPORTANT, "Commanded to cast an ability on a position" );
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorIdle::OnCastAbilityOnTarget( CDOTA_BaseNPC *me, CDOTABaseAbility *ability, CBaseEntity *target )
{
	/*if ( me->GetCurrentActiveAbility()->GetCastRange() == 0 || me->IsEntityInRange( target, me->GetCurrentActiveAbility()->GetCastRange() ) )
	{
		return TrySuspendFor( new CDOTABehaviorAbility( target ), RESULT_IMPORTANT, "Close enough to cast on entity" );
	}*/

	return TrySuspendFor( new CDOTABehaviorChaseToCastRange( target ), RESULT_IMPORTANT, "Commanded to cast an ability on given entity" );
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorIdle::OnAnimationActivityComplete( CDOTA_BaseNPC *me, int activity )
{
	m_bRestartIdle = true;

	return TryContinue();
}