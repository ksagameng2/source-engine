#ifndef _DEFINED_ASW_WEAPON_PISTOL_H
#define _DEFINED_ASW_WEAPON_PISTOL_H
#pragma once

#ifdef CLIENT_DLL
#include "c_asw_weapon.h"
#define CASW_Weapon_Pistol C_ASW_Weapon_Pistol

#else
#include "asw_weapon.h"
#include "npc_combine.h"
#endif

#include "basegrenade_shared.h"

enum ASW_Weapon_PistolHand_t
{
	ASW_WEAPON_PISTOL_RIGHT,
	ASW_WEAPON_PISTOL_LEFT
};

class CASW_Weapon_Pistol : public CASW_Weapon
{
public:
	DECLARE_CLASS( CASW_Weapon_Pistol, CASW_Weapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Pistol();
	virtual ~CASW_Weapon_Pistol();
	void Precache();

	int		GetMinBurst( void ) { return 3; }
	int		GetMaxBurst( void ) { return 5; }
	float	GetFireRate( void );
	
	void ItemPostFrame();
	Activity	GetPrimaryAttackActivity( void );
	virtual bool ShouldMarineMoveSlow();

	virtual bool DestroyOnButtonRelease() { return true; }  // whether this item should destroy on release of the fire button or not

	void	PrimaryAttack();
	int ASW_SelectWeaponActivity(int idealActivity);
	//virtual float GetWeaponDamage();
	virtual int AmmoClickPoint() { return 2; }
	virtual const char* GetUTracerType();

	virtual const Vector& GetBulletSpread( void )
	{
		static Vector cone;
		cone = vec3_origin;
		return cone;
	}

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }

		virtual bool IsRapidFire() { return false; }
		virtual float GetMadFiringBias() { return 0.2f; }	// scales the rate at which the mad firing counter goes up when we shoot aliens with this weapon
	#else
		virtual const char* GetPartialReloadSound(int iPart);
	#endif

protected:
	CNetworkVar( float, m_fSlowTime );	// marine moves slow until this moment
	float	m_flSoonestPrimaryAttack;
	ASW_Weapon_PistolHand_t m_currentPistol;
};


#endif /* _DEFINED_ASW_WEAPON_PISTOL_H */
