//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "asw_bag_inventory.h"
#include "item_creation.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"

#ifdef CLIENT_DLL
	#include "c_user_message_register.h"
	#include "hud_macros.h"
	#include "asw_persistent_marines.h"
	#include "asw_marine_profile.h"
	#include "c_asw_player.h"
	#include "c_asw_marine.h"
	#include "c_asw_marine_resource.h"
	#include "c_asw_weapon.h"
	#include "c_asw_ammo.h"
#else
	#include "asw_player.h"
	#include "asw_marine.h"
	#include "asw_weapon.h"
	#include "asw_marine_resource.h"
	#include "asw_ammo.h"
	#include "asw_gamestats.h"
#endif
#include "asw_gamerules.h"
#include "asw_buff.h"
#include "asw_shareddefs.h"
#include "asw_persistent_items.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar asw_steam_items_debug;
extern ConVar asw_use_item_identification;


#ifdef CLIENT_DLL

CASW_BagInventory::CASW_BagInventory()
{
	m_MovingItemsToBackpack = MTB_NONE;
}

//-----------------------------------------------------------------------------
//	BagInventory
//-----------------------------------------------------------------------------
bool CASW_BagInventory::MoveItemToSlot( uint64 itemID, int iSlot )
{
	return MoveItemToPosition( itemID, ASWInventoryManager()->GetBackendPositionFor( GetBag(), iSlot ) );
}

void CASW_BagInventory::MoveItemsToBackpack( MoveToBackpack_t moveType )
{
	// if we haven't received our inventory yet, or we're in the process of moving things around, then wait until that's done
	if ( m_iPendingRequests > 0 || !m_bGotItemsFromSteam || !ASWInventoryManager() ) // || ASWInventoryManager()->GetPendingPositionUpdates() > 0 )
	{
		m_MovingItemsToBackpack = moveType;
		return;
	}

	// if we're already in the process of moving items around, then wait until that's finished
	if ( ASWInventoryManager()->GetNumPendingPositionUpdates() > 0 )
	{
		if ( asw_steam_items_debug.GetBool() )
		{
			Msg( "Inventory manager has pending updates, removing stale ones...\n" );
		}
		ASWInventoryManager()->RemoveStalePositionUpdates();		
		if ( ASWInventoryManager()->GetNumPendingPositionUpdates() > 0 )
		{
			if ( asw_steam_items_debug.GetBool() )
			{
				Msg( "    Inventory manager still has pending updates, delaying...\n" );
			}
			m_MovingItemsToBackpack = moveType;
			return;
		}
	}

	CASW_StashInventory *pBackpack = dynamic_cast<CASW_StashInventory *>(InventoryManager()->GetBagForPlayer( m_OwnerID, BAG_BACKPACK ));
	if ( !pBackpack )
		return;

	// go through each item the marine has
	int iItemCount = GetItemCount();
	int iBackpackSlot = 0;
	for ( int i = 0 ; i < iItemCount ; i++ )
	{
		CScriptCreatedItem *pItem = GetItem( i );
		if ( !pItem )
			continue;

		// if we're only moving loot items to the backpack, then only move items that are in the default position still
		// TODO: If we a free weapon/armor slot then equip it?  only for first weapon slot?
		if ( moveType == MTB_LOOT )
		{
			if ( pItem->GetInventoryPosition() != 0 )
				continue;
		}

		// look for an empty slot in the backpack
		if ( asw_steam_items_debug.GetBool() )
		{
			Msg( "About to search for a free slot.  Inventory contents:\n" );
		}
		pBackpack->DumpInventoryToConsole( false );
		iBackpackSlot = pBackpack->FindEmptySlot( iBackpackSlot );
		CScriptCreatedItem *pInPlace = GetItemByPosition( InventoryManager()->GetBackendPositionFor( GetBag(), iBackpackSlot ) );
		if ( asw_steam_items_debug.GetBool() )
		{
			Msg( "Searched for free position and found %d currently in this slot = %I64d %s\n",
				iBackpackSlot,
				pInPlace ? pInPlace->GetGlobalIndex() : 0,
				pInPlace ? pInPlace->GetItemNameAscii() : "Nothing" );
		}

		if ( pBackpack->IsItemAllowedInPosition( pItem, InventoryManager()->GetBackendPositionFor( BAG_BACKPACK, iBackpackSlot ) ) )
		{
			// move the item there
			if ( asw_steam_items_debug.GetBool() )
			{
				Msg( "Moving item %I64d %s to backpack slot %d\n", pItem->GetGlobalIndex(), pItem->GetItemNameAscii(), iBackpackSlot );
			}
			SteamUserItems()->UpdateInventoryPos( pItem->GetGlobalIndex(), InventoryManager()->GetBackendPositionFor( BAG_BACKPACK, iBackpackSlot ) );
			InventoryManager()->OnSentPositionUpdate( new CPendingPositionUpdate( pItem->GetGlobalIndex(), InventoryManager()->GetBackendPositionFor( BAG_BACKPACK, iBackpackSlot ), pItem->GetItemNameAscii() ) );
			if ( asw_steam_items_debug.GetBool() )
			{
				Msg( "    After move, pending updates = %d\n", ASWInventoryManager()->GetNumPendingPositionUpdates() );
			}
			iBackpackSlot++;
		}
	}
	m_MovingItemsToBackpack = MTB_NONE;
}

void CASW_BagInventory::ItemHasBeenUpdated( CScriptCreatedItem *pItem )
{
	BaseClass::ItemHasBeenUpdated( pItem );
	//TryUpdatingPositions();

	if ( m_MovingItemsToBackpack != MTB_NONE )
	{		
		MoveItemsToBackpack( m_MovingItemsToBackpack );
	}
}

#else
//-----------------------------------------------------------------------------
//	BagInventory
//-----------------------------------------------------------------------------

void CASW_BagInventory::AddStartingWeapons( CASW_Marine_Resource *pMR, bool bGiveStarting )
{
	if ( !pMR || !pMR->GetProfile() || !bGiveStarting )
		return;

	ASWInventoryManager()->ItemLog( "Adding starting weapons for player %s\n", pMR->GetCommander() ? pMR->GetCommander()->GetPlayerName() : "Unknown" );

	CASW_Marine_Profile *pProfile = pMR->GetProfile();
	switch( pProfile->GetMarineClass() )
	{
	case MARINE_CLASS_NCO:
		{
			AddInventoryItem( pMR, ADD_INVENTORY_ITEM_WEAPON, ASW_DS_START_EQUIPMENT, "asw_weapon_gauntlet", 0, 1, 3, AE_NORMAL );
			AddInventoryItem( pMR, ADD_INVENTORY_ITEM_ARMOR, ASW_DS_START_EQUIPMENT, "suit_torso_1", 0, 1, 1, AE_NORMAL );
			AddInventoryItem( pMR, ADD_INVENTORY_ITEM_ARMOR, ASW_DS_START_EQUIPMENT, "suit_legs_1", 0, 1, 1, AE_NORMAL );
			AddInventoryItem( pMR, ADD_INVENTORY_ITEM_ARMOR, ASW_DS_START_EQUIPMENT, "suit_shoulders_1", 0, 1, 1, AE_NORMAL );

			//AddInventoryItem( pMR, ADD_INVENTORY_ITEM_WEAPON, ASW_DS_START_EQUIPMENT, "asw_weapon_vindicator", 0, 1, 3, AE_NORMAL );
			//if ( !asw_use_item_identification.GetBool() )
			//{
				//AddInventoryItem( pMR, ADD_INVENTORY_ITEM_ANY, ASW_DS_START_EQUIPMENT, "asw_ammo_vindicator", 1, 1, 3, AE_NORMAL );
			//}
		}
		break;
	case MARINE_CLASS_SPECIAL_WEAPONS:
		{
			AddInventoryItem( pMR, ADD_INVENTORY_ITEM_WEAPON, ASW_DS_START_EQUIPMENT, "asw_weapon_autogun", 0, 1, 3, AE_NORMAL );
			if ( !asw_use_item_identification.GetBool() )
			{
				AddInventoryItem( pMR, ADD_INVENTORY_ITEM_ANY, ASW_DS_START_EQUIPMENT, "asw_ammo_autogun", 1, 1, 3, AE_NORMAL );
			}
		}
		break;
	case MARINE_CLASS_MEDIC:
		{
			AddInventoryItem( pMR, ADD_INVENTORY_ITEM_WEAPON, ASW_DS_START_EQUIPMENT, "asw_weapon_rifle", 0, 1, 3, AE_NORMAL );
			if ( !asw_use_item_identification.GetBool() )
			{
				AddInventoryItem( pMR, ADD_INVENTORY_ITEM_ANY, ASW_DS_START_EQUIPMENT, "asw_ammo_pistol", 1, 1, 3, AE_NORMAL );
			}
		}
		break;
	case MARINE_CLASS_TECH:
		{
			AddInventoryItem( pMR, ADD_INVENTORY_ITEM_WEAPON, ASW_DS_START_EQUIPMENT, "asw_weapon_prifle", 0, 1, 3, AE_NORMAL );
			if ( !asw_use_item_identification.GetBool() )
			{
				AddInventoryItem( pMR, ADD_INVENTORY_ITEM_ANY, ASW_DS_START_EQUIPMENT, "asw_ammo_rifle", 1, 1, 3, AE_NORMAL );
			}
			AddInventoryItem( pMR, ADD_INVENTORY_ITEM_ARMOR, ASW_DS_START_EQUIPMENT, "suit_tech_back", 0, 1, 3, AE_NORMAL );
		}
		break;
	}
}

// creates a new steam item in this bag
//  returns true if the request was sent to steam
bool CASW_BagInventory::AddInventoryItem( CASW_Marine_Resource *pMR, AddInventoryItem_t nInventoryItemType, ASW_Drop_Source_t DropSource, const char *szWeaponClass /*= NULL*/, int iSlot /*= -1*/,
												float flMinItemLevel /*= 0*/, float flMaxItemLevel /*= 0*/, EItemQuality desiredQuality /* = k_EItemQuality_Any */, const char *szRequiredItemType /* = NULL */ )
{
	if ( !SteamClient() || !SteamUserItems() )
		return false;

	if ( !pMR || !pMR->GetProfile() || !pMR->GetCommander() )
		return false;

	CASW_Player *pPlayer = pMR->GetCommander();
	CASW_Marine_Profile *pProfile = pMR->GetProfile();

	CSteamID steamIDForPlayer;
	if ( !pPlayer->GetSteamID( &steamIDForPlayer ) )
	{
		Msg( "Failed to AddInventoryItem as couldn't get player's SteamID\n" );
		return false;
	}

	// if we didn't specify a slot, check we have a free one
	if ( iSlot == -1 )
	{
		uint32 slot = GetFirstEmptySlot();
		if ( GetItemBySlot( slot ) )		// is slot occupied?
			return false;
	}

	if ( desiredQuality == AE_UNDEFINED )
	{
		desiredQuality = AE_NORMAL;
		float fQuality = RandomFloat();
		if ( fQuality < 0.15f )
		{
			desiredQuality = AE_RARITY2;
		}
		else if ( fQuality < 0.5f )
		{
			desiredQuality = AE_RARITY1;
		}
	}
	
	if ( flMinItemLevel == 0 && flMaxItemLevel == 0 )
	{
		flMinItemLevel = 2;
		flMaxItemLevel = 8;
		if ( ASWGameRules() )
		{
			flMinItemLevel = clamp( ASWGameRules()->GetMissionDifficulty() - 3, 1, 99 );
			flMaxItemLevel = clamp( ASWGameRules()->GetMissionDifficulty() + 3, 1, 99 );
		}
	}

	CASW_Pending_New_Item *pNewItem = new CASW_Pending_New_Item;
	pNewItem->m_iPersistentMarineID = pProfile->GetPersistentMarineID();
	pNewItem->m_hPlayer = pPlayer;
	pNewItem->m_iSlot = iSlot;
	pNewItem->m_DropSource = DropSource;
	pNewItem->m_hItemRequest = SteamUserItems()->CreateNewItemRequest( steamIDForPlayer ); // , iDesiredItemLevel, desiredQuality );
	SteamUserItems()->AddNewItemQuality( pNewItem->m_hItemRequest, desiredQuality );
	Q_snprintf( pNewItem->m_szDebugMessage, sizeof ( pNewItem->m_szDebugMessage ), "%s quality = %d", pNewItem->m_szDebugMessage, (int) desiredQuality );

	if ( szWeaponClass )
	{
		SteamUserItems()->AddNewItemCriteria( pNewItem->m_hItemRequest, "item_class", k_EOperator_String_EQ, szWeaponClass, true );
		Q_snprintf( pNewItem->m_szDebugMessage, sizeof ( pNewItem->m_szDebugMessage ), "%s class = %s", pNewItem->m_szDebugMessage, szWeaponClass );
	}

	switch ( nInventoryItemType )
	{
	case ADD_INVENTORY_ITEM_ARMOR:
		SteamUserItems()->AddNewItemCriteria( pNewItem->m_hItemRequest, "min_ilevel", k_EOperator_Float_GTE, flMinItemLevel, true );
		SteamUserItems()->AddNewItemCriteria( pNewItem->m_hItemRequest, "min_ilevel", k_EOperator_Float_LTE, flMaxItemLevel, true );
		SteamUserItems()->AddNewItemCriteria( pNewItem->m_hItemRequest, "item_type", k_EOperator_Subkey_Contains, "suit_upgrade", true );
		//SteamUserItems()->AddNewItemLevel( pNewItem->m_hItemRequest, (uint32) RandomFloat( flMinItemLevel, flMaxItemLevel ) );
		Q_snprintf( pNewItem->m_szDebugMessage, sizeof ( pNewItem->m_szDebugMessage ), "%s item_type = %s level = (%f %f)", pNewItem->m_szDebugMessage, "suit_upgrade", flMinItemLevel, flMaxItemLevel );
		break;

	case ADD_INVENTORY_ITEM_WEAPON:
		SteamUserItems()->AddNewItemCriteria( pNewItem->m_hItemRequest, "min_ilevel", k_EOperator_Float_GTE, flMinItemLevel, true );
		SteamUserItems()->AddNewItemCriteria( pNewItem->m_hItemRequest, "min_ilevel", k_EOperator_Float_LTE, flMaxItemLevel, true );
		SteamUserItems()->AddNewItemCriteria( pNewItem->m_hItemRequest, "item_type", k_EOperator_Subkey_Contains, "weapon", true );
		Q_snprintf( pNewItem->m_szDebugMessage, sizeof ( pNewItem->m_szDebugMessage ), "%s item_type = %s level = (%f %f)", pNewItem->m_szDebugMessage, "weapon", flMinItemLevel, flMaxItemLevel );
		break;

	case ADD_INVENTORY_ITEM_AMMO:
		SteamUserItems()->AddNewItemCriteria( pNewItem->m_hItemRequest, "item_type", k_EOperator_Subkey_Contains, "ammo", true );
		uint32 level = RandomFloat( flMinItemLevel, flMaxItemLevel );
		SteamUserItems()->AddNewItemLevel( pNewItem->m_hItemRequest, level );
		Q_snprintf( pNewItem->m_szDebugMessage, sizeof ( pNewItem->m_szDebugMessage ), "%s item_type = %s level = %d (%f %f)", pNewItem->m_szDebugMessage, "ammo", (int) level, flMinItemLevel, flMaxItemLevel );
		break;
	}
	if ( szRequiredItemType )
	{
		SteamUserItems()->AddNewItemCriteria( pNewItem->m_hItemRequest, "item_type", k_EOperator_Subkey_Contains, szRequiredItemType, true );
		Q_snprintf( pNewItem->m_szDebugMessage, sizeof ( pNewItem->m_szDebugMessage ), "%s item_type = %s", pNewItem->m_szDebugMessage, szRequiredItemType );
	}

	SteamUserItems()->SendNewItemRequest( pNewItem->m_hItemRequest );

	ASWInventoryManager()->ItemLog( "Player %s(%d) SendNewItemRequest class %s quality %d min level %f max level %f\n", pPlayer->GetPlayerName(), steamIDForPlayer.GetAccountID(), szWeaponClass ? szWeaponClass : "NULL", desiredQuality, flMinItemLevel, flMaxItemLevel );

	m_PendingItems.AddToTail( pNewItem );
	return true;
}

void CASW_BagInventory::DeleteItemAtSlot( int iSlot )
{
	if ( !SteamClient() || !SteamUserItems() )
		return;

	CASW_Player *pPlayer = CASW_Player::GetPlayerBySteamID( GetOwner() );
	if ( !pPlayer )
	{
		Msg( "Failed to DeleteItemAtSlot as marine has no valid commander\n" );
		return;
	}

	uint32 iPosition = ASWInventoryManager()->GetBackendPositionFor( GetBag(), iSlot );
	CScriptCreatedItem *pItem = GetItemByPosition( iPosition );
	if ( !pItem )
		return;

	uint64 itemID = pItem->GetGlobalIndex();
	unsigned long lower32 = itemID & 0xFFFFFFFF;
	unsigned long upper32 = itemID >> 32;

	// tell the client to delete this tiem
	CSingleUserRecipientFilter user( pPlayer );
	UserMessageBegin( user, "DeleteInventory" );
	WRITE_LONG( lower32 );
	WRITE_LONG( upper32 );
	MessageEnd();
}

void CASW_BagInventory::OnGSNewItemRequestResponse( GSNewItemRequestResponse_t *pResponse )
{
	ASWInventoryManager()->ItemLog( "CASW_BagInventory::OnGSNewItemRequestResponse steamID = %d result = %lu\n", pResponse->m_SteamID.GetAccountID(), pResponse->m_eResult );

	if ( pResponse->m_eResult == k_EItemRequestResultTimeout )
	{
		Msg( "Error - Steam request for item timed out!\n" );
		return;
	}
	else if ( pResponse->m_eResult != k_EItemRequestResultOK )
	{
		Msg( "   Error, item from Steam not valid!  Bag=%d ItemID=%I64d RequestID=%d", GetBag(), pResponse->m_ulItemID, pResponse->m_hRequest );
		ASWInventoryManager()->ItemLog( "   Error, item from Steam not valid!  Bag=%d ItemID=%I64d RequestID=%d\n", GetBag(), pResponse->m_ulItemID, pResponse->m_hRequest );
		for ( int i = m_PendingItems.Count() - 1 ; i >= 0 ; i-- )
		{
			if ( m_PendingItems[i]->m_hItemRequest == pResponse->m_hRequest )
			{

				ASWInventoryManager()->ItemLog( "   Failed requesting item.  Debug text = %s\n", m_PendingItems[i]->m_szDebugMessage );
				Msg( " Debug=%s", m_PendingItems[i]->m_szDebugMessage );
				m_PendingItems.Remove( i );
			}
		}
		Msg( "\n" );
		return;
	}	

	for ( int i = m_PendingItems.Count() - 1 ; i >= 0 ; i-- )
	{
		if ( m_PendingItems[i]->m_hItemRequest == pResponse->m_hRequest )
		{
			// this newly created item is meant for us, have the player move it into our first free inventory slot
			uint64 itemID = pResponse->m_ulItemID;
			unsigned long lower32 = itemID & 0xFFFFFFFF;
			unsigned long upper32 = itemID >> 32;
			
			if ( m_PendingItems[i]->m_hPlayer.Get() )
			{
				CSteamID steamIDForPlayer;
				if ( !m_PendingItems[i]->m_hPlayer->GetSteamID( &steamIDForPlayer ) )
				{
					Msg( "Failed to AddStartingWeapons as couldn't get player's SteamID\n" );
					ASWInventoryManager()->ItemLog( "  Failed to AddStartingWeapons as couldn't get player's SteamID\n" );
					return;
				}
				ASWInventoryManager()->ItemLog( "  this is ItemID %I64d for player %s(%d)\n", itemID, m_PendingItems[i]->m_hPlayer->GetPlayerName(), steamIDForPlayer.GetAccountID() );
			}
			else
			{
				ASWInventoryManager()->ItemLog( "  this is ItemID %I64d for NULL player\n", itemID );
			}

			if ( asw_steam_items_debug.GetBool() )
			{
				Msg( "Sending MoveInventory for new item with index: %I64d in pending queue pos %d\n", itemID, i );
				Msg(" sending lower = %lu  upper = %lu\n", lower32, upper32 );
			}

			/*
			uint32 slot = ( m_PendingItems[i]->m_iSlot == -1 ) ? GetFirstEmptySlot() : m_PendingItems[i]->m_iSlot;

			ASWInventoryManager()->ItemLog( "  sending MoveInventory %I64d to slot %lu\n", itemID, (int) slot );

			// tell the client to move this item to the right slot
			CSingleUserRecipientFilter user( m_PendingItems[i]->m_hPlayer.Get() );
			UserMessageBegin( user, "MoveInventory" );
				WRITE_LONG( lower32 );
				WRITE_LONG( upper32 );
				WRITE_SHORT( (int) slot );
				WRITE_LONG( m_iBag );
				WRITE_BYTE( 1 );	// inventory effect
			MessageEnd();
			*/

			// track this item drop for stats
			if ( m_PendingItems[i]->m_DropSource != ASW_DS_NONE )
			{
				uint32 iNumAttribs = 0;
				uint32 iItemDefinitionIndex = 0;
				uint32 iEntityLevel = 0;
				int32 iEntityQuality = AE_ITEM_INVALID;
				uint32 iInventoryPosition = 0;
				uint32 unQuantityThatIsntUsedByAnythingYet;

				if ( SteamUserItems()->GetItemByID( itemID,
					GETITEMBYID_THROWAWAY_SECOND_PARAMETER
					&iItemDefinitionIndex,
					&iEntityLevel,
					&iEntityQuality,
					&iInventoryPosition,
					&unQuantityThatIsntUsedByAnythingYet,
					&iNumAttribs ) )
				{
					CASW_GameStats.Event_ItemDropped( NULL, m_PendingItems[i]->m_DropSource, vec3_origin,
						itemID, iEntityLevel, (EItemQuality) iEntityQuality, iItemDefinitionIndex, iNumAttribs );
				}
			}

			m_PendingItems.Remove( i );
			return;
		}		
	}
	ASWInventoryManager()->ItemLog( "  Bag %d Couldn't find item of ID %I64d in our list of pending items.  List:\n", GetBag(), pResponse->m_ulItemID );
	for ( int i = m_PendingItems.Count() - 1 ; i >= 0 ; i-- )
	{
		ASWInventoryManager()->ItemLog( "  Pending request[%d] hItemRequest = %d for player %s debug %s", i, m_PendingItems[i]->m_hItemRequest,
			m_PendingItems[i]->m_hPlayer.Get() ? m_PendingItems[i]->m_hPlayer.Get()->GetPlayerName() : "NULL", m_PendingItems[i]->m_szDebugMessage );
	}
}

void CASW_BagInventory::DumpPendingItemQueue()
{
	if ( asw_steam_items_debug.GetBool() )
	{
		Msg( "Bag %d has %d pending items:\n", GetBag(), m_PendingItems.Count() );
	}
	for ( int i = 0; i < m_PendingItems.Count(); i++ )
	{
		CASW_Pending_New_Item *pItem = m_PendingItems[i];
		if ( asw_steam_items_debug.GetBool() )
		{
			Msg( "MarineID %d slot %d player=%d debug:%s\n", pItem->m_iPersistentMarineID, pItem->m_iSlot, pItem->m_hPlayer.Get() ? pItem->m_hPlayer->entindex() : -1,
				pItem->m_szDebugMessage );
		}
	}
}
#endif

uint32 CASW_BagInventory::FindEmptySlot( int iStartSlot )
{
	uint32 iBackpackSlot = 0;
	for ( int k = iStartSlot; k < GetBagSize() ; k++ )
	{
		if ( GetItemByPosition( InventoryManager()->GetBackendPositionFor( GetBag(), k ) ) == NULL )
		{
			iBackpackSlot = k;
			break;
		}
	}
	return iBackpackSlot;
}

void CASW_BagInventory::InventoryReceived( EItemRequestResult eResult, int iItems )
{
	BaseClass::InventoryReceived( eResult, iItems );	

#ifdef CLIENT_DLL
	if ( m_MovingItemsToBackpack != MTB_NONE )
	{
		MoveItemsToBackpack( m_MovingItemsToBackpack );
	}
#endif
}

CScriptCreatedItem* CASW_BagInventory::GetItemBySlot( int iSlot, int *pIndex )
{
	return GetItemByPosition( ASWInventoryManager()->GetBackendPositionFor( GetBag(), iSlot ), pIndex );
}