#include "cbase.h"
#include "asw_loot_table.h"
#include "asw_util_shared.h"
#include "asw_pickup_money.h"
#include "item_inventory.h"
#include "asw_gamerules.h"
#include "asw_steam_items.h"
#include "asw_inventory_manager.h"
#include "asw_alien.h"
#include "asw_item_crate.h"
#include "asw_item_crate_multi.h"
#include "persistent_item_system.h"
#include "item_creation.h"
#include "asw_weapon.h"
#include "asw_gamestats.h"
#include "asw_egg.h"
#include "asw_loot_manager.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar asw_steam_items_debug;
extern ConVar asw_item_spawn_flip_time;
extern ConVar asw_crystal_pickup_delay;

EItemQuality ItemQualityFromString( const char *szQuality )
{
	if ( !Q_stricmp( szQuality, "Invalid" ) )		return AE_ITEM_INVALID;
	else if ( !Q_stricmp( szQuality, "Any" ) )		return AE_UNDEFINED;
	else if ( !Q_stricmp( szQuality, "Normal" ) )	return AE_NORMAL;
	else if ( !Q_stricmp( szQuality, "Common" ) )	return AE_RARITY1;
	else if ( !Q_stricmp( szQuality, "Rare" ) )		return AE_RARITY2;
	else if ( !Q_stricmp( szQuality, "Unique" ) )	return AE_UNIQUE;

	return AE_ITEM_INVALID;
}

CASW_Loot_Drop_t DropTypeFromString( const char *szDropType )
{
	if ( !Q_stricmp( szDropType, "Crystal" ) )					return LD_CRYSTAL;
	else if ( !Q_stricmp( szDropType, "Persistent Item" ) )		return LD_PERSISTENT_ITEM;
	else if ( !Q_stricmp( szDropType, "Non-persistent Item" ) )		return LD_NON_PERSISTENT_ITEM;
	else if ( !Q_stricmp( szDropType, "Other Loot Table" ) )		return LD_OTHER_LOOT_TABLE;

	return LD_NONE;
}

// ======================================

CASW_Loot_Entry::CASW_Loot_Entry()
{
	m_DropType = LD_NONE;
	m_pRequiredItemTypes = NULL;
	m_pszItemClass = NULL;
	m_flPickWeight = 1.0f;					// weight for randomly picking this loot entry
	m_iMinQuantity = 0;
	m_iMaxQuantity = 0;
	m_iMinRelativeLevel = 0;
	m_iMaxRelativeLevel = 0;
	m_MinQuality = AE_UNDEFINED;
	m_MaxQuality = AE_UNDEFINED;
	m_bEnabled = true;
	m_pOtherLootTable = NULL;
}

CASW_Loot_Entry::~CASW_Loot_Entry()
{
	m_pRequiredItemTypes.PurgeAndDeleteElements();
	delete m_pszItemClass;
}

void CASW_Loot_Entry::LoadFromKeyValues( KeyValues *pKeys )
{
	m_DropType = DropTypeFromString( pKeys->GetString( "DropType" ) );
	m_pszItemClass = ASW_AllocString( pKeys->GetString( "ItemClass" ) );
	m_flPickWeight = pKeys->GetFloat( "PickWeight" );					// weight for randomly picking this loot entry
	m_iMinQuantity = pKeys->GetInt( "MinQuantity", 1 );
	m_iMaxQuantity = pKeys->GetInt( "MaxQuantity", 1 );
	m_iMinRelativeLevel = pKeys->GetInt( "MinRelativeLevel" );
	m_iMaxRelativeLevel = pKeys->GetInt( "MaxRelativeLevel" );
	m_MinQuality = ItemQualityFromString( pKeys->GetString( "MinQuality", "Any" ) );
	m_MaxQuality = ItemQualityFromString( pKeys->GetString( "MaxQuality", "Any" ) );
	m_bEnabled = pKeys->GetBool( "Enabled" );
	m_pszOtherLootTableName = ASW_AllocString( pKeys->GetString( "LootTableName" ) );

	const char	*p = pKeys->GetString( "RequiredItemTypes" );
	char szToken[128];
	p = nexttoken( szToken, p, ' ' );
	while ( p ) 
	{
		if ( szToken && Q_strlen( szToken ) > 0 )
		{
			m_pRequiredItemTypes.AddToTail( ASW_AllocString( szToken ) );
		}
		p = nexttoken( szToken, p, ' ' );
	}
}

void CASW_Loot_Entry::SpawnLoot( CBaseEntity *pSource, const CTakeDamageInfo &info )
{
	switch( m_DropType )
	{
		case LD_CRYSTAL:				SpawnCrystals( pSource, info ); break;
		case LD_PERSISTENT_ITEM:		SpawnPersistentItems( pSource, info ); break;
		case LD_NON_PERSISTENT_ITEM:	SpawnNonPersistentItems( pSource, info ); break;
		case LD_OTHER_LOOT_TABLE:
			{
				if ( m_pOtherLootTable )
				{
					m_pOtherLootTable->SpawnLoot( pSource, info );
				}
				else
				{
					Warning( "LD_OTHER_LOOT_TABLE (%s) with no loot table pointer", m_pszOtherLootTableName ? m_pszOtherLootTableName : "" );
				}
			}
			break;
	}
}

void CASW_Loot_Entry::SpawnCrystals( CBaseEntity *pSource, const CTakeDamageInfo &info )
{
	int iQuantity = RandomInt( m_iMinQuantity, m_iMaxQuantity );
	for ( int i = 0; i < iQuantity; i++ )
	{
		CASW_Pickup_Crystal* pCrystal = (CASW_Pickup_Crystal *)CreateEntityByName( m_pszItemClass );		
		UTIL_SetOrigin( pCrystal, pSource->WorldSpaceCenter() );
		pCrystal->m_hAttacker = info.GetAttacker();
		pCrystal->SetOwnerEntity( pSource );
		pCrystal->NetworkStateChanged();
		pCrystal->Spawn();
		pCrystal->SetIsSpawnFlipping( asw_crystal_pickup_delay.GetFloat() );

		Vector vel = RandomVector( -1.0f, 1.0f );
		vel.z = 0;
		vel.NormalizeInPlace();
		if ( iQuantity >= 2 )
		{
			vel *= RandomFloat( 20, 90 );
		}
		vel.z = RandomFloat( 200, 400 );
		pCrystal->SetAbsVelocity( vel );

		// TODO: Set money quantity based on the current mission difficulty?
	}
}

void CASW_Loot_Entry::SpawnPersistentItems( CBaseEntity *pSource, const CTakeDamageInfo &info )
{
	int iQuantity = RandomInt( m_iMinQuantity, m_iMaxQuantity );

	for ( int i = 0; i < iQuantity; i++ )
	{
		SpawnPersistentItem( pSource, info );
	}
}

void CASW_Loot_Entry::SpawnPersistentItem( CBaseEntity *pSource, const CTakeDamageInfo &info )
{
	ISteamGameServerItems * RESTRICT pSteamGameServerItems = SteamClient() ? SteamUserItems() : NULL;
	if ( !pSteamGameServerItems )
	{
		Msg( "Couldn't SpawnPersistentItem as couldn't get SteamUserItems\n" );
		return;
	}

	// get game server's steamID
	const CSteamID* pGSSteamID = engine->GetGameServerSteamID();
	if ( !pGSSteamID )
	{
		Msg("Couldn't get game server steam id\n");
		return;
	}
	CSteamID GSSteamID = *pGSSteamID;

	EItemQuality desiredQuality = (EItemQuality) RandomInt( m_MinQuality, m_MaxQuality );
	if ( desiredQuality == AE_UNDEFINED )
	{
		desiredQuality = AE_NORMAL;
		float fQuality = RandomFloat();
		if ( fQuality < 0.15f )
		{
			desiredQuality = AE_RARITY2;
		}
		else if ( fQuality < 0.3f )
		{
			desiredQuality = AE_RARITY1;
		}
	}
	float flMinItemLevel = 2;
	float flMaxItemLevel = 8;
	if ( ASWGameRules() )
	{
		flMinItemLevel = clamp( ASWGameRules()->GetMissionDifficulty() + m_iMinRelativeLevel, 1, 99 );
		flMaxItemLevel = clamp( ASWGameRules()->GetMissionDifficulty() + m_iMaxRelativeLevel, 1, 99 );
	}

	if ( asw_steam_items_debug.GetBool() )
	{
		Msg( "Sending CreateNewItemRequest from GenerateRandomCrateItem...\n" );
	}	

	CASW_Queued_Item_Drop * RESTRICT pQueuedDrop = new CASW_Queued_Item_Drop;

	pQueuedDrop->m_hItemRequest = pSteamGameServerItems->CreateNewItemRequest( GSSteamID );
	bool bSuc = true;	

	bool bWeapon = false;
	bool bArmor = false;
	for ( int i = 0; i < m_pRequiredItemTypes.Count(); i++ )
	{
		bSuc = bSuc && pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "item_type", k_EOperator_Subkey_Contains, m_pRequiredItemTypes[ i ], true );
		bWeapon = bWeapon | ( !Q_stricmp( m_pRequiredItemTypes[ i ], "weapon" ) );
		bArmor = bArmor | ( !Q_stricmp( m_pRequiredItemTypes[ i ], "suit_upgrade" ) );
	}	
	if ( bWeapon )
	{
		bSuc = bSuc && pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "min_ilevel", k_EOperator_Float_GTE, flMinItemLevel, true );
		bSuc = bSuc && pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "min_ilevel", k_EOperator_Float_LTE, flMaxItemLevel, true );
	}
	else if ( bArmor )
	{
		bSuc = bSuc && pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "min_ilevel", k_EOperator_Float_GTE, flMinItemLevel, true );
		bSuc = bSuc && pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "min_ilevel", k_EOperator_Float_LTE, flMaxItemLevel, true );
		//bSuc = bSuc && pSteamGameServerItems->AddNewItemLevel( pQueuedDrop->m_hItemRequest, (uint32) RandomFloat( flMinItemLevel, flMaxItemLevel ) );
	}
	else
	{
		// only weapons + suit pieces have levels, everything else is either ammo or a quest item
		bSuc = bSuc && pSteamGameServerItems->AddNewItemLevel( pQueuedDrop->m_hItemRequest, (uint32) 1 );
	}
	if ( m_pszItemClass )
	{
		bSuc = bSuc && pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "item_class", k_EOperator_String_EQ, m_pszItemClass, true );
	}
	bSuc = bSuc && pSteamGameServerItems->AddNewItemQuality( pQueuedDrop->m_hItemRequest, desiredQuality );
	AssertMsg( bSuc, "Failed to create new item request" );
	pSteamGameServerItems->SendNewItemRequest( pQueuedDrop->m_hItemRequest );

	if ( asw_steam_items_debug.GetBool() )
	{
		Msg( "SpawnPersistentItem: Sent new item request (%f %f) quality %d\n", flMinItemLevel, flMaxItemLevel, desiredQuality );
	}

	pQueuedDrop->m_vecAbsOrigin = pSource->GetAbsOrigin() + Vector( RandomFloat( -15, 15 ), RandomFloat( -15, 15 ), 20 );
	//pQueuedDrop->m_vecAbsEndPos = vecEndPos;
	pQueuedDrop->m_vecAbsAngles = pSource->GetAbsAngles();
	//pQueuedDrop->m_vecVelocity = vec3_origin;

	//if ( info.GetAttacker() )
	//{
	//	pQueuedDrop->m_vecVelocity = pSource->WorldSpaceCenter() - info.GetAttacker()->WorldSpaceCenter();
	//	pQueuedDrop->m_vecVelocity.NormalizeInPlace();
	//	pQueuedDrop->m_vecVelocity *= RandomFloat( 50, 100 );		
	//}
	//pQueuedDrop->m_vecVelocity.z = RandomFloat( 125, 150 );
	pQueuedDrop->m_DropSource = ASW_DS_NONE;
	if ( dynamic_cast<CASW_Alien*>( pSource ) )
	{
		pQueuedDrop->m_DropSource = ASW_DS_ALIEN;
	}
	else if ( dynamic_cast<CASW_Item_Crate*>( pSource ) )
	{
		pQueuedDrop->m_DropSource = ASW_DS_CRATE;
	}
	else if ( dynamic_cast<CASW_Item_Crate_TwoMan*>( pSource ) )
	{
		pQueuedDrop->m_DropSource = ASW_DS_CRATE_MULTI;
	}
	else if ( dynamic_cast<CASW_Egg*>( pSource ) )
	{
		pQueuedDrop->m_DropSource = ASW_DS_EGG;
	}
	//else if ( dynamic_cast<CASW_Item_Crate_Team*>( pSource ) )
	//{
		//pQueuedDrop->m_DropSource = ASW_DS_CRATE_TEAM;
	//}
	
	ASWInventoryManager()->ItemLog( "CASW_Loot_Entry::SpawnPersistentItem itemclass=%s level=(%f %f) relativelevel=(%d %d) weapon=%d armor=%d quality=%d\nRequired item types:\n",
		m_pszItemClass, flMinItemLevel, flMaxItemLevel, m_iMinRelativeLevel, m_iMaxRelativeLevel, bWeapon, bArmor, (int) desiredQuality );
	for ( int i = 0; i < m_pRequiredItemTypes.Count(); i++ )
	{
		ASWInventoryManager()->ItemLog( "    %s\n", m_pRequiredItemTypes[i] );
	}
	
	ASWSteamItems()->AddQueuedItemDrop( pQueuedDrop );	
}

void CASW_Loot_Entry::SpawnNonPersistentItems( CBaseEntity *pSource, const CTakeDamageInfo &info )
{
	int iQuantity = RandomInt( m_iMinQuantity, m_iMaxQuantity );
	for ( int i = 0; i < iQuantity; i++ )
	{
		SpawnNonPersistentItem( pSource, info );
	}
}

void CASW_Loot_Entry::SpawnNonPersistentItem( CBaseEntity *pSource, const CTakeDamageInfo &info )
{
	float flMinItemLevel = 2;
	float flMaxItemLevel = 8;
	if ( ASWGameRules() )
	{
		flMinItemLevel = clamp( ASWGameRules()->GetMissionDifficulty() + m_iMinRelativeLevel, 1, 99 );
		flMaxItemLevel = clamp( ASWGameRules()->GetMissionDifficulty() + m_iMaxRelativeLevel, 1, 99 );
	}

	entityquality_t desiredQuality = (entityquality_t) RandomInt( m_MinQuality, m_MaxQuality );
	if ( desiredQuality == AE_UNDEFINED )
	{
		desiredQuality = AE_NORMAL;
		float fQuality = RandomFloat();
		if ( fQuality < 0.15f )
		{
			desiredQuality = AE_RARITY2;
		}
		else if ( fQuality < 0.3f )
		{
			desiredQuality = AE_RARITY1;
		}
	}

	ASW_Drop_Source_t DropSource = ASW_DS_NONE;
	if ( dynamic_cast<CASW_Alien*>( pSource ) )
	{
		DropSource = ASW_DS_ALIEN;
	}
	else if ( dynamic_cast<CASW_Item_Crate*>( pSource ) )
	{
		DropSource = ASW_DS_CRATE;
	}
	else if ( dynamic_cast<CASW_Item_Crate_TwoMan*>( pSource ) )
	{
		DropSource = ASW_DS_CRATE_MULTI;
	}
	//else if ( dynamic_cast<CASW_Item_Crate_Team*>( pSource ) )
	//{
	//pQueuedDrop->m_DropSource = ASW_DS_CRATE_TEAM;
	//}

	randomitemcriteria_t pCriteria;
	pCriteria.iItemLevel = RandomInt( flMinItemLevel, flMaxItemLevel );
	pCriteria.pszItemName = m_pszItemClass;
	pCriteria.iItemQuality = desiredQuality;
	pCriteria.pszItemType = m_pRequiredItemTypes.Count() > 0 ? m_pRequiredItemTypes[0] : NULL;		// NOTE: only support 1 required item type for non-persistent items
	pCriteria.vecAbsOrigin = pSource->GetAbsOrigin() + Vector( RandomFloat( -15, 15 ), RandomFloat( -15, 15 ), 20 );
	pCriteria.vecAbsAngles = pSource->GetAbsAngles();
	
	CASW_Weapon *pWeapon = dynamic_cast<CASW_Weapon*>( ItemGeneration()->GenerateRandomItem( &pCriteria ) );
	if ( pWeapon )
	{
		if ( ASWGameRules() )
		{
			Vector vecDropPos;
			float flNearbyDist = 20.0f;
			if ( DropSource == ASW_DS_CRATE_MULTI )
			{
				flNearbyDist = 40.0f;
			}
			ASWGameRules()->GetDropPositionForSpawnedItem( pWeapon, pCriteria.vecAbsOrigin, flNearbyDist, &vecDropPos );
			pWeapon->StartSpawnFlipping( pCriteria.vecAbsOrigin, vecDropPos, MAX(asw_item_spawn_flip_time.GetFloat() + RandomFloat( -0.2, 0.2 ), 0.25) );
		}	

		pWeapon->m_bPlayDropSound = true;
		CPASFilter filter( pWeapon->GetAbsOrigin() );
		pWeapon->EmitSound( filter, pWeapon->entindex(), "Drop.Fly" );

		CScriptCreatedItem *pItem = pWeapon->GetAttributeContainer() ? pWeapon->GetAttributeContainer()->GetItem() : NULL;
		if ( pItem )
		{
			CASW_GameStats.Event_ItemDropped( pSource, DropSource, pCriteria.vecAbsOrigin,
				pItem->GetGlobalIndex(), pItem->GetItemLevel(), (EItemQuality) pItem->GetItemQuality(), pItem->GetStaticData()->m_iID, pItem->GetNumAttributes() );
		}
	}
}

void CASW_Loot_Entry::LinkLootTableReference()
{
	if ( m_DropType != LD_OTHER_LOOT_TABLE )
		return;

	m_pOtherLootTable = ASWLootManager()->FindLootTable( m_pszOtherLootTableName );
	if ( !m_pOtherLootTable )
	{
		Warning( "Unable to link up to other loot table: %s", m_pszOtherLootTableName );
	}
}

// ======================================================

CASW_Loot_Table::CASW_Loot_Table()
{
	m_flTotalWeight = 0;
}

CASW_Loot_Table::~CASW_Loot_Table()
{
	m_LootEntries.PurgeAndDeleteElements();
}

void CASW_Loot_Table::LoadFromKeyValues( KeyValues *pKeys )
{
	m_pzsLootTableName = ASW_AllocString( pKeys->GetString( "TableName" ) );

	// read in each of the loot entries in this table
	for ( KeyValues *pEntryKeys = pKeys->GetFirstSubKey(); pEntryKeys; pEntryKeys = pEntryKeys->GetNextKey() )
	{
		CASW_Loot_Entry *pLootEntry = new CASW_Loot_Entry();
		pLootEntry->LoadFromKeyValues( pEntryKeys );
		m_LootEntries.AddToTail( pLootEntry );
		if ( pLootEntry->IsEnabled() )
		{
			m_flTotalWeight += pLootEntry->GetPickWeight();
		}
	}
}

// randomly pick an entry in our loot table and spawn it
void CASW_Loot_Table::SpawnLoot( CBaseEntity *pSource, const CTakeDamageInfo &info )
{
	if ( m_LootEntries.Count() <= 0 )
		return;
	
	float flChosen = RandomFloat( 0, m_flTotalWeight );
	for ( int i = 0; i < m_LootEntries.Count(); i++ )
	{
		CASW_Loot_Entry *pEntry = m_LootEntries[ i ];
		if ( !pEntry->IsEnabled() )
			continue;
		flChosen -= pEntry->GetPickWeight();
		if ( flChosen <= 0 )
		{
			pEntry->SpawnLoot( pSource, info );
			break;
		}
	}	
}

void CASW_Loot_Table::LinkLootTableReferences()
{
	for ( int i = 0; i < m_LootEntries.Count(); i++ )
	{
		CASW_Loot_Entry *pEntry = m_LootEntries[ i ];
		if ( !pEntry->IsEnabled() )
			continue;

		pEntry->LinkLootTableReference();
	}
}