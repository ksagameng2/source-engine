//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: Provides names for GC message types for the item system
//
//=============================================================================


#include "cbase.h"
#include "gcsdk/gcsdk_auto.h"
#include "econ_gcmessages.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: A big array of message types for keeping track of their names
//-----------------------------------------------------------------------------
GCSDK::MsgInfo_t g_ItemMsgInfo[] =
{
	DECLARE_GC_MSG( k_EMsgGCSetItemPosition ),
	DECLARE_GC_MSG( k_EMsgGCCraft ),
	DECLARE_GC_MSG( k_EMsgGCCraftResponse ),
	DECLARE_GC_MSG( k_EMsgGCDelete ),
	DECLARE_GC_MSG( k_EMsgGCVerifyCacheSubscription ),
	DECLARE_GC_MSG( k_EMsgGCNameItem ),
	DECLARE_GC_MSG( k_EMsgGCUnlockCrate ),
	DECLARE_GC_MSG( k_EMsgGCUnlockCrateResponse ),
	DECLARE_GC_MSG( k_EMsgGCPaintItem ),
	DECLARE_GC_MSG( k_EMsgGCPaintItemResponse ),
	DECLARE_GC_MSG( k_EMsgGCGoldenWrenchBroadcast ),
	DECLARE_GC_MSG( k_EMsgGCMOTDRequest ),
	DECLARE_GC_MSG( k_EMsgGCMOTDRequestResponse ),
	DECLARE_GC_MSG( k_EMsgGCAddItemToSocket_DEPRECATED ),
	DECLARE_GC_MSG( k_EMsgGCAddItemToSocketResponse_DEPRECATED ),
	DECLARE_GC_MSG( k_EMsgGCAddSocketToBaseItem_DEPRECATED ),
	DECLARE_GC_MSG( k_EMsgGCAddSocketToItem_DEPRECATED ),
	DECLARE_GC_MSG( k_EMsgGCAddSocketToItemResponse_DEPRECATED ),
	DECLARE_GC_MSG( k_EMsgGCNameBaseItem ),
	DECLARE_GC_MSG( k_EMsgGCNameBaseItemResponse ),
	DECLARE_GC_MSG( k_EMsgGCRemoveSocketItem_DEPRECATED ),
	DECLARE_GC_MSG( k_EMsgGCRemoveSocketItemResponse_DEPRECATED ),
	DECLARE_GC_MSG( k_EMsgGCCustomizeItemTexture ),
	DECLARE_GC_MSG( k_EMsgGCCustomizeItemTextureResponse ),
	DECLARE_GC_MSG( k_EMsgGCUseItemRequest ),
	DECLARE_GC_MSG( k_EMsgGCUseItemResponse ),
	DECLARE_GC_MSG( k_EMsgGCGiftedItems ),
	DECLARE_GC_MSG( k_EMsgGCSpawnItem_DEPRECATED ),
	DECLARE_GC_MSG( k_EMsgGCRespawnPostLoadoutChange ),
	DECLARE_GC_MSG( k_EMsgGCRemoveItemName ),
	DECLARE_GC_MSG( k_EMsgGCRemoveItemPaint ),
	DECLARE_GC_MSG( k_EMsgGCGiftWrapItem ),
	DECLARE_GC_MSG( k_EMsgGCGiftWrapItemResponse ),
	DECLARE_GC_MSG( k_EMsgGCDeliverGift ),
	DECLARE_GC_MSG( k_EMsgGCDeliverGiftResponseGiver ),
	DECLARE_GC_MSG( k_EMsgGCDeliverGiftResponseReceiver ),
	DECLARE_GC_MSG( k_EMsgGCUnwrapGiftRequest ),
	DECLARE_GC_MSG( k_EMsgGCUnwrapGiftResponse ),
	DECLARE_GC_MSG( k_EMsgGCSetItemStyle ),
	DECLARE_GC_MSG( k_EMsgGCUsedClaimCodeItem ),
	DECLARE_GC_MSG( k_EMsgGCSortItems ),
	DECLARE_GC_MSG( k_EMsgGCItemAcknowledged ),

	// item presets
	DECLARE_GC_MSG( k_EMsgGCPresets_SelectPresetForClass ),
	DECLARE_GC_MSG( k_EMsgGCPresets_SetItemPosition ),

	// Abuse reporting
	DECLARE_GC_MSG( k_EMsgGC_ReportAbuse ),
	DECLARE_GC_MSG( k_EMsgGC_ReportAbuseResponse ),

	// more item presets
	DECLARE_GC_MSG( k_EMsgGCPresets_SelectPresetForClassReply ),

	// trading
	DECLARE_GC_MSG( k_EMsgGCTrading_InitiateTradeRequest ),
	DECLARE_GC_MSG( k_EMsgGCTrading_InitiateTradeResponse ),
	DECLARE_GC_MSG( k_EMsgGCTrading_StartSession ),
	DECLARE_GC_MSG( k_EMsgGCTrading_SetItem ),
	DECLARE_GC_MSG( k_EMsgGCTrading_RemoveItem ),
	DECLARE_GC_MSG( k_EMsgGCTrading_UpdateTradeInfo ),
	DECLARE_GC_MSG( k_EMsgGCTrading_SetReadiness	),
	DECLARE_GC_MSG( k_EMsgGCTrading_ReadinessResponse	),
	DECLARE_GC_MSG( k_EMsgGCTrading_SessionClosed ),
	DECLARE_GC_MSG( k_EMsgGCTrading_CancelSession ),
	DECLARE_GC_MSG( k_EMsgGCTrading_TradeChatMsg ),
	DECLARE_GC_MSG( k_EMsgGCTrading_ConfirmOffer ),
	DECLARE_GC_MSG( k_EMsgGCTrading_TradeTypingChatMsg ),

	DECLARE_GC_MSG( k_EMsgGCServerBrowser_FavoriteServer ),
	DECLARE_GC_MSG( k_EMsgGCServerBrowser_BlacklistServer ),

	DECLARE_GC_MSG( k_EMsgGCDev_NewItemRequest ),
	DECLARE_GC_MSG( k_EMsgGCDev_NewItemRequestResponse ),
	DECLARE_GC_MSG( k_EMsgGCDev_DebugRollLootRequest ),

	DECLARE_GC_MSG( k_EMsgGCStoreGetUserData ),			
	DECLARE_GC_MSG( k_EMsgGCStoreGetUserDataResponse ),	
	DECLARE_GC_MSG( k_EMsgGCStorePurchaseInit ),			
	DECLARE_GC_MSG( k_EMsgGCStorePurchaseInitResponse ),	
	DECLARE_GC_MSG( k_EMsgGCStorePurchaseFinalize ),		
	DECLARE_GC_MSG( k_EMsgGCStorePurchaseFinalizeResponse ),
	DECLARE_GC_MSG( k_EMsgGCStorePurchaseCancel ),			
	DECLARE_GC_MSG( k_EMsgGCStorePurchaseCancelResponse ),	
	DECLARE_GC_MSG( k_EMsgGCStorePurchaseQueryTxn ),		
	DECLARE_GC_MSG( k_EMsgGCStorePurchaseQueryTxnResponse ),

	DECLARE_GC_MSG( k_EMsgGC_RevolvingLootList_DEPRECATED ),
	DECLARE_GC_MSG( k_EMsgGCLookupAccount ),
	DECLARE_GC_MSG( k_EMsgGCLookupAccountResponse ),
	DECLARE_GC_MSG( k_EMsgGCLookupAccountName ),
	DECLARE_GC_MSG( k_EMsgGCLookupAccountNameResponse ),

	//DECLARE_GC_MSG( k_EMsgGCStartupCheck ),
	//DECLARE_GC_MSG( k_EMsgGCStartupCheckResponse ),
	DECLARE_GC_MSG( k_EMsgGCRequestItemSchemaData ),
	DECLARE_GC_MSG( k_EMsgGCUpdateItemSchema ),
	DECLARE_GC_MSG( k_EMsgGCRequestInventoryRefresh ),

	DECLARE_GC_MSG( k_EMsgGCRemoveCustomTexture	),
	DECLARE_GC_MSG( k_EMsgGCRemoveCustomTextureResponse	),
	DECLARE_GC_MSG( k_EMsgGCRemoveMakersMark ),
	DECLARE_GC_MSG( k_EMsgGCRemoveMakersMarkResponse ),
	DECLARE_GC_MSG( k_EMsgGCRemoveUniqueCraftIndex ),
	DECLARE_GC_MSG( k_EMsgGCRemoveUniqueCraftIndexResponse ),

	DECLARE_GC_MSG( k_EMsgGCSaxxyBroadcast ),				 

	DECLARE_GC_MSG( k_EMsgGCBackpackSortFinished ),		 

	// Collections
	DECLARE_GC_MSG( k_EMsgGCCollectItem ),

	// Item Rentals & Previews
	DECLARE_GC_MSG( k_EMsgGCItemPreviewCheckStatus ),
	DECLARE_GC_MSG( k_EMsgGCItemPreviewStatusResponse ),
	DECLARE_GC_MSG( k_EMsgGCItemPreviewRequest ),
	DECLARE_GC_MSG( k_EMsgGCItemPreviewRequestResponse ),
	DECLARE_GC_MSG( k_EMsgGCItemPreviewExpire ),
	DECLARE_GC_MSG( k_EMsgGCItemPreviewExpireNotification ),
	DECLARE_GC_MSG( k_EMsgGCItemPreviewItemBoughtNotification ),

	// Item Naming Broadcast
	DECLARE_GC_MSG( k_EMsgGCNameItemNotification ),

	DECLARE_GC_MSG( k_EMsgGCCommunityMapSubscribe ),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapSubscribeResponse ),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapUnsubscribe ),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapUnsubscribeResponse ),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapVote ),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapFollowAuthor ),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapStopFollowingAuthor ),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapIsFollowingAuthor ),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapIsFollowingAuthorResponse ),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapUserVoteSummary	),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapUserVoteSummaryResponse	),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapAddQueueHistoryEntry ),
	DECLARE_GC_MSG( k_EMsgGCCommunityGetQueueHistory ),
	DECLARE_GC_MSG( k_EMsgGCCommunityGetQueueHistoryResponse ),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapItemVoteSummary	),
	DECLARE_GC_MSG( k_EMsgGCCommunityMapItemVoteSummaryResponse ), 

	DECLARE_GC_MSG( k_EMsgGCPlaytestReportDemo ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestRetrieveDemoHandles ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestRetrieveDemoHandlesResponse ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestRemoveDemo ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestMarkDemoForDelete ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestRetrieveMarkedForDeleteDemos ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestRetrieveMarkedForDeleteDemosResponse ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestMarkDemoNotNew ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestRetrieveNewDemoCount ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestRetrieveNewDemoCountResponse ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestRetrieveDemoPlayersForMap ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestRetrieveDemoPlayersForMapResponse ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestReportDemoSession ),
	DECLARE_GC_MSG( k_EMsgGCPlaytestTestMessage ),
};

void InitGCItemMessageTypes()
{
	static GCSDK::CMessageListRegistration m_reg( g_ItemMsgInfo, Q_ARRAYSIZE(g_ItemMsgInfo) );
}

