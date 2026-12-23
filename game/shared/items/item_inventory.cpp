//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include <time.h>
#include "item_inventory.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"
#include "persistent_item_system.h"
#include "filesystem.h"
#ifdef CLIENT_DLL
#include <igameevents.h>
#else
#include "basemultiplayerplayer.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef _DEBUG
ConVar item_inventory_debug( "item_inventory_debug", "0", FCVAR_CHEAT );
#endif

#define ENABLE_ITEM_LOG 1

#ifdef ENABLE_ITEM_LOG

#ifdef INFESTED_DLL // infested likes to retain all of its file logs, giving each one its own name and putting them all in a directory.
static void MakeItemLogFileName( char *fname, const int maxchars )
{
#ifdef CLIENT_DLL
	const char * const basename = "logs/item_log_client";
#else
	const char * const basename = "logs/item_log_server";
#endif

	struct tm timeinfo;
	Plat_GetLocalTime( &timeinfo );

	V_snprintf( fname, maxchars, "%s_%2d_%3d_%2d_%2d_%2d.txt",
		basename,
		timeinfo.tm_year % 100, timeinfo.tm_yday, timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec );
}
#endif

// -----------------------------------------------------------------------------
void CInventoryManager::ItemLog( const char *pMsg, ... )
{
	// Format the string.
	char str[4096];
	va_list marker;
	va_start( marker, pMsg );
	Q_vsnprintf( str, sizeof( str ), pMsg, marker );
	va_end( marker );

#ifdef INFESTED_DLL
	char fname[MAX_PATH];
	MakeItemLogFileName( fname, MAX_PATH );
	filesystem->CreateDirHierarchy( "logs" );
#else
	#ifdef CLIENT_DLL
	const char *fname = "item_log_client.txt";
	#else
	const char *fname = "item_log_server.txt";
	#endif
#endif

	static FileHandle_t hFile = FILESYSTEM_INVALID_HANDLE;
	
	if ( hFile == FILESYSTEM_INVALID_HANDLE )
	{
		hFile = filesystem->Open( fname, "wt" );
		filesystem->FPrintf( hFile, "===Opened item log file===========================\n" );
	}
	if ( hFile != FILESYSTEM_INVALID_HANDLE )
	{
		filesystem->FPrintf( hFile, "%s", str );
		filesystem->Flush( hFile );
	}
}
#else
void CInventoryManager::ItemLog( const char *pMsg, ... ) { }
#endif


//=============================================================================
// WRAPPER FUNCTIONS
// Provide a simple interface to the two item interfaces (Game Server / Client)
#if !defined(NO_STEAM)

static ITEMINTERFACE *g_pUserItems = NULL;

ITEMINTERFACE *SteamUserItems( void )
{
	if ( !g_pUserItems )
	{
#ifdef GAME_DLL
		if ( g_pSteamClientGameServer )
		{
			g_pUserItems = (ITEMINTERFACE *)g_pSteamClientGameServer->GetISteamGenericInterface( SteamGameServer_GetHSteamUser(), SteamGameServer_GetHSteamPipe(), STEAMGAMESERVERITEMS_INTERFACE_VERSION );
		}
#else
		if ( SteamClient() )
		{
			g_pUserItems = (ITEMINTERFACE *)SteamClient()->GetISteamGenericInterface( SteamAPI_GetHSteamUser(), SteamAPI_GetHSteamPipe(), STEAMUSERITEMS_INTERFACE_VERSION );
		}
#endif
	}

	return g_pUserItems;
}

#endif

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CInventoryManager::CInventoryManager()
#if !defined(NO_STEAM)
	:	m_CallbackLoadItemsResponse( this, &CInventoryManager::OnLoadItemsResponse )
#ifdef CLIENT_DLL
		,m_CallbackUpdateInventoryPosResponse( this, &CInventoryManager::OnUpdateInventoryPosResponse )
		,m_CallbackDeleteItemResponse( this, &CInventoryManager::OnDeleteItemResponse )
		,m_CallbackItemGranted( this, &CInventoryManager::OnItemGranted )
#else
		,m_CallbackItemInventoryPosUpdated( this, &CInventoryManager::OnItemInventoryPosUpdated )
		,m_CallbackItemDeleted( this, &CInventoryManager::OnItemDeleted )
		,m_CallbackNewItemRequest( this, &CInventoryManager::OnNewItem )
		,m_CallbackItemGranted( this, &CInventoryManager::OnItemGranted )
#endif
#endif
{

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
void CInventoryManager::UpdateLocalInventory( void )
{
	if ( steamapicontext->SteamUser() && GetLocalInventory() )
	{
		CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
		ItemLog( "Client %d requesting local inventory\n", steamID.GetAccountID() );
		SteamRequestInventory( GetLocalInventory(), steamID );
	}	
}

void CInventoryManager::DebugPendingPositionUpdates()
{
	int nIndex = 2;
	engine->Con_NPrintf( nIndex++, "Pending position updates:" );
	for ( int i = 0; i < m_PendingPositionUpdates.Count(); i++ )
	{
		engine->Con_NPrintf( nIndex++, "%d age=%f item=%I64d pos=%u %s",
			i,
			gpGlobals->curtime - m_PendingPositionUpdates[i]->m_flCreatedTime,
			m_PendingPositionUpdates[i]->m_ulItemID,
			m_PendingPositionUpdates[i]->m_unNewInventoryPos,
			m_PendingPositionUpdates[i]->m_pszDebugText );
	}
}

void CInventoryManager::RemoveStalePositionUpdates()
{
	const float flStaleTime = 20.0f;
	for ( int i = m_PendingPositionUpdates.Count() - 1; i >= 0 ; i-- )
	{
		if ( ( gpGlobals->curtime - m_PendingPositionUpdates[i]->m_flCreatedTime ) > flStaleTime )
		{
			m_PendingPositionUpdates.Remove( i );
		}
	}
}
#endif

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
	ItemSystem()->Init();

	// The client immediately loads the local player's inventory
#ifdef CLIENT_DLL
	UpdateLocalInventory();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::LevelInitPreEntity( void )
{
	// Precache all item models we've got
	const CUtlHashFast<item_scriptfile_data*> *pItems = ItemSystem()->GetItemsHash();
	CUtlHashFast<item_scriptfile_data*>::UtlHashFastIterator_t iterItems = pItems->First();
	for ( ; pItems->IsValidIterator( iterItems ); iterItems = pItems->Next( iterItems ) )
	{
		item_scriptfile_data *pData = (*pItems)[ iterItems ];
		if ( !pData )
			continue;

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
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::LevelShutdownPostEntity( void )
{
#ifndef NO_STEAM
#ifdef GAME_DLL
	// In the server, the steam interface is lost & regained over level changes.
	// So on shutdown, we clear our user items handler so we refind it next time we try, when the interface is reconnected.
	g_pUserItems = NULL;
#endif
#endif
}

#if !defined(NO_STEAM)
//-----------------------------------------------------------------------------
// Purpose: Called when Steam sends us the details of this player's inventory
//-----------------------------------------------------------------------------
void CInventoryManager::OnLoadItemsResponse( ITEM_LOADITEMRESPONSE *pResponse )
{
	VPROF("CInventoryManager::OnLoadItemsResponse");
	CSteamID *pID = NULL;
#ifdef GAME_DLL
	pID = &pResponse->m_OwnerID;
#else
	CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
	pID = &steamID;
#endif


	ItemLog( "%s %d OnLoadItemsResponse, result = %d count = %d\n", IsServerDll() ? "Server" : "Client", pID->GetAccountID(), pResponse->m_eResult, pResponse->m_unCount );

	// Find the pending request, and pass it along
	int iCount = m_hPendingInventoryRequests.Count();
	for ( int i = iCount-1; i >= 0; i-- )
	{
		if ( m_hPendingInventoryRequests[i].pID == *pID )
		{
			m_hPendingInventoryRequests[i].pInventory->InventoryReceived( pResponse->m_eResult, pResponse->m_unCount );

			// Let listeners know
			for ( int iInventory = 0; iInventory < m_pInventories.Count(); iInventory++ )
			{
				if ( m_pInventories[iInventory].pListener != NULL && 
					 m_pInventories[iInventory].pInventory == m_hPendingInventoryRequests[i].pInventory )
				{
					m_pInventories[iInventory].pListener->InventoryUpdated( m_pInventories[iInventory].pInventory, pResponse->m_eResult );
				}
			}

			m_hPendingInventoryRequests.Remove(i);
		}
	}

#ifdef CLIENT_DLL
	IGameEvent *event = gameeventmanager->CreateEvent( "inventory_updated" );
	if ( event )
	{
		gameeventmanager->FireEventClientSide( event );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: An inventory item has changed position. Update our inventories.
//-----------------------------------------------------------------------------
void CInventoryManager::UpdateInventoryPos( CSteamID &steamID, globalindex_t iGlobalIndex )
{
	// Find all inventories owned by the player, and tell them to update their ID
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		if ( m_pInventories[i].pInventory->GetOwner() == steamID )
		{
			m_pInventories[i].pInventory->UpdateItemInInventory( iGlobalIndex );

			// Let listeners know
			if ( m_pInventories[i].pListener )
			{
				m_pInventories[i].pListener->InventoryUpdated( m_pInventories[i].pInventory );
			}
		}
	}

#ifdef CLIENT_DLL
	IGameEvent *event = gameeventmanager->CreateEvent( "inventory_updated" );
	if ( event )
	{
		gameeventmanager->FireEventClientSide( event );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: An inventory item has been deleted. Update our inventories.
//-----------------------------------------------------------------------------
void CInventoryManager::UpdateDeletedItem( CSteamID &steamID, globalindex_t iGlobalIndex )
{
	// Find all inventories owned by the player, and tell them to remove the item, if they have it
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		if ( m_pInventories[i].pInventory->GetOwner() == steamID )
		{
			m_pInventories[i].pInventory->RemoveItem( iGlobalIndex );

			// Let listeners know
			if ( m_pInventories[i].pListener )
			{
				m_pInventories[i].pListener->InventoryUpdated( m_pInventories[i].pInventory );
			}
		}
	}

#ifdef CLIENT_DLL
	IGameEvent *event = gameeventmanager->CreateEvent( "inventory_updated" );
	if ( event )
	{
		gameeventmanager->FireEventClientSide( event );
	}
#endif
}

#ifdef GAME_DLL
//-----------------------------------------------------------------------------
// Purpose: Called when Steam tells us that an inventory item has changed position
//-----------------------------------------------------------------------------
void CInventoryManager::OnItemInventoryPosUpdated( GSItemInventoryPosUpdated_t *pResponse )
{
	VPROF("CInventoryManager::OnItemInventoryPosUpdated");
	ItemLog( "%s ID %d OnItemInventoryPosUpdated, item index = %I64d\n", IsServerDll() ? "Server" : "Client", pResponse->m_SteamID.GetAccountID(), pResponse->m_ulItemID );
	UpdateInventoryPos( pResponse->m_SteamID, pResponse->m_ulItemID );
}

//-----------------------------------------------------------------------------
// Purpose: Called when Steam tells us that a new item has been created
//-----------------------------------------------------------------------------
void CInventoryManager::OnNewItem( GSNewItemRequestResponse_t *pResponse )
{
	VPROF("CInventoryManager::OnNewItem");
	ItemLog( "%s ID %d OnNewItem, item index = %I64d\n", IsServerDll() ? "Server" : "Client", pResponse->m_SteamID.GetAccountID(), pResponse->m_ulItemID );
	UpdateInventoryPos( pResponse->m_SteamID, pResponse->m_ulItemID );
}

//-----------------------------------------------------------------------------
// Purpose: Called when Steam tells us that a new item has been created
//-----------------------------------------------------------------------------
void CInventoryManager::OnItemGranted( GSGrantItemToUser_t *pResponse )
{
	VPROF("CInventoryManager::OnItemGranted");
	ItemLog( "%s ID %d OnNewItem, item index = %I64d\n", IsServerDll() ? "Server" : "Client", pResponse->m_SteamID.GetAccountID(), pResponse->m_ulItemIDPermanent );
	UpdateInventoryPos( pResponse->m_SteamID, pResponse->m_ulItemIDPermanent );
}

//-----------------------------------------------------------------------------
// Purpose: Called when Steam tells us that a player has lost an inventory item
//-----------------------------------------------------------------------------
void CInventoryManager::OnItemDeleted( GSItemDeleted_t *pResponse )
{
	VPROF("CInventoryManager::OnItemDeleted");
	ItemLog( "%s ID %d OnItemDeleted, item index = %I64d\n", IsServerDll() ? "Server" : "Client", pResponse->m_SteamID.GetAccountID(), pResponse->m_ulItemID );
	UpdateDeletedItem( pResponse->m_SteamID, pResponse->m_ulItemID );
}
#endif // GAME_DLL

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Called when we receive a response to our request to change the inventory position of an item
//-----------------------------------------------------------------------------
void CInventoryManager::OnUpdateInventoryPosResponse( UpdateInventoryPosResponse_t *pResponse )
{
	VPROF("CInventoryManager::OnUpdateInventoryPosResponse");
	ItemLog( "%s OnUpdateInventoryPosResponse, result = %lu\n", IsServerDll() ? "Server" : "Client", pResponse->m_eResult );

	if ( pResponse->m_eResult == k_EItemRequestResultOK )
	{
		CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
		UpdateInventoryPos( steamID, pResponse->m_ulItemID );

		if ( m_PendingPositionUpdates.Count() > 0 )
		{
			for ( int i = m_PendingPositionUpdates.Count() - 1; i >= 0; i-- )
			{
				if ( m_PendingPositionUpdates[ i ]->m_ulItemID == pResponse->m_ulItemID )
				{
					uint32 iNumAttribs;
					uint32 iItemDefinitionIndex;
					uint32 iEntityLevel;
					int32 iEntityQuality;
					uint32 iInventoryPosition;
					uint32 iQuantity;

					// confirm the item was moved into the desired position, so we remove the correct position update
					if ( SteamUserItems()->GetItemByID( pResponse->m_ulItemID,
						&iItemDefinitionIndex,
						&iEntityLevel,
						&iEntityQuality,
						&iInventoryPosition,
						&iQuantity,
						&iNumAttribs ) )
					{
						if ( m_PendingPositionUpdates[ i ]->m_unNewInventoryPos == iInventoryPosition )
						{
							m_PendingPositionUpdates.Remove( i );
						}				
					}
				}
			}

			if ( m_PendingPositionUpdates.Count() <= 0 )
			{
				OnFinishedPositionUpdates();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Called when we receive a response to our request to drop an item
//-----------------------------------------------------------------------------
void CInventoryManager::OnDeleteItemResponse( DeleteItemResponse_t *pResponse )
{
	VPROF("CInventoryManager::OnDeleteItemResponse");
	ItemLog( "%s OnDeleteItemResponse, result = %lu\n", IsServerDll() ? "Server" : "Client", pResponse->m_eResult );
	if ( pResponse->m_eResult == k_EItemRequestResultOK )
	{
		CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
		UpdateDeletedItem( steamID, pResponse->m_ulItemID );
	}

#ifdef CLIENT_DLL
	m_iPredictedDiscards--;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Called when Steam tells us that the local player has been given an item
//-----------------------------------------------------------------------------
void CInventoryManager::OnItemGranted( ItemGranted_t *pResponse )
{
	VPROF("CInventoryManager::OnItemGranted");
	ItemLog( "%s OnItemGranted, item ID = %lu\n", IsServerDll() ? "Server" : "Client", pResponse->m_ulItemID );
	CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
	UpdateInventoryPos( steamID, pResponse->m_ulItemID );
	OnNewItemFound( pResponse );
}

#endif // CLIENT_DLL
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
void CInventoryManager::DeleteItem( globalindex_t iGlobalIndex )
{
	SteamUserItems()->DeleteItem( iGlobalIndex );

	// Keep track of how many items we've discarded, but haven't received responses for.
	m_iPredictedDiscards++;
}
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
uint32 CInventoryManager::GetBackendPositionFor( int iBag, int iSlot )
{
	uint32 iPos = iSlot | (iBag << 16);
	return iPos;
}

int CInventoryManager::ExtractBagFromBackendPosition( uint32 iBackendPosition )
{
	int iHighbits = iBackendPosition >> 16;
	return iHighbits;
}

int CInventoryManager::ExtractBagSlotFromBackendPosition( uint32 iBackendPosition )
{
	int iLowbits = iBackendPosition & 0xFFFF;
	return iLowbits;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBagInventory *CInventoryManager::GetBagForPlayer( CSteamID &playerID, inventory_bags_t iBag )
{
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		if ( m_pInventories[i].pInventory->GetOwner() != playerID )
			continue;

		CBagInventory *pBagInv = assert_cast<CBagInventory*>( m_pInventories[i].pInventory );
		if ( pBagInv->GetBag() == iBag )
			return pBagInv;
	}

	return NULL;
}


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

	InventoryManager()->DeregisterInventory( this );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::RequestInventory( CSteamID pSteamID )
{
	m_OwnerID = pSteamID; 

	if ( SteamUserItems() )
	{
		m_iPendingRequests++;

#ifdef CLIENT_DLL
		SteamUserItems()->LoadItems();
#else
		SteamUserItems()->LoadItems( m_OwnerID );
#endif
		InventoryManager()->ItemLog( "%s CPlayerInventory::RequestInventory %d.\n", IsServerDll() ? "Server" : "Client", pSteamID.GetAccountID() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::InventoryReceived( EItemRequestResult eResult, int iItems )
{
	m_iPendingRequests--;

	InventoryManager()->ItemLog( "%s CPlayerInventory::InventoryReceived result = %d iItems = %d.\n", IsServerDll() ? "Server" : "Client", eResult, iItems );

	if ( eResult == k_EItemRequestResultOK )
	{
		m_bGotItemsFromSteam = true;

		// Clear our old inventory
		m_aInventoryItems.Purge();

		// Read each of our items into the inventory
		for ( int iSteamItem = 0; iSteamItem < iItems; iSteamItem++ )
		{
			CScriptCreatedItem newItem;
			if ( FilloutItemFromBackend( &newItem, 0, iSteamItem ) )
			{
				InventoryManager()->ItemLog( "%s CPlayerInventory::InventoryReceived steamID = %d itemindex = %I64d (%s) added to inventory\n", IsServerDll() ? "Server" : "Client", m_OwnerID.GetAccountID(), newItem.GetGlobalIndex(), newItem.GetItemNameAscii() );
				int iIdx = m_aInventoryItems.Insert( newItem );
				ItemHasBeenUpdated( &m_aInventoryItems[iIdx] );
			}
		}

#ifdef _DEBUG
		if ( item_inventory_debug.GetBool() )
		{
			DumpInventoryToConsole( true );
		}
#endif
		DumpInventoryToItemLog( true );
	}
	else
	{
#ifdef CLIENT_DLL
		Warning("(CLIENT) LoadItems returned FAILCODE of %d. \n", eResult );
#else
		Warning("(SERVER) LoadItems on Account %d returned FAILCODE of %d. \n", m_OwnerID.GetAccountID(), eResult );
#endif
	}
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
	}

	int iCount = m_aInventoryItems.Count();
	Msg("   Num items: %d\n", iCount );
	for ( int i = 0; i < iCount; i++ )
	{
		char tempstr[1024];
		g_pVGuiLocalize->ConvertUnicodeToANSI( m_aInventoryItems[i].GetItemName(), tempstr, sizeof(tempstr) );
		Msg("      %s (ID %I64d)\n", tempstr, m_aInventoryItems[i].GetGlobalIndex() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::DumpInventoryToItemLog( bool bRoot )
{
	if ( bRoot )
	{
#ifdef CLIENT_DLL
		InventoryManager()->ItemLog("(CLIENT) Inventory:\n");
#else
		InventoryManager()->ItemLog("(SERVER) Inventory for account (%d):\n", m_OwnerID.GetAccountID() );
#endif
	}

	int iCount = m_aInventoryItems.Count();
	InventoryManager()->ItemLog("   Num items: %d\n", iCount );
	for ( int i = 0; i < iCount; i++ )
	{
		char tempstr[1024];
		g_pVGuiLocalize->ConvertUnicodeToANSI( m_aInventoryItems[i].GetItemName(), tempstr, sizeof(tempstr) );
		InventoryManager()->ItemLog("      %s (ID %I64d)\n", tempstr, m_aInventoryItems[i].GetGlobalIndex() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::DumpItemToConsole( globalindex_t iIndex )
{
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		CScriptCreatedItem	*pItem = m_pInventories[i].pInventory->GetInventoryItemByGlobalIndex( iIndex );
		if ( pItem )
		{
			char tempstr[1024];
			g_pVGuiLocalize->ConvertUnicodeToANSI( pItem->GetItemName(), tempstr, sizeof(tempstr) );
			Msg(" %s (ID %I64d)\n", tempstr, iIndex );
			Msg(" defindex=%lu\n", pItem->GetItemIndex() );
			for ( int a = 0; a < pItem->GetNumAttributes(); a++ )
			{
				CScriptCreatedAttribute *pAttribute = pItem->GetAttribute( a );
				if ( !pAttribute )
					continue;

				
				attribute_scriptfile_data *pStaticData = pAttribute->GetStaticData();

				Msg("   Attribute[%d] defindex=%lu value=%f name=%s\n", a, pAttribute->GetAttribIndex(), pAttribute->GetValue(), pStaticData->m_pszAffixText );
			}
			return;
		}
	}
	Msg( "Item not found\n" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::UpdateItemInInventory( globalindex_t iGlobalIndex )
{
	bool bChanged = false;

	CScriptCreatedItem *pItem = GetInventoryItemByGlobalIndex( iGlobalIndex );
	if ( pItem )
	{
		InventoryManager()->ItemLog( "%s CPlayerInventory::UpdateItemInInventory steamID = %d itemindex = %I64d already exists, so updating its details\n", IsServerDll() ? "Server" : "Client", m_OwnerID.GetAccountID(), iGlobalIndex );
		if ( FilloutItemFromBackend( pItem, iGlobalIndex ) )
		{
			ItemHasBeenUpdated( pItem );
			ResortInventory();
			bChanged = true;
		}
	}
	else
	{
		InventoryManager()->ItemLog( "%s CPlayerInventory::UpdateItemInInventory steamID = %d itemindex = %I64d doesn't exist, so adding it to the list\n", IsServerDll() ? "Server" : "Client", m_OwnerID.GetAccountID(), iGlobalIndex );
		// The item isn't in this inventory right now. But it may need to be 
		// after the update, so try adding it and see if the inventory wants it.
		CScriptCreatedItem newItem;
		if ( FilloutItemFromBackend( &newItem, iGlobalIndex ) )
		{
			int iIdx = m_aInventoryItems.Insert( newItem );
			InventoryManager()->ItemLog( "   inserted\n" );
			ItemHasBeenUpdated( &m_aInventoryItems[iIdx] );
			bChanged = true;
		}
	}

#ifdef _DEBUG
	if ( bChanged )
	{
		if ( item_inventory_debug.GetBool() )
		{
			DumpInventoryToConsole( true );
		}
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::RemoveItem( globalindex_t iGlobalIndex )
{
	int iIndex;
	CScriptCreatedItem *pItem = GetInventoryItemByGlobalIndex( iGlobalIndex, &iIndex );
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

inline float round( float f )
{
	return (float)( (int)( f + 0.5 ) );
}

//-----------------------------------------------------------------------------
// Purpose: Get the steam backend data for an item and fill our the specified game-side data from it
//			NOTE: Takes 1 of two parameters:
//				if iGlobalIndex is specified, it loads the item by index.
//				Otherwise, if iItemIndex is specified it loads the item in that index of the inventory
//-----------------------------------------------------------------------------
bool CPlayerInventory::FilloutItemFromBackend( CScriptCreatedItem *pItem, globalindex_t iGlobalIndex, int iItemIndex )
{
	uint32 iNumAttribs;
	uint32 iItemDefinitionIndex;
	uint32 iEntityLevel;
	int32 iEntityQuality;
	uint32 iInventoryPosition;
	uint32 iQuantity;
	CSteamID idOwner;

	bool bSuccess = false;

	if ( iGlobalIndex > 0 )
	{
		bSuccess = SteamUserItems()->GetItemByID( iGlobalIndex,
#ifndef CLIENT_DLL
			&idOwner,
#endif
			&iItemDefinitionIndex,
			&iEntityLevel,
			&iEntityQuality,
			&iInventoryPosition,
			&iQuantity,
			&iNumAttribs );
	}
	else
	{
#ifdef CLIENT_DLL
		bSuccess = SteamUserItems()->GetItemIterative( iItemIndex, 
			&iGlobalIndex,
			&iItemDefinitionIndex,
			&iEntityLevel,
			&iEntityQuality,
			&iInventoryPosition,
			&iQuantity,
			&iNumAttribs );
#else
		bSuccess = SteamUserItems()->GetItemIterative( m_OwnerID,
			iItemIndex, 
			&iGlobalIndex,
			&iItemDefinitionIndex,
			&iEntityLevel,
			&iEntityQuality,
			&iInventoryPosition,
			&iQuantity,
			&iNumAttribs );
#endif
	}

	if ( bSuccess )
	{
		// We need to detect the case where items have been updated & moved bags / positions.
		int iOldPos = pItem->GetInventoryPosition();
		bool bWasInThisBag = ItemShouldBeIncluded( iOldPos );

		// Ignore items that this inventory doesn't care about
		if ( !ItemShouldBeIncluded( iInventoryPosition ) )
		{
			// The item has been moved out of this bag. Ensure our derived inventory classes know.
			if ( bWasInThisBag )
			{
				RemoveItem( iGlobalIndex );
			}

			return false;
		}

		pItem->Init( iItemDefinitionIndex, iEntityQuality, iEntityLevel, false );		// TODO: Robin wants this true for his static items
		if ( !pItem->IsValid() )
			return false;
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
				// Some of our games start their first attribute as index "1" in the backend, others as "0". If
				// we're 1 based, we need to subtract 1 from the backend's attribute index to ensure we match.
				if ( ItemSystem()->AttributesAreOneBasedOnBackend() )
				{
					iAttribDefinition--;
				}
				pAttribute->SetAttribIndex( iAttribDefinition );
#ifdef INFESTED_DLL	// round values to two decimal places to match tooltip descriptions
				flAttribValue = round( flAttribValue * 100.0f ) / 100.0f;
#endif
				pAttribute->SetValue( flAttribValue );

				pItem->AddAttribute( pAttribute );
			}
		}

		pItem->UpdateDescription();
	}

	return bSuccess;
}

//-----------------------------------------------------------------------------
// Purpose: Finds the item in our inventory that matches the specified global index
//-----------------------------------------------------------------------------
CScriptCreatedItem *CPlayerInventory::GetInventoryItemByGlobalIndex( globalindex_t iIndex, int *pIndex )
{
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		if ( m_aInventoryItems[i].GetGlobalIndex() == iIndex )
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
CScriptCreatedItem *CPlayerInventory::GetItemByPosition( int iPosition, int *pIndex )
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
int	CPlayerInventory::GetIndexForItem( CScriptCreatedItem *pItem )
{
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		if ( m_aInventoryItems[i].GetGlobalIndex() == pItem->GetGlobalIndex() )
			return i;
	}

	return -1;
}

#if defined(CLIENT_DLL)  // defined (_DEBUG) && 
CON_COMMAND_F( item_deleteall, "WARNING: Removes all of the items in your inventory.", FCVAR_CHEAT )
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
			SteamUserItems()->DeleteItem( pItem->GetGlobalIndex() );
		}
	}

	InventoryManager()->UpdateLocalInventory();
}
#endif


//=======================================================================================================================
// BAG INVENTORY
//=======================================================================================================================
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBagInventory::CBagInventory()
{
	m_iBag = BAG_ALL_ITEMS;
	m_iBagSize = InventoryManager()->GetMaxBackpackSlots();
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CBagInventory::MoveItemToPosition( globalindex_t iGlobalIndex, int iPosition )
{
	CBagInventory *pRootInv = InventoryManager()->GetBagForPlayer( m_OwnerID, BAG_ALL_ITEMS );
	if ( !pRootInv )
		return false;

	// Find the item in our root inventory (we don't know where it's moving from)
	CScriptCreatedItem *pMovingItem = pRootInv->GetInventoryItemByGlobalIndex( iGlobalIndex );
	if ( !pMovingItem )
		return false;

	// Is the item allowed to be in the new position?
	if ( !IsItemAllowedInPosition( pMovingItem, iPosition ) )
		return false;

	// Get the current item in the position
	CScriptCreatedItem *pItemAlreadyInPosition = GetItemByPosition(iPosition);
	if ( pItemAlreadyInPosition )
	{
		// See if that item is allowed to be where our new item is
		int iSwapPosition = pMovingItem->GetInventoryPosition();

		if ( !IsItemAllowedInPosition( pItemAlreadyInPosition, iSwapPosition ) )
		{
			// Try to move the swapped item to the backpack, and abort if that fails
			if ( !MoveItemToBackpack( pItemAlreadyInPosition->GetGlobalIndex() ) )
				return false;
		}
		else
		{
			// Move the swapped item to our current position
			SteamUserItems()->UpdateInventoryPos( pItemAlreadyInPosition->GetGlobalIndex(), iSwapPosition );
			InventoryManager()->OnSentPositionUpdate( new CPendingPositionUpdate( pItemAlreadyInPosition->GetGlobalIndex(), iSwapPosition, pItemAlreadyInPosition->GetItemNameAscii() ) );
		}
	}

	InventoryManager()->ItemLog( "%s CBagInventory::MoveItemToPosition bag %d index = %I64d position = %d.\n", IsServerDll() ? "Server" : "Client", GetBag(), iGlobalIndex, iPosition );
	SteamUserItems()->UpdateInventoryPos( iGlobalIndex, iPosition );
	InventoryManager()->OnSentPositionUpdate( new CPendingPositionUpdate( iGlobalIndex, iPosition, pMovingItem->GetItemNameAscii() ) );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Tries to move the specified item into the player's backpack. If this inventory isn't the
//			backpack, it'll find the matching player's backpack and move it. 
//			FAILS if the backpack is full. Returns false in that case.
//-----------------------------------------------------------------------------
bool CBagInventory::MoveItemToBackpack( globalindex_t iGlobalIndex )
{
	if ( m_iBag != BAG_BACKPACK )
	{
		// We're not the backpack inventory. Find it and tell it to move the item.
		CBagInventory *pBackpackInv = InventoryManager()->GetBagForPlayer( m_OwnerID, BAG_BACKPACK );
		if ( pBackpackInv )
			return pBackpackInv->MoveItemToBackpack( iGlobalIndex );
		return false;
	}

	int iSlot = GetFirstEmptySlot();
	if ( iSlot >= GetBagSize() )
		return false;

	CBagInventory *pRootInv = InventoryManager()->GetBagForPlayer( m_OwnerID, BAG_ALL_ITEMS );
	if ( !pRootInv )
		return false;

	// Find the item in our root inventory (we don't know where it's moving from)
	CScriptCreatedItem *pMovingItem = pRootInv->GetInventoryItemByGlobalIndex( iGlobalIndex );
	if ( !pMovingItem )
		return false;

	// Is the item allowed to be in the new position?
	if ( !IsItemAllowedInPosition( pMovingItem, InventoryManager()->GetBackendPositionFor(BAG_BACKPACK, iSlot) ) )
		return false;

	InventoryManager()->ItemLog( "%s CBagInventory::MoveItemToBackpack bag %d slot %d, index = %I64d position = %d.\n", IsServerDll() ? "Server" : "Client", GetBag(), iSlot, iGlobalIndex, InventoryManager()->GetBackendPositionFor(BAG_BACKPACK, iSlot) );
	SteamUserItems()->UpdateInventoryPos( iGlobalIndex, InventoryManager()->GetBackendPositionFor(BAG_BACKPACK, iSlot) );
	InventoryManager()->OnSentPositionUpdate( new CPendingPositionUpdate( pMovingItem->GetGlobalIndex(), InventoryManager()->GetBackendPositionFor(BAG_BACKPACK, iSlot), pMovingItem->GetItemNameAscii() ) );
	return true;
}

#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBagInventory::InventoryReceived( EItemRequestResult eResult, int iItems )
{
	BaseClass::InventoryReceived( eResult, iItems );

	InventoryManager()->ItemLog( "%s CBagInventory::InventoryReceived.  Bag %d Num items = %d result = %d\n", IsServerDll() ? "Server" : "Client", GetBag(), GetItemCount(), eResult );

	if ( eResult == k_EItemRequestResultOK )
	{
		// Now that we have all our items, validate our loadout positions.
		int iCount = m_aInventoryItems.Count();
		for ( int i = 0; i < iCount; i++ )
		{
			uint32 iPosition = m_aInventoryItems[i].GetInventoryPosition();

			// Waiting to be acknowledged?
			if ( iPosition == BACKEND_POSITION_FOR_NEW_ITEM )
				continue;

			int iBag = InventoryManager()->ExtractBagFromBackendPosition( iPosition );
			int iBagSlot = InventoryManager()->ExtractBagSlotFromBackendPosition( iPosition );

			// Inside the backpack?
			bool bInvalidSlot = false;
			if ( iBag == BAG_BACKPACK )
			{
				if ( iBagSlot < InventoryManager()->GetMaxBackpackSlots() )
					continue;

				bInvalidSlot = true;
			}
			else
			{
#if defined(TF_DLL) || defined(TF_CLIENT_DLL)
				bInvalidSlot = (iBagSlot >= LOADOUT_POSITION_COUNT);
#else
				bInvalidSlot = false;
#endif
				if ( !bInvalidSlot )
				{
					bInvalidSlot = !IsItemAllowedInPosition( &m_aInventoryItems[i], iBagSlot );
				}
			}

			if ( bInvalidSlot )
			{
				Warning("WARNING: Found item in the wrong position. Moving to the backpack.\n" );

#ifdef CLIENT_DLL
#ifndef INFESTED_DLL		// alien swarm doesn't want this behaviour, as multiple invalid items results in all items being moved to the same backpack slot
				// The item is in an invalid slot. Move it back to the backpack.
				if ( !MoveItemToBackpack( m_aInventoryItems[i].GetGlobalIndex() ) )
				{
					// We failed to move it to the backpack, because the player has no room.
					// Force them to "refind" the item, which will make them throw something out.
					SteamUserItems()->UpdateInventoryPos( m_aInventoryItems[i].GetGlobalIndex(), BACKEND_POSITION_FOR_NEW_ITEM );
					InventoryManager()->OnSentPositionUpdate( new CPendingPositionUpdate( m_aInventoryItems[i].GetGlobalIndex(), BACKEND_POSITION_FOR_NEW_ITEM, m_aInventoryItems[i].GetItemNameAscii() ) );
				}
#endif
#endif
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBagInventory::DumpInventoryToConsole( bool bRoot )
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
		Msg("      %s (ID %I64d) at slot %d\n", tempstr, m_aInventoryItems[i].GetGlobalIndex(), InventoryManager()->ExtractBagSlotFromBackendPosition(m_aInventoryItems[i].GetInventoryPosition()) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBagInventory::DumpInventoryToItemLog( bool bRoot )
{
	if ( bRoot )
	{
		InventoryManager()->ItemLog("========================================\n");
#ifdef CLIENT_DLL
		InventoryManager()->ItemLog("(CLIENT) Inventory:\n");
#else
		InventoryManager()->ItemLog("(SERVER) Inventory for account (%d):\n", m_OwnerID.GetAccountID() );
#endif
	}

	InventoryManager()->ItemLog("Bag ID : %d\n", m_iBag );

	int iCount = m_aInventoryItems.Count();
	InventoryManager()->ItemLog("   Num items: %d\n", iCount );
	for ( int i = 0; i < iCount; i++ )
	{
		char tempstr[1024];
		g_pVGuiLocalize->ConvertUnicodeToANSI( m_aInventoryItems[i].GetItemName(), tempstr, sizeof(tempstr) );
		InventoryManager()->ItemLog("      %s (ID %I64d) at slot %d\n", tempstr, m_aInventoryItems[i].GetGlobalIndex(), InventoryManager()->ExtractBagSlotFromBackendPosition(m_aInventoryItems[i].GetInventoryPosition()) );
	}
}

//-----------------------------------------------------------------------------
// Purpose:  Finds the first empty slot in this bag
//-----------------------------------------------------------------------------
uint32 CBagInventory::GetFirstEmptySlot( void )
{
	int iCount = GetBagSize();
	for ( int i = 0 ; i < iCount ; i++ )
	{
		if ( GetItemByPosition( InventoryManager()->GetBackendPositionFor( GetBag(), i ) ) == NULL )
		{
			return i;
		}
	}
	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: Used to reject items on the backend for inclusion into this inventory.
//			Mostly used for division of bags into different in-game inventories.
//-----------------------------------------------------------------------------
bool CBagInventory::ItemShouldBeIncluded( int iItemPosition )
{
	if ( m_iBag )
	{
		int iItemBagPosition = InventoryManager()->ExtractBagFromBackendPosition( iItemPosition );
		if ( iItemBagPosition != m_iBag )
			return false;
	}

	return BaseClass::ItemShouldBeIncluded( iItemPosition );
}

bool CBagInventory::IsItemAllowedInPosition( CScriptCreatedItem *pItem, int iPosition )
{
	int iSlot = InventoryManager()->ExtractBagSlotFromBackendPosition( iPosition );
	if ( iSlot < 0 || iSlot >= GetBagSize() )
		return false;

	return true;
}

//#ifdef _DEBUG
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
	CBaseMultiplayerPlayer *pPlayer = ToBaseMultiplayerPlayer( UTIL_GetCommandClient() ); 
	pPlayer->GetSteamID( &steamID );
#endif
	CBagInventory *pInventory = InventoryManager()->GetBagForPlayer( steamID, (inventory_bags_t)iBag );
	if ( !pInventory )
	{
		Msg("No inventory for bag %d\n", iBag);
		return;
	}

	pInventory->DumpInventoryToConsole( true );
}

#ifdef GAME_DLL
void cc_item_dump( const CCommand &args )
{
	if ( args.ArgC() < 1 )
	{
		Msg( " Usage: item_dump [item global index]\n" );
		return;
	}
	InventoryManager()->DumpItemToConsole( atoi( args[1] ) );
}
ConCommand item_dump( "item_dump", cc_item_dump, "Dumps attributes on specific item ID", 0);


void cc_item_dump_direct( const CCommand &args )
{
	if ( args.ArgC() < 1 )
	{
		Msg( " Usage: item_dump_direct [item global index]\n" );
		return;
	}

	uint32 iNumAttribs;
	uint32 iItemDefinitionIndex;
	uint32 iEntityLevel;
	int32 iEntityQuality;
	uint32 iInventoryPosition;
	uint32 iQuantity;
	CSteamID idOwner;
	uint64 ulItemID = atoi( args[1] );

	bool bSuccess = false;

	bSuccess = SteamUserItems()->GetItemByID( ulItemID,
			&idOwner,
			&iItemDefinitionIndex,
			&iEntityLevel,
			&iEntityQuality,
			&iInventoryPosition,
			&iQuantity,
			&iNumAttribs );

	if ( !bSuccess )
	{
		Msg( "Failed to get item by ID\n" );
	}
	else
	{
		Msg( " Num attribs = %lu  Item definition Index = %lu  level = %lu  quality = %d  inventory position = %lu\n",
			iNumAttribs, iItemDefinitionIndex, iEntityLevel, iEntityQuality, iInventoryPosition );
	}
}
ConCommand item_dump_direct( "item_dump_direct", cc_item_dump_direct, "Dumps item data directly from the Steam API, rather than the game inventories", 0);

#endif

//#endif