#ifndef _DEFINED_ASW_SENTRY_TOP_FLAMER_H
#define _DEFINED_ASW_SENTRY_TOP_FLAMER_H
#pragma once

#include "asw_sentry_top.h"

class CASW_Sentry_Top_Flamer : public CASW_Sentry_Top
{
public:
	DECLARE_CLASS( CASW_Sentry_Top_Flamer, CASW_Sentry_Top );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();


	CASW_Sentry_Top_Flamer();
	// virtual ~CASW_Sentry_Top_Machinegun();
	virtual void Precache( void );

	/// Override this because flamer-style turrets don't have discrete fire,
	/// but rather start and stop firing continuously.
	virtual void CheckFiring();

	/// This emits one frame's worth of fire; it works differently
	/// from the single-shot fire on other turret types.
	virtual void Fire();

	/// flamer turrets are on/off with their firing.
	virtual void StartFiring();
	virtual void StopFiring();
	/// True iff currently firing this frame.
	inline bool IsFiring() { return m_bFiring; };

	virtual float GetSentryDamage();

	virtual ITraceFilter *GetVisibilityTraceFilter();

protected:
	CNetworkVar(bool, m_bFiring);
	CNetworkVar(float, m_flPitchHack); // just for a second to deal with stairs until I get proper pitch gimballing on base class

	float m_flLastFireTime;
};


#endif /* _DEFINED_ASW_SENTRY_TOP_FLAMER_H */