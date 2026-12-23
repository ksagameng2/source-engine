//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: A volume which forwards an output when an entity portals using a portal
//			in its area to either depart or arrive.
//
// $NoKeywords: $
//======================================================================================//

#ifndef _FUNC_PORTALLED_H_
#define _FUNC_PORTALLED_H_

#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "func_portal_detector.h"

class CFunc_Portalled : public CFuncPortalDetector
{
public:
	DECLARE_CLASS( CFunc_Portalled, CFuncPortalDetector );
	DECLARE_DATADESC();

	COutputEvent m_OnEntityPrePortalled;
	COutputEvent m_OnEntityPostPortalled;

	virtual void OnPrePortalled( CBaseEntity *pOther, bool bDeparting );
	virtual void OnPostPortalled( CBaseEntity *pOther, bool bDeparting );
	
protected:
	// Called when portals move to/from an area with a portal detector
	virtual void PortalPlacedInsideBounds( CProp_Portal* pPortal );

	bool m_bFireOnPlayer;
	bool m_bFireOnDeparture;
	bool m_bFireOnArrival;
};

#endif //#ifndef _FUNC_PORTALLED_H_
