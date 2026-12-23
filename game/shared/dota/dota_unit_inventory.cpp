//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"

#ifdef CLIENT_DLL
	#include "dota\c_dota_npc_base.h"
	#include "dota\c_dota_base_ability.h"
	#include "dota\c_dota_item.h"
#else
	#include "dota_npc_base.h"
	#include "dota_base_ability.h"
	#include "dota_item.h"
	#include "recipientfilter.h"
#endif

#include "dota_gamerules.h"
#include "dota_unit_inventory.h"
#include "usermessages.h"

#ifdef CLIENT_DLL
	BEGIN_NETWORK_TABLE_NOBASE( CDOTA_UnitInventory, DT_DOTA_UnitInventory )
		RecvPropArray3( RECVINFO_ARRAY(m_hItems), RecvPropEHandle( RECVINFO( m_hItems[0] ) ) ),
	END_NETWORK_TABLE()
#else
	BEGIN_NETWORK_TABLE_NOBASE( CDOTA_UnitInventory, DT_DOTA_UnitInventory )
		SendPropArray3( SENDINFO_ARRAY3( m_hItems ), SendPropEHandle( SENDINFO_ARRAY( m_hItems ) ) ),	
	END_NETWORK_TABLE()
#endif


#ifdef CLIENT_DLL
void MsgFunc_SharedCooldown(bf_read &msg) 
{
	char pAbilityName[128];
	
	int iEnt = msg.ReadShort();
	msg.ReadString( pAbilityName, 128 );
	float cooldown = msg.ReadFloat();

	CDOTA_BaseNPC *pNPC = (CDOTA_BaseNPC *)ClientEntityList().GetEnt( iEnt );
	CDOTA_UnitInventory *pInv = pNPC->GetInventory();

	pInv->FindOrAddSharedCooldown( pAbilityName, cooldown );
}
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_UnitInventory::CDOTA_UnitInventory()
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_UnitInventory::SetParent( CBaseEntity *pParent )
{
	m_hParent = pParent;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_Item *CDOTA_UnitInventory::GetItemInSlot( int i )
{
	return dynamic_cast< CDOTA_Item* >( m_hItems[i].Get() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_Item *CDOTA_UnitInventory::FindItemInInventory( const char *pItemName, bool bAllowMain, bool bAllowOverflow, bool bAllowStash )
{
	for ( int i = 0; i < DOTA_ITEM_MAX; i++ )
	{
		if ( !bAllowMain && ( i < DOTA_ITEM_INVENTORY_SIZE ) )
			continue;

		if ( !bAllowOverflow && ( i >= DOTA_ITEM_OVERFLOW_MIN ) && ( i < DOTA_ITEM_OVERFLOW_MAX ) )
			continue;

		if ( !bAllowStash && ( i >= DOTA_ITEM_STASH_MIN ) && ( i < DOTA_ITEM_STASH_MAX ) )
			continue;

		CDOTA_Item *pItem = GetItemInSlot( i );
		if ( pItem == NULL )
			continue;

		if ( FStrEq( pItem->GetAbilityName(), pItemName ) )
			return pItem;
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_UnitInventory::FindEmptySpaceInInventory( bool bAllowMain, bool bAllowOverflow, bool bAllowStash )
{
	for ( int i = 0; i < DOTA_ITEM_MAX; i++ )
	{
		if ( !bAllowMain && ( i < DOTA_ITEM_INVENTORY_SIZE ) )
			continue;

		if ( !bAllowOverflow && ( i >= DOTA_ITEM_OVERFLOW_MIN ) && ( i < DOTA_ITEM_OVERFLOW_MAX ) )
			continue;

		if ( !bAllowStash && ( i >= DOTA_ITEM_STASH_MIN ) && ( i < DOTA_ITEM_STASH_MAX ) )
			continue;

		// Never want to find the transient slots, we only use those explicitly
		if ( ( i == DOTA_ITEM_TRANSIENT_ITEM ) || ( i == DOTA_ITEM_TRANSIENT_RECIPE ) )
			continue;

		if ( m_hItems[i] == NULL )
			return i;
	}

	return -1;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_BaseNPC *CDOTA_UnitInventory::GetParent( void )
{
	return dynamic_cast<CDOTA_BaseNPC*>( m_hParent.Get() );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_UnitInventory::FindItemSlotInInventory( CDOTA_Item *pItem, bool bAllowMain, bool bAllowOverflow, bool bAllowStash )
{
	for ( int i = 0; i < DOTA_ITEM_MAX; i++ )
	{
		if ( !bAllowMain && ( i < DOTA_ITEM_INVENTORY_SIZE ) )
			continue;

		if ( !bAllowOverflow && ( i >= DOTA_ITEM_OVERFLOW_MIN ) && ( i < DOTA_ITEM_OVERFLOW_MAX ) )
			continue;

		if ( !bAllowStash && ( i >= DOTA_ITEM_STASH_MIN ) && ( i < DOTA_ITEM_STASH_MAX ) )
			continue;

		if ( m_hItems[i] == pItem )
			return i;
	}

	return -1;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_UnitInventory::FindOrAddSharedCooldown( const char *pSharedCooldownName, float fCooldownLength )
{
	for ( int i = 0; i < m_SharedCooldownList.Count(); i++ )
	{
		if ( FStrEq( m_SharedCooldownList[i].cooldownName, pSharedCooldownName ) )
		{
			float fNewTime = gpGlobals->curtime + fCooldownLength;

			if ( fNewTime > m_SharedCooldownList[i].cooldownTime )
			{
				m_SharedCooldownList[i].cooldownTime = fNewTime;
				m_SharedCooldownList[i].cooldownLength = (int)( fCooldownLength + 0.5f );
			}

			return i;
		}
	}

	sSharedCooldownInfo newInfo;
	newInfo.cooldownName = pSharedCooldownName;
	newInfo.cooldownTime = gpGlobals->curtime + fCooldownLength;
	newInfo.cooldownLength = (int)( fCooldownLength + 0.5f );

	return m_SharedCooldownList.AddToTail( newInfo );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_UnitInventory::GetSharedCooldownTime( const char *pSharedCooldownName )
{
	for ( int i = 0; i < m_SharedCooldownList.Count(); i++ )
	{
		if ( FStrEq( m_SharedCooldownList[i].cooldownName, pSharedCooldownName ) )
		{
			return m_SharedCooldownList[i].cooldownTime;
		}
	}

	return -1.0f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_UnitInventory::GetSharedCooldownLength( const char *pSharedCooldownName )
{
	for ( int i = 0; i < m_SharedCooldownList.Count(); i++ )
	{
		if ( FStrEq( m_SharedCooldownList[i].cooldownName, pSharedCooldownName ) )
		{
			return m_SharedCooldownList[i].cooldownLength;
		}
	}

	return -1;
}


#ifdef GAME_DLL

CDOTA_Item *AddItemToUnit( CDOTA_BaseNPC *pUnit, const char *pszItemName );

class CDOTA_AutoBluePrint
{
public:

	CDOTA_AutoBluePrint()
	{
		Q_memset( m_szItemName, 0, sizeof( m_szItemName ) );
		Q_memset( m_szBluePrint, 0, sizeof( m_szBluePrint ) );
	}

	char m_szItemName[MAX_PATH];
	char m_szBluePrint[MAX_PATH];
};

class CDOTA_AutoCombinableItems : public CAutoGameSystem
{
public:
	CDOTA_AutoCombinableItems()
	{
		m_AutoBluePrints.RemoveAll();
	}

	virtual void LevelInitPostEntity( void );

	const char *GetAutoBluePrintForUnit( CDOTA_UnitInventory *pInventory, bool bAllowStash );
	
private:

	CUtlVector< CDOTA_AutoBluePrint > m_AutoBluePrints;
};

CDOTA_AutoCombinableItems g_DOTAAutoCombinableItems;

//-----------------------------------------------------------------------------
// Purpose: Goes through every item script files and stores the ones that should be auto combined
//-----------------------------------------------------------------------------
void CDOTA_AutoCombinableItems::LevelInitPostEntity( void )
{
	m_AutoBluePrints.RemoveAll();

	KeyValues *pKV = DOTAGameRules()->GetAbilitiesKeyValues();
	if ( !pKV )
		return;

	for ( KeyValues *pAbility = pKV->GetFirstSubKey(); pAbility; pAbility = pAbility->GetNextKey() )
	{
		if ( pAbility->GetInt( "ItemCost" ) == 0 && pAbility->GetInt( "ItemRecipe" ) == 1 )
		{
			KeyValues *pKVComponents = pAbility->FindKey( "ItemRequirements" );
			if ( !pKVComponents )
				continue;

			for ( KeyValues *pComponentList = pKVComponents->GetFirstSubKey(); pComponentList; pComponentList = pComponentList->GetNextKey() )
			{
				CDOTA_AutoBluePrint blueprint;
				Q_strncpy( blueprint.m_szItemName, pAbility->GetString( "AbilityName" ), sizeof( blueprint.m_szItemName ) );
				Q_strncpy( blueprint.m_szBluePrint,  pComponentList->GetString(), sizeof ( blueprint.m_szBluePrint ) );

				m_AutoBluePrints.AddToTail( blueprint );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Finds any auto combinable blue prints and see if the unit owns all the components
//-----------------------------------------------------------------------------
const char *CDOTA_AutoCombinableItems::GetAutoBluePrintForUnit( CDOTA_UnitInventory *pInventory, bool bAllowStash )
{
	CUtlVector< CBaseEntity *> components;

	for ( int i = 0; i < m_AutoBluePrints.Count(); i++ )
	{
		if ( pInventory->IsBluePrintComplete( m_AutoBluePrints[i].m_szBluePrint, &components, bAllowStash ) )
		{
			return m_AutoBluePrints[i].m_szItemName;
		}

	}

	return NULL;
}

//-----------------------------------------------------------------------------

CDOTA_Item *CDOTA_UnitInventory::AttemptToPurchaseItem( const char *pItemName, int iShopIndex )
{
	CDOTA_Item *pItem = DOTA_CreateItem( pItemName, GetParent() );
	CDOTA_BaseNPC_Hero *pHero = ToDOTABaseNPCHero( GetParent() );
	CDOTAPlayer *pPlayer = ToDOTAPlayer( pHero->GetOwnerEntity() );

	if ( pItem == NULL )
		return NULL;

	// Make sure we have the money to buy it first
	if ( pItem->GetCost() > pPlayer->GetGoldInPurse() )
	{
		UTIL_RemoveImmediate( pItem );
		return NULL;
	}

	pItem->OnPurchase();
	int iCost = pItem->GetCost();

	bool bAdded = AddItem( pItem, iShopIndex == 4 ? DOTA_SHOP_SECRET : DOTA_SHOP_HOME );

	if ( bAdded )
	{
		// Pay the cost 
		pPlayer->ModifyGoldInPurse( -iCost );
	}
	else
	{
		Warning("Attempt to purchse '%s' failed somehow?\n", pItemName );
		UTIL_RemoveImmediate( pItem );
		return NULL;
	}

	return pItem;
}

//-----------------------------------------------------------------------------

bool CDOTA_UnitInventory::AddItem( CDOTA_Item *pItem, DOTA_SHOP_TYPE iShopFrom )  // maybe include where it's purchased from, or coming from?
{
	// General purchasing rules:
	// - You can always purchase any item from the home shop.  If you're not at the home shop it will go directly to your stash.
	// - You can only purchase items from the side and secret shops when you're actually at them.
	// - You can pick up any item from the ground if you have room in your inventory.
	// - Your stash is only accessible from the home shop.
	// - Combines only happen in your local inventory, not the stash

	CDOTA_BaseNPC_Hero *pHero = ToDOTABaseNPCHero( GetParent() );

	// If we're not at the home shop but are buying something from there, put it directly in our stash
	if ( ( iShopFrom == DOTA_SHOP_HOME ) && !pHero->IsInRangeOfShop( DOTA_SHOP_HOME ) )
	{
		// Special-case stacking
		if ( pItem->IsStackable() )
		{
			CDOTA_Item *pExistingItem = FindItemInInventory( pItem->GetAbilityName(), false, false, true );
			if ( pExistingItem )
			{
				pExistingItem->AddCharges( pItem->GetCurrentCharges() );
				UTIL_RemoveImmediate( pItem );
				return true;
			}
		}

		// Find a slot in the stash
		int iSlot = FindEmptySpaceInInventory( false, false, true );
		if ( iSlot != -1 )
		{
			SetItemInSlot( iSlot, pItem );
			return true;
		}

		return false;
	}

	// If we're buying something from the side shop or secret shop, make sure we're at those shops
	// and purchase without giving access to the stash.
	if ( ( iShopFrom == DOTA_SHOP_SIDE ) || ( iShopFrom == DOTA_SHOP_SECRET ) )
	{
		if ( !pHero->IsInRangeOfShop( iShopFrom ) )
			return false;

		// Special-case stacking
		if ( pItem->IsStackable() )
		{
			CDOTA_Item *pExistingItem = FindItemInInventory( pItem->GetAbilityName(), true, true, false );
			if ( pExistingItem )
			{
				pExistingItem->AddCharges( pItem->GetCurrentCharges() );
				UTIL_RemoveImmediate( pItem );
				return true;
			}
		}

		// Put the new item in the transient slot
		SetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM, pItem );

		// Do any combines
		while ( CheckPendingCombines( false ) ) {}

		// If the item is gone, it was a successful add+combine
		if ( GetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM ) == NULL )
			return true;

		// Otherwise find a slot in our main inventory
		int iSlot = FindEmptySpaceInInventory( true, true, false );
		if ( iSlot != -1 )
		{
			SetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM, NULL );
			SetItemInSlot( iSlot, pItem );
			return true;
		}

		SetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM, NULL );
		return false;
	}

	// If we're buying from the home shop (or picking something up from the ground) and we're at the home shop, we have full access to the stash.  
	if ( ( ( iShopFrom == DOTA_SHOP_HOME ) || ( iShopFrom == DOTA_SHOP_GROUND ) ) && pHero->IsInRangeOfShop( DOTA_SHOP_HOME ) )
	{
		// Special-case stacking
		if ( pItem->IsStackable() )
		{
			CDOTA_Item *pExistingItem = FindItemInInventory( pItem->GetAbilityName(), true, true, true );
			if ( pExistingItem )
			{
				pExistingItem->AddCharges( pItem->GetCurrentCharges() );
				UTIL_RemoveImmediate( pItem );
				return true;
			}
		}

		// Put the new item in the transient slot
		SetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM, pItem );

		// Do any combines
		while ( CheckPendingCombines( true ) ) {}

		// If the item is gone, it was a successful add+combine
		if ( GetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM ) == NULL )
			return true;

		// Find a spot in either the main inventory or the stash
		int iSlot = FindEmptySpaceInInventory( true, false, true );
		if ( iSlot != -1 )
		{
			SetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM, NULL );
			SetItemInSlot( iSlot, pItem );
			return true;
		}

		SetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM, NULL );
		return false;
	}

	// If we're picking up from the ground and not at the home shop, we have no stash access
	if ( iShopFrom == DOTA_SHOP_GROUND )
	{
		// Special-case stacking
		if ( pItem->IsStackable() )
		{
			CDOTA_Item *pExistingItem = FindItemInInventory( pItem->GetAbilityName(), true, false, false );
			if ( pExistingItem )
			{
				pExistingItem->AddCharges( pItem->GetCurrentCharges() );
				UTIL_RemoveImmediate( pItem );
				return true;
			}
		}

		// Put the new item in the transient slot
		SetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM, pItem );

		// Do any combines
		while ( CheckPendingCombines( false ) ) {}

		// If the item is gone, it was a successful add+combine
		if ( GetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM ) == NULL )
			return true;

		// Find a spot in either the main inventory or the stash
		int iSlot = FindEmptySpaceInInventory( true, false, false );
		if ( iSlot != -1 )
		{
			SetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM, NULL );
			SetItemInSlot( iSlot, pItem );
			return true;
		}

		SetItemInSlot( DOTA_ITEM_TRANSIENT_ITEM, NULL );
		return false;
	}

	AssertMsg( false, "Unhandled case picking up item!" );
	return false;
}

//-----------------------------------------------------------------------------

void CDOTA_UnitInventory::RemoveItem( CDOTA_Item *pItem )
{
	int iSlot = FindItemSlotInInventory( pItem, true, true, true );
	SetItemInSlot( iSlot, NULL );
	UTIL_RemoveImmediate( pItem );
}

//-----------------------------------------------------------------------------

void CDOTA_UnitInventory::OnShopChange( DOTA_SHOP_TYPE iPrevShop, DOTA_SHOP_TYPE iNewShop )
{
	if ( iNewShop == DOTA_SHOP_HOME )
	{
		// When returning to the home shop, do any autocombines with the stash
		while ( CheckPendingCombines( true ) ) {}
	}

	// If we're leaving the side and/or secret shop, move all overflow items to our inventory or the stash
	if ( ( iPrevShop == DOTA_SHOP_SIDE ) || ( iPrevShop == DOTA_SHOP_SECRET ) )
	{
		for ( int i = DOTA_ITEM_OVERFLOW_MIN; i < DOTA_ITEM_OVERFLOW_MAX; i++ )
		{
			CDOTA_Item *pItem = GetItemInSlot( i );
			if ( pItem )
			{
				int iStashSlot = FindEmptySpaceInInventory( false, false, true );
				if ( iStashSlot != -1 )
				{
					SetItemInSlot( i, NULL );
					SetItemInSlot( iStashSlot, pItem );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

void CDOTA_UnitInventory::MoveItem( CDOTA_Item *pItem, int iNewSlot )
{
	int iSlot = FindItemSlotInInventory( pItem, true, true, true );
	CDOTA_Item *pItemInSlot = GetItemInSlot( iNewSlot );

	SetItemInSlot( iSlot, NULL );
	SetItemInSlot( iNewSlot, NULL );

	SetItemInSlot( iSlot, pItemInSlot );
	SetItemInSlot( iNewSlot, pItem );
}

//-----------------------------------------------------------------------------

void CDOTA_UnitInventory::SetItemInSlot( int iSlot, CDOTA_Item *pItem )
{
	CDOTA_Item *pItemInSlot = GetItemInSlot( iSlot );

	AssertMsg1( pItem == NULL || pItemInSlot == NULL, "Attempt to set item to slot %d which is already occupied!", iSlot );

	// If the slot is occupied and the new item is empty, and the slot is part of the main inventory, it's an unequip
	if ( ( pItemInSlot != NULL ) && ( pItem == NULL ) && ( iSlot < DOTA_ITEM_INVENTORY_SIZE ) )
	{
		pItemInSlot->SetItemState( DOTA_ITEM_NEEDS_EQUIPPED );
		pItemInSlot->OnUnequip();
	}

	// If the slot is empty and the new item is empty, and the slot is part of the main inventory, it's an equip
	if ( ( pItemInSlot == NULL ) && ( pItem != NULL ) && ( iSlot < DOTA_ITEM_INVENTORY_SIZE ) )
	{
		pItem->SetItemState( DOTA_ITEM_READY );
		pItem->OnEquip();
	}

	m_hItems.Set( iSlot, pItem );
}

//-----------------------------------------------------------------------------

void CDOTA_UnitInventory::DropItemOnLocation( CDOTA_Item *pItem, Vector vLocation )
{
	if( pItem )
	{
		CDOTA_Item_Physical *pDrop = CreateItemOnPosition( vLocation );

		if ( pDrop )
		{
			pDrop->SetContainedItem( pItem );
			SetItemInSlot( FindItemSlotInInventory( pItem, true, true, false ), NULL );
		}
	}
}

//-----------------------------------------------------------------------------

void CDOTA_UnitInventory::PickupItem( CDOTA_Item_Physical *pItemPhysical )
{
	CDOTA_Item *pItem = (CDOTA_Item*)pItemPhysical->GetContainedItem();

	if ( AddItem( pItem, DOTA_SHOP_GROUND ) )
	{
		UTIL_RemoveImmediate( pItemPhysical );
	}
}

//-----------------------------------------------------------------------------

void CDOTA_UnitInventory::SellItem( CDOTA_Item *pItem )
{
	CDOTAPlayer *pPlayer = ToDOTAPlayer( m_hParent->GetOwnerEntity() );
	if ( pPlayer == NULL )
		return;

	pPlayer->ModifyGoldInPurse( pItem->GetSellPrice() );

	RemoveItem( pItem );
}

//-----------------------------------------------------------------------------

bool CDOTA_UnitInventory::CheckPendingCombines( bool bAllowStash)
{
	bool bAnyCombinesHappened = false;

	// Check whether we have any autocombines that exist, if so add them to our autocombine slot
	const char *pszAutoCombine = g_DOTAAutoCombinableItems.GetAutoBluePrintForUnit( this, bAllowStash );
	if ( pszAutoCombine )
	{
		CDOTA_Item *pItem = DOTA_CreateItem( pszAutoCombine, GetParent() );
		SetItemInSlot( DOTA_ITEM_TRANSIENT_RECIPE, pItem );
	}

	for ( int i = 0; i < DOTA_ITEM_MAX; i++ )
	{
		if ( !bAllowStash && ( i >= DOTA_ITEM_STASH_MIN ) && ( i < DOTA_ITEM_STASH_MAX ) )
			continue;

		CDOTA_Item *pCheckItem = GetItemInSlot( i );
		if ( pCheckItem && pCheckItem->IsRecipe() )
		{
			CDOTA_Item *pResultItem = TryItemCombine( pCheckItem, bAllowStash );
			if ( pResultItem )
			{
				int iSlot = FindEmptySpaceInInventory( true, true, bAllowStash );
				AssertMsg( iSlot != -1, "No inventory slots available after a combine?!" );

				SetItemInSlot( iSlot, pResultItem );
				bAnyCombinesHappened = true;
				break;
			}
		}
	}

	// If we didn't happen to combine with our autocombine recipe (something else must have
	// combined), clean the recipe up
	if ( GetItemInSlot( DOTA_ITEM_TRANSIENT_RECIPE ) != NULL )
	{
		RemoveItem( GetItemInSlot( DOTA_ITEM_TRANSIENT_RECIPE ) );
	}

	return bAnyCombinesHappened;
}

//-----------------------------------------------------------------------------

bool CDOTA_UnitInventory::IsBluePrintComplete( const char *pItemList,  CUtlVector< CBaseEntity *> *pComponents, bool bAllowStash )
{
	CUtlVector<char *>szScripts;
	V_SplitString( pItemList, ";", szScripts);

	bool pUsedInThisBlueprint[DOTA_ITEM_MAX];

	for ( int i = 0; i < DOTA_ITEM_MAX; i++ )
		pUsedInThisBlueprint[i] = false;

	for( int i = 0 ; i < szScripts.Count() ; i++ )
	{
		bool bFoundItem = false;

		for ( int j = 0; j < DOTA_ITEM_MAX; j++ )
		{
			if ( pUsedInThisBlueprint[j] )
				continue;

			if ( !bAllowStash && ( i >= DOTA_ITEM_STASH_MIN ) && ( i < DOTA_ITEM_STASH_MAX ) )
				continue;

			CDOTA_Item *pPotentialItem = GetItemInSlot( j );

			if ( !pPotentialItem || !pPotentialItem->IsCombinable() )
				continue;

			if ( FStrEq( pPotentialItem->GetAbilityName(), szScripts[i] ) )
			{
				pComponents->AddToTail( pPotentialItem );
				pUsedInThisBlueprint[j] = true;
				bFoundItem = true;

				break;
			}
		}

		if ( !bFoundItem )
		{
			pComponents->RemoveAll();
			return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------

// Purpose: Removes all components (items) in a blue print
// WARNING: This will blindly nuke the items, it doesn't care if the blue print is actually complete
void CDOTA_UnitInventory::RemoveComponentsInBluePrint( CUtlVector< CBaseEntity *> *pComponents)
{
	for ( int i = 0; i < pComponents->Count(); i++ )
	{
		CDOTA_Item *pItem = dynamic_cast <CDOTA_Item *> ( pComponents->Element( i ) );
		if ( pItem )
		{
			RemoveItem( pItem );
		}
	}
}

//-----------------------------------------------------------------------------

CDOTA_Item *CDOTA_UnitInventory::TryItemCombine( CDOTA_Item *pRecipeItem, bool bAllowStash )
{
	Assert( pRecipeItem->IsRecipe() );

	CUtlVector< CBaseEntity *> components;
	CDOTA_Item *pCombinedItem = NULL;
	ScriptVariant_t varThinkRetVal;

	int iComponentSets = pRecipeItem->GetNumberOfComponentLists();

	Assert( iComponentSets > 0 );

	for ( int i = 0; i < iComponentSets; i++ )
	{
		// Check whether we have all the necessary items
		components.RemoveAll();
		if ( IsBluePrintComplete( pRecipeItem->GetComponentList( i ), &components, bAllowStash ) )
		{
			pRecipeItem->m_ScriptScope.ReleaseValue( varThinkRetVal );

			// We do, create the new item
			pCombinedItem = DOTA_CreateItem( pRecipeItem->GetResult(), GetParent() );

			if ( pCombinedItem == NULL )
			{
				Warning( "Failed to combine into %s!\n", pRecipeItem->GetResult() );
				break;
			}

			// Notify the item of which components are contributing to its creation.
			for ( int j = 0; j < components.Count(); j ++ )
			{
				pCombinedItem->IncomingCombineFrom( components[ j ] );
			}

			// Delete the old items
			RemoveComponentsInBluePrint( &components  );

			// Delete the recipe
			RemoveItem( pRecipeItem );

			// Play combine sound
			if ( m_hParent->GetOwnerEntity() )
			{
				CSingleUserRecipientFilter filter( ToDOTAPlayer( m_hParent->GetOwnerEntity() ) );
				m_hParent->GetOwnerEntity()->EmitSound( filter, m_hParent->GetOwnerEntity()->entindex(), "General.Combine" );
			}

			// Notify the item that its combine has completed
			pCombinedItem->OnCombine( i );

			break;
		}
	}

	return pCombinedItem;
}

//-----------------------------------------------------------------------------

void CDOTA_UnitInventory::StartCooldown( CDOTABaseAbility *pAbility, float fCooldown )
{
#ifdef GAME_DLL
	FindOrAddSharedCooldown( pAbility->GetSharedCooldownName(), fCooldown );

	// Send the info to the client so they can update their tables too
	CTeamRecipientFilter Filter( GetParent()->GetTeamNumber() );
	UserMessageBegin( Filter, "SharedCooldown" );
		WRITE_SHORT( GetParent()->entindex() );
		WRITE_STRING( pAbility->GetSharedCooldownName() );
		WRITE_FLOAT( fCooldown );
	MessageEnd();
#endif
}

#endif
