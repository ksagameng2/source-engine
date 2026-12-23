//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: A volume which bumps portal placement. Keeps a global list loaded in from the map
//			and provides an interface with which prop_portal can get this list and avoid successfully
//			creating portals partially inside the volume.
//
// $NoKeywords: $
//======================================================================================//

#ifndef FUNC_PORTAL_CLEANSER_H_
#define FUNC_PORTAL_CLEANSER_H_

#ifdef _WIN32
#pragma once
#endif

#include "baseentity.h"

class CFuncPortalBumper : public CBaseEntity
{
public:
	DECLARE_CLASS( CFuncPortalBumper, CBaseEntity );
	DECLARE_SERVERCLASS();

	CFuncPortalBumper();

	// Overloads from base entity
	virtual void	Spawn( void );

	// Inputs to flip functionality on and off
	void InputActivate( inputdata_t &inputdata );
	void InputDeactivate( inputdata_t &inputdata );
	void InputToggle( inputdata_t &inputdata );

	// misc public methods
	bool IsActive() { return m_bActive; }	// is this area currently bumping portals

	DECLARE_DATADESC();

private:
	CNetworkVar( bool, m_bActive );			// are we currently blocking portals


};


#endif //#ifndef FUNC_PORTAL_CLEANSER_H_
