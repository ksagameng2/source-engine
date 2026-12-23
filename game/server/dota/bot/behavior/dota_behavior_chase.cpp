// dota_behavior_chase.cpp
// Chase down an enemy until we're in attack range
// Michael Booth, July 2009

#include "cbase.h"
#include "dota_npc_base.h"

#include "bot/behavior/dota_behavior_chase.h"
#include "bot/behavior/dota_behavior_action_phase.h"

//-----------------------------------------------------------------------------------------------------
CDOTABehaviorChase::CDOTABehaviorChase( ChaseType type, bool bAttack )
{
	m_type = type;
	m_bAttack = bAttack;
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorChase::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	m_repathTimer.Invalidate();

	Update( me, 0.0f );

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
void CDOTABehaviorChase::OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction )
{
	me->SetAttacking( false );
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorChase::Update( CDOTA_BaseNPC *me, float interval )
{
	VPROF_BUDGET( "CDOTABehaviorChase::Update", "DOTA::AI" );

	me->SetAttacking( false );

	CDOTA_BaseNPC *pTarget = me->GetTarget();

	if ( !pTarget )
	{
		return Done( "Lost Target" );
	}

	if ( m_bAttack )
	{
		// Target no longer valid?
		if ( !me->CanAttack( pTarget ) )
		{
			me->SetTarget( NULL );
			return Done( "Target is no longer valid" );
		}

		const bool bEngaged = me->IsEntityInRange( pTarget, me->GetAttackRange() );
		CDOTA_BaseNPC *pAlertTarget = me->GetAlertTarget();
		const bool bTargetIsAlertTarget = ( pTarget == pAlertTarget );

		// Make sure we aren't force attacking the same target
		if ( me->HasAngerTimerExpired() && m_type == CHASE_IF_IN_ACQUISITION_RANGE )
		{
			if ( me->GetUnitRelationshipClass() != DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER )
			{
				if ( bEngaged )
				{
					if ( !me->IsEnemyTopPriority( pTarget ) )
					{
						CDOTA_BaseNPC *pBestEnemy = me->GetBestEnemy( me->GetThreatRange() );
						if ( pBestEnemy && me->IsEnemyPriorityGreater( pBestEnemy, pTarget ) )
						{
							me->SetTarget( pBestEnemy );
						}
					}
				}
				else // !bEngaged
				{
					CDOTA_BaseNPC *pBestEnemy = me->GetBestEnemy( me->GetThreatRange() );
					if ( pBestEnemy && !me->IsEnemyPriorityGreater( pTarget, pBestEnemy ) ) // Switch targets on equal or greater priorities
					{
						me->SetTarget( pBestEnemy );
					}
				}

				// Handle alerts from units being attacked
				if ( pAlertTarget && ( !me->HasAlertTimerExpired() || bTargetIsAlertTarget ) && me->CanAttack( pAlertTarget ) )
				{
					pTarget = me->GetTarget();

					// Switch to higher priority alert targets
					if ( me->IsEnemyPriorityGreater( pAlertTarget, pTarget ) || // Switch to higher priority alert targets
						( me->IsSelfAlerting() && me->IsEnemyPriorityEqual( pAlertTarget, pTarget ) && me->GetRangeToUnit( pTarget ) > me->GetThreatRange() ) ) // Self alerted units will switch to equal priority targets when not in threat range
					{
						me->SetTarget( pAlertTarget );
					}
				}
			}

			pTarget = me->GetTarget();
			Assert( pTarget );
			if ( me->GetRangeToUnit( pTarget ) > me->GetAcquisitionRange() && pTarget != pAlertTarget )
			{
				me->SetTarget( NULL );
				return Done( "Target left acquisition range" );
			}
		}
	}

	CDOTA_BaseNPC *pMoveTarget = me->GetTarget();
	Assert( pMoveTarget );

 	if ( me->IsAllowedToMove() == false )
		return Done();

	if ( me->GetLocomotionInterface()->IsMovementStunned() )
	{
		m_path.Invalidate();
		me->GetBodyInterface()->StartAnimation( ACT_DOTA_IDLE );
		return Continue();
	}

	// chase them down
	if ( !me->IsEntityInRange( pMoveTarget, me->GetAttackRange() ) || !m_bAttack )
	{
		if ( m_repathTimer.IsElapsed() )
		{
			// periodically repath to track moving targets
			m_path.Build( me->GetAbsOrigin(), pMoveTarget->GetAbsOrigin(), EHANDLE( me ) );

			m_repathTimer.Start( RandomFloat( 0.2f, 0.5f ) );
		}

		m_path.Update( me );
	}
	
	// my center to enemy edge range
	if ( me->IsEntityInRange( pMoveTarget, me->GetAttackRange() ) && m_bAttack && me->IsAllowedToAttack() )
	{
		me->GetLocomotionInterface()->FaceTowards( pMoveTarget->GetAbsOrigin() );

		// close enough to attack - stop chasing
		me->GetBodyInterface()->StartAnimation( ACT_DOTA_IDLE );
		me->SetAbsVelocity( Vector( 0,0,0 ) );

		if ( me->AttackReady() && me->GetLocomotionInterface()->IsFacingLocation( pMoveTarget->GetAbsOrigin() ) )
		{
			return SuspendFor( new CDOTABehaviorActionPhase( true ), "Close enough to attack" );
		}

		me->SetAttacking( true );

		return Continue();
	}

	// update animation state
	if ( m_path.IsValid() && !m_path.IsPathCurrentlyExhausted( me->GetAbsOrigin() ) )
	{
		me->GetBodyInterface()->StartAnimation( ACT_DOTA_RUN );
	}
	else
	{
		me->GetBodyInterface()->StartAnimation( ACT_DOTA_IDLE );
	}

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorChase::OnContact( CDOTA_BaseNPC *me, CBaseEntity *other, CGameTrace *result )
{
	if ( other == NULL )
	{
		m_path.Rebuild( me->GetAbsOrigin(), EHANDLE( me ) );
	}
	return TryContinue();
}