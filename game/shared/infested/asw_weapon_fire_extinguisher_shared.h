#ifndef _INCLUDED_ASW_WEAPON_FIRE_EXTINGUISHER_H
#define _INCLUDED_ASW_WEAPON_FIRE_EXTINGUISHER_H
#pragma once

#ifdef CLIENT_DLL
#include "c_asw_weapon.h"
#define CASW_Weapon_FireExtinguisher C_ASW_Weapon_FireExtinguisher

#else
#include "asw_weapon.h"
#include "npc_combine.h"
#endif

#include "basegrenade_shared.h"

class CASW_Weapon_FireExtinguisher : public CASW_Weapon
{
public:
	DECLARE_CLASS( CASW_Weapon_FireExtinguisher, CASW_Weapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_FireExtinguisher();
	virtual ~CASW_Weapon_FireExtinguisher();
	void Precache();

	virtual void Spawn();
#ifdef CLIENT_DLL
	virtual void ClientThink();
#endif
	virtual bool DestroyOnButtonRelease() { return true; }  // whether this item should destroy on release of the fire button or not

	int		GetMinBurst( void ) { return 1; }
	int		GetMaxBurst( void ) { return 3; }
	
	Activity	GetPrimaryAttackActivity( void );

	void	PrimaryAttack();

	virtual float GetWeaponRange( void ) { return 240; }

	virtual const Vector& GetBulletSpread( void )
	{
		static Vector cone;
		
		//cone = Vector( 200,200,200 );
		//cone = VECTOR_CONE_20DEGREES;
		//cone.z *= 0.5f;
		cone = Vector(0,0,0);

		return cone;
	}

	enum
	{
		EXTINGUISHER_PROJECTILE_AIR_VELOCITY = 400,
	};

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }
	#else
		virtual bool ShouldMarineFireExtinguish(); // if true, the marine emits flames from his flame emitter
	#endif

	virtual bool IsOffensiveWeapon() { return false; }

	float m_flLastFireTime;

#ifdef CLIENT_DLL
	CUtlReference<CNewParticleEffect> pEffect;	
#endif
};


#endif /* _INCLUDED_ASW_WEAPON_FIRE_EXTINGUISHER_H */
