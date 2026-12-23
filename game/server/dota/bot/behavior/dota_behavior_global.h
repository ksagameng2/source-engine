// dota_behavior_global.h
// Top-level behavior to handle global events
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_GLOBAL_H
#define DOTA_BEHAVIOR_GLOBAL_H

class CDOTA_BaseNPC;


class CDOTABehavior : public Action< CDOTA_BaseNPC >
{
public:
	virtual Action< CDOTA_BaseNPC > *InitialContainedAction( CDOTA_BaseNPC *me );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );

	virtual EventDesiredResult< CDOTA_BaseNPC > OnKilled( CDOTA_BaseNPC *me, const CTakeDamageInfo &info );

	virtual const char *GetName( void ) const	{ return "Behavior"; }		// return name of this action
};


#endif // DOTA_BEHAVIOR_GLOBAL_H
