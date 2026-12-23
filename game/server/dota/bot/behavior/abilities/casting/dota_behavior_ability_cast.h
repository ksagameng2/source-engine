// dota_behavior_ability_cast.h
// Doing the hand-waving invokation of the spell. At the end of this action, the actual ability effects are applied.
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_ABILITY_CAST_H
#define DOTA_BEHAVIOR_ABILITY_CAST_H

class CDOTA_BaseNPC;


/**
 * Doing the hand-waving invokation of the spell. At the end of this action, the actual ability effects are applied.
 */
class CDOTABehaviorAbilityCast : public Action< CDOTA_BaseNPC >
{
public:
	CDOTABehaviorAbilityCast( float flTime );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );
	virtual void							OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction );

	virtual ActionResult< CDOTA_BaseNPC >	OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )	{ return Done(); }		// if something suspends me, it replaces me

	virtual const char *GetName( void ) const	{ return "AbilityCast"; }		// return name of this action

	bool BehaviorExecuted( void ) { return m_flAbilityCastTime > 0.0f; }
	void OnCastTimeEnds( CDOTA_BaseNPC *me );

private:
	CountdownTimer m_timer;
	float m_flAbilityCastTime;
};



#endif // DOTA_BEHAVIOR_ABILITY_CAST_H
