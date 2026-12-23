#ifndef _INCLUDED_ASW_SHIELD_BUG_H
#define _INCLUDED_ASW_SHIELD_BUG_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien.h"
#include "ai_blended_movement.h"
#include "util_shared.h"
#include "ai_speech.h"


class CASW_Shield_Bug : public CAI_ExpresserHostWithData<CASW_BlendedAlien, CAI_Expresser>
{
public:
	DECLARE_CLASS( CASW_Shield_Bug, CAI_ExpresserHostWithData  );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void		Spawn();
	virtual void		Precache();

	virtual float		MaxYawSpeed( void );

	virtual Class_T		Classify( void ) { return ( Class_T )CLASS_ASW_SHIELDBUG; }

	virtual int			SelectDeadSchedule();
	virtual void		BuildScheduleTestBits();

	virtual bool		CurrentWeaponLOSCondition(const Vector &targetPos, bool bSetConditions) { return true; }
	virtual void		HandleAnimEvent( animevent_t *pEvent );

	virtual int			OnTakeDamage_Alive( const CTakeDamageInfo &info );

private:
	CUtlSymbol			m_ShieldParam;

protected:
	DEFINE_CUSTOM_AI;
};

#endif	//_INCLUDED_ASW_SHIELD_BUG_H
