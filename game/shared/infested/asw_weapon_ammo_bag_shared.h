#ifndef _INCLUDED_ASW_WEAPON_AMMO_BAG_H
#define _INCLUDED_ASW_WEAPON_AMMO_BAG_H
#pragma once

#ifdef CLIENT_DLL
#include "c_asw_weapon.h"
#include "c_asw_marine.h"
#define CASW_Weapon_Ammo_Bag C_ASW_Weapon_Ammo_Bag
#else
#include "asw_weapon.h"
#include "asw_marine.h"
#include "npc_combine.h"
#endif

#include "asw_shareddefs.h"
#include "basegrenade_shared.h"

// ammo bag stores clips for a number of different weapons
//   holding marine can reload from the bag
//   holding marine can give ammo clips to nearby marines

class CASW_Weapon_Ammo_Bag : public CASW_Weapon
{
public:
	DECLARE_CLASS( CASW_Weapon_Ammo_Bag, CASW_Weapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ammo_Bag();
	virtual ~CASW_Weapon_Ammo_Bag();
	void Precache();

	int		GetMinBurst( void ) { return 1; }
	int		GetMaxBurst( void ) { return 1; }
	
	Activity	GetPrimaryAttackActivity( void );

	void	PrimaryAttack();
	void	ItemPostFrame();
	void	GiveAmmoTo(CASW_Marine *pTarget);
	void	DeploySentry();

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }

		virtual void ServerThrowAmmo(int iTargetMarine, int iAmmoType);
		void GiveClipTo(CASW_Marine *pTargetMarine, int iAmmoType, bool bSuppressSound=false);
		virtual void OnMarineDamage(const CTakeDamageInfo &info);	// marine was hurt when holding this weapon
		float m_fBurnDamage;

		virtual int AddAmmo(int iBullets, int iAmmoIndex);
		virtual bool DropAmmoPickup(int iAmmoType);
	#else
		virtual void Spawn();
		virtual void ClientThink();
		void ClientThrowAmmo();
		virtual void MouseOverEntity(C_BaseEntity *pEnt, Vector vecCrosshairAimingPos);
	#endif

	virtual bool IsOffensiveWeapon() { return false; }

	bool CanGiveAmmoToWeapon(CASW_Weapon *pWeapon);
	bool BagHasAmmo(int iAmmoType);
	int NumClipsForWeapon(CASW_Weapon *pWeapon);
	int FindBagIndexForAmmoType(int iAmmoType);
	int SelectAmmoTypeToGive(CASW_Marine *pOtherMarine);
	bool HasRoomForAmmo(int iAmmoType);

	float m_fNextThrowAmmoTime;	// stores whether we were clicking to throw ammo or not on the last frame

	virtual int AmmoCount(int index);
	virtual int MaxAmmoCount(int index);

	CNetworkArray(int, m_AmmoCount, ASW_AMMO_BAG_SLOTS);
	CNetworkVar(bool, m_bThrowAmmo);
	int m_MaxAmmoCount[ASW_AMMO_BAG_SLOTS];

	void DebugContents();

	int m_iAmmoType[ASW_AMMO_BAG_SLOTS];
	char m_szWeaponClass[ASW_AMMO_BAG_SLOTS][64];
	char m_szAmmoClass[ASW_AMMO_BAG_SLOTS][64];

	enum {
		ASW_BAG_SLOT_RIFLE = 0,
		ASW_BAG_SLOT_AUTOGUN,
		ASW_BAG_SLOT_SHOTGUN,
		ASW_BAG_SLOT_ASSAULT_SHOTGUN,		
		ASW_BAG_SLOT_FLAMER,
		//ASW_BAG_SLOT_RAILGUN,
		ASW_BAG_SLOT_PDW,
		ASW_BAG_SLOT_PISTOL
	};
};


#endif /* _INCLUDED_ASW_WEAPON_AMMO_BAG_H */
