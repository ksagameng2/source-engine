// dota_behavior_chase_to_cast_range.h
// Chase down an enemy until we're in range to cast our ability
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_CHASE_TO_CAST_RANGE_H
#define DOTA_BEHAVIOR_CHASE_TO_CAST_RANGE_H

#include "dota_path.h"

class CDOTA_BaseNPC;


//-----------------------------------------------------------------------------------------------------
class CDOTABehaviorChaseToCastRange : public Action< CDOTA_BaseNPC >
{
public:
	CDOTABehaviorChaseToCastRange( CBaseEntity *victim );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );
	virtual ActionResult< CDOTA_BaseNPC >	OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction );

	virtual EventDesiredResult< CDOTA_BaseNPC > OnContact( CDOTA_BaseNPC *me, CBaseEntity *other, CGameTrace *result );

	virtual const char *GetName( void ) const	{ return "ChaseToCastRange"; }		// return name of this action

private:
	CHandle< CBaseEntity > m_victim;
	CGridNavPath m_path;
	CountdownTimer m_repathTimer;
};


#endif // DOTA_BEHAVIOR_CHASE_TO_CAST_RANGE_H
