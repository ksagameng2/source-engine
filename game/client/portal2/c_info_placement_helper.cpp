//============== Copyright © Valve Corporation, All rights reserved. =================//
//
// Helper entities which assist in portal placement by players
//
//=====================================================================================//

#include "cbase.h"
#include "c_info_placement_helper.h"
#include "c_portal_base2d.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"



IMPLEMENT_CLIENTCLASS_DT( C_InfoPlacementHelper, DT_InfoPlacementHelper, CInfoPlacementHelper )
	RecvPropVector( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ) ),
	RecvPropVector( RECVINFO_NAME( m_angNetworkAngles, m_angRotation ) ),

	RecvPropString( RECVINFO(m_strTargetProxy) ),
	RecvPropString( RECVINFO(m_strTargetEntity) ),
	RecvPropFloat( RECVINFO(m_flRadius) ),
	RecvPropBool( RECVINFO(m_bSnapToHelperAngles) ),
	RecvPropBool( RECVINFO(m_bForcePlacement) ),
	RecvPropBool( RECVINFO(m_bDisabled) ),
	RecvPropFloat( RECVINFO(m_flDisableTime) ),
	RecvPropBool( RECVINFO(m_bDeferringToPortal) ),
END_RECV_TABLE()

/*BEGIN_PREDICTION_DATA( C_InfoPlacementHelper )
	DEFINE_PRED_FIELD( m_flDisableTime, FIELD_FLOAT, 0 ),
END_PREDICTION_DATA()*/


//-----------------------------------------------------------------------------

CUtlVector<C_InfoPlacementHelper *>	s_PlacementHelpers;


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
C_InfoPlacementHelper* UTIL_FindPlacementHelper( const Vector& vecEndPoint, C_BasePlayer *pPlayer )
{
	// This query only makes sense with a viewer (ie. the player)
	if ( pPlayer == NULL )
		return NULL;

	Vector vecEyeDir, vecEyePos;
	pPlayer->EyePositionAndVectors( &vecEyePos, &vecEyeDir, NULL, NULL );

	C_InfoPlacementHelper *pBestHelper = NULL;
	float flBestDist  = 1e18f;

	// while( nStartIndex != m_PlacementHelpers.InvalidIndex() )
	for ( int i = 0; i < s_PlacementHelpers.Count(); i++ )
	{
		// First, see if we can access this member
		C_InfoPlacementHelper *pHelper = s_PlacementHelpers[i];
		Assert( pHelper != NULL );
		if ( pHelper == NULL )
			continue;

		// Don't bother if they're currently disabled
		if ( pHelper->IsEnabled() == false )
			continue;

		Vector vecTargetDir = ( pHelper->GetAbsOrigin() - vecEyePos );
		float flTargetDist = VectorNormalize( vecTargetDir );

		float flToleranceAngle = atan2( pHelper->GetTargetRadius(), flTargetDist ); // angle of the max deflection
		float flTargetAngle = acos( DotProduct( vecEyeDir, vecTargetDir ) ); // Angle whose cosine is eye's deflection

		// If the angle of deflection of the eye is greater than our tolerance, we're outside the influence of this helper
		if ( flTargetAngle > flToleranceAngle )
			continue;

		// Choose the closest placement helper if multiple pass the above tests.
		if ( flTargetDist > flBestDist )
			continue;

		// Everything passed, so take this
		pBestHelper = pHelper;
		flBestDist = flTargetDist;
	}

	return pBestHelper;
}

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
C_InfoPlacementHelper::C_InfoPlacementHelper():
	m_bSnapToHelperAngles( false ),
	m_bForcePlacement ( false ),
	m_flDisableTime( 0.0f ),
	m_bDeferringToPortal( false )
{
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void C_InfoPlacementHelper::Spawn( void )
{
	BaseClass::Spawn();

	s_PlacementHelpers.AddToTail( this );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void C_InfoPlacementHelper::UpdateOnRemove( void )
{
	BaseClass::UpdateOnRemove();

	s_PlacementHelpers.FindAndFastRemove( this );
}

//-----------------------------------------------------------------------------
// Purpose: Causes our specified angles to be relevant (otherwise only position is used)
//-----------------------------------------------------------------------------
bool C_InfoPlacementHelper::ShouldUseHelperAngles( void )
{
	return m_bSnapToHelperAngles;
}



//-----------------------------------------------------------------------------
// Purpose: Whether or not we're a viable target
//-----------------------------------------------------------------------------
bool C_InfoPlacementHelper::IsEnabled( void )
{ 
	if ( m_bDisabled )
		return false;

	if ( m_bDeferringToPortal )
		return false;

	if ( m_bForcePlacement )
		return true;

	return ( m_flDisableTime < gpGlobals->curtime );
}

//-----------------------------------------------------------------------------
// Purpose: Bind the helper into the portal for toggling on/off
//-----------------------------------------------------------------------------
void C_InfoPlacementHelper::BindToPortal( CPortal_Base2D *pPortal )
{
	if ( pPortal == NULL )
		return;

	// Forcing means we don't care if a portal was already placed here
	if ( m_bForcePlacement )
		return;

	m_bDeferringToPortal = true;
}

