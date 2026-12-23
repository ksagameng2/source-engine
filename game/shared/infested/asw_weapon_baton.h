#ifndef _INCLUDED_ASW_WEAPON_BATON_H
#define _INCLUDED_ASW_WEAPON_BATON_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
#include "c_asw_weapon.h"
#define CASW_Weapon_Baton C_ASW_Weapon_Baton
#else
#include "asw_weapon.h"
#endif
#include "asw_weapon_melee_shared.h"

class CASW_Weapon_Baton : public CASW_Weapon_Melee
{
public:
	DECLARE_CLASS( CASW_Weapon_Baton, CASW_Weapon_Melee );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CASW_Weapon_Baton();

    virtual void    Precache( void );
	virtual bool	ShouldMarineMoveSlow();

	void OnMeleeAttackBegin( CASW_Melee_Attack *pAttack, CASW_Melee_Attack *pPrevAttack );
	void ModifyDamage( CTakeDamageInfo *pInfo );
};

#endif // _INCLUDED_ASW_WEAPON_BATON_H