//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//
#ifndef PORTAL_POINTPUSH_H
#define PORTAL_POINTPUSH_H

#include "physobj.h"
#include "portal_base2d.h"


// =============================================================
//  point_push
// =============================================================

// Spawnflags
#define	SF_PUSH_TEST_LOS			0x0001
#define SF_PUSH_DIRECTIONAL			0x0002
#define SF_PUSH_NO_FALLOFF			0x0004
#define	SF_PUSH_PLAYER				0x0008
#define SF_PUSH_PHYSICS				0x0010

class CPortal_PointPush : public CBaseEntity
{
public:
	DECLARE_DATADESC();
	DECLARE_CLASS( CPortal_PointPush, CBaseEntity );
	DECLARE_SERVERCLASS();

	virtual void Activate( void );

	void PushThink( void );

	void InputEnable( inputdata_t &inputdata );
	void InputDisable( inputdata_t &inputdata );

	virtual int UpdateTransmitState( void );

	virtual void DrawDebugGeometryOverlays( void );

private:
	virtual void NotifyPortalEvent(  PortalEvent_t nEventType, CPortal_Base2D *pNotifier );

	inline void PushAtPoint( const Vector &vecOrigin, const QAngle &vecAngles, CPortal_Base2D *pPortalFrom, CPortal_Base2D *pPortalTo );
	void PushEntitiesAtPoint( const Vector &vecOrigin, const QAngle &vecAngles, CPortal_Base2D *pPortal );
	void PushPaintBlobsAtPoint( const Vector &vecOrigin, const QAngle &vecAngles, CPortal_Base2D *pPortal );
	inline void PushEntity( CBaseEntity *pTarget, const Vector &vecPushPoint );

	void CreatePortalVortexEffect( const Vector &vecOrigin, CPortal_Base2D *pPortal );

	bool TestWithinCone( const Vector &vecOrigin, const Vector &vecEndPos, const QAngle &vecAngles, float flMinAngle );

	CNetworkVar( bool, m_bEnabled );
	CNetworkVar( float, m_flMagnitude );
	CNetworkVar( float, m_flRadius );
	CNetworkVar( float, m_flInnerRadius );		// Inner radius where the push eminates from (on a sphere)
	CNetworkVar( float, m_flConeOfInfluence );	// Cone (in degrees) in which an entity must lie to be affected
};


#endif //PORTAL_POINTPUSH_H
