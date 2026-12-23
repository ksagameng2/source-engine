#ifndef _DEFINED_ASW_SENTRY_TOP_SHOTGUN_H
#define _DEFINED_ASW_SENTRY_TOP_SHOTGUN_H
#pragma once

#include "asw_sentry_top.h"

class CASW_Sentry_Top_Shotgun : public CASW_Sentry_Top
{
public:
	DECLARE_CLASS( CASW_Sentry_Top_Shotgun, CASW_Sentry_Top );
	// DECLARE_SERVERCLASS();
	DECLARE_DATADESC();


	CASW_Sentry_Top_Shotgun();
	// virtual ~CASW_Sentry_Top_Machinegun();
	virtual void Precache( void );

	virtual void Fire();
	virtual float GetSentryDamage();
};


#endif /* _DEFINED_ASW_SENTRY_TOP_SHOTGUN_H */