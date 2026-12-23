#include "cbase.h"
#include "asw_player.h"
#include "asw_item_store.h"
#include "persistent_items.h"
#include "dt_utlvector_send.h"
#include "asw_gamestats.h"
#include "asw_persistent_item_system.h"
#include "asw_steam_items.h"
#include "asw_marine_resource.h"
#include "asw_marine_profile.h"
#include "asw_gamerules.h"
#include "item_creation.h"
#include "asw_weapon.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_item_store, CASW_Item_Store );

BEGIN_DATADESC( CASW_Item_Store )
	DEFINE_FIELD( m_hCommander, FIELD_EHANDLE),	
	DEFINE_AUTO_ARRAY( m_Items, FIELD_EHANDLE ),
END_DATADESC()

EXTERN_SEND_TABLE( DT_ScriptCreatedItem );

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Item_Store, DT_ASW_Item_Store )

BEGIN_NETWORK_TABLE( CASW_Item_Store, DT_ASW_Item_Store )	
	SendPropEHandle( SENDINFO( m_hCommander ) ),
#ifdef ASW_FIXED_ITEM_STORE_ARRAY
#ifdef ASW_ITEM_STORE_USE_ENTITIES
	SendPropArray3( SENDINFO_ARRAY3( m_Items ), SendPropEHandle( SENDINFO_ARRAY( m_Items ) ) ),
#else
	SendPropDataTable( SENDINFO_DT( m_Items[0] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[1] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[2] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[3] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[4] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[5] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[6] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[7] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[8] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[9] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),	
	SendPropDataTable( SENDINFO_DT( m_Items[10] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[11] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[12] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[13] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[14] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[15] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[16] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[17] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[18] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[19] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[20] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[21] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[22] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[23] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[24] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[25] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[26] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[27] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[28] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
	SendPropDataTable( SENDINFO_DT( m_Items[29] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedItem ) ),
#endif
#else
	SendPropUtlVectorDataTable( m_Items, ASW_MAX_STORE_ITEMS, DT_ScriptCreatedItem ),
#endif
END_SEND_TABLE()

extern ConVar asw_steam_items_debug;

CASW_Item_Store::CASW_Item_Store()
#if !defined(NO_STEAM)
	:	m_CallbackGSNewItemRequestResponse( this, &CASW_Item_Store::OnGSNewItemRequestResponse )
#endif
{
#ifdef ASW_FIXED_ITEM_STORE_ARRAY
#ifdef ASW_ITEM_STORE_USE_ENTITIES
#else
	for ( int i = 0; i < ASW_MAX_STORE_ITEMS; i++ )
	{
		m_Items[i].SetGlobalIndex( INVALID_ITEM_INDEX );
		m_Items[i].Invalidate();
	}
#endif
#else
	m_Items.Purge();
#endif
}


CASW_Item_Store::~CASW_Item_Store()
{
	DestroyAllItems();
}

void CASW_Item_Store::Spawn()
{
	BaseClass::Spawn();

}

void CASW_Item_Store::PopulateStore()
{
	CASW_Player* pPlayer = GetCommander();
	if ( !pPlayer )
		return;

	CASW_Marine_Resource *pMarineResource = ASWGameResource()->GetFirstMarineResourceForPlayer( pPlayer );
	if ( !pMarineResource )
		return;

	int nMissionDifficulty = ASWGameRules()->GetMissionDifficulty();
	int nMarineRank = 5;

	if ( pMarineResource )
	{
		nMarineRank = pMarineResource->GetProfile()->GetLevel();
	}

	float flMinLevel = 2;
	float flMaxLevel = 8;
	if ( pMarineResource )
	{

		//flMinLevel = clamp( MIN( nMissionDifficulty, nMarineRank ) - 4, 1, 99 );		// gambled items are slightly lower level than world drops
		//flMaxLevel = clamp( MIN( nMissionDifficulty, nMarineRank ) + 2, 1, 99 );

		// bump store item levels up a bit since the store is rare now and we want to test armor pieces
		flMinLevel = clamp( MIN( nMissionDifficulty, nMarineRank ) - 3, 1, 99 );		// gambled items are slightly lower level than world drops
		flMaxLevel = clamp( MIN( nMissionDifficulty, nMarineRank ) + 3, 1, 99 );
	}

	char szMarineClass[ 64 ];
	Q_snprintf( szMarineClass, sizeof( szMarineClass ), "officer" );
	switch ( pMarineResource->GetProfile()->GetMarineClass() )
	{
		case MARINE_CLASS_NCO:	Q_snprintf( szMarineClass, sizeof( szMarineClass ), "officer" );  break;
		case MARINE_CLASS_SPECIAL_WEAPONS:	Q_snprintf( szMarineClass, sizeof( szMarineClass ), "special_weapons" );  break;
		case MARINE_CLASS_MEDIC:	Q_snprintf( szMarineClass, sizeof( szMarineClass ), "medic" );  break;
		case MARINE_CLASS_TECH:	Q_snprintf( szMarineClass, sizeof( szMarineClass ), "tech" );  break;
	}

	int nNumItems = ASW_MAX_STORE_ITEMS;
	for ( int nItem = 1; nItem < nNumItems; ++nItem )
	{
		int nMod = ( nItem % 3 );
		bool bArmor = ( nMod == 1 );
		float flInterp = static_cast<float>( nItem ) / static_cast<float>( nNumItems );
		int nLevel = flMinLevel + ( flMaxLevel - flMinLevel ) * flInterp;

		CUtlVector<const char*> requiredItemTypes;
		if ( bArmor )
		{
			requiredItemTypes.AddToTail( "suit_upgrade" );
		}
		else
		{
			requiredItemTypes.AddToTail( "weapon" );			
		}
		requiredItemTypes.AddToTail( szMarineClass );
		nLevel = ItemSystem()->GetHighestItemLevel( 1, nLevel, NULL, NULL, requiredItemTypes );

		if ( bArmor )
		{
			// Every 3rd item is a suit upgrade
			AddStoreItem( ADD_INVENTORY_ITEM_ARMOR, NULL, nItem, nLevel, nLevel, EItemQuality( RandomInt( 1, 2 ) ), szMarineClass );
		}
		else
		{
			EItemQuality nQuality = EItemQuality( nMod == 0 ? RandomInt( 1, 2 ) : RandomInt( 0, 1 ) );
			AddStoreItem( ADD_INVENTORY_ITEM_WEAPON, NULL, nItem, nLevel, nLevel, nQuality, szMarineClass );
		}
	}
}

void CASW_Item_Store::DestroyAllItems( void )
{
#ifdef ASW_FIXED_ITEM_STORE_ARRAY
#ifdef ASW_ITEM_STORE_USE_ENTITIES
	for ( int i = 0; i < ASW_MAX_STORE_ITEMS; i++ )
	{
		CBaseEntity *pEnt = m_Items[i];
		if ( pEnt )
		{
			UTIL_Remove( pEnt );
		}
		m_Items.Set( i, NULL );
	}
#else
	for ( int i = 0; i < ASW_MAX_STORE_ITEMS; i++ )
	{
		m_Items[i].SetGlobalIndex( INVALID_ITEM_INDEX );
		m_Items[i].Invalidate();
	}
#endif
#else
	m_Items.Purge();
#endif
	NetworkStateChanged();
}

bool CASW_Item_Store::AddStoreItem( AddInventoryItem_t nInventoryItemType, const char *szWeaponClass /*= NULL*/, int iSlot /* =0 */,
										 float flMinItemLevel /*= 0*/, float flMaxItemLevel /*= 0*/, EItemQuality desiredQuality /* = AE_NORMAL */, const char *szRequiredItemType /* = NULL */ )
{
	if ( !SteamClient() || !SteamUserItems() )
		return false;

	CASW_Player* pPlayer = GetCommander();
	if ( !pPlayer )
		return false;

	// get game server's steamID
	const CSteamID* pGSSteamID = engine->GetGameServerSteamID();
	if ( !pGSSteamID )
	{
		Msg("Couldn't get game server steam id\n");
		return false;
	}
	CSteamID GSSteamID = *pGSSteamID;

	CASW_Pending_Store_Item *pNewItem = new CASW_Pending_Store_Item;
	pNewItem->m_iSlot = iSlot;
	pNewItem->m_hItemRequest = SteamUserItems()->CreateNewItemRequest( GSSteamID );
	SteamUserItems()->AddNewItemQuality( pNewItem->m_hItemRequest, desiredQuality );
	Q_snprintf( pNewItem->m_szDebugMessage, sizeof ( pNewItem->m_szDebugMessage ), "StoreItem: %s quality = %d", pNewItem->m_szDebugMessage, (int) desiredQuality );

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

	ASWInventoryManager()->ItemLog( "Item Store for player %s SendNewItemRequest class %s quality %d min level %f max level %f required type %s\n", pPlayer->GetPlayerName(), szWeaponClass ? szWeaponClass : "NULL", desiredQuality, flMinItemLevel, flMaxItemLevel,
		szRequiredItemType ? szRequiredItemType : "NULL" );

	m_PendingStoreItems.AddToTail( pNewItem );
	return true;
}

void CASW_Item_Store::OnGSNewItemRequestResponse( GSNewItemRequestResponse_t *pResponse )
{
	if ( asw_steam_items_debug.GetBool() )
	{
		Msg( "OnGSNewItemRequestResponse ID = %I64d\n", pResponse->m_ulItemID );
	}

	// TODO: check pResponse->m_hItemRequest and find the appropriate queued drop

	// find the matching queued drop
	CASW_Pending_Store_Item *pPendingItem = NULL;
	for ( int i = 0 ; i < m_PendingStoreItems.Count() ; i++ )
	{
		pPendingItem = m_PendingStoreItems[i];
		if ( pPendingItem->m_hItemRequest == pResponse->m_hRequest )
		{
			m_PendingStoreItems.Remove( i );
			break;
		}
	}

	if ( !pPendingItem )
		return;

	if ( pResponse->m_ulItemID == INVALID_ITEM_ID )
	{
		if ( asw_steam_items_debug.GetBool() )
		{
			Msg( "CASW_Item_Store INVALID_ITEM_ID\n" );
			Msg( "   Result = %s\n", GetItemRequestResultString( pResponse->m_eResult ) );
		}
		return;
	}

	// Generate a script item from the specified item data
#ifdef ASW_ITEM_STORE_USE_ENTITIES
	CScriptCreatedItem newItem;
#else
	CScriptCreatedItem &newItem = m_Items[ pPendingItem->m_iSlot ];
#endif
	if ( !ASWSteamItems()->FilloutItemFromBackend( &newItem, pResponse->m_ulItemID ) )
	{
		Msg( "Failed to FilloutItemFromBackend for new world drop\n" );
		return;
	}
	NetworkStateChanged();

	// track this item drop for stats
	CASW_GameStats.Event_ItemDropped( NULL, ASW_DS_STORE, vec3_origin,		// TODO: store classname of the entity that's dropping this item
		newItem.GetGlobalIndex(), newItem.GetItemLevel(), (EItemQuality) newItem.GetItemQuality(), newItem.GetStaticData()->m_iID, newItem.GetNumAttributes() );

#ifdef ASW_ITEM_STORE_USE_ENTITIES
	if ( !ItemGeneration() )
		return;

	CASW_Weapon *pItem = dynamic_cast<CASW_Weapon*>( ItemGeneration()->GenerateItemFromScriptData( &newItem, vec3_origin, vec3_angle ) );
	if ( !pItem )
	{
		Msg( "Error creating store item from script data\n" );
	}
	else
	{
		pItem->BecomeStoreItem();
	}
	m_Items.Set( pPendingItem->m_iSlot, pItem );
#endif
}

int	CASW_Item_Store::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	CBaseEntity *pRecipientEntity = CBaseEntity::Instance( pInfo->m_pClientEnt );

	Assert( pRecipientEntity->IsPlayer() );
	
	CBasePlayer *pRecipientPlayer = static_cast<CBasePlayer*>( pRecipientEntity );

	if ( pRecipientPlayer != GetCommander() )
		return FL_EDICT_DONTSEND;

	return FL_EDICT_ALWAYS;
}

void CASW_Item_Store::PurchaseItem( int iStoreSlot )
{
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer || iStoreSlot < 0 || iStoreSlot >= ASW_MAX_STORE_ITEMS )
		return;

	if ( !SteamClient() || !SteamUserItems() )
		return;

	CASW_Weapon *pWeapon = GetWeapon( iStoreSlot );
	if ( !pWeapon )
		return;

	CScriptCreatedItem *pScriptCreatedItem = pWeapon->GetAttributeContainer()->GetItem();
	if ( !pScriptCreatedItem )
		return;

	CSteamID steamIDForPlayer;
	if ( !pPlayer->GetSteamID( &steamIDForPlayer ) )
	{
		Msg( "Failed to UpdateSteamLoadout as couldn't get player's SteamID\n" );
		return;
	}

	// track this item claim
	CASW_GameStats.Event_ItemClaimed( steamIDForPlayer, pScriptCreatedItem );

	// TODO: Check the

	SteamUserItems()->GrantItemToUser( pScriptCreatedItem->GetGlobalIndex(), steamIDForPlayer );

	// TODO: probably want to add this grant to a queue, so we can confirm the item was purchased and subtract money, etc.
}

void CASW_Item_Store::SetCommander( CASW_Player* pCommander )
{
	m_hCommander = pCommander;
}

CASW_Player* CASW_Item_Store::GetCommander()
{
	return m_hCommander.Get();
}