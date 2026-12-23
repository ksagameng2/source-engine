// dota_behavior_at_cast_point.cpp
// In position to start casting an ability
// Michael Booth, July 2009

#include "cbase.h"
#include "dota_npc_base.h"

#include "bot/behavior/abilities/dota_behavior_ability.h"
#include "bot/behavior/abilities/casting/dota_behavior_ability_cast.h"
#include "bot/behavior/abilities/casting/dota_behavior_ability_charge.h"
#include "bot/behavior/abilities/casting/dota_behavior_ability_channel.h"
#include "bot/behavior/dota_behavior_action_phase.h"
#include "bot/behavior/dota_behavior_attack.h"

#include "dota_fog_of_war.h"

ConVar dota_unit_melee_attack_buffer( "dota_unit_melee_attack_buffer", "250", FCVAR_CHEAT );

//-----------------------------------------------------------------------------------------------------
CDOTABehaviorActionPhase::CDOTABehaviorActionPhase( bool bAttack )
{
	m_bAttackPhase = bAttack;
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorActionPhase::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	float flTime = me->GetCastPoint( m_bAttackPhase );

	if ( flTime == 0.0f )
	{
		m_timer.Start( flTime - 1 );
	}
	else
	{
 		m_timer.Start( flTime );
	}

	m_backSwingTimer.Invalidate();

	if ( m_bAttackPhase == true && me->GetEnemy() )
	{
		CDOTA_BaseNPC *pEnemy =  ToDOTABaseNPC( me->GetEnemy() );
		if ( pEnemy )
		{
			if ( pEnemy->GetUnitRelationshipClass() != DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER )
			{
				pEnemy->AlertNearbyUnits( me );
			}

			if ( me->IsHero() && pEnemy && pEnemy->IsHero() )
			{
				me->AngerNearbyUnits();
			}
		}
	}

	Activity animation = ACT_DOTA_ATTACK; 

	if ( m_bAttackPhase == false )
	{
		if ( me->GetCurrentActiveAbility() )
		{
			animation = me->GetCurrentActiveAbility()->GetCastAnimation();
		}
	}
	else
	{
		m_pRecord = me->CreateAttackRecord( me->GetEnemy() );

		if ( m_pRecord == NULL )
			return Done( "NO ATTACK RECORD!");

		me->MakeVisibleToEnemyTeam( 2.0f );

		animation = m_pRecord->GetAttackAnimation();


		m_bAttackComplete = false;
	}

	me->GetBodyInterface()->StartAnimation( animation );

	if ( m_bAttackPhase == false )
	{
		me->ClearQueuedOrders();
		me->m_bIgnoreMoveCommands = true;

		if ( me->GetCurrentActiveAbility()->OnActionPhaseStart() == false )
		{
			me->SetCurrentActiveAbility( NULL );
			return Done("Cast Failed!" );
		}
	}
	else
	{
		me->SetAttacking( true );
	}
	
	return Update( me, 0.0f );
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorActionPhase::Update( CDOTA_BaseNPC *me, float interval )
{
	if ( m_bAttackPhase == false && me->IsAllowedToCast() == false )
	{
		me->SetCurrentActiveAbility( NULL );
		return Done( "Action Phase Interrupted!" );
	}

	if ( m_timer.HasStarted() && m_timer.IsElapsed() )
	{
		if ( m_bAttackPhase )
		{
			if ( me->GetEnemy() == NULL || !me->GetEnemy()->IsAlive() )
				return Done( "Enemy is gone!" );

			//Make sure I can still attack.
			if ( me->IsRangedAttacker() == false )
			{
				float range = me->GetRangeToUnit( ((CDOTA_BaseNPC *)me->GetEnemy()) );

				if ( range > me->GetAttackRange() + dota_unit_melee_attack_buffer.GetFloat() )
				{
					return Done( "Interrupting Attack, too far!" );
				}
			}

			m_bAttackComplete = true;
			
			return ChangeTo( new CDOTABehaviorAttack( ((CDOTA_BaseNPC *)me->GetEnemy()), m_pRecord ), "Action time done" );
		}
		else
		{
			CDOTABaseAbility *pCurrentAbility = me->GetCurrentActiveAbility();

			if ( pCurrentAbility == NULL )
			{
				if ( m_backSwingTimer.IsElapsed() )
				{
					return Done( "Done with Backswing!");
				}

				return Continue();
			}

			// Ensure we still have enough mana to cast the ability. The cooldown was already checked when we accepted the order, and cooldowns cannot start except by casting.
			//   We can safely ignore toggle abilities' capacity to bypass the mana check because they are cast instantly when the order is received, not stored as the current ability.
			if ( pCurrentAbility->IsOwnersManaEnough() )
			{
				pCurrentAbility->CastAbility();
			}
			
			if ( !pCurrentAbility->IsMarkedForDeletion() )
			{
				float flTime = 0.0f;
				//Let's pick the right transition.
				if ( (flTime = pCurrentAbility->GetChargeTime()) > 0.0f )
				{
					m_timer.Invalidate();
					return ChangeTo( new CDOTABehaviorAbilityCharge(flTime), "Cast Point reached. Performing CHARGE Time" );
				}
				else if ( (flTime = pCurrentAbility->GetChannelTime()) > 0.0f )
				{
					m_timer.Invalidate();
					return ChangeTo( new CDOTABehaviorAbilityChannel(flTime), "Cast Point reached. Performing CHANNEL Time" );
				}
				else if ( (flTime = pCurrentAbility->GetCastTime()) > 0.0f )
				{
					m_timer.Invalidate();
					return ChangeTo( new CDOTABehaviorAbilityCast(flTime), "Cast Point reached. Performing CAST Time" );
				}
			}
		
			//No cast animation, check if the ability has a custom backswing timer
			if ( me->GetBodyInterface()->GetAnimation() == ACT_DOTA_IDLE )
			{
				m_backSwingTimer.Start( pCurrentAbility->GetBackswingTime() );
			}
			else
			{
				m_backSwingTimer.Start( me->GetRemainingSequenceDuration() );
			}

			me->SetCurrentActiveAbility( NULL );
			me->m_bIgnoreMoveCommands = false;
		}
	}
	else
	{
		if ( m_bAttackPhase )
		{
			if ( me->GetEnemy() == NULL || !me->GetEnemy()->IsAlive() )
				return Done( "Enemy is gone!" );
		}
	}

	return Continue();
}

void CDOTABehaviorActionPhase::OnCastPointEnd( CDOTA_BaseNPC *me )
{
	// Run update one last time
	Update( me, 0.0f );

	//Player didn't wait until the cast point was reached so we are canceling the spell.
	if ( m_timer.IsElapsed() == false )
	{
		if ( m_bAttackPhase == false )
		{
			// invoked when we leave this action for any reason
			me->SetCurrentActiveAbility( NULL );
		}
	}

	//Only remove record if the attack didn't complete
	if ( m_bAttackPhase == true && m_bAttackComplete == false )
	{
		GetAttackRecordsManager()->RemoveRecord( m_pRecord );
	}
}


//-----------------------------------------------------------------------------------------------------
void CDOTABehaviorActionPhase::OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction )
{
	// invoked when we leave this action for any reason
	OnCastPointEnd( me );

	if ( m_bAttackPhase == false )
	{
		me->m_bIgnoreMoveCommands = false;
		if ( me->GetQueuedOrders()->m_nOrderType != DOTA_UNIT_ORDER_NONE )
		{
			DOTA_ExecuteOrders( *me->GetQueuedOrders() );
		}
	}
	else
	{
		me->SetAttacking( false );
	}
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorActionPhase::OnCommandApproach( CDOTA_BaseNPC *me, const Vector &pos, float range )
{
	if ( m_bAttackPhase == false && m_backSwingTimer.HasStarted() == false )
	{
		return TryToSustain( RESULT_IMPORTANT );
	}

	return TryContinue( RESULT_IMPORTANT );
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorActionPhase::OnCommandApproach( CDOTA_BaseNPC *me, CBaseEntity *entity )
{
	if ( m_bAttackPhase == false && m_backSwingTimer.HasStarted() == false )
	{
		return TryToSustain( RESULT_IMPORTANT );
	}

	return TryContinue( RESULT_IMPORTANT );
	
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorActionPhase::OnCommandAttack( CDOTA_BaseNPC *me, CBaseEntity *goal )
{
	return OnCommandApproach( me, goal );
}