// dota_behavior_die.h
// Fall down and die
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_DIE_H
#define DOTA_BEHAVIOR_DIE_H

class CDOTA_BaseNPC;


class CDOTABehaviorDie : public Action< CDOTA_BaseNPC >
{
public:
	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );

	virtual EventDesiredResult< CDOTA_BaseNPC > OnAnimationActivityComplete( CDOTA_BaseNPC *me, int activity );

	virtual const char *GetName( void ) const	{ return "Die"; }		// return name of this action

private:
	CountdownTimer m_timer;
};


#endif // DOTA_BEHAVIOR_DIE_H
