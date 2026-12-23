// dota_behavior_ability_channel.h
// Ongoing, continuous effects of an ability that is currently active
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_ABILITY_CHANNEL_H
#define DOTA_BEHAVIOR_ABILITY_CHANNEL_H

class CDOTA_BaseNPC;


/**
 * Ongoing, continuous effects of an ability that is currently active
 */
class CDOTABehaviorAbilityChannel : public Action< CDOTA_BaseNPC >
{
public:
	CDOTABehaviorAbilityChannel( float flTime );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );
	virtual void							OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction );

	virtual ActionResult< CDOTA_BaseNPC >	OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )	{ return Done(); }		// if something suspends me, it replaces me

	virtual const char *GetName( void ) const	{ return "AbilityChannel"; }		// return name of this action

	bool BehaviorExecuted( void ) { return m_flAbilityChannelDuration > 0.0f; }

private:
	CountdownTimer m_timer;
	float m_flAbilityChannelDuration;

	void OnChannelEnd( CDOTA_BaseNPC *me );
};



#endif // DOTA_BEHAVIOR_ABILITY_CHANNEL_H
