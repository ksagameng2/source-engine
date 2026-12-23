#ifndef _DEFINED_ASW_SENTRY_TOP_CANNON_H
#define _DEFINED_ASW_SENTRY_TOP_CANNON_H
#pragma once

#include "asw_sentry_top.h"

class CASW_Sentry_Top_Rocket : public CASW_Sentry_Top
{
public:
	DECLARE_CLASS( CASW_Sentry_Top_Rocket, CASW_Sentry_Top );
	// DECLARE_SERVERCLASS();
	DECLARE_DATADESC();


	// CASW_Sentry_Top_Machinegun();
	// virtual ~CASW_Sentry_Top_Machinegun();

	virtual void Fire();
	virtual void Precache(); 
	virtual float GetSentryDamage();
};


#endif /* _DEFINED_ASW_SENTRY_TOP_H */