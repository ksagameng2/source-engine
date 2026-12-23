//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef DOTA_UNIT_INVENTORY_H
#define DOTA_UNIT_INVENTORY_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "networkvar.h"

// Max number of slots which includes inventory, overflow/backpack, and the two
// transient slots.

#define DOTA_ITEM_MAX   26
#define DOTA_ITEM_INVENTORY_SIZE   6

// These two slots are used for autocombining objects -- when an item is acquired it
// is placed in DOTA_ITEM_TRANSIENT_ITEM, attempted to be combined with existing objects,
// and then either placed in an inventory slot or an overflow slot.  If an item is
// acquired that requires the 'purchase' of a free autocombine recipe, that recipe is
// placed in DOTA_ITEM_TRANSIENT_RECIPE and the combine is done.
//
// The reason these are not simply overflow slots is that overflow is only accessible
// when at a shop, and these two slots need to be usable anywhere because the player
// might pick up a combining object off the ground away from any shops.

#define DOTA_ITEM_TRANSIENT_ITEM    ( DOTA_ITEM_MAX - 2 )
#define DOTA_ITEM_TRANSIENT_RECIPE  ( DOTA_ITEM_MAX - 1 )

// There are 3 slots worth of "overflow" that are available at all shops when you're
// away from the home shop.  If you leave those shops while there are any items in 
// your overflow, they go to the Stash.  When at the home shop, there is no overflow,
// it's all just the Stash.

#define DOTA_ITEM_OVERFLOW_MIN  ( DOTA_ITEM_INVENTORY_SIZE )
#define DOTA_ITEM_OVERFLOW_MAX  ( DOTA_ITEM_INVENTORY_SIZE + 3 )

// The Stash is the extra space that is available at the home shop.  It is used for
// overflow purposes while at the shop and is also where items go that are bought
// when away from the home shop.  Additionally any items left in a shop's overflow
// when a hero leaves that shop are moved to the Stash

#define DOTA_ITEM_STASH_MIN  ( DOTA_ITEM_OVERFLOW_MAX )
#define DOTA_ITEM_STASH_MAX  ( DOTA_ITEM_TRANSIENT_ITEM )

// Some sizes

#define DOTA_ITEM_OVERFLOW_SIZE		( DOTA_ITEM_OVERFLOW_MAX - DOTA_ITEM_OVERFLOW_MIN )
#define DOTA_ITEM_STASH_SIZE		( DOTA_ITEM_STASH_MAX - DOTA_ITEM_STASH_MIN )


enum DOTA_ITEM_STATE
{
	DOTA_ITEM_NEEDS_EQUIPPED = 0, // Item needs to be equipped before it can become active
	DOTA_ITEM_READY,  // Item is active
	DOTA_ITEM_MUTED, // Item is muted 
//	DOTA_ITEM_WAS_COMPONENT // Item is pending deletion after being combined into something else,
};


#ifdef CLIENT_DLL
	class C_DOTA_BaseNPC;
	#define CDOTA_BaseNPC C_DOTA_BaseNPC
	
	class C_DOTA_Item;
	#define CDOTA_Item C_DOTA_Item
#else
	class CDOTA_BaseNPC;
	class CDOTABaseAbility;
	class CDOTA_Item;
	class CDOTA_Item_Physical;
#endif


class CDOTA_UnitInventory
{
public:

	DECLARE_EMBEDDED_NETWORKVAR();
	DECLARE_CLASS_NOBASE( CDOTA_UnitInventory );

	CDOTA_UnitInventory();

	bool IsInRangeOfShop( DOTA_SHOP_TYPE iShopType ) { return true; }

	// Finds an empty spot in the inventory
	int FindEmptySpaceInInventory( bool bAllowMain, bool bAllowOverflow, bool bAllowStash );

	// Finds an item in the inventory (normal slots only!)
	CDOTA_Item *FindItemInInventory( const char *pItemName, bool bAllowMain, bool bAllowOverflow, bool bAllowStash );
	int FindItemSlotInInventory( CDOTA_Item *pItem, bool bAllowMain, bool bAllowOverflow, bool bAllowStash );

	// Gets the item in a particular inventory slot
	CDOTA_Item *GetItemInSlot( int i );
	
	void SetParent( CBaseEntity *pParent );
	CDOTA_BaseNPC *GetParent( void );

	 int FindOrAddSharedCooldown( const char *pSharedCooldownName, float fCooldownLength );
	 float GetSharedCooldownTime( const char *pSharedCooldownName );
	 int GetSharedCooldownLength( const char *pSharedCooldownName );

#ifdef GAME_DLL

	CDOTA_Item *AttemptToPurchaseItem( const char *pItemName, int iShopIndex );

	bool AddItem( CDOTA_Item *pItem, DOTA_SHOP_TYPE iShopFrom );
	void RemoveItem( CDOTA_Item *pItem );

	void MoveItem( CDOTA_Item *pItem, int iNewSlot );

	// Called when the unit arrives at or leaves a shop
	void OnShopChange( DOTA_SHOP_TYPE iPrevShop, DOTA_SHOP_TYPE iNewShop );

	// Go through the inventory and make sure the unit has all components before trying to fuse the item together
	CDOTA_Item *TryItemCombine( CDOTA_Item *pItem, bool bAllowStash );

	// Goes through every combine possibility in case there's a blue print that can be combined
	bool CheckPendingCombines( bool bAllowStash );

	// Primes an item
	void ReadyItemForUse( CDOTA_Item *pItem );

	// Sell back the item passed in
	void SellItem( CDOTA_Item *pItem );

	void DropItemOnLocation( CDOTA_Item *pItem, Vector vLocation );
	void PickupItem( CDOTA_Item_Physical *pItem );

	bool IsBluePrintComplete( const char *pItemList, CUtlVector< CBaseEntity *> *pComponents, bool bAllowStash );
	void RemoveComponentsInBluePrint( CUtlVector< CBaseEntity *> *pComponents );

	void StartCooldown( CDOTABaseAbility *pAbility, float fCooldown );


private:

	void SetItemInSlot( int iSlot, CDOTA_Item *pItem );


#endif

private:

	struct sSharedCooldownInfo
	{
		CUtlString  cooldownName;
		int			cooldownLength;
		float		cooldownTime;
	};
	CUtlVector<sSharedCooldownInfo> m_SharedCooldownList;

	// We have DOTA_ITEM_MAX slots of inventory space overall.  Any slots above DOTA_ITEM_INVENTORY_SIZE are
	// considered either accessible "overflow" (if you're at a shop), or unaccessible "backpack" (if you're not).
	CNetworkArray( EHANDLE, m_hItems, DOTA_ITEM_MAX );

	EHANDLE m_hParent;
};

#ifdef CLIENT_DLL
	EXTERN_RECV_TABLE( DT_DOTA_UnitInventory );
#else
	EXTERN_SEND_TABLE( DT_DOTA_UnitInventory );
#endif

#endif DOTA_UNIT_INVENTORY_H