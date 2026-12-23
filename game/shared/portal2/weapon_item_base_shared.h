//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef WEAPON_ITEM_BASE_SHARED_H
#define WEAPON_ITEM_BASE_SHARED_H

#ifdef _WIN32
#pragma once
#endif


#include "weapon_portalbasecombatweapon.h"


#ifdef CLIENT_DLL
	#define CWeaponItemBase C_WeaponItemBase
#endif // CLIENT_DLL


class CWeaponItemBase : public CBasePortalCombatWeapon
{
#ifndef CLIENT_DLL
	DECLARE_DATADESC();
#endif

public:
	DECLARE_CLASS( CWeaponItemBase, CBasePortalCombatWeapon );

	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

public:

	CWeaponItemBase(void);

	virtual void Spawn( void );

	virtual bool ShouldDrawCrosshair( void ) { return true; }
	virtual bool IsAlwaysActive( void ) { return true; }

	bool Reload( void ) { return true; }
	void FillClip( void ) {};

	void DryFire( void ) {}
	void UseDeny( void ) {}
	virtual float GetFireRate( void ) { return 0.7; }
	void WeaponIdle( void ) {}

	void PrimaryAttack( void ) {}
	void SecondaryAttack( void ) {}

#ifndef CLIENT_DLL
	void ThinkIdle( void );
	int GetWeaponID( void ) const { return WEAPON_WEARABLE; }
#else

	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual void ClientThink( void );
#endif

private:
	CWeaponItemBase( const CWeaponItemBase & );

};


#endif // WEAPON_ITEM_BASE_SHARED_H
