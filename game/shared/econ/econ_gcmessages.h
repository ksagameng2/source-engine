//====== Copyright (C), Valve Corporation, All rights reserved. =======
//
// Purpose: This file defines all of our over-the-wire net protocols for the
//			Game Coordinator for the item system.  Note that we never use types
//			with undefined length (like int).  Always use an explicit type 
//			(like int32).
//
//=============================================================================

#ifndef ITEM_GCMESSAGES_H
#define ITEM_GCMESSAGES_H
#ifdef _WIN32
#pragma once
#endif

#pragma pack( push, 1 )


enum EGCItemMsg
{
	k_EMsgGCBase						 = 1000,
	k_EMsgGCSetItemPosition				 = k_EMsgGCBase + 1,
	k_EMsgGCCraft						 = k_EMsgGCBase + 2,
	k_EMsgGCCraftResponse				 = k_EMsgGCBase + 3,
	k_EMsgGCDelete						 = k_EMsgGCBase + 4,
	k_EMsgGCVerifyCacheSubscription		 = k_EMsgGCBase + 5, // sent by gameservers who don't have a cache they expect
	k_EMsgGCNameItem					 = k_EMsgGCBase + 6,
	k_EMsgGCUnlockCrate					 = k_EMsgGCBase + 7, // used by decoder rings to unlock supply crates
	k_EMsgGCUnlockCrateResponse			 = k_EMsgGCBase + 8,
	k_EMsgGCPaintItem					 = k_EMsgGCBase + 9, // used by paint cans to paint items
	k_EMsgGCPaintItemResponse			 = k_EMsgGCBase + 10,
	k_EMsgGCGoldenWrenchBroadcast		 = k_EMsgGCBase + 11, // sent to all users when a Golden Wrench is crafted or deleted
	k_EMsgGCMOTDRequest					 = k_EMsgGCBase + 12, // client is asking for a set of MOTDs
	k_EMsgGCMOTDRequestResponse			 = k_EMsgGCBase + 13,

	k_EMsgGCAddItemToSocket_DEPRECATED				 = k_EMsgGCBase + 14,
	k_EMsgGCAddItemToSocketResponse_DEPRECATED		 = k_EMsgGCBase + 15,
	k_EMsgGCAddSocketToBaseItem_DEPRECATED			 = k_EMsgGCBase + 16,
	k_EMsgGCAddSocketToItem_DEPRECATED				 = k_EMsgGCBase + 17,
	k_EMsgGCAddSocketToItemResponse_DEPRECATED		 = k_EMsgGCBase + 18,

	k_EMsgGCNameBaseItem				 = k_EMsgGCBase + 19,
	k_EMsgGCNameBaseItemResponse		 = k_EMsgGCBase + 20,

	k_EMsgGCRemoveSocketItem_DEPRECATED				 = k_EMsgGCBase + 21,
	k_EMsgGCRemoveSocketItemResponse_DEPRECATED		 = k_EMsgGCBase + 22,

	k_EMsgGCCustomizeItemTexture		 = k_EMsgGCBase + 23,
	k_EMsgGCCustomizeItemTextureResponse = k_EMsgGCBase + 24,
	k_EMsgGCUseItemRequest				 = k_EMsgGCBase + 25,	// client/game server => GC
	k_EMsgGCUseItemResponse				 = k_EMsgGCBase + 26,	// GC => client/game server
	k_EMsgGCGiftedItems					 = k_EMsgGCBase + 27,	// GC => game server
	k_EMsgGCSpawnItem_DEPRECATED		 = k_EMsgGCBase + 28,	// GC => game server
	k_EMsgGCRespawnPostLoadoutChange	 = k_EMsgGCBase + 29,	// client => GC => game server
	k_EMsgGCRemoveItemName				 = k_EMsgGCBase + 30,	// client => GC
	k_EMsgGCRemoveItemPaint				 = k_EMsgGCBase + 31,	// client => GC
	k_EMsgGCGiftWrapItem				 = k_EMsgGCBase + 32,   // client => GC (the player requests an item to be gift wrapped)
	k_EMsgGCGiftWrapItemResponse		 = k_EMsgGCBase + 33,   // GC => client (confirmation that an item was gift wrapped)
	k_EMsgGCDeliverGift					 = k_EMsgGCBase + 34,
	k_EMsgGCDeliverGiftResponseGiver	 = k_EMsgGCBase + 35,
	k_EMsgGCDeliverGiftResponseReceiver	 = k_EMsgGCBase + 36,
	k_EMsgGCUnwrapGiftRequest			 = k_EMsgGCBase + 37,
	k_EMsgGCUnwrapGiftResponse			 = k_EMsgGCBase + 38,
	k_EMsgGCSetItemStyle				 = k_EMsgGCBase + 39,

	k_EMsgGCUsedClaimCodeItem			 = k_EMsgGCBase + 40,
	k_EMsgGCSortItems					 = k_EMsgGCBase + 41,

	k_EMsgGC_RevolvingLootList_DEPRECATED= k_EMsgGCBase + 42, // GC => client, revolving loot list

	k_EMsgGCLookupAccount				 = k_EMsgGCBase + 43, // client is requesting a lookup of an account
	k_EMsgGCLookupAccountResponse		 = k_EMsgGCBase + 44,
	k_EMsgGCLookupAccountName			 = k_EMsgGCBase + 45, // client is requesting a lookup of an account name
	k_EMsgGCLookupAccountNameResponse	 = k_EMsgGCBase + 46,

	//k_EMsgGCStartupCheck				 = k_EMsgGCBase + 47, // GC => client
	//k_EMsgGCStartupCheckResponse		 = k_EMsgGCBase + 48, // client => GC
	k_EMsgGCUpdateItemSchema			 = k_EMsgGCBase + 49, // GC => client
	k_EMsgGCRequestInventoryRefresh		 = k_EMsgGCBase + 50, // client => GC

	k_EMsgGCRemoveCustomTexture			 = k_EMsgGCBase + 51, // client => GC
	k_EMsgGCRemoveCustomTextureResponse	 = k_EMsgGCBase + 52, // GC => client
	k_EMsgGCRemoveMakersMark			 = k_EMsgGCBase + 53, // client => GC
	k_EMsgGCRemoveMakersMarkResponse	 = k_EMsgGCBase + 54, // GC => client
	k_EMsgGCRemoveUniqueCraftIndex		 = k_EMsgGCBase + 55, // client => GC
	k_EMsgGCRemoveUniqueCraftIndexResponse = k_EMsgGCBase + 56, // GC => client

	k_EMsgGCSaxxyBroadcast				 = k_EMsgGCBase + 57, // sent to all users when a Saxxy is deleted

	k_EMsgGCBackpackSortFinished		 = k_EMsgGCBase + 58, // GC => client
	k_EMsgGCAdjustItemEquippedState		 = k_EMsgGCBase + 59, // GC => client
	k_EMsgGCRequestItemSchemaData		 = k_EMsgGCBase + 60, // client => GC  !KLUDGE! Only needed for a few weeks, for game servers that cannot do HTTP.

	// collections
	k_EMsgGCCollectItem					 = k_EMsgGCBase + 61,

	k_EMsgGCItemAcknowledged			 = k_EMsgGCBase + 62, // sent to a dedicated server when a client acknowledges an item

	// item presets
	k_EMsgGCPresets_SelectPresetForClass = k_EMsgGCBase + 63, // client => GC
	k_EMsgGCPresets_SetItemPosition		 = k_EMsgGCBase + 64, // client => GC

	// Abuse reporting
	k_EMsgGC_ReportAbuse				 = k_EMsgGCBase + 65, // client => GC
	k_EMsgGC_ReportAbuseResponse		 = k_EMsgGCBase + 66, // GC => client

	// more item presets
	k_EMsgGCPresets_SelectPresetForClassReply = k_EMsgGCBase + 67, // GC => client

	// item naming broadcast
	k_EMsgGCNameItemNotification		 = k_EMsgGCBase + 68, // GC => client

	// generic broadcast
	k_EMsgGCClientDisplayNotification	 = k_EMsgGCBase + 69, // GC => client

	// trading!
	k_EMsgGCTradingBase =						1500,
	k_EMsgGCTrading_InitiateTradeRequest =		k_EMsgGCTradingBase + 1,	// client A -> GC and then GC -> client B
	k_EMsgGCTrading_InitiateTradeResponse =		k_EMsgGCTradingBase + 2,	// client B -> GC or GC -> client A
	k_EMsgGCTrading_StartSession =				k_EMsgGCTradingBase + 3,	// GC -> client A & B
	k_EMsgGCTrading_SetItem =					k_EMsgGCTradingBase + 4,	// client -> GC
	k_EMsgGCTrading_RemoveItem =				k_EMsgGCTradingBase + 5,	// client -> GC
	k_EMsgGCTrading_UpdateTradeInfo =			k_EMsgGCTradingBase + 6,	// GC -> client A & B in response to SetItem or RemoveItem message
	k_EMsgGCTrading_SetReadiness	=			k_EMsgGCTradingBase + 7,	// client -> GC
	k_EMsgGCTrading_ReadinessResponse	=		k_EMsgGCTradingBase + 8,	// GC -> client A & B
	k_EMsgGCTrading_SessionClosed =				k_EMsgGCTradingBase + 9,	// GC -> client A & B
	k_EMsgGCTrading_CancelSession =				k_EMsgGCTradingBase + 10,	// client -> GC
	k_EMsgGCTrading_TradeChatMsg =				k_EMsgGCTradingBase + 11,	// client -> GC and then GC -> other client
	k_EMsgGCTrading_ConfirmOffer =				k_EMsgGCTradingBase + 12,	// client -> GC
	k_EMsgGCTrading_TradeTypingChatMsg =		k_EMsgGCTradingBase + 13,	// client -> GC and then GC -> other client

	// serverbrowser messages
	k_EMsgGCServerBrowserBase =					1600,
	k_EMsgGCServerBrowser_FavoriteServer =		k_EMsgGCServerBrowserBase + 1,
	k_EMsgGCServerBrowser_BlacklistServer =		k_EMsgGCServerBrowserBase + 2,

	// rentals & previews
	k_EMsgGCServerRentalsBase =					1700,
	k_EMsgGCItemPreviewCheckStatus =			k_EMsgGCServerRentalsBase + 1,
	k_EMsgGCItemPreviewStatusResponse =			k_EMsgGCServerRentalsBase + 2,
	k_EMsgGCItemPreviewRequest =				k_EMsgGCServerRentalsBase + 3,
	k_EMsgGCItemPreviewRequestResponse =		k_EMsgGCServerRentalsBase + 4,
	k_EMsgGCItemPreviewExpire =					k_EMsgGCServerRentalsBase + 5,
	k_EMsgGCItemPreviewExpireNotification =		k_EMsgGCServerRentalsBase + 6,
	k_EMsgGCItemPreviewItemBoughtNotification = k_EMsgGCServerRentalsBase + 7,

	// Development only messages
	k_EMsgGCDEVBase =							2000,
	k_EMsgGCDev_NewItemRequest =				k_EMsgGCDEVBase + 1,
	k_EMsgGCDev_NewItemRequestResponse =		k_EMsgGCDEVBase + 2,
	k_EMsgGCDev_DebugRollLootRequest =			k_EMsgGCDEVBase + 3,

	// Microtransaction messages
	k_EMsgGCStorePurchaseBase =						2500,
	k_EMsgGCStoreGetUserData =						k_EMsgGCStorePurchaseBase,			// Gets the current price sheet from the GC
	k_EMsgGCStoreGetUserDataResponse =				k_EMsgGCStorePurchaseBase + 1,		// Response
	k_EMsgGCStorePurchaseInit_DEPRECATED =			k_EMsgGCStorePurchaseBase + 2,		// Initiate a purchase (old pre-protobuff format -- deprecated!)
	k_EMsgGCStorePurchaseInitResponse_DEPRECATED =	k_EMsgGCStorePurchaseBase + 3,		// Response
	k_EMsgGCStorePurchaseFinalize =					k_EMsgGCStorePurchaseBase + 4,		// Finalize a purchase
	k_EMsgGCStorePurchaseFinalizeResponse =			k_EMsgGCStorePurchaseBase + 5,		// Response
	k_EMsgGCStorePurchaseCancel =					k_EMsgGCStorePurchaseBase + 6,		// Cancel a purchase
	k_EMsgGCStorePurchaseCancelResponse =			k_EMsgGCStorePurchaseBase + 7,		// Response
	k_EMsgGCStorePurchaseQueryTxn =					k_EMsgGCStorePurchaseBase + 8,		// Query the status of a transaction
	k_EMsgGCStorePurchaseQueryTxnResponse =			k_EMsgGCStorePurchaseBase + 9,		// Response
	k_EMsgGCStorePurchaseInit =						k_EMsgGCStorePurchaseBase + 10,		// Initiate a purchase
	k_EMsgGCStorePurchaseInitResponse =				k_EMsgGCStorePurchaseBase + 11,		// Response

	// Community map messages
	k_EMsgGCCommunityMapBase =					2600,
	k_EMsgGCCommunityMapSubscribe				= k_EMsgGCCommunityMapBase + 1,
	k_EMsgGCCommunityMapSubscribeResponse		= k_EMsgGCCommunityMapBase + 2,
	k_EMsgGCCommunityMapUnsubscribe				= k_EMsgGCCommunityMapBase + 3,	
	k_EMsgGCCommunityMapUnsubscribeResponse		= k_EMsgGCCommunityMapBase + 4,
	k_EMsgGCCommunityMapVote					= k_EMsgGCCommunityMapBase + 5,	
	k_EMsgGCCommunityMapFollowAuthor			= k_EMsgGCCommunityMapBase + 6,
	k_EMsgGCCommunityMapStopFollowingAuthor		= k_EMsgGCCommunityMapBase + 7,	
	k_EMsgGCCommunityMapIsFollowingAuthor		= k_EMsgGCCommunityMapBase + 8,	
	k_EMsgGCCommunityMapIsFollowingAuthorResponse = k_EMsgGCCommunityMapBase + 9,
	k_EMsgGCCommunityMapUserVoteSummary			= k_EMsgGCCommunityMapBase + 10,
	k_EMsgGCCommunityMapUserVoteSummaryResponse = k_EMsgGCCommunityMapBase + 11,
	k_EMsgGCCommunityMapAddQueueHistoryEntry	= k_EMsgGCCommunityMapBase + 12,
	k_EMsgGCCommunityGetQueueHistory			= k_EMsgGCCommunityMapBase + 13,
	k_EMsgGCCommunityGetQueueHistoryResponse	= k_EMsgGCCommunityMapBase + 14,
	k_EMsgGCCommunityMapItemVoteSummary			= k_EMsgGCCommunityMapBase + 15,
	k_EMsgGCCommunityMapItemVoteSummaryResponse = k_EMsgGCCommunityMapBase + 16,

	// Playtest demos messages
	k_EMsgGCPlaytestBase =									2700,
	k_EMsgGCPlaytestReportDemo								= k_EMsgGCPlaytestBase + 1,
	k_EMsgGCPlaytestRetrieveDemoHandles						= k_EMsgGCPlaytestBase + 2,
	k_EMsgGCPlaytestRetrieveDemoHandlesResponse				= k_EMsgGCPlaytestBase + 3,
	k_EMsgGCPlaytestRemoveDemo								= k_EMsgGCPlaytestBase + 4,
	k_EMsgGCPlaytestMarkDemoForDelete						= k_EMsgGCPlaytestBase + 5,
	k_EMsgGCPlaytestRetrieveMarkedForDeleteDemos			= k_EMsgGCPlaytestBase + 6,
	k_EMsgGCPlaytestRetrieveMarkedForDeleteDemosResponse	= k_EMsgGCPlaytestBase + 7,
	k_EMsgGCPlaytestMarkDemoNotNew							= k_EMsgGCPlaytestBase + 8,
	k_EMsgGCPlaytestRetrieveNewDemoCount					= k_EMsgGCPlaytestBase + 9,
	k_EMsgGCPlaytestRetrieveNewDemoCountResponse			= k_EMsgGCPlaytestBase + 10,
	k_EMsgGCPlaytestRetrieveDemoPlayersForMap				= k_EMsgGCPlaytestBase + 11,
	k_EMsgGCPlaytestRetrieveDemoPlayersForMapResponse		= k_EMsgGCPlaytestBase + 12,
	k_EMsgGCPlaytestReportDemoSession						= k_EMsgGCPlaytestBase + 13,
	k_EMsgGCPlaytestTestMessage								= k_EMsgGCPlaytestBase + 14,

	// Game specific messages start at 5000 and GCGameBase messages start at 3000
	// So all these must be < 3000
};

enum EGCMsgResponse
{
	k_EGCMsgResponseOK = 0,				// Request succeeded
	k_EGCMsgResponseDenied = 1,			// Request denied
	k_EGCMsgResponseServerError = 2,	// Request failed due to a temporary server error
	k_EGCMsgResponseTimeout = 3,		// Request timed out
	k_EGCMsgResponseInvalid = 4,		// Request was corrupt
	k_EGCMsgResponseNoMatch = 5,		// No item definition matched the request
	k_EGCMsgResponseUnknownError = 6,	// Request failed with an unknown error
	k_EGCMsgResponseNotLoggedOn = 7,	// Client not logged on to steam
	k_EGCMsgFailedToCreate = 8,			// Failed to create whatever object the GC was asked to create

	// Keep this as last.
	MSG_RESPONSE_COUNT,
	
	k_EGCMsgResponseForceSizeInt = 0x7FFFFFFF
};

// generic zero-length message struct
struct MsgGCEmpty_t
{

};

// k_EMsgGCSetItemPosition 
struct MsgGCSetItemPosition_t
{
	uint64 m_unItemID;
	uint32 m_unNewPosition;
};

// k_EMsgGCCraft
struct MsgGCCraft_t
{
	int16	m_nRecipeDefIndex;
	uint16	m_nItemCount;
	// list of m_nItemCount uint64 item IDs
};

// k_EMsgGCDelete
struct MsgGCDelete_t
{
	uint64 m_unItemID;
};

// k_EMsgGCDev_NewItemRequest
struct MsgGCDev_NewItemRequest_t
{
	CSteamID	m_Receiver;
};

// k_EMsgGCCraftResponse
struct MsgGCStandardResponse_t
{
	int16			m_nResponseIndex;
	uint32	m_eResponse;
};

// k_EMsgGCVerifyCacheSubscription
struct MsgGCVerifyCacheSubscription_t
{
	uint64 m_ulSteamID;
};

// k_EMsgGCNameItem
struct MsgGCNameItem_t
{
	uint64 m_unToolItemID;		// the Nametag item
	uint64 m_unSubjectItemID;	// the item to be renamed
	bool m_bDescription;
	// Varchar: Item name
};

// k_EMsgGCNameBaseItem
struct MsgGCNameBaseItem_t
{
	uint64 m_unToolItemID;				// the Nametag item
	uint32 m_unBaseItemDefinitionID;	// the base item definition to be renamed
	bool m_bDescription;
	// Varchar: Item name
};

// k_EMsgGCUnlockCrate
struct MsgGCUnlockCrate_t
{
	uint64 m_unToolItemID;		// the crate key
	uint64 m_unSubjectItemID;	// the crate to be decoded
};

// k_EMsgGCPaintItem
struct MsgGCPaintItem_t
{
	uint64 m_unToolItemID;		// the Paint Can item
	uint64 m_unSubjectItemID;	// the item to be painted
};

// k_EMsgGCGiftWrapItem
struct MsgGCGiftWrapItem_t
{
	uint64 m_unToolItemID;		// the Gift Wrap item
	uint64 m_unSubjectItemID;	// the item to be wrapped
};

// k_EMsgGCDeliverGift
struct MsgGCDeliverGift_t
{
	uint64 m_unGiftID;
	uint64 m_ulGiverSteamID;
	uint64 m_ulTargetSteamID;
};

// k_EMsgGCUnwrapGiftRequest
struct MsgGCUnwrapGiftRequest_t
{
	uint64 m_unItemID;
};

// k_EMsgGCMOTDRequest
struct MsgGCMOTDRequest_t
{
	RTime32		m_nLastMOTDRequest;	// Time at which the client last asked for MOTDs. GC will send back all MOTDs posted since.
	int16	m_eLanguage;
};

// k_EMsgGCMOTDRequestResponse
struct MsgGCMOTDRequestResponse_t
{
	int16		m_nEntries;
};

// k_EMsgGCAddItemToSocket_DEPRECATED
struct MsgGCAddItemToSocket_DEPRECATED_t
{
	uint64 m_unToolItemID;		// the socket item
	uint64 m_unSubjectItemID;	// the item with the socket
};

// k_EMsgGCAddSocketToBaseItem_DEPRECATED
struct MsgGCAddSocketToBaseItem_DEPRECATED_t
{
	uint64 m_unToolItemID;				// the tool
	uint32 m_unBaseItemDefinitionID;	// the base item definition
};

// k_EMsgGCAddSocketToItem_DEPRECATED
struct MsgGCAddSocketToItem_DEPRECATED_t
{
	uint64 m_unToolItemID;		// the tool
	uint64 m_unSubjectItemID;	// the item to add the socket to
};

// k_EMsgGCRemoveSocketItem_DEPRECATED
struct MsgGCRemoveSocketItem_DEPRECATED_t
{
	uint64 m_unToolItemID;		// the tool
	uint64 m_unSubjectItemID;	// the item to remove the socketed item from
};

// k_EMsgGCCustomizeItemTexture
struct MsgGCCustomizeItemTexture_t
{
	uint64 m_unToolItemID;		// the tool
	uint64 m_unSubjectItemID;	// the item wants the texture
	uint64 m_unImageUGCHandle;	// cloud ID of image file (UGCHandle_t)
};

// k_EMsgGCSetItemStyle
struct MsgGCSetItemStyle_t
{
	uint64 m_unItemID;
	uint8 m_iStyle;
};

// k_EMsgGCCollectItem
struct MsgGCCollectItem_t
{
	uint64 m_unToolItemID;		// the collection being used
	uint64 m_unSubjectItemID;	// the item to be collected
};

// k_EMsgGCItemPreviewCheckStatus
struct MsgGCCheckItemPreviewStatus_t
{
	uint32 m_unItemDefIndex;
};

// k_EMsgGCItemPreviewCheckStatusResponse
struct MsgGCItemPreviewCheckStatusResponse_t
{
	uint32 m_unItemDefIndex;
	uint32 m_eResponse;
	RTime32 m_timePreviewTime;
};

// k_EMsgGCItemPreviewRequest
struct MsgGCItemPreviewRequest_t
{
	uint32 m_unItemDefIndex;
};

// k_EMsgGCItemPreviewRequestResponse
struct MsgGCItemPreviewRequestResponse_t
{
	uint32 m_unItemDefIndex;
	uint32	m_eResponse;
};

// k_EMsgGCItemPreviewExpire
struct MsgGCItemPreviewExpire_t
{

};

// k_EMsgGCItemPreviewExpireNotification
struct MsgGCItemPreviewExpireNotification_t
{
	uint32 m_unItemDefIndex;
};

// k_EMsgGCItemPreviewItemBoughtNotification
struct MsgGCItemPreviewItemBoughtNotification_t
{
	uint32 m_unItemDefIndex;
};

//-----------------------------------------------------------------------------

// k_EMsgGCUseItemRequest
struct MsgGCUseItemRequest_Deprecated_t
{
	uint64 m_unItemID;
	uint64 m_ulTargetSteamID;
};

// k_EMsgGCUseItemResponse
enum EGCMsgUseItemResponse
{
	k_EGCMsgUseItemResponse_ItemUsed				 = 0,
	k_EGCMsgUseItemResponse_GiftNoOtherPlayers		 = 1,
	k_EGCMsgUseItemResponse_ServerError				 = 2,
	k_EGCMsgUseItemResponse_MiniGameAlreadyStarted	 = 3,
	k_EGCMsgUseItemResponse_ItemUsed_ItemsGranted	 = 4,
	k_EGCMsgUseItemResponse_ForceSizeInt			 = 0x7FFFFFFF
};

// k_EMsgGCUseItemResponse
struct MsgGCUseItemResponse_t
{
	uint32 m_eResponse;
};

// k_EMsgGCGiftedItems
struct MsgGCGiftedItems_t
{
	uint64 m_ulGifterSteamID;
	bool m_bRandomPerson;
	uint8 m_unNumGiftRecipients;
	// other data dynamically added:
	// steam ids of all the recipients
};

// k_EMsgGCSpawnItem
struct MsgGCSpawnItem_t
{
	uint64 m_ulInitiatorSteamID;
	uint32 m_unItemDefinitionID;
	// other data dynamically added:
	// string of initiator name
};

// k_EMsgGCRespawnPostLoadoutChange
struct MsgGCRespawnPostLoadoutChange_t
{
	uint64 m_ulInitiatorSteamID;
};

// k_EMsgGCRemoveItemName
struct MsgGCRemoveItemName_t
{
	uint64 m_unItemID;
	bool m_bDescription;
};

// k_EMsgGCRemoveItemPaint
struct MsgGCRemoveItemPaint_t
{
	uint64 m_unItemID;
};

// MsgGCRemoveItemCustomTexture_t
struct MsgGCRemoveItemCustomTexture_t
{
	uint64 m_unItemID;
};

// MsgGCRemoveItemMakersMark_t
struct MsgGCRemoveItemMakersMark_t
{
	uint64 m_unItemID;
};

// MsgGCRemoveItemUniqueCraftIndex_t
struct MsgGCRemoveItemUniqueCraftIndex_t
{
	uint64 m_unItemID;
};

//-----------------------------------------------------------------------------
// Trading

// k_EMsgGCTrading_InitiateTradeRequest
struct MsgGCTrading_InitiateTradeRequest_t
{
	uint32 m_unTradeRequestID;
	uint64 m_ulOtherSteamID;
	// @note player A's name as string when sent to party B
};

enum EGCMsgInitiateTradeResponse
{
	k_EGCMsgInitiateTradeResponse_Accepted				  = 0,
	k_EGCMsgInitiateTradeResponse_Declined				  = 1,
	k_EGCMsgInitiateTradeResponse_VAC_Banned_Initiator	  = 2,
	k_EGCMsgInitiateTradeResponse_VAC_Banned_Target		  = 3,
	k_EGCMsgInitiateTradeResponse_Target_Already_Trading  = 4,
	k_EGCMsgInitiateTradeResponse_Disabled				  = 5,
	k_EGCMsgInitiateTradeResponse_NotLoggedIn			  = 6,
	k_EGCMsgInitiateTradeResponse_Cancel				  = 7,
	k_EGCMsgInitiateTradeResponse_TooSoon				  = 8,
	k_EGCMsgInitiateTradeResponse_TooSoonPenalty		  = 9,
	k_EGCMsgInitiateTradeResponse_Trade_Banned_Initiator  = 10,
	k_EGCMsgInitiateTradeResponse_Trade_Banned_Target	  = 11,
	k_EGCMsgInitiateTradeResponse_Free_Account_Initiator_DEPRECATED  = 12,			// free accounts can initiate trades now
	k_EGCMsgInitiateTradeResponse_Shared_Account_Initiator= 13,
	k_EGCMsgInitiateTradeResponse_Service_Unavailable	  = 14,

	k_EGCMsgInitiateTradeResponse_Count,
	k_EGCMsgInitiateTradeResponse_ForceSizeInt			  = 0x7FFFFFFF
};

// k_EMsgGCTrading_InitiateTradeResponse
struct MsgGCTrading_InitiateTradeResponse_t
{
	uint32	m_eResponse;
	uint32 m_unTradeRequestID;
};

// k_EMsgGCTrading_StartSession
struct MsgGCTrading_StartSession_t
{
	uint32 m_unSessionVersion;
	uint64 m_ulSteamIDPartyA;
	uint64 m_ulSteamIDPartyB;
	// @note strings from player names will be added to the message
};

// k_EMsgGCTrading_SetItem
struct MsgGCTrading_SetItem_t
{
	bool m_bShowcase;
	uint64 m_unItemID;
	uint8 m_unPosition;
};

// k_EMsgGCTrading_RemoveItem
struct MsgGCTrading_RemoveItem_t
{
	uint64 m_unItemID;
};

// k_EMsgGCTrading_UpdateTradeInfo
struct MsgGCTrading_UpdateTradeInfo_t
{
	uint32 m_unSessionVersion;
	uint8 m_unNumItemsPartyA;
	uint8 m_unNumItemsPartyB;
	uint8 m_unNumShowcaseItemsPartyA;
	uint8 m_unNumShowcaseItemsPartyB;
	// @note 4 lists of item ids in the order above
};

// k_EMsgGCTrading_SetReadiness
struct MsgGCTrading_SetReadiness_t
{
	uint32 m_unSessionVersion;
	bool m_bReady;
};

// k_EMsgGCTrading_ConfirmOffer
struct MsgGCTrading_ConfirmOffer_t
{
	uint32 m_unConfirmedSessionVersion;
};

// k_EMsgGCTrading_ReadinessResponse
struct MsgGCTrading_ReadinessResponse_t
{
	uint32 m_unSessionVersion;
	bool m_bIsReadyPartyA;
	bool m_bIsReadyPartyB;
	bool m_bConfirmedByPartyA;
	bool m_bConfirmedByPartyB;
};

enum EGCMsgSessionClosed
{
	k_EGCMsgSessionClosed_ItemsTraded	  = 0,
	k_EGCMsgSessionClosed_Canceled		  = 1,
	k_EGCMsgSessionClosed_Error			  = 2,
	k_EGCMsgSessionClosed_DoesNotOwnItems = 3,
	k_EGCMsgSessionClosed_UntradableItems = 4,
	k_EGCMsgSessionClosed_NoItems		  = 5,
	k_EGCMsgSessionClosed_Disabled		  = 6,
	k_EGCMsgSessionClosed_ForceSizeInt	  = 0x7FFFFFFF
};

// k_EMsgGCTrading_SessionClosed
struct MsgGCTrading_SessionClosed_t
{
	uint32 m_eReason;
};

// k_EMsgGCTrading_CancelSession
struct MsgGCTrading_CancelSession_t
{
};

// k_EMsgGCTrading_TradeChatMsg
struct MsgGCTrading_TradeChatMsg_t
{
	// char* variable length chat message, up to 128 characters
};

// k_EMsgGCTrading_TradeTypingChatMsg
struct MsgGCTrading_TradeTypingChatMsg_t
{
	// empty
};

// k_EMsgGCUsedClaimCodeItem
struct MsgGCUsedClaimCodeItem_t
{
	// string of URL
};

//-----------------------------------------------------------------------------
// ServerBrowser messages

enum EGCMsgServerBrowser
{
	k_EGCMsgServerBrowser_FromServerBrowser = 0,
	k_EGCMsgServerBrowser_FromAutoAskDialog = 1,
};

// k_EMsgGCServerBrowser_FavoriteServer
// k_EMsgGCServerBrowser_BlacklistServer
struct MsgGCServerBrowser_Server_t
{
	uint32 m_unIP;
	int m_usPort;
	uint8 m_ubSource;		// 0=serverbrowser, 1=auto-ask dialog
};

//-----------------------------------------------------------------------------
// Public facing loot lists.

// k_EMsgGC_RevolvingLootList
struct MsgGC_RevolvingLootList_t
{
	uint8		m_usListID; // Id of this list.
	// Var Data:
	// Serialized Lootlist KV
};

//-----------------------------------------------------------------------------
// Microtransactions

// k_EMsgGCStorePurchaseFinalize
struct MsgGCStorePurchaseFinalize_t
{
	uint64		m_ulTxnID;					// Transaction ID for the the transaction
};

//k_EMsgGCStorePurchaseFinalizeResponse
struct MsgGCStorePurchaseFinalizeResponse_t
{
	int16			m_eResult;				// Result of the operation
	uint32		m_cItemIDs;					// Number of items contained in the purchase
	// Var Data:
	// If successful, list of m_cItemIDs uint64's
	// that represent the purchased items
};

//k_EMsgGCStorePurchaseCancel
struct MsgGCStorePurchaseCancel_t
{
	uint64		m_ulTxnID;					// Transaction ID for the the transaction
};

//k_EMsgGCStorePurchaseCancelResponse
struct MsgGCStorePurchaseCancelResponse_t
{
	int16	m_eResult;				// Result of the operation
};

//k_EMsgGCStorePurchaseQueryTxn
struct MsgGCStorePurchaseQueryTxn_t
{
	uint64		m_ulTxnID;					// Transaction ID for the the transaction
};

//k_EMsgGCStorePurchaseQueryTxnResponse
struct MsgGCStorePurchaseQueryTxnResponse_t
{
	int16		m_eResult;				// Result of the operation
	int16		m_ePurchaseState;		// State of the queried transaction
	uint32		m_cItemIDs;					// Number of items contained in the purchase
	// Var Data:
	// If the order is final, list of m_cItemIDs uint64's
	// that represent the items purchased by this order
};

// k_EMsgGCLookupAccount 
struct MsgGCLookupAccount_t
{
	uint16	m_uiFindType;

	// Var Data
	// string containing Persona / URL / etc
};

// k_EMsgGCLookupAccountResponse 

// k_EMsgGCLookupAccountName 
struct MsgGCLookupAccountName_t
{
	uint32 m_unAccountID;
};

// k_EMsgGCLookupAccountNameResponse
struct MsgGCLookupAccountNameResponse_t
{
	uint32 m_unAccountID;
	// string containing persona name
};

// k_EMsgGCCommunityMapUnsubscribe
struct MsgGCCommunityMapUnsubscribe_t
{
	uint32 m_unMapID;
};

// k_EMsgGCCommunityMapUnsubscribeResponse
struct MsgGCCommunityMapUnsubscribeResponse_t
{
	uint32 m_unMapID;
};

// k_EMsgGCCommunityMapSubscribeResponse
struct MsgGCCommunityMapSubscribe_t
{
	uint32 m_unMapID;
};

// k_EMsgGCCommunityMapSubscribeResponse
struct MsgGCCommunityMapSubscribeResponse_t
{
	uint32 m_unMapID;
};

// k_EMsgGCCommunityMapVote
struct MsgGCCommunityMapVote_t
{
	uint64	m_unPublishedFileID;
	bool	m_bVoteUp;
};

// k_EMsgGCCommunityMapFollowAuthor
struct MsgGCCommunityMapFollowAuthor_t
{
	uint64	m_ulAuthorID;
};

// k_EMsgGCCommunityMapStopFollowingAuthor
struct MsgGCCommunityMapStopFollowingAuthor_t
{
	uint64	m_ulAuthorID;
};

// k_EMsgGCCommunityMapIsFollowingAuthor
struct MsgGCCommunityMapIsFollowingAuthor_t
{
	uint64	m_ulAuthorID;
};

// k_EMsgGCCommunityMapIsFollowingAuthorResponse
struct MsgGCCommunityMapIsFollowingAuthorResponse_t
{
	uint64	m_ulAuthorID;
	bool	m_bFollowing;
};

// k_EMsgGCCommunityMapUserVoteSummary
struct MsgGCCommunityMapUserVoteSummary_t
{
	uint64	m_unPublishedFileID;
};

// k_EMsgGCCommunityMapUserVoteSummaryResponse
struct MsgGCCommunityMapUserVoteSummaryResponse_t
{
	uint64	m_unPublishedFileID;
	bool	m_bVoted;
	bool	m_bVotedUp;
};

// MsgCommunityMapAddQueueHistoryEntry_t
struct MsgCommunityMapAddQueueHistoryEntry_t
{
	uint64	m_unPublishedFileID;
	uint32	m_unPlayedTime;
	uint32	m_unCompletionTime;
};

// MsgCommunityMapAddQueueHistoryEntry_t
struct MsgCommunityMapGetQueueHistory_t
{
	uint32	m_unStartIndex;	// Starting index for entries
	uint32	m_unNumItems;	// Maximum number of entries to return
};

#pragma pack( pop )

#endif
