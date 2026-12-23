// dota_behavior_invade.h
// Relentlessly move toward the enemy's base by following waypoints
// Michael Booth, July 2009

#include "cbase.h"

#include "dota_npc_base.h"
#include "bot/behavior/dota_behavior_invade.h"
#include "bot/behavior/dota_behavior_chase.h"
#include "bot/behavior/dota_behavior_idle.h"

ConVar dota_max_invade_path_length( "dota_max_invade_path_length", "1000", FCVAR_CHEAT );

//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorInvade::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	m_goalEntity = me->GetInitialGoalEntity();

	if ( m_goalEntity == NULL )
	{
		return ChangeTo( new CDOTABehaviorIdle, "No initial goal entity" );
	}

	m_nextGoalEntity = m_goalEntity->GetNextTarget();

	// invalid path will be recomputed in Update()
	m_path.Invalidate();

	m_towardGoal = vec3_origin;

	// randomize our initial pathfind to avoid perf spike when all creep waves spawn
	m_initialPathDelay.Start( RandomFloat( 0.01f, 0.1f ) );

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorInvade::Update( CDOTA_BaseNPC *me, float interval )
{
	VPROF_BUDGET( "CDOTABehaviorInvade::Update", "DOTA::AI" );

	if ( m_goalEntity == NULL )
	{
		return ChangeTo( new CDOTABehaviorIdle, "No goal entity" );
	}

	if ( me->IsAllowedToAttack() )
	{
		// Test for anger
		if ( !me->HasAngerTimerExpired() )
		{
			CDOTA_BaseNPC *pAngerTarget = me->GetAngerTarget();
			if ( pAngerTarget )
			{
				me->ClearAngerTarget();
				me->SetTarget( pAngerTarget );
				return SuspendFor( new CDOTABehaviorChase( CDOTABehaviorChase::CHASE_IF_IN_ACQUISITION_RANGE ), "Angered" );
			}
		}

		// acquire enemies
		CDOTA_BaseNPC *pBestEnemy = me->GetBestEnemy( me->GetAcquisitionRange() );

		// Check threat range if we have nearby enemies
		if ( pBestEnemy )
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

		// Handle alerts from units being attacked	
		if ( !me->HasAlertTimerExpired() )
		{
			CDOTA_BaseNPC *pAlertTarget = me->GetAlertTarget();
			if ( pAlertTarget && me->GetRangeToUnit( pAlertTarget ) < me->GetAcquisitionRange() && me->CanAttack( pAlertTarget ) )
			{
				me->SetTarget( pAlertTarget );
				return SuspendFor( new CDOTABehaviorChase( CDOTABehaviorChase::CHASE_IF_IN_ACQUISITION_RANGE ), "Alerted" );
			}
		}
	}

	if ( me->GetLocomotionInterface()->IsMovementStunned() || !m_initialPathDelay.IsElapsed() )
	{
		m_path.Invalidate();
		me->GetBodyInterface()->StartAnimation( ACT_DOTA_IDLE );
		return Continue();
	}
	
	me->GetBodyInterface()->StartAnimation( ACT_DOTA_RUN );

	// move toward enemy base
	m_towardGoal = m_goalEntity->GetAbsOrigin() - me->GetAbsOrigin();
	m_towardGoal.z = 0.0f;
	float rangeToGoal = m_towardGoal.NormalizeInPlace();

	// have we already passed our goal
	if ( m_nextGoalEntity != NULL )
	{
		Vector towardNextGoal = m_nextGoalEntity->GetAbsOrigin() - m_goalEntity->GetAbsOrigin();
		towardNextGoal.z = 0.0f;
		towardNextGoal.NormalizeInPlace();

		if ( DotProduct( m_towardGoal, towardNextGoal ) <= -0.7071f || rangeToGoal < 300.0f )
		{
			// goal has been passed
			m_path.Invalidate();
			m_goalEntity = m_nextGoalEntity;
			m_nextGoalEntity = ( m_goalEntity == NULL ? NULL : m_goalEntity->GetNextTarget() );
		}
	}

	if ( !m_path.IsValid() )
	{
		// at goal, if we have an entity, see if it chains to another goal
		if ( m_goalEntity != NULL )
		{
			Vector goalPos = m_goalEntity->GetAbsOrigin();
			m_path.Build( me->GetAbsOrigin(), goalPos, EHANDLE( me ) );

			m_repathTimer.Start( RandomFloat( 1.0f, 2.0f ) );
		}
	}

	// move along our path towards our current goal
	m_path.Update( me );

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorInvade::OnResume( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )
{
	m_path.Invalidate();
	
	return Continue();
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorInvade::OnContact( CDOTA_BaseNPC *me, CBaseEntity *other, CGameTrace *result )
{
	if ( other == NULL )
	{
		m_path.Rebuild( me->GetAbsOrigin(), EHANDLE( me ) );
	}
	return TryContinue();
}
