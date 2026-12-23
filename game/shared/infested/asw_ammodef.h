//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose:		
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//=============================================================================//
#ifndef ASW_AMMODEF_H
#define ASW_AMMODEF_H

#ifdef _WIN32
#pragma once
#endif

#include "ammodef.h"

struct  ExtendedAmmo_t
{
	char	*pAmmoClassName;
};

//=============================================================================
//	>> CASW_AmmoDef
//=============================================================================
class CASW_AmmoDef : public CAmmoDef
{
	DECLARE_CLASS_GAMEROOT( CASW_AmmoDef, CAmmoDef );
public:
	void		AddAmmoType(char const* name, int damageType, int tracerType, char const* plr_cvar, char const* npc_var, char const* carry_cvar, float physicsForceImpulse, int nFlags, char const* ammoClassName = NULL, int minSplashSize = 4, int maxSplashSize = 8 );
	const char* GetAmmoClassname( int nAmmoIndex );

	ExtendedAmmo_t				m_ExtendedAmmoType[MAX_AMMO_TYPES];
};

// Get the global ammodef object.
CASW_AmmoDef* GetASWAmmoDef();

#endif // ASW_AMMODEF_H