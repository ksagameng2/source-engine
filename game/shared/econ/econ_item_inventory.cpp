//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "econ_item_inventory.h"
#include "vgui/ilocalize.h"
#include "tier3/tier3.h"
#include "econ_item_system.h"
#include "econ_item.h"
#include "econ_crafting_recipe.h"
#include "econ_gcmessages.h"
#include "shareddefs.h"
#include "filesystem.h"

#ifdef CLIENT_DLL
#include <igameevents.h>
#include "econ_game_account_client.h"
#include "ienginevgui.h"
#include "econ_ui.h"
#include "item_pickup_panel.h"
#include "gc_clientsystem.h"
#include "econ/econ_item_preset.h"
#else
#include "props_shared.h"
#include "basemultiplayerplayer.h"
#include "gc_serversystem.h"
#endif

#if defined(TF_CLIENT_DLL) || defined(TF_DLL)
#include "tf_gcmessages.h"
#include "tf_duel_summary.h"
#include "econ_contribution.h"
#include "tf_player_info.h"
#include "econ/econ_claimcode.h"
#endif

#if defined(TF_DLL) && defined(GAME_DLL)
#include "tf_gc_api.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace GCSDK;

#ifdef _DEBUG
ConVar item_inventory_debug( "item_inventory_debug", "0", FCVAR_REPLICATED | FCVAR_CHEAT );
#endif

#ifdef USE_DYNAMIC_ASSET_LOADING
//extern ConVar item_dynamicload;
#endif

#define ITEM_CLIENTACK_FILE			"item_clientacks.txt"

#ifdef _DEBUG
#ifdef CLIENT_DLL
ConVar item_debug_clientacks( "item_debug_clientacks", "0", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
#endif
#endif // _DEBUG

// Result codes strings for GC results.
const char* GCResultString[8] =
{
	"k_EGCMsgResponseOK",			// Request succeeded
	"k_EGCMsgResponseDenied",		// Request denied
	"k_EGCMsgResponseServerError",	// Request failed due to a temporary server error
	"k_EGCMsgResponseTimeout",		// Request timed out
	"k_EGCMsgResponseInvalid",		// Request was corrupt
	"k_EGCMsgResponseNoMatch",		// No item definition matched the request
	"k_EGCMsgResponseUnknownError",	// Request failed with an unknown error
	"k_EGCMsgResponseNotLoggedOn",	// Client not logged on to steam
};

//=============================================================================
// WRAPPER FUNCTIONS
// Provide a simple interface to the two item interfaces (Game Server / Client)
#if !defined(NO_STEAM)

static ISteamGameCoordinator *g_pIGameCoordinator = NULL;

ISteamGameCoordinator *SteamGameCoordinator( void )
{
	if ( !g_pIGameCoordinator )
	{
#ifdef GAME_DLL
		if ( g_pSteamClientGameServer )
		{
			g_pIGameCoordinator = (ISteamGameCoordinator *)g_pSteamClientGameServer->GetISteamGenericInterface( SteamGameServer_GetHSteamUser(), SteamGameServer_GetHSteamPipe(), STEAMGAMECOORDINATOR_INTERFACE_VERSION );
		}
#else
		if ( SteamClient() )
		{
			g_pIGameCoordinator = (ISteamGameCoordinator *)SteamClient()->GetISteamGenericInterface( SteamAPI_GetHSteamUser(), SteamAPI_GetHSteamPipe(), STEAMGAMECOORDINATOR_INTERFACE_VERSION );
		}
#endif
	}

	return g_pIGameCoordinator;
}

CBasePlayer *GetPlayerBySteamID( const CSteamID &steamID )
{
	CSteamID steamIDPlayer;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer == NULL )
			continue;

		if ( pPlayer->GetSteamID( &steamIDPlayer ) == false )
			continue;

		if ( steamIDPlayer == steamID )
			return pPlayer;
	}
	return NULL;
}

#endif

// Inventory Less function.
// Used to sort the inventory items into their positions.
bool CInventoryListLess::Less( const CEconItemView &src1, const CEconItemView &src2, void *pCtx )
{
	int iPos1 = src1.GetInventoryPosition();
	int iPos2 = src2.GetInventoryPosition();

	// Context can be specified to point to a func that extracts the position from the backend position.
	// Necessary if your inventory packs a bunch of info into the position instead of using it just as a position.
	if ( pCtx )
	{
		CPlayerInventory *pInv = (CPlayerInventory*)pCtx;
		iPos1 = pInv->ExtractInventorySortPosition( iPos1 );
		iPos2 = pInv->ExtractInventorySortPosition( iPos2 );
	}

	if ( iPos1 < iPos2 )
		return true;

	return false;
}

#if defined( CLIENT_DLL )
//-----------------------------------------------------------------------------
// Purpose: GC Msg handler to receive the customize item texture response
//-----------------------------------------------------------------------------
class CSubmitPresetSelectionUpdateJob : public GCSDK::CGCClientJob
{
public:
	CSubmitPresetSelectionUpdateJob( equipped_class_t unClass, equipped_preset_t unPreset )
	:	GCSDK::CGCClientJob( GCClientSystem()->GetGCClient() ),
		m_unClass( unClass ),
		m_unPreset( unPreset )
	{
	}

	virtual bool BYieldingRunGCJob()
	{
		BYieldingWaitOneFrame();

		// Notify the GC that we've selected a new preset
		GCSDK::CProtoBufMsg< CMsgSelectItemPresetForClass > msg( k_EMsgGCPresets_SelectPresetForClass );
		msg.ExpectingReply( GetJobID() );
		msg.Body().set_class_id( m_unClass );
		msg.Body().set_preset_id( m_unPreset );
		m_pGCClient->BSendMessage( msg );

		GCSDK::CProtoBufMsg< CMsgSelectItemPresetForClassReply > msgReply;
		BYieldingWaitForMsg( &msgReply, k_EMsgGCPresets_SelectPresetForClassReply ); 

		return true;
	}

private:
	equipped_class_t		m_unClass;
	equipped_preset_t		m_unPreset;
};
#endif

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CInventoryManager::CInventoryManager( void )
#ifdef CLIENT_DLL
	: m_mapPersonaNamesCache( DefLessFunc( uint32 ) )
#endif
{
#ifdef CLIENT_DLL
	m_pkvItemClientAckFile = NULL;
	m_bClientAckDirty = false;
	m_iPredictedDiscards = 0;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::SteamRequestInventory( CPlayerInventory *pInventory, CSteamID pSteamID, IInventoryUpdateListener *pListener )
{
	// If we haven't seen this inventory before, register it
	bool bFound = false;
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		if ( m_pInventories[i].pInventory == pInventory )
		{
			bFound = true;
			break;
		}
	}
	if ( !bFound )
	{
		int iIdx = m_pInventories.AddToTail();
		m_pInventories[iIdx].pInventory = pInventory;
		m_pInventories[iIdx].pListener = pListener;
	}

	// Add the request to our list of pending requests
	int iIdx = m_hPendingInventoryRequests.AddToTail();
	m_hPendingInventoryRequests[iIdx].pID = pSteamID;
	m_hPendingInventoryRequests[iIdx].pInventory = pInventory;

	pInventory->RequestInventory( pSteamID );

	if( pListener )
	{
		pInventory->AddListener( pListener );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Called when a gameserver connects to steam.
//-----------------------------------------------------------------------------
void CInventoryManager::GameServerSteamAPIActivated()
{
#if defined(TF_DLL) && defined(GAME_DLL)
	GameCoordinator_NotifyGameState();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPlayerInventory *CInventoryManager::GetInventoryForAccount( uint32 iAccountID )
{
	FOR_EACH_VEC( m_pInventories, i )
	{
		if ( m_pInventories[i].pInventory->GetOwner().GetAccountID() == iAccountID )
			return m_pInventories[i].pInventory;
	}
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::DeregisterInventory( CPlayerInventory *pInventory )
{
	int iCount = m_pInventories.Count();
	for ( int i = iCount-1; i >= 0; i-- )
	{
		if ( m_pInventories[i].pInventory == pInventory )
		{
			m_pInventories.Remove(i);
		}
	}
}


#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::IsPresetIndexValid( equipped_preset_t unPreset )
{
	const bool bResult = ItemSystem()->GetItemSchema()->IsValidPreset( unPreset );
	AssertMsg( bResult, "Invalid preset index!" );
	return bResult;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::LoadPreset( equipped_class_t unClass, equipped_preset_t unPreset, bool bPersistToBackend/*=true*/ )
{
	if ( !IsValidPlayerClass( unClass ) )
		return false;

	if ( !IsPresetIndexValid( unPreset ) )
		return false;

	if ( !GetLocalInventory()->GetSOC() )
		return false;

	CSharedObjectTypeCache *pTypeCache = GetLocalInventory()->GetSOC()->GetTypeCache( CEconItemPresetInstance::k_nTypeID, true );
	if ( !pTypeCache )
		return false;

	// Load other items, overwriting base items if necessary
	const int nPresetInstanceCount = pTypeCache->GetCount();
	CBitVec< 256 > fLoaded;	// Initializes to 0's
	AssertMsg( (uint32)fLoaded.GetNumBits() >= ItemSystem()->GetItemSchema()->GetLastValidItemSlot(), "This CBitVec needs to be bigger to accommodate the the number of slots" );
	for ( int i = 0; i < nPresetInstanceCount; ++i )
	{
		CEconItemPresetInstance *pCurInstance = static_cast< CEconItemPresetInstance * >( pTypeCache->GetObject( i ) );
		if ( !pCurInstance )
			continue;

		if ( pCurInstance->m_unPresetID != unPreset || pCurInstance->m_unClassID != unClass )
			continue;

		const int iSlot = pCurInstance->m_unSlotID;
		if ( iSlot == INVALID_EQUIPPED_SLOT )
			continue;

		const itemid_t ulItemID = pCurInstance->m_ulItemID;
		if ( ulItemID == 0 )
			continue;

//		Msg( "---\nequipping: class=%i  slot=%i   item=%u\n", unClass, iSlot, ulItemID );

		CEconItemView *pCurrentlyEquipped = GetLocalInventory()->GetItemInLoadout( unClass, iSlot );
		if ( !pCurrentlyEquipped || pCurrentlyEquipped->GetItemID() != ulItemID )
		{
			EquipItemInLoadout( unClass, iSlot, ulItemID );
		}

		// Keep track of what slots we're loading items for
		fLoaded.Set( iSlot, true );
	}

	// If we didn't load anything for a particular slot, equip it to the base item or empty.
	const equipped_slot_t unFirstValidItemSlot = ItemSystem()->GetItemSchema()->GetFirstValidItemSlot();
	const equipped_slot_t unLastValidItemSlot = ItemSystem()->GetItemSchema()->GetLastValidItemSlot();
	for ( int i = unFirstValidItemSlot; i <= unLastValidItemSlot; ++i )
	{
		if ( !fLoaded.IsBitSet( i ) )
		{
			EquipItemInLoadout( unClass, i, 0 );
		}
	}

	if ( bPersistToBackend )
	{
		// Notify the GC that we've selected a new preset
		if ( !UpdateSelectedPresetIndex( unClass, unPreset ) )
			return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::UpdateSelectedPresetIndex( equipped_class_t unClass, equipped_preset_t unSelectedPreset )
{
	if ( !IsValidPlayerClass( unClass ) )
		return false;

	if ( !IsPresetIndexValid( unSelectedPreset ) )
		return false;

	if ( !GetLocalInventory()->GetSOC() )
		return false;

	static JobID_t s_gidJobID = k_GIDNil;

	// Don't ever run more than one of these per client at a time
	if ( GCClientSystem()->GetGCClient()->GetJobMgr().BJobExists( s_gidJobID ) )
		return false;

	CSubmitPresetSelectionUpdateJob *pJob = new CSubmitPresetSelectionUpdateJob( unClass, unSelectedPreset );
	pJob->StartJob( NULL );
	s_gidJobID = pJob->GetJobID();

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::UpdatePresetState( equipped_class_t unClass, equipped_preset_t unPreset, equipped_slot_t unSlot, itemid_t ulItemID )
{
	if ( !IsValidPlayerClass( unClass ) )
		return false;

	if ( !IsPresetIndexValid( unPreset ) )
		return false;

	if ( !IsValidSlot( unSlot ) )
		return false;

	if ( !GetLocalInventory()->GetSOC() )
		return false;

	// Notify the GC
	GCSDK::CProtoBufMsg< CMsgSetPresetItemPosition > msg( k_EMsgGCPresets_SetItemPosition );
	msg.Body().set_class_id( unClass );
	msg.Body().set_preset_id( unPreset );
	msg.Body().set_slot_id( unSlot );
	msg.Body().set_item_id( ulItemID );
	return GCClientSystem()->GetGCClient()->BSendMessage( msg );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::UpdatePresetState( equipped_class_t unClass, equipped_preset_t unPreset )
{
	if ( !IsValidPlayerClass( unClass ) )
		return false;

	if ( !IsPresetIndexValid( unPreset ) )
		return false;

	const uint32 unFirstValidItemSlot = ItemSystem()->GetItemSchema()->GetFirstValidItemSlot();
	const uint32 unLastValidItemSlot = ItemSystem()->GetItemSchema()->GetLastValidItemSlot();
	for ( uint32 iSlot = unFirstValidItemSlot; iSlot <= unLastValidItemSlot; ++iSlot )
	{
		CEconItemView *pCurItemView = GetLocalInventory()->GetItemInLoadout( unClass, iSlot );
		itemid_t ulItemID = pCurItemView ? pCurItemView->GetItemID() : 0L;
		UpdatePresetState( unClass, unPreset, iSlot, ulItemID );
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::UpdateLocalInventory( void )
{
#if !defined(NO_STEAM)
	if ( steamapicontext->SteamUser() && GetLocalInventory() )
	{
		CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
		SteamRequestInventory( GetLocalInventory(), steamID );
	}
#endif //!defined(NO_STEAM)
}
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::Init( void )
{
	// Register with the GCClientSystem
	GCClientSystem()->Register( this );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::PostInit( void )
{
	// Initialize the item system.
	ItemSystem()->Init();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::PreInitGC()
{
	REG_SHARED_OBJECT_SUBCLASS( CEconItem );

#if defined (CLIENT_DLL)
	REG_SHARED_OBJECT_SUBCLASS( CEconCraftingRecipe );
	REG_SHARED_OBJECT_SUBCLASS( CEconGameAccountClient );
	REG_SHARED_OBJECT_SUBCLASS( CSelectedItemPreset );
	REG_SHARED_OBJECT_SUBCLASS( CEconItemPresetInstance );
#endif


#if defined (CLIENT_DLL) || defined(GAME_DLL)
#endif


#if defined(TF_CLIENT_DLL) || defined(TF_DLL)
	REG_SHARED_OBJECT_SUBCLASS( CTFDuelSummary );
	REG_SHARED_OBJECT_SUBCLASS( CTFMapContribution );
	REG_SHARED_OBJECT_SUBCLASS( CTFPlayerInfo );
	REG_SHARED_OBJECT_SUBCLASS( CEconClaimCode );
#endif
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::InitGC()
{
	// Initializing the GC is done on the GCClientSystem.
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::PostInitGC()
{
#ifdef CLIENT_DLL
	// The client immediately loads the local player's inventory
	UpdateLocalInventory();
#endif
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::ShutdownGC()
{
	int nInventoryCount = m_pInventories.Count();
	for ( int iInventory = 0; iInventory < nInventoryCount; ++iInventory )
	{
		CPlayerInventory *pInventory = m_pInventories[iInventory].pInventory;
		if ( pInventory )
		{
			pInventory->SOClear();
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: Clean up GC stuff that needs an uninit before static cleanup time
//-----------------------------------------------------------------------------
void CInventoryManager::Shutdown()
{
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::LevelInitPreEntity( void )
{
	// Throw out any testitem definitions
	for ( int i = 0; i < TI_TYPE_COUNT; i++ )
	{
		int iNewDef = TESTITEM_DEFINITIONS_BEGIN_AT + i;
		ItemSystem()->GetItemSchema()->ItemTesting_DiscardTestDefinition( iNewDef );
	}

	// Precache all item models we've got
#ifdef GAME_DLL
	CUtlVector<const char *> vecPrecacheModelStrings;
#endif // GAME_DLL
	const CEconItemSchema::ItemDefinitionMap_t& mapItemDefs = ItemSystem()->GetItemSchema()->GetItemDefinitionMap();
	FOR_EACH_MAP( mapItemDefs, i )
	{
		CEconItemDefinition *pData = mapItemDefs[i];

		pData->SetHasBeenLoaded( true );

#ifdef GAME_DLL
		bool bDynamicLoad = false;
#ifdef USE_DYNAMIC_ASSET_LOADING
		bDynamicLoad = true;//item_dynamicload.GetBool();
#endif // USE_DYNAMIC_ASSET_LOADING
		pData->GeneratePrecacheModelStrings( bDynamicLoad, &vecPrecacheModelStrings );

		// Precache the models and the gibs for everything the definition requested.
		FOR_EACH_VEC( vecPrecacheModelStrings, i )
		{
			// Ignore any objects which requested an empty precache string for whatever reason.
			if ( vecPrecacheModelStrings[i] && vecPrecacheModelStrings[i][0] )
			{
				int iModelIndex = CBaseEntity::PrecacheModel( vecPrecacheModelStrings[i] );
				PrecacheGibsForModel( iModelIndex );
			}
		}

		vecPrecacheModelStrings.RemoveAll();
#endif
	}

	// We reset the cached attribute class strings, since it's invalidated by level changes
	ItemSystem()->ResetAttribStringCache();

#ifdef GAME_DLL
	ItemSystem()->ReloadWhitelist();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::LevelShutdownPostEntity( void )
{
	// We reset the cached attribute class strings, since it's invalidated by level changes
	ItemSystem()->ResetAttribStringCache();
}


//-----------------------------------------------------------------------------
// Purpose: Lets the client know that we're now connected to the GC
//-----------------------------------------------------------------------------
#ifdef CLIENT_DLL
void CInventoryManager::SendGCConnectedEvent( void )
{
	IGameEvent *event = gameeventmanager->CreateEvent( "gc_connected" );
	if ( event )
	{
		gameeventmanager->FireEventClientSide( event );
	}
}
#endif


#if !defined(NO_STEAM)
//-----------------------------------------------------------------------------
// Purpose: GC Msg handler to receive the dev "new item" response
//-----------------------------------------------------------------------------
class CGCDev_NewItemRequestResponse : public GCSDK::CGCClientJob
{
public:
	CGCDev_NewItemRequestResponse( GCSDK::CGCClient *pClient ) : GCSDK::CGCClientJob( pClient ) {}

	virtual bool BYieldingRunGCJob( GCSDK::IMsgNetPacket *pNetPacket )
	{
		GCSDK::CGCMsg<MsgGCStandardResponse_t> msg( pNetPacket );

		if ( msg.Body().m_eResponse == k_EGCMsgResponseOK )
		{
			Msg("Received new item acknowledgement: %s\n", GCResultString[msg.Body().m_eResponse] );
		}
		else
		{
			Warning("Failed to generate new item: %s\n", GCResultString[msg.Body().m_eResponse] );
		}
		return true;
	}

};
GC_REG_JOB( GCSDK::CGCClient, CGCDev_NewItemRequestResponse, "CGCDev_NewItemRequestResponse", k_EMsgGCDev_NewItemRequestResponse, GCSDK::k_EServerTypeGCClient );

#endif	// NO_STEAM

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::RemovePendingRequest( CSteamID *pSteamID )
{
#ifdef CLIENT_DLL
	// Only the client, all requests are for the local player. Clear them all.
	m_hPendingInventoryRequests.Purge();
	return;
#endif

	// On the server, remove all requests for the specified steam id
	int iCount = m_hPendingInventoryRequests.Count();
	for ( int i = iCount-1; i >= 0; i-- )
	{
		if ( m_hPendingInventoryRequests[i].pID == *pSteamID )
		{
			m_hPendingInventoryRequests.Remove(i);
		}
	}
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::DropItem( itemid_t iItemID )
{
	GCSDK::CGCMsg<MsgGCDelete_t> msg( k_EMsgGCDelete );
	msg.Body().m_unItemID = iItemID;
	GCClientSystem()->BSendMessage( msg );

	// Keep track of how many items we've discarded, but haven't received responses for.
	m_iPredictedDiscards++;
}

//-----------------------------------------------------------------------------
// Purpose: Delete any items we can't find static data for. This can happen when we're testing
//			internally, and then remove an item. Shouldn't ever happen in the wild.
//-----------------------------------------------------------------------------
int	CInventoryManager::DeleteUnknowns( CPlayerInventory *pInventory )
{
	// We need to manually walk the main inventory's SOC, because unknown items won't be in the inventory
	GCSDK::CGCClientSharedObjectCache *pSOC = pInventory->GetSOC();
	if ( pSOC )
	{
		int iBadItems = 0;
		CGCClientSharedObjectTypeCache *pTypeCache = pSOC->GetTypeCache( CEconItem::k_nTypeID, false );
		for( uint32 unItem = 0; unItem < pTypeCache->GetCount(); unItem++ )
		{
			CEconItem *pItem = (CEconItem *)pTypeCache->GetObject( unItem );
			if ( pItem )
			{
				CEconItemDefinition *pData = ItemSystem()->GetStaticDataForItemByDefIndex( pItem->GetDefinitionIndex() );
				if ( !pData )
				{
					DropItem( pItem->GetItemID() );
					iBadItems++;
				}
			}
		}
		return iBadItems;
	}		

	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: Tries to move the specified item into the player's backpack.
//			FAILS if the backpack is full. Returns false in that case.
//-----------------------------------------------------------------------------
bool CInventoryManager::SetItemBackpackPosition( CEconItemView *pItem, uint32 iPosition, bool bForceUnequip, bool bAllowOverflow )
{
	CPlayerInventory *pInventory = GetLocalInventory();
	if ( !pInventory )
		return false;

	const int iMaxItems = pInventory->GetMaxItemCount();
	if ( !iPosition )
	{
		// Build a list of empty slots. We track extra slots beyond the backpack for overflow.
		CUtlVector< bool > bFilledSlots;
		bFilledSlots.SetSize( iMaxItems * 2 );
		for ( int i = 0; i < bFilledSlots.Count(); ++i )
		{
			bFilledSlots[i] = false;
		}
		for ( int i = 0; i < pInventory->GetItemCount(); i++ )
		{
			CEconItemView *pTmpItem = pInventory->GetItem(i);
			// Ignore the item we're moving.
			if ( pTmpItem == pItem )
				continue;

			int iBackpackPos = GetBackpackPositionFromBackend( pTmpItem->GetInventoryPosition() );
			if ( iBackpackPos >= 0 && iBackpackPos < bFilledSlots.Count() )
			{
				bFilledSlots[iBackpackPos] = true;
			}
		}

		// Add predicted filled slots
		for ( int i = 0; i < m_PredictedFilledSlots.Count(); i++ )
		{
			int iBackpackPos = m_PredictedFilledSlots[i];
			if ( iBackpackPos >= 0 && iBackpackPos < bFilledSlots.Count() )
			{
				bFilledSlots[iBackpackPos] = true;
			}
		}

		// Now find an empty slot
		for ( int i = 1; i < bFilledSlots.Count(); i++ )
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

	if ( !bAllowOverflow && iPosition > (uint32)iMaxItems )
		return false;

	//Warning("Moved item %llu to backpack slot: %d\n", pItem->GetItemID(), iPosition );

	uint32 iBackendPosition = bForceUnequip ? 0 : pItem->GetInventoryPosition();
	SetBackpackPosition( &iBackendPosition, iPosition );
	UpdateInventoryPosition( pInventory, pItem->GetItemID(), iBackendPosition );

	m_PredictedFilledSlots.AddToTail( iPosition );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::MoveItemToBackpackPosition( CEconItemView *pItem, int iBackpackPosition )
{
	CEconItemView *pOldItem = GetItemByBackpackPosition( iBackpackPosition );
	if ( pOldItem )
	{
		// Move the item in the new spot to our current spot
		SetItemBackpackPosition( pOldItem, GetBackpackPositionFromBackend(pItem->GetInventoryPosition()) );

		//Warning("Moved OLD item %llu to backpack slot: %d\n", pOldItem->GetItemID(), GetBackpackPositionFromBackend(iBackendPosition) );
	}

	// Move the item to the new spot
	SetItemBackpackPosition( pItem, iBackpackPosition );

	//Warning("Moved item %llu to backpack slot: %d\n", pItem->GetItemID(), iBackpackPosition );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CWaitForBackpackSortFinishDialog : public CGenericWaitingDialog
{
public:
	CWaitForBackpackSortFinishDialog( vgui::Panel *pParent ) : CGenericWaitingDialog( pParent )
	{
	}

protected:
	virtual void OnTimeout()
	{
		InventoryManager()->SortBackpackFinished();
	}
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::SortBackpackBy( uint32 iSortType )
{
	GCSDK::CProtoBufMsg<CMsgSortItems> msg( k_EMsgGCSortItems );
	msg.Body().set_sort_type( iSortType );
	GCClientSystem()->BSendMessage( msg );

	ShowWaitingDialog( new CWaitForBackpackSortFinishDialog( NULL ), "#BackpackSortExplanation_Title", true, false, 3.0f );
	m_bInBackpackSort = true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::SortBackpackFinished( void )
{
	m_bInBackpackSort = false;

	GetLocalInventory()->SendInventoryUpdateEvent();
}

//-----------------------------------------------------------------------------
// Purpose: GC Msg handler to receive the sort finished message
//-----------------------------------------------------------------------------
class CGBackpackSortFinished : public GCSDK::CGCClientJob
{
public:
	CGBackpackSortFinished( GCSDK::CGCClient *pClient ) : GCSDK::CGCClientJob( pClient ) {}

	virtual bool BYieldingRunGCJob( GCSDK::IMsgNetPacket *pNetPacket )
	{
		CloseWaitingDialog();
		InventoryManager()->SortBackpackFinished();
		return true;
	}

};
GC_REG_JOB( GCSDK::CGCClient, CGBackpackSortFinished, "CGBackpackSortFinished", k_EMsgGCBackpackSortFinished, GCSDK::k_EServerTypeGCClient );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::UpdateInventoryPosition( CPlayerInventory *pInventory, uint64 ulItemID, uint32 unNewInventoryPos )
{
	if ( !pInventory->GetInventoryItemByItemID( ulItemID ) )
	{
		Warning("Attempt to update inventory position failure: %s.\n", "could not find matching item ID");
		return;
	}
	if ( !pInventory->GetSOCDataForItem( ulItemID ) )
	{
		Warning("Attempt to update inventory position failure: %s\n", "could not find SOC data for item");
		return;
	}

	// In the incredibly rare case where the GC crashed while sorting our backpack, we won't have gotten
	// a k_EMsgGCBackpackSortFinished message. Assume that if we're requesting a manual move of an item, we're not sorting anymore.
	m_bInBackpackSort = false;

	// TF has multiple ways of using the inventory position bits. For all inventory positions moving forward, assume
	// they're in the new format.
#if defined(TF_CLIENT_DLL) || defined(TF_DLL)
	if ( unNewInventoryPos != 0 )
	{
		unNewInventoryPos |= kBackendPosition_NewFormat;
	}
#endif // defined(TF_CLIENT_DLL) || defined(TF_DLL)

	CGCMsg<MsgGCSetItemPosition_t> msg( k_EMsgGCSetItemPosition );
	msg.Body().m_unItemID = ulItemID;
	msg.Body().m_unNewPosition = unNewInventoryPos;
	GCClientSystem()->BSendMessage( msg );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::UpdateInventoryEquippedState( CPlayerInventory *pInventory, uint64 ulItemID, equipped_class_t unClass, equipped_slot_t unSlot )
{
	if ( !pInventory->GetInventoryItemByItemID( ulItemID ) )
	{
		//Warning("Attempt to update equipped state failure: %s.\n", "could not find matching item ID");
		return;
	}
	if ( !pInventory->GetSOCDataForItem( ulItemID ) )
	{
		//Warning("Attempt to update equipped state failure: %s\n", "could not find SOC data for item");
		return;
	}

	CProtoBufMsg<CMsgAdjustItemEquippedState> msg( k_EMsgGCAdjustItemEquippedState );
	msg.Body().set_item_id( ulItemID );
	msg.Body().set_new_class( unClass );
	msg.Body().set_new_slot( unSlot );
	GCClientSystem()->BSendMessage( msg );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::ShowItemsPickedUp( bool bForce, bool bReturnToGame, bool bNoPanel )
{
	CPlayerInventory *pLocalInv = GetLocalInventory();
	if ( !pLocalInv )
		return false;

	// Don't bring it up if we're already browsing something in the gameUI
	vgui::VPANEL gameuiPanel = enginevgui->GetPanel( PANEL_GAMEUIDLL );
	if ( !bForce && vgui::ipanel()->IsVisible( gameuiPanel ) )
		return false;

	CUtlVector<CEconItemView*> aItemsFound;

	// Go through the root inventory and find any items that are in the "found" position
	int iCount = pLocalInv->GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CEconItemView *pTmp = pLocalInv->GetItem(i);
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

		// Then move it to the first empty backpack position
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
bool CInventoryManager::CheckForRoomAndForceDiscard( void )
{
	CPlayerInventory *pLocalInv = GetLocalInventory();
	if ( !pLocalInv )
		return false;

	// Go through the inventory and attempt to move any items outside the backpack into valid positions.
	// Remember the first item that we failed to move, so we can force a discard later.
	CEconItemView *pItem = NULL;
	const int iMaxItems = pLocalInv->GetMaxItemCount();
	int iCount = pLocalInv->GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CEconItemView *pTmp = pLocalInv->GetItem(i);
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

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemView *CInventoryManager::GetItemByBackpackPosition( int iBackpackPosition )
{
	CPlayerInventory *pInventory = GetLocalInventory();
	if ( !pInventory )
		return NULL;

	// Backpack positions start from 1
	Assert( iBackpackPosition > 0 && iBackpackPosition <= pInventory->GetMaxItemCount() );
	for ( int i = 0; i < pInventory->GetItemCount(); i++ )
	{
		CEconItemView *pItem = pInventory->GetItem(i);
		if ( GetBackpackPositionFromBackend( pItem->GetInventoryPosition() ) == iBackpackPosition )
			return pItem;
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::HasBeenAckedByClient( CEconItemView *pItem )
{
	return ( GetAckKeyForItem( pItem ) != NULL );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::SetAckedByClient( CEconItemView *pItem )
{
	VerifyAckFileLoaded();

	static char szTmp[128];
	Q_snprintf( szTmp, sizeof(szTmp), "%llu", pItem->GetItemID() );
	m_pkvItemClientAckFile->SetInt( szTmp, 1 );

	m_bClientAckDirty = true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::SetAckedByGC( CEconItemView *pItem, bool bSave )
{
	KeyValues *pkvItem = GetAckKeyForItem( pItem );
	if ( pkvItem )
	{
		m_pkvItemClientAckFile->RemoveSubKey( pkvItem );
		pkvItem->deleteThis();

		m_bClientAckDirty = true;

		if ( bSave )
		{
			SaveAckFile();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
KeyValues *CInventoryManager::GetAckKeyForItem( CEconItemView *pItem )
{
	VerifyAckFileLoaded();

	static char szTmp[128];
	Q_snprintf( szTmp, sizeof(szTmp), "%llu", pItem->GetItemID() );
	return m_pkvItemClientAckFile->FindKey( szTmp );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::VerifyAckFileLoaded( void )
{
	if ( m_pkvItemClientAckFile )
		return;

	m_pkvItemClientAckFile = new KeyValues( ITEM_CLIENTACK_FILE );

	ISteamRemoteStorage *pRemoteStorage = SteamClient()?(ISteamRemoteStorage *)SteamClient()->GetISteamGenericInterface(
		SteamAPI_GetHSteamUser(), SteamAPI_GetHSteamPipe(), STEAMREMOTESTORAGE_INTERFACE_VERSION ):NULL;

	if ( pRemoteStorage )
	{
		if ( pRemoteStorage->FileExists(ITEM_CLIENTACK_FILE) )
		{
			int32 nFileSize = pRemoteStorage->GetFileSize( ITEM_CLIENTACK_FILE );

			if ( nFileSize > 0 )
			{
				CUtlBuffer buf( 0, nFileSize );
				if ( pRemoteStorage->FileRead( ITEM_CLIENTACK_FILE, buf.Base(), nFileSize ) == nFileSize )
				{
					buf.SeekPut( CUtlBuffer::SEEK_HEAD, nFileSize );
					m_pkvItemClientAckFile->ReadAsBinary( buf );

#ifdef _DEBUG
					if ( item_debug_clientacks.GetBool() )
					{
						m_pkvItemClientAckFile->SaveToFile( g_pFullFileSystem, "cfg/tmp_readack.txt", "MOD" );
					}
#endif
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clean up any item references that we no longer have items for.
//			This ensures that if we delete an item on the backend, we remove it from the ack file.
//-----------------------------------------------------------------------------
void CInventoryManager::CleanAckFile( void )
{
	CPlayerInventory *pInventory = InventoryManager()->GetLocalInventory();
	if ( !pInventory )
		return;

	if ( !pInventory->RetrievedInventoryFromSteam() )
		return;

	if ( m_pkvItemClientAckFile )
	{
		KeyValues *pKVItem = m_pkvItemClientAckFile->GetFirstSubKey();
		while ( pKVItem != NULL )
		{
			itemid_t ulID = (itemid_t)Q_atoi64( pKVItem->GetName() );
			if ( pInventory->GetInventoryItemByItemID(ulID) == NULL )
			{
				KeyValues *pTmp = pKVItem->GetNextKey();
				m_pkvItemClientAckFile->RemoveSubKey( pKVItem );
				pKVItem->deleteThis();

				m_bClientAckDirty = true;

				pKVItem = pTmp;
			}
			else
			{
				pKVItem = pKVItem->GetNextKey();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::SaveAckFile( void )
{
	if ( !m_bClientAckDirty )
		return;
	m_bClientAckDirty = false;

	ISteamRemoteStorage *pRemoteStorage = SteamClient()?(ISteamRemoteStorage *)SteamClient()->GetISteamGenericInterface(
		SteamAPI_GetHSteamUser(), SteamAPI_GetHSteamPipe(), STEAMREMOTESTORAGE_INTERFACE_VERSION ):NULL;

	if ( pRemoteStorage )
	{
		CUtlBuffer buf;
		m_pkvItemClientAckFile->WriteAsBinary( buf );
		pRemoteStorage->FileWrite( ITEM_CLIENTACK_FILE, buf.Base(), buf.TellPut() );

#ifdef _DEBUG
		if ( item_debug_clientacks.GetBool() )
		{
			m_pkvItemClientAckFile->SaveToFile( g_pFullFileSystem, "cfg/tmp_saveack.txt", "MOD" );
		}
#endif
	}
}

//-----------------------------------------------------------------------------
// Purpose: GC sent name of account down
//-----------------------------------------------------------------------------
class CGCLookupAccountNameResponse : public GCSDK::CGCClientJob
{
public:
	CGCLookupAccountNameResponse( GCSDK::CGCClient *pClient ) : GCSDK::CGCClientJob( pClient ) {}
	virtual bool BYieldingRunGCJob( GCSDK::IMsgNetPacket *pNetPacket )
	{
		GCSDK::CGCMsg<MsgGCLookupAccountNameResponse_t> msg( pNetPacket );

		CUtlString playerName;
		if ( msg.BReadStr( &playerName ) )
		{
			InventoryManager()->PersonaName_Store( msg.Body().m_unAccountID, playerName.Get() );
		}
		return true;
	}
};
GC_REG_JOB( GCSDK::CGCClient, CGCLookupAccountNameResponse, "CGCLookupAccountNameResponse", k_EMsgGCLookupAccountNameResponse, GCSDK::k_EServerTypeGCClient );

void CInventoryManager::PersonaName_Precache( uint32 unAccountID )
{
	const char *pszName = PersonaName_Get( unAccountID );
	if ( pszName == NULL )
	{
		// request name from GC
		GCSDK::CGCMsg< MsgGCLookupAccountName_t > msg( k_EMsgGCLookupAccountName );
		msg.Body().m_unAccountID = unAccountID;
		GCClientSystem()->BSendMessage( msg );

		// insert empty string so we don't ask again
		m_mapPersonaNamesCache.Insert( unAccountID, "" );
	}
}

const char *CInventoryManager::PersonaName_Get( uint32 unAccountID )
{
	// First ask Steam if this is one of friends -- if so we can get an up-to-date persona name.
	{
		const char *pszName = NULL;
		if ( steamapicontext && steamapicontext->SteamUser() && steamapicontext->SteamFriends() )
		{
			CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
			steamID.SetAccountID( unAccountID );
			pszName = steamapicontext->SteamFriends()->GetFriendPersonaName( steamID );
		}

		if ( pszName && Q_strncmp( pszName, "[unknown]", ARRAYSIZE( "[unknown]" ) ) != 0 )
		{
			m_mapPersonaNamesCache.InsertOrReplace( unAccountID, pszName );
			return pszName;
		}
	}

	// If that didn't work, ask the server we're playing on if they know this account ID.
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer == NULL )
			continue;

		CSteamID steamIDPlayer;
		if ( !pPlayer->GetSteamID( &steamIDPlayer ) )
			continue;

		// Once we get inside here we've found the matching SteamID so if anything goes wrong
		// trying to access the player name, we break out of the loop rather than checking
		// the next player.
		if ( steamIDPlayer.GetAccountID() == unAccountID )
		{
			const char *pszPlayerName = pPlayer->GetPlayerName();
			if ( pszPlayerName )
			{
				m_mapPersonaNamesCache.InsertOrReplace( unAccountID, pszPlayerName );
				return pszPlayerName;
			}

			// Something went wrong accessing this guy's name.
			break;
		}
	}

	// If *that* didn't work, look in our cache populated by the GC (or the above paths). This
	// might be out of date but it's better than nothing.
	int idx = m_mapPersonaNamesCache.Find( unAccountID );
	if ( m_mapPersonaNamesCache.IsValidIndex( idx ) )
	{
		return m_mapPersonaNamesCache[idx].Get();
	}

	return NULL;
}

void CInventoryManager::PersonaName_Store( uint32 unAccountID, const char *pPersonaName )
{
	m_mapPersonaNamesCache.InsertOrReplace( unAccountID, pPersonaName );
}

#endif // CLIENT_DLL


//=======================================================================================================================
// PLAYER INVENTORY
//=======================================================================================================================
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPlayerInventory::CPlayerInventory( void )
{
	m_bGotItemsFromSteam = false;
	m_iPendingRequests = 0;
	m_aInventoryItems.Purge();
	m_pSOCache = NULL;
	m_pRecipeCache = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPlayerInventory::~CPlayerInventory()
{
	if ( m_iPendingRequests )
	{
		InventoryManager()->RemovePendingRequest( &m_OwnerID );
		m_iPendingRequests = 0;
	}

	SOClear();

	InventoryManager()->DeregisterInventory( this );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::SOClear()
{
	if( m_pSOCache )
	{
		m_pSOCache->RemoveListener( this );
		m_pSOCache = NULL;
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::RequestInventory( CSteamID pSteamID )
{
	m_OwnerID = pSteamID; 

	if( !m_pSOCache )
	{
		m_pSOCache = GCClientSystem()->FindOrAddSOCache( m_OwnerID );
		m_pSOCache->AddListener( this );
	}
}

void CPlayerInventory::AddListener( GCSDK::ISharedObjectListener *pListener )
{
	Assert( m_pSOCache );
	if( m_pSOCache )
		m_pSOCache->AddListener( pListener );
}


void CPlayerInventory::RemoveListener( GCSDK::ISharedObjectListener *pListener )
{
	if( m_pSOCache )
		m_pSOCache->RemoveListener( pListener );
}


//-----------------------------------------------------------------------------
// Purpose: Helper function to add a new item for a econ item
//-----------------------------------------------------------------------------
bool CPlayerInventory::AddEconItem( CEconItem * pItem, bool bUpdateAckFile, bool bWriteAckFile )
{
	CEconItemView newItem;
	if( FilloutItemFromEconItem( &newItem, pItem ) )
	{
		int iIdx = m_aInventoryItems.Insert( newItem );
		ItemHasBeenUpdated( &m_aInventoryItems[iIdx], bUpdateAckFile, bWriteAckFile );
		return true;
	}
	else
	{
		return false;
	}
}


//-----------------------------------------------------------------------------
// Purpose: Creates a script item and associates it with this econ item
//-----------------------------------------------------------------------------
void CPlayerInventory::SOCreated( const CSteamID & steamIDOwner, const GCSDK::CSharedObject *pObject )
{
	Assert( steamIDOwner == m_pSOCache->GetOwner() );
	if ( steamIDOwner != m_pSOCache->GetOwner() )
		return;

	// From here on out, it has to be an item
	if( pObject->GetTypeID() != CEconItem::k_nTypeID )
		return;
	
	CEconItem *pItem = (CEconItem *)pObject;
	AddEconItem( pItem, true, true );
#ifdef CLIENT_DLL
	if ( InventoryManager()->GetLocalInventory() == this && GetOwner() == steamIDOwner )
	{
		bool bNotify = IsUnacknowledged( pItem->GetInventoryToken() );
		// ignore Halloween drops
		bNotify &= pItem->GetOrigin() != kEconItemOrigin_HalloweenDrop;
		// only notify for specific reasons
		unacknowledged_item_inventory_positions_t reason = GetUnacknowledgedReason( pItem->GetInventoryToken() );
		bNotify &= reason == UNACK_ITEM_DROPPED || reason == UNACK_ITEM_SUPPORT || reason == UNACK_ITEM_EARNED || reason == UNACK_ITEM_REFUNDED || reason == UNACK_ITEM_COLLECTION_REWARD || reason == UNACK_ITEM_TRADED;
		if ( bNotify )
		{
			OnHasNewItems();
		}		
	}
#endif
	SendInventoryUpdateEvent();
}


//-----------------------------------------------------------------------------
// Purpose: Updates the script item associated with this econ item
//-----------------------------------------------------------------------------
void CPlayerInventory::SOUpdated( const CSteamID & steamIDOwner, const GCSDK::CSharedObject *pObject )
{
	Assert( steamIDOwner == m_pSOCache->GetOwner() );
	if ( steamIDOwner != m_pSOCache->GetOwner() )
		return;

	if( pObject->GetTypeID() != CEconItem::k_nTypeID )
		return;

	CEconItem *pEconItem = (CEconItem *)pObject;

	bool bChanged = false;
	CEconItemView *pScriptItem = GetInventoryItemByItemID( pEconItem->GetItemID() );
	if ( pScriptItem )
	{
		if ( FilloutItemFromEconItem( pScriptItem, pEconItem ) )
		{
			ItemHasBeenUpdated( pScriptItem, false, false );
		}

		bChanged = true;
	}
	else
	{
		// The item isn't in this inventory right now. But it may need to be 
		// after the update, so try adding it and see if the inventory wants it.
		bChanged = AddEconItem( pEconItem, false, false );
	}

	if ( bChanged )
	{
		ResortInventory();

#ifdef CLIENT_DLL
		// Client doesn't update inventory while items are moving in a backpack sort. Does it once at the sort end instead.
		if ( !InventoryManager()->IsInBackpackSort() )
#endif
		{
			SendInventoryUpdateEvent();
		}
#ifdef _DEBUG
		if ( item_inventory_debug.GetBool() )
		{
			DumpInventoryToConsole( true );
		}
#endif
	}
}


//-----------------------------------------------------------------------------
// Purpose: Removes the script item associated with this econ item
//-----------------------------------------------------------------------------
void CPlayerInventory::SODestroyed( const CSteamID & steamIDOwner, const GCSDK::CSharedObject *pObject )
{
	Assert( steamIDOwner == m_pSOCache->GetOwner() );
	if ( steamIDOwner != m_pSOCache->GetOwner() )
		return;

	if( pObject->GetTypeID() != CEconItem::k_nTypeID )
		return;

	CEconItem *pEconItem = (CEconItem *)pObject;
	RemoveItem( pEconItem->GetItemID() );

#ifdef CLIENT_DLL
	InventoryManager()->OnItemDeleted( this );
#endif

	SendInventoryUpdateEvent();
}


//-----------------------------------------------------------------------------
// Purpose: This is our initial notification that this cache has been received
//			from the server.
//-----------------------------------------------------------------------------
void CPlayerInventory::SOCacheSubscribed( const CSteamID & steamIDOwner )
{
	// Clear our old inventory
	m_aInventoryItems.Purge();

	// add all the items already in the inventory
	CSharedObjectTypeCache *pTypeCache = m_pSOCache->GetTypeCache( CEconItem::k_nTypeID, true );
	for( uint32 unItem = 0; unItem < pTypeCache->GetCount(); unItem++ )
	{
		CEconItem *pItem = (CEconItem *)pTypeCache->GetObject( unItem );
		AddEconItem(pItem, true, false );
	}

	m_pRecipeCache = m_pSOCache->GetTypeCache( CEconCraftingRecipe::k_nTypeID, true );

	m_bGotItemsFromSteam = true;

#ifdef CLIENT_DLL
	if ( InventoryManager()->GetLocalInventory() == this )
	{
		// Only validate the local player inventory
		ValidateInventoryPositions();

		// tell the entire client that we're 'connected' to the GC now
		CInventoryManager::SendGCConnectedEvent();
	}
#endif

	ResortInventory();

#ifdef CLIENT_DLL
	// Now that we've read all the items in, write out the ack file (only if we're the local inventory)
	if ( InventoryManager()->GetLocalInventory() == this )
	{
		InventoryManager()->CleanAckFile();
		InventoryManager()->SaveAckFile();
	}
#endif
}

bool CInventoryManager::IsValidPlayerClass( equipped_class_t unClass )
{
	const bool bResult = ItemSystem()->GetItemSchema()->IsValidClass( unClass );
	AssertMsg( bResult, "Invalid player class!" );
	return bResult;
}

bool CInventoryManager::IsValidSlot( equipped_slot_t unSlot )
{
	const bool bResult = ItemSystem()->GetItemSchema()->IsValidItemSlot( unSlot );
	AssertMsg( bResult, "Invalid item slot!" );
	return bResult;
}

//-----------------------------------------------------------------------------
// Purpose: Removes the script item associated with this econ item
//-----------------------------------------------------------------------------
void CPlayerInventory::ValidateInventoryPositions( void )
{
#ifdef TF2
	if ( engine->GetAppID() == 520 )
	{
		TFInventoryManager()->DeleteUnknowns( this );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::ItemHasBeenUpdated( CEconItemView *pItem, bool bUpdateAckFile, bool bWriteAckFile )
{
#ifdef CLIENT_DLL
	// Handle the clientside ack file
	if ( bUpdateAckFile && !IsUnacknowledged(pItem->GetInventoryPosition()) )
	{
		if ( InventoryManager()->GetLocalInventory() == this )
		{
			InventoryManager()->SetAckedByGC( pItem, bWriteAckFile );
		}
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CPlayerInventory::SOCacheUnsubscribed( const CSteamID & steamIDOwner )
{
	m_pSOCache = NULL;
	m_pRecipeCache = NULL;
	m_bGotItemsFromSteam = false;
	m_aInventoryItems.Purge();
}


//-----------------------------------------------------------------------------
// Purpose: On the client this sends the "inventory_updated" event. On the server
//			it does nothing.
//-----------------------------------------------------------------------------
void CPlayerInventory::SendInventoryUpdateEvent()
{
#ifdef CLIENT_DLL
	IGameEvent *event = gameeventmanager->CreateEvent( "inventory_updated" );
	if ( event )
	{
		gameeventmanager->FireEventClientSide( event );
	}
#endif
}


//-----------------------------------------------------------------------------
// Purpose: Fills out all the fields in the script item based on what's in the
//			econ item
//-----------------------------------------------------------------------------
bool CPlayerInventory::FilloutItemFromEconItem( CEconItemView *pScriptItem, CEconItem *pEconItem )
{
	// We need to detect the case where items have been updated & moved bags / positions.
	uint32 iOldPos = pScriptItem->GetInventoryPosition();
	bool bWasInThisBag = ItemShouldBeIncluded( iOldPos );

	// Ignore items that this inventory doesn't care about
	if ( !ItemShouldBeIncluded( pEconItem->GetInventoryToken() ) )
	{
		// The item has been moved out of this bag. Ensure our derived inventory classes know.
		if ( bWasInThisBag )
		{
			// We need to update it before it's removed.
			ItemHasBeenUpdated( pScriptItem, false, false );

			RemoveItem( pEconItem->GetItemID() );
		}

		return false;
	}

	pScriptItem->Init( pEconItem->GetDefinitionIndex(), pEconItem->GetQuality(), pEconItem->GetItemLevel(), true, pEconItem->GetAccountID() );
	if ( !pScriptItem->IsValid() )
		return false;

	pScriptItem->SetItemID( pEconItem->GetItemID() );

	pScriptItem->SetInventoryPosition( pEconItem->GetInventoryToken() );
	OnItemChangedPosition( pScriptItem, iOldPos );

	// Now read in the attributes as well
	FOR_EACH_VEC( pEconItem->CustomAttributes(), nAttr )
	{
		const CEconItem::attribute_t & attr = pEconItem->CustomAttributes()[ nAttr ];
		CEconItemAttribute scriptAttr( attr.m_unDefinitionIndex, attr.m_value.asUint32 );
		pScriptItem->AddAttribute( &scriptAttr );
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::DumpInventoryToConsole( bool bRoot )
{
	if ( bRoot )
	{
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
		Msg("      %s (ID %llu)\n", m_aInventoryItems[i].GetStaticData()->GetDefinitionName(), m_aInventoryItems[i].GetItemID() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::RemoveItem( itemid_t iItemID )
{
	int iIndex;
	CEconItemView *pItem = GetInventoryItemByItemID( iItemID, &iIndex );
	if ( pItem )
	{
		ItemIsBeingRemoved( pItem );
		m_aInventoryItems.Remove(iIndex);

#ifdef _DEBUG
		if ( item_inventory_debug.GetBool() )
		{
			DumpInventoryToConsole( true );
		}
#endif
	}

	// Don't need to resort because items will still be in order
}

//-----------------------------------------------------------------------------
// Purpose: Finds the item in our inventory that matches the specified global index
//-----------------------------------------------------------------------------
CEconItemView *CPlayerInventory::GetInventoryItemByItemID( itemid_t iIndex, int *pIndex )
{
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		if ( m_aInventoryItems[i].GetItemID() == iIndex )
		{
			if ( pIndex )
			{
				*pIndex = i;
			}

			return &m_aInventoryItems[i];
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Finds the item in our inventory in the specified position
//-----------------------------------------------------------------------------
CEconItemView *CPlayerInventory::GetItemByPosition( int iPosition, int *pIndex )
{
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		if ( m_aInventoryItems[i].GetInventoryPosition() == (unsigned int)iPosition )
		{
			if ( pIndex )
			{
				*pIndex = i;
			}

			return &m_aInventoryItems[i];
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Get the index for the item in our inventory utlvector
//-----------------------------------------------------------------------------
int	CPlayerInventory::GetIndexForItem( CEconItemView *pItem )
{
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		if ( m_aInventoryItems[i].GetItemID() == pItem->GetItemID() )
			return i;
	}

	return -1;
}

//-----------------------------------------------------------------------------
// Purpose: Get the item object cache data for the specified item
//-----------------------------------------------------------------------------
CEconItem	*CPlayerInventory::GetSOCDataForItem( itemid_t iItemID ) 
{ 
	if ( !m_pSOCache )
		return NULL;

	CEconItem soIndex;
	soIndex.SetItemID( iItemID );
	return (CEconItem *)m_pSOCache->FindSharedObject( soIndex );
}

#if defined (_DEBUG) && defined(CLIENT_DLL)
CON_COMMAND_F( item_deleteall, "WARNING: Removes all of the items in your inventory.", FCVAR_CHEAT )
{
	CPlayerInventory *pInventory = InventoryManager()->GetLocalInventory();
	if ( !pInventory )
		return;

	int iCount = pInventory->GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CEconItemView *pItem = pInventory->GetItem(i);
		if ( pItem )
		{
			InventoryManager()->DropItem( pItem->GetItemID() );
		}
	}

	InventoryManager()->UpdateLocalInventory();
}
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CPlayerInventory::GetRecipeCount() const
{
	const CUtlMap<int, CEconCraftingRecipeDefinition *, int>& mapRecipes = ItemSystem()->GetItemSchema()->GetRecipeDefinitionMap();

	return mapRecipes.Count()
		+ (m_pRecipeCache ? m_pRecipeCache->GetCount() : 0);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const CEconCraftingRecipeDefinition *CPlayerInventory::GetRecipeDef( int iIndex )
{
	if ( !m_pSOCache )
		return NULL;

	if ( iIndex < 0 || iIndex >= GetRecipeCount() )
		return NULL;

	const CUtlMap<int, CEconCraftingRecipeDefinition *, int>& mapRecipes = ItemSystem()->GetItemSchema()->GetRecipeDefinitionMap();

	// Store off separate index for "number of items iterated over" in case something
	// deletes from the recipes map out from under us.
	int j = 0;
	FOR_EACH_MAP_FAST( mapRecipes, i )
	{
		if ( j == iIndex )
			return mapRecipes[i];

		j++;
	}

	if ( !m_pRecipeCache )
		return NULL;

	return ((CEconCraftingRecipe *)m_pRecipeCache->GetObject( iIndex - mapRecipes.Count() ))->GetDefinition();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const CEconCraftingRecipeDefinition *CPlayerInventory::GetRecipeDefByDefIndex( uint16 iDefIndex )
{
	if ( !m_pSOCache )
		return NULL;

	// check always-known recipes
	const CUtlMap<int, CEconCraftingRecipeDefinition *, int>& mapRecipes = ItemSystem()->GetItemSchema()->GetRecipeDefinitionMap();
	int i = mapRecipes.Find( iDefIndex );
	if ( i != mapRecipes.InvalidIndex() )
		return mapRecipes[i];

	// ...and SO recipes
	if ( m_pRecipeCache )
	{
		for ( int i = 0; i < (int)m_pRecipeCache->GetCount(); i++ )
		{
			CEconCraftingRecipe *pRecipe = (CEconCraftingRecipe *)m_pRecipeCache->GetObject(i);
			if ( pRecipe && pRecipe->GetDefinition()->GetDefinitionIndex() == iDefIndex )
				return pRecipe->GetDefinition();
		}
	}

	return NULL;
}

#ifdef _DEBUG
#if defined(CLIENT_DLL)
CON_COMMAND_F( item_dumpinv, "Dumps the contents of a specified client inventory.", FCVAR_CHEAT )
#else
CON_COMMAND_F( item_dumpinv_sv, "Dumps the contents of a specified server inventory.", FCVAR_CHEAT )
#endif
{
#if defined(CLIENT_DLL)
	CPlayerInventory *pInventory = InventoryManager()->GetLocalInventory();
#else
	CSteamID steamID;
	CBaseMultiplayerPlayer *pPlayer = ToBaseMultiplayerPlayer( UTIL_GetCommandClient() ); 
	pPlayer->GetSteamID( &steamID );
	CPlayerInventory *pInventory = InventoryManager()->GetInventoryForAccount( steamID.GetAccountID() );
#endif
	if ( !pInventory )
	{
		Msg("No inventory found.\n");
		return;
	}

	pInventory->DumpInventoryToConsole( true );
}

#if defined (CLIENT_DLL)
CON_COMMAND_F( item_giveitem, "Give an item to the local player. Format: item_giveitem <item definition name>", FCVAR_CHEAT )
{
	if ( !steamapicontext || !steamapicontext->SteamUser() )
	{
		Msg("Not connected to Steam.\n");
		return;
	}
	CSteamID steamIDForPlayer = steamapicontext->SteamUser()->GetSteamID();
	if ( !steamIDForPlayer.IsValid() )
	{
		Msg("Failed to find a valid steamID for the local player.\n");
		return;
	}

	Msg("Sending request to generate '%s' for Local Player (%d)\n", args[1], steamIDForPlayer.ConvertToUint64() );

	GCSDK::CProtoBufMsg<CMsgDevNewItemRequest> msg( k_EMsgGCDev_NewItemRequest );
	msg.Body().set_receiver( steamIDForPlayer.ConvertToUint64() );
	CItemSelectionCriteria criteria;
	criteria.BAddCondition( "name", k_EOperator_String_EQ, args[1], true );
	criteria.SetIgnoreEnabledFlag( true );
	criteria.BSerializeToMsg( *msg.Body().mutable_criteria() );
	GCClientSystem()->BSendMessage( msg );
}

CON_COMMAND_F( item_rolllootlist, "Force a loot list rool for the local player. Format: item_rolllootlist <loot list definition name>", FCVAR_CHEAT )
{
	if ( !steamapicontext || !steamapicontext->SteamUser() )
	{
		Msg("Not connected to Steam.\n");
		return;
	}
	CSteamID steamIDForPlayer = steamapicontext->SteamUser()->GetSteamID();
	if ( !steamIDForPlayer.IsValid() )
	{
		Msg("Failed to find a valid steamID for the local player.\n");
		return;
	}

	Msg("Sending request to roll '%s' for Local Player (%d)\n", args[1], steamIDForPlayer.ConvertToUint64() );

	GCSDK::CProtoBufMsg<CMsgDevDebugRollLootRequest> msg( k_EMsgGCDev_DebugRollLootRequest );
	msg.Body().set_receiver( steamIDForPlayer.ConvertToUint64() );
	msg.Body().set_loot_list_name( args[1] );
	GCClientSystem()->BSendMessage( msg );
}
#endif // CLIENT_DLL

#endif // _DEBUG


