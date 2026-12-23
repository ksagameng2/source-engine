//========= Copyright (c) 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "portal2_item_inventory.h"
#include "econ_entity_creation.h"
#include "portal2_item_system.h"
#include "vgui/ilocalize.h"
#include "tier3/tier3.h"
#ifdef CLIENT_DLL
#include "c_portal_player.h"
#include "item_pickup_panel.h"
#include "keyvalues.h"
#include "filesystem.h"
#include "econ_ui.h"
#include "ienginevgui.h"
#include "portal_mp_gamerules.h"
#include "store/store_page.h"
#include "store/store_panel.h"
//#include "econ_notifications.h"
#include "gc_clientsystem.h"
#include "econ/econ_item_preset.h"
#else
#include "portal_player.h"
#include "gc_serversystem.h"
#endif
#include "econ_game_account_client.h"
#include "gcsdk/gcclientsdk.h"
#include "econ_gcmessages.h"
#include "portal_gamerules.h"
#include "econ_item.h"
#include "game_item_schema.h"

#ifdef CLIENT_DLL
#include "gc_clientsystem.h"
#else // !CLIENT_DLL
#include "gc_serversystem.h"
#endif // CLIENT_DLL

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace GCSDK;

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
//class CEconNotification_HasNewItems : public CEconNotification
//{
//public:
//	CEconNotification_HasNewItems() : CEconNotification()
//	{
//		m_bHasTriggered = false;
//	}
//
//	~CEconNotification_HasNewItems()
//	{
//		if ( !m_bHasTriggered )
//		{
//			m_bHasTriggered = true;
//			PortalInventoryManager()->ShowItemsPickedUp( true, true, true );
//		}
//	}
//
//	virtual void MarkForDeletion()
//	{
//		m_bHasTriggered = true;
//
//		CEconNotification::MarkForDeletion();
//	}
//
//	virtual bool CanBeTriggered() { return true; }
//	virtual void Trigger()
//	{
//		m_bHasTriggered = true;
//		PortalInventoryManager()->ShowItemsPickedUp( true );
//		MarkForDeletion();
//	}
//
//	static bool IsNotificationType( CEconNotification *pNotification ) { return dynamic_cast< CEconNotification_HasNewItems *>( pNotification ) != NULL; }
//
//private:
//
//	bool m_bHasTriggered;
//};
#endif
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool AreSlotsConsideredIdentical( int iBaseSlot, int iTestSlot )
{
	if ( iBaseSlot == LOADOUT_POSITION_MISC )
	{
		return iTestSlot == LOADOUT_POSITION_MISC
			/*|| iTestSlot == LOADOUT_POSITION_MISC2*/
			/*|| iTestSlot == LOADOUT_POSITION_MISC3*/
			;
	}

	return iBaseSlot == iTestSlot;
}

//-----------------------------------------------------------------------------
CPortalInventoryManager g_PortalInventoryManager;
CInventoryManager *InventoryManager( void )
{
	return &g_PortalInventoryManager;
}
CPortalInventoryManager *PortalInventoryManager( void )
{
	return &g_PortalInventoryManager;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPortalInventoryManager::CPortalInventoryManager( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalInventoryManager::PostInit( void )
{
	BaseClass::PostInit();
	GenerateBaseItems();
}

//-----------------------------------------------------------------------------
// Purpose: Generate & store the base item details for each class & loadout slot
//-----------------------------------------------------------------------------
void CPortalInventoryManager::GenerateBaseItems( void )
{
	for ( int iClass = 0; iClass < LOADOUT_COUNT; iClass++ )
	{
		for ( int slot = 0; slot < LOADOUT_POSITION_COUNT; slot++ )
		{
			// Portal has no base items
			m_pBaseLoadoutItems[iClass][slot].Invalidate();
		}
	}
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortalInventoryManager::EquipItemInLoadout( int iClass, int iSlot, itemid_t iItemID )
{
	if ( !steamapicontext || !steamapicontext->SteamUser() )
		return false;

	// If they pass in a 0 item id, we're just clearing the loadout slot
	if ( !iItemID )
		return m_LocalInventory.ClearLoadoutSlot( iClass, iSlot );

	CEconItemView *pItem = m_LocalInventory.GetInventoryItemByItemID( iItemID );
	if ( !pItem )
		return false;

	// Do we already have an item equipped in this slot?
	Assert( AreSlotsConsideredIdentical( pItem->GetStaticData()->GetLoadoutSlot(iClass), iSlot ) );

	CEconItemView *pItemAlreadyInPosition = GetItemInLoadoutForClass( iClass, iSlot );
	if ( pItemAlreadyInPosition && pItemAlreadyInPosition->GetItemID() )
	{
		// Are we trying to equip the item that's already there?
		if ( pItemAlreadyInPosition->IsValid() && pItemAlreadyInPosition->GetItemID() == pItem->GetItemID() )
			return true;

		// Unequip it.
		pItemAlreadyInPosition->UpdateEquippedState( iClass, INVALID_EQUIPPED_SLOT );
		UpdateInventoryEquippedState( &m_LocalInventory, pItemAlreadyInPosition->GetItemID(), iClass, INVALID_EQUIPPED_SLOT );
	}

	// We check for validity on the GC when we equip items, but we can't really trust anyone
	// and so we check here as well.
	if ( !AreSlotsConsideredIdentical( pItem->GetStaticData()->GetLoadoutSlot(iClass), iSlot ) ||
		 !pItem->GetStaticData()->CanBeUsedByClass( iClass ) )
	{
		return false;
	}

	// Equip the new item
	pItem->UpdateEquippedState( iClass, iSlot );
	UpdateInventoryEquippedState( &m_LocalInventory, iItemID, iClass, iSlot );

	// TODO: Prediction
	// Item has been moved, so update our loadout.
	//m_LoadoutItems[iClass][iSlot] = iItemID;
	return true;

	
}

//-----------------------------------------------------------------------------
// Purpose: Fills out pList with all inventory items that could fit into the specified loadout slot for a given class
//-----------------------------------------------------------------------------
int	CPortalInventoryManager::GetAllUsableItemsForSlot( int iClass, int iSlot, CUtlVector<CEconItemView*> *pList )
{
	Assert( iClass >= 0 && iClass < LOADOUT_COUNT );
	Assert( iSlot >= -1 && iSlot < LOADOUT_POSITION_COUNT );

	int iCount = m_LocalInventory.GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CEconItemView *pItem = m_LocalInventory.GetItem(i);
		CPortal2ItemDefinition *pItemData = pItem->GetStaticData();

		if ( !pItemData->CanBeUsedByClass(iClass) )
			continue;

		// Passing in iSlot of -1 finds all items usable by the class
		if ( iSlot >= 0 && pItem->GetStaticData()->GetLoadoutSlot(iClass) != iSlot )
			continue;

		// Ignore unpack'd items
		if ( IsUnacknowledged( pItem->GetInventoryPosition() ) )
			continue;

		pList->AddToTail( m_LocalInventory.GetItem(i) );
	}

	return pList->Count();
}

#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemView *CPortalInventoryManager::GetItemInLoadoutForClass( int iClass, int iSlot, CSteamID *pID )
{
#ifdef CLIENT_DLL
	if ( !pID )
	{
		// If they didn't specify a steamID, use the local player
		if ( !steamapicontext || !steamapicontext->SteamUser() )
			return NULL;

		CSteamID localSteamID = steamapicontext->SteamUser()->GetSteamID();
		pID = &localSteamID;
	}
#endif

	CPortalPlayerInventory *pInv = GetInventoryForPlayer( *pID );
	if ( !pInv )
		return GetBaseItemForClass( iClass, iSlot );

	return pInv->GetItemInLoadout( iClass, iSlot );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPortalPlayerInventory *CPortalInventoryManager::GetInventoryForPlayer( const CSteamID &playerID )
{
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		if ( m_pInventories[i].pInventory->GetOwner() != playerID )
			continue;

		return assert_cast<CPortalPlayerInventory*>( m_pInventories[i].pInventory );
	}

	return NULL;
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CPortalInventoryManager::GetNumItemPickedUpItems( void )
{
	int iResult = 0;
	int iCount = m_LocalInventory.GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		if ( IsUnacknowledged( m_LocalInventory.GetItem(i)->GetInventoryPosition() ) )
		{
			++iResult;
		}
	}
	return iResult;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortalInventoryManager::ShowItemsPickedUp( bool bForce, bool bReturnToGame, bool bNoPanel )
{
	// don't show new items in training, unless forced to do so
	// i.e. purchased something or traded...
	if ( bForce == false /*&& TFGameRules() && TFGameRules()->IsInTraining()*/ )
	{
		return false;
	}

	// Don't bring it up if we're already browsing something in the gameUI
	vgui::VPANEL gameuiPanel = enginevgui->GetPanel( PANEL_GAMEUIDLL );
	if ( !bForce && vgui::ipanel()->IsVisible( gameuiPanel ) )
		return false;

	CUtlVector<CEconItemView*> aItemsFound;

	// Go through the root inventory and find any items that are in the "found" position
	int iCount = m_LocalInventory.GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CEconItemView *pTmp = m_LocalInventory.GetItem(i);
		if ( !pTmp )
			continue;

		if ( pTmp->GetStaticData()->IsHidden() )
			continue;

		uint32 iPosition = pTmp->GetInventoryPosition();
		if ( IsUnacknowledged(iPosition) == false )
			continue;
		if ( GetBackpackPositionFromBackend(iPosition) != 0 )
			continue;

		// Now make sure we haven't got a clientside saved ack for this item.
		// This makes sure we don't show multiple pickups for items that we've found,
		// but haven't been able to move out of unack'd position due to the GC being unavailable.
		if ( HasBeenAckedByClient( pTmp ) )
			continue;

		aItemsFound.AddToTail( pTmp );
	}

	if ( !aItemsFound.Count() )
		return CheckForRoomAndForceDiscard();

	// We're not forcing the player to make room yet. Just show the pickup panel.
	//NotificationQueue_Remove( &CEconNotification_HasNewItems::IsNotificationType );
	CItemPickupPanel *pItemPanel = bNoPanel ? NULL : EconUI()->OpenItemPickupPanel();

	if ( pItemPanel )
	{
		pItemPanel->SetReturnToGame( bReturnToGame );
	}

	for ( int i = 0; i < aItemsFound.Count(); i++ )
	{
		if ( pItemPanel )
		{
			pItemPanel->AddItem( aItemsFound[i] );
		}

		SetAckedByClient( aItemsFound[i] );

		int iMethod = GetUnacknowledgedReason( aItemsFound[i]->GetInventoryPosition() ) - 1;
		if ( iMethod >= ARRAYSIZE( g_pszItemPickupMethodStringsUnloc ) || iMethod < 0 )
			iMethod = 0;
		EconUI()->Gamestats_ItemTransaction( IE_ITEM_RECEIVED, aItemsFound[i], g_pszItemPickupMethodStringsUnloc[iMethod] );

		if ( iMethod+1 == UNACK_ITEM_PREVIEW_ITEM_PURCHASED )
		{
			// If we found a purchased preview item, we want to refresh the store view to remove the discount indicator.
			CStorePage* pStorePage = dynamic_cast<CStorePage*>( EconUI()->GetStorePanel()->GetActivePage() );
			if ( pStorePage )
			{
				pStorePage->UpdateModelPanels();
			}
		}

		// Move it to the first empty backpack position.
		SetItemBackpackPosition( aItemsFound[i], 0, false, true );
	}
	SaveAckFile();

	if ( pItemPanel )
	{
		pItemPanel->MoveToFront();
	}
	
	aItemsFound.Purge();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalInventoryManager::ShowItemsCrafted( CUtlVector<itemid_t> *vecCraftedIndices )
{
	CUtlVector<CEconItemView*> aItemsFound;
	FOR_EACH_VEC( *vecCraftedIndices, i )
	{
		CEconItemView *pItem = m_LocalInventory.GetInventoryItemByItemID( vecCraftedIndices->Element(i) );
		if ( pItem )
		{
			// Now make sure we haven't got a clientside saved ack for this item.
			// This makes sure we don't show multiple pickups for items that we've found,
			// but haven't been able to move out of unack'd position due to the GC being unavailable.
			if ( !HasBeenAckedByClient( pItem ) )
			{
				aItemsFound.AddToTail( pItem );
			}
		}
	}

	if ( !aItemsFound.Count() )
		return;

	//NotificationQueue_Remove( &CEconNotification_HasNewItems::IsNotificationType );
	CItemPickupPanel *pItemPanel = EconUI()->OpenItemPickupPanel();
	for ( int i = 0; i < aItemsFound.Count(); i++ )
	{
		pItemPanel->AddItem( aItemsFound[i] );

		SetAckedByClient( aItemsFound[i] );

#ifdef CLIENT_DLL
		EconUI()->Gamestats_ItemTransaction( IE_ITEM_RECEIVED, aItemsFound[i], "crafted" );
#endif

		// Then move it to the first empty backpack position
		SetItemBackpackPosition( aItemsFound[i], 0, false, true );
	}
	SaveAckFile();
	pItemPanel->MoveToFront();

	aItemsFound.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortalInventoryManager::CheckForRoomAndForceDiscard( void )
{
	// Go through the inventory and attempt to move any items outside the backpack into valid positions.
	// Remember the first item that we failed to move, so we can force a discard later.
	CEconItemView *pItem = NULL;
	const int iMaxItems = m_LocalInventory.GetMaxItemCount();
	int iCount = m_LocalInventory.GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CEconItemView *pTmp = m_LocalInventory.GetItem(i);
		if ( !pTmp )
			continue;

		if ( pTmp->GetStaticData()->IsHidden() )
			continue;

		uint32 iPosition = pTmp->GetInventoryPosition();
		if ( IsUnacknowledged(iPosition) || GetBackpackPositionFromBackend(iPosition) > iMaxItems )
		{
			if ( !SetItemBackpackPosition( pTmp, 0, false, false ) )
			{
				pItem = pTmp;
				break;
			}
		}
	}

	// If we're not over the limit, we're done.
	if ( ( iCount - m_iPredictedDiscards ) <= iMaxItems )
		return false;

	if ( !pItem )
		return false;

	// We're forcing the player to make room for items he's found. Bring up that panel with the first item over the limit.
	CItemDiscardPanel *pDiscardPanel = EconUI()->OpenItemDiscardPanel();
	pDiscardPanel->SetItem( pItem );
	return true;
}
#endif

//-----------------------------------------------------------------------------
// Purpose: Does a mapping to a "class" index based on a class index and a preset index, so that presets can be stored in the GC.
//-----------------------------------------------------------------------------
equipped_class_t CPortalInventoryManager::DoClassMapping( equipped_class_t unClass, equipped_preset_t unPreset )
{
	return ( unPreset << 8 ) | unClass;
}

//-----------------------------------------------------------------------------
// Purpose: Returns the item data for the base item in the loadout slot for a given class
//-----------------------------------------------------------------------------
CEconItemView *CPortalInventoryManager::GetBaseItemForClass( int iClass, int iSlot )
{
	Assert( iClass >= 0 && iClass < LOADOUT_COUNT );
	Assert( iSlot >= 0 && iSlot < LOADOUT_POSITION_COUNT );
	return &m_pBaseLoadoutItems[iClass][iSlot];
}

//-----------------------------------------------------------------------------
// Purpose: Fills out the vector with the sets that are currently active on the specified player & class
//-----------------------------------------------------------------------------
void CPortalInventoryManager::GetActiveSets( CUtlVector<const CEconItemSetDefinition *> *pItemSets, CSteamID steamIDForPlayer, int iClass )
{
	pItemSets->Purge();

	CEconItemSchema *pSchema = ItemSystem()->GetItemSchema();
	if ( !pSchema )
		return;

	// Loop through all the items we have equipped, and build a list of only set items
	// Accumulate a list of our equipped set items.
	CUtlVector<CEconItemView*> equippedSetItems;
	for ( int i = 0; i < LOADOUT_POSITION_COUNT; i++ )
	{
		CEconItemView *pItem = NULL;

#ifdef GAME_DLL
		// On the server we need to look at what the player actually has equipped
		// because they might be on a tournament server that's using an item_whitelist
		CPortal_Player *pPlayer = ToPortalPlayer( GetPlayerBySteamID( steamIDForPlayer ) );
		if ( pPlayer && pPlayer->Inventory() )
		{
			pItem = pPlayer->GetItemInLoadoutSlot( i );
		}
#else
		pItem = PortalInventoryManager()->GetItemInLoadoutForClass( iClass, i, &steamIDForPlayer );
#endif		

		if ( !pItem )
			continue;

		CEconItemDefinition* pData = pItem->GetStaticData();
		if ( !pData )
			continue;

		if ( pData->GetItemSetIndex() < 0 )
			continue; // Ignore items that don't have set bonuses.

		equippedSetItems.AddToTail( pItem );
	}

	// Find out which sets to apply.
	CUtlVector<const char*> testedSets;
	for ( int inv = 0; inv < equippedSetItems.Count(); inv++ )
	{
		CEconItemView *pItem = equippedSetItems[inv];
		if ( !pItem )
			continue;

		const CEconItemSetDefinition *pItemSet = pSchema->GetItemSetByIndex( pItem->GetStaticData()->GetItemSetIndex() );
		if ( !pItemSet )
			continue;

		if ( testedSets.HasElement( pItemSet->m_pszName ) )
			continue; // Don't try to apply set bonuses we have already tested.

		testedSets.AddToTail( pItemSet->m_pszName );

		// Count how much of this set we have equipped.
		int iSetItemsEquipped = 0;
		for ( int i=0; i<pItemSet->m_iItemDefs.Count(); i++ )
		{
			unsigned int iIndex = pItemSet->m_iItemDefs[i];

			for ( int j=0; j<equippedSetItems.Count(); j++ )
			{
				CEconItemView *pTestItem = equippedSetItems[j];
				if ( iIndex == pTestItem->GetItemIndex() )
				{
					iSetItemsEquipped++;
					break;
				}
			}
		}

		if ( iSetItemsEquipped == pItemSet->m_iItemDefs.Count() )
		{
			// The entire set is equipped. 
			pItemSets->AddToTail( pItemSet );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: We're generating a base item. We need to add the game-specific keys to the criteria so that it'll find the right base item.
//-----------------------------------------------------------------------------
void CPortalInventoryManager::AddBaseItemCriteria( baseitemcriteria_t *pCriteria, CItemSelectionCriteria *pSelectionCriteria )
{
	pSelectionCriteria->BAddCondition( "used_by_classes", k_EOperator_Subkey_Contains, ItemSystem()->GetItemSchema()->GetClassUsabilityStrings()[pCriteria->iClass], true );
	pSelectionCriteria->BAddCondition( "item_slot", k_EOperator_String_EQ, ItemSystem()->GetItemSchema()->GetLoadoutStrings()[pCriteria->iSlot], true );
}


//=======================================================================================================================
// PLAYER INVENTORY
//=======================================================================================================================
// Inventory Less function.
// Used to sort the inventory items into their positions.
class CPortalInventoryListLess
{
public:
	bool Less( const CEconItemView &src1, const CEconItemView &src2, void *pCtx )
	{
		if ( src1.GetInventoryPosition() > src2.GetInventoryPosition() )
			return true;

		return false;
	}
};


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPortalPlayerInventory::CPortalPlayerInventory()
{
	m_aInventoryItems.SetLessContext( this );

	memset( m_LoadoutItems, LOADOUT_SLOT_USE_BASE_ITEM, sizeof(m_LoadoutItems) );
	ClearClassLoadoutChangeTracking();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerInventory::SOUpdated( const CSteamID & steamIDOwner, const GCSDK::CSharedObject *pObject )
{
	BaseClass::SOUpdated( steamIDOwner, pObject );

#ifdef CLIENT_DLL
	if ( pObject->GetTypeID() != CEconItem::k_nTypeID )
		return;

	// Clear out any predicted backpack slots when items move into them
	CEconItem *pEconItem = (CEconItem *)pObject;
	int iBackpackPos = PortalInventoryManager()->GetBackpackPositionFromBackend( pEconItem->GetInventoryToken() );
	PortalInventoryManager()->PredictedBackpackPosFilled( iBackpackPos );
#endif // CLIENT_DLL
}

void CPortalPlayerInventory::OnHasNewItems()
{
	BaseClass::OnHasNewItems();
#ifdef CLIENT_DLL
	/*
	NotificationQueue_Remove( &CEconNotification_HasNewItems::IsNotificationType );
	CEconNotification_HasNewItems *pNotification = new CEconNotification_HasNewItems();
	pNotification->SetText( "TF_HasNewItems" );
	pNotification->SetLifetime( engine->IsInGame() ? 7.0f : 60.0f );
	NotificationQueue_Add( pNotification );	
	*/
#endif
}

#ifdef _DEBUG
#ifdef CLIENT_DLL
//CON_COMMAND( cl_newitem_test, "Tests the new item ui notification." )
//{
//	if ( steamapicontext == NULL || steamapicontext->SteamUser() == NULL )
//		return;
//
//	CEconNotification_HasNewItems *pNotification = new CEconNotification_HasNewItems();
//	pNotification->SetText( "TF_HasNewItems" );
//	pNotification->SetLifetime( engine->IsInGame() ? 7.0f : 60.0f );
//	NotificationQueue_Add( pNotification );
//}
#endif
#endif // _DEBUG

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerInventory::ValidateInventoryPositions( void )
{
	BaseClass::ValidateInventoryPositions();

#ifdef CLIENT_DLL
	bool bHasNewItems = false;
	const int iMaxItems = GetMaxItemCount();
	// First, check for duplicate positions
	int iCount = m_aInventoryItems.Count();
	for ( int i = iCount-1; i >= 0; i-- )
	{
		uint32 iPosition = m_aInventoryItems[i].GetInventoryPosition();

		// Waiting to be acknowledged?
		if ( IsUnacknowledged(iPosition) )
		{
			bHasNewItems = true;
			continue;
		}

		bool bInvalidSlot = false;
		if ( !IsNewPositionFormat(iPosition) )
		{
			ConvertOldFormatInventoryToNew();
			break;
		}

		// Inside the backpack?
		if ( i < (iCount-1) )
		{
			// We're not in an invalid slot yet. But if we're in the same position as another item, we should be moved too.
			int iPos1 = PortalInventoryManager()->GetBackpackPositionFromBackend(iPosition);
			int iPos2 = PortalInventoryManager()->GetBackpackPositionFromBackend(m_aInventoryItems[i+1].GetInventoryPosition());
			if ( iPos1 == iPos2 )
			{
				Warning("WARNING: Found item in a duplicate backpack position. Moving to the backpack end.\n" );
				bInvalidSlot = true;
			}
		}

		// Make sure it's not outside the backpack extents
		if ( !bInvalidSlot )
		{
			bInvalidSlot = (PortalInventoryManager()->GetBackpackPositionFromBackend(iPosition) > iMaxItems);
		}

		if ( bInvalidSlot  )
		{
			// The item is in an invalid slot. Move it back to the backpack.
			if ( !PortalInventoryManager()->SetItemBackpackPosition( &m_aInventoryItems[i], 0, true ) )
			{
				// We failed to move it to the backpack, because the player has no room.
				// Force them to "refind" the item, which will make them throw something out.
				PortalInventoryManager()->UpdateInventoryPosition( this, m_aInventoryItems[i].GetItemID(), GetUnacknowledgedPositionFor(UNACK_ITEM_DROPPED) );
			}
		}

		// Make sure it isn't equipped by any invalid classes.
		for ( int j = 0; j <= LOADOUT_COUNT; j++ )
		{
			if ( m_aInventoryItems[i].GetStaticData() &&
				 !m_aInventoryItems[i].GetStaticData()->CanBeUsedByClass( j ) &&
				 m_aInventoryItems[i].IsEquippedForClass( j ) )
			{
				// Unequip this item from this class.
				InventoryManager()->UpdateInventoryEquippedState( this, m_aInventoryItems[i].GetItemID(), j, INVALID_EQUIPPED_SLOT );
			}
		}
	}

	if ( bHasNewItems )
	{
		OnHasNewItems();
	}
#endif
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerInventory::ConvertOldFormatInventoryToNew( void )
{
	uint32 iBackpackPos = 1;

	// Loop through all items in the inventory. Move them all to the backpack, and in order.
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		uint32 iPosition = m_aInventoryItems[i].GetInventoryPosition();

		// Waiting to be acknowledged?
		if ( IsUnacknowledged(iPosition) )
			continue;

		PortalInventoryManager()->SetItemBackpackPosition( &m_aInventoryItems[i], iBackpackPos, true );
		iBackpackPos++;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Creates a script item and associates it with this econ item
//-----------------------------------------------------------------------------
void CPortalPlayerInventory::SOCreated( const CSteamID & steamIDOwner, const GCSDK::CSharedObject *pObject )
{
	BaseClass::SOCreated( steamIDOwner, pObject );

	if ( InventoryManager()->GetLocalInventory() == this && GetOwner() == steamIDOwner )
	{
		if ( pObject->GetTypeID() == CEconItem::k_nTypeID )
		{
			//CheckSaxtonMaskAchievement( (CEconItem*)pObject );
		}
	}
}
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerInventory::DumpInventoryToConsole( bool bRoot )
{
	if ( bRoot )
	{
		Msg("========================================\n");
#ifdef CLIENT_DLL
		Msg("(CLIENT) Inventory:\n");
#else
		Msg("(SERVER) Inventory for account (%d):\n", m_OwnerID.GetAccountID() );
#endif
		Msg("  Version: %llu:\n", m_pSOCache ? m_pSOCache->GetVersion() : -1 );
	}

	int iCount = m_aInventoryItems.Count();
	Msg("   Num items: %d\n", iCount );
	for ( int i = 0; i < iCount; i++ )
	{
		Msg("      %s (ID %llu) at backpack slot %d\n", m_aInventoryItems[i].GetStaticData()->GetDefinitionName(), m_aInventoryItems[i].GetItemID(), PortalInventoryManager()->GetBackpackPositionFromBackend( m_aInventoryItems[i].GetInventoryPosition() ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Returns the item in the specified loadout slot for a given class
//-----------------------------------------------------------------------------
CEconItemView *CPortalPlayerInventory::GetItemInLoadout( int iClass, int iSlot )
{
	if ( iSlot < 0 || iSlot >= LOADOUT_POSITION_COUNT )
		return NULL;
	if ( iClass < 0 || iClass >= LOADOUT_COUNT )
		return NULL;

	// If we don't have an item in the loadout at that slot, we return the base item
	if ( m_LoadoutItems[iClass][iSlot] != LOADOUT_SLOT_USE_BASE_ITEM )
	{
		CEconItemView *pItem = GetInventoryItemByItemID( m_LoadoutItems[iClass][iSlot] );

		// To protect against users lying to the backend about the position of their items,
		// we need to validate their position on the server when we retrieve them.
		if ( pItem && AreSlotsConsideredIdentical( pItem->GetStaticData()->GetLoadoutSlot( iClass ), iSlot ) )
			return pItem;
	}

	return PortalInventoryManager()->GetBaseItemForClass( iClass, iSlot );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
static CEconGameAccountClient *GetSOCacheGameAccountClient( CGCClientSharedObjectCache *pSOCache )
{
	if ( !pSOCache )
		return NULL;

	CSharedObjectTypeCache *pTypeCache = pSOCache->GetTypeCache( CEconGameAccountClient::k_nTypeID );
	if ( !pTypeCache || pTypeCache->GetCount() != 1 )
		return NULL;

	CEconGameAccountClient *pGameAccountClient = (CEconGameAccountClient*)pTypeCache->GetObject( 0 );
	return pGameAccountClient;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CPortalPlayerInventory::GetPreviewItemDef( void ) const
{
	CEconGameAccountClient *pGameAccountClient = GetSOCacheGameAccountClient( m_pSOCache );
	if ( !pGameAccountClient  )
		return 0;

	return pGameAccountClient->Obj().preview_item_def();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortalPlayerInventory::CanPurchaseItems( int iItemCount ) const
{
	// If we're not a free trial account, we fall back to our default logic of "do
	// we have enough empty slots?".
	CEconGameAccountClient *pGameAccountClient = GetSOCacheGameAccountClient( m_pSOCache );
	if ( !pGameAccountClient || !pGameAccountClient->Obj().trial_account() )
		return BaseClass::CanPurchaseItems( iItemCount );

	// We're a free trial account, so when we purchase these items, our inventory
	// will actually expand. We check to make sure that we have room for these
	// items against what will be our new maximum backpack size, not our current
	// backpack limit.
	int iNewItemCount			   = GetItemCount() + iItemCount,
		iAfterPurchaseMaxItemCount = DEFAULT_NUM_BACKPACK_SLOTS
								   + (pGameAccountClient ? pGameAccountClient->Obj().additional_backpack_slots() : 0);

	return iNewItemCount <= iAfterPurchaseMaxItemCount;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CPortalPlayerInventory::GetMaxItemCount( void ) const
{
	int iMaxItems = DEFAULT_NUM_BACKPACK_SLOTS;
	CEconGameAccountClient *pGameAccountClient = GetSOCacheGameAccountClient( m_pSOCache );
	if ( pGameAccountClient )
	{
		if ( pGameAccountClient->Obj().trial_account() )
		{
			iMaxItems = DEFAULT_NUM_BACKPACK_SLOTS_FREE_TRIAL_ACCOUNT;
		}
		iMaxItems += pGameAccountClient->Obj().additional_backpack_slots();
	}
	return MIN( iMaxItems, MAX_NUM_BACKPACK_SLOTS );
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Removes any item in a loadout slot. If the slot has a base item,
//			the player essentially returns to using that item.
//-----------------------------------------------------------------------------
bool CPortalPlayerInventory::ClearLoadoutSlot( int iClass, int iSlot )
{
	if ( iSlot < 0 || iSlot >= LOADOUT_POSITION_COUNT )
		return false;
	if ( iClass < 0 || iClass >= LOADOUT_COUNT )
		return false;

	if ( m_LoadoutItems[iClass][iSlot] == LOADOUT_SLOT_USE_BASE_ITEM )
		return false;

	CEconItemView *pItemInSlot = GetItemInLoadout( iClass, iSlot );
	if ( !pItemInSlot )
		return false;

	pItemInSlot->UpdateEquippedState( iClass, INVALID_EQUIPPED_SLOT );
	InventoryManager()->UpdateInventoryEquippedState( this, pItemInSlot->GetItemID(), iClass, INVALID_EQUIPPED_SLOT );

	// TODO: Prediction
	// It's been moved to the backpack, so clear out loadout entry
	//m_LoadoutItems[iClass][iSlot] = LOADOUT_SLOT_USE_BASE_ITEM;
	return true;
}
#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerInventory::ItemHasBeenUpdated( CEconItemView *pItem, bool bUpdateAckFile, bool bWriteAckFile )
{
	Assert( pItem );

	BaseClass::ItemHasBeenUpdated( pItem, bUpdateAckFile, bWriteAckFile );

	for ( equipped_class_t iClass = 0; iClass < LOADOUT_COUNT; iClass++ )
	{
		CEconItem *pEconItem = pItem->GetSOCData();
		equipped_slot_t unSlot = pEconItem ? pEconItem->GetEquippedPositionForClass( iClass ) : INVALID_EQUIPPED_SLOT;

		// unequipped items or items reporting an invalid slot
		if ( unSlot == INVALID_EQUIPPED_SLOT )
		{
			for ( int i = 0; i < LOADOUT_POSITION_COUNT; i++ )
			{
				if ( m_LoadoutItems[iClass][i] == pItem->GetItemID() )
				{
					unSlot = i;
					break;
				}
			}
		}

		if ( unSlot == INVALID_EQUIPPED_SLOT )
			continue;

		Assert( GetInventoryItemByItemID(pItem->GetItemID()) );

		itemid_t& pLoadoutItemID = m_LoadoutItems[iClass][unSlot];

		if ( !pItem->IsEquippedForClass( iClass ) )
		{
			// Was it equipped? If so, remove it.
			if ( pLoadoutItemID == pItem->GetItemID() )
			{
				pLoadoutItemID = LOADOUT_SLOT_USE_BASE_ITEM;
				m_bLoadoutChanged[iClass] = true;
			}
			continue;
		}

#ifdef CLIENT_DLL
		if ( pLoadoutItemID != LOADOUT_SLOT_USE_BASE_ITEM && pLoadoutItemID != pItem->GetItemID() )
		{
			// We've got another item that thinks it's in this loadout slot. Move it out.
			CEconItemView *pItemAlreadyInPosition = GetItemInLoadout( iClass, unSlot );
			if ( pItemAlreadyInPosition )
			{
				// Unequip it.
				pItemAlreadyInPosition->UpdateEquippedState( iClass, INVALID_EQUIPPED_SLOT );
				InventoryManager()->UpdateInventoryEquippedState( this, pItemAlreadyInPosition->GetItemID(), iClass, INVALID_EQUIPPED_SLOT );
			}
		}
#endif

		// This may be an invalid slot for the item, but CTFPlayerInventory::InventoryReceived()
		// will have detected that and sent off a request already to move it. The response
		// to that will clear this loadout slot.
		pLoadoutItemID = pItem->GetItemID();

		m_bLoadoutChanged[iClass] = true;

		// We just equipped a new item and it's possible if we're sending bad messages and/or hacking
		// state that we'll now have conflicting items equipped. Walk all of our items for this class
		// to verify our state is good.
		VerifyLoadoutItemsAreValid( iClass );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerInventory::VerifyLoadoutItemsAreValid( int iClass )
{
	// Important note: currently this function walks the loadout slots in order causing slots towards
	// the beginning of the list to take priority over slots later in the list. This means that currently
	// weapons take priority over hats, hats take priority over misc slots, etc. which is all well and good.
	// If later we want the order in which slots claim their equip regions to change, we'll want to change
	// the iteration order here and also change GenerateEquipRegionMaskUpToSlot(), which is used for
	// filling out the UI.
	equip_region_mask_t unCumulativeRegionMask = 0;
	for ( int i = 0; i < LOADOUT_POSITION_COUNT; i++ )
	{
		CEconItemView *pEquippedItemView = GetItemInLoadout( iClass, i );
		if ( pEquippedItemView )
			continue;

		// Does this item use the same regions as some item that we already have equipped?
		equip_region_mask_t unItemEquipMask = pEquippedItemView->GetItemDefinition()->GetEquipRegionMask();
		if ( unItemEquipMask & unCumulativeRegionMask )
		{
#ifdef CLIENT_DLL
			// Unequip this item. This will wind up calling into ::ItemHasBeenUpdated() once the
			// unequip makes it to the GC and back.
			pEquippedItemView->UpdateEquippedState( iClass, INVALID_EQUIPPED_SLOT );
			InventoryManager()->UpdateInventoryEquippedState( this, pEquippedItemView->GetItemID(), iClass, INVALID_EQUIPPED_SLOT );
#endif // CLIENT_DLL
		}
		else
		{
			unCumulativeRegionMask |= unItemEquipMask;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerInventory::ItemIsBeingRemoved( CEconItemView *pItem )
{
	for ( int iClass = 0; iClass < LOADOUT_COUNT; iClass++ )
	{
		if ( pItem->IsEquippedForClass( iClass ) )
		{
			for ( int iSlot = 0; iSlot < LOADOUT_POSITION_COUNT; iSlot++ )
			{
				if ( m_LoadoutItems[iClass][iSlot] == pItem->GetItemID() )
				{
					m_LoadoutItems[iClass][iSlot] = LOADOUT_SLOT_USE_BASE_ITEM;
					m_bLoadoutChanged[iClass] = true;
				}
			}
		}
	}
}


//=======================================================================================================================
// PLAYER INVENTORY
//=======================================================================================================================

#ifdef CLIENT_DLL
// WTF: Declaring this inline caused a compiler bug.
CPortalPlayerInventory	*CPortalInventoryManager::GetLocalPortalInventory( void ) 
{ 
	return &m_LocalInventory; 
}
#endif

#ifdef _DEBUG
#if defined(CLIENT_DLL)
CON_COMMAND_F( item_dumpinv_other, "Dumps the contents of a specified client inventory. Format: item_dumpinv_other <player index>", FCVAR_NONE )
{
	if ( args.ArgC() > 1 )
	{
		C_Portal_Player *pOther = ToPortalPlayer( UTIL_PlayerByIndex( atoi(args[1]) ) );
		if ( pOther )
		{
			pOther->Inventory()->DumpInventoryToConsole( true );
			return;
		}
	}
	Msg("Couldn't find specified player.\nFormat: item_dumpinv_other <player index>\n");
}
#endif
#endif // _DEBUG

#ifdef _DEBUG
#if defined(CLIENT_DLL)
CON_COMMAND_F( item_dumpinv, "Dumps the contents of a specified client inventory. Format: item_dumpinv", FCVAR_CHEAT )
#else
CON_COMMAND_F( item_dumpinv_sv, "Dumps the contents of a specified server inventory. Format: item_dumpinv_sv", FCVAR_CHEAT )
#endif
{
#if defined(CLIENT_DLL)
	CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
#else
	CSteamID steamID;
	CPortal_Player *pPlayer = ToPortalPlayer( UTIL_GetCommandClient() ); 
	pPlayer->GetSteamID( &steamID );
#endif

	CPlayerInventory *pInventory = PortalInventoryManager()->GetInventoryForPlayer( steamID );
	if ( !pInventory )
	{
		Msg("No inventory for that player.\n");
		return;
	}

	pInventory->DumpInventoryToConsole( true );
}
#endif

#ifdef _DEBUG
#if defined(CLIENT_DLL)
CON_COMMAND_F( item_deleteunknowns, "Deletes all items in your inventory that we don't have static data for. Useful for removing items that have been removed from the backend.", FCVAR_CHEAT )
{
	int iDeleted = PortalInventoryManager()->DeleteUnknowns( InventoryManager()->GetLocalInventory() );
	Msg("Deleted %d unknown items.\n", iDeleted);
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void Test_ItemPickupPanel( const CCommand &args )
{
	CItemPickupPanel *pItemPanel = EconUI()->OpenItemPickupPanel();
	pItemPanel->InvalidateLayout( false, true );

	for ( int i = 0; i < LOADOUT_POSITION_COUNT; i++ )
	{
		CEconItemView *pItem = PortalInventoryManager()->GetItemInLoadoutForClass( P2BOT_ATLAS, i );
		if ( pItem && pItem->IsValid() )
		{
			pItemPanel->AddItem( pItem );
		}
		pItem = PortalInventoryManager()->GetItemInLoadoutForClass( P2BOT_PBODY, i );
		if ( pItem && pItem->IsValid() )
		{
			pItemPanel->AddItem( pItem );
		}
	}

	pItemPanel->DebugRandomizePickupMethods();
}
ConCommand test_itempickuppanel( "test_itempickuppanel", Test_ItemPickupPanel, "Debugging tool to test the item pickup panel. Usage: test_itempickuppanel\n", FCVAR_CHEAT );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void Test_ItemDiscardPanel( const CCommand &args )
{
	CItemDiscardPanel *pItemPanel = EconUI()->OpenItemDiscardPanel();
	pItemPanel->InvalidateLayout( false, true );

	int iBot = P2BOT_ATLAS;
	for ( int i = 0; i < LOADOUT_POSITION_COUNT; i++ )
	{
		CEconItemView *pItem = PortalInventoryManager()->GetItemInLoadoutForClass( iBot, i );
		if ( pItem && pItem->IsValid() )
		{
			pItemPanel->SetItem( pItem );
			break;
		}
	}
}

ConCommand test_itemdiscardpanel( "test_itemdiscardpanel", Test_ItemDiscardPanel, "Debugging tool to test the item discard panel. Usage: test_itemdiscardpanel <weapon name>\n   <weapon id>: 0 = primary, 1 = secondary, 2 = melee.", FCVAR_CHEAT );

#endif
#endif


#if defined( TF_CLIENT_DLL )
CON_COMMAND( load_itempreset, "Equip all items for a given preset on the player." )
{
	C_TFPlayer *pPlayer = C_TFPlayer::GetLocalTFPlayer();
	if ( !pPlayer )
		return;

	if ( args.ArgC() != 2 )
	{
		Msg( "Usage: \"load_itempreset <preset index>\" - <preset index> can be 0 to 3." );
		return;
	}

	equipped_class_t unClass = pPlayer->GetPlayerClass()->GetClassIndex();
	equipped_preset_t unPreset = atoi( args[1] );
	TFInventoryManager()->LoadPreset( unClass, unPreset, true );

	// Tell the GC to tell server that we should respawn if we're in a respawn room
	extern ConVar tf_respawn_on_loadoutchanges;
	if ( tf_respawn_on_loadoutchanges.GetBool() )
	{
		GCSDK::CGCMsg< ::MsgGCEmpty_t > msg( k_EMsgGCRespawnPostLoadoutChange );
		GCClientSystem()->BSendMessage( msg );
	}
}
#endif	// TF_CLIENT_DLL
