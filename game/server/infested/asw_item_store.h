#ifndef _INCLUDED_ASW_ITEM_STORE_H
#define _INCLUDED_ASW_ITEM_STORE_H
#ifdef _WIN32
#pragma once
#endif

#include "steam/ISteamGameServerItems.h"
#include "asw_item_store_shared.h"
#include "asw_bag_inventory.h"

class CASW_Player;
class CASW_Weapon;

class CASW_Pending_Store_Item
{
public:
	CASW_Pending_Store_Item()
	{
		m_szDebugMessage[0] = 0;
		m_iSlot = 0;
	}
	HNewItemRequest m_hItemRequest;
	char m_szDebugMessage[256];
	int m_iSlot;
};

// This class holds a set of CScriptCreatedItems that the player can buy
// Each player has their own store entity

class CASW_Item_Store : public CBaseEntity
{
public:
	DECLARE_CLASS( CASW_Item_Store, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();	

	CASW_Item_Store();
	virtual ~CASW_Item_Store();

	virtual void Spawn();	
	virtual int	ShouldTransmit( const CCheckTransmitInfo *pInfo );

	void SetCommander( CASW_Player* pCommander );
	CASW_Player* GetCommander();

	CNetworkHandle( CASW_Player, m_hCommander );		// the player this store is for

	void PopulateStore();
	void DestroyAllItems();
	void PurchaseItem( int iStoreSlot );

	CScriptCreatedItem* GetScriptItem( int index );
	CASW_Weapon*		GetWeapon( int index );

#ifdef ASW_FIXED_ITEM_STORE_ARRAY
#ifdef ASW_ITEM_STORE_USE_ENTITIES
	CNetworkArray( EHANDLE, m_Items, ASW_MAX_STORE_ITEMS );
#else
	CScriptCreatedItem		m_Items[ ASW_MAX_STORE_ITEMS ];
#endif
#else
	CUtlVector<CScriptCreatedItem> m_Items;
#endif

	CUtlVector<CASW_Pending_Store_Item*> m_PendingStoreItems;

	bool AddStoreItem( AddInventoryItem_t nInventoryItemType, const char *szWeaponClass = NULL, int iSlot  =0,
		float flMinItemLevel = 0, float flMaxItemLevel = 0, EItemQuality desiredQuality = AE_NORMAL, const char *szRequiredItemType = NULL );

#if !defined(NO_STEAM)
	STEAM_GAMESERVER_CALLBACK( CASW_Item_Store, OnGSNewItemRequestResponse, GSNewItemRequestResponse_t, m_CallbackGSNewItemRequestResponse );
#endif
};

#endif /* _INCLUDED_ASW_ITEM_STORE_H */
