#ifndef _DEFINED_ASW_PICKUP_EQUIPMENT_H
#define _DEFINED_ASW_PICKUP_EQUIPMENT_H

#include "asw_pickup_weapon.h"
#include "asw_shareddefs.h"

class CASW_Player;
class CASW_Weapon;
class CASW_Marine;

class CASW_Pickup_Weapon_Medkit : public CASW_Pickup_Weapon
{
public:
	DECLARE_CLASS( CASW_Pickup_Weapon_Medkit, CASW_Pickup_Weapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual const char* GetWeaponClass() { return "asw_weapon_medkit"; }
};

class CASW_Pickup_Weapon_Sentry : public CASW_Pickup_Weapon
{
public:
	DECLARE_CLASS( CASW_Pickup_Weapon_Sentry, CASW_Pickup_Weapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual const char* GetWeaponClass() { return "asw_weapon_sentry"; }
};

class CASW_Pickup_Weapon_Ammo_Bag : public CASW_Pickup_Weapon
{
public:
	DECLARE_CLASS( CASW_Pickup_Weapon_Ammo_Bag, CASW_Pickup_Weapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CASW_Pickup_Weapon_Ammo_Bag();
	virtual void Precache( void );
	virtual void Spawn( void );
	virtual const char* GetWeaponClass() { return "asw_weapon_ammo_bag"; }
	virtual void InitFrom(CASW_Marine* pMarine, CASW_Weapon* pWeapon);
	virtual void InitWeapon(CASW_Marine* pMarine, CASW_Weapon* pWeapon);

	int m_iAmmoCount[ASW_AMMO_BAG_SLOTS];
};

class CASW_Pickup_Weapon_Medical_Satchel : public CASW_Pickup_Weapon
{
public:
	DECLARE_CLASS( CASW_Pickup_Weapon_Medical_Satchel, CASW_Pickup_Weapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual const char* GetWeaponClass() { return "asw_weapon_medical_satchel"; }
};

class CASW_Pickup_Weapon_Stim : public CASW_Pickup_Weapon
{
public:
	DECLARE_CLASS( CASW_Pickup_Weapon_Stim, CASW_Pickup_Weapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual const char* GetWeaponClass() { return "asw_weapon_stim"; }
};

class CASW_Pickup_Weapon_Flares : public CASW_Pickup_Weapon
{
public:
	DECLARE_CLASS( CASW_Pickup_Weapon_Flares, CASW_Pickup_Weapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual const char* GetWeaponClass() { return "asw_weapon_flares"; }
};

class CASW_Pickup_Weapon_Mines : public CASW_Pickup_Weapon
{
public:
	DECLARE_CLASS( CASW_Pickup_Weapon_Mines, CASW_Pickup_Weapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual const char* GetWeaponClass() { return "asw_weapon_mines"; }
};

class CASW_Pickup_Weapon_Flashlight : public CASW_Pickup_Weapon
{
public:
	DECLARE_CLASS( CASW_Pickup_Weapon_Flashlight, CASW_Pickup_Weapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual const char* GetWeaponClass() { return "asw_weapon_flashlight"; }
};

class CASW_Pickup_Weapon_Welder : public CASW_Pickup_Weapon
{
public:
	DECLARE_CLASS( CASW_Pickup_Weapon_Welder, CASW_Pickup_Weapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual const char* GetWeaponClass() { return "asw_weapon_welder"; }
};

#endif /* _DEFINED_ASW_PICKUP_EQUIPMENT_H */