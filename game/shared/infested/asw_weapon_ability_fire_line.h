#ifndef _ASW_WEAPON_ABILITY_FIRE_LINE_H
#define _ASW_WEAPON_ABILITY_FIRE_LINE_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
#define CASW_Weapon_Ability_Fire_Line C_ASW_Weapon_Ability_Fire_Line
#else

#endif

// This sends a line of burning fire out in front of the marine

class CASW_Weapon_Ability_Fire_Line : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability_Fire_Line, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ability_Fire_Line();

	virtual void PrimaryAttack();

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	virtual void HaltPersistentActivity() {};

#else
	
#endif
};


#endif /* _INCLUDED_ASW_WEAPON_ABILITY_FIRE_LINE_H */
