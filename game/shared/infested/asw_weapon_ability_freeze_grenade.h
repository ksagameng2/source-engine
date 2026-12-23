#ifndef _INCLUDED_ASW_WEAPON_ABILITY_FREEZE_GRENADE_H
#define _INCLUDED_ASW_WEAPON_ABILITY_FREEZE_GRENADE_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
#define CASW_Weapon_Ability_Freeze_Grenade C_ASW_Weapon_Ability_Freeze_Grenade
#else
#endif

#include "basegrenade_shared.h"

class CASW_Weapon_Ability_Freeze_Grenade : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability_Freeze_Grenade, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ability_Freeze_Grenade();
	virtual ~CASW_Weapon_Ability_Freeze_Grenade();
	
	void	PrimaryAttack();

	virtual const Vector& GetBulletSpread( void )
	{
		static Vector cone;
		cone = Vector(0,0,0);
		return cone;
	}

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }
		virtual void HaltPersistentActivity() {};
	#else
	
	#endif

	float	m_flSoonestPrimaryAttack;	

	// this is a temporary hack to hardcode a constant damage and radius for the grenades
	// while the skill system is being worked on. 
	// These should go away no later than June 2009: they're here to make obvious what
	// code needs to be changed when we un-hardcode this data.
	static const float sm_fGrenadeDamage;
	static const float sm_fGrenadeRadius;

};


#endif /* _INCLUDED_ASW_WEAPON_ABILITY_FREEZE_GRENADE_H */
