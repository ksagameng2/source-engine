#ifndef _INCLUDED_ASW_WEAPON_FLARES_H
#define _INCLUDED_ASW_WEAPON_FLARES_H
#pragma once

#include "asw_weapon_ability_shared.h"
#ifdef CLIENT_DLL
	#define CASW_Weapon_Flares C_ASW_Weapon_Flares
#endif

#include "basegrenade_shared.h"

class CASW_Weapon_Flares : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Flares, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Flares();
	virtual ~CASW_Weapon_Flares();
	void Precache();

	float	GetFireRate( void ) { return 1.4f; }
	//bool	Reload();
	virtual void	ItemPostFrame();
	
	virtual int ASW_SelectWeaponActivity(int idealActivity);
	virtual int AmmoClickPoint() { return 0; }

	void	PrimaryAttack();
	void	DelayedAttack();

	virtual const Vector& GetBulletSpread( void )
	{
		static Vector cone;
		cone = Vector(0,0,0);
		return cone;
	}

	#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	virtual void HaltPersistentActivity() {};
	#else
	
	#endif

	float m_flLastFireTime;
	float m_flSoonestPrimaryAttack;
};


#endif /* _INCLUDED_ASW_WEAPON_FLARES_H */
