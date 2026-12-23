#ifndef _ASW_WEAPON_ABILITY_AIRSTRIKE_H
#define _ASW_WEAPON_ABILITY_AIRSTRIKE_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
#define CASW_Weapon_Ability_Airstrike C_ASW_Weapon_Ability_Airstrike
#else

#endif

// Calls in an airstrike on targeted location

class CASW_Weapon_Ability_Airstrike : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability_Airstrike, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ability_Airstrike();

	virtual void PrimaryAttack();

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	virtual void HaltPersistentActivity() {};

#else

#endif
};


#endif /* _INCLUDED_ASW_WEAPON_ABILITY_AIRSTRIKE_H */
