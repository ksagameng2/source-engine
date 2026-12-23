//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef C_FUNC_PORTAL_BUMPER_H
#define C_FUNC_PORTAL_BUMPER_H
#ifdef _WIN32
#pragma once
#endif

#include "c_baseentity.h"

class C_FuncPortalBumper : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_FuncPortalBumper, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	bool m_bActive;

	bool IsActive( void ) { return m_bActive; };
};



typedef C_FuncPortalBumper CFuncPortalBumper;

#endif // C_FUNC_PORTAL_BUMPER_H
