#ifndef _INCLUDED_ASW_WEAPON_PARSE_H
#define _INCLUDED_ASW_WEAPON_PARSE_H
#ifdef _WIN32
#pragma once
#endif

#include "weapon_parse.h"
#include "networkvar.h"

//--------------------------------------------------------------------------------------------------------
typedef enum
{

	WEAPONTYPE_KNIFE=0,	
	WEAPONTYPE_PISTOL,
	WEAPONTYPE_SUBMACHINEGUN,
	WEAPONTYPE_RIFLE,
	WEAPONTYPE_SHOTGUN,
	WEAPONTYPE_SNIPER_RIFLE,
	WEAPONTYPE_MACHINEGUN,
	WEAPONTYPE_C4,
	WEAPONTYPE_GRENADE,
	WEAPONTYPE_UNKNOWN

} CSWeaponType;



//--------------------------------------------------------------------------------------------------------
class CASW_WeaponInfo : public FileWeaponInfo_t
{
public:
	DECLARE_CLASS_GAMEROOT( CASW_WeaponInfo, FileWeaponInfo_t );
	
	CASW_WeaponInfo();
	
	virtual void Parse( ::KeyValues *pKeyValuesData, const char *szWeaponName );


public:
	// asw:
	float				flReloadTime;
	float				m_flBaseDamage;
	int					m_iNumPellets;
	float				m_flFireRate;
	bool				m_bDamageAsSingle;
	bool				m_bDamageAsHealth;
	char				szEquipIcon[64];
	char				szEquipLongName[64];
	char				szEquipDescription1[256];
	char				szEquipDescription2[256];
	char				szEquipDescription3[256];
	char				szEquipDescription4[256];
	char				szAmmoIcon[64];
	char				szAmmo2Icon[64];
	char				szDamageString[64];  // the string displayed in the DPS section 100 "Damage Per Second" or 35 "Healing", etc
	bool				m_bExtra;	// is this an extra item or not
	bool				m_bShowCharges;	//whether this item shows charges on the left side HUD thing or not
	bool				m_bIsConsumable;	//whether this item is consumable or not
	bool				m_bOffhandActivate;	// can you activate this weapon even when it isn't your current
	int					m_iHUDIconOffsetX, m_iHUDIconOffsetY;
	int					m_iHUDNumberOffsetX, m_iHUDNumberOffsetY;
	// skill reqs
	/*
	bool		m_bTech;
	bool		m_bFirstAid;
	bool		m_bSpecialWeapons;
	bool		m_bOfficer;
	bool		m_bTechOrMedic;
	bool		m_bRequiresOfficerOrSpecialWeapons;
	*/
	bool		m_bUnique;	// can only hold 1 of this weapon
	bool		m_bSpecialAbility;	// class's special ability - you can only have one, can't drop it and can't move it out of the hotbar
	bool		m_bNonActiveItem;  //  NonActiveItems are items that cannot be wielded or selected (ammo, quest items, etc)
	bool		m_bConstantDamage; 	// if flagged, weapons won't show the "Round per sec." line, instead will show damage lines as "Damage per sec."
	float				m_fFlinchChance;		// chance of this weapon putting the drone into a flinch
	float				m_fStoppingPowerFlinchBonus;	// bonus to the flinch chance per stopping power skill point
	int		m_iShowBulletsOnHUD;
	int		m_iShowClipsOnHUD;
	int		m_iShowGrenadesOnHUD;
	bool m_bHideRightHand;
	bool m_bHideHead;
	bool m_bAnimationFromMarine;			// this weapon gets its animation sequence and cycle from the marine holding it
	const char *m_szFallbackAnimation;		// animation to play when marine is playing an animation that this weapon doesn't have

	int m_iPlayerModelSkin;
	int m_iWorldModelSkin;

	// sounds
	char				m_szPickupSound[256];
	char				m_szLootDropSound[256];
};


#endif // _INCLUDED_ASW_WEAPON_PARSE_H
