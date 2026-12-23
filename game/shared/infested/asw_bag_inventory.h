//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: Container that allows client & server access to data in player inventories & loadouts
//
//=============================================================================

#ifndef ASW_BAG_INVENTORY_H
#define ASW_BAG_INVENTORY_H
#ifdef _WIN32
#pragma once
#endif

#include "item_inventory.h"

class CASW_Player;
class CASW_Marine;
class CASW_Marine_Resource;
class CASW_Weapon;

#ifdef GAME_DLL
enum AddInventoryItem_t
{
	ADD_INVENTORY_ITEM_ANY,
	ADD_INVENTORY_ITEM_ARMOR,
	ADD_INVENTORY_ITEM_WEAPON,
	ADD_INVENTORY_ITEM_AMMO,

	ADD_INVENTORY_ITEM_ANY_TOTAL
};

class CASW_Pending_New_Item
{
public:
	CASW_Pending_New_Item()
	{
		m_iPersistentMarineID = -1;
		m_iSlot = 0;
		m_szDebugMessage[0] = 0;
		m_DropSource = ASW_DS_NONE;
	}
	HNewItemRequest m_hItemRequest;
	int m_iPersistentMarineID;
	int m_iSlot;
	CHandle<CASW_Player> m_hPlayer;
	char m_szDebugMessage[256];
	ASW_Drop_Source_t m_DropSource;
};

#else

class CASW_Pending_Position_Update
{
public:
	CASW_Pending_Position_Update()
	{
		m_ItemID = INVALID_ITEM_ID;
		m_iSlot = 0;
		m_iInventoryEffect = 0;
	}
	uint64 m_ItemID;
	int m_iSlot;
	int m_iInventoryEffect;
};

enum MoveToBackpack_t
{
	MTB_NONE = 0,
	MTB_ALL = 1,
	MTB_LOOT,
};
#endif

//-----------------------------------------------------------------------------
//		BagInventory is just a parent class so stash and marine 
//		inventory can each share the same inventory functions 
//-----------------------------------------------------------------------------
class CASW_BagInventory : public CBagInventory
{
	DECLARE_CLASS( CASW_BagInventory, CBagInventory );
public:
#ifdef GAME_DLL
	void AddStartingWeapons( CASW_Marine_Resource *pMR, bool bGiveStarting );
	bool AddInventoryItem( CASW_Marine_Resource *pMR, AddInventoryItem_t nInventoryItemType, ASW_Drop_Source_t DropSource, const char *szWeaponClass = NULL, int iSlot=-1,
							float flMinItemLevel=0, float flMaxItemLevel=0, EItemQuality desiredQuality=AE_UNDEFINED,
							const char *szRequiredItemType = NULL);
	void DeleteItemAtSlot( int iSlot );
	void OnGSNewItemRequestResponse( GSNewItemRequestResponse_t *pResponse );

	void DumpPendingItemQueue();

	CUtlVector<CASW_Pending_New_Item*> m_PendingItems;
#else	
	CASW_BagInventory();

	bool MoveItemToSlot( uint64 itemID, int iBagSlot );
	void MoveItemsToBackpack( MoveToBackpack_t moveType );
	virtual void ItemHasBeenUpdated( CScriptCreatedItem *pItem );
	

	MoveToBackpack_t m_MovingItemsToBackpack;
#endif

public:
	CScriptCreatedItem* GetItemBySlot( int iSlot, int *pIndex = NULL );
	uint32 FindEmptySlot( int iStartSlot );

	virtual bool		IsItemAllowedInPosition( CScriptCreatedItem *pItem, int iPosition ) { return true; }
	virtual void		InventoryReceived( EItemRequestResult eResult, int iItems );
};

#endif // ASW_BAG_INVENTORY_H
