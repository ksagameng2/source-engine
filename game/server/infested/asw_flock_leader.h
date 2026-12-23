#ifndef _INCLUDED_ASW_RUNNER_H
#define _INCLUDED_ASW_RUNNER_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien.h"
#include "ai_blended_movement.h"
#include "util_shared.h"
#include "ai_speech.h"

class CASW_Flock_Leader : public CAI_ExpresserHostWithData<CASW_BlendedAlien, CAI_Expresser>
{
public:

	DECLARE_CLASS( CASW_Flock_Leader, CAI_ExpresserHostWithData  );
	//DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void		Spawn();
	virtual void		Precache();
	virtual void		PrescheduleThink();

	virtual float		MaxYawSpeed( void );

	virtual Class_T		Classify( void ) { return (Class_T) CLASS_ASW_RUNNER; }

	virtual int			SelectDeadSchedule();
	virtual void		BuildScheduleTestBits();

	virtual bool		FCanCheckAttacks();
	virtual void		HandleAnimEvent( animevent_t *pEvent );

	virtual bool		CanStartBurrowed() { return true; }

	virtual void PainSound( const CTakeDamageInfo &info );
	virtual void DeathSound( const CTakeDamageInfo &info );
	virtual void AttackSound();

	CASW_Flock_Leader_State GetFlockLeaderState();

	void OnAllFlockMembersKilled();

private:

protected:
	DEFINE_CUSTOM_AI;
};

#endif	//_INCLUDED_ASW_RUNNER_H
