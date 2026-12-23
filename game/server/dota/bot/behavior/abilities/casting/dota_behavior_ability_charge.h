// dota_behavior_ability_charge.h
// Effect of spell has begun, spell is building up power
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_ABILITY_CHARGE_H
#define DOTA_BEHAVIOR_ABILITY_CHARGE_H

class CDOTA_BaseNPC;


/**
 * Effect of spell has begun, spell is building up power
 */
class CDOTABehaviorAbilityCharge : public Action< CDOTA_BaseNPC >
{
public:
	CDOTABehaviorAbilityCharge( float flTime );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );
	virtual void							OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction );

	virtual ActionResult< CDOTA_BaseNPC >	OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )	{ return Done(); }		// if something suspends me, it replaces me

	virtual const char *GetName( void ) const	{ return "AbilityCharge"; }		// return name of this action

	bool BehaviorExecuted( void ) { return m_flAbilityChargeTime > 0.0f; }

	void	OnChargeEnd( CDOTA_BaseNPC *me );

private:
	CountdownTimer m_timer;

	float m_flAbilityChargeStartTime;
	float m_flAbilityChargeTime;
};



#endif // DOTA_BEHAVIOR_ABILITY_CHARGE_H
