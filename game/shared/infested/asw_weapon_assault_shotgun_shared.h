#ifndef _INCLUDED_ASW_WEAPON_SHOTGUN_ASSAULT_H
#define _INCLUDED_ASW_WEAPON_SHOTGUN_ASSAULT_H
#pragma once

#include "asw_weapon_shotgun_shared.h"

#ifdef CLIENT_DLL
	#define CASW_Weapon_Assault_Shotgun C_ASW_Weapon_Assault_Shotgun
#else
	#include "npc_combine.h"
#endif

class CASW_Weapon_Assault_Shotgun : public CASW_Weapon_Shotgun
{
public:
	DECLARE_CLASS( CASW_Weapon_Assault_Shotgun, CASW_Weapon_Shotgun );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Assault_Shotgun();
	virtual ~CASW_Weapon_Assault_Shotgun();
	void Precache();

	virtual int GetNumPellets();
	virtual int AmmoClickPoint() { return 2; }

	virtual void SecondaryAttack();	

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		virtual float GetMadFiringBias() { return 1.0f; }	// scales the rate at which the mad firing counter goes up when we shoot aliens with this weapon
	#else
		virtual const char* GetPartialReloadSound(int iPart);
		virtual float GetMuzzleFlashScale();
	#endif

	virtual bool ShouldMarineMoveSlow();

	virtual float GetWeaponRange( void ) { return 500; }
};


#endif /* _INCLUDED_ASW_WEAPON_SHOTGUN_ASSAULT_H */
