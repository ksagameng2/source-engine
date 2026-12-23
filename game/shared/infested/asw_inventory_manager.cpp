//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "asw_inventory_manager.h"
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
	#include "PersistentLoadoutPanel.h"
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

ConVar asw_steam_items_debug( "asw_steam_items_debug", "0", FCVAR_REPLICATED, "Prints debug messages about steam items" );
extern ConVar asw_use_item_identification;

//-----------------------------------------------------------------------------
CASW_InventoryManager g_ASWInventoryManager;
CInventoryManager *InventoryManager( void )
{
	return &g_ASWInventoryManager;
}
CASW_InventoryManager *ASWInventoryManager( void )
{
	return &g_ASWInventoryManager;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CASW_InventoryManager::CASW_InventoryManager( void )
#if !defined(NO_STEAM)
#ifdef GAME_DLL

#else
	: m_CallbackItemGranted( this, &CASW_InventoryManager::OnItemGranted )
#endif
#endif
{
#ifdef CLIENT_DLL
	m_LocalBackpack.SetBag( BAG_BACKPACK );
	m_LocalStore.SetBag( BAG_STORE );	
#endif
}

#ifdef CLIENT_DLL
static void __MsgFunc_DeleteInventory( bf_read &msg )
{
	unsigned long lower32 = msg.ReadLong();
	unsigned long upper32 = msg.ReadLong();

	if ( asw_steam_items_debug.GetBool() )
	{
		Msg(" DeleteInventory recieved lower = %lu  upper = %lu\n", lower32, upper32 );
	}

	uint64 itemID = upper32;
	itemID = ( itemID << 32 ) | lower32;

	if ( asw_steam_items_debug.GetBool() )
	{
		Msg( "Received DeleteInventory %I64d\n", itemID );
	}

	if ( SteamClient() && SteamUserItems() )
	{
		SteamUserItems()->DeleteItem( itemID );
	}
	else
	{
		Msg( "Failed to DeleteInventory as no SteamUserItems\n" );
	}
}
#endif

//-----------------------------------------------------------------------------
// Purpose: Setup localization and hook messages
//-----------------------------------------------------------------------------
void CASW_InventoryManager::PostInit( void )
{
#ifdef CLIENT_DLL
	g_pVGuiLocalize->AddFile( "scripts/items/attributes_%language%.txt" );
	g_pVGuiLocalize->AddFile( "scripts/items/items_%language%.txt" );
#endif

	BaseClass::PostInit();

#ifdef CLIENT_DLL
	for( int i = 0; i < MAX_SPLITSCREEN_PLAYERS; ++i )
	{
		ACTIVE_SPLITSCREEN_PLAYER_GUARD( i );
		//HOOK_MESSAGE( MoveInventory );
		HOOK_MESSAGE( DeleteInventory );
	}
#endif
	BuffData()->Init();
}


#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_InventoryManager::UpdateLocalInventory( void )
{
	BaseClass::UpdateLocalInventory();

	if ( steamapicontext->SteamUser() )
	{
		CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();

		CBagInventory *pBackpack = GetLocalBackpack();
		if ( pBackpack )
		{
			SteamRequestInventory( pBackpack, steamID );
		}

		CBagInventory *pStore = GetLocalStore();
		if ( pStore )
		{
			SteamRequestInventory( pStore, steamID );
		}
	}	
}

void CASW_InventoryManager::UpdateMarineInventories()
{
	CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
	for ( int i = 0 ; i < m_MarineInventory.Count() ; i++ )
	{
		ASWInventoryManager()->SteamRequestInventory( m_MarineInventory[i], steamID );
	}
};

void CASW_InventoryManager::TryUpdatingInventoryPositions()
{
	/*
	ASWInventoryManager()->ItemLog( "CASW_InventoryManager::TryUpdatingInventoryPositions\n" );
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		CASW_BagInventory *pBag = dynamic_cast<CASW_BagInventory*>( m_pInventories[i].pInventory );
		if ( pBag )
		{
			pBag->TryUpdatingPositions();
		}
	}
	*/
}

void CASW_InventoryManager::OnItemGranted( ItemGranted_t *pResponse )
{
	BaseClass::OnItemGranted( pResponse );

	TryUpdatingInventoryPositions();
}

#else

//-----------------------------------------------------------------------------
//	1) Tells client to delete items he has dropped
//  2) Grants all carried items to the player
//  3) Queues position updates for all weapons
//-----------------------------------------------------------------------------
void CASW_InventoryManager::UpdateSteamLoadout( CASW_Marine_Resource *pMR )
{
	if ( !SteamClient() || !SteamUserItems() || !pMR )
		return;

	CASW_Player *pPlayer = pMR->GetCommander();
	if ( !pPlayer )
	{
		Msg( "Failed to UpdateSteamLoadout as marine has no valid commander\n" );
		return;
	}

	CSteamID steamIDForPlayer;
	if ( !pPlayer->GetSteamID( &steamIDForPlayer ) )
	{
		Msg( "Failed to UpdateSteamLoadout as couldn't get player's SteamID\n" );
		return;
	}

	Msg( "UpdateSteamLoadout. Listing queued items:\n" );
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		CASW_BagInventory *pBag = dynamic_cast<CASW_BagInventory*>( m_pInventories[i].pInventory );
		if ( pBag )
		{
			pBag->DumpPendingItemQueue();
		}
		else
		{
			Msg( "Skipped non asw bag inventory\n" );
		}
	}

	// go through and have this client delete any items they no longer have
	for ( int i = m_QueuedItemDeletions.Count() - 1 ; i >= 0 ; i-- )
	{
		CASW_Queued_Item_Deletion *pDeletion = m_QueuedItemDeletions[i];
		if ( !pDeletion )
			continue;

		if ( pDeletion->m_SteamID != steamIDForPlayer )
			continue;

		uint64 itemID = pDeletion->m_ItemID;
		unsigned long lower32 = itemID & 0xFFFFFFFF;
		unsigned long upper32 = itemID >> 32;

		// tell the client to delete this tiem
		CSingleUserRecipientFilter user( pPlayer );
		UserMessageBegin( user, "DeleteInventory" );
		WRITE_LONG( lower32 );
		WRITE_LONG( upper32 );

		//WRITE_SHORT( pMR->GetProfile()->GetPersistentMarineID() );
		MessageEnd();

		m_QueuedItemDeletions.Remove( i );
	}

	// have this player claim every item in the marine's inventory
	for ( int i = 0 ; i < pMR->m_hScavengedLoot.Count(); i++ )
	{
		CASW_Weapon *pWeapon = dynamic_cast<CASW_Weapon*>( pMR->m_hScavengedLoot[ i ].Get() );
		if ( !pWeapon )
			continue;

		CScriptCreatedItem *pScriptCreatedItem = pWeapon->GetAttributeContainer() ? pWeapon->GetAttributeContainer()->GetItem() : NULL;
		if ( !pScriptCreatedItem )
			continue;

		if ( asw_use_item_identification.GetBool())
		{
			if ( static_cast<CASWScriptCreatedItem*>( pScriptCreatedItem )->IsAmmo() )
				continue;

			if ( static_cast<CASWScriptCreatedItem*>( pScriptCreatedItem )->IsQuestItem() )
				continue;
		}

		CASW_Pending_Loadout_Update *pUpdate = new CASW_Pending_Loadout_Update;
		pUpdate->m_pScriptItem = pScriptCreatedItem;
		pUpdate->m_DesiredInventorySlot = i;
		pUpdate->m_OriginalID = pScriptCreatedItem->GetGlobalIndex();
		pUpdate->m_hPlayer = pPlayer;
		pUpdate->m_hMarineResource = pMR;

		if ( i >= GetStartInventoryBeltSlot() && i <= GetEndInventoryBeltSlot() )
		{
			// track this item claim
			CASW_GameStats.Event_ItemClaimed( steamIDForPlayer, pScriptCreatedItem );
		}

		SteamUserItems()->GrantItemToUser( pScriptCreatedItem->GetGlobalIndex(), steamIDForPlayer );

		m_PendingLoadoutUpdates.AddToTail( pUpdate );
	}
}

//-----------------------------------------------------------------------------
//	Tells client to send weapon positions to Steam
//-----------------------------------------------------------------------------
/*
void CASW_InventoryManager::UpdateSteamLoadoutPositions( CASW_Marine_Resource *pMR )
{
	if ( !SteamClient() || !SteamUserItems() || !pMR )
		return;

	CASW_Player *pPlayer = pMR->GetCommander();
	if ( !pPlayer )
	{
		Msg( "Failed to UpdateSteamLoadout as marine has no valid commander\n" );
		return;
	}

	CASW_Marine *pMarine = pMR->GetMarineEntity();
	if ( !pMarine || !pMR->GetProfile() )
	{
		Msg( "Failed to UpdateSteamLoadout as no valid marine entity or no marine profile\n" );
		return;
	}

	// have this player claim every item in the marine's inventory
	for ( int i = 0 ; i < GetInventoryBeltSlots() + GetInventoryEquipSlots() + GetInventorySuitUpgradeSlots(); i++ )
	{
		CASW_Weapon *pWeapon = pMarine->GetASWWeapon( i );
		if ( !pWeapon )
			continue;

		CScriptCreatedItem *pScriptCreatedItem = pWeapon->GetAttributeContainer() ? pWeapon->GetAttributeContainer()->GetItem() : NULL;
		if ( !pScriptCreatedItem )
			continue;

		if ( asw_use_item_identification.GetBool())
		{
			if ( static_cast<CASWScriptCreatedItem*>( pScriptCreatedItem )->IsAmmo() )
				continue;

			if ( static_cast<CASWScriptCreatedItem*>( pScriptCreatedItem )->IsQuestItem() )
				continue;
		}

		uint64 itemID = pScriptCreatedItem->GetGlobalIndex();
		unsigned long lower32 = itemID & 0xFFFFFFFF;
		unsigned long upper32 = itemID >> 32;

		if ( asw_steam_items_debug.GetBool() )
		{
			Msg( "Sending MoveInventory for item with index: %I64d in slot %d\n", itemID, i );
			Msg(" sending lower = %lu  upper = %lu\n", lower32, upper32 );
		}

		
		// tell the client to move this item to the right slot
		CSingleUserRecipientFilter user( pPlayer );
		UserMessageBegin( user, "MoveInventory" );
		WRITE_LONG( lower32 );
		WRITE_LONG( upper32 );
		WRITE_SHORT( i );
		WRITE_LONG( pMR->GetProfile()->Inventory()->GetBag() );
		WRITE_BYTE( 0 );	// inventory effect
		MessageEnd();
	}
}
*/

//-----------------------------------------------------------------------------
//	Server callback when an item is granted to a player
//-----------------------------------------------------------------------------
void CASW_InventoryManager::OnItemGranted( GSGrantItemToUser_t *pResponse )
{
	VPROF("CASW_InventoryManager::OnItemGranted");
	BaseClass::OnItemGranted( pResponse );

	if ( asw_steam_items_debug.GetBool() )
	{
		Msg( "Item granted to user response: %I64d\n", pResponse->m_eResult );
	}

	// find the item in our pending list
	for ( int i = 0 ; i < m_PendingLoadoutUpdates.Count() ; i++ )
	{
		if ( m_PendingLoadoutUpdates[i]->m_OriginalID == pResponse->m_ulItemIDOld )
		{
			CASW_Pending_Loadout_Update *pUpdate = m_PendingLoadoutUpdates[i];

			// if we were granted the item okay, then delete the old temp weapon and spawn a new permanent one
			if ( pResponse->m_eResult == k_EItemRequestResultOK && pUpdate && pUpdate->m_hPlayer.Get() && pUpdate->m_hMarineResource.Get() && pUpdate->m_hMarineResource->GetMarineEntity() )
			{
				//UpdateInventoryPos( pResponse->m_SteamID, pResponse->m_ulItemIDPermanent );

				CScriptCreatedItem *pItem = NULL;
				CASW_Player *pPlayer = pUpdate->m_hPlayer.Get();
				CASW_Marine *pMarine = pUpdate->m_hMarineResource->GetMarineEntity();
				if ( pPlayer && pPlayer->Inventory() )
				{
					// this fails since the item isn't in the inventory yet
					pItem = pPlayer->Inventory()->GetInventoryItemByGlobalIndex( pResponse->m_ulItemIDPermanent );
				}
				
				if ( pItem )
				{
					CASW_Weapon* pWeapon = dynamic_cast<CASW_Weapon*>( ItemGeneration()->GenerateItemFromScriptData( pItem, vec3_origin, vec3_angle ) );
					if ( pWeapon )
					{
						// find the old weapon occupying this slot
						CASW_Weapon *pOldWeapon = pMarine->GetASWWeapon( pUpdate->m_DesiredInventorySlot );
						if ( pOldWeapon )
						{
							pOldWeapon->DestroyHeldItem();
						}
						int iPrimaryAmmo = pWeapon->GetDefaultClip1();	
						int iSecondaryAmmo = pWeapon->GetDefaultClip2();

						pWeapon->SetClip1( iPrimaryAmmo );
						pWeapon->SetClip2( iSecondaryAmmo );
						
						// equip the weapon
						pMarine->Weapon_Equip_In_Index( pWeapon, pUpdate->m_DesiredInventorySlot );
						if ( asw_steam_items_debug.GetBool() )
						{
							Msg( "Equipped new weapon successfully\n" );
						}
					}
					else
					{
						Msg( "failed to GenerateItemFromScriptData for new permanent weapon\n" );
					}
				}
				else
				{
					Msg( "Failed to swap temp weapon for a permanent one, as couldn't find permanent weapon in the player's inventory\n" );
				}
			}

			m_PendingLoadoutUpdates.Remove( i );
			delete pUpdate;
			break;
		}
	}
}

void CASW_InventoryManager::OnWeaponPickedUp( CASW_Player *pPlayer, CASW_Weapon *pWeapon )
{
	if ( !pWeapon || !pWeapon->GetAttributeContainer() || !pWeapon->GetAttributeContainer()->GetItem() )
		return;

	CSteamID steamIDForPlayer;
	if ( !pPlayer->GetSteamID( &steamIDForPlayer ) )
	{
		Msg( "Failed OnWeaponPickedUp as couldn't get player's SteamID\n" );
		return;
	}

	for ( int i = m_QueuedItemDeletions.Count() - 1 ; i >= 0 ; i-- )
	{
		if ( m_QueuedItemDeletions[i]->m_SteamID == steamIDForPlayer && m_QueuedItemDeletions[i]->m_ItemID == pWeapon->GetAttributeContainer()->GetItem()->GetGlobalIndex() )
		{
			m_QueuedItemDeletions.Remove( i );
		}
	}

	if ( asw_steam_items_debug.GetBool() )
	{
		Msg( "OnWeaponPickedUp %s\n", pWeapon->GetClassname() );
	}
}

// called when an item is about to be destroyed (so we can add it to our delete queue)
void CASW_InventoryManager::PreItemDestroy( CASW_Player *pPlayer, CASW_Weapon *pWeapon )
{
	if ( !pPlayer || !pWeapon || !pWeapon->GetAttributeContainer() || !pWeapon->GetAttributeContainer()->GetItem() )
		return;

	CSteamID steamIDForPlayer;
	if ( !pPlayer->GetSteamID( &steamIDForPlayer ) )
	{
		Msg( "Failed to queue item deletion as couldn't get player's SteamID\n" );
		return;
	}
	if ( asw_steam_items_debug.GetBool() )
	{
		Msg( "PreItemDestroy %s\n", pWeapon->GetClassname() );
	}

	CASW_Queued_Item_Deletion *pDeletion = new CASW_Queued_Item_Deletion;
	pDeletion->m_ItemID = pWeapon->GetAttributeContainer()->GetItem()->GetGlobalIndex();
	pDeletion->m_SteamID = steamIDForPlayer;
	m_QueuedItemDeletions.AddToTail( pDeletion );
}

void asw_update_steam_loadout_f()
{
	CASW_Player *pPlayer = ToASW_Player(UTIL_GetCommandClient());
	if ( !pPlayer || !pPlayer->GetMarine() )
		return;

	ASWInventoryManager()->UpdateSteamLoadout( pPlayer->GetMarine()->GetMarineResource() );
}
ConCommand asw_update_steam_loadout( "asw_update_steam_loadout", asw_update_steam_loadout_f, "Informs steam of your newly carried equipment", 0);

void item_add_attribute_f( const CCommand &args )
{
	if ( args.ArgC() < 3 )
	{
		Msg( "Usage: item_add_attribute <attribute ID> <value>\n" );
	}
	CASW_Player *pPlayer = ToASW_Player(UTIL_GetCommandClient());
	if ( !pPlayer || !pPlayer->GetMarine() )
		return;

	CASW_Marine *pMarine = pPlayer->GetMarine();
	CBaseCombatWeapon *pWeapon = pMarine->GetActiveWeapon();
	if ( !pWeapon || !pWeapon->GetAttributeContainer() || !pWeapon->GetAttributeContainer()->GetItem() )
		return;

	CScriptCreatedItem *pItem = pWeapon->GetAttributeContainer()->GetItem();
	CScriptCreatedAttribute *pAttribute = new CScriptCreatedAttribute( atoi( args[1] ) );
	pAttribute->SetValue( atof( args[2] ) );
	pItem->AddAttribute( pAttribute );
}
ConCommand item_add_attribute( "item_add_attribute", item_add_attribute_f, "Adds an attribute to your marine's current weapon (non-persistent)", FCVAR_CHEAT );

#endif


#ifdef CLIENT_DLL
void CASW_InventoryManager::UpdateInventoryPos( CSteamID &steamID, globalindex_t iGlobalIndex )
{
	BaseClass::UpdateInventoryPos( steamID, iGlobalIndex );

	// item has been moved, check for moving newly looted items to the backpack
	if ( ASWGameRules() && ASWGameRules()->GetGameState() == ASW_GS_BRIEFING )
	{
		m_LocalInventory.MoveItemsToBackpack( MTB_LOOT );
	}
}

void CASW_InventoryManager::OnFinishedPositionUpdates()
{
	if ( m_LocalInventory.m_MovingItemsToBackpack != MTB_NONE )
	{		
		m_LocalInventory.MoveItemsToBackpack( m_LocalInventory.m_MovingItemsToBackpack );
	}
}
#endif