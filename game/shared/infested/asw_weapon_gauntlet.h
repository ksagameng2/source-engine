#ifndef _INCLUDED_ASW_WEAPON_GAUNTLET_H
#define _INCLUDED_ASW_WEAPON_GAUNTLET_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
#include "c_asw_weapon.h"
#define CASW_Weapon_Gauntlet C_ASW_Weapon_Gauntlet
#else
#include "asw_weapon.h"
#endif
#include "asw_weapon_melee_shared.h"

class CASW_Weapon_Gauntlet : public CASW_Weapon_Melee
{
public:
	DECLARE_CLASS( CASW_Weapon_Gauntlet, CASW_Weapon_Melee );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

    CASW_Weapon_Gauntlet(void);

    virtual void    Precache( void );
	virtual bool	ShouldMarineMoveSlow();
};

#endif // _INCLUDED_ASW_WEAPON_GAUNTLET_H