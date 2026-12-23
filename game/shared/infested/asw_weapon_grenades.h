#ifndef _INCLUDED_ASW_WEAPON_GRENADES_H
#define _INCLUDED_ASW_WEAPON_GRENADES_H
#pragma once

#ifdef CLIENT_DLL
#include "c_asw_weapon.h"
#define CASW_Weapon_Grenades C_ASW_Weapon_Grenades

#else
#include "asw_weapon.h"
#include "npc_combine.h"
#endif

#include "basegrenade_shared.h"

class CASW_Weapon_Grenades : public CASW_Weapon
{
public:
	DECLARE_CLASS( CASW_Weapon_Grenades, CASW_Weapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Grenades();
	virtual ~CASW_Weapon_Grenades();
	void Precache();

	int		GetMinBurst( void ) { return 1; }
	int		GetMaxBurst( void ) { return 1; }
	bool	Reload();
	void	ItemPostFrame();
	virtual bool ShouldMarineMoveSlow() { return false; }	// throwing grenades doesn't slow the marine down
	
	//Activity	GetPrimaryAttackActivity( void );
	//virtual int ASW_SelectWeaponActivity(int idealActivity);
	virtual int AmmoClickPoint() { return 0; }

	void	PrimaryAttack();

	virtual const Vector& GetBulletSpread( void )
	{
		static Vector cone;
		cone = Vector(0,0,0);
		return cone;
	}
	virtual bool OffhandActivate();
	//virtual void DelayedAttack();

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }
	#else
	
	#endif

	virtual bool IsOffensiveWeapon() { return false; }

	float m_flLastFireTime;
	float	m_flSoonestPrimaryAttack;	

	// this is a temporary hack to hardcode a constant damage and radius for the grenades
	// while the skill system is being worked on. 
	// These should go away no later than June 2009: they're here to make obvious what
	// code needs to be changed when we un-hardcode this data.
	static const float sm_fGrenadeDamage;
	static const float sm_fGrenadeRadius;

};


#endif /* _INCLUDED_ASW_WEAPON_GRENADES_H */
