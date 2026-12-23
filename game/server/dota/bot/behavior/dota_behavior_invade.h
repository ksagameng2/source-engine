// dota_behavior_invade.h
// Relentlessly move toward the enemy's base by following waypoints
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_INVADE_H
#define DOTA_BEHAVIOR_INVADE_H

#include "dota_path.h"

class CDOTA_BaseNPC;

/**
 * Follow path_corners toward the enemy base
 */
class CDOTABehaviorInvade : public Action< CDOTA_BaseNPC >
{
public:
	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );

	virtual ActionResult< CDOTA_BaseNPC >	OnResume( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction );

	virtual EventDesiredResult< CDOTA_BaseNPC > OnContact( CDOTA_BaseNPC *me, CBaseEntity *other, CGameTrace *result );

	virtual const char *GetName( void ) const	{ return "Invade"; }		// return name of this action

private:
	CHandle< CBaseEntity > m_goalEntity;
	CHandle< CBaseEntity > m_nextGoalEntity;
	Vector m_towardGoal;
	CGridNavPath m_path;
	CountdownTimer m_repathTimer;
	CountdownTimer m_initialPathDelay;
};


#endif // DOTA_BEHAVIOR_INVADE_H
