//============== Copyright © Valve Corporation, All rights reserved. =================//
//
// Helper entities which assist in portal placement by players
//
//=====================================================================================//

#include "cbase.h"
#include "info_placement_helper.h"
#include "portal_base2d.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sv_show_placement_help_in_preview( "sv_show_placement_help_in_preview", "0", FCVAR_NONE, "Forces the placement preview to show any help in placement given from info_placement_helper entities.\n" );

extern void SendProxy_Origin( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );
extern void SendProxy_Angles( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );

//-----------------------------------------------------------------------------

LINK_ENTITY_TO_CLASS( info_placement_helper, CInfoPlacementHelper );

BEGIN_DATADESC( CInfoPlacementHelper )
	DEFINE_KEYFIELD( m_strTargetProxy, FIELD_STRING, "proxy_name" ),
	DEFINE_KEYFIELD( m_strTargetEntity, FIELD_STRING, "attach_target_name" ),
	DEFINE_KEYFIELD( m_flRadius, FIELD_FLOAT, "radius" ),
	DEFINE_KEYFIELD( m_bSnapToHelperAngles, FIELD_BOOLEAN, "snap_to_helper_angles" ),
	DEFINE_KEYFIELD( m_bForcePlacement, FIELD_BOOLEAN, "force_placement" ),
	DEFINE_KEYFIELD( m_bDisabled, FIELD_BOOLEAN, "StartDisabled" ),
	
	DEFINE_FIELD( m_flDisableTime,		FIELD_TIME ),
	DEFINE_FIELD( m_bDeferringToPortal,	FIELD_BOOLEAN ),
	
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),

	DEFINE_OUTPUT( m_OnObjectPlaced, "OnObjectPlaced" ),
	DEFINE_OUTPUT( m_ObjectPlacedSize, "OnObjectPlacedSize" )
END_DATADESC()


IMPLEMENT_SERVERCLASS_ST( CInfoPlacementHelper, DT_InfoPlacementHelper )
	//upgrade origin and angles to high precision to provide better predicted portal placement
	SendPropExclude( "DT_BaseEntity", "m_vecOrigin" ),
	SendPropExclude( "DT_BaseEntity", "m_angRotation" ),
	SendPropVector( SENDINFO(m_vecOrigin), -1,  SPROP_NOSCALE, 0.0f, HIGH_DEFAULT, SendProxy_Origin ),
	SendPropVector( SENDINFO(m_angRotation), -1, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT, SendProxy_Angles ),

	SendPropString( SENDINFO(m_strTargetProxy) ),
	SendPropString( SENDINFO(m_strTargetEntity) ),
	SendPropFloat( SENDINFO(m_flRadius) ),
	SendPropBool( SENDINFO(m_bSnapToHelperAngles) ),
	SendPropBool( SENDINFO(m_bForcePlacement) ),
	SendPropBool( SENDINFO(m_bDisabled) ),
	SendPropFloat( SENDINFO(m_flDisableTime) ),
	SendPropBool( SENDINFO(m_bDeferringToPortal) ),
END_SEND_TABLE()

extern ConVar sv_portal_placement_debug;

//-----------------------------------------------------------------------------

class CInfoPlacementManager : public CAutoGameSystem
{
public:
	
	void LevelShutdownPostEntity( void )
	{
		Purge();
	}

	void Purge( void )
	{
		m_PlacementHelpers.Purge();
	}

	void AddPlacementHelper( CInfoPlacementHelper *pHelper )
	{
		// If we already have this, don't bother adding it again
		if ( m_PlacementHelpers.Find( pHelper ) != m_PlacementHelpers.InvalidIndex() )
			return;

		m_PlacementHelpers.AddToTail( pHelper );
	}
	
	void RemovePlacementHelper( CInfoPlacementHelper *pHelper )
	{
		int nIndex = m_PlacementHelpers.Find( pHelper );
		if ( nIndex == m_PlacementHelpers.InvalidIndex() )
			return;

		m_PlacementHelpers.Remove( nIndex );
	}

	CInfoPlacementHelper *FindPlacementHelper( const Vector &vecOrigin, CBasePlayer *pPlayer )
	{
		// This query only makes sense with a viewer (ie. the player)
		if ( pPlayer == NULL )
			return NULL;

		Vector vecEyeDir = pPlayer->EyeDirection3D();
		Vector vecEyePos = pPlayer->EyePosition();

		CInfoPlacementHelper *pBestHelper = NULL;
		float flBestDist  = 1e18f;

		// while( nStartIndex != m_PlacementHelpers.InvalidIndex() )
		for ( int i = 0; i < m_PlacementHelpers.Count(); i++ )
		{
			// First, see if we can access this member
			CInfoPlacementHelper *pHelper = m_PlacementHelpers[i];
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

			if ( sv_portal_placement_debug.GetBool() )
			{
				Msg( "PortalPlacement: Considering placement helper (%s) at %f, %f, %f. Radius %f\n", STRING(pHelper->GetEntityName()), XYZ(pHelper->GetAbsOrigin()), pHelper->GetTargetRadius() );
			}
		}

		return pBestHelper;
	}

private:
	typedef CHandle<CInfoPlacementHelper>	InfoPlacementHandle_t;
	CUtlVector <InfoPlacementHandle_t>	m_PlacementHelpers;
};

// Global singleton
static CInfoPlacementManager g_PlacementManager;

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CInfoPlacementHelper* UTIL_FindPlacementHelper( const Vector& vecEndPoint, CBasePlayer *pPlayer )
{
	return g_PlacementManager.FindPlacementHelper( vecEndPoint, pPlayer );
}

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
CInfoPlacementHelper::CInfoPlacementHelper():
	m_bSnapToHelperAngles( false ),
	m_bForcePlacement ( false ),
	m_flDisableTime( 0.0f ),
	m_bDeferringToPortal( false )
{
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CInfoPlacementHelper::Spawn( void )
{
	BaseClass::Spawn();

	g_PlacementManager.AddPlacementHelper( this );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CInfoPlacementHelper::OnRestore( void )
{
	// Add us back into the list
	g_PlacementManager.AddPlacementHelper( this );
	BaseClass::OnRestore();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CInfoPlacementHelper::UpdateOnRemove( void )
{
	BaseClass::UpdateOnRemove();

	g_PlacementManager.RemovePlacementHelper( this );
}

//-----------------------------------------------------------------------------
// Purpose: Causes our specified angles to be relevant (otherwise only position is used)
//-----------------------------------------------------------------------------
bool CInfoPlacementHelper::ShouldUseHelperAngles( void )
{
	return m_bSnapToHelperAngles;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CInfoPlacementHelper::InputEnable( inputdata_t &inputdata )
{
	m_bDisabled = false;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CInfoPlacementHelper::InputDisable( inputdata_t &inputdata )
{
	m_bDisabled = true;
}

//-----------------------------------------------------------------------------
// Purpose: Help visualize our size
//-----------------------------------------------------------------------------
void CInfoPlacementHelper::DrawDebugGeometryOverlays( void )
{
	NDebugOverlay::Axis( GetAbsOrigin(), GetAbsAngles(), 8.0f, false, 0.1f );
	
	int g = ( IsEnabled() ) ? 255 : 0;
	NDebugOverlay::Sphere( GetAbsOrigin(), GetAbsAngles(), m_flRadius, 255, g, 0, 0, false, 0.1f );

	BaseClass::DrawDebugGeometryOverlays();
}

//-----------------------------------------------------------------------------
// Purpose: Whether or not we're a viable target
//-----------------------------------------------------------------------------
bool CInfoPlacementHelper::IsEnabled( void )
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
// Purpose: Listen for portal events from our bound portal
//-----------------------------------------------------------------------------
void CInfoPlacementHelper::NotifyPortalEvent( PortalEvent_t nEventType, CPortal_Base2D *pNotifier )
{
	if ( nEventType == PORTALEVENT_LINKED )
		return;

	if ( nEventType == PORTALEVENT_MOVED )
	{
		// Disregard this notice if it's not far enough from where we are currently
		if ( ( pNotifier->GetAbsOrigin() - GetTargetOrigin() ).LengthSqr() < Square(2) )
			return;
	}

	// Unbind ourselves from the portal
	pNotifier->RemovePortalEventListener( this );
	m_bDeferringToPortal = false;
	
	// If the portal fizzled, we don't delay replacement
	float flResetDelay = ( nEventType == PORTALEVENT_FIZZLE ) ? 0.0f : 3.0f;
	m_flDisableTime = gpGlobals->curtime + flResetDelay;
}

//-----------------------------------------------------------------------------
// Purpose: Bind the helper into the portal for toggling on/off
//-----------------------------------------------------------------------------
void CInfoPlacementHelper::BindToPortal( CPortal_Base2D *pPortal )
{
	if ( pPortal == NULL )
		return;

	// Forcing means we don't care if a portal was already placed here
	if ( m_bForcePlacement )
		return;

	// Notify this portal we're a listener to its events
	pPortal->AddPortalEventListener( this );

	m_bDeferringToPortal = true;
}
