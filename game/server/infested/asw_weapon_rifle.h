#ifndef _INCLUDED_ASW_WEAPON_RIFLE_H
#define _INCLUDED_ASW_WEAPON_RIFLE_H
#pragma once

#include "asw_weapon_rifle_shared.h"
#include "asw_weapon.h"
#include "basegrenade_shared.h"
#include "npc_combine.h"

class CASW_Weapon_Rifle : public CASW_Weapon
{
public:
	DECLARE_CLASS( CASW_Weapon_Rifle, CASW_Weapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CASW_Weapon_Rifle();
	virtual ~CASW_Weapon_Rifle();	

	void	Precache( void );
	
	void	SecondaryAttack( void );
	virtual bool SupportsBayonet();

	const char *GetTracerType( void ) { return "ASWTracer"; }

	int		GetMinBurst( void ) { return 1; }
	int		GetMaxBurst( void ) { return 1; }

	int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }
	
	void	DoImpactEffect( trace_t &tr, int nDamageType );

	virtual const Vector& GetBulletSpread( void )
	{
		static Vector cone = VECTOR_CONE_1DEGREES;
		return cone;
	}

	virtual const float GetAutoAimAmount() { return AUTOAIM_2DEGREES * 0.3f; }
	virtual bool ShouldFlareAutoaim() { return true; }
};


#endif /* _INCLUDED_ASW_WEAPON_RIFLE_H */
