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
#if defined( CSTRIKE2_DLL )
	#include "cs_shareddefs.h"
#elif defined( INFESTED_DLL )
	#include "asw_shareddefs.h"
#elif TF_DLL || TF_CLIENT_DLL
	#include "tf_shareddefs.h"
#endif
#include "gamestringpool.h"
#include "persistent_items.h"

#if defined( CSTRIKE2_DLL )
	#ifdef CLIENT_DLL
	#include "c_cs_player.h"
	#else
	#include "cs_player.h"
	#endif
#elif ( defined(TF_DLL) || defined(TF_CLIENT_DLL) )
	#ifdef CLIENT_DLL
	#include "c_tf_player.h"
	#else
	#include "tf_player.h"
	#endif
#endif

static int g_iTempGlobal = 1;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CInventoryManager : public CAutoGameSystem
{
public:
	CInventoryManager( void );

	// Inherited from IAutoServerSystem
	virtual bool Init( void );
	virtual void PostInit( void );
	virtual void LevelInitPreEntity( void );
	virtual void LevelShutdownPostEntity( void );
	virtual void Shutdown( void );

	bool		 RetrievedInventoryFromSteam( void ) { return m_bGotItemsFromSteam; }
	void		 UpdateLoadoutsFromSteam( bool bShowPickups = false );
	void		 GenerateBaseItems( void );

	// Returns the item data for the base item in the loadout slot for a given class
	CScriptCreatedItem	*GetBaseItemForClass( int iClass, int iSlot );

public:
	// Returns the item in the specified loadout slot for a given class
	CScriptCreatedItem	*GetItemInLoadoutForClass( int iClass, int iSlot, CBasePlayer *pPlayer = NULL );

	// Sets the item being used in a slot in the player's loadout for the specified class
	void				EquipItemInLoadout( int iClass, int iSlot, globalindex_t iGlobalIndex, CBasePlayer *pPlayer = NULL, bool bDoUpdate = false );

	// PREITEMHACK: Create the item specified in the unlockable list
	CScriptCreatedItem	*CreateUnlockableItem( unlockablewpns_t iWpn );

#ifdef GAME_DLL
#define NUM_PLAYER_LOADOUTS		32
public:
#endif

#ifdef CLIENT_DLL
#define NUM_PLAYER_LOADOUTS		1
public:
	// Adds the item to the player's client inventory
	void				AddItemToInventory( CBaseAttributableItem *pItem );

	// Finds the item in our inventory that matches the specified global index
	CScriptCreatedItem	*GetInventoryItemByGlobalIndex( globalindex_t iIndex );

	// Fills out pList with all inventory items that could fit into the specified loadout slot for a given class
	int					GetAllUsableItemsForSlot( int iClass, int iSlot, CUtlVector<CScriptCreatedItem*> *pList );

	// Show the player a pickup screen with any items they've collected recently, if any
	void				ShowItemsPickedUp( void );

	// PREITEMHACK: Until Steam has the loadout backend up, just tell the server what we're using
	void				UpdateServerLoadout( void );

private:
	int					AddToInventory( CScriptCreatedItem *pItem );
	bool				RemoveFromInventory( CScriptCreatedItem *pItem );

private:
	CScriptCreatedItem	m_aInventoryItems[INVENTORY_MAX_ITEMS];
	CUtlVector<CScriptCreatedItem *> m_ItemsPickedUp;
#endif

	CScriptCreatedItem *m_pLoadoutItems[ NUM_PLAYER_LOADOUTS ][ TF_CLASS_COUNT ][ LOADOUT_POSITION_COUNT ];

private:
	// Base items, returned for slots that the player doesn't have anything in
	CScriptCreatedItem m_pBaseLoadoutItems[ TF_CLASS_COUNT ][ LOADOUT_POSITION_COUNT ];
	bool			   m_bGotItemsFromSteam;
};

CInventoryManager *InventoryManager( void );

// Make items work without steam. Just gives players access to all weapons
//#define ALLOW_ITEMS_WITHOUT_STEAM

#endif // ITEM_INVENTORY_H
