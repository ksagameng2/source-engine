//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef PROJECTEDWALLENTITY_H
#define PROJECTEDWALLENTITY_H
#if defined ( COMPILER_MSVC )
#pragma once
#endif

#include "baseentity.h"
#include "baseprojectedentity.h"			// portal utils to redirect through portals

#include "paintable_entity.h"
#include "paint_color_manager.h"

// volume of projected wall
#define WALL_PROJECTOR_THICKNESS	64.0f
#define WALL_PROJECTOR_HEIGHT		(1.0f/64.0f)


DECLARE_AUTO_LIST( IProjectedWallEntityAutoList );


// Physical wall object with a dynamically sized collideable.
class CProjectedWallEntity : public CPaintableEntity< CBaseProjectedEntity >, public IProjectedWallEntityAutoList
{
	DECLARE_CLASS( CProjectedWallEntity, CPaintableEntity< CBaseProjectedEntity > );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

public:
	// IProjectedWallEntityAutoList
	IMPLEMENT_AUTO_LIST_GET();

	CProjectedWallEntity();
	~CProjectedWallEntity();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual void OnRestore( void );
	virtual bool CreateVPhysics( void );
	virtual bool ShouldSavePhysics( void ) { return false; } // we handle our own physics
	virtual void UpdateOnRemove( void );
	virtual int ObjectCaps( void );

	void ProjectWall( void );										// Creates the wall physics and entity bounds		


	virtual void GetProjectionExtents( Vector &outMins, Vector &outMaxs );
	void GetExtents( Vector &outMins, Vector &outMaxs, float flWidthScale = 1.f ); // flWidthScale = 1.f returns actual extents of the wall

	// custom collision implementation
	virtual bool TestCollision( const Ray_t& ray, unsigned int mask, trace_t& trace );
	virtual void ComputeWorldSpaceSurroundingBox( Vector *pWorldMins, Vector *pWorldMaxs );

	virtual void NotifyPortalEvent( PortalEvent_t nEventType, CPortal_Base2D *pNotifier );

	virtual void SetSourcePortal( CPortal_Base2D *pPortal );
	virtual void SetHitPortal( CPortal_Base2D *pPortal );

	bool IsHorizontal( void ) { return m_bIsHorizontal; }	

	// functions for makingp projected walls paintable
	virtual void Touch( CBaseEntity* pOther );

	virtual PaintPowerType GetPaintPowerAtPoint( const Vector& worldContactPt ) const;
	virtual void Paint( PaintPowerType type, const Vector& worldContactPt );
	virtual void CleansePaint();

	bool IsWallPainted( const Vector &vecPosition ) const;
	int GetNumSegments( void ) const;
	float GetSegmentLength( void ) const;
	PaintPowerType GetPaintPowerAtSegment( int i ) const;

	static CProjectedWallEntity *CreateNewInstance( void );
	virtual CBaseProjectedEntity *CreateNewProjectedEntity( void ); //just calls CreateNewInstance();

	virtual void PlacePlacementHelper( CInfoPlacementHelper *pHelper );

	virtual void OnPreProjected( void );
	virtual void OnProjected( void );

	void DisplaceObstructingEntity( CBaseEntity *pEntity, bool bIgnoreStuck );

private:
	void CleanupWall( void );										// Clean up physcollide and physics
	void DisplaceObstructingEntities( void );						// Move player or physics objects out of the way before we create a collideable through them
	void DisplaceObstructingEntity( CBaseEntity *pEntity, const Vector &vOrigin, const Vector &vWallUp, const Vector &vWallRight, bool bIgnoreStuck );
	void TraceForWallEndpoint( Vector* pEndPoint );					// Find the appropriate start and end point for this collideable
	void DrawWallBoundsHighlight( void );
	CPhysCollide*	m_pWallCollideable;

	void CheckForPlayersOnBridge();

	// These have the origin added in
	CNetworkVector( m_vWorldSpace_WallMins );
	CNetworkVector( m_vWorldSpace_WallMaxs );

	// Network the source portal so walls can color themselves
	CNetworkVar( CHandle<CPortal_Base2D>, m_hColorPortal );	

	// Current dimentions of the wall (zero if no wall is active)
	CNetworkVar( float, m_flLength );
	CNetworkVar( float, m_flHeight );
	CNetworkVar( float, m_flWidth );

	CNetworkVar( bool, m_bIsHorizontal );

	// Paint stuff
	CNetworkVar( int, m_nNumSegments );
	CNetworkVar( float, m_flSegmentLength );

	CNetworkVar( float, m_flParticleUpdateTime );

	CUtlVector<PaintPowerType> m_PaintPowers;

	int ComputeSegmentIndex( const Vector& vWorldPositionOnWall ) const;

	static short s_HardLightBridgeSurfaceProps;
};

#endif // PROJECTEDWALLENTITY_H
