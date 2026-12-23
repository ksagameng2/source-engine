#ifndef _INCLUDED_ASW_WEAPON_FLECHETTE_H
#define _INCLUDED_ASW_WEAPON_FLECHETTE_H
#pragma once

#ifdef CLIENT_DLL
	#define CASW_Weapon_Flechette C_ASW_Weapon_Flechette
	#include "c_asw_weapon_rifle.h"
#else
	#include "npc_combine.h"
	#include "asw_weapon_rifle.h"
#endif

class CASW_Weapon_Flechette : public CASW_Weapon_Rifle
{
public:
	DECLARE_CLASS( CASW_Weapon_Flechette, CASW_Weapon_Rifle );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Flechette();
	virtual ~CASW_Weapon_Flechette();
	void Precache();

	virtual void PrimaryAttack();
	virtual void SecondaryAttack();

	virtual bool DestroyOnButtonRelease() { return true; }  // whether this item should destroy on release of the fire button or not

	// aiming grenades at the ground
	virtual bool SupportsGroundShooting() { return false; }
};

#endif /* _INCLUDED_ASW_WEAPON_FLECHETTE_H */
