//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//
#include "cbase.h"
#include "c_portal_playerlocaldata.h"
#include "dt_recv.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define stick_surface_transition_delay	.5f//extern ConVar stick_surface_transition_delay;

BEGIN_RECV_TABLE_NOBASE( C_PortalPlayerLocalData, DT_PortalLocal )

// PORTAL
#if USE_SLOWTIME
	RecvPropBool( RECVINFO(m_bSlowingTime) ),
	RecvPropFloat( RECVINFO(m_flSlowTimeRemaining) ),
	RecvPropFloat( RECVINFO(m_flSlowTimeMaximum) ),
#endif // USE_SLOWTIME
	RecvPropBool( RECVINFO(m_bShowingViewFinder) ),

	RecvPropFloat( RECVINFO(m_flAirControlSupressionTime) ),

	// FIXME: Obsolete
	RecvPropArray3( RECVINFO_ARRAY(m_nLocatorEntityIndices), RecvPropInt( RECVINFO( m_nLocatorEntityIndices[0] ) ) ),
	RecvPropBool( RECVINFO(m_bPlacingPhoto) ),

// PAINT
	//RecvPropArray( RecvPropInt( RECVINFO_ARRAY( m_PaintPowerStates ) ), m_PaintPowerStates ),
	RecvPropVector( RECVINFO( m_StickNormal ) ),
	RecvPropVector( RECVINFO( m_OldStickNormal ) ),
	RecvPropVector( RECVINFO( m_vPreUpdateVelocity ) ),
	RecvPropVector( RECVINFO( m_Up ) ),
	RecvPropVector( RECVINFO( m_vStickRotationAxis ) ),
	RecvPropVector( RECVINFO( m_StandHullMin ) ),
	RecvPropVector( RECVINFO( m_StandHullMax ) ),
	RecvPropVector( RECVINFO( m_DuckHullMin ) ),
	RecvPropVector( RECVINFO( m_DuckHullMax ) ),
	RecvPropVector( RECVINFO( m_CachedStandHullMinAttempt ) ),
	RecvPropVector( RECVINFO( m_CachedStandHullMaxAttempt ) ),
	RecvPropVector( RECVINFO( m_CachedDuckHullMinAttempt ) ),
	RecvPropVector( RECVINFO( m_CachedDuckHullMaxAttempt ) ),
	RecvPropVector( RECVINFO( m_vLocalUp ) ),
	RecvPropVector( RECVINFO( m_vEyeOffset ) ),
	RecvPropQAngles( RECVINFO( m_qQuaternionPunch ) ),
	RecvPropInt( RECVINFO( m_PaintedPowerType ) ),
	RecvPropDataTable( RECVINFO_DT( m_PaintedPowerTimer ), 0, &REFERENCE_RECV_TABLE(DT_CountdownTimer) ),
	RecvPropFloat( RECVINFO( m_flCurrentStickTime ) ),
	RecvPropFloat( RECVINFO( m_flAirInputScale ) ),
	RecvPropInt( RECVINFO( m_nStickCameraState ) ),
	RecvPropInt( RECVINFO( m_InAirState ) ),
	RecvPropBool( RECVINFO( m_bDoneStickInterp ) ),
	RecvPropBool( RECVINFO( m_bDoneCorrectPitch ) ),
	RecvPropBool( RECVINFO( m_bJumpedThisFrame ) ),
	RecvPropBool( RECVINFO( m_bBouncedThisFrame ) ),
	RecvPropBool( RECVINFO( m_bDuckedInAir ) ),
	RecvPropEHandle( RECVINFO( m_hTractorBeam) ),
	RecvPropBool( RECVINFO( m_bZoomedIn) ),
	RecvPropFloat( RECVINFO( m_fBouncedTime) ),
	RecvPropBool( RECVINFO( m_bPreventedCrouchJumpThisFrame ) )

END_RECV_TABLE()

BEGIN_PREDICTION_DATA_NO_BASE( C_PortalPlayerLocalData )

// PORTAL

// PAINT
	DEFINE_PRED_FIELD( m_OldStickNormal, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_StickNormal, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD_TOL( m_vPreUpdateVelocity, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 0.5f ),
	DEFINE_PRED_FIELD_TOL( m_Up, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 1.0f/(1<<12) ),
	DEFINE_PRED_FIELD_TOL( m_vStickRotationAxis, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 1.0f/(1<<12) ),
	DEFINE_PRED_FIELD( m_StandHullMin, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_StandHullMax, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_DuckHullMin, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_DuckHullMax, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_CachedStandHullMinAttempt, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_CachedStandHullMaxAttempt, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_CachedDuckHullMinAttempt,  FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_CachedDuckHullMaxAttempt,  FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_vLocalUp, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD_TOL( m_vEyeOffset, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 1.0f/(1<<12) ),
	DEFINE_PRED_FIELD_TOL( m_qQuaternionPunch, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 1.0f/(1<<6) ),
	//DEFINE_PRED_FIELD( m_PaintedPowerType, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flCurrentStickTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flAirInputScale, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_nStickCameraState, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_InAirState, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bDoneStickInterp, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bDoneCorrectPitch, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bJumpedThisFrame, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bBouncedThisFrame, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bDuckedInAir, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_hTractorBeam, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bZoomedIn, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_fBouncedTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bPreventedCrouchJumpThisFrame, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE )

END_PREDICTION_DATA()


BEGIN_RECV_TABLE_NOBASE( PortalPlayerStatistics_t, DT_PortalPlayerStatistics )
	RecvPropInt( RECVINFO( iNumPortalsPlaced ) ),
	RecvPropInt( RECVINFO( iNumStepsTaken ) ),
	RecvPropFloat( RECVINFO( fNumSecondsTaken ) ),
	RecvPropFloat( RECVINFO( fDistanceTaken ) ),
END_RECV_TABLE()


const Vector DEFAULT_SURFACE_NORMAL( 0.0f, 0.0f, 1.0f );

C_PortalPlayerLocalData::C_PortalPlayerLocalData()
	:	m_StickNormal( DEFAULT_SURFACE_NORMAL ),
		m_OldStickNormal( DEFAULT_SURFACE_NORMAL ),
		m_vPreUpdateVelocity( vec3_origin ),
		m_Up( DEFAULT_SURFACE_NORMAL ),
		m_vStickRotationAxis( Vector( 0, 0, 0 ) ),
		m_StandHullMin( VEC_HULL_MIN ),
		m_StandHullMax( VEC_HULL_MAX ),
		m_DuckHullMin( VEC_DUCK_HULL_MIN ),
		m_DuckHullMax( VEC_DUCK_HULL_MAX ),
		m_CachedStandHullMinAttempt( VEC_HULL_MIN ),
		m_CachedStandHullMaxAttempt( VEC_HULL_MAX ),
		m_CachedDuckHullMinAttempt( VEC_DUCK_HULL_MIN ),
		m_CachedDuckHullMaxAttempt( VEC_DUCK_HULL_MAX ),
		m_vLocalUp( Vector( 0, 0, 1 ) ),
		m_vEyeOffset( Vector( 0, 0, 0 ) ),
		m_qQuaternionPunch( QAngle( 0, 0, 0 ) ),
		m_PaintedPowerType( NO_POWER ),
		m_flAirInputScale( 1.0f ),
		m_flCurrentStickTime( stick_surface_transition_delay ),
		m_nStickCameraState( STICK_CAMERA_UPRIGHT ),
		m_InAirState( ON_GROUND ),
		m_bDoneStickInterp( true ),
		m_bDoneCorrectPitch( true ),
		m_bAttemptHullResize( false ),
		m_bJumpedThisFrame( false ),
		m_bBouncedThisFrame( false ),
		m_bDuckedInAir( false ),
		m_hTractorBeam( NULL ),
		m_nTractorBeamCount( 0 ),
		m_bZoomedIn( false ),
		m_fBouncedTime( 0.0f ),
		m_bPreventedCrouchJumpThisFrame( false )
{
#if USE_SLOWTIME
	m_bSlowingTime = false;
	m_flSlowTimeRemaining = 0.0f;
	m_flSlowTimeMaximum = 0.0f;
#endif // USE_SLOWTIME
	m_bShowingViewFinder = false;

	m_flAirControlSupressionTime = 0.0f;

	// FIXME: Obsolete!
	Q_memset( m_nLocatorEntityIndices, -1, ARRAYSIZE( m_nLocatorEntityIndices ) );
	m_bPlacingPhoto = false;


	for( unsigned i = 0; i < PAINT_POWER_TYPE_COUNT; ++i )
	{
		m_CachedPaintPowerChoiceResults[i].Initialize();
	}
}

