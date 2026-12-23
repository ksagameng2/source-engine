//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef BASEPROJECTOR_H 
#define BASEPROJECTOR_H 
#if defined ( COMPILER_MSVC )
#pragma once
#endif


#include "baseentity.h"	
#include "utlvector.h"				// vectors of projected items 
#include "portal_base2d.h"			// portal utils to redirect through portals
#include "baseprojectedentity.h"

// Will project recursively through portals any CBaseProjectedEntity
// and deal with updating this chain when portals move.
class CBaseProjector : public CBaseAnimating 
{
public:
	DECLARE_CLASS( CBaseProjector, CBaseAnimating );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();
	CBaseProjector();
	~CBaseProjector();

	virtual void Spawn( void );
	virtual void Activate( void );
	virtual void UpdateOnRemove( void );
	virtual void OnRestore( void );
	
	virtual void Project( void );			

	// Derived classes should overwrite this to return a new instance of their projected entity
	virtual CBaseProjectedEntity *CreateNewProjectedEntity( void ) = 0;

	void EnableProjection( bool bEnable );


	void TestProjectionChangesThink();
	static void TestAllForProjectionChanges( void );

	CNetworkVar( bool, m_bEnabled );

	virtual void SetTransmit( CCheckTransmitInfo *pInfo, bool bAlways );

protected:
	virtual void Shutdown( void );
	void Cleanup( void );
	int DrawDebugTextOverlays( void );
	void DrawBoundsHighlight( void );
	void TestForPortalChanges( void );

	void InputEnable( inputdata_t& data );
	void InputDisable( inputdata_t& data );
		
	CNetworkHandle( CBaseProjectedEntity, m_hFirstChild );
	bool							m_bDisablePlacementHelper;
};

#endif //BASEPROJECTOR_H