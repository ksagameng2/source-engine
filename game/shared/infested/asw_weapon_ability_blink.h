#ifndef _ASW_WEAPON_ABILITY_BLINK_H
#define _ASW_WEAPON_ABILITY_BLINK_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
#define CASW_Weapon_Ability_Blink C_ASW_Weapon_Ability_Blink
#else

#endif

// Calls in an airstrike on targeted location

class CASW_Weapon_Ability_Blink : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability_Blink, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ability_Blink();
	

	virtual void PrimaryAttack();
	virtual AbilityDeny_t CanCastAbility();

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	virtual void HaltPersistentActivity() {};
#else

#endif
};


#endif /* _ASW_WEAPON_ABILITY_BLINK_H */
