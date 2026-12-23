#ifndef _DEFINED_ASW_SENTRY_TOP_ICER_H
#define _DEFINED_ASW_SENTRY_TOP_ICER_H
#pragma once

#include "asw_sentry_top_flamer.h"

class CASW_Sentry_Top_Icer : public CASW_Sentry_Top_Flamer
{
public:
	DECLARE_CLASS( CASW_Sentry_Top_Icer, CASW_Sentry_Top_Flamer );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();


	CASW_Sentry_Top_Icer();
	// virtual ~CASW_Sentry_Top_Icer();

	/// This emits one frame's worth of fire; it works differently
	/// from the single-shot fire on other turret types.
	virtual void Fire();

	/// dq enemies that are already frozen
	virtual bool IsValidEnemy( CAI_BaseNPC *pNPC );

	virtual float GetSentryDamage();

	virtual ITraceFilter *GetVisibilityTraceFilter();

};


#endif /* _DEFINED_ASW_SENTRY_TOP_ICER_H */