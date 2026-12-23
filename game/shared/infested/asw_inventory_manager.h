//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: Container that allows client & server access to data in player inventories & loadouts
//
//=============================================================================

#ifndef ASW_INVENTORY_MANAGER_H
#define ASW_INVENTORY_MANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "item_inventory.h"
#include "asw_marine_inventory.h"
#include "asw_player_inventory.h"

#define BAG_MARINES_START 1000


class CASW_Player;
class CASW_Marine;
class CASW_Marine_Resource;
class CASW_Weapon;
class CASW_MarineInventory;

#ifdef GAME_DLL

class CASW_Marine_Resource;

class CASW_Pending_Loadout_Update
{
public:
	CASW_Pending_Loadout_Update()
	{
		m_pScriptItem = NULL;
		m_OriginalID = INVALID_ITEM_ID;
		m_NewID = INVALID_ITEM_ID;
		m_DesiredInventorySlot = -1;
	}
	CScriptCreatedItem *m_pScriptItem;
	globalindex_t m_OriginalID;
	globalindex_t m_NewID;
	int	m_DesiredInventorySlot;
	CHandle<CASW_Player> m_hPlayer;
	CHandle<CASW_Marine_Resource> m_hMarineResource;
};

class CASW_Queued_Item_Deletion
{
public:
	CASW_Queued_Item_Deletion()
	{
		m_ItemID = INVALID_ITEM_ID;
	}

	CSteamID m_SteamID;
	uint64 m_ItemID;
};

#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CASW_InventoryManager : public CInventoryManager
{
	typedef CInventoryManager BaseClass;
public:
	CASW_InventoryManager();

	virtual void		PostInit( void );

private:

#ifdef CLIENT_DLL
	// On the client, we have a single inventory for the local player. Stored here, instead of in the
	// local player entity, because players need to access it while not being connected to a server.
public:
	virtual void		UpdateLocalInventory();
	CPlayerInventory*	GetLocalInventory() { return &m_LocalInventory; }

	void	UpdateMarineInventories();
	CASW_MarineInventory	*GetMarineInventory( int iPersistentMarineID );
	CBagInventory* GetLocalBackpack() { return &m_LocalBackpack; }
	CBagInventory* GetLocalStore() { return &m_LocalStore; }

	virtual void	UpdateInventoryPos( CSteamID &steamID, globalindex_t iGlobalIndex );
	void TryUpdatingInventoryPositions();
	virtual void OnFinishedPositionUpdates();

#if !defined(NO_STEAM)
	STEAM_CALLBACK( CASW_InventoryManager, OnItemGranted, ItemGranted_t, m_CallbackItemGranted );
#endif

private:
	CASW_StashInventory				m_LocalBackpack;
	CASW_StashInventory				m_LocalStore;
	CASW_PlayerInventory			m_LocalInventory;
	CUtlVector<CASW_MarineInventory*> m_MarineInventory;
#else
public:
	void UpdateSteamLoadout( CASW_Marine_Resource *pMR );

	// notifications called from game code
	void PreItemDestroy( CASW_Player *pPlayer, CASW_Weapon *pWeapon );
	void OnWeaponPickedUp( CASW_Player *pPlayer, CASW_Weapon *pWeapon );

private:
	CUtlVector<CASW_Pending_Loadout_Update*> m_PendingLoadoutUpdates;

	CUtlVector<CASW_Queued_Item_Deletion*> m_QueuedItemDeletions;

#if !defined(NO_STEAM)
	virtual void OnItemGranted( GSGrantItemToUser_t *pResponse );
#endif

#endif // CLIENT_DLL
};

CASW_InventoryManager *ASWInventoryManager( void );

#endif // ASW_INVENTORY_MANAGER_H
