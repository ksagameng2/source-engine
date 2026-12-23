//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#if !defined BASEPROJECTEDENTITY_H
#define BASEPROJECTEDENTITY_H

#if defined ( COMPILER_MSVC )
#pragma once
#endif

#include "baseentity.h"
#include "portal_base2d.h"

class CBaseProjector;

class CBaseProjectedEntity : public CBaseEntity 
{
public:
	DECLARE_CLASS( CBaseProjectedEntity, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CBaseProjectedEntity();

	virtual void Spawn();

	virtual void FindProjectedEndpoints( void );

	virtual void SetHitPortal( CPortal_Base2D* pPortal );
	virtual CPortal_Base2D* GetHitPortal ( void );

	virtual void SetSourcePortal( CPortal_Base2D* pPortal );
	virtual CPortal_Base2D* GetSourcePortal ( void );

	virtual bool DidRedirectionPortalMove( CPortal_Base2D* pPortal );

	virtual const Vector& GetStartPoint( void ) const { return m_vecStartPoint; }
	virtual const Vector& GetEndPoint( void ) const { return m_vecEndPoint; }
	virtual Vector GetLengthVector( void ) { return m_vecEndPoint.Get() - m_vecStartPoint.Get(); }
	virtual void GetProjectionExtents( Vector &outMins, Vector &outMaxs );



	void RecursiveProjection( bool bShouldSpawn, CBaseProjector *pParentProjector, CPortal_Base2D *pExitPortal, const Vector &vProjectOrigin, const QAngle &qProjectAngles, int iRemainingProjections, bool bDisablePlacementHelper ); //recursive projection being computed here
	virtual bool IsHittingPortal( Vector* pOutOrigin, QAngle* pOutAngles, CPortal_Base2D** pOutPortal );
	virtual void TestForProjectionChanges( void );
	void TestForReflectPaint( void );

	virtual void UpdateOnRemove( void );
	virtual void OnRestore( void );

	// Derived classes should overwrite this to return a new instance of their projected entity
	virtual CBaseProjectedEntity *CreateNewProjectedEntity( void ) = 0;
	virtual void PlacePlacementHelper( CInfoPlacementHelper *pHelper );

	virtual void OnPreProjected( void ) {} //Called before this segment is projected and gets new start and end points, only used in bridges
	virtual void OnProjected( void ); //called every time this segment is created or moved

	virtual void SetTransmit( CCheckTransmitInfo *pInfo, bool bAlways );

	virtual void CheckForSettledReflectorCubes( void );

protected:
	CNetworkHandle( CPortal_Base2D, m_hHitPortal );		// If we were redirected through a portal, keep a handle to the portal we are redirecting through
	CNetworkHandle( CPortal_Base2D, m_hSourcePortal );	// If are a wall on the 'other side' of a portal, keep a handle to the portal we're coming out of
	CNetworkVector( m_vecSourcePortalCenter );
	CNetworkVector( m_vecSourcePortalRemoteCenter );
	CNetworkQAngle( m_vecSourcePortalAngle );
	CNetworkQAngle( m_vecSourcePortalRemoteAngle );
	CNetworkVector( m_vecStartPoint );
	CNetworkVector( m_vecEndPoint );

	CNetworkHandle( CBaseProjectedEntity, m_hChildSegment ); //if we're not the end of the recursion, this is the next segment in the chain
	CNetworkHandle( CInfoPlacementHelper, m_hPlacementHelper ); //if we made a placement helper, here it is.

	bool			m_bCreatePlacementHelper;

private:
	CNetworkVar( int, m_iMaxRemainingRecursions );
};


#endif // BASEPROJECTEDENTITY_H