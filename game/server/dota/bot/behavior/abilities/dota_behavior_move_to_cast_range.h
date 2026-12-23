// dota_behavior_move_to_cast_range.h
// Move into range of a given position on which we want to cast an ability
// Michael Booth, July 2009

#ifndef DOTA_BEHAVIOR_MOVE_TO_CAST_POINT_H
#define DOTA_BEHAVIOR_MOVE_TO_CAST_POINT_H

#include "dota_path.h"

class CDOTA_BaseNPC;


/**
 * Move into range of a given position on which we want to cast an ability
 */
class CDOTABehaviorMoveToCastRange : public Action< CDOTA_BaseNPC >
{
public:
	CDOTABehaviorMoveToCastRange( const Vector &whereTo );

	virtual ActionResult< CDOTA_BaseNPC >	OnStart( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *priorAction );
	virtual ActionResult< CDOTA_BaseNPC >	Update( CDOTA_BaseNPC *me, float interval );
	virtual ActionResult< CDOTA_BaseNPC >	OnSuspend( CDOTA_BaseNPC *me, Action< CDOTA_BaseNPC > *interruptingAction );

	virtual const char *GetName( void ) const	{ return "MoveToCastRange"; }		// return name of this action

private:
	Vector m_where;
	CGridNavPath m_path;
};



#endif // DOTA_BEHAVIOR_MOVE_TO_CAST_POINT_H
