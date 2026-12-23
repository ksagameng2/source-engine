//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//===========================================================================//
#ifndef C_BASEPROJECTEDENTITY_H
#define C_BASEPROJECTEDENTITY_H

#if defined ( COMPILER_MSVC )
#pragma once
#endif

#include "c_baseentity.h"
#include "c_portal_base2d.h"

class C_BaseProjector;

class C_BaseProjectedEntity : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_BaseProjectedEntity, C_BaseEntity );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_BaseProjectedEntity( void );
	~C_BaseProjectedEntity( void );

	virtual const Vector& GetStartPoint( void ) const { return m_vecStartPoint; }
	virtual const Vector& GetEndPoint( void ) const { return m_vecEndPoint; }
	virtual Vector GetLengthVector( void ) { return m_vecEndPoint - m_vecStartPoint; }

	void RecursiveProjection( bool bShouldSpawn, C_BaseProjector *pParentProjector, CPortal_Base2D *pExitPortal, const Vector &vProjectOrigin, const QAngle &qProjectAngles, int iRemainingProjections, bool bDisablePlacementHelper ); //recursive projection being computed here
	virtual bool IsHittingPortal( Vector* pOutOrigin, QAngle* pOutAngles, CPortal_Base2D** pOutPortal );
	virtual void TestForProjectionChanges( void );
	void TestForReflectPaint( void );

	virtual bool DidRedirectionPortalMove( CPortal_Base2D* pPortal );
	virtual void FindProjectedEndpoints( void );

	virtual void SetHitPortal( CPortal_Base2D* pPortal );
	virtual CPortal_Base2D* GetHitPortal ( void );

	virtual void SetSourcePortal( CPortal_Base2D* pPortal );
	virtual CPortal_Base2D* GetSourcePortal ( void );

	virtual void GetProjectionExtents( Vector &outMins, Vector &outMaxs );
	virtual void OnProjected( void ); //called every time this segment is created or moved

	void HandleDataChange( void );
	virtual void HandlePredictionError( bool bErrorInThisEntity );
	virtual void OnPreDataChanged( DataUpdateType_t updateType );
	virtual void OnDataChanged( DataUpdateType_t updateType );

	virtual C_BasePlayer	*GetPredictionOwner( void );
	virtual bool			ShouldPredict( void ) { C_BasePlayer *pPredOwner = GetPredictionOwner(); return (pPredOwner && pPredOwner->IsLocalPlayer()) ? true : BaseClass::ShouldPredict(); };

	static void TestAllForProjectionChanges( void );

	struct BaseProjectedEntity_PreDataChanged
	{
		Vector					vStartPoint;
		Vector					vEndPoint;
		QAngle					qAngles;
	} PreDataChanged;

	CHandle<CPortal_Base2D>	m_hHitPortal;		// If we were redirected through a portal, keep a handle to the portal we are redirecting through
	CHandle<CPortal_Base2D>	m_hSourcePortal;	// If are a wall on the 'other side' of a portal, keep a handle to the portal we're coming out of
	Vector					m_vecSourcePortalCenter;
	Vector					m_vecSourcePortalRemoteCenter;
	QAngle					m_vecSourcePortalAngle;
	QAngle					m_vecSourcePortalRemoteAngle;
	Vector					m_vecStartPoint;
	Vector					m_vecEndPoint;
	CHandle<C_BaseProjectedEntity> m_hChildSegment;
	CHandle<C_BaseEntity>	m_hPlacementHelper; //TODO: port CInfoPlacementHelper to the client	

	int						m_iMaxRemainingRecursions;
	bool					m_bCreatePlacementHelper;
};

//typedef C_BaseProjectedEntity CBaseProjectedEntity;

#endif //C_BASEPROJECTEDENTITY_H
