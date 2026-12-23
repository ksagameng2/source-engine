#ifndef _INCLUDED_ASW_DRONE_H
#define _INCLUDED_ASW_DRONE_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien.h"
#include "ai_blended_movement.h"
#include "util_shared.h"
#include "ai_speech.h"

class CASW_Drone : public CAI_ExpresserHostWithData<CASW_BlendedAlien, CAI_Expresser>
{
public:

	DECLARE_CLASS( CASW_Drone, CAI_ExpresserHostWithData  );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void		Spawn();
	virtual void		Precache();

	virtual float		MaxYawSpeed( void );
	virtual float		GetMovementSpeedModifier();
	virtual float		GetIdealAccel() const;
	virtual bool		ModifyAutoMovement( Vector &vecNewPos );
	virtual bool		CanBePushedAway();
	virtual bool		ShouldMoveSlow() const;

	virtual void		Event_Killed( const CTakeDamageInfo &info );

	virtual void		PainSound( const CTakeDamageInfo &info );
	virtual void		DeathSound( const CTakeDamageInfo &info );

	virtual Class_T		Classify( void ) { return (Class_T) CLASS_ASW_DRONE; }

	virtual int			SelectDeadSchedule();
	virtual void		BuildScheduleTestBits();
	virtual Activity	NPC_TranslateActivity( Activity eNewActivity );


	virtual bool		FCanCheckAttacks();
	virtual void		HandleAnimEvent( animevent_t *pEvent );

	virtual bool		CanStartBurrowed() { return true; }

	virtual void AlertSound();

private:

protected:
	DEFINE_CUSTOM_AI;
};

#endif	//_INCLUDED_ASW_DRONE_H
