#ifndef _INCLUDED_ASW_WEAPON_PRIFLE_H
#define _INCLUDED_ASW_WEAPON_PRIFLE_H
#pragma once

#ifdef CLIENT_DLL
	#define CASW_Weapon_PRifle C_ASW_Weapon_PRifle
	#include "c_asw_weapon_rifle.h"
#else
	#include "npc_combine.h"
	#include "asw_weapon_rifle.h"
#endif

class CASW_Weapon_PRifle : public CASW_Weapon_Rifle
{
public:
	DECLARE_CLASS( CASW_Weapon_PRifle, CASW_Weapon_Rifle );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_PRifle();
	virtual ~CASW_Weapon_PRifle();
	void Precache();

	virtual const float GetAutoAimAmount() { return 0.26f; }
	virtual void SecondaryAttack();

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();		
	#else
		virtual const char* GetPartialReloadSound(int iPart);
	#endif
};


#endif /* _INCLUDED_ASW_WEAPON_PRIFLE_H */
