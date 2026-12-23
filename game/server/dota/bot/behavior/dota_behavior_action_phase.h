// dota_behavior_at_cast_point.h
// In position to start casting an ability
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_ACTION_PHASE_H
#define DOTA_BEHAVIOR_ACTION_PHASE_H

#include "dota_npc_base.h"

class CDOTA_BaseNPC;

/**
 * In position to start casting an ability
 */
class CDOTABehaviorActionPhase : public Action< CDOTA_BaseNPC >
{
public:
	CDOTABehaviorActionPhase( bool bAttack );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );
	virtual void							OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction );

	virtual EventDesiredResult< CDOTA_BaseNPC > OnCommandApproach( CDOTA_BaseNPC *me, const Vector &pos, float range );
	virtual EventDesiredResult< CDOTA_BaseNPC > OnCommandApproach( CDOTA_BaseNPC *me, CBaseEntity *goal );
	virtual EventDesiredResult< CDOTA_BaseNPC > OnCommandAttack( CDOTA_BaseNPC *me, CBaseEntity *goal );

	virtual ActionResult< CDOTA_BaseNPC >	OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )	{ return Done(); }		// if something suspends me, it replaces me

	virtual const char *GetName( void ) const	{ return "ActionPhase"; }		// return name of this action

	void	OnCastPointEnd( CDOTA_BaseNPC *me );

private:
	CountdownTimer m_timer;
	CountdownTimer m_backSwingTimer;
	bool m_bAttackPhase;
	bool m_bAttackComplete;

	CDOTA_AttackRecord *m_pRecord;
};



#endif // DOTA_BEHAVIOR_ACTION_PHASE_H
