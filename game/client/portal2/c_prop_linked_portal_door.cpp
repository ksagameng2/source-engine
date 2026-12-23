//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#include "cbase.h"
#include "c_portal_base2d.h"
#include "materialsystem/imaterialvar.h"
#include "radialmenu.h"

class C_PropLinkedPortalDoor : public C_BaseAnimating, public CSignifierTarget
{
public:
	DECLARE_CLASS( C_PropLinkedPortalDoor, C_BaseAnimating );
	DECLARE_CLIENTCLASS();

	virtual bool OverrideSignifierPosition( void ) { return true; }
	virtual bool GetSignifierPosition( const Vector &vSource, Vector &vPositionOut, Vector &vNormalOut ) 
	{ 
		// Sit dead in the middle
		vPositionOut = WorldSpaceCenter();		
		GetVectors( &vNormalOut, NULL, NULL );
		return true;
	}
};

IMPLEMENT_CLIENTCLASS_DT( C_PropLinkedPortalDoor, DT_PropLinkedPortalDoor, CPropLinkedPortalDoor )
END_RECV_TABLE()
