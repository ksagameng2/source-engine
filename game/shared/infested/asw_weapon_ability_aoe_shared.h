#ifndef _ASW_WEAPON_ABILITY_AOE_H
#define _ASW_WEAPON_ABILITY_AOE_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
	#define CASW_Weapon_Ability_AOE C_ASW_Weapon_Ability_AOE
#else
	#include "asw_aoegrenade_projectile.h"
#endif

#include "basegrenade_shared.h"


class CASW_Weapon_Ability_AOE : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability_AOE, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	virtual void ItemPostFrame();
	virtual bool ShouldMarineMoveSlow() { return false; }	// firing suitability_aoe doesn't slow the marine down
	
	virtual int ASW_SelectWeaponActivity( int idealActivity ) { return idealActivity; }
	virtual int AmmoClickPoint() { return 0; }

	virtual void PrimaryAttack( void );
	virtual void ShootGrenade( void );

	virtual const Vector& GetBulletSpread( void ) { return vec3_origin; }

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		virtual CASW_AOEGrenade_Projectile* CreateProjectile( const Vector &vecSrc, const QAngle &angles, const Vector &vecVel, 
															   const AngularImpulse &rotSpeed, CBaseEntity *pOwner );

		virtual float GetThrowSpeed( void ) { return 0.0f; }
	#else
	
	#endif

	virtual float GetRefireTime( void ) { return 1.0f; }

private:

	float m_flLastFireTime;
	float m_flSoonestPrimaryAttack;
};


#endif /* _INCLUDED_ASW_WEAPON_ABILITY_AOE_H */
