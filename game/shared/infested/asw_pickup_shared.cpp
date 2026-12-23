#include "cbase.h"

#ifdef CLIENT_DLL
	#include "c_asw_player.h"
	#include "c_asw_weapon.h"
	#include "c_asw_marine.h"
	#include "c_asw_pickup.h"
	#include "c_asw_pickup_weapon.h"
	#include "c_asw_ammo.h"
	#define CASW_Pickup_Weapon C_ASW_Pickup_Weapon
#else
	#include "asw_marine.h"
	#include "asw_player.h"
	#include "asw_weapon.h"
	#include "asw_pickup.h"
	#include "asw_pickup_weapon.h"
	#include "asw_ammo.h"
#endif

#include "asw_gamerules.h"
//#include "asw_item_ammoclip_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

bool CASW_Ammo::AllowedToPickup(CASW_Marine *pMarine)
{
	if (!pMarine)
		return false;
// we're going to let all classes pickup ammo for now so they can store it in their inventory
	/*
	if (!ASWGameRules()->MarineCanPickupAmmo(pMarine, this))
	{
		if (!ASWGameRules()->MarineHasRoomInAmmoBag(pMarine, m_iAmmoIndex))
			return false;
	}
*/
	// here is where we check if there is enough room in their inventory to pick the ammo up
	// ammo derives from CASW_Weapon so we use this to check if we already have a stack of these clips
	// we only support carrying one stack at a time right now
	// eventually, we'll want to go through the list of inventory items and check how many stacks 
	// we currently have
	int weaponCount = pMarine->WeaponCount();
	CASW_Ammo* pClip;
	int iEmptySpot = 0;
	// start at 3 so we skip over the weapons
	for ( int i=3 ; i < weaponCount; i++ )
	{
		pClip = pMarine->GetASWEquippedAmmo(i);
		if ( pClip && (pClip->GetAmmoType() == m_iAmmoIndex) && (pClip->GetClipCount() < pClip->GetMaxClipCount()) )
		{
			return true;
		}
		else
		{
			iEmptySpot = i;
		}
	}

	if ( iEmptySpot > 0 )
		return true;

	return false;
}

bool CASW_Pickup_Weapon::AllowedToPickup(CASW_Marine *pMarine)
{
	if (!pMarine || !ASWGameRules() || !pMarine->GetMarineResource())
		return false;

	// check if we're swapping for an existing item
	/*
	int index = pMarine->GetWeaponPositionForPickup(GetWeaponClass());	
	CASW_Weapon* pWeapon = pMarine->GetASWWeapon(index);
	const char* szSwappingClass = pWeapon ? pWeapon->GetClassname() : "";
	*/

	// first check if the gamerules will allow it
	// REMOVED since we don't have asw_pickup style weapons anymore
	//bool bAllowed = ASWGameRules()->MarineCanEquip(pMarine->GetMarineResource(), GetWeaponClass(), szSwappingClass);

	return true;
}