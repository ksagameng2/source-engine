// dota_locomotor.h
// NextBot locomotor for DOTA units
// Michael Booth, July 2009

#ifndef DOTA_LOCOMOTOR_H
#define DOTA_LOCOMOTOR_H

#include "NextBotLocomotionInterface.h"

class CDOTA_BaseNPC;


//----------------------------------------------------------------------------
class CDOTALocomotor : public ILocomotion
{
public:
	DECLARE_CLASS( CDOTALocomotor, ILocomotion );

	CDOTALocomotor( CDOTA_BaseNPC *unit );

	virtual void Update( void );

	virtual void Approach( const Vector &goalPos, float goalWeight = 1.0f );	// (EXTEND) move directly towards the given position

	virtual float GetRunSpeed( void ) const;			// get maximum running speed
	virtual float GetWalkSpeed( void ) const;			// get maximum walking speed
	virtual float GetDesiredSpeed( void ) const;		// returns the current desired speed

	virtual float GetStepHeight( void ) const;				// if delta Z is greater than this, we have to jump to get up
	virtual float GetMaxJumpHeight( void ) const;			// return maximum height of a jump
	virtual float GetDeathDropHeight( void ) const;			// distance at which we will die if we fall

	virtual bool IsAbleToJumpAcrossGaps( void ) const;		// return true if this bot can jump across gaps in its path
	virtual bool IsAbleToClimb( void ) const;				// return true if this bot can climb arbitrary geometry it encounters

	virtual bool IsOnGround( void ) const;					// return true if standing on something
	virtual CBaseEntity *GetGround( void ) const;			// return the current ground entity or NULL if not on the ground
	virtual const Vector &GetGroundNormal( void ) const;	// surface normal of the ground we are in contact with

	virtual void FaceTowards( const Vector &target );		// rotate body to face towards "target"
	bool	IsFacingLocation( const Vector &target );

	virtual const Vector &GetFeet( void ) const;			// return position of "feet" - the driving point where the bot contacts the ground
	virtual const Vector &GetVelocity( void ) const;		// return current world space velocity

	virtual bool IsStuck( void ) const;				// return true if bot is stuck 
	virtual float GetStuckDuration( void ) const;	// return how long we've been stuck
	virtual void ClearStuckStatus( const char *reason = "" );	// reset stuck status to un-stuck

	virtual void SetMass( float mass );						// set mass of unit - how strongly gravity affects it
	virtual float GetMass( void ) const;					// get mass of unit - how strongly gravity affects it

	bool IsMovementStunned( void ) const;
	void ClearMovementStun( void );

protected:
	virtual void StuckMonitor( void );

private:
	CDOTA_BaseNPC *m_unit;
	IntervalTimer m_stuckTimer;
	CountdownTimer m_stillStuckTimer;
	CountdownTimer m_movementStunTimer;
	bool m_bMovedThisFrame;

	enum 
	{ 
		NO_APPROACH, APPROACH_HINDERED, APPROACH_SUCCESSFUL 
	}
	m_approachAttempt;

	bool m_isOnGround;
	float m_mass;
	void UpdateGroundCollision( void );
};

inline void CDOTALocomotor::SetMass( float mass )
{
	m_mass = mass;
}

inline float CDOTALocomotor::GetMass( void ) const
{
	return m_mass;
}

inline float CDOTALocomotor::GetStepHeight( void ) const
{
	return 15.0f;
}

inline float CDOTALocomotor::GetMaxJumpHeight( void ) const
{
	return 50.0f;
}

inline float CDOTALocomotor::GetDeathDropHeight( void ) const
{
	return 1000.0f;
}

inline bool CDOTALocomotor::IsAbleToJumpAcrossGaps( void ) const
{
	return false;
}

inline bool CDOTALocomotor::IsAbleToClimb( void ) const
{
	return false;
}

inline bool CDOTALocomotor::IsMovementStunned( void ) const
{
	return !m_movementStunTimer.IsElapsed();
}

inline void CDOTALocomotor::ClearMovementStun( void )
{
	m_movementStunTimer.Invalidate();
}

#endif // DOTA_LOCOMOTOR_H