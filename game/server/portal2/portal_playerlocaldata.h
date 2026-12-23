//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef PORTAL_PLAYERLOCALDATA_H
#define PORTAL_PLAYERLOCALDATA_H
#ifdef _WIN32
#pragma once
#endif

#include "networkvar.h"
#include "paint_power_user.h"
#include "trigger_tractorbeam.h"
#include "portal_player_shared.h"

//-----------------------------------------------------------------------------
// Purpose: Player specific data for HL2 ( sent only to local player, too )
//-----------------------------------------------------------------------------
class CPortalPlayerLocalData
{
public:
	// Save/restore
	DECLARE_SIMPLE_DATADESC();
	DECLARE_CLASS_NOBASE( CPortalPlayerLocalData );
	DECLARE_EMBEDDED_NETWORKVAR();

	CPortalPlayerLocalData();

	// PORTAL
#if USE_SLOWTIME
	CNetworkVar( bool, m_bSlowingTime );
	CNetworkVar( float, m_flSlowTimeRemaining );
	CNetworkVar( float, m_flSlowTimeMaximum );
#endif // USE_SLOWTIME
	CNetworkVar( bool, m_bShowingViewFinder );

	CNetworkVar( float, m_flAirControlSupressionTime );

	// FIXME: Obsolete!
	CNetworkArray( int, m_nLocatorEntityIndices, 16 );
	CNetworkVar( bool, m_bPlacingPhoto );

	// PAINT
	CachedPaintPowerChoiceResult m_CachedPaintPowerChoiceResults[PAINT_POWER_TYPE_COUNT];
	CNetworkVector( m_StickNormal );
	CNetworkVector( m_OldStickNormal );
	CNetworkVector( m_vPreUpdateVelocity );
	CNetworkVector( m_Up );
	CNetworkVector( m_vStickRotationAxis );
	CNetworkVector( m_StandHullMin );
	CNetworkVector( m_StandHullMax );
	CNetworkVector( m_DuckHullMin );
	CNetworkVector( m_DuckHullMax );
	CNetworkVector( m_CachedStandHullMinAttempt );
	CNetworkVector( m_CachedStandHullMaxAttempt );
	CNetworkVector( m_CachedDuckHullMinAttempt );
	CNetworkVector( m_CachedDuckHullMaxAttempt );
	CNetworkVector( m_vLocalUp );
	CNetworkVector( m_vEyeOffset );
	CNetworkQAngle( m_qQuaternionPunch );
	CNetworkVar( PaintPowerType, m_PaintedPowerType );
	CNetworkVarEmbedded( CountdownTimer, m_PaintedPowerTimer );
	CNetworkVar( float, m_flAirInputScale );
	CNetworkVar( float, m_flCurrentStickTime );
	CNetworkVar( StickCameraState, m_nStickCameraState );
	CNetworkVar( InAirState, m_InAirState );
	CNetworkVar( bool, m_bDoneStickInterp );
	CNetworkVar( bool, m_bDoneCorrectPitch );
	CNetworkVar( bool, m_bAttemptHullResize );
	CNetworkVar( bool, m_bJumpedThisFrame );
	CNetworkVar( bool, m_bBouncedThisFrame );
	CNetworkVar( bool, m_bDuckedInAir );
	CNetworkHandle( CTrigger_TractorBeam, m_hTractorBeam );
	int m_nTractorBeamCount;
	CNetworkVar( bool, m_bZoomedIn );
	CNetworkVar( float, m_fBouncedTime );
	CNetworkVar( bool, m_bPreventedCrouchJumpThisFrame );
};

EXTERN_SEND_TABLE(DT_PortalLocal);
EXTERN_SEND_TABLE(DT_PortalPlayerStatistics);

#endif // PORTAL_PLAYERLOCALDATA_H
