// dota_behavior_ability.h
// Abilty casting behavior, contains sub-actions for each step of casting
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_ABILITY_H
#define DOTA_BEHAVIOR_ABILITY_H

#include "dota_base_ability.h"

class CDOTA_BaseNPC;

/**
 * Abilty casting behavior, contains sub-actions for each step of casting.
 * This was done to provide a single location the sub-states could refer
 * to for the ability data (which ability, what target, etc).
 */
class CDOTABehaviorAbility : public Action< CDOTA_BaseNPC >
{
public:
	CDOTABehaviorAbility( const Vector &whereTo );
	CDOTABehaviorAbility( CBaseEntity *who );

	virtual Action< CDOTA_BaseNPC > *InitialContainedAction( CDOTA_BaseNPC *me );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );
	virtual void							OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction );

	virtual ActionResult< CDOTA_BaseNPC >	OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )	{ return Done(); }		// if something suspends me, it replaces me

	virtual const char *GetName( void ) const	{ return "Ability"; }		// return name of this action

	const Vector &GetTargetPosition( void ) const	{ return m_where; }
	CBaseEntity *GetTarget( void ) const			{ return m_who; }
	bool IsTargetingEntity( void ) const			{ return m_isEntityTarget; }

private:
	Vector m_where;
	EHANDLE m_who;
	bool m_isEntityTarget;			// needed in case the EHANDLE goes NULL to differentiate between position and entity targeting
};

#endif // DOTA_BEHAVIOR_ABILITY_H
