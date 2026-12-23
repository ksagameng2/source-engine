#ifndef _INCLUDED_ASW_RUNNER_H
#define _INCLUDED_ASW_RUNNER_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien.h"
#include "ai_blended_movement.h"
#include "util_shared.h"
#include "ai_speech.h"


class CASW_Runner : public CAI_ExpresserHostWithData<CASW_BlendedAlien, CAI_Expresser>
{
public:

	DECLARE_CLASS( CASW_Runner, CAI_ExpresserHostWithData  );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void		Spawn();
	virtual void		Precache();

	virtual float		MaxYawSpeed( void );

	virtual Class_T		Classify( void ) { return (Class_T) CLASS_ASW_RUNNER; }

	virtual int			SelectDeadSchedule();
	virtual void		BuildScheduleTestBits();

	virtual bool		FCanCheckAttacks();

	virtual bool		CanStartBurrowed() { return true; }

	virtual void PainSound( const CTakeDamageInfo &info );
	virtual void DeathSound( const CTakeDamageInfo &info );
	virtual void AttackSound();

private:

protected:
	DEFINE_CUSTOM_AI;
};

#endif	//_INCLUDED_ASW_RUNNER_H
