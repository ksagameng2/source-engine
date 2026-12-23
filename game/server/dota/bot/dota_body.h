// dota_body.h
// Simple NextBot body interface for DOTA units
// Michael Booth, July 2009

#ifndef DOTA_BODY_H
#define DOTA_BODY_H

#include "NextBot/NextBotBodyInterface.h"
#include "dota_animation.h"

class CDOTA_BaseNPC;

//----------------------------------------------------------------------------
class CDOTABody : public IBody
{
public:
	CDOTABody( CDOTA_BaseNPC *me );

	virtual void Reset( void );											// reset to initial state
	virtual void Update( void );										// update internal state

	/**
	 * Begin an animation activity, return false if we cant do that right now.
	 */
//	virtual bool StartActivity( Activity act, unsigned int flags = 0 );


	void	ManageOverrideAnimations( void );
	bool	StartAnimation( Activity animation, bool bForce = false );

	Activity GetAnimation( void ) const;
	bool	IsAnimation( Activity animation ) const;

	//virtual Activity GetActivity( void ) const;							// return currently animating activity
	//virtual bool IsActivity( Activity act ) const;						// return true if currently animating activity matches the given one

	virtual float GetHullWidth( void ) const;							// width of bot's collision hull in XY plane
	virtual float GetHullHeight( void ) const;							// height of bot's current collision hull based on posture
	virtual float GetStandHullHeight( void ) const;						// height of bot's collision hull when standing
	virtual float GetCrouchHullHeight( void ) const;					// height of bot's collision hull when crouched
	virtual const Vector &GetHullMins( void ) const;					// return current collision hull minimums based on actual body posture
	virtual const Vector &GetHullMaxs( void ) const;					// return current collision hull maximums based on actual body posture

	virtual unsigned int GetSolidMask( void ) const;					// return the bot's collision mask (hack until we get a general hull trace abstraction here or in the locomotion interface)

	float GetAnimationSpeed( Activity animation );

	void RestoreAnimation( void );

private:
	CDOTA_BaseNPC *m_me;
	Activity m_animation;
	Activity m_overrideanimation;
};


#endif // DOTA_BODY_H
