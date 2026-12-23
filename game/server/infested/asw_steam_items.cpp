#include "cbase.h"
#include "asw_steam_items.h"
#include "item_inventory.h"
#include "item_creation.h"
#include "asw_player.h"
#include "asw_item_crate.h"
#include "asw_pickup_weapon.h"
#include "asw_game_resource.h"
#include "asw_marine_resource.h"
#include "asw_gamerules.h"
#include "asw_weapon.h"
#include "asw_gamestats.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar asw_steam_items_debug;

inline float V_round( float f )
{
	return (float)( (int)( f + 0.5 ) );
}

CASW_Steam_Items g_ASWSteamItems;

CASW_Steam_Items* ASWSteamItems( void )
{
	return &g_ASWSteamItems;
}

const char *GetItemRequestResultString( EItemRequestResult req )
{
	switch( req )
	{
		case k_EItemRequestResultOK: return "Request succeeded";
		case k_EItemRequestResultDenied: return "Request denied";
		case k_EItemRequestResultServerError: return "Request failed due to a temporary server error";
		case k_EItemRequestResultTimeout: return "Request timed out";
		case k_EItemRequestResultInvalid: return "Request was corrupt";
		case k_EItemRequestResultNoMatch: return "No item definition matched the request";
		case k_EItemRequestResultUnknownError: return "Request failed with an unknown error";
	}
	return "Unknown";
}


CASW_Steam_Items::CASW_Steam_Items()
#if !defined(NO_STEAM)
:	m_CallbackGSItemCount( this, &CASW_Steam_Items::OnGSItemCount ),
	m_CallbackGSNewItemRequestResponse( this, &CASW_Steam_Items::OnGSNewItemRequestResponse )
#endif
{
}

CASW_Steam_Items::~CASW_Steam_Items()
{
}

extern ConVar asw_item_spawn_flip_time;

//-----------------------------------------------------------------------------
// Purpose: Called when Steam tells us whether a player has an achievement
//-----------------------------------------------------------------------------
void CASW_Steam_Items::OnGSItemCount( GSItemCount_t *pResponse )
{
	ISteamGameServerItems *pSteamGameServerItems = SteamClient() ? SteamUserItems() : NULL;
	if ( !pSteamGameServerItems )
	{
		Msg("Couldn't get ISteamGameServerItems interface\n");
		return;
	}

	if ( !asw_steam_items_debug.GetBool() )
		return;

	if ( asw_steam_items_debug.GetBool() )
	{
		Msg(" OnGSItemCount: count = %d result = %d\n", pResponse->m_unCount, pResponse->m_eResult );
	}
	uint64 ulItemID;
		uint32 unItemDefIndex;
	uint32 unItemLevel;
	int32 eQuality;
	uint32 unInventoryPos; 
	uint32 unAttributeCount;
	uint32 unQuantity;

	for ( uint32 i=0; i<pResponse->m_unCount; i++ )
	{
		pSteamGameServerItems->GetItemIterative( pResponse->m_OwnerID,
			i,
			&ulItemID, 
			&unItemDefIndex, 
			&unItemLevel, 
			&eQuality,
			&unInventoryPos, 
			&unQuantity,
			&unAttributeCount );

		if ( asw_steam_items_debug.GetBool() )
		{
			Msg( "Item[%d] ID=%I64d def index=%d level=%d quality=%d inventorypos=%d attributecount=%d\n", i, ulItemID, unItemDefIndex, unItemLevel, (int) eQuality, unInventoryPos, unAttributeCount );
		}

		uint32 unAttributeDefIndex;
		float flAttributeValue;
		for ( uint32 a=0; a<unAttributeCount; a++ )
		{
			pSteamGameServerItems->GetItemAttribute( ulItemID, a, &unAttributeDefIndex, &flAttributeValue );

			if ( asw_steam_items_debug.GetBool() )
			{
				Msg("   Attribute[%d] def index=%d  value=%f\n", a, unAttributeDefIndex, flAttributeValue );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Called when Steam tells us a new item has been created
//-----------------------------------------------------------------------------
void CASW_Steam_Items::OnGSNewItemRequestResponse( GSNewItemRequestResponse_t *pResponse )
{
	if ( asw_steam_items_debug.GetBool() )
	{
		Msg( "OnGSNewItemRequestResponse ID = %I64d\n", pResponse->m_ulItemID );
	}

	// TODO: check pResponse->m_hItemRequest and find the appropriate queued drop

	// find the matching queued drop
	CASW_Queued_Item_Drop *pQueuedDrop = NULL;
	for ( int i = 0 ; i < m_QueuedItemDrops.Count() ; i++ )
	{
		pQueuedDrop = m_QueuedItemDrops[i];
		if ( pQueuedDrop->m_hItemRequest == pResponse->m_hRequest )
		{
			m_QueuedItemDrops.Remove( i );
			break;
		}
	}

	// if this item isn't one of our queued drops, see if any marine inventories want to claim it
	if ( pQueuedDrop == NULL )
	{
		if ( ASWGameResource() )
		{
			for ( int i = 0 ; i < ASWGameResource()->GetMaxMarineResources() ; i++ )
			{
				CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( i );
				if ( !pMR || !pMR->GetProfile() || !pMR->GetProfile()->Inventory() )
					continue;

				pMR->GetProfile()->Inventory()->OnGSNewItemRequestResponse( pResponse );
			}
			// player
			for ( int i = 1; i <= gpGlobals->maxClients; i++ )
			{
				CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

				if ( pOtherPlayer && pOtherPlayer->IsConnected())
				{
					pOtherPlayer->GetStash()->OnGSNewItemRequestResponse( pResponse );
					pOtherPlayer->GetStore()->OnGSNewItemRequestResponse( pResponse );
				}
			}
		}
		return;
	}

	if ( pResponse->m_ulItemID == INVALID_ITEM_ID )
	{
		if ( asw_steam_items_debug.GetBool() )
		{
			Msg( "OnGSNewItemRequestResponse INVALID_ITEM_ID\n" );
			Msg( "   Result = %s\n", GetItemRequestResultString( pResponse->m_eResult ) );
		}
		return;
	}

	// Generate a script item from the specified item data
	CScriptCreatedItem newItem;
	if ( !FilloutItemFromBackend( &newItem, pResponse->m_ulItemID ) )
	{
		Msg( "Failed to FilloutItemFromBackend for new world drop\n" );
		return;
	}

	// track this item drop for stats
	CASW_GameStats.Event_ItemDropped( NULL, pQueuedDrop->m_DropSource, pQueuedDrop->m_vecAbsOrigin,		// TODO: store classname of the entity that's dropping this item
		newItem.GetGlobalIndex(), newItem.GetItemLevel(), (EItemQuality) newItem.GetItemQuality(), newItem.GetStaticData()->m_iID, newItem.GetNumAttributes() );

	if ( !ItemGeneration() )
		return;

	CBaseEntity *pItem = ItemGeneration()->GenerateItemFromScriptData( &newItem, pQueuedDrop->m_vecAbsOrigin, pQueuedDrop->m_vecAbsAngles );
	if ( !pItem )
	{
		Msg( "Error creating item from script data\n" );
	}
	else
	{
		// we're going to flip these out manually
		//IPhysicsObject *pWeaponPhys = pItem->VPhysicsGetObject();
		//if ( pWeaponPhys )
		//{
		//	pWeaponPhys->AddVelocity( &pQueuedDrop->m_vecVelocity, NULL );
		//}

		CASW_Weapon *pWeapon = dynamic_cast< CASW_Weapon* >( pItem );
		if ( pWeapon )
		{
			if ( pQueuedDrop && ASWGameRules() )
			{
				Vector vecDropPos;
				float flNearbyDist = 20.0f;
				if ( pQueuedDrop->m_DropSource == ASW_DS_CRATE_MULTI )
				{
					flNearbyDist = 40.0f;
				}
				ASWGameRules()->GetDropPositionForSpawnedItem( pWeapon, pQueuedDrop->m_vecAbsOrigin, flNearbyDist, &vecDropPos );
				pWeapon->StartSpawnFlipping( pQueuedDrop->m_vecAbsOrigin, vecDropPos, MAX(asw_item_spawn_flip_time.GetFloat() + RandomFloat( -0.2, 0.2 ), 0.25) );
			}	

			if ( pQueuedDrop->m_bPlayDropSound )
			{
				pWeapon->m_bPlayDropSound = true;
				CPASFilter filter( pWeapon->GetAbsOrigin() );
				pWeapon->EmitSound( filter, pWeapon->entindex(), "Drop.Fly" );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get the steam backend data for an item and fill our the specified game-side data from it
//-----------------------------------------------------------------------------
bool CASW_Steam_Items::FilloutItemFromBackend( CScriptCreatedItem *pItem, uint64 iGlobalIndex )
{
	uint32 iNumAttribs = 0;
	uint32 iItemDefinitionIndex = 0;
	uint32 iEntityLevel = 0;
	int32 iEntityQuality = AE_ITEM_INVALID;
	uint32 iInventoryPosition = 0;
	uint32 unQuantityThatIsntUsedByAnythingYet;

	bool bSuccess = false;

	if ( iGlobalIndex > 0 )
	{
		bSuccess = SteamUserItems()->GetItemByID( iGlobalIndex,
			GETITEMBYID_THROWAWAY_SECOND_PARAMETER
			&iItemDefinitionIndex,
			&iEntityLevel,
			&iEntityQuality,
			&iInventoryPosition,
			&unQuantityThatIsntUsedByAnythingYet,
			&iNumAttribs );
	}

	if ( bSuccess )
	{
		pItem->Init( iItemDefinitionIndex, iEntityQuality, iEntityLevel, false );
		pItem->SetGlobalIndex( iGlobalIndex );
		pItem->SetInventoryPosition( iInventoryPosition );

		// Now read in the attributes as well
		CScriptCreatedAttribute *pAttribute = new CScriptCreatedAttribute(0);
		for ( uint iAttrib = 0; iAttrib < iNumAttribs; iAttrib++ )
		{
			uint iAttribDefinition;
			float flAttribValue;
			if ( SteamUserItems()->GetItemAttribute( iGlobalIndex, 
				iAttrib,
				&iAttribDefinition,
				&flAttribValue ) )
			{
				pAttribute->SetAttribIndex( iAttribDefinition );
				// round values to two decimal places to match tooltip descriptions
				int iRounded = round( flAttribValue * 100 );
				pAttribute->SetValue( iRounded / 100.0f );
				pItem->AddAttribute( pAttribute );
			}
		}

		pItem->UpdateDescription();
	}

	if ( asw_steam_items_debug.GetBool() )
	{
		Msg( "Tried to get random item by ID %I64d  success = %d\n", iGlobalIndex, bSuccess );
		Msg( "iNumAttribs = %d\n", iNumAttribs );
		Msg( "iItemDefinitionIndex = %d\n", iItemDefinitionIndex );
		Msg( "iEntityLevel = %d\n", iEntityLevel );
		Msg( "iEntityQuality = %d\n", (int) iEntityQuality );
		Msg( "iInventoryPosition = %d\n", iInventoryPosition );
	}

	return bSuccess;
}

// changes standard pickups into randomly generated items
void CASW_Steam_Items::ConvertPickupsToRandomWeapons()
{
	ISteamGameServerItems * RESTRICT pSteamGameServerItems = SteamClient() ? SteamUserItems() : NULL;
	if ( !pSteamGameServerItems )
	{
		Msg( "Couldn't generate random item as couldn't get SteamUserItems\n" );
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
	
	CBaseEntity *ent = NULL;
	while ( (ent = gEntList.NextEnt(ent)) != NULL )
	{
		CASW_Pickup_Weapon *pPickup = dynamic_cast<CASW_Pickup_Weapon*>(ent);
		if ( pPickup )
		{
			EItemQuality desiredQuality = AE_RARITY2;
			//uint32 iDesiredItemLevel = 1;

			float flMinItemLevel = 2;
			float flMaxItemLevel = 8;
			if ( ASWGameRules() )
			{
				flMinItemLevel = clamp( ASWGameRules()->GetMissionDifficulty() - 3, 1, 99 );
				flMaxItemLevel = clamp( ASWGameRules()->GetMissionDifficulty() + 3, 1, 99 );
			}

			if ( asw_steam_items_debug.GetBool() )
			{
				Msg( "Sending CreateNewItemRequest from GenerateRandomCrateItem...\n" );
			}
			CASW_Queued_Item_Drop * RESTRICT pQueuedDrop = new CASW_Queued_Item_Drop;

			pQueuedDrop->m_hItemRequest = pSteamGameServerItems->CreateNewItemRequest( GSSteamID ); // , iDesiredItemLevel, desiredQuality );
			//if ( !pSteamGameServerItems->AddNewItemLevel( pQueuedDrop->m_hItemRequest, iDesiredItemLevel ) ) AssertMsg( false, "AddNewItemLevel failed" );
			//bool bSuc = pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "min_ilevel", k_EOperator_Float_GTE, flMinItemLevel, true );
			if ( !pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "min_ilevel", k_EOperator_Float_GTE, flMinItemLevel, true ) ) AssertMsg( false, "AddNewItemQuality failed" );
			if ( !pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "min_ilevel", k_EOperator_Float_LTE, flMaxItemLevel, true ) ) AssertMsg( false, "AddNewItemQuality failed" );
			if ( !pSteamGameServerItems->AddNewItemQuality( pQueuedDrop->m_hItemRequest, desiredQuality )  ) AssertMsg( false, "AddNewItemQuality failed" );

			pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "item_class", k_EOperator_String_EQ, pPickup->GetWeaponClass(), true );
			pSteamGameServerItems->SendNewItemRequest( pQueuedDrop->m_hItemRequest );

			pQueuedDrop->m_vecAbsOrigin = pPickup->GetAbsOrigin();
			pQueuedDrop->m_vecAbsAngles = pPickup->GetAbsAngles();
			pQueuedDrop->m_bPlayDropSound = false;
			pQueuedDrop->m_DropSource = ASW_DS_NONE;
			m_QueuedItemDrops.AddToTail( pQueuedDrop );

			UTIL_Remove( pPickup );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: Sends a request to create a random weapon after a crate is broken
//-----------------------------------------------------------------------------

bool CC_ASW_GetCommandEnt( const CCommand& args, CBaseEntity **ent, Vector *vecTargetPoint, QAngle *vecPlayerAngle );

void CASW_Steam_Items::DebugCreateItem( const CCommand& args )
{	
	ISteamGameServerItems * RESTRICT pSteamGameServerItems = SteamClient() ? SteamUserItems() : NULL;
	if ( !pSteamGameServerItems )
	{
		Msg( "Couldn't generate random item as couldn't get SteamUserItems\n" );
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

	CASW_Player *pPlayer = ToASW_Player(UTIL_GetCommandClient());
	if ( !pPlayer )
		return;

	trace_t tr;
	UTIL_TraceLine( pPlayer->GetCrosshairTracePos() + Vector( 0, 0, 30 ),
		pPlayer->GetCrosshairTracePos(), MASK_SOLID, 
		pPlayer, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction == 0.0 )
	{
		Msg( "Bad crosshair position\n" );
		return;
	}
	
	// Raise the end position a little up off the floor
	tr.endpos.z += 12;

	int iNumDrops = RandomInt( 1, 1 );

	for ( int i = 0; i < iNumDrops; i++ )
	{
		EItemQuality desiredQuality = AE_NORMAL;
		if ( args.ArgC() > 5 )
		{
			desiredQuality = (EItemQuality) atoi( args[4] );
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
		float flMinItemLevel = 1;
		float flMaxItemLevel = 100;
		if ( args.ArgC() > 3 )
		{
			flMinItemLevel = atof( args[2] );
			flMaxItemLevel = atof( args[3] );
		}

		if ( asw_steam_items_debug.GetBool() )
		{
			Msg( "Sending CreateNewItemRequest from DebugCreateItem...\n" );
		}
		CASW_Queued_Item_Drop * RESTRICT pQueuedDrop = new CASW_Queued_Item_Drop;

		pQueuedDrop->m_hItemRequest = pSteamGameServerItems->CreateNewItemRequest( GSSteamID ); // , iDesiredItemLevel, desiredQuality );
		//bool bSuc = pSteamGameServerItems->AddNewItemLevel( pQueuedDrop->m_hItemRequest, iDesiredItemLevel );
		bool bSuc = pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "min_ilevel", k_EOperator_Float_GTE, flMinItemLevel, true );
		bSuc = bSuc && pSteamGameServerItems->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "min_ilevel", k_EOperator_Float_LTE, flMaxItemLevel, true );
		bSuc = bSuc && pSteamGameServerItems->AddNewItemQuality( pQueuedDrop->m_hItemRequest, desiredQuality );
		bSuc = bSuc && SteamUserItems()->AddNewItemCriteria( pQueuedDrop->m_hItemRequest, "item_class", k_EOperator_String_EQ, args[1], true );
		AssertMsg( bSuc, "Failed to create new item request" );
		pSteamGameServerItems->SendNewItemRequest( pQueuedDrop->m_hItemRequest );

		pQueuedDrop->m_vecAbsOrigin = tr.endpos;
		pQueuedDrop->m_vecAbsAngles = vec3_angle;
		pQueuedDrop->m_DropSource = ASW_DS_NONE;
		m_QueuedItemDrops.AddToTail( pQueuedDrop );
	}
}	

void CASW_Steam_Items::AddQueuedItemDrop( CASW_Queued_Item_Drop* pQueuedDrop )
{
	m_QueuedItemDrops.AddToTail( pQueuedDrop );
}

void asw_spawn_item_f( const CCommand& args )
{
	if ( args.ArgC() < 2 )
	{
		Msg( "Usage: asw_spawn_item <item_class> <min level> <max level> <quality>\n" );
		Msg("	AE_NORMAL		= 0\n" );	
		Msg("	AE_RARITY1		= 1\n" );	
		Msg("	AE_RARITY2			= 2\n" );
		return;
	}
	ASWSteamItems()->DebugCreateItem( args );
}

ConCommand asw_spawn_weapon( "asw_spawn_item", asw_spawn_item_f, "Creates the named item via steam", FCVAR_CHEAT );

// returns true if the roll is less than the specified chance.  Roll is reduced so you don't need to keep adding the previous percentages to the desired chance when comparing
bool ShouldDrop( float &flRoll, float flChance )
{
	bool bDrop = flRoll <= flChance;
	flRoll -= flChance;
	return bDrop;
}