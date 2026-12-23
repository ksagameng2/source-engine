//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: A volume in which no portal can be placed. Keeps a global list loaded in from the map
//			and provides an interface with which prop_portal can get this list and avoid successfully
//			creating portals wholly or partially inside the volume.
//
// $NoKeywords: $
//======================================================================================//

#ifndef _ASW_FUNC_NO_SPAWNS_H
#define _ASW_FUNC_NO_SPAWNS_H

#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"

class CASW_FuncNoSpawns : public CBaseEntity
{
public:
	DECLARE_CLASS( CASW_FuncNoSpawns, CBaseEntity );

	CASW_FuncNoSpawns();
	~CASW_FuncNoSpawns();

	virtual void	Spawn( void );

	// Inputs to flip functionality on and off
	void InputActivate( inputdata_t &inputdata );
	void InputDeactivate( inputdata_t &inputdata );
	void InputToggle( inputdata_t &inputdata );

	// misc public methods
	unsigned int GetIndex () { return m_iListIndex; }	// returns the list index of this camera
	bool IsActive() { return m_bActive; }				// is this area currently blocking spawns
	bool IsDynamic() { return m_bDynamic; }
	bool AreAliensAllowed() { return m_bAllowAliens; }
	bool AreLootCratesAllowed() { return m_bAllowLootCrates; }
	bool AreExplosiveBarrelsAllowed() { return m_bAllowLootCrates; }
	bool IsBodySnatcherDestinationAllowed() { return m_bAllowBodySnatcherDestination; }

	CASW_FuncNoSpawns		*m_pNext;					// Needed for the template list	

	DECLARE_DATADESC();	
	
	static bool IsAlienAllowedAt( const Vector &vecPos );
	static bool IsLootCrateAllowedAt( const Vector &vecPos );
	static bool IsExplosiveBarrelAllowedAt( const Vector &vecPos );
	static bool IsBodySnatcherDestinationAllowedAt( const Vector &vecPos );
	static void	RemoveStaticVolumes();

private:
	bool					m_bActive;			// are we currently blocking spawns
	unsigned int			m_iListIndex;		// what is my index into the global dynamic no spawns volume list
	bool					m_bDynamic;
	bool					m_bAllowAliens;
	bool					m_bAllowLootCrates;
	bool					m_bAllowExplosiveBarrels;	
	bool					m_bAllowBodySnatcherDestination;
};

#endif