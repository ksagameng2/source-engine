//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
//
//=============================================================================

#ifndef ASW_MARINE_INVENTORY_H
#define ASW_MARINE_INVENTORY_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_bag_inventory.h"

class CASW_Player;
class CASW_Marine;
class CASW_Marine_Resource;
class CASW_Weapon;

//-----------------------------------------------------------------------------
//		Marine inventory is the slots that are stored with each persistent profile
//		(the equip, belt and upgrade slots)
//-----------------------------------------------------------------------------
class CASW_MarineInventory : public CASW_BagInventory
{
	DECLARE_CLASS( CASW_MarineInventory, CASW_BagInventory );

public:
#ifdef GAME_DLL
	CASW_MarineInventory();

	void GiveInventoryToMarine( CASW_Marine *pMarine );
	void GiveAmmoForChosenWeapons( CASW_Marine *pMarine, CASW_Weapon *pWeapon );
	const char* GetDefaultHelmetFor( CASW_Marine *pMarine );
	const char* GetDefaultLegsFor( CASW_Marine *pMarine );
	const char* GetDefaultShouldersFor( CASW_Marine *pMarine );

	//void RemoveIllegalSuitPieces( ASW_Marine_Class marineClass );
	//void MoveBeltItemsToBackpack();

	CASW_Marine_Resource *GetMarineResource() { return m_hMarineResource; }
	void SetMarineResource( CASW_Marine_Resource *pMR ) { m_hMarineResource = pMR; }
#else
	CASW_MarineInventory( int iPersistentMarineID );

protected:
	virtual void		ItemHasBeenUpdated( CScriptCreatedItem *pItem );
#endif

public:
	void SetPersistentMarineID( int iPersistentMarineID );
	int GetPersistentMarineID() { return m_iPersistentMarineID; }
	virtual void InventoryReceived( EItemRequestResult eResult, int iItems );

	virtual bool IsItemAllowedInPosition( CScriptCreatedItem *pItem, int iPosition );

protected:
	int m_iPersistentMarineID;

#ifdef GAME_DLL
	//bool m_bMovingBeltItemsToBackpack;
	CHandle<CASW_Marine_Resource> m_hMarineResource;
#endif
};

#endif // ASW_MARINE_INVENTORY_H