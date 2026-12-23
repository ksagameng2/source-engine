// dota_behavior_attack.h
// Actually attack an in-range enemy
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_ATTACK_H
#define DOTA_BEHAVIOR_ATTACK_H

#include "dota_npc_base.h"

class CDOTA_BaseNPC;

class CDOTABehaviorAttack : public Action< CDOTA_BaseNPC >
{
public:
	CDOTABehaviorAttack( CDOTA_BaseNPC *victim, CDOTA_AttackRecord *record );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual void							OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );
	virtual ActionResult< CDOTA_BaseNPC >	OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction );	// if something suspends me, it replaces me

	virtual const char *GetName( void ) const	{ return "Attack"; }		// return name of this action

private:
	CHandle< CDOTA_BaseNPC > m_victim;
	CDOTA_AttackRecord *m_pRecord;
	CountdownTimer m_backSwingTimer;
};


#endif // DOTA_BEHAVIOR_ATTACK_H
