#ifndef _INCLUDED_ASW_WEAPON_STIM_H
#define _INCLUDED_ASW_WEAPON_STIM_H
#pragma once

#ifdef CLIENT_DLL
#define CASW_Weapon_Stim C_ASW_Weapon_Stim

#else
#include "npc_combine.h"
#endif
#include "asw_weapon_ability_shared.h"

#include "basegrenade_shared.h"

class CASW_Weapon_Stim : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Stim, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Stim();
	virtual ~CASW_Weapon_Stim();
	void Precache();

	int		GetMinBurst( void ) { return 1; }
	int		GetMaxBurst( void ) { return 1; }
	
	Activity	GetPrimaryAttackActivity( void );

	void	PrimaryAttack();
	void	InjectStim();
	bool	OffhandActivate();
	virtual bool ShouldMarineMoveSlow() { return false; }	// firing stims doesn't slow the marine down

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }	
		virtual void HaltPersistentActivity() {}; // seems like stim should linger on even after the medic has croaked
	#endif
	virtual bool IsOffensiveWeapon() { return false; }
};


#endif /* _INCLUDED_ASW_WEAPON_STIM_H */
