//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#ifndef PORTAL2_ITEM_SYSTEM_H
#define PORTAL2_ITEM_SYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "econ_item_system.h"


//-----------------------------------------------------------------------------
// Criteria used by the system to generate a base item for a slot in a class's loadout
struct baseitemcriteria_t
{
	baseitemcriteria_t()
	{
		iClass = 0;
		iSlot = LOADOUT_POSITION_INVALID;
	}

	int					iClass;
	int					iSlot;
};


class CPortal2ItemSystem : public CEconItemSystem
{
public:
};

CPortal2ItemSystem *Portal2ItemSystem( void );

#endif // PORTAL2_ITEM_SYSTEM_H