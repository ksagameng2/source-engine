//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: Container that allows client & server access to data in player inventories & loadouts
//
//=============================================================================

#ifndef ITEM_INVENTORY_H
#define ITEM_INVENTORY_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "item_base.h"
#include "gamestringpool.h"
#include "persistent_items.h"
#include "UtlSortVector.h"

#if !defined(NO_STEAM)
#include "steam/steam_api.h"

#ifdef CLIENT_DLL
#include "steam/ISteamUserItems.h"
#define ITEMINTERFACE				ISteamUserItems
#define ITEM_LOADITEMRESPONSE		UserItemCount_t
#else
#include "steam/ISteamGameServerItems.h"
#define ITEMINTERFACE				ISteamGameServerItems
#define ITEM_LOADITEMRESPONSE		GSItemCount_t
#define GETITEMBYID_THROWAWAY_SECOND_PARAMETER static_cast<CSteamID *>(stackalloc(sizeof(CSteamID))),
#endif

#endif // NO_STEAM

ITEMINTERFACE *SteamUserItems( void );

class CPlayerInventory;

// Inventory Less function.
// Used to sort the inventory items into their positions.
class CInventoryListLess
{
public:
	bool Less( const CScriptCreatedItem &src1, const CScriptCreatedItem &src2, void *pCtx )
	{
		if ( src1.GetInventoryPosition() > src2.GetInventoryPosition() )
			return true;

		return false;
	}
};

// A class that wants notifications when an inventory is updated
class IInventoryUpdateListener
{
public:
	virtual void InventoryUpdated( CPlayerInventory *pInventory, EItemRequestResult eResult = k_EItemRequestResultOK ) = 0;
};

// information about a position update that's in progress 
class CPendingPositionUpdate
{
public:
	CPendingPositionUpdate( uint64 ulItemID, uint32 unNewInventoryPos, const char *pszDebugText )
	{
		m_ulItemID = ulItemID;
		m_unNewInventoryPos = unNewInventoryPos;
		m_pszDebugText = pszDebugText;
		m_flCreatedTime = gpGlobals->curtime;
	}
	uint64 m_ulItemID;
	uint32 m_unNewInventoryPos;
	const char* m_pszDebugText;
	float m_flCreatedTime;
};

//-----------------------------------------------------------------------------
// Purpose: A single player's inventory. 
//		On the client, the inventory mananger contains contains an instance of this for the local player.
//		On the server, each player contains an instance of this.
//-----------------------------------------------------------------------------
class CPlayerInventory
{
	DECLARE_CLASS_NOBASE( CPlayerInventory );
public:
	CPlayerInventory();
	virtual ~CPlayerInventory();

	// Returns true if this inventory has been filled out by Steam.
	bool				RetrievedInventoryFromSteam( void ) { return m_bGotItemsFromSteam; }
	bool				IsWaitingForSteam( void ) { return (m_iPendingRequests > 0); }

	// Inventory access
	CSteamID			&GetOwner( void ) { return m_OwnerID; }
	int					GetItemCount( void ) { return m_aInventoryItems.Count(); }
	CScriptCreatedItem	*GetItem( int i ) { return &m_aInventoryItems[i]; }

	// Finds the item in our inventory that matches the specified global index
	CScriptCreatedItem	*GetInventoryItemByGlobalIndex( globalindex_t iIndex, int *pIndex = NULL );

	// Finds the item in our inventory in the specified position
	CScriptCreatedItem	*GetItemByPosition( int iPosition, int *pIndex = NULL );

	// Used to reject items on the backend for inclusion into this inventory.
	// Mostly used for division of bags into different in-game inventories.
	virtual bool		ItemShouldBeIncluded( int iItemPosition ) { return true; }

	// Debugging
	virtual void		DumpInventoryToConsole( bool bRoot );
	virtual void		DumpInventoryToItemLog( bool bRoot );

protected:
	// Inventory updating, called by the Inventory Manager only. If you want an inventory updated,
	// use the SteamRequestX functions in CInventoryManager.
	void				RequestInventory( CSteamID pSteamID );
	virtual void		InventoryReceived( EItemRequestResult eResult, int iItems );
	virtual void		UpdateItemInInventory( globalindex_t iGlobalIndex );
	virtual void		RemoveItem( globalindex_t iGlobalIndex );
	bool				FilloutItemFromBackend( CScriptCreatedItem *pItem, globalindex_t iGlobalIndex = 0, int iItemIndex = -1 );
	void				ResortInventory( void ) { m_aInventoryItems.RedoSort(); }

	// Derived inventory hooks
	virtual void		ItemHasBeenUpdated( CScriptCreatedItem *pItem ) { return; }
	virtual void		ItemIsBeingRemoved( CScriptCreatedItem *pItem ) { return; }

	// Get the index for the item in our inventory utlvector
	int					GetIndexForItem( CScriptCreatedItem *pItem );

protected:
	// The Steam Id of the player who owns this inventory
	CSteamID	m_OwnerID;

	// The items the player has in his inventory, received from steam.
	CUtlSortVector<CScriptCreatedItem,CInventoryListLess>		m_aInventoryItems;

	int			m_iPendingRequests;
	bool		m_bGotItemsFromSteam;

	friend class CInventoryManager;
};

//===============================================================================================================
// POSITION HANDLING
//===============================================================================================================
// Items at this position have been found, but not presented to the player
#define BACKEND_POSITION_FOR_NEW_ITEM	0

// We store a bag index in the highbits of the inventory position.
// The lowbit stores the position of the item within the bag.
enum inventory_bags_t
{
	BAG_ALL_ITEMS = 0,
	BAG_BACKPACK = 1,
	BAG_STORE = 2
};

//-----------------------------------------------------------------------------
// Extension of the CPlayerInventory but with the items filtered by bag
//-----------------------------------------------------------------------------
class CBagInventory : public CPlayerInventory
{
	DECLARE_CLASS( CBagInventory, CPlayerInventory );
public:
	CBagInventory();

	void				SetBag( int iBag ) { m_iBag = iBag; }
	int					GetBag( void ) { return m_iBag; }

	// Returns true if the specified item is allowed to be stored at the specified position
	// DOES NOT check to make sure the position is clear. It's just a class / slot validity check.
	virtual bool		IsItemAllowedInPosition( CScriptCreatedItem *pItem, int iPosition );

	// Inventory access
	void				SetBagSize( int iNumSlots ) { m_iBagSize = iNumSlots; }
	int					GetBagSize() { return m_iBagSize; }
	uint32				GetFirstEmptySlot( void );

	// Used to reject items on the backend for inclusion into this inventory.
	// Mostly used for division of bags into different in-game inventories.
	virtual bool		ItemShouldBeIncluded( int iItemPosition );

	// Debugging
	virtual void		DumpInventoryToConsole( bool bRoot );
	virtual void		DumpInventoryToItemLog( bool bRoot );

	// Item movement functions that are called by the inventory manager
#ifdef CLIENT_DLL
	// Updates the backpack or loadout for the specified item
	// Returns false if the item isn't allowed to be placed in the specified position.
	virtual bool		MoveItemToPosition( globalindex_t iGlobalIndex, int iPosition );

	// Tries to move the specified item into the player's backpack. If this inventory isn't the
	// backpack, it'll find the matching player's backpack and move it. 
	// FAILS if the backpack is full. Returns false in that case.
	virtual bool		MoveItemToBackpack( globalindex_t iGlobalIndex );
#endif

protected:
	// Inventory updating, called by the Inventory Manager only. If you want an inventory updated,
	// use the SteamRequestX functions in CInventoryManager.
	virtual void		InventoryReceived( EItemRequestResult eResult, int iItems );
	
protected:
	// The bag position of this inventory, if any (0 == contains all items)
	// If this inventory has a bag position, items inside other bags will be ignored.
	int			m_iBag;

	// number of slots this bag has
	int			m_iBagSize;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CInventoryManager : public CAutoGameSystem
{
	DECLARE_CLASS_GAMEROOT( CInventoryManager, CAutoGameSystem );
public:
	CInventoryManager( void );

	// Adds the inventory to the list of inventories that should be maintained.
	// This causes the game to load the items for the SteamID into this inventory.
	// NOTE: This fires off a request to Steam. The data will not be filled out immediately.
	void SteamRequestInventory( CPlayerInventory *pInventory, CSteamID pSteamID, IInventoryUpdateListener *pListener = 0 );

#ifdef CLIENT_DLL
	void	DeleteItem( globalindex_t iGlobalIndex );
#endif

public:
	//-----------------------------------------------------------------------
	// IAutoServerSystem
	virtual bool Init( void );
	virtual void PostInit( void );
	virtual void LevelInitPreEntity( void );
	virtual void LevelShutdownPostEntity( void );

	// Virtual for derived inventories to do things when an item is found
	virtual void		OnNewItemFound( ItemGranted_t *pResponse ) { return; }
	
	// bag support
	virtual uint32 GetBackendPositionFor( int iBag, int iSlot );
	virtual int ExtractBagFromBackendPosition( uint32 iBackendPosition );
	virtual int ExtractBagSlotFromBackendPosition( uint32 iBackendPosition );
	virtual int GetMaxBackpackSlots() { return 50; }
	virtual int GetMaxStoreSlots() { return 30; }
	CBagInventory *GetBagForPlayer( CSteamID &playerID, inventory_bags_t iBag );

	virtual void		DumpItemToConsole( globalindex_t iIndex );
	void				ItemLog( const char *pMsg, ... );

#ifdef CLIENT_DLL
	void DebugPendingPositionUpdates();
	int GetNumPendingPositionUpdates() { return m_PendingPositionUpdates.Count(); }
	CPendingPositionUpdate* GetPendingPositionUpdate( int index ) { if ( index >= 0 && index < m_PendingPositionUpdates.Count() ) { return m_PendingPositionUpdates[ index ]; } }
	CPendingPositionUpdate* GetNewestPendingPositionUpdate() { return m_PendingPositionUpdates.Count() > 0 ? m_PendingPositionUpdates.Tail() : NULL; }
	void RemoveStalePositionUpdates();

	virtual void OnSentPositionUpdate( CPendingPositionUpdate *pUpdate ) { m_PendingPositionUpdates.AddToTail( pUpdate ); }
	virtual void OnFinishedPositionUpdates() { }

protected:
	CUtlVector<CPendingPositionUpdate*> m_PendingPositionUpdates;

	//-----------------------------------------------------------------------
	// Local inventory
	// On the client, we have a single inventory for the local player. Stored here, instead of in the
	// local player entity, because players need to access it while not being connected to a server.
	// Override GetLocalInventory() in your inventory manager and return your custom local inventory.
public:
	virtual void				UpdateLocalInventory( void );
	virtual CPlayerInventory	*GetLocalInventory( void ) { return NULL; }
#endif
	
private:
	//-----------------------------------------------------------------------
	// Pending inventory requests
	struct pendingreq_t
	{
		CPlayerInventory *pInventory;
		CSteamID		 pID;
	};
	CUtlVector<pendingreq_t>	m_hPendingInventoryRequests;
	void		RemovePendingRequest( CSteamID *pSteamID );

protected:
	//-----------------------------------------------------------------------
	// Inventory registry
	void DeregisterInventory( CPlayerInventory *pInventory );
	struct inventories_t
	{
		CPlayerInventory			*pInventory;
		IInventoryUpdateListener	*pListener;
	};
	CUtlVector<inventories_t>	m_pInventories;

	//-----------------------------------------------------------------------
	// Steam callback hooks
#if !defined(NO_STEAM)
#ifdef GAME_DLL
	STEAM_GAMESERVER_CALLBACK( CInventoryManager, OnLoadItemsResponse, ITEM_LOADITEMRESPONSE, m_CallbackLoadItemsResponse );
	STEAM_GAMESERVER_CALLBACK( CInventoryManager, OnItemInventoryPosUpdated, GSItemInventoryPosUpdated_t, m_CallbackItemInventoryPosUpdated );
	STEAM_GAMESERVER_CALLBACK( CInventoryManager, OnItemDeleted, GSItemDeleted_t, m_CallbackItemDeleted );
	STEAM_GAMESERVER_CALLBACK( CInventoryManager, OnNewItem, GSNewItemRequestResponse_t, m_CallbackNewItemRequest );
	STEAM_GAMESERVER_CALLBACK( CInventoryManager, OnItemGranted, GSGrantItemToUser_t, m_CallbackItemGranted );
#else
	STEAM_CALLBACK( CInventoryManager, OnLoadItemsResponse, ITEM_LOADITEMRESPONSE, m_CallbackLoadItemsResponse );
	STEAM_CALLBACK( CInventoryManager, OnUpdateInventoryPosResponse, UpdateInventoryPosResponse_t, m_CallbackUpdateInventoryPosResponse );
	STEAM_CALLBACK( CInventoryManager, OnDeleteItemResponse, DeleteItemResponse_t, m_CallbackDeleteItemResponse );
	STEAM_CALLBACK( CInventoryManager, OnItemGranted, ItemGranted_t, m_CallbackItemGranted );
#endif
#endif

	virtual void	UpdateInventoryPos( CSteamID &steamID, globalindex_t iGlobalIndex );
	virtual void	UpdateDeletedItem( CSteamID &steamID, globalindex_t iGlobalIndex );

	friend class CPlayerInventory;

#ifdef CLIENT_DLL
	// Keep track of the number of items we've tried to discard, but haven't recieved responses on
	int			m_iPredictedDiscards;
#endif
};

//=================================================================================
// Implement these functions in your game code to create custom derived versions
CInventoryManager *InventoryManager( void );

#endif // ITEM_INVENTORY_H
