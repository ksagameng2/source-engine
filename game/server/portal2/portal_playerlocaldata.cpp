//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "portal_playerlocaldata.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define stick_surface_transition_delay .5f//extern ConVar stick_surface_transition_delay;

BEGIN_SEND_TABLE_NOBASE( CPortalPlayerLocalData, DT_PortalLocal )

// PORTAL
#if USE_SLOWTIME
	SendPropBool( SENDINFO(m_bSlowingTime) ),
	SendPropFloat( SENDINFO(m_flSlowTimeRemaining) ),
	SendPropFloat( SENDINFO(m_flSlowTimeMaximum) ),
#endif // USE_SLOWTIME
	SendPropBool( SENDINFO(m_bShowingViewFinder) ),

	SendPropFloat( SENDINFO(m_flAirControlSupressionTime) ),

	// FIXME: Obsolete!
	SendPropArray3( SENDINFO_ARRAY3(m_nLocatorEntityIndices), SendPropInt( SENDINFO_ARRAY(m_nLocatorEntityIndices) ) ),
	SendPropBool( SENDINFO(m_bPlacingPhoto) ),

// PAINT
	//SendPropArray( SendPropInt( SENDINFO_ARRAY( m_PaintPowerStates ) ), m_PaintPowerStates ),
	SendPropVector( SENDINFO( m_StickNormal ), 0, SPROP_NOSCALE  ),
	SendPropVector( SENDINFO( m_OldStickNormal ), 0, SPROP_NOSCALE  ),
	SendPropVector( SENDINFO( m_vPreUpdateVelocity ), 0, SPROP_NOSCALE  ),
	SendPropVector( SENDINFO( m_Up ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_vStickRotationAxis ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_StandHullMin ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_StandHullMax ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_DuckHullMin ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_DuckHullMax ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_CachedStandHullMinAttempt ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_CachedStandHullMaxAttempt ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_CachedDuckHullMinAttempt ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_CachedDuckHullMaxAttempt ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_vLocalUp ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_vEyeOffset ), 0, SPROP_NOSCALE ),
	SendPropQAngles( SENDINFO( m_qQuaternionPunch ), 0, SPROP_NOSCALE ),
	SendPropInt( SENDINFO( m_PaintedPowerType ) ),
	SendPropDataTable( SENDINFO_DT( m_PaintedPowerTimer ), &REFERENCE_SEND_TABLE(DT_CountdownTimer) ),
	SendPropFloat( SENDINFO( m_flCurrentStickTime ), 0, SPROP_NOSCALE ),
	SendPropFloat( SENDINFO( m_flAirInputScale ), 0, SPROP_NOSCALE ),
	SendPropInt( SENDINFO( m_nStickCameraState ) ),
	SendPropInt( SENDINFO( m_InAirState ) ),
	SendPropBool( SENDINFO( m_bDoneStickInterp ) ),
	SendPropBool( SENDINFO( m_bDoneCorrectPitch ) ),
	SendPropBool( SENDINFO( m_bJumpedThisFrame ) ),
	SendPropBool( SENDINFO( m_bBouncedThisFrame ) ),
	SendPropBool( SENDINFO( m_bDuckedInAir ) ),
	SendPropEHandle( SENDINFO( m_hTractorBeam ) ),
	SendPropBool( SENDINFO( m_bZoomedIn ) ),
	SendPropFloat( SENDINFO( m_fBouncedTime ) ),
	SendPropBool( SENDINFO( m_bPreventedCrouchJumpThisFrame ) )

END_SEND_TABLE()

BEGIN_SIMPLE_DATADESC( CPortalPlayerLocalData )

// PORTAL
#if USE_SLOWTIME
	DEFINE_FIELD( m_bSlowingTime, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flSlowTimeRemaining, FIELD_FLOAT ),
	DEFINE_FIELD( m_flSlowTimeMaximum, FIELD_FLOAT ),
#endif // USE_SLOWTIME
	DEFINE_FIELD( m_bShowingViewFinder, FIELD_BOOLEAN ),

	DEFINE_FIELD( m_flAirControlSupressionTime, FIELD_FLOAT ),

	// FIXME: Obsolete
	DEFINE_ARRAY( m_nLocatorEntityIndices, FIELD_INTEGER, 16 ),
	DEFINE_FIELD( m_bPlacingPhoto, FIELD_BOOLEAN ),

// PAINT
	DEFINE_FIELD( m_StickNormal, FIELD_VECTOR ),
	DEFINE_FIELD( m_OldStickNormal, FIELD_VECTOR ),
	DEFINE_FIELD( m_vPreUpdateVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( m_Up, FIELD_VECTOR ),
	DEFINE_FIELD( m_vStickRotationAxis, FIELD_VECTOR ),
	DEFINE_FIELD( m_StandHullMin, FIELD_VECTOR ),
	DEFINE_FIELD( m_StandHullMax, FIELD_VECTOR ),
	DEFINE_FIELD( m_DuckHullMin, FIELD_VECTOR ),
	DEFINE_FIELD( m_DuckHullMax, FIELD_VECTOR ),
	DEFINE_FIELD( m_CachedStandHullMinAttempt, FIELD_VECTOR ),
	DEFINE_FIELD( m_CachedStandHullMaxAttempt, FIELD_VECTOR ),
	DEFINE_FIELD( m_CachedDuckHullMinAttempt, FIELD_VECTOR ),
	DEFINE_FIELD( m_CachedDuckHullMaxAttempt, FIELD_VECTOR ),
	DEFINE_FIELD( m_vLocalUp, FIELD_VECTOR ),
	DEFINE_FIELD( m_vEyeOffset, FIELD_VECTOR ),
	DEFINE_FIELD( m_qQuaternionPunch, FIELD_VECTOR ),
	DEFINE_FIELD( m_PaintedPowerType, FIELD_INTEGER ),
	DEFINE_FIELD( m_flAirInputScale, FIELD_FLOAT ),
	DEFINE_FIELD( m_flCurrentStickTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_nStickCameraState, FIELD_INTEGER ),
	DEFINE_FIELD( m_InAirState, FIELD_INTEGER ),
	DEFINE_FIELD( m_bDoneStickInterp, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bDoneCorrectPitch, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bAttemptHullResize, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bJumpedThisFrame, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bBouncedThisFrame, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bDuckedInAir, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hTractorBeam, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bZoomedIn, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fBouncedTime, FIELD_TIME ),
	DEFINE_FIELD( m_bPreventedCrouchJumpThisFrame, FIELD_BOOLEAN )

END_DATADESC()

BEGIN_SEND_TABLE_NOBASE( PortalPlayerStatistics_t, DT_PortalPlayerStatistics )
	SendPropInt( SENDINFO( iNumPortalsPlaced ) ),
	SendPropInt( SENDINFO( iNumStepsTaken ) ),
	SendPropFloat( SENDINFO( fNumSecondsTaken ) ),
	SendPropFloat( SENDINFO( fDistanceTaken ) ),
END_SEND_TABLE()

BEGIN_SIMPLE_DATADESC( PortalPlayerStatistics_t )
	DEFINE_FIELD( iNumPortalsPlaced, FIELD_INTEGER ),
	DEFINE_FIELD( iNumStepsTaken, FIELD_INTEGER ),
	DEFINE_FIELD( fNumSecondsTaken, FIELD_FLOAT ),
	DEFINE_FIELD( fDistanceTaken, FIELD_FLOAT ),
END_DATADESC()

const Vector DEFAULT_SURFACE_NORMAL( 0.0f, 0.0f, 1.0f ); // Flat Ground

CPortalPlayerLocalData::CPortalPlayerLocalData()
{
	// PORTAL
#if USE_SLOWTIME
	m_bSlowingTime = false;
	m_flSlowTimeRemaining = 0.0f;
	m_flSlowTimeMaximum = 0.0f;
#endif // USE_SLOWTIME
	m_bShowingViewFinder = false;

	m_flAirControlSupressionTime = 0.0f;

	// FIXME: Obsolete!
	for ( int i = 0; i < 16; i++ )
	{
		m_nLocatorEntityIndices.GetForModify(i) = -1;
	}
	
	m_bPlacingPhoto = false;


	// PAINT
	for( unsigned i = 0; i < PAINT_POWER_TYPE_COUNT; ++i )
	{
		m_CachedPaintPowerChoiceResults[i].Initialize();
	}

	// No copy constructor provided for network vectors, so assignment must be used
	m_StickNormal = DEFAULT_SURFACE_NORMAL;
	m_OldStickNormal = DEFAULT_SURFACE_NORMAL;
	m_vPreUpdateVelocity = vec3_origin;
	m_Up = DEFAULT_SURFACE_NORMAL;
	m_vStickRotationAxis = Vector( 0, 0, 0 );

	m_StandHullMin = VEC_HULL_MIN;
	m_StandHullMax = VEC_HULL_MAX;
	m_DuckHullMin = VEC_DUCK_HULL_MIN;
	m_DuckHullMax = VEC_DUCK_HULL_MAX;
	m_CachedStandHullMinAttempt = VEC_HULL_MIN;
	m_CachedStandHullMaxAttempt = VEC_HULL_MAX;
	m_CachedDuckHullMinAttempt = VEC_DUCK_HULL_MIN;
	m_CachedDuckHullMaxAttempt = VEC_DUCK_HULL_MAX;
	m_bAttemptHullResize = false;

	m_vLocalUp = Vector( 0, 0, 1 );
	m_vEyeOffset = Vector( 0, 0, 0 );
	m_qQuaternionPunch = QAngle( 0, 0, 0 );

	m_PaintedPowerType = NO_POWER;
	m_PaintedPowerTimer.Invalidate();

	m_flAirInputScale = 1.0f;
	m_flCurrentStickTime = stick_surface_transition_delay;

	m_nStickCameraState = STICK_CAMERA_UPRIGHT;

	m_InAirState = ON_GROUND;
	m_bJumpedThisFrame = false;
	m_bBouncedThisFrame = false;

	m_bDoneStickInterp = true;
	m_bDoneCorrectPitch = true;

	m_bDuckedInAir = false;

	m_hTractorBeam = NULL;
	m_nTractorBeamCount = 0;
	m_bPreventedCrouchJumpThisFrame = false;
}
