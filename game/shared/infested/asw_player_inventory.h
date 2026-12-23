//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: Container that allows client & server access to data in player inventories & loadouts
//
//=============================================================================

#ifndef ASW_PLAYER_INVENTORY_H
#define ASW_PLAYER_INVENTORY_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_bag_inventory.h"

class CASW_Player;
class CASW_Marine;
class CASW_Marine_Resource;
class CASW_Weapon;

class CASW_PlayerInventory : public CASW_BagInventory
{
	DECLARE_CLASS( CASW_PlayerInventory, CASW_BagInventory );
public:
#ifdef CLIENT_DLL
	virtual void		ItemHasBeenUpdated( CScriptCreatedItem *pItem );
#endif
};

//-----------------------------------------------------------------------------
//		The player's stash 
//		(the chunk of inventory slots under the equip 
//		and belt slot in the loadout panel)
//-----------------------------------------------------------------------------
class CASW_StashInventory : public CASW_BagInventory
{
	DECLARE_CLASS( CASW_StashInventory, CASW_BagInventory );
public:
	virtual bool IsItemAllowedInPosition( CScriptCreatedItem *pItem, int iPosition );
};


#endif // ASW_PLAYER_INVENTORY_H
