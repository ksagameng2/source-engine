#ifndef _DEFINED_ASW_SENTRY_TOP_MACHINEGUN_H
#define _DEFINED_ASW_SENTRY_TOP_MACHINEGUN_H
#pragma once

#include "asw_sentry_top.h"

class CASW_Sentry_Top_Machinegun : public CASW_Sentry_Top
{
public:
	DECLARE_CLASS( CASW_Sentry_Top_Machinegun, CASW_Sentry_Top );
	// DECLARE_SERVERCLASS();
	DECLARE_DATADESC();


	// CASW_Sentry_Top_Machinegun();
	// virtual ~CASW_Sentry_Top_Machinegun();

	virtual void Fire();
};


#endif /* _DEFINED_ASW_SENTRY_TOP_H */