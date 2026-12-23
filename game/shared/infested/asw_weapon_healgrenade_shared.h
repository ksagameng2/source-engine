#ifndef _ASW_WEAPON_HEALGRENADE_H
#define _ASW_WEAPON_HEALGRENADE_H
#pragma once

#include "asw_weapon_ability_aoe_shared.h"

#ifdef CLIENT_DLL
	#define CASW_Weapon_HealGrenade C_ASW_Weapon_HealGrenade
#endif

#include "basegrenade_shared.h"

class CASW_Weapon_HealGrenade : public CASW_Weapon_Ability_AOE
{
public:
	DECLARE_CLASS( CASW_Weapon_HealGrenade, CASW_Weapon_Ability_AOE );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	virtual void Precache();

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		virtual CASW_AOEGrenade_Projectile* CreateProjectile( const Vector &vecSrc, const QAngle &angles, const Vector &vecVel, 
							const AngularImpulse &rotSpeed, CBaseEntity *pOwner );

		virtual void HaltPersistentActivity() {};
	#else
	
	#endif

	virtual float GetRefireTime( void );
};


#endif /* _ASW_WEAPON_HEALGRENADE_H */
