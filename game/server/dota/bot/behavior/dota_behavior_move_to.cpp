// dota_behavior_move_to.cpp
// Move to a given position
// Michael Booth, July 2009

#include "cbase.h"

#include "dota_npc_base.h"
#include "bot/behavior/dota_behavior_move_to.h"
#include "bot/behavior/dota_behavior_chase.h"
#include "dota_item.h"



#define DOTA_ITEM_DROP_RANGE 256.0f


//-----------------------------------------------------------------------------------------------------
CDOTABehaviorMoveTo::CDOTABehaviorMoveTo( const Vector &whereTo )
{
	m_where = whereTo;
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorMoveTo::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	me->SetTarget( NULL );

	// Break movement stun
	me->GetLocomotionInterface()->ClearMovementStun();

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorMoveTo::Update( CDOTA_BaseNPC *me, float interval )
{
	VPROF_BUDGET( "CDOTABehaviorMoveTo::Update", "DOTA::AI" );

	if ( me->IsDebugging( NEXTBOT_BEHAVIOR ) )
	{
		NDebugOverlay::Cross3D( m_where, 5.0f, 255, 255, 0, true, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	}

	if ( me->IsInHostileMove() )
	{
		// acquire enemies during this move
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
	}

	if ( me->GetLocomotionInterface()->IsMovementStunned() )
	{
		m_path.Invalidate();
		me->GetBodyInterface()->StartAnimation( ACT_DOTA_IDLE );
		return Continue();
	}

	if ( !m_path.IsValid() )
	{
		m_path.Build( me->GetAbsOrigin(), m_where, EHANDLE( me ) );
	}

	m_path.Update( me );

	if ( me->GetUnitAction() == DOTA_UNIT_ACTION_DROPPING_ITEM )
	{
		if ( me->GetRangeTo( m_where ) <= DOTA_ITEM_DROP_RANGE )
		{
			me->GetInventory()->DropItemOnLocation( (CDOTA_Item *)me->GetDropItem(), m_where );
			return Done( "In Range to Drop!");
		}
	}
	else if ( me->GetUnitAction() == DOTA_UNIT_ACTION_PICKING_ITEM )
	{
		if ( me->GetDropItem() == NULL )
		{
			return Done( "Item is gone!");
		}
		else if ( me->GetRangeTo( m_where ) <= DOTA_ITEM_DROP_RANGE )
		{
			me->GetInventory()->PickupItem( (CDOTA_Item_Physical *)me->GetDropItem() );
			return Done( "Done trying to pickup item!");
		}
	}

	if ( m_path.IsPathEndReached( me->GetPosition() ) )
	{
		return Done( "Reached goal" );
	}
	
	if ( !m_path.IsPathCurrentlyExhausted( me->GetPosition() ) )
	{
		me->GetBodyInterface()->StartAnimation( ACT_DOTA_RUN );
	}
	else
	{
		// Exhausted path.
		const Vector &vMyPos = me->GetAbsOrigin();
		const Vector vPathEndPos = m_path.GetFurthestPathPoint();
		const float CLOSE_ENOUGH_DIST_SQR = Square( 240.f );
		if ( ( vMyPos - vPathEndPos ).Length2DSqr() <= CLOSE_ENOUGH_DIST_SQR )
		{
			return Done( "Exhausted path near goal" );
		}

		me->GetBodyInterface()->StartAnimation( ACT_DOTA_IDLE );
	}	

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
void CDOTABehaviorMoveTo::OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction )
{
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorMoveTo::OnContact( CDOTA_BaseNPC *me, CBaseEntity *other, CGameTrace *result )
{
	if ( other == NULL )
	{
		m_path.Rebuild( me->GetAbsOrigin(), EHANDLE( me ) );
	}
	return TryContinue();
}