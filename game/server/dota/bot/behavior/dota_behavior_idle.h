// dota_behavior_idle.h
// Standing around, doing nothing, looking for enemies to attack
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_IDLE_H
#define DOTA_BEHAVIOR_IDLE_H

#include "NextBot.h"

class CDOTA_BaseNPC;


// Standing around, doing nothing, looking for enemies to attack
class CDOTABehaviorIdle : public Action< CDOTA_BaseNPC >
{
public:
	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );
	virtual ActionResult< CDOTA_BaseNPC >	OnResume( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction );

	virtual EventDesiredResult< CDOTA_BaseNPC > OnCommandApproach( CDOTA_BaseNPC *me, const Vector &pos, float range );
	virtual EventDesiredResult< CDOTA_BaseNPC > OnCommandApproach( CDOTA_BaseNPC *me, CBaseEntity *goal );
	virtual EventDesiredResult< CDOTA_BaseNPC > OnCommandAttack( CDOTA_BaseNPC *me, CBaseEntity *goal );
	virtual EventDesiredResult< CDOTA_BaseNPC > OnCastAbilityOnPosition( CDOTA_BaseNPC *me, CDOTABaseAbility *ability, const Vector &pos );
	virtual EventDesiredResult< CDOTA_BaseNPC > OnCastAbilityOnTarget( CDOTA_BaseNPC *me, CDOTABaseAbility *ability, CBaseEntity *target );

	virtual const char *GetName( void ) const	{ return "Idle"; }		// return name of this action
	EventDesiredResult< CDOTA_BaseNPC > OnAnimationActivityComplete( CDOTA_BaseNPC *me, int activity );
private:

	int m_iNextUpdateFrame;
	bool m_bRestartIdle;
};



#endif // DOTA_BEHAVIOR_IDLE_H
