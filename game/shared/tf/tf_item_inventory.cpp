//========= Copyright (c) 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "tf_item_inventory.h"
#include "item_creation.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"
#ifdef CLIENT_DLL
#include "c_tf_player.h"
#include "item_pickup_panel.h"
#include "keyvalues.h"
#include "filesystem.h"
#include "character_info_panel.h"
#include "ienginevgui.h"
#else
#include "tf_player.h"
#endif
#include "gcsdk/gcclientsdk.h"
#include "item_gcmessages.h"
#include "tf_gcmessages.h"
#include "persistent_item.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar item_inventory_gc;

using namespace GCSDK;

#ifdef CLIENT_DLL
inline void UpdateInventoryPosition( uint64 ulItemID, uint32 unNewInventoryPos )
{
	// Convert to the new format
	if ( unNewInventoryPos != BACKEND_POSITION_FOR_NEW_ITEM )
	{
		unNewInventoryPos |= ( 1 << 31 );
	}
	if( item_inventory_gc.GetBool() )
	{
		CGCMsg<MsgGCSetItemPosition_t> msg( k_EMsgGCSetItemPosition );
		msg.Body().m_unItemID = ulItemID;
		msg.Body().m_unNewPosition = unNewInventoryPos;
		InventoryManager()->GetGCClient().BSendMessage( msg );
	}
	else
	{
		SteamUserItems()->UpdateInventoryPos( ulItemID, unNewInventoryPos );
	}
}
#endif

//-----------------------------------------------------------------------------
CTFInventoryManager g_TFInventoryManager;
CInventoryManager *InventoryManager( void )
{
	return &g_TFInventoryManager;
}
CTFInventoryManager *TFInventoryManager( void )
{
	return &g_TFInventoryManager;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFInventoryManager::CTFInventoryManager( void )
{
#ifdef CLIENT_DLL
	for ( int i = TF_FIRST_NORMAL_CLASS; i < TF_LAST_NORMAL_CLASS; i++ )
	{
		m_LoadoutInventories[i].SetBag( GetLoadoutBagForClass(i) );
	}

#ifdef INCLUDE_ITEM_SCORING_GAME	
	m_bScoringItems = false;
	m_iNumScored = 1;
#endif
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFInventoryManager::PostInit( void )
{
	BaseClass::PostInit();
	GenerateBaseItems();
}

//-----------------------------------------------------------------------------
// Purpose: Generate & store the base item details for each class & loadout slot
//-----------------------------------------------------------------------------
void CTFInventoryManager::GenerateBaseItems( void )
{
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		for ( int slot = 0; slot < LOADOUT_POSITION_COUNT; slot++ )
		{
			baseitemcriteria_t pCriteria;
			pCriteria.iClass = iClass;
			pCriteria.iSlot = slot;
			int iItemDef = ItemSystem()->GenerateBaseItem( &pCriteria );
			if ( iItemDef != INVALID_ITEM_INDEX )
			{
				/*
 				IHasAttributes *pItemInterface = dynamic_cast<IHasAttributes *>(pItem);
				if ( pItemInterface )
				{
					CScriptCreatedItem *pScriptItem = pItemInterface->GetAttributeManager()->GetItem();
					Msg("============================================\n");
					Msg("Inventory: Generating base item for %s, slot %s...\n", g_aPlayerClassNames_NonLocalized[iClass], g_szLoadoutStrings[slot] );
					Msg("Generated: %s \"%s\"\n", g_szQualityStrings[pScriptItem->GetItemQuality()], pEnt->GetClassname() );
					char tempstr[1024];
					g_pVGuiLocalize->ConvertUnicodeToANSI( pScriptItem->GetAttributeDescription(), tempstr, sizeof(tempstr) );
					Msg("%s", tempstr );
					Msg("\n============================================\n");
				}
				*/

				m_pBaseLoadoutItems[iClass][slot].Init( iItemDef, AE_USE_SCRIPT_VALUE, AE_USE_SCRIPT_VALUE, false );
			}
			else
			{
				m_pBaseLoadoutItems[iClass][slot].Invalidate();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFPlayerInventory::SOUpdated( const CSteamID & steamIDOwner, const GCSDK::CSharedObject *pObject )
{
	BaseClass::SOUpdated( steamIDOwner, pObject );

#ifdef CLIENT_DLL
	if ( pObject->GetTypeID() != CSchItem::k_iTable )
		return;

	// Clear out any predicted backpack slots when items move into them
	CPersistentItem *pPersistentItem = (CPersistentItem *)pObject;
	int iBackpackPos = ExtractBackpackPositionFromBackend( pPersistentItem->GetInventoryToken() );
	TFInventoryManager()->PredictedBackpackPosFilled( iBackpackPos );
#endif // CLIENT_DLL
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFInventoryManager::UpdateLocalInventory( void )
{
	BaseClass::UpdateLocalInventory();

	if ( steamapicontext->SteamUser() )
	{
		CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();

		// Request our loadouts.
		for ( int i = TF_FIRST_NORMAL_CLASS; i < TF_LAST_NORMAL_CLASS; i++ )
		{
			TFInventoryManager()->SteamRequestInventory( &m_LoadoutInventories[i], steamID );
		}
	}	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFInventoryManager::EquipItemInLoadout( int iClass, int iSlot, globalindex_t iGlobalIndex )
{
	if ( !steamapicontext || !steamapicontext->SteamUser() )
		return false;

	if ( !iGlobalIndex )
	{
		CSteamID localSteamID = steamapicontext->SteamUser()->GetSteamID();
		inventory_bags_t iLoadoutBag = GetLoadoutBagForClass( iClass );
		CTFPlayerInventory *pInv = GetBagForPlayer( localSteamID, iLoadoutBag );
		if ( !pInv )
			return false;

		CTFPlayerInventoryLoadout *pLoadoutInv = assert_cast<CTFPlayerInventoryLoadout*>( pInv );
		return pLoadoutInv->ClearLoadoutSlot( iSlot );
	}

	CScriptCreatedItem *pItem = m_LocalInventory.GetInventoryItemByGlobalIndex( iGlobalIndex );
	if ( !pItem )
		return false;

	// Do we already have an item equipped in this slot?
	Assert( pItem->GetLoadoutSlot(iClass) == iSlot );

	CScriptCreatedItem *pItemAlreadyInPosition = GetItemInLoadoutForClass( iClass, iSlot );
	if ( pItemAlreadyInPosition && pItemAlreadyInPosition->GetGlobalIndex() )
	{
		// Are we trying to equip the item that's already there?
		if ( pItemAlreadyInPosition->IsValid() && pItemAlreadyInPosition->GetGlobalIndex() == pItem->GetGlobalIndex() )
			return true;

		// Unequip it.
		uint32 iOldPosition = pItemAlreadyInPosition->GetInventoryPosition();
		SetInClassLoadout( &iOldPosition, iClass, false );
		UpdateInventoryPosition( pItemAlreadyInPosition->GetGlobalIndex(), iOldPosition );
	}

	// Equip the new item
	uint32 iPosition = pItem->GetInventoryPosition();
	SetInClassLoadout( &iPosition, iClass, true );

	// Is the item allowed to be in the new position?
	if ( !TFInventoryManager()->IsItemPositionValid( pItem, iPosition ) )
		return false;

	UpdateInventoryPosition( iGlobalIndex, iPosition );

	// TODO: Prediction
	// Item has been moved, so update our loadout.
	//int iSlot = ExtractBagSlotFromBackendPosition( iPosition );
	//m_LoadoutItems[iSlot] = iGlobalIndex;
	return true;

	
}

//-----------------------------------------------------------------------------
// Purpose: Fills out pList with all inventory items that could fit into the specified loadout slot for a given class
//-----------------------------------------------------------------------------
int	CTFInventoryManager::GetAllUsableItemsForSlot( int iClass, int iSlot, CUtlVector<CScriptCreatedItem*> *pList )
{
	Assert( iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_CLASS_COUNT );
	Assert( iSlot >= -1 && iSlot < LOADOUT_POSITION_COUNT );

	int iCount = m_LocalInventory.GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CScriptCreatedItem *pItem = m_LocalInventory.GetItem(i);
		CPersistentItemDefinition *pItemData = pItem->GetStaticData();

		if ( !pItemData->CanBeUsedByClass(iClass) )
			continue;

		// Passing in iSlot of -1 finds all items usable by the class
		if ( iSlot >= 0 && pItem->GetLoadoutSlot(iClass) != iSlot )
			continue;

		pList->AddToTail( m_LocalInventory.GetItem(i) );
	}

	return pList->Count();
}

//-----------------------------------------------------------------------------
// Purpose: Tries to move the specified item into the player's backpack.
//			FAILS if the backpack is full. Returns false in that case.
//-----------------------------------------------------------------------------
bool CTFInventoryManager::SetItemBackpackPosition( CScriptCreatedItem *pItem, uint32 iPosition, bool bForceUnequip, bool bAllowOverflow )
{
	if ( !iPosition )
	{
		// Build a list of empty slots. We track extra slots beyond the backpack for overflow.
		bool bFilledSlots[ MAX_BACKPACK_SLOTS * 2 ];
		memset( bFilledSlots, 0, sizeof(bFilledSlots) );
		for ( int i = 0; i < m_LocalInventory.GetItemCount(); i++ )
		{
			CScriptCreatedItem *pTmpItem = m_LocalInventory.GetItem(i);
			// Ignore the item we're moving.
			if ( pTmpItem == pItem )
				continue;

			int iBackpackPos = ExtractBackpackPositionFromBackend( pTmpItem->GetInventoryPosition() );
			if ( iBackpackPos >= 0 && iBackpackPos < ARRAYSIZE(bFilledSlots) )
			{
				bFilledSlots[iBackpackPos] = true;
			}
		}

		// Add predicted filled slots
		for ( int i = 0; i < m_PredictedFilledSlots.Count(); i++ )
		{
			int iBackpackPos = m_PredictedFilledSlots[i];
			if ( iBackpackPos >= 0 && iBackpackPos < ARRAYSIZE(bFilledSlots) )
			{
				bFilledSlots[iBackpackPos] = true;
			}
		}

		// Now find an empty slot
		for ( int i = 1; i < ARRAYSIZE(bFilledSlots); i++ )
		{
			if ( !bFilledSlots[i] )
			{
				iPosition = i;
				break;
			}
		}

		if ( !iPosition )
			return false;
	}

	if ( !bAllowOverflow && iPosition > MAX_BACKPACK_SLOTS )
		return false;

	//Warning("Moved item %I64d to backpack slot: %d\n", pItem->GetGlobalIndex(), iPosition );

	uint32 iBackendPosition = bForceUnequip ? 0 : pItem->GetInventoryPosition();
	SetBackpackPosition( &iBackendPosition, iPosition );
	UpdateInventoryPosition( pItem->GetGlobalIndex(), iBackendPosition );

	m_PredictedFilledSlots.AddToTail( iPosition );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFInventoryManager::MoveItemToBackpackPosition( CScriptCreatedItem *pItem, int iBackpackPosition )
{
	CScriptCreatedItem *pOldItem = GetItemByBackpackPosition( iBackpackPosition );
	if ( pOldItem )
	{
		// Move the item in the new spot to our current spot
		SetItemBackpackPosition( pOldItem, ExtractBackpackPositionFromBackend(pItem->GetInventoryPosition()) );

		//Warning("Moved OLD item %I64d to backpack slot: %d\n", pOldItem->GetGlobalIndex(), ExtractBackpackPositionFromBackend(iBackendPosition) );
	}

	// Move the item to the new spot
	SetItemBackpackPosition( pItem, iBackpackPosition );

	//Warning("Moved item %I64d to backpack slot: %d\n", pItem->GetGlobalIndex(), iBackpackPosition );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFInventoryManager::OnNewItemFound( ItemGranted_t *pResponse )
{
	BaseClass::OnNewItemFound( pResponse );

#ifdef INCLUDE_ITEM_SCORING_GAME	
	if ( m_bScoringItems )
	{
		ShowItemsPickedUp();
	}
#endif
}

struct backpack_item_sort_t
{
	CScriptCreatedItem *pItem;
	int					iScore;
};

typedef bool (*alphabetsortfunc)( const backpack_item_sort_t &src1, const backpack_item_sort_t &src2, void *pCtx );

// This is awesome
bool SortAlphabeticallyInstead( const backpack_item_sort_t &src1, const backpack_item_sort_t &src2, void *pCtx )
{
	const char *pszType1 = src1.pItem->GetStaticData()->GetItemTypeName();
	const char *pszType2 = src2.pItem->GetStaticData()->GetItemTypeName();
	int nComp = Q_stricmp( pszType1, pszType2 );
	if ( nComp == 0 )
	{
		// If the type matches, then sort by the item name
		pszType1 = src1.pItem->GetStaticData()->GetItemBaseName();
		pszType2 = src2.pItem->GetStaticData()->GetItemBaseName();
		nComp = Q_stricmp( pszType1, pszType2 );
	}
	return ( nComp < 0 );
}

// Sort order for rarities
int g_nRarityScores[AE_MAX_TYPES] =
{
	10, // 	AE_NORMAL = 0,
	9, // 	AE_RARITY1 = 1,
	8, // 	AE_RARITY2 = 2,
	1, // 	AE_UNIQUE = 3,
	7, // 	AE_RARITY3,
	6, // 	AE_RARITY4,
	5, // 	AE_RARITY5,
};

class CBackpackSortByScore
{
public:
	bool Less( const backpack_item_sort_t &src1, const backpack_item_sort_t &src2, void *pCtx )
	{
		// If the context is non-null, it's a pointer to SortAlphabeticallyInstead, and we want to use that instead.
		if ( pCtx )
		{
			alphabetsortfunc pFunc = (alphabetsortfunc)pCtx;
			return (*pFunc)( src1, src2, pCtx );
		}

		if ( src1.iScore > src2.iScore )
			return false;

		if ( src1.iScore == src2.iScore )
		{
			// If the score matches, then sort by the item name
			const char *pszType1 = src1.pItem->GetStaticData()->GetItemBaseName();
			const char *pszType2 = src2.pItem->GetStaticData()->GetItemBaseName();
			return ( Q_stricmp( pszType1, pszType2 ) < 0 );
		};

		return true;
	}
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFInventoryManager::SortBackpackBy( backpack_sortby_types_t iSortType )
{
	CUtlSortVector<backpack_item_sort_t, CBackpackSortByScore> vecTmpSorted;

	if ( iSortType == BACKPACK_SORTBY_TYPE )
	{
		vecTmpSorted.SetLessContext( (void *)&SortAlphabeticallyInstead );
	}
	else
	{
		vecTmpSorted.SetLessContext( NULL );
	}

	int iCount = m_LocalInventory.GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CScriptCreatedItem *pItem = m_LocalInventory.GetItem(i);

		// Waiting to be acknowledged? If so, ignore it.
		if ( pItem->GetInventoryPosition() == BACKEND_POSITION_FOR_NEW_ITEM )
			continue;

		backpack_item_sort_t newItem;
		newItem.pItem = pItem;

		switch (iSortType)
		{
		case BACKPACK_SORTBY_RARITY:
			newItem.iScore = g_nRarityScores[ newItem.pItem->GetItemQuality() ];	// Flip rarity order
			break;
		case BACKPACK_SORTBY_TYPE:
			// We alphabetically sort the names of the base type here, so we can't use the score.
			newItem.iScore = 0;
			break;
		case BACKPACK_SORTBY_CLASS:
			{
				newItem.iScore = 99;

				// Find the first class that can use this item
				CPersistentItemDefinition *pItemData = newItem.pItem->GetStaticData();
				for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass <= TF_LAST_NORMAL_CLASS; iClass++ )
				{
					if ( pItemData->CanBeUsedByClass(iClass) )
					{
						newItem.iScore = iClass;
						break;
					}
				}
			}
			break;
		case BACKPACK_SORTBY_SLOT:
			{
				newItem.iScore = 99;

				// Find the first class that can use this item, and set the slot to that
				CPersistentItemDefinition *pItemData = newItem.pItem->GetStaticData();
				for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass <= TF_LAST_NORMAL_CLASS; iClass++ )
				{
					if ( pItemData->CanBeUsedByClass(iClass) )
					{
						newItem.iScore = newItem.pItem->GetLoadoutSlot(iClass);
						break;
					}
				}
			}
			break;

		default:
		case BACKPACK_SORTBY_HEADER:
			break;
		}

		vecTmpSorted.InsertNoSort( newItem );
	}

	vecTmpSorted.RedoSort( true );

	// Now push them back into the inventory in the sorted order
	iCount = vecTmpSorted.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		TFInventoryManager()->SetItemBackpackPosition( vecTmpSorted[i].pItem, i+1, false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CScriptCreatedItem *CTFInventoryManager::GetItemByBackpackPosition( int iBackpackPosition )
{
	// Backpack positions start from 1
	Assert( iBackpackPosition > 0 && iBackpackPosition <= MAX_BACKPACK_SLOTS );
	for ( int i = 0; i < m_LocalInventory.GetItemCount(); i++ )
	{
		CScriptCreatedItem *pItem = m_LocalInventory.GetItem(i);
		if ( ExtractBackpackPositionFromBackend( pItem->GetInventoryPosition() ) == iBackpackPosition )
			return pItem;
	}

	return NULL;
}
#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CScriptCreatedItem *CTFInventoryManager::GetItemInLoadoutForClass( int iClass, int iSlot, CSteamID *pID )
{
#ifdef CLIENT_DLL
	if ( !steamapicontext || !steamapicontext->SteamUser() )
		return NULL;

	CSteamID localSteamID = steamapicontext->SteamUser()->GetSteamID();
	pID = &localSteamID;
#endif

	inventory_bags_t iLoadoutBag = GetLoadoutBagForClass( iClass );
	CTFPlayerInventory *pInv = GetBagForPlayer( *pID, iLoadoutBag );
	if ( !pInv )
		return NULL;

	CTFPlayerInventoryLoadout *pLoadoutInv = assert_cast<CTFPlayerInventoryLoadout*>( pInv );
	return pLoadoutInv->GetItemInLoadout( iSlot );
}

//-----------------------------------------------------------------------------
// Purpose: Returns true if the specified item is allowed to be stored at the specified position
//			DOES NOT check to make sure the position is clear. It's just a class / slot validity check.
//-----------------------------------------------------------------------------
bool CTFInventoryManager::IsItemPositionValid( CScriptCreatedItem *pItem, int iPosition )
{
	// Loop through each class and make sure the item is only equipped on classes that can use it.
	for ( int i = TF_FIRST_NORMAL_CLASS; i <= TF_LAST_NORMAL_CLASS; i++ )
	{
		if ( IsInClassLoadout( iPosition, i ) )
		{
			if ( !pItem->GetStaticData()->CanBeUsedByClass(i) )
				return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFPlayerInventory *CTFInventoryManager::GetBagForPlayer( CSteamID &playerID, inventory_bags_t iBag )
{
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		if ( m_pInventories[i].pInventory->GetOwner() != playerID )
			continue;

		CTFPlayerInventory *pTFInv = assert_cast<CTFPlayerInventory*>( m_pInventories[i].pInventory );
		if ( pTFInv->GetBag() == iBag )
			return pTFInv;
	}

	return NULL;
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: See if the player has a cheater detection item. Bring up the dialog if he does.
//-----------------------------------------------------------------------------
bool CTFInventoryManager::CheckForCheaterFlag( vgui::Panel *pParent )
{
	bool bFoundMajor = false;
	const char *pszWarning = NULL;

	CUtlVector<CScriptCreatedItem*> aItemsFound;
	int iCount = m_LocalInventory.GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CScriptCreatedItem *pTmp = m_LocalInventory.GetItem(i);
		if ( !pTmp )
			continue;

		const char *pszDefName = pTmp->GetStaticData()->GetDefinitionName();
		if ( pszDefName && pszDefName[0] && !Q_strnicmp(pszDefName, "CheatDetected",13 ) )
		{
			if ( !Q_strnicmp(pszDefName+13, "Major", 5 ) )
			{
				bFoundMajor = true;
				pszWarning = pTmp->GetStaticData()->GetItemBaseName();
			}
			else if ( !bFoundMajor )
			{
				pszWarning = pTmp->GetStaticData()->GetItemBaseName();
			}

			aItemsFound.AddToTail( pTmp );
		}
	}

	if ( !aItemsFound.Count() )
		return false;

	// Bring up the dialog
	OpenCheatDetectionDialog( pParent, pszWarning );

	// Remove the cheat items
	for ( int i = 0; i < aItemsFound.Count(); i++ )
	{
		DropItem( aItemsFound[i]->GetGlobalIndex() );
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CTFInventoryManager::GetNumItemPickedUpItems( void )
{
	int iResult = 0;
	int iCount = m_LocalInventory.GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		if ( m_LocalInventory.GetItem(i)->GetInventoryPosition() == BACKEND_POSITION_FOR_NEW_ITEM )
		{
			++iResult;
		}
	}
	return iResult;
}

//-----------------------------------------------------------------------------
// Purpose: Allows for simulation of item pickup for testing with replay title
// input panel.
//-----------------------------------------------------------------------------
ConVar test_itempickupsuppression( "test_itempickupsuppression", "0", FCVAR_NONE, "Tests suppression of item pickup screen vs. replay title input dialog." );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFInventoryManager::ShowItemsPickedUp( void )
{
	// Don't bring it up if we're already browsing something in the gameUI
	vgui::VPANEL gameuiPanel = enginevgui->GetPanel( PANEL_GAMEUIDLL );
	if ( vgui::ipanel()->IsVisible( gameuiPanel ) )
		return false;

	CUtlVector<CScriptCreatedItem*> aItemsFound;

	if ( !test_itempickupsuppression.GetBool() )
	{
		// Go through the root inventory and find any items that are in the "found" position
		int iCount = m_LocalInventory.GetItemCount();
		for ( int i = 0; i < iCount; i++ )
		{
			CScriptCreatedItem *pTmp = m_LocalInventory.GetItem(i);
			if ( !pTmp )
				continue;

			if ( pTmp->IsHidden() )
				continue;

			uint32 iPosition = pTmp->GetInventoryPosition();
			if ( iPosition == BACKEND_POSITION_FOR_NEW_ITEM || ExtractBackpackPositionFromBackend(iPosition) == 0 )
			{
				aItemsFound.AddToTail( pTmp );

				SetItemBackpackPosition( pTmp, 0, false, true );
			}
		}
	}
	else
	{
		// Get some items already in the loadout for the player's current class to display
		C_TFPlayer *pLocalPlayer = C_TFPlayer::GetLocalTFPlayer();
		if ( !pLocalPlayer )
			return false;

		int iClass = pLocalPlayer->GetPlayerClass()->GetClassIndex();
		for ( int i = 0; i < LOADOUT_POSITION_COUNT; i++ )
		{
			CScriptCreatedItem *pItem = TFInventoryManager()->GetItemInLoadoutForClass( iClass, i );
			if ( pItem && pItem->IsValid() )
			{
				aItemsFound.AddToTail( pItem );
			}
		}
	}

	if ( !aItemsFound.Count() )
		return CheckForRoomAndForceDiscard();

	// We're not forcing the player to make room yet. Just show the pickup panel.
	CItemPickupPanel *pItemPanel = OpenItemPickupPanel();
	for ( int i = 0; i < aItemsFound.Count(); i++ )
	{
		pItemPanel->AddItem( aItemsFound[i] );
	}
	
	aItemsFound.Purge();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFInventoryManager::ShowItemsCrafted( CUtlVector<globalindex_t> *vecCraftedIndices )
{
	CUtlVector<CScriptCreatedItem*> aItemsFound;
	FOR_EACH_VEC( *vecCraftedIndices, i )
	{
		CScriptCreatedItem *pItem = m_LocalInventory.GetInventoryItemByGlobalIndex( vecCraftedIndices->Element(i) );
		if ( pItem )
		{
			aItemsFound.AddToTail( pItem );
			SetItemBackpackPosition( pItem, 0, false, true );
		}
	}

	if ( !aItemsFound.Count() )
		return;

	CItemPickupPanel *pItemPanel = OpenItemPickupPanel();
	for ( int i = 0; i < aItemsFound.Count(); i++ )
	{
		pItemPanel->AddItem( aItemsFound[i] );
	}
	pItemPanel->SetCrafting( true );
	pItemPanel->MoveToFront();

	aItemsFound.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFInventoryManager::CheckForRoomAndForceDiscard( void )
{
	// Go through the inventory and attempt to move any items outside the backpack into valid positions.
	// Remember the first item that we failed to move, so we can force a discard later.
	CScriptCreatedItem *pItem = NULL;
	int iCount = m_LocalInventory.GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CScriptCreatedItem *pTmp = m_LocalInventory.GetItem(i);
		if ( !pTmp )
			continue;

		if ( pTmp->IsHidden() )
			continue;

		uint32 iPosition = pTmp->GetInventoryPosition();
		if ( iPosition == BACKEND_POSITION_FOR_NEW_ITEM || ExtractBackpackPositionFromBackend(iPosition) > MAX_BACKPACK_SLOTS )
		{
			if ( !SetItemBackpackPosition( pTmp, 0, false, false ) )
			{
				pItem = pTmp;
				break;
			}
		}
	}

	// If we're not over the limit, we're done.
	if ( ( iCount - m_iPredictedDiscards ) <= MAX_BACKPACK_SLOTS )
		return false;

	if ( !pItem )
		return false;

	// We're forcing the player to make room for items he's found. Bring up that panel with the first item over the limit.
	CItemDiscardPanel *pDiscardPanel = OpenItemDiscardPanel();
	pDiscardPanel->SetItem( pItem );
	return true;
}
#endif

//-----------------------------------------------------------------------------
// Purpose: Returns the item data for the base item in the loadout slot for a given class
//-----------------------------------------------------------------------------
CScriptCreatedItem *CTFInventoryManager::GetBaseItemForClass( int iClass, int iSlot )
{
	Assert( iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_CLASS_COUNT );
	Assert( iSlot >= 0 && iSlot < LOADOUT_POSITION_COUNT );
	return &m_pBaseLoadoutItems[iClass][iSlot];
}


//=======================================================================================================================
// TF PLAYER INVENTORY
//=======================================================================================================================
// Inventory Less function.
// Used to sort the inventory items into their positions.
class CTFInventoryListLess
{
public:
	bool Less( const CScriptCreatedItem &src1, const CScriptCreatedItem &src2, void *pCtx )
	{
		if ( src1.GetInventoryPosition() > src2.GetInventoryPosition() )
			return true;

		return false;
	}
};


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFPlayerInventory::CTFPlayerInventory()
{
	m_iBag = BAG_ALL_ITEMS;
	m_aInventoryItems.SetLessContext( this );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFPlayerInventory::ValidateInventoryPositions( void )
{
	BaseClass::ValidateInventoryPositions();

#ifdef CLIENT_DLL
	if ( m_iBag == BAG_ALL_ITEMS )
	{
		// The base bag checks for duplicate positions
		int iCount = m_aInventoryItems.Count();
		for ( int i = iCount-1; i >= 0; i-- )
		{
			uint32 iPosition = m_aInventoryItems[i].GetInventoryPosition();

			// Waiting to be acknowledged?
			if ( iPosition == BACKEND_POSITION_FOR_NEW_ITEM )
				continue;

			bool bInvalidSlot = false;
			if ( !IsNewPositionFormat( iPosition ) )
			{
				ConvertOldFormatInventoryToNew();
				break;
			}

			// Inside the backpack?
			if ( i < (iCount-1) )
			{
				// We're not in an invalid slot yet. But if we're in the same position as another item, we should be moved too.
				int iPos1 = ExtractBackpackPositionFromBackend(iPosition);
				int iPos2 = ExtractBackpackPositionFromBackend(m_aInventoryItems[i+1].GetInventoryPosition());
				if ( iPos1 == iPos2 )
				{
					Warning("WARNING: Found item in a duplicate backpack position. Moving to the backpack end.\n" );
					bInvalidSlot = true;
				}
			}

			if ( !bInvalidSlot )
			{
				bInvalidSlot = (ExtractBackpackPositionFromBackend(iPosition) > MAX_BACKPACK_SLOTS);
			}

			if ( bInvalidSlot  )
			{
				// The item is in an invalid slot. Move it back to the backpack.
				if ( !TFInventoryManager()->SetItemBackpackPosition( &m_aInventoryItems[i], 0, true ) )
				{
					// We failed to move it to the backpack, because the player has no room.
					// Force them to "refind" the item, which will make them throw something out.
					UpdateInventoryPosition( m_aInventoryItems[i].GetGlobalIndex(), BACKEND_POSITION_FOR_NEW_ITEM );
				}
			}
		}
	}
#endif
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFPlayerInventory::ConvertOldFormatInventoryToNew( void )
{
	uint32 iBackpackPos = 1;

	// Loop through all items in the inventory. Move them all to the backpack, and in order.
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		uint32 iPosition = m_aInventoryItems[i].GetInventoryPosition();

		// Waiting to be acknowledged?
		if ( iPosition == BACKEND_POSITION_FOR_NEW_ITEM )
			continue;

		TFInventoryManager()->SetItemBackpackPosition( &m_aInventoryItems[i], iBackpackPos, true );
		iBackpackPos++;
	}
}
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFPlayerInventory::DumpInventoryToConsole( bool bRoot )
{
	if ( bRoot )
	{
		Msg("========================================\n");
#ifdef CLIENT_DLL
		Msg("(CLIENT) Inventory:\n");
#else
		Msg("(SERVER) Inventory for account (%d):\n", m_OwnerID.GetAccountID() );
#endif
	}

	Msg("Bag ID : %d\n", m_iBag );

	int iCount = m_aInventoryItems.Count();
	Msg("   Num items: %d\n", iCount );
	for ( int i = 0; i < iCount; i++ )
	{
		char tempstr[1024];
		g_pVGuiLocalize->ConvertUnicodeToANSI( m_aInventoryItems[i].GetItemName(), tempstr, sizeof(tempstr) );
		Msg("      %s (ID %I64d) at backpack slot %d\n", tempstr, m_aInventoryItems[i].GetGlobalIndex(), ExtractBackpackPositionFromBackend( m_aInventoryItems[i].GetInventoryPosition() ) );
	}
}

//=======================================================================================================================
// TF PLAYER INVENTORY
//=======================================================================================================================
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFPlayerInventoryLoadout::CTFPlayerInventoryLoadout( void )
{
	memset( m_LoadoutItems, LOADOUT_SLOT_USE_BASE_ITEM, LOADOUT_POSITION_COUNT * sizeof(int) );
}

//-----------------------------------------------------------------------------
// Purpose: Used to reject items on the backend for inclusion into this inventory.
//			Mostly used for division of bags into different in-game inventories.
//-----------------------------------------------------------------------------
bool CTFPlayerInventoryLoadout::ItemShouldBeIncluded( int iItemPosition )
{
	if ( IsNewPositionFormat(iItemPosition) )
		return ( IsInClassLoadout( iItemPosition, GetLoadoutClass() ) );
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Returns the item in the specified loadout slot for a given class
//-----------------------------------------------------------------------------
CScriptCreatedItem *CTFPlayerInventoryLoadout::GetItemInLoadout( int iSlot )
{
	if ( iSlot < 0 || iSlot >= LOADOUT_POSITION_COUNT )
		return NULL;

	// If we don't have an item in the loadout at that slot, we return the base item
	if ( m_LoadoutItems[iSlot] != LOADOUT_SLOT_USE_BASE_ITEM )
	{
		CScriptCreatedItem *pItem = GetInventoryItemByGlobalIndex( m_LoadoutItems[iSlot] );

#ifdef GAME_DLL
		// To protect against users lying to the backend about the position of their items,
		// we need to validate their position on the server when we retrieve them.
		if ( pItem && pItem->GetLoadoutSlot( GetLoadoutClass() ) == iSlot )
#endif
			return pItem;
	}

	return TFInventoryManager()->GetBaseItemForClass( GetLoadoutClass(), iSlot );
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Removes any item in a loadout slot. If the slot has a base item,
//			the player essentially returns to using that item.
//-----------------------------------------------------------------------------
bool CTFPlayerInventoryLoadout::ClearLoadoutSlot( int iLoadoutSlot )
{
	if ( m_LoadoutItems[iLoadoutSlot] == LOADOUT_SLOT_USE_BASE_ITEM )
		return false;

	CScriptCreatedItem *pItemInSlot = GetItemInLoadout( iLoadoutSlot );
	if ( !pItemInSlot )
		return false;

	uint32 iPosition = pItemInSlot->GetInventoryPosition();
	SetInClassLoadout( &iPosition, GetLoadoutClass(), false );
	UpdateInventoryPosition( pItemInSlot->GetGlobalIndex(), iPosition );

	/*
	// TODO: Prediction
	// It's been moved to the backpack, so clear out loadout entry
	int iSlot = ExtractBagSlotFromBackendPosition( iPosition );
	if ( iSlot >= 0 && iSlot < LOADOUT_POSITION_COUNT )
	{
		m_LoadoutItems[iSlot] = LOADOUT_SLOT_USE_BASE_ITEM;
	}
	*/
	return true;
}
#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFPlayerInventoryLoadout::ValidateInventoryPositions( void )
{
	BaseClass::ValidateInventoryPositions();

#ifdef CLIENT_DLL
	// Now that we have all our items, validate our loadout positions.
	int iCount = m_aInventoryItems.Count();
	for ( int i = iCount-1; i >= 0; i-- )
	{
		uint32 iPosition = m_aInventoryItems[i].GetInventoryPosition();

		// Waiting to be acknowledged?
		if ( iPosition == BACKEND_POSITION_FOR_NEW_ITEM )
			continue;

		// If we hit an item that's not in the new inventory form, we abort.
		// The base CTFPlayerInventory::InventoryReceived() will handle it.
		if ( !IsNewPositionFormat( iPosition ) )
			break;

		bool bInvalidSlot = false;

		// Ensure it's in valid loadout positions
		bInvalidSlot = !TFInventoryManager()->IsItemPositionValid( &m_aInventoryItems[i], m_aInventoryItems[i].GetInventoryPosition() );

		if ( bInvalidSlot )
		{
			Warning("WARNING: Found item in an invalid loadout position. Moving to the backpack.\n" );

			// The item is in an invalid slot. Move it back to the backpack.
			if ( !TFInventoryManager()->SetItemBackpackPosition( &m_aInventoryItems[i], 0, true ) )
			{
				// We failed to move it to the backpack, because the player has no room.
				// Force them to "refind" the item, which will make them throw something out.
				UpdateInventoryPosition( m_aInventoryItems[i].GetGlobalIndex(), BACKEND_POSITION_FOR_NEW_ITEM );
			}
		}
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFPlayerInventoryLoadout::ItemHasBeenUpdated( CScriptCreatedItem *pItem )
{
	Assert( ItemShouldBeIncluded(pItem->GetInventoryPosition()) );

	int iSlot = pItem->GetLoadoutSlot( GetLoadoutClass() );
	if ( iSlot >= 0 && iSlot < LOADOUT_POSITION_COUNT )
	{
		Assert( GetInventoryItemByGlobalIndex(pItem->GetGlobalIndex()) );

#ifdef CLIENT_DLL
		if ( m_LoadoutItems[iSlot] != LOADOUT_SLOT_USE_BASE_ITEM && m_LoadoutItems[iSlot] != pItem->GetGlobalIndex() )
		{
			// We've got another item that thinks it's in this loadout slot. Move it out.
			CScriptCreatedItem *pItemAlreadyInPosition = GetItemInLoadout( iSlot );
			if ( pItemAlreadyInPosition )
			{
				// Unequip it.
				uint32 iOldPosition = pItemAlreadyInPosition->GetInventoryPosition();
				SetInClassLoadout( &iOldPosition, GetClassFromLoadoutBag(m_iBag), false );
				UpdateInventoryPosition( pItemAlreadyInPosition->GetGlobalIndex(), iOldPosition );
			}
		}
#endif

		// Ignore requests to put items in invalid slots
		//if ( !pItem->GetStaticData()->m_vbClassUsability.IsBitSet( i ) )
			//return false;

		// This may be an invalid slot for the item, but CTFPlayerInventory::InventoryReceived()
		// will have detected that and sent off a request already to move it. The response
		// to that will clear this loadout slot.
		m_LoadoutItems[iSlot] = pItem->GetGlobalIndex();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFPlayerInventoryLoadout::ItemIsBeingRemoved( CScriptCreatedItem *pItem )
{
	int iSlot = pItem->GetLoadoutSlot( GetLoadoutClass() );
	if ( iSlot >= 0 && iSlot < LOADOUT_POSITION_COUNT )
	{
		Assert( ( m_LoadoutItems[iSlot] == pItem->GetGlobalIndex() ) );
		if ( m_LoadoutItems[iSlot] == pItem->GetGlobalIndex() )
		{
			m_LoadoutItems[iSlot] = LOADOUT_SLOT_USE_BASE_ITEM;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFPlayerInventoryLoadout::DumpInventoryToConsole( bool bRoot )
{
	if ( bRoot )
	{
		Msg("========================================\n");
#ifdef CLIENT_DLL
		Msg("(CLIENT) Inventory:\n");
#else
		Msg("(SERVER) Inventory for account (%d):\n", m_OwnerID.GetAccountID() );
#endif
	}

	Msg("Loadout for Class: %s (%d)\n", g_aPlayerClassNames_NonLocalized[GetLoadoutClass()], GetLoadoutClass() );

	BaseClass::DumpInventoryToConsole( false );

	if ( GetItemCount() > 0 )
	{
		Msg("   LOADOUT:\n");
		for ( int i = 0; i < LOADOUT_POSITION_COUNT; i++ )
		{
			Msg("      Slot %d: ", i );

			if ( m_LoadoutItems[i] != LOADOUT_SLOT_USE_BASE_ITEM )
			{
				CScriptCreatedItem *pItem = GetInventoryItemByGlobalIndex( m_LoadoutItems[i] );
				char tempstr[1024];
				g_pVGuiLocalize->ConvertUnicodeToANSI( pItem->GetItemName(), tempstr, sizeof(tempstr) );
				Msg("%s (ID %I64d)\n", tempstr, pItem->GetGlobalIndex() );
			}
			else
			{
				Msg("\n");
			}
		}
	}
}

#ifdef CLIENT_DLL
// WTF: Declaring this inline caused a compiler bug.
CTFPlayerInventory	*CTFInventoryManager::GetLocalTFInventory( void ) 
{ 
	return &m_LocalInventory; 
}
#endif

#ifdef _DEBUG
#if defined(CLIENT_DLL)
CON_COMMAND_F( item_dumpinv, "Dumps the contents of a specified client inventory. Format: item_dumpinv <bag index>", FCVAR_CHEAT )
#else
CON_COMMAND_F( item_dumpinv_sv, "Dumps the contents of a specified server inventory. Format: item_dumpinv_sv <bag index>", FCVAR_CHEAT )
#endif
{
	int iBag = ( args.ArgC() > 1 ) ? atoi(args[1]) : BAG_ALL_ITEMS;
#if defined(CLIENT_DLL)
	CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
#else
	CSteamID steamID;
	CTFPlayer *pPlayer = ToTFPlayer( UTIL_GetCommandClient() ); 
	pPlayer->GetSteamID( &steamID );
#endif
	CPlayerInventory *pInventory = TFInventoryManager()->GetBagForPlayer( steamID, (inventory_bags_t)iBag );
	if ( !pInventory )
	{
		Msg("No inventory for bag %d\n", iBag);
		return;
	}

	pInventory->DumpInventoryToConsole( true );
}
#endif

#ifdef _DEBUG
#if defined(CLIENT_DLL)
CON_COMMAND_F( item_deleteunknowns, "Deletes all items in your inventory that we don't have static data for. Useful for removing items that have been removed from the backend.", FCVAR_CHEAT )
{
	CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
	int iDeleted = TFInventoryManager()->DeleteUnknowns();
	Msg("Deleted %d unknown items.\n", iDeleted);
}
#endif
#endif

#ifdef INCLUDE_ITEM_SCORING_GAME
#ifdef CLIENT_DLL
CON_COMMAND_F( item_startscoring, "Start playing the item scoring game.", FCVAR_CHEAT )
{
	TFInventoryManager()->ScoreItem( true );
}
CON_COMMAND_F( item_endscoring, "WARNING: Removes all of the items in your inventory.", FCVAR_CHEAT )
{
	CPlayerInventory *pInventory = InventoryManager()->GetLocalInventory();
	if ( !pInventory )
		return;

	int iCount = pInventory->GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CScriptCreatedItem *pItem = pInventory->GetItem(i);
		if ( pItem )
		{
			InventoryManager()->DropItem( pItem->GetGlobalIndex() );
		}
	}

	InventoryManager()->UpdateLocalInventory();

	TFInventoryManager()->ScoreItem( false );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
#define ITEM_SCORE_FILE			"scripts/items/unencrypted/item_scores.txt"
void CTFInventoryManager::ScoreItem( bool bStart )
{
	m_bScoringItems = bStart;

	if ( bStart )
	{
		engine->ClientCmd_Unrestricted("developer 1");
		engine->ClientCmd_Unrestricted("item_randomitem\n");

		m_pkvItemScoreFile = new KeyValues( ITEM_SCORE_FILE );
		m_pkvItemScoreFile->LoadFromFile( g_pFullFileSystem, ITEM_SCORE_FILE, "MOD" );
	}
}
void CTFInventoryManager::FinishScoringItem( CScriptCreatedItem *pItem, int iScore )
{
	if ( iScore != 0 )
	{
		KeyValues *pNewItem = new KeyValues( VarArgs("item %d", m_iNumScored) );
		pNewItem->SetInt( "score", iScore );
		pItem->DumpToKeyValues( pNewItem );
		m_pkvItemScoreFile->AddSubKey( pNewItem );
		m_pkvItemScoreFile->SaveToFile( g_pFullFileSystem, ITEM_SCORE_FILE, "MOD");
	}

	// Do another one
	m_iNumScored++;
}
void CTFInventoryManager::NextItem( void )
{
	engine->ClientCmd_Unrestricted("item_randomitem\n");
}
int	CTFInventoryManager::GetNumScoredItems( void )
{
	return m_iNumScored;
}
bool CTFInventoryManager::IsScoringItems( void ) 
{ 
	return m_bScoringItems; 
}
#endif
#endif // INCLUDE_ITEM_SCORING_GAME