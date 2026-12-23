#ifndef _INCLUDED_ASW_BOOMER_MINI_H
#define _INCLUDED_ASW_BOOMER_MINI_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien.h"
#include "ai_blended_movement.h"
#include "util_shared.h"
#include "ai_speech.h"


class CASW_Boomer_Mini : public CAI_ExpresserHostWithData<CASW_BlendedAlien, CAI_Expresser>
{
public:

	DECLARE_CLASS( CASW_Boomer_Mini, CAI_ExpresserHostWithData  );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void		Spawn();
	virtual void		Precache();

	virtual float		MaxYawSpeed( void );

	virtual Class_T		Classify( void ) { return (Class_T) CLASS_ASW_BOOMERMINI; }

	virtual int			SelectDeadSchedule();
	virtual void		BuildScheduleTestBits();

	virtual bool		CurrentWeaponLOSCondition(const Vector &targetPos, bool bSetConditions) { return true; }
	virtual void		HandleAnimEvent( animevent_t *pEvent );

	virtual void		Event_Killed( const CTakeDamageInfo &info );
	virtual bool		ShouldGib( const CTakeDamageInfo &info ) { return true; }
	virtual bool		CorpseGib( const CTakeDamageInfo &info );

private:

protected:
	DEFINE_CUSTOM_AI;

};

#endif	// _INCLUDED_ASW_BOOMER_MINI_H
