//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=====================================================================================//

#include "cbase.h"

#include "survivorbot/survivorbot.h"
#include "survivorbot/survivorbehavior/survivoruseminigun.h"
#include "survivorbot/survivorbehavior/l4d1survivorminigunattack.h"
#include "survivorbot/survivorlegs/survivorlegsapproach.h"
#include "survivorbot/survivorlegs/survivorlegswait.h"
#include "terrorfunctorutils.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//----------------------------------------------------------------------------------------------
SurvivorUseMinigun::SurvivorUseMinigun( CBaseEntity *object )
{
	m_object = object;
	m_useTimer.Invalidate();
}


//----------------------------------------------------------------------------------------------
SurvivorActionResult SurvivorUseMinigun::OnStart( SurvivorBot *me, SurvivorAction *priorAction )
{
	if ( m_object.Get() == NULL )
		return Done();

	// tell our legs to move us to the object
	// switch leg behavior to approaching
	me->GetIntentionInterface()->PushLegsStack( new SurvivorLegsApproach( GetUsePoint( me, m_object.Get() ) ) );

	return Continue();
}


//----------------------------------------------------------------------------------------------
void SurvivorUseMinigun::OnEnd( SurvivorBot *me, SurvivorAction *nextAction )
{
	me->GetIntentionInterface()->PopLegsStack();
}


//----------------------------------------------------------------------------------------------
SurvivorActionResult SurvivorUseMinigun::OnResume( SurvivorBot *me, SurvivorAction *interruptingAction )
{
	Assert( !"suspending should Done() this action, how are we getting resumed?" );
	return Continue();
}


//----------------------------------------------------------------------------------------------
SurvivorActionResult SurvivorUseMinigun::OnSuspend( SurvivorBot *me, SurvivorAction *interruptingAction )
{
	// OnEnd will be called as a result of us being suspended - don't pop the legs stack

	// forget about this behavior
	return Done();
}


//----------------------------------------------------------------------------------------------
/**
* Return max range where we can use the given object
*/
float SurvivorUseMinigun::GetUsePositionTolerance( SurvivorBot *me, CBaseEntity *object ) const
{
	return 32.0f;
}


//----------------------------------------------------------------------------------------------
/**
* Return position on object where we can use it
*/
const Vector &SurvivorUseMinigun::GetUsePoint( SurvivorBot *me, CBaseEntity *object ) const
{
	static Vector usePos;

	usePos = object->WorldSpaceCenter();

	Vector forward;
	AngleVectors( object->GetAbsAngles(), &forward );

	usePos += forward * -30;

	//NDebugOverlay::Cross3D( usePos, -Vector(5,5,5), Vector(5,5,5), 255, 0, 0, true, 5.0 );

	return usePos;
}

//----------------------------------------------------------------------------------------------
/**
* Return position to look at while orienting to use the minigun
*/
const Vector &SurvivorUseMinigun::GetUseLookPoint( SurvivorBot *me, CBaseEntity *object ) const
{
	static Vector useLookPoint;

	useLookPoint = object->WorldSpaceCenter();

	Vector forward;
	AngleVectors( object->GetAbsAngles(), &forward );

	// look ahead of the gun
	useLookPoint += forward * 30;

	// keep eyes level
	useLookPoint.z = me->EyePosition().z;

	//NDebugOverlay::Cross3D( useLookPoint, -Vector(5,5,5), Vector(5,5,5), 0, 255, 0, true, 5.0 );

	return useLookPoint;
}

//----------------------------------------------------------------------------------------------
/**
* Return true if circumstances have changed and we need to give up
*/
bool SurvivorUseMinigun::ShouldGiveUp( SurvivorBot *me ) const
{
	const RecognizedActor *threat = me->GetIntentionInterface()->GetThreat();
	if ( threat && me->GetIntentionInterface()->IsImmediatelyDangerousTo( me, threat->GetActor() ) )
	{
		// we're under attack!
		return true;
	}

	if ( m_unreachableTimer.IsElapsed() )
	{
		m_unreachableTimer.Start( RandomFloat( 1.0f, 2.0f ) );

		if ( !me->IsReachable( m_object ) )
		{
			// loot is out of reach somehow - we fell, for example
			if ( me->IsDebugging( NEXTBOT_BEHAVIOR | NEXTBOT_ERRORS ) )
			{
				ConColorMsg( Color( 255, 255, 0, 255 ), "%3.2f: %s giving up, object is UNREACHABLE\n", gpGlobals->curtime, me->GetPlayerName() );
			}
			return true;
		}
	}

	return false;
}


//----------------------------------------------------------------------------------------------
/**
* When we start using the object
*/
void SurvivorUseMinigun::OnStartUse( SurvivorBot *me )
{
	// wait a short time after using object before moving on
	m_useTimer.Start( 1.0f );

	// stop moving
	me->GetIntentionInterface()->ChangeLegs( new SurvivorLegsWait );
}


//----------------------------------------------------------------------------------------------
/**
* Return true if we have started using the object
*/
bool SurvivorUseMinigun::IsUseStarted( SurvivorBot *me ) const
{
	return m_useTimer.HasStarted();
}


//----------------------------------------------------------------------------------------------
/**
* Return true when we have finished using the object
*/
bool SurvivorUseMinigun::IsUseFinished( SurvivorBot *me ) const
{
	return m_useTimer.IsElapsed();
}


//----------------------------------------------------------------------------------------------
SurvivorActionResult SurvivorUseMinigun::Update( SurvivorBot *me, float interval )
{
	IBody *body = me->GetBodyInterface();

	CBaseEntity *object = m_object.Get();
	if ( object == NULL )
	{
		return Done( "The object we wanted to use is gone" );
	}

	CBaseEntity *objectOwner = object->GetOwnerEntity();
	if ( objectOwner != NULL && objectOwner->IsPlayer() )
	{
		return Done( "The object we wanted to use is owned by someone" );
	}

	if ( ShouldGiveUp( me ) )
	{
		return Done( "Situation changed - giving up" );
	}

	if ( me->IsDebugging( NEXTBOT_BEHAVIOR ) )
	{
		NDebugOverlay::Line( me->EyePosition(), object->WorldSpaceCenter(), 255, 255, 0, true, 0.1f );
		NDebugOverlay::Line( me->EyePosition(), me->EyePosition() + 100.0f * body->GetViewVector(), 255, 0, 0, true, 0.1f );
	}

	if ( IsUseStarted( me ) )
	{
		if ( IsUseFinished( me ) )
		{
			if ( me->IsUsingMountedGun() )
			{
				return SuspendFor( new L4D1SurvivorMinigunAttack, "Used a minigun, now going to attack with it" );
			}

			return Done( "used the gun, but we're no longer using it" );
		}
		return Continue();
	}
	
	float flRange = GetUsePositionTolerance( me, object );

	// are we close enough to use it
	const Vector &moveToPoint = GetUsePoint( me, object );
	if ( ( ( me->EyePosition() - moveToPoint ).IsLengthLessThan( flRange ) ||
		( me->GetAbsOrigin() - moveToPoint ).IsLengthLessThan( flRange ) ) && 
		 !me->GetLocomotionInterface()->IsScrambling() ) 
	{
		// look at the object we're trying to use
		body->AimHeadTowards( GetUseLookPoint( me, object ), IBody::MANDATORY, 1.0f, NULL, "Look at minigun to use" );

		if ( body->IsHeadAimingOnTarget() && body->GetHeadSteadyDuration() > 0.2f )
		{
			// we are looking at it - use it directly to avoid complications
			object->Use( me, me, USE_ON, 0.0f );
			me->OnUseEntity( object, USE_TOGGLE );

			if ( me->IsDebugging( NEXTBOT_BEHAVIOR ) )
			{
				ConColorMsg( Color( 255, 255, 0, 255 ), "%3.2f: %s used %s\n", gpGlobals->curtime, me->GetPlayerName(), object->GetClassname() );
			}

			OnStartUse( me );
		}
	}
	else
	{
		// still approaching - look around to clear threats, etc
		me->LookAround();

		// keep our weapons reloaded
		me->MaintainWeaponry();
	}

	return Continue();
}


//----------------------------------------------------------------------------------------------
SurvivorEventDesiredResult SurvivorUseMinigun::OnInjured( SurvivorBot *me, const CTakeDamageInfo &info )
{
	if ( info.GetAttacker() )
	{
		me->GetBodyInterface()->AimHeadTowards( info.GetAttacker()->WorldSpaceCenter(), IBody::IMPORTANT, 2.0f, NULL, "Looking at attacker" );		
		return TryDone( RESULT_CRITICAL );
	}

	return TryContinue();
}


//----------------------------------------------------------------------------------------------
SurvivorEventDesiredResult SurvivorUseMinigun::OnStuck( SurvivorBot *me )
{
	return TryDone( RESULT_CRITICAL, "Giving up because I'm stuck" );
}