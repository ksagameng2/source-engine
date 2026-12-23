#ifndef _ASW_WEAPON_ABILITY_HORNET_BARRAGE_H
#define _ASW_WEAPON_ABILITY_HORNET_BARRAGE_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
#define CASW_Weapon_Ability_Hornet_Barrage C_ASW_Weapon_Ability_Hornet_Barrage
#else

#endif

// This is a generic ability for summoning pets and sending them commands

class CASW_Weapon_Ability_Hornet_Barrage : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability_Hornet_Barrage, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ability_Hornet_Barrage();

	virtual void PrimaryAttack();
	virtual void ItemPostFrame();

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	virtual void HaltPersistentActivity();
#else

#endif
	int GetRocketsToFire() { return m_iRocketsToFire.Get(); }
	float GetNextLaunchTime() { return m_flNextLaunchTime.Get(); }
	virtual void FireRocket();

	CNetworkVar( float, m_flNextLaunchTime );
	CNetworkVar( int, m_iRocketsToFire );
	CNetworkVar( float, m_flFireInterval );
};


#endif /* _INCLUDED_ASW_WEAPON_ABILITY_HORNET_BARRAGE_H */
