//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef C_PORTAL_PLAYERLOCALDATA_H
#define C_PORTAL_PLAYERLOCALDATA_H
#ifdef _WIN32
#pragma once
#endif

#include "dt_recv.h"
#include "portal_player_shared.h"
#include "c_trigger_tractorbeam.h"

EXTERN_RECV_TABLE( DT_PortalLocal );
EXTERN_RECV_TABLE( DT_PortalPlayerStatistics );

class C_PortalPlayerLocalData
{
public:
	DECLARE_PREDICTABLE();
	DECLARE_CLASS_NOBASE( C_PortalPlayerLocalData );
	DECLARE_EMBEDDED_NETWORKVAR();

	C_PortalPlayerLocalData();

	// PORTAL
#if USE_SLOWTIME
	bool	m_bSlowingTime;
	float	m_flSlowTimeRemaining;
	float	m_flSlowTimeMaximum;
#endif // USE_SLOWTIME
	bool	m_bShowingViewFinder;

	float	m_flAirControlSupressionTime;

	// FIXME: Obsolete!
	int		m_nLocatorEntityIndices[16];
	bool	m_bPlacingPhoto;


	// PAINT
	CachedPaintPowerChoiceResult m_CachedPaintPowerChoiceResults[PAINT_POWER_TYPE_COUNT];
	Vector m_StickNormal;
	Vector m_OldStickNormal;
	Vector m_vPreUpdateVelocity;
	Vector m_Up;
	Vector m_vStickRotationAxis;
	Vector m_StandHullMin;
	Vector m_StandHullMax;
	Vector m_DuckHullMin;
	Vector m_DuckHullMax;
	Vector m_CachedStandHullMinAttempt;
	Vector m_CachedStandHullMaxAttempt;
	Vector m_CachedDuckHullMinAttempt;
	Vector m_CachedDuckHullMaxAttempt;
	Vector m_vLocalUp;
	Vector m_vEyeOffset;
	QAngle m_qQuaternionPunch;
	PaintPowerType m_PaintedPowerType;
	CountdownTimer m_PaintedPowerTimer;
	float m_flAirInputScale;
	float m_flCurrentStickTime;
	StickCameraState m_nStickCameraState;
	InAirState m_InAirState;
	bool m_bDoneStickInterp;
	bool m_bDoneCorrectPitch;
	bool m_bAttemptHullResize;
	bool m_bJumpedThisFrame;
	bool m_bBouncedThisFrame;
	bool m_bDuckedInAir;
	CHandle< C_Trigger_TractorBeam > m_hTractorBeam;
	int m_nTractorBeamCount;
	bool m_bZoomedIn;
	float m_fBouncedTime;
	bool m_bPreventedCrouchJumpThisFrame;
};


#endif	// C_PORTAL_PLAYERLOCALDATA_H
