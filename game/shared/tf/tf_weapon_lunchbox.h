//====== Copyright © 1996-2008, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================
#ifndef TF_WEAPON_LUNCHBOX_H
#define TF_WEAPON_LUNCHBOX_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase.h"

// Client specific.
#ifdef CLIENT_DLL
#define CTFLunchBox C_TFLunchBox
#endif

//=============================================================================
//
// TF Weapon Flare gun.
//
class CTFLunchBox : public CTFWeaponBase
{
public:

	DECLARE_CLASS( CTFLunchBox, CTFWeaponBase );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CTFLunchBox();

	virtual int		GetWeaponID( void ) const			{ return TF_WEAPON_LUNCHBOX; }
	virtual void	PrimaryAttack();

private:
	CTFLunchBox( const CTFLunchBox & ) {}
};

#endif // TF_WEAPON_LUNCHBOX_H
