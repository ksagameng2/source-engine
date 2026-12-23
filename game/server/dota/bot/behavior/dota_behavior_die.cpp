// dota_behavior_die.cpp
// Fall down and die
// Michael Booth, July 2009

#include "cbase.h"
#include "dota_npc_base.h"
#include "dota_fog_of_war.h"

#include "bot/behavior/dota_behavior_die.h"


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorDie::OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction )
{
	if ( !me->GetBodyInterface()->StartAnimation( ACT_DOTA_DIE ) )
	{
		me->DeathComplete();
		return Done( "No anim, killing immediately." );
	}

	me->SetCurrentActiveAbility( NULL );

	return Continue();
}


//-----------------------------------------------------------------------------------------------------
ActionResult< CDOTA_BaseNPC > CDOTABehaviorDie::Update( CDOTA_BaseNPC *me, float interval )
{
	return Continue();
}


//-----------------------------------------------------------------------------------------------------
EventDesiredResult< CDOTA_BaseNPC > CDOTABehaviorDie::OnAnimationActivityComplete( CDOTA_BaseNPC *me, int activity )
{
	me->DeathComplete();

	return TryContinue();
}

