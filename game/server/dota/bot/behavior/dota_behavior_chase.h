// dota_behavior_chase.h
// Chase down an enemy until we're in attack range
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_CHASE_H
#define DOTA_BEHAVIOR_CHASE_H

#include "dota_path.h"

class CDOTA_BaseNPC;


//-----------------------------------------------------------------------------------------------------
class CDOTABehaviorChase : public Action< CDOTA_BaseNPC >
{
public:
	enum ChaseType { CHASE_IF_IN_ACQUISITION_RANGE, CHASE_FOREVER };
	CDOTABehaviorChase( ChaseType type, bool bAttack = true );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual void							OnEnd( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *nextAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );

	virtual EventDesiredResult< CDOTA_BaseNPC > OnContact( CDOTA_BaseNPC *me, CBaseEntity *other, CGameTrace *result );

	virtual const char *GetName( void ) const	{ return "Chase"; }		// return name of this action

private:
	ChaseType m_type;
	bool m_bAttack;
	CHandle< CDOTA_BaseNPC > m_victim;
	CGridNavPath m_path;
	CountdownTimer m_repathTimer;
	CountdownTimer m_reStuckTimer;
};


#endif // DOTA_BEHAVIOR_CHASE_H
