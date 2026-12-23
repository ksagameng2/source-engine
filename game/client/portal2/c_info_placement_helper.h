//============== Copyright © Valve Corporation, All rights reserved. =================//
//
// Helper entities which assist in portal placement by players
//
//=====================================================================================//

#ifndef C_INFO_PLACEMENT_HELPER_H_
#define C_INFO_PLACEMENT_HELPER_H_
#ifdef _WIN32
#pragma once
#endif

#include "c_baseentity.h"

class C_InfoPlacementHelper : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_InfoPlacementHelper, C_BaseEntity );
	DECLARE_CLIENTCLASS();
	//DECLARE_PREDICTABLE();

	C_InfoPlacementHelper();
	virtual void Spawn( void );
	virtual void UpdateOnRemove( void );

	float GetTargetRadius( void ) { return m_flRadius; }

	// return an override target that we should be attaching to instead of just placing in mid air.
	inline CBaseEntity* GetTargetOverride( void )
	{
		return NULL;
		/*if ( m_strTargetEntity == NULL_STRING )
			return NULL;

		return gEntList.FindEntityByName( NULL, STRING( m_strTargetEntity ) );*/
	}

	inline const Vector &GetTargetOrigin( void )
	{
		if ( m_strTargetProxy == NULL_STRING )
			return GetAbsOrigin();
		
		return vec3_origin;

		/*CBaseEntity *pProxy = gEntList.FindEntityByName( NULL, STRING( m_strTargetProxy ) );
		if ( pProxy == NULL )
		{
			Warning("Placement proxy entity %s not found!\n", STRING( m_strTargetProxy ) );
			return GetAbsOrigin();
		}

		return pProxy->GetAbsOrigin();*/
	}

	inline const QAngle &GetTargetAngles( void )
	{
		Assert( m_bSnapToHelperAngles );

		if ( m_strTargetProxy == NULL_STRING )
			return GetAbsAngles();

		return vec3_angle;
		/*CBaseEntity *pProxy = gEntList.FindEntityByName( NULL, STRING( m_strTargetProxy ) );
		if ( pProxy == NULL )
		{
			Warning("Placement proxy entity %s not found!\n", STRING( m_strTargetProxy ) );
			return GetAbsAngles();
		}

		return pProxy->GetAbsAngles();*/
	}

	bool ShouldUseHelperAngles( void );
	inline bool ShouldForcePlacement( void ) { return m_bForcePlacement; };

	void Disable( float flDuration ) { m_flDisableTime = ( gpGlobals->curtime + flDuration ); }
	bool IsEnabled( void );
	void BindToPortal( CPortal_Base2D *pPortal );

	virtual bool ShouldRegenerateOriginFromCellBits() const { return false; }

private:
	string_t	m_strTargetProxy;		// Name of a proxy entity to use for our position
	string_t	m_strTargetEntity;		// Name of a specific entity we are supposed to attach to.
	float		m_flRadius;
	bool		m_bSnapToHelperAngles;	// Use the helper's angles for placement
	bool		m_bForcePlacement;		// if set, placing at this helper will not use the normal placement validity rules
	bool		m_bDisabled;
	float		m_flDisableTime;		// Time to be disabled for
	bool		m_bDeferringToPortal;	// Whether or not we're waiting for a portal placed via us is still in position*/
};

C_InfoPlacementHelper* UTIL_FindPlacementHelper( const Vector& vecEndPoint, C_BasePlayer *pPlayer );

//#define CInfoPlacementHelper C_InfoPlacementHelper

#endif // C_INFO_PLACEMENT_HELPER_H_
