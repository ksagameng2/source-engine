//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose:		
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "asw_ammodef.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: Add an ammo type with it's damage & carrying capability specified via cvars
//-----------------------------------------------------------------------------
void CASW_AmmoDef::AddAmmoType(char const* name, int damageType, int tracerType, 
						   char const* plr_cvar, char const* npc_cvar, char const* carry_cvar, 
						   float physicsForceImpulse, int nFlags, char const* ammoClassName, int minSplashSize, int maxSplashSize )
{
	if (m_nAmmoIndex == MAX_AMMO_TYPES)
		return;

	if (ammoClassName)
	{
		int len = strlen(ammoClassName);
		m_ExtendedAmmoType[m_nAmmoIndex].pAmmoClassName = new char[len+1];
		Q_strncpy(m_ExtendedAmmoType[m_nAmmoIndex].pAmmoClassName, ammoClassName,len+1);
	}
	
	// this needs to be called last because m_nAmmoIndex increments in this function
	BaseClass::AddAmmoType(name, damageType, tracerType, plr_cvar, npc_cvar, carry_cvar, physicsForceImpulse, nFlags, minSplashSize, maxSplashSize );
}

const char* CASW_AmmoDef::GetAmmoClassname( int nAmmoIndex )
{
	if (nAmmoIndex < 1 || nAmmoIndex >= m_nAmmoIndex)
		return 0;

	return m_ExtendedAmmoType[nAmmoIndex].pAmmoClassName;
}
