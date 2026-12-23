#ifndef _ASW_WEAPON_HOPPERMINE_H
#define _ASW_WEAPON_HOPPERMINE_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
	#define CASW_Weapon_HopperMine C_ASW_Weapon_HopperMine
	#define CASW_HopperMine C_ASW_HopperMine
	#include "c_asw_hopper_mine.h"
#else
	#include "asw_hopper_mine.h"
#endif

class CASW_Hopper_Mine;

class CASW_Weapon_HopperMine : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_HopperMine, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	virtual void Precache();

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		virtual void PrimaryAttack( void );
		virtual void DropHopMine( void );

		virtual CASW_HopperMine* CreateProjectile( const Vector &vecSrc, const QAngle &angles, const Vector &vecVel, 
							const AngularImpulse &rotSpeed, CBaseEntity *pOwner );

		virtual float GetThrowSpeed( void );
	#else
	
	#endif

	EHANDLE m_hCurrentActiveHopperMine;
};



#endif /* _ASW_WEAPON_HOPPERMINE_H */
