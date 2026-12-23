//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "item_inventory.h"
#include "item_creation.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"
#include "iachievementmgr.h"
#ifdef TF_CLIENT_DLL
#include "item_pickup_panel.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CInventoryManager g_InventoryManager;
CInventoryManager *InventoryManager( void )
{
	return &g_InventoryManager;
}

// PREITEMHACK: For now, store which item the player's wielding in convars
#ifdef CLIENT_DLL
ConVar item_medic_weapon_primary( "item_medic_weapon_primary", "0", FCVAR_ARCHIVE, "", true, 0, false, 0 );
ConVar item_medic_weapon_secondary( "item_medic_weapon_secondary", "0", FCVAR_ARCHIVE, "", true, 0, false, 0 );
ConVar item_medic_weapon_melee( "item_medic_weapon_melee", "0", FCVAR_ARCHIVE, "", true, 0, false, 0 );
ConVar item_pyro_weapon_primary( "item_pyro_weapon_primary", "0", FCVAR_ARCHIVE, "", true, 0, false, 0 );
ConVar item_pyro_weapon_secondary( "item_pyro_weapon_secondary", "0", FCVAR_ARCHIVE, "", true, 0, false, 0 );
ConVar item_pyro_weapon_melee( "item_pyro_weapon_melee", "0", FCVAR_ARCHIVE, "", true, 0, false, 0 );
ConVar item_heavy_weapon_primary( "item_heavy_weapon_primary", "0", FCVAR_ARCHIVE, "", true, 0, false, 0 );
ConVar item_heavy_weapon_secondary( "item_heavy_weapon_secondary", "0", FCVAR_ARCHIVE, "", true, 0, false, 0 );
ConVar item_heavy_weapon_melee( "item_heavy_weapon_melee", "0", FCVAR_ARCHIVE, "", true, 0, false, 0 );
#endif

//-----------------------------------------------------------------------------
// Constructor, destructor
//-----------------------------------------------------------------------------
CInventoryManager::CInventoryManager( void )
{
	m_bGotItemsFromSteam = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::Init( void )
{
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::PostInit( void )
{
#ifdef CLIENT_DLL
	for ( int i = 0; i < INVENTORY_MAX_ITEMS; i++ )
	{
		m_aInventoryItems[i].SetGlobalIndex( (globalindex_t)INVALID_ITEM_INDEX );
	}
#endif

	memset( m_pLoadoutItems, 0, NUM_PLAYER_LOADOUTS * TF_CLASS_COUNT * LOADOUT_POSITION_COUNT * sizeof(CScriptCreatedItem*) );

	ItemSystem()->Init();

	GenerateBaseItems();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::LevelInitPreEntity( void )
{
	// Precache all item models we've got
	int iNumItems = ItemSystem()->GetNumItemDefinitions();
	for ( int i = 0; i < iNumItems; i++ )
	{
		item_scriptfile_data *pData = ItemSystem()->GetStaticDataForItem(i);

#ifdef GAME_DLL
		if ( pData->m_pszPlayerDisplayModel && pData->m_pszPlayerDisplayModel[0] )
		{
			CBaseEntity::PrecacheModel( pData->m_pszPlayerDisplayModel );
		}
#endif

		// Precache all the attached models
		for ( int team = 0; team < TEAM_VISUAL_SECTIONS; team++ )
		{
			if ( !pData->m_PerTeamVisuals[team] )
				continue;

			for ( int model = 0; model < pData->m_PerTeamVisuals[team]->m_AttachedModels.Count(); model++ )
			{
				int iIdx = CBaseEntity::PrecacheModel( pData->m_PerTeamVisuals[team]->m_AttachedModels[model].pszModelName );
				pData->m_PerTeamVisuals[team]->m_AttachedModels[model].m_Model = modelinfo->GetModel( iIdx );
#ifdef CLIENT_DLL
				//pData->m_PerTeamVisuals[team]->m_AttachedModels[model].m_ModelInstance = modelrender->CreateInstance( this );
#endif
			}
		}

		// We don't need to cache the inventory model, because it's never loaded by the game
	}

	// We reset the cached attribute class strings, since it's invalidated by level changes
	for ( int i = 0; i < ItemSystem()->GetNumAttributeDefinitions(); i++ )
	{
		attribute_scriptfile_data *pData = ItemSystem()->GetStaticDataForAttribute(i);
		pData->m_iszAttributeClass = NULL_STRING;
	}

#ifdef ALLOW_ITEMS_WITHOUT_STEAM
	UpdateLoadoutsFromSteam( false );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::LevelShutdownPostEntity( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::Shutdown( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::UpdateLoadoutsFromSteam( bool bShowPickups )
{
	m_bGotItemsFromSteam = true;

#ifdef CLIENT_DLL
	bool bDirty = false;

	// PREITEMHACK: Read the player's achievements, and set their item availability state
	IAchievementMgr *pAchievementMgr = engine->GetAchievementMgr();
	if ( pAchievementMgr )
	{
		for ( int i = 0; i < NUM_UNLOCKABLE_WEAPONS; i++ )
		{
			CScriptCreatedItem *pItem = GetInventoryItemByGlobalIndex( (i+1) );
#ifdef ALLOW_ITEMS_WITHOUT_STEAM
			if ( 1 ) 
#else
			if ( pAchievementMgr->HasAchieved( g_pszAchievementsForUnlockables[i], GET_ACTIVE_SPLITSCREEN_SLOT() ) )
#endif
			{
				// Only add them if they're not there already
				if ( !pItem )
				{
					CScriptCreatedItem *pItem = CreateUnlockableItem( (unlockablewpns_t)i );
					if ( pItem )
					{
						AddToInventory( pItem );
						bDirty = true;

						if ( bShowPickups )
						{
							m_ItemsPickedUp.AddToTail( pItem );
						}
					}
				}
			}
			else if ( pItem )
			{
				RemoveFromInventory( pItem );
				bDirty = true;
			}
		}
	}
#if ( defined(TF_DLL) || defined(TF_CLIENT_DLL) )
	// PREITEMHACK: Wield the right weapon
	if ( bDirty )
	{
		int iWpn = item_medic_weapon_primary.GetInt();
		EquipItemInLoadout( TF_CLASS_MEDIC, LOADOUT_POSITION_PRIMARY, iWpn );
		iWpn = item_medic_weapon_secondary.GetInt();
		EquipItemInLoadout( TF_CLASS_MEDIC, LOADOUT_POSITION_SECONDARY, iWpn );
		iWpn = item_medic_weapon_melee.GetInt();
		EquipItemInLoadout( TF_CLASS_MEDIC, LOADOUT_POSITION_MELEE, iWpn );

		iWpn = item_pyro_weapon_primary.GetInt();
		EquipItemInLoadout( TF_CLASS_PYRO, LOADOUT_POSITION_PRIMARY, iWpn );
		iWpn = item_pyro_weapon_secondary.GetInt();
		EquipItemInLoadout( TF_CLASS_PYRO, LOADOUT_POSITION_SECONDARY, iWpn );
		iWpn = item_pyro_weapon_melee.GetInt();
		EquipItemInLoadout( TF_CLASS_PYRO, LOADOUT_POSITION_MELEE, iWpn );

		iWpn = item_heavy_weapon_primary.GetInt();
		EquipItemInLoadout( TF_CLASS_HEAVYWEAPONS, LOADOUT_POSITION_PRIMARY, iWpn );
		iWpn = item_heavy_weapon_secondary.GetInt();
		EquipItemInLoadout( TF_CLASS_HEAVYWEAPONS, LOADOUT_POSITION_SECONDARY, iWpn );
		iWpn = item_heavy_weapon_melee.GetInt();
		EquipItemInLoadout( TF_CLASS_HEAVYWEAPONS, LOADOUT_POSITION_MELEE, iWpn );

		UpdateServerLoadout();
	}
#endif //TF_DLL || TF_CLIENT_DLL

#endif

	/*
	Msg("LOADOUTS:\n");
	for ( int i = TF_FIRST_NORMAL_CLASS; i < TF_CLASS_COUNT; i++ )
	{
		Msg("   %s\n", g_aPlayerClassNames_NonLocalized[i] );
		for ( int slot = 0; slot < LOADOUT_POSITION_COUNT; slot++ )
		{
			CScriptCreatedItem *pItem = m_pLoadoutItems[0][i][slot];
			if ( pItem )
			{
				char tempstr[1024];
				g_pVGuiLocalize->ConvertUnicodeToANSI( pItem->GetItemName(), tempstr, sizeof(tempstr) );
				Msg("      %s: %s\n", g_szLoadoutStrings[slot], tempstr );
			}
		}
	}
	*/
}

//-----------------------------------------------------------------------------
// Purpose: Generate & store the base item details for each class & loadout slot
//-----------------------------------------------------------------------------
void CInventoryManager::GenerateBaseItems( void )
{
	// ITEMTODO: generalize
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_CLASS_COUNT; iClass++ )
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
				m_pBaseLoadoutItems[iClass][slot].SetItemIndex( (uint32)INVALID_ITEM_INDEX );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Returns the item data for the base item in the loadout slot for a given class
//-----------------------------------------------------------------------------
CScriptCreatedItem	*CInventoryManager::GetBaseItemForClass( int iClass, int iSlot )
{
	// ITEMTODO: generalize
	Assert( iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_CLASS_COUNT );
	Assert( iSlot >= 0 && iSlot < LOADOUT_POSITION_COUNT );
	return &m_pBaseLoadoutItems[iClass][iSlot];
}

//-----------------------------------------------------------------------------
// Purpose: Returns the item in the specified loadout slot for a given class
//-----------------------------------------------------------------------------
CScriptCreatedItem *CInventoryManager::GetItemInLoadoutForClass( int iClass, int iSlot, CBasePlayer *pPlayer )
{
	// ITEMTODO: generalize
	Assert( iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_CLASS_COUNT );
	Assert( iSlot >= 0 && iSlot < LOADOUT_POSITION_COUNT );

	int iPlayer = pPlayer ? (pPlayer->entindex()-1) : 0;

	// If we don't have an item in the loadout at that slot, we return the base item
	if ( m_pLoadoutItems[iPlayer][iClass][iSlot] )
		return m_pLoadoutItems[iPlayer][iClass][iSlot];

	return GetBaseItemForClass( iClass, iSlot );
}

//-----------------------------------------------------------------------------
// Purpose: Sets the item being used in a slot in the player's loadout for the specified class
//-----------------------------------------------------------------------------
void CInventoryManager::EquipItemInLoadout( int iClass, int iSlot, globalindex_t iGlobalIndex, CBasePlayer *pPlayer, bool bDoUpdate )
{
	int iPlayer = pPlayer ? (pPlayer->entindex()-1) : 0;

	if ( iGlobalIndex > 0 )
	{
		CScriptCreatedItem *pItem = NULL;

#ifdef CLIENT_DLL
		// Verify it's in the client's inventory
		pItem = GetInventoryItemByGlobalIndex( iGlobalIndex );
#else
		// PREITEMHACK: Verify that the player has the achievement
		Assert( pPlayer );
		int iUnlockedableIndex = clamp(iGlobalIndex - 1, 0, NUM_UNLOCKABLE_WEAPONS);
		if ( !pPlayer->HasUnlockedWpn(iUnlockedableIndex) )
		{
			m_pLoadoutItems[iPlayer][iClass][iSlot] = NULL;
			return;
		}

		pItem = CreateUnlockableItem( (unlockablewpns_t)(iUnlockedableIndex) );

		// Stop people trying to put items in the wrong slots
		if ( pItem->GetLoadoutSlot() != iSlot )
		{
			delete pItem;
			return;
		}

		if ( m_pLoadoutItems[iPlayer][iClass][iSlot] )
		{
			// Is it already equipped?
			if ( m_pLoadoutItems[iPlayer][iClass][iSlot]->GetGlobalIndex() == iGlobalIndex )
			{
				delete pItem;
				return;
			}

			// Server just deletes & creates them for now
			delete m_pLoadoutItems[iPlayer][iClass][iSlot];
			m_pLoadoutItems[iPlayer][iClass][iSlot] = NULL;
		}

#endif
		if ( !pItem )
			return;

		// Verify it's valid for this class & slot
		if ( !pItem->GetStaticData()->m_vbClassUsability.IsBitSet(iClass) || 
			pItem->GetStaticData()->m_iLoadoutSlot != iSlot )
		{
#ifndef CLIENT_DLL
			delete pItem;
#endif
			return;
		}

		m_pLoadoutItems[iPlayer][iClass][iSlot] = pItem;
	}
	else
	{
		// Base items have no global index
		m_pLoadoutItems[iPlayer][iClass][iSlot] = NULL;
	}
#if ( defined(TF_DLL) || defined(TF_CLIENT_DLL) )
#ifdef CLIENT_DLL
	// PREITEMHACK: Until Steam has the loadout backend up, just tell the server what we're using
	if ( iClass == TF_CLASS_MEDIC )
	{
		if ( iSlot == LOADOUT_POSITION_PRIMARY )
		{
			item_medic_weapon_primary.SetValue( (int) iGlobalIndex );
		}
		else if ( iSlot == LOADOUT_POSITION_SECONDARY )
		{
			item_medic_weapon_secondary.SetValue( (int) iGlobalIndex );
		}
		else if ( iSlot == LOADOUT_POSITION_MELEE )
		{
			item_medic_weapon_melee.SetValue( (int) iGlobalIndex );
		}
	}
	else if ( iClass == TF_CLASS_PYRO )
	{
		if ( iSlot == LOADOUT_POSITION_PRIMARY )
		{
			item_pyro_weapon_primary.SetValue( (int) iGlobalIndex );
		}
		else if ( iSlot == LOADOUT_POSITION_SECONDARY )
		{
			item_pyro_weapon_secondary.SetValue( (int) iGlobalIndex );
		}
		else if ( iSlot == LOADOUT_POSITION_MELEE )
		{
			item_pyro_weapon_melee.SetValue( (int) iGlobalIndex );
		}
	}
	else if ( iClass == TF_CLASS_HEAVYWEAPONS )
	{
		if ( iSlot == LOADOUT_POSITION_PRIMARY )
		{
			item_heavy_weapon_primary.SetValue( (int) iGlobalIndex );
		}
		else if ( iSlot == LOADOUT_POSITION_SECONDARY )
		{
			item_heavy_weapon_secondary.SetValue( (int) iGlobalIndex );
		}
		else if ( iSlot == LOADOUT_POSITION_MELEE )
		{
			item_heavy_weapon_melee.SetValue( (int) iGlobalIndex );
		}
	}

	if ( bDoUpdate && ClassHasUnlockableWeapons(iClass) )
	{
		UpdateServerLoadout();
	}
#endif
#endif //TF_DLL || TF_CLIENT_DLL
}

//-----------------------------------------------------------------------------
// Purpose: PREITEMHACK: Create the item specified in the unlockable list
//-----------------------------------------------------------------------------
CScriptCreatedItem *CInventoryManager::CreateUnlockableItem( unlockablewpns_t iWpn )
{
	randomitemcriteria_t pCriteria;
	pCriteria.iItemQuality = AE_USE_SCRIPT_VALUE;
	pCriteria.pszItemName = g_pszUnlockableWeaponItemNames[iWpn];
	entityquality_t iQuality;
	int iItemDef = ItemSystem()->GenerateRandomItem( &pCriteria, &iQuality );
	if ( iItemDef != INVALID_ITEM_INDEX )
	{
		CScriptCreatedItem *pItem = new CScriptCreatedItem();
		pItem->Init( iItemDef, iQuality, AE_USE_SCRIPT_VALUE, true );
		pItem->SetGlobalIndex( iWpn+1 );
		return pItem;
	}

	return NULL;
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Finds the item in our inventory that matches the specified global index
//-----------------------------------------------------------------------------
CScriptCreatedItem *CInventoryManager::GetInventoryItemByGlobalIndex( globalindex_t iIndex )
{
	for ( int i = 0; i < INVENTORY_MAX_ITEMS; i++ )
	{
		if ( m_aInventoryItems[i].GetGlobalIndex() == iIndex )
			return &m_aInventoryItems[i];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Adds the item to the player's client inventory
//-----------------------------------------------------------------------------
void CInventoryManager::AddItemToInventory( CBaseAttributableItem *pItem )
{
	CScriptCreatedItem *pScriptItem = pItem->GetAttributeContainer()->GetItem();

	// Ignore requests to place base items in the inventory
	if ( pScriptItem->GetItemQuality() == AE_NORMAL )
		return;

	AddToInventory(pScriptItem);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CInventoryManager::AddToInventory( CScriptCreatedItem *pItem )
{
	for ( int i = 0; i < INVENTORY_MAX_ITEMS; i++ )
	{
		if ( m_aInventoryItems[i].GetGlobalIndex() == INVALID_ITEM_INDEX )
		{
			m_aInventoryItems[i] = *pItem;
			return i;
		}
	}

	// What to do here?
	Assert(0);
	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::RemoveFromInventory( CScriptCreatedItem *pItem )
{
	for ( int i = 0; i < INVENTORY_MAX_ITEMS; i++ )
	{
		if ( m_aInventoryItems[i].GetGlobalIndex() == INVALID_ITEM_INDEX )
		{
			m_aInventoryItems[i].SetGlobalIndex( (globalindex_t)INVALID_ITEM_INDEX );
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Fills out pList with all inventory items that could fit into the specified loadout slot for a given class
//-----------------------------------------------------------------------------
int	CInventoryManager::GetAllUsableItemsForSlot( int iClass, int iSlot, CUtlVector<CScriptCreatedItem*> *pList )
{
	// ITEMTODO: generalize
	Assert( iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_CLASS_COUNT );
	Assert( iSlot >= -1 && iSlot < LOADOUT_POSITION_COUNT );

	for ( int i = 0; i < INVENTORY_MAX_ITEMS; i++ )
	{
		// Skip over empty inventory slots
		if ( m_aInventoryItems[i].GetGlobalIndex() == INVALID_ITEM_INDEX )
			continue;

		item_scriptfile_data *pItemData = m_aInventoryItems[i].GetStaticData();
		if ( !pItemData->m_vbClassUsability.IsBitSet(iClass) )
			continue;

		// Passing in iSlot of -1 finds all items usable by the class
		if ( iSlot >= 0 && pItemData->m_iLoadoutSlot != iSlot )
			continue;

		pList->AddToTail( &m_aInventoryItems[i] );
	}

	return pList->Count();
}

//-----------------------------------------------------------------------------
// Purpose: PREITEMHACK: Until Steam has the loadout backend up, just tell the server what we're using
//-----------------------------------------------------------------------------
void CInventoryManager::UpdateServerLoadout( void )
{
	HACK_GETLOCALPLAYER_GUARD( "CInventoryManager::UpdateServerLoadout" );

#if ( defined(TF_DLL) || defined(TF_CLIENT_DLL) )
	for ( int i = LOADOUT_POSITION_PRIMARY; i <= LOADOUT_POSITION_MELEE; i++ )
	{
		CScriptCreatedItem *pItem = GetItemInLoadoutForClass(TF_CLASS_MEDIC,i);
		engine->ServerCmd( VarArgs("equip %d %d %d", TF_CLASS_MEDIC, i, pItem->GetGlobalIndex() ) );	

		pItem = GetItemInLoadoutForClass(TF_CLASS_PYRO,i);
		engine->ServerCmd( VarArgs("equip %d %d %d", TF_CLASS_PYRO, i, pItem->GetGlobalIndex() ) );	

		pItem = GetItemInLoadoutForClass(TF_CLASS_HEAVYWEAPONS,i);
		engine->ServerCmd( VarArgs("equip %d %d %d", TF_CLASS_HEAVYWEAPONS, i, pItem->GetGlobalIndex() ) );	
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::ShowItemsPickedUp( void )
{
#ifdef CLIENT_DLL
	if ( !m_ItemsPickedUp.Count() )
		return;

#ifdef TF_CLIENT_DLL
	CItemPickupPanel *pItemPanel = OpenItemPickupPanel();
	for ( int i = 0; i < m_ItemsPickedUp.Count(); i++ )
	{
		pItemPanel->AddItem( m_ItemsPickedUp[i] );
	}
#endif

	m_ItemsPickedUp.Purge();
#endif
}

#endif // CLIENT_DLL
