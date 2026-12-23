//============== Copyright © Valve Corporation, All rights reserved. =================//
//
// Helper entities which assist in portal placement by players
//
//=====================================================================================//

#ifndef INFO_PLACEMENT_HELPER_H_
#define INFO_PLACEMENT_HELPER_H_
#ifdef _WIN32
#pragma once
#endif

#include "baseentity.h"

class CInfoPlacementHelper : public CPointEntity
{
public:
	DECLARE_CLASS( CInfoPlacementHelper, CPointEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CInfoPlacementHelper();
	virtual void Spawn( void );
	virtual void UpdateOnRemove( void );
	virtual void DrawDebugGeometryOverlays( void );
	virtual void NotifyPortalEvent( PortalEvent_t nEventType, CPortal_Base2D *pNotifier );
	virtual void OnRestore( void );

	virtual int UpdateTransmitState( void )	// set transmit filter to transmit always
	{
		return SetTransmitState( FL_EDICT_ALWAYS );
	}
	
	virtual inline int ObjectCaps( void )
	{
		int flags = ( GetOwnerEntity() ) ? FCAP_DONT_SAVE : 0;
		return ( BaseClass::ObjectCaps() | flags );
	}

	float GetTargetRadius( void ) { return m_flRadius; }

	void OnObjectPlaced( CBaseEntity *pObject )
	{
		m_OnObjectPlaced.FireOutput( pObject, this );
	}

	// return an override target that we should be attaching to instead of just placing in mid air.
	inline CBaseEntity* GetTargetOverride( void )
	{
		if ( m_strTargetEntity.Get() == NULL_STRING )
			return NULL;

		return gEntList.FindEntityByName( NULL, STRING( m_strTargetEntity.Get() ) );
	}

	inline const Vector &GetTargetOrigin( void )
	{
		if ( m_strTargetProxy.Get() == NULL_STRING )
			return GetAbsOrigin();

		CBaseEntity *pProxy = gEntList.FindEntityByName( NULL, STRING( m_strTargetProxy.Get() ) );
		if ( pProxy == NULL )
		{
			Warning("Placement proxy entity %s not found!\n", STRING( m_strTargetProxy.Get() ) );
			return GetAbsOrigin();
		}

		return pProxy->GetAbsOrigin();
	}

	inline const QAngle &GetTargetAngles( void )
	{
		Assert( m_bSnapToHelperAngles );

		if ( m_strTargetProxy.Get() == NULL_STRING )
			return GetAbsAngles();

		CBaseEntity *pProxy = gEntList.FindEntityByName( NULL, STRING( m_strTargetProxy.Get() ) );
		if ( pProxy == NULL )
		{
			Warning("Placement proxy entity %s not found!\n", STRING( m_strTargetProxy.Get() ) );
			return GetAbsAngles();
		}

		return pProxy->GetAbsAngles();
	}

	bool ShouldUseHelperAngles( void );
	inline bool ShouldForcePlacement( void ) { return m_bForcePlacement; };

	void Enable( void ) { m_bDisabled = false; };
	void Disable( void ) { m_bDisabled = true; }
	void Disable( float flDuration ) { m_flDisableTime = ( gpGlobals->curtime + flDuration ); }
	bool IsEnabled( void );
	void BindToPortal( CPortal_Base2D *pPortal );
	
	void InputEnable( inputdata_t &inputdata );
	void InputDisable( inputdata_t &inputdata );

	COutputEvent	m_OnObjectPlaced;
	COutputFloat	m_ObjectPlacedSize;

private:
	CNetworkVar( string_t, m_strTargetProxy );		// Name of a proxy entity to use for our position
	CNetworkVar( string_t, m_strTargetEntity );		// Name of a specific entity we are supposed to attach to.
	CNetworkVar( float, m_flRadius );
	CNetworkVar( bool, m_bSnapToHelperAngles );	// Use the helper's angles for placement
	CNetworkVar( bool, m_bForcePlacement );		// if set, placing at this helper will not use the normal placement validity rules
	CNetworkVar( bool, m_bDisabled );
	CNetworkVar( float, m_flDisableTime );		// Time to be disabled for
	CNetworkVar( bool, m_bDeferringToPortal );	// Whether or not we're waiting for a portal placed via us is still in position
};

CInfoPlacementHelper* UTIL_FindPlacementHelper( const Vector& vecEndPoint, CBasePlayer *pPlayer );

#endif // INFO_PLACEMENT_HELPER_H_
