#ifndef _INCLUDED_ASW_WEAPON_ABILITY_SUMMON_BOMB_H
#define _INCLUDED_ASW_WEAPON_ABILITY_SUMMON_BOMB_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
#define CASW_Weapon_Ability_Summon_Bomb C_ASW_Weapon_Ability_Summon_Bomb
#else
#endif

#include "basegrenade_shared.h"

class CASW_Weapon_Ability_Summon_Bomb : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability_Summon_Bomb, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ability_Summon_Bomb();
	virtual ~CASW_Weapon_Ability_Summon_Bomb();

	virtual void Precache();
	
	void	PrimaryAttack();

#if 0 // not needed just now
	virtual const Vector& GetBulletSpread( void )
	{
		static Vector cone;
		cone = Vector(0,0,0);
		return cone;
	}
#endif

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	virtual void InitAbilityData();

	// int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }
	virtual void HaltPersistentActivity() {};

protected:
	int m_nBombType;
#else
#endif

};


#endif /* _INCLUDED_ASW_WEAPON_ABILITY_SUMMON_BOMB_H */
