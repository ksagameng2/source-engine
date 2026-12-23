// dota_body.h
// Simple NextBot body interface for DOTA units
// Michael Booth, July 2009

#include "cbase.h"
#include "dota_npc_base.h"
#include "bot/dota_body.h"

//-----------------------------------------------------------------------------------------------------
CDOTABody::CDOTABody( CDOTA_BaseNPC *me ) : IBody( me )
{
	m_me = me;
	m_overrideanimation = m_animation = ACT_INVALID;
}


//-----------------------------------------------------------------------------------------------------
// reset to initial state
void CDOTABody::Reset( void )
{
	m_overrideanimation = m_animation = ACT_INVALID;
}


//-----------------------------------------------------------------------------------------------------
// update internal state
void CDOTABody::Update( void )
{
	VPROF_BUDGET( "CDOTABody::Update", "DOTA::AI" );

	// check if current animation has finished
	// @TODO: Remove the IsTower() check if towers ever start actually having animations!
	if ( !m_me->IsTower() && m_me->IsSequenceFinished() && !m_me->SequenceLoops() )
	{
		// clear the activity BEFORE invoking the event, since the event
		// can cause the activity to be changed
		Activity finishedAnimation = m_animation;
		m_animation = ACT_INVALID;

		// inform bot that the animation is done
		GetBot()->OnAnimationActivityComplete( finishedAnimation );
	}
	
	// move the animation ahead in time	
	m_me->StudioFrameAdvance();
	m_me->DispatchAnimEvents( m_me );
	ManageOverrideAnimations();
}

//-----------------------------------------------------------------------------------------------------
// How fast should the animation speed up
// Only runs and attacks are sped up for now.
//-----------------------------------------------------------------------------------------------------
float CDOTABody::GetAnimationSpeed( Activity animation )
{
	float flBonus = 1.0f;
	
	if ( m_me->IsPhantom() )
		return flBonus;

	switch ( animation )
	{
		case ACT_DOTA_ATTACK: //Speed up the animation based on our attack speed
		case ACT_DOTA_ATTACK_EVENT: //Speed up the animation based on our attack speed
		{
			flBonus = m_me->GetHasteFactor(); 
			break;
		}
			
		case ACT_DOTA_RUN: //Speed up run animation by the unit's speed
		{
			float flGroundSpeed = m_me->GetSequenceGroundSpeed( m_me->GetSequence() );

			// In case of dumb animators
			if ( flGroundSpeed != 0.0f )
			{
				flBonus = m_me->GetIdealSpeed() / flGroundSpeed;
			}
			break;
		}
		default:
		{
			break;
		}
	}
	
	return flBonus;
}

//-----------------------------------------------------------------------------------------------------
/**
 * Begin an animation, return false if we cant do that right now.
 */
bool CDOTABody::StartAnimation( Activity animation, bool bForce )
{
	//Already have this animation set
	if ( !bForce && m_animation == animation )
		return true;

	int iSequence = m_me->SelectWeightedSequence( animation );

	if ( iSequence != ACT_INVALID )
	{
		m_animation = animation; 
	}
	else
	{
		iSequence = m_me->GetSequence();
	}

	bool bWatch = false; //Q_strstr( m_me->GetModelPtr()->name(), "good_range" ) ? true : false;
	if ( bWatch )
	{
		Msg("Starting seq %d at %2.3f\n", iSequence, gpGlobals->curtime );
	}

	m_me->SetSequence( iSequence );
	m_me->SetCycle( 0 );
	m_me->ResetSequenceInfo();

	m_me->SetPlaybackRate( GetAnimationSpeed( m_animation ) );

	return ( iSequence != ACT_INVALID );
}

//-----------------------------------------------------------------------------------------------------
// return currently animating activity
Activity CDOTABody::GetAnimation( void ) const
{
	return m_animation;
}


//-----------------------------------------------------------------------------------------------------
// return true if currently animating activity matches the given one
bool CDOTABody::IsAnimation( Activity anim ) const
{
	return anim == m_animation;
}


//-----------------------------------------------------------------------------------------------------
// width of bot's collision hull in XY plane
float CDOTABody::GetHullWidth( void ) const
{
	const Vector &size = m_me->WorldAlignSize();
	return size.x > size.y ? size.x : size.y;
}


//-----------------------------------------------------------------------------------------------------
// height of bot's current collision hull based on posture
float CDOTABody::GetHullHeight( void ) const
{
	return m_me->WorldAlignSize().z;
}


//-----------------------------------------------------------------------------------------------------
// height of bot's collision hull when standing
float CDOTABody::GetStandHullHeight( void ) const
{
	return m_me->WorldAlignSize().z;
}


//-----------------------------------------------------------------------------------------------------
// can't crouch
float CDOTABody::GetCrouchHullHeight( void ) const
{
	return GetStandHullHeight();
}


//-----------------------------------------------------------------------------------------------------
// return current collision hull minimums based on actual body posture
const Vector &CDOTABody::GetHullMins( void ) const
{
	return m_me->WorldAlignMins();
}


//-----------------------------------------------------------------------------------------------------
// return current collision hull maximums based on actual body posture
const Vector &CDOTABody::GetHullMaxs( void ) const
{
	return m_me->WorldAlignMaxs();
}


//-----------------------------------------------------------------------------------------------------
// return the bot's collision mask (hack until we get a general hull trace abstraction here or in the locomotion interface)
unsigned int CDOTABody::GetSolidMask( void ) const
{
	return MASK_NPCSOLID;
}

void CDOTABody::RestoreAnimation( void )
{
	StartAnimation( m_animation, true );
}

void CDOTABody::ManageOverrideAnimations( void )
{
	Activity newanim = (Activity)m_me->GetModifierManager()->GetModifier_Constant_First( MODIFIER_PROPERTY_OVERRIDE_ANIMATION );

	if ( newanim != ACT_INVALID )
	{
		if ( m_me->IsPlayingGesture( newanim ) == false )
		{
			m_overrideanimation = newanim;
			m_me->RestartGesture( newanim, true, true );
		}
	}
	else if ( m_overrideanimation != ACT_INVALID )
	{
		m_me->RemoveGesture( m_overrideanimation );
		m_overrideanimation = ACT_INVALID;
	}
}