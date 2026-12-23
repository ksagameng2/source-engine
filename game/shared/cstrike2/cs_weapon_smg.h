//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
//
//=============================================================================
#ifndef CS_WEAPON_SMG_H
#define CS_WEAPON_SMG_H
#ifdef _WIN32
#pragma once
#endif

#include "cs_weaponbase_gun.h"

// Client specific.
#ifdef CLIENT_DLL
#define CCSSMG C_CSSMG
#endif

//=============================================================================
//
// CS Weapon Sub-machine gun.
//
class CCSSMG : public CCSWeaponBaseGun
{
public:

	DECLARE_CLASS( CCSSMG, CCSWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CCSSMG() {}
	~CCSSMG() {}

	virtual int		GetWeaponID( void ) const			{ return CS_WEAPON_SMG; }

private:

	CCSSMG( const CCSSMG & ) {}
};

#endif // CS_WEAPON_SMG_H