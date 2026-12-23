#ifndef _DEFINED_ASW_AMMO_H
#define _DEFINED_ASW_AMMO_H
#pragma once


#include "asw_ammo_shared.h"
#include "asw_weapon.h"
#include "iasw_server_usable_entity.h"
#include "asw_marine_shared.h"


class CASW_Player;


class CASW_Ammo : public CASW_Weapon
{
public:	
	DECLARE_CLASS( CASW_Ammo, CASW_Weapon );	
	DECLARE_SERVERCLASS();

	CASW_Ammo();

	virtual void Spawn( void );

	virtual void DefaultTouch( CBaseEntity *pOther );

	void	PrimaryAttack();
	virtual bool IsOffensiveWeapon() { return false; }
	virtual bool ASWCanBeSelected() { return false; }

	virtual void ActivateUseIcon(CASW_Player* pPlayer);	// player has used this item
	virtual bool AllowedToPickup(CASW_Marine *pMarine);
	//virtual const char* GetItemAmmoClass() { return "asw_item_ammoclip"; }
	//virtual const char* GetAmmoClassName() { return m_szAmmoClass; }
	void GiveClipTo(CASW_Marine *pTargetMarine, CASW_Weapon *pWeapon, bool bSuppressSound=false);

	virtual int AddClips(int iClips);
	virtual int SetClips(int iClips);
	virtual int RemoveClips(int iClips);
	//virtual bool DropAmmoPickup(int iAmmoType);
	bool CanGiveClipToWeapon(CASW_Weapon *pWeapon);

	virtual bool CanTouchToPickup()	{ return true; }

	virtual int GetClipCount() { return m_iClipCount; }
	virtual int GetMaxClipCount() { return m_iMaxClipCount; }
	virtual int GetAmmoType() { return m_iAmmoIndex; }

	virtual void CopyInfoFromOther( CASW_Ammo *otherAmmo );

	/// instantiate a clip/box of ammo given (eg) the result of CBaseCombatWeapon::GetPrimaryAmmoType():
	static CASW_Ammo* CreateAmmoFromAmmoType( int nAmmoType );

	CNetworkVar(int, m_iClipCount);
	CNetworkVar(int, m_iMaxClipCount);

	int m_iAmmoIndex;
};

class CASW_Ammo_Rifle : public CASW_Ammo
{
public:
	DECLARE_CLASS( CASW_Ammo_Rifle, CASW_Ammo );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn( void );
};

class CASW_Ammo_Autogun : public CASW_Ammo
{
public:
	DECLARE_CLASS( CASW_Ammo_Autogun, CASW_Ammo );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn( void );
};

class CASW_Ammo_Shotgun : public CASW_Ammo
{
public:
	DECLARE_CLASS( CASW_Ammo_Shotgun, CASW_Ammo );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn( void );
};

class CASW_Ammo_Fuel : public CASW_Ammo
{
public:
	DECLARE_CLASS( CASW_Ammo_Fuel, CASW_Ammo );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn( void );
};

class CASW_Ammo_Pistol : public CASW_Ammo
{
public:
	DECLARE_CLASS( CASW_Ammo_Pistol, CASW_Ammo );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn( void );
};

class CASW_Ammo_Railgun : public CASW_Ammo
{
public:
	DECLARE_CLASS( CASW_Ammo_Railgun, CASW_Ammo );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn( void );
};

class CASW_Ammo_PDW : public CASW_Ammo
{
public:
	DECLARE_CLASS( CASW_Ammo_PDW, CASW_Ammo );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn( void );
};

class CASW_Ammo_Explosive : public CASW_Ammo
{
public:
	DECLARE_CLASS( CASW_Ammo_Explosive, CASW_Ammo );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn( void );
};

#endif /* _DEFINED_ASW_AMMO_H */
