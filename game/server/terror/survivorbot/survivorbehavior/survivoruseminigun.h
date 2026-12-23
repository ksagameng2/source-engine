//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=====================================================================================//

#ifndef _SURVIVOR_USE_MINIGUN_H_
#define _SURVIVOR_USE_MINIGUN_H_

#include "survivorbot/survivorbot.h"


//----------------------------------------------------------------------------------------------
/**
* Move to the given object, look at it, and +use it.
* This is a basic behavior that other behaviors derive from.
*/
class SurvivorUseMinigun : public SurvivorAction
{
public:
	SurvivorUseMinigun( CBaseEntity *object );
	virtual ~SurvivorUseMinigun() { }

	virtual SurvivorActionResult OnStart( SurvivorBot *me, SurvivorAction *priorAction );
	virtual SurvivorActionResult Update( SurvivorBot *me, float interval );
	virtual void OnEnd( SurvivorBot *me, SurvivorAction *nextAction );

	virtual SurvivorActionResult OnSuspend( SurvivorBot *me, SurvivorAction *interruptingAction );
	virtual SurvivorActionResult OnResume( SurvivorBot *me, SurvivorAction *interruptingAction );

	virtual SurvivorEventDesiredResult OnInjured( SurvivorBot *me, const CTakeDamageInfo &info );
	virtual SurvivorEventDesiredResult OnStuck( SurvivorBot *me );

	virtual const char *GetName( void ) const	{ return "SurvivorUseMinigun"; }

	virtual float GetUsePositionTolerance( SurvivorBot *me, CBaseEntity *object ) const;				// return max range where we can use the given object
	virtual const Vector &GetUsePoint( SurvivorBot *me, CBaseEntity *object ) const;		// return position on object where we can use it
	virtual const Vector &GetUseLookPoint( SurvivorBot *me, CBaseEntity *object ) const;	// return position ahead of the target that we should look at while orienting our head towards the minigun

	virtual bool ShouldGiveUp( SurvivorBot *me ) const;		// return true if circumstances have changed and we need to give up

	virtual void OnStartUse( SurvivorBot *me );				// (EXTEND) when we start using the object
	virtual bool IsUseStarted( SurvivorBot *me ) const;		// return true if we have started using the object
	virtual bool IsUseFinished( SurvivorBot *me ) const;	// return true when we have finished using the object

protected:
	EHANDLE m_object;					// object to use
	CountdownTimer m_useTimer;
	CountdownTimer m_giveUpTimer;
	mutable CountdownTimer m_unreachableTimer;
};

#endif // _SURVIVOR_USE_MINIGUN_H_
