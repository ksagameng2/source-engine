// dota_behavior_move_to.h
// Move to a given position
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_MOVE_TO_H
#define DOTA_BEHAVIOR_MOVE_TO_H

#include "dota_path.h"

class CDOTA_BaseNPC;


/**
 * Move to a position
 */
class CDOTABehaviorMoveTo : public Action< CDOTA_BaseNPC >
{
public:
	CDOTABehaviorMoveTo( const Vector &whereTo );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual void							OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );
	virtual ActionResult< CDOTA_BaseNPC >	OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction )	{ return Done(); }		// if something suspends me, it replaces me

	virtual EventDesiredResult< CDOTA_BaseNPC > OnContact( CDOTA_BaseNPC *me, CBaseEntity *other, CGameTrace *result );

	virtual const char *GetName( void ) const	{ return "MoveTo"; }		// return name of this action

private:
	Vector m_where;
	CountdownTimer m_reStuckTimer;
	CGridNavPath m_path;
};



#endif // DOTA_BEHAVIOR_MOVE_TO_H
