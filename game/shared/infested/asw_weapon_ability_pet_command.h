#ifndef _ASW_WEAPON_ABILITY_PET_COMMAND_H
#define _ASW_WEAPON_ABILITY_PET_COMMAND_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
#define CASW_Weapon_Ability_Pet_Command C_ASW_Weapon_Ability_Pet_Command
#else

#endif

// This is a generic ability for summoning pets and sending them commands

class CASW_Weapon_Ability_Pet_Command : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability_Pet_Command, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ability_Pet_Command();

	virtual void PrimaryAttack();

	virtual void InitAbilityData();

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	virtual void HaltPersistentActivity();

protected:
	void DestroyPet(); /// find my marine and destroy its pet, if one exists.
#else
#endif

	const char *m_pszCommand;
	const char *m_pszOptions;
};


#endif /* _INCLUDED_ASW_WEAPON_ABILITY_PET_COMMAND_H */
