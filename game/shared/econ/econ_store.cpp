//====== Copyright ©, Valve Corporation, All rights reserved. =================
//
// Purpose: Common objects and utilities related to the in-game item store
//
//=============================================================================

#include "cbase.h"
#include "econ_store.h"
#include "gcsdk/enumutils.h"

#if defined(CLIENT_DLL)
#include "econ_ui.h"
#include "store/store_panel.h"
#include "econ_item_inventory.h"
#endif

#if defined(CLIENT_DLL) || defined(GAME_DLL)
#include "econ_item_system.h"
#endif

// For localization
#include "tier3/tier3.h"
#include "vgui/ilocalize.h"
#include "tier0/icommandline.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar store_version( "store_version", "1", FCVAR_CLIENTDLL | FCVAR_HIDDEN | FCVAR_ARCHIVE, "Which version of the store to display." );

ENUMSTRINGS_START( ECurrency )
	{ k_ECurrencyUSD, "USD" },
	{ k_ECurrencyGBP, "GBP" },
	{ k_ECurrencyEUR, "EUR" },
	{ k_ECurrencyRUB, "RUB" },
	{ k_ECurrencyBRL, "BRL" },
	{ k_ECurrencyInvalid, "Invalid" }
ENUMSTRINGS_REVERSE( ECurrency, k_ECurrencyInvalid )

ENUMSTRINGS_START( EPurchaseState )
{ k_EPurchaseStateInvalid, "Invalid" },
{ k_EPurchaseStateInit, "Init" },
{ k_EPurchaseStateWaitingForAuthorization, "WaitingForAuthorization" },
{ k_EPurchaseStatePending, "Pending" },
{ k_EPurchaseStateComplete, "Complete" },
{ k_EPurchaseStateFailed, "Failed" },
{ k_EPurchaseStateCanceled, "Canceled" },
{ k_EPurchaseStateRefunded, "Refunded" },
{ k_EPurchaseStateChargeback, "Chargeback" },
{ k_EPurchaseStateChargebackReversed, "Chargeback Reversed" },
ENUMSTRINGS_END( EPurchaseState )

ENUMSTRINGS_START( EPurchaseResult )
{ k_EPurchaseResultOK, "OK" },
{ k_EPurchaseResultFail, "Fail" },
{ k_EPurchaseResultInvalidParam, "InvalidParam" },
{ k_EPurchaseResultInternalError, "InternalError" },
{ k_EPurchaseResultNotApproved, "NotApproved" },
{ k_EPurchaseResultAlreadyCommitted, "AlreadyCommitted" },
{ k_EPurchaseResultUserNotLoggedIn, "UserNotLoggedIn" },
{ k_EPurchaseResultWrongCurrency, "WrongCurrency" },
{ k_EPurchaseResultAccountError, "AccountError" },
{ k_EPurchaseResultInsufficientFunds, "InsufficientFunds Reversed" },
{ k_EPurchaseResultTimedOut, "TimedOut" },
{ k_EPurchaseResultAcctDisabled, "AcctDisabled" },
{ k_EPurchaseResultAcctCannotPurchase, "AcctCannotPurchase" },
{ k_EMicroTxnResultFailedFraudChecks, "PurchaseFailedSupport" }, // this string is mismatched so "fraud" doesn't appear in the client code
{ k_EPurchaseResultOldPriceSheet, "OldPriceSheet" },
{ k_EPurchaseResultTxnNotFound, "TxnNotFound" },
ENUMSTRINGS_END( EPurchaseResult )


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void econ_store_entry_t::InitCategoryTags( const char *pTags )
{
	if ( !pTags || !pTags[0] )
		return;

	// Cache tags - this pointer comes out of a KeyValues that isn't deleted
	m_pchCategoryTags = pTags;

	// Split the tags apart
	CUtlVector< char * > vecTokens;
	V_SplitString( pTags, "+", vecTokens );

	// Sanity check the results of V_SplitString()
#ifdef _DEBUG
	const int nTagsLength = V_strlen( pTags );
	int nSepCount = 0;	// # of separators
	for ( int i = 0; i < nTagsLength; ++i )
	{
		if ( pTags[i] == '+' )
			++nSepCount;
	}
	Assert( ( vecTokens.Count() - 1 ) == nSepCount );
#endif

	// Generate symbols for each tag
	FOR_EACH_VEC( vecTokens, i )
	{
		m_vecTagIds.AddToTail( KeyValuesSystem()->GetSymbolForString( vecTokens[i], true ) );
	}
	
	// Clean up
	vecTokens.PurgeAndDeleteElements();
}

bool econ_store_entry_t::IsOnSale( ECurrency eCurrency ) const
{
	return GetSalePrice( eCurrency ) > 0
		&& GetSalePrice( eCurrency ) < GetBasePrice( eCurrency );
}

#ifdef CLIENT_DLL
bool econ_store_entry_t::HasDiscount( ECurrency eCurrency, item_price_t *out_punOptionalBasePrice ) const
{
	// Items on sale always report as being discounted.
	if ( IsOnSale( eCurrency ) )
	{
		if ( out_punOptionalBasePrice )
		{
			*out_punOptionalBasePrice = GetBasePrice( eCurrency );
		}

		return true;
	}

	// If we're not a bundle we have no other way of being on sale -- abort.
	const CEconItemDefinition *pItemDef = GetItemSchema()->GetItemDefinition( m_usDefIndex );
	if ( !pItemDef || !pItemDef->IsBundle() )
		return false;

	const bundleinfo_t *pBundleInfo = pItemDef->GetBundleInfo();
	Assert( pBundleInfo );

	item_price_t unTotalPriceOfBundleItems = 0;
	FOR_EACH_VEC( pBundleInfo->vecItemDefIDs, bundleIdx )
	{
		const econ_store_entry_t *pCurEntry = EconUI()->GetStorePanel()->GetPriceSheet()->GetEntry( pBundleInfo->vecItemDefIDs[bundleIdx] );
		if ( pCurEntry )
		{
			unTotalPriceOfBundleItems += pCurEntry->GetCurrentPrice( eCurrency );
		}
	}

	// Did the bundle provide an actual discount?
	const item_price_t unBasePrice = GetCurrentPrice( eCurrency );
	if ( unBasePrice < unTotalPriceOfBundleItems )
	{
		if ( out_punOptionalBasePrice )
		{
			*out_punOptionalBasePrice = unTotalPriceOfBundleItems;
		}

		return true;
	}

	// No discount. Leave the base price pointer untouched.
	return false;
}
#endif

item_price_t econ_store_entry_t::GetCurrentPrice( ECurrency eCurrency ) const
{
	return IsOnSale( eCurrency )
		 ? GetSalePrice( eCurrency )
		 : GetBasePrice( eCurrency );
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEconStorePriceSheet::CEconStorePriceSheet()
	: m_pKVRaw( NULL )
	, m_mapEntries( DefLessFunc( uint16 ) )
	, m_RTimeVersionStamp( 0 )
	, m_pStorePromotionFirstTimePurchaseItem( NULL )
	, m_unFeaturedItemIndex( 0 )
	, m_eEconStoreSortType( kEconStoreSortType_Name_AToZ )
{
	Clear();
	m_FeaturedItems.m_pchName = "featured_items";
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEconStorePriceSheet::~CEconStorePriceSheet()
{
	Clear();
}


//-----------------------------------------------------------------------------
// Purpose: Clears out the parsed data
//-----------------------------------------------------------------------------
void CEconStorePriceSheet::Clear()
{
	if ( m_pKVRaw )
	{
		m_pKVRaw->deleteThis();
		m_pKVRaw = NULL;
	}

	m_RTimeVersionStamp = 0;
	m_vecContents.RemoveAll();
	m_mapEntries.RemoveAll();
	m_FeaturedItems.m_vecEntries.RemoveAll();
	m_flPreviewPeriodDiscount = 0;
}

//-----------------------------------------------------------------------------
// Purpose: Gets the entry details for a specific item
//-----------------------------------------------------------------------------
const econ_store_entry_t *CEconStorePriceSheet::GetEntry( item_definition_index_t usDefIndex ) const 
{
	int iIndex = m_mapEntries.Find( usDefIndex );
	if ( m_mapEntries.IsValidIndex( iIndex ) )
		return &m_mapEntries[iIndex];
	
	return NULL;
}

#ifdef GC_DLL
//-----------------------------------------------------------------------------
// Purpose: Gets the entry details for a specific item and lets us modify the contents (GC-only)
//-----------------------------------------------------------------------------
econ_store_entry_t *CEconStorePriceSheet::GetEntryWriteable( item_definition_index_t usDefIndex )
{
	int iIndex = m_mapEntries.Find( usDefIndex );
	if ( m_mapEntries.IsValidIndex( iIndex ) )
		return &m_mapEntries[iIndex];

	return NULL;
}
#endif // GC_DLL

//-----------------------------------------------------------------------------
// Purpose: Parses the KV version of the price sheet
//-----------------------------------------------------------------------------
static EUniverse GetUniverse()
{
#if defined( CLIENT_DLL )
	if ( !steamapicontext )
		return k_EUniverseInvalid;

	if ( !steamapicontext->SteamUtils() )
		return k_EUniverseInvalid;

	return steamapicontext->SteamUtils()->GetConnectedUniverse();
#else
	return GCSDK::GGCHost()->GetUniverse();
#endif
}

bool CEconStorePriceSheet::InitFromKV( KeyValues *pKVRoot )
{
	Clear();
	m_pKVRaw = pKVRoot->MakeCopy();

	m_unFeaturedItemIndex = pKVRoot->GetInt( "featured_item_index", 0 );

	// first time purchase gift
	m_pStorePromotionFirstTimePurchaseItem = GetItemSchema()->GetItemDefinitionByName( pKVRoot->GetString( "promotion_first_time_purchase_gift" ) );

	EUniverse eUniverse = GetUniverse();

	m_unPreviewPeriod = pKVRoot->GetInt( eUniverse == k_EUniversePublic ? "preview_period" : "preview_period_nonpublic" );
	m_unBonusDiscountPeriod = pKVRoot->GetInt( eUniverse == k_EUniversePublic ? "bonus_discount_period" : "bonus_discount_period_nonpublic" );
	m_flPreviewPeriodDiscount = pKVRoot->GetFloat( "preview_period_discount" );


	memset( &m_StorePromotionSpendForFreeItem, 0, sizeof( m_StorePromotionSpendForFreeItem ) );
	KeyValues *pPromotionsKV = m_pKVRaw->FindKey( "promotion_spend_for_free_item" );
	if ( pPromotionsKV )
	{
		KeyValues *pKVPrices = pPromotionsKV->FindKey( "price_threshold" );
		if ( pKVPrices )
		{
			FOR_EACH_VALUE( pKVPrices, pKVPrice )
			{
				ECurrency eCurrency = ECurrencyFromName( pKVPrice->GetName() );
				if ( eCurrency < k_ECurrencyMax )
				{
					m_StorePromotionSpendForFreeItem.m_rgusPriceThreshold[eCurrency] = pKVPrice->GetInt();
				}
			}
		}

#if !defined(CLIENT_DLL) && !defined(GAME_DLL)
		CEconItemSchema *pSchema = GEconManager()->GetItemSchema();
		m_StorePromotionSpendForFreeItem.m_pLootList = pSchema->GetLootListByName( pPromotionsKV->GetString( "loot_list" ) );
#endif
	}

	// Get the normal sections
	KeyValues *pEntriesKV = m_pKVRaw->FindKey( "entries" );
	if ( pEntriesKV )
	{
		FOR_EACH_TRUE_SUBKEY( pEntriesKV, pKVEntry )
		{
			InitEntryFromKV( pKVEntry );
		}
	}

	// Find a the right "categories" subkey for the desired store version
	KeyValues *pTabsKV = NULL;
	const int nDesiredStoreVersion = GetStoreVersion();
	KeyValues *pKVCategories = m_pKVRaw->FindKey( "categories" );
	AssertMsg( pKVCategories, "Could not find \"categories\" subkey in price sheet!" );
	if ( pKVCategories )
	{
		FOR_EACH_SUBKEY( pKVCategories, pKVSubKey )
		{
			int nCurVersion = atoi( pKVSubKey->GetName() );
			if ( nCurVersion == nDesiredStoreVersion )
			{
				pTabsKV = pKVSubKey;
				break;
			}
		}
		AssertMsg( pTabsKV, "Could not find a \"sections\" subkey in price sheet for the desired store version." );

		if ( pTabsKV )
		{
			int iSortType = pKVRoot->GetInt( "default_sort_type", 0 );
			FOR_EACH_TRUE_SUBKEY( pTabsKV, pKVTab )
			{
				int iIndex = m_vecContents.AddToTail();
				switch ( iSortType )
				{
				case 1: pKVTab->SetString( "sort_type", "price_highest_to_lowest" ); break;
				case 2: pKVTab->SetString( "sort_type", "price_lowest_to_highest" );  break;
				}
				InitSection( &m_vecContents[iIndex], pKVTab );
			}
		}
	}

	// Now load the featured items. By loading last they will override
	// the other prices

	KeyValuesAD featured_kv( "Featured" );
	featured_kv->SetString( "tab_text", "#Store_FeaturedItem" );
	featured_kv->SetString( "page_class", "CStorePage" );
	featured_kv->SetString( "sort_type", "price_highest_to_lowest" );

	m_FeaturedItems.m_pchName = "Store_FeaturedItem";
	InitSection( &m_FeaturedItems, &*featured_kv );

#ifdef GC_DLL
	// Parse the sales block on the GC. We'll use this to dynamically adjust prices.
	KeyValues *pTimedSalesKV = m_pKVRaw->FindKey( "timed_sales" );
	if ( pTimedSalesKV )
	{
		FOR_EACH_TRUE_SUBKEY( pTimedSalesKV, pKVSale )
		{
			if ( !InitTimedSaleEntryFromKV( pKVSale ) )
				return false;
		}

		// Verify that none of our timed sales have overlapping items.
		if ( !VerifyTimedSaleEntries() )
			return false;
	}
#endif // GC_DLL

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Parses the KV section piece and add a econ_store_entry_t
//-----------------------------------------------------------------------------
void CEconStorePriceSheet::InitEntryFromKV( KeyValues *pKVEntry )
{
	econ_store_entry_t entry;
	entry.InitCategoryTags( pKVEntry->GetString( "category_tags" ) );

	entry.m_bLimited = Q_strstr( entry.m_pchCategoryTags, "Limited" ) ? true : false;
	entry.m_bNew = Q_strstr( entry.m_pchCategoryTags, "New" ) ? true : false;

	if ( entry.m_pchCategoryTags == NULL )
	{
		AssertMsg1( 0, "Unable to get category_tags for entry: %s", pKVEntry->GetName() );
		return;
	}

	const CEconItemDefinition *pDef = GetItemSchema()->GetItemDefinitionByName( pKVEntry->GetString( "item_link" ) );
	if ( !pDef )
	{
		AssertMsg1( 0, "Unable to find item: %s", pKVEntry->GetString( "item_link" ) );
		return;
	}

	entry.m_usDefIndex = pDef->GetDefinitionIndex();

	int iQuantity = pKVEntry->GetInt( "quantity", 1 );
	entry.SetQuantity( iQuantity );
	Assert( entry.GetQuantity() == iQuantity );
	
	KeyValues *pKVPrices = pKVEntry->FindKey( "base_prices" );
	if ( pKVPrices )
	{
		FOR_EACH_VALUE( pKVPrices, pKVPrice )
		{
			ECurrency eCurrency = ECurrencyFromName( pKVPrice->GetName() );
			if ( eCurrency < k_ECurrencyMax )
			{
				// Weird initialization pattern: we're making sure that the value we read from the KeyValues
				// block is the value we're storing in memory. We do this to avoid integer conversion problems,
				// especially overflow (!).
				const int iBasePrice = pKVPrice->GetInt();
				entry.SetBasePrice( eCurrency, iBasePrice );
#pragma warning(push)
#pragma warning(disable : 4389)
				Assert( entry.GetBasePrice( eCurrency ) == iBasePrice );	// NOTE: DO NOT CAST iBasePrice - CHECKING FOR OVERFLOW
#pragma warning(pop)
			}
		}
	}
	pKVPrices = pKVEntry->FindKey( "sale_prices" );
	if ( pKVPrices )
	{
		FOR_EACH_VALUE( pKVPrices, pKVPrice )
		{
			ECurrency eCurrency = ECurrencyFromName( pKVPrice->GetName() );
			if ( eCurrency < k_ECurrencyMax )
			{
				// Weird initialization pattern: we're making sure that the value we read from the KeyValues
				// block is the value we're storing in memory. We do this to avoid integer conversion problems,
				// especially overflow (!).
				const int iSalePrice = pKVPrice->GetInt();
				entry.SetSalePrice( eCurrency, iSalePrice );
#pragma warning(push)
#pragma warning(disable : 4389)
				Assert( entry.GetSalePrice( eCurrency ) == iSalePrice );	// NOTE: DO NOT CAST iSalePrice - CHECKING FOR OVERFLOW
#pragma warning(pop)
			}
		}
	}

	m_mapEntries.InsertOrReplace( entry.m_usDefIndex, entry );
}

#ifdef GC_DLL
//-----------------------------------------------------------------------------
// Purpose: Parses the KV section piece and add a econ_store_entry_t
//-----------------------------------------------------------------------------
static RTime32 ConvertKVDateToRTime32( KeyValues *pKV, const char *pszKey )
{
	Assert( pKV );
	Assert( pszKey );

	const char *pszTime = pKV->GetString( pszKey, NULL );
	if ( !pszTime || !pszTime[0] )
		return 0;

	RTime32 unConvertedTime = CRTime::RTime32FromString( pszTime );
	if ( unConvertedTime == (RTime32)-1 )
		return 0;

	return unConvertedTime;
}

bool CEconStorePriceSheet::InitTimedSaleEntryFromKV( KeyValues *pKVTimedSaleEntry )
{
	Assert( pKVTimedSaleEntry );

	econ_store_timed_sale_t TimedSale;

	TimedSale.m_bSaleCurrentlyActive = false;
	TimedSale.m_sIdentifier			 = pKVTimedSaleEntry->GetName();

	TimedSale.m_SaleStartTime = ConvertKVDateToRTime32( pKVTimedSaleEntry, "sale_start_date" );
	TimedSale.m_SaleEndTime	  = ConvertKVDateToRTime32( pKVTimedSaleEntry, "sale_end_date" );

	// Sanity check -- make sure this sale lasts a greater-than-zero amount of time. This will also
	// catch any cases where the end time was invalid and so returned 0.
	if ( TimedSale.m_SaleStartTime >= TimedSale.m_SaleEndTime )
	{
		GCSDK::EmitError( GCSDK::SPEW_GC, "Timed sale '%s' has invalid duration\n", pKVTimedSaleEntry->GetName() );
		return false;
	}

	// Make sure the end time is also greater than 0.
	if ( TimedSale.m_SaleStartTime <= 0 )
	{
		GCSDK::EmitError( GCSDK::SPEW_GC, "Timed sale '%s' has invalid start time\n", pKVTimedSaleEntry->GetName() );
		return false;
	}

	// What items does this sale apply to?
	KeyValues *pKVSaleItems = pKVTimedSaleEntry->FindKey( "sale_items" );
	if ( !pKVSaleItems )
	{
		GCSDK::EmitError( GCSDK::SPEW_GC, "Timed sale '%s' missing \"sale_items\" section\n", pKVTimedSaleEntry->GetName() );
		return false;
	}

	FOR_EACH_TRUE_SUBKEY( pKVSaleItems, pKVSaleItem )
	{
		const char *pszName = pKVSaleItem->GetString( "name", NULL );
		if ( !pszName )
		{
			GCSDK::EmitError( GCSDK::SPEW_GC, "Timed sale '%s' has invalid/missing item name for entry '%s'\n", pKVTimedSaleEntry->GetName(), pKVSaleItem->GetName() );
			return false;
		}

		const CEconItemDefinition *pItemDef = GetItemSchema()->GetItemDefinitionByName( pszName );
		if ( !pItemDef )
		{
			GCSDK::EmitError( GCSDK::SPEW_GC, "Timed sale '%s' has missing item named '%s' for entry '%s'\n", pKVTimedSaleEntry->GetName(), pszName, pKVSaleItem->GetName() );
			return false;
		}

		const float fSalePercentageOff = pKVSaleItem->GetFloat( "sale_percentage_off", -1.0f );
		if ( fSalePercentageOff <= 0.0f || fSalePercentageOff > 100.0f )
		{
			GCSDK::EmitError( GCSDK::SPEW_GC, "Timed sale '%s' has invalid sale percentage for item named '%s' for entry '%s'\n", pKVTimedSaleEntry->GetName(), pszName, pKVSaleItem->GetName() );
			return false;
		}

		const econ_store_entry_t *pStoreEntry = GetEntry( pItemDef->GetDefinitionIndex() );
		if ( !pStoreEntry )
		{
			GCSDK::EmitError( GCSDK::SPEW_GC, "Timed sale '%s' has item named '%s' for entry '%s' that is not in the store\n", pKVTimedSaleEntry->GetName(), pszName, pKVSaleItem->GetName() );
			return false;
		}

		// Verify that no item in a timed sale is already in a hard-coded sale as well. This would break
		// our fragile pricing math assumptions.
		for ( int i = 0; i < k_ECurrencyMax; i++ )
		{
			if ( pStoreEntry->IsOnSale( (ECurrency)i ) )
			{
				GCSDK::EmitError( GCSDK::SPEW_GC, "Timed sale '%s' has item named '%s' for entry '%s' that hard-coded to be on sale (currency: %i)\n", pKVTimedSaleEntry->GetName(), pszName, pKVSaleItem->GetName(), i );
				return false;
			}
		}
		
		econ_store_timed_sale_item_t SaleItem;
		SaleItem.m_unItemDef = pItemDef->GetDefinitionIndex();
		SaleItem.m_fPricePercentage = fSalePercentageOff;

		TimedSale.m_vecSaleItems.AddToTail( SaleItem );
	}

	
	if ( TimedSale.m_vecSaleItems.Count() <= 0 )
	{
		GCSDK::EmitError( GCSDK::SPEW_GC, "Timed sale '%s' has no valid items to put on sale\n", pKVTimedSaleEntry->GetName() );
		return false;
	}
	
	// We made it this far with no errors, so add this as a timed sale block if it actually affects
	// any items.
	m_vecTimedSales.AddToTail( TimedSale );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CEconStorePriceSheet::VerifyTimedSaleEntries()
{
	// We could write an interval tree and be smart about this, but Fletcher made
	// faces at me when I suggested it so we just brute force it -- we find each
	// item in each sale sequentially, find each sale that overlaps with the current
	// sale, and make sure that it doesn't have the same item.
	for ( int i = 0; i < m_vecTimedSales.Count(); i++ )
	{
		const econ_store_timed_sale_t& BaseSale = m_vecTimedSales[i];
		Assert( BaseSale.m_vecSaleItems.Count() > 0 );

		for ( int j = 0; j < BaseSale.m_vecSaleItems.Count(); j++ )
		{
			const item_definition_index_t unSearchDefIndex = BaseSale.m_vecSaleItems[j].m_unItemDef;
			
			for ( int k = i; k < m_vecTimedSales.Count(); k++ )
			{
				// Does this sale overlap with our current sale?
				const econ_store_timed_sale_t& OtherSale = m_vecTimedSales[k];

				if ( k == i || max( BaseSale.m_SaleStartTime, OtherSale.m_SaleStartTime ) <= min( BaseSale.m_SaleEndTime, OtherSale.m_SaleEndTime ) )
				{
					// We overlap, so make sure this item doesn't show up in both lists. Start the search in our
					// current sale to make sure the same entry doesn't show up twice and then look at the full
					// list of items in other overlapping sales.
					for ( int l = (k == i ? j + 1 : 0); l < OtherSale.m_vecSaleItems.Count(); l++ )
					{
						const item_definition_index_t unMaybeMatchDefIndex = OtherSale.m_vecSaleItems[l].m_unItemDef;
						if ( unSearchDefIndex == unMaybeMatchDefIndex )
						{
							GCSDK::EmitError( GCSDK::SPEW_GC, "Conflict detected for item index '%i' betweens timed sales '%s' / '%s'\n",
											  unSearchDefIndex,
											  BaseSale.m_sIdentifier.Get(),
											  OtherSale.m_sIdentifier.Get() );
							return false;
						}
					}
				}
			}
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CEconStorePriceSheet::UpdatePricesForTimedSales( const RTime32 curTime )
{
	FOR_EACH_VEC( m_vecTimedSales, i )
	{
		econ_store_timed_sale_t& TimedSale = m_vecTimedSales[i];
		Assert( TimedSale.m_vecSaleItems.Count() > 0 );

		// Is this sale active in our current time?
		const bool bSaleShouldBeActive = (curTime >= TimedSale.m_SaleStartTime)
									  && (curTime <= TimedSale.m_SaleEndTime);

		// Last time we processed it, was this sale active?
		const bool bSaleIsActive = TimedSale.m_bSaleCurrentlyActive;

		// State transition?
		if ( bSaleShouldBeActive != bSaleIsActive )
		{
			FOR_EACH_VEC( TimedSale.m_vecSaleItems, i )
			{
				econ_store_entry_t *unSaleStoreEntry = GetEntryWriteable( TimedSale.m_vecSaleItems[i].m_unItemDef );
				Assert( unSaleStoreEntry );

				// We don't support items being on sale in multiple ways at the same time (ie., a
				// sale specified in the base prices in store.txt and also a timed sale) so we just stomp
				// whatever the sale price is with the price we think we should be on sale for.
				for ( int currency = 0; currency < k_ECurrencyMax; currency++ )
				{
					unSaleStoreEntry->SetSalePrice( (ECurrency)currency,
													bSaleIsActive ? unSaleStoreEntry->GetBasePrice( (ECurrency)currency ) * TimedSale.m_vecSaleItems[i].m_fPricePercentage : 0 );
				}
			}

			// Update our last-updated timestamp if any of these sales changed -- use the most recent
			// "start of sale" date. This will allow people using the store prices WebAPI to know whether
			// prices have changed.

			// If items just went on sale, their price changed at the start of this sale.
			if ( bSaleIsActive )
			{
				m_RTimeVersionStamp = max( m_RTimeVersionStamp, TimedSale.m_SaleStartTime );
			}

			// If items just got taken off sale, their price changed at the end of this sale.
			else // if ( !bSaleIsActive )
			{
				m_RTimeVersionStamp = max( m_RTimeVersionStamp, TimedSale.m_SaleEndTime );
			}

			// Update our cached state.
			TimedSale.m_bSaleCurrentlyActive = bSaleShouldBeActive;

			// Debug output.
			GCSDK::EmitInfo( GCSDK::SPEW_GC, SPEW_ALWAYS, LOG_ALWAYS, "Timed sale '%s' has been %s.\n", TimedSale.m_sIdentifier.Get(), bSaleShouldBeActive ? "enabled" : "disabled" );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CEconStorePriceSheet::DumpTimeSaleState( const RTime32 curTime ) const
{
	GCSDK::EmitInfo( GCSDK::SPEW_GC, SPEW_ALWAYS, LOG_ALWAYS, "Current sale calculation time: %s\n", CRTime::RTime32ToString( curTime ) );

	FOR_EACH_VEC( m_vecTimedSales, i )
	{
		const econ_store_timed_sale_t& TimedSale = m_vecTimedSales[i];
		Assert( TimedSale.m_vecSaleItems.Count() > 0 );

		if ( !TimedSale.m_bSaleCurrentlyActive )
		{
			GCSDK::EmitInfo( GCSDK::SPEW_GC, SPEW_ALWAYS, LOG_ALWAYS, "\tSale '%s' (not active)\n", TimedSale.m_sIdentifier.Get() );
		}
		else
		{
			GCSDK::EmitInfo( GCSDK::SPEW_GC, SPEW_ALWAYS, LOG_ALWAYS, "\tSale '%s' (active):\n", TimedSale.m_sIdentifier.Get() );

			FOR_EACH_VEC( TimedSale.m_vecSaleItems, i )
			{
				GCSDK::EmitInfo( GCSDK::SPEW_GC, SPEW_ALWAYS, LOG_ALWAYS, "\t\t%s is %.0f%% off\n",
								 GetItemSchema()->GetItemDefinition( TimedSale.m_vecSaleItems[i].m_unItemDef )->GetDefinitionName(),
								 TimedSale.m_vecSaleItems[i].m_fPricePercentage );
			}
		}
	}
}
#endif // GC_DLL

//-----------------------------------------------------------------------------
// Purpose: Parses the KV section piece into the econ_store_section_t
//-----------------------------------------------------------------------------
void CEconStorePriceSheet::InitSection( econ_store_section_t *pSection, KeyValues* pKVTab )
{
	const char *pDefaultResFile = "Resource/UI/econ/StorePage.res"/*ShouldUseNewStore() ? "Resource/UI/econ/store/v2/StorePage.res" : "Resource/UI/econ/store/v1/StorePage.res"*/;

	pSection->m_bIsHome = pKVTab->GetBool( "home", false );
	pSection->m_pchName = pKVTab->GetString( "tab_text", "#Store_Unknown" );
	pSection->m_pchPageClass = pKVTab->GetString( "page_class", "CStorePage" );
	pSection->m_pchPageRes = pKVTab->GetString( "page_res", pDefaultResFile );
	pSection->m_pchSortType = pKVTab->GetString( "sort_type", "" );

	if ( Q_strcmp( pSection->m_pchSortType, "price_highest_to_lowest" ) == 0 )
	{
		m_eEconStoreSortType = kEconStoreSortType_Price_HighestToLowest;
	}
	else if ( Q_strcmp( pSection->m_pchSortType, "price_lowest_to_highest" ) == 0 )
	{
		m_eEconStoreSortType = kEconStoreSortType_Price_LowestToHighest;
	}
	else if ( Q_strcmp( pSection->m_pchSortType, "item_def_index" ) == 0 )
	{
		m_eEconStoreSortType = kEconStoreSortType_ItemDefIndex;
	}
	else if ( Q_strcmp( pSection->m_pchSortType, "reverse_item_def_index" ) == 0 )
	{
		m_eEconStoreSortType = kEconStoreSortType_ReverseItemDefIndex;
	}
	else
	{
		m_eEconStoreSortType = kEconStoreSortType_Name_AToZ;
	}

	// Get the main category name
	const char* pCategoryName = pKVTab->GetName();
	AssertMsg( pCategoryName && pCategoryName[0], "Invalid category name!" );

	// Get any subcategories
	const char *pSubCategories = pKVTab->GetString( "subcategories", NULL );

	// If subcategories are specified, use them as the basis for inserting entries rather than the category name
	if ( pSubCategories )
	{
		// Get a vector supported categories
		CUtlVector< char * > vecCategoryNames;
		V_SplitString( pSubCategories, "+", vecCategoryNames );

		// Calculate a symbol for each supported category name
		CUtlStringList &vecSubcategoryNames = pSection->m_vecSubcategoryNames;			Assert( vecSubcategoryNames.Count() == 0 );
		CUtlVector<HKeySymbol> &vecSubcategories = pSection->m_vecSubcategories;		Assert( vecSubcategories.Count() == 0 );
		vecSubcategories.RemoveAll();
		FOR_EACH_VEC( vecCategoryNames, i )
		{
			vecSubcategoryNames.CopyAndAddToTail( vecCategoryNames[i] );
			vecSubcategories.AddToTail( KeyValuesSystem()->GetSymbolForString( vecCategoryNames[i] ) );
		}
		vecCategoryNames.PurgeAndDeleteElements();

		// find all entries that match
		FOR_EACH_MAP_FAST( m_mapEntries, idx )
		{
			econ_store_entry_t &entry = m_mapEntries[idx];
			FOR_EACH_VEC( vecSubcategories, i )
			{
				if ( entry.ShouldInsertToCategory( vecSubcategories[i] ) )
				{
					pSection->m_vecEntries.InsertNoSort( entry.m_usDefIndex );
				}		
			}
		}
	}
	// No subcategories specified - use the category name as the basis for inserting entries
	else
	{
		// find all entries that match
		HKeySymbol hCategory = KeyValuesSystem()->GetSymbolForString( pCategoryName );
		FOR_EACH_MAP_FAST( m_mapEntries, idx )
		{
			econ_store_entry_t &entry = m_mapEntries[idx];
			if ( entry.ShouldInsertToCategory( hCategory ) )
			{
				pSection->m_vecEntries.InsertNoSort( entry.m_usDefIndex );
			}		
		}
	}

	pSection->m_vecEntries.SetLessContext( this );
	pSection->m_vecEntries.RedoSort( true );
}

//-----------------------------------------------------------------------------
// Purpose: Sort by whatever sort type our price sheet is requesting
//-----------------------------------------------------------------------------
int FirstSaleDateSortComparator( const econ_store_entry_t *const *ppItemA, const econ_store_entry_t *const *ppItemB )
{
	Assert( ppItemA );
	Assert( ppItemB );
	Assert( *ppItemA );
	Assert( *ppItemB );

	const CEconItemDefinition *pItemDefA = GetItemSchema()->GetItemDefinition( (*ppItemA)->m_usDefIndex );
	const CEconItemDefinition *pItemDefB = GetItemSchema()->GetItemDefinition( (*ppItemB)->m_usDefIndex );
	Assert( pItemDefA );
	Assert( pItemDefB );

	const char *pDateAddedA = pItemDefA->GetRawDefinition()->GetString( "first_sale_date", "1960/00/00" );
	const char *pDateAddedB = pItemDefB->GetRawDefinition()->GetString( "first_sale_date", "1960/00/00" );

	return -strcmp( pDateAddedA, pDateAddedB );
}

bool CEconStoreEntryLess::Less( const uint16& lhs, const uint16& rhs, void *pContext )
{
	CEconItemSchema *pSchema = GetItemSchema();

	CEconStorePriceSheet* pPriceSheet = (CEconStorePriceSheet*)pContext;
	eEconStoreSortType sortType = pPriceSheet->GetEconStoreSortType();
	const econ_store_entry_t *pItemA = pPriceSheet->GetEntry( lhs );
	const econ_store_entry_t *pItemB = pPriceSheet->GetEntry( rhs );
	Assert( pItemA );
	Assert( pItemB );

	CEconItemDefinition *pItemDefA = pSchema->GetItemDefinition( pItemA->m_usDefIndex );
	CEconItemDefinition *pItemDefB = pSchema->GetItemDefinition( pItemB->m_usDefIndex );

#ifdef CLIENT_DLL
	ECurrency eCurrency = EconUI()->GetStorePanel()->GetCurrency(); 
#else
	ECurrency eCurrency = k_ECurrencyUSD;
#endif

	if ( pItemDefA && pItemDefB )
	{
		switch ( sortType )
		{
		case kEconStoreSortType_Price_HighestToLowest:
			if ( pItemA->GetCurrentPrice( eCurrency ) == pItemB->GetCurrentPrice( eCurrency ) )
			{
				return Q_strcmp( pItemDefA->GetItemBaseName(), pItemDefB->GetItemBaseName() ) < 0;
			}
			return pItemA->GetCurrentPrice( eCurrency ) > pItemB->GetCurrentPrice( eCurrency );

		case kEconStoreSortType_Price_LowestToHighest:
			if ( pItemA->GetCurrentPrice( eCurrency ) == pItemB->GetCurrentPrice( eCurrency ) )
			{
				return Q_strcmp( pItemDefA->GetItemBaseName(), pItemDefB->GetItemBaseName() ) < 0;
			}
			return pItemA->GetCurrentPrice( eCurrency ) < pItemB->GetCurrentPrice( eCurrency );

		case kEconStoreSortType_DevName_AToZ:
			return Q_strcmp( pItemDefA->GetItemBaseName(), pItemDefB->GetItemBaseName() ) < 0;
			
		case kEconStoreSortType_DevName_ZToA:
			return Q_strcmp( pItemDefA->GetItemBaseName(), pItemDefB->GetItemBaseName() ) > 0;

		case kEconStoreSortType_DateNewest:
		case kEconStoreSortType_DateOldest:
		{
			int iSortResult = FirstSaleDateSortComparator( &pItemA, &pItemB );

			if ( iSortResult < 0 )
				return sortType == kEconStoreSortType_DateNewest;

			if ( iSortResult > 0 )
				return sortType == kEconStoreSortType_DateOldest;

			// Intentionally fall through to sorting by localized name if our dates match.
		}
			
		case kEconStoreSortType_Name_AToZ:
		case kEconStoreSortType_Name_ZToA:
			if ( g_pVGuiLocalize )
			{
				wchar_t *wszItemNameA = g_pVGuiLocalize->Find( pItemDefA->GetItemBaseName() );
				wchar_t *wszItemNameB = g_pVGuiLocalize->Find( pItemDefB->GetItemBaseName() );
				if ( wszItemNameA && wszItemNameB )
				{
					// Note: locale-savvy string sorting uses wcscoll, not wcscmp
					return sortType == kEconStoreSortType_Name_ZToA
						 ? wcscoll( wszItemNameA, wszItemNameB ) > 0			// only sort in reverse alphabetical order if asked to -- fall-through cases uses forward order
						 : wcscoll( wszItemNameA, wszItemNameB ) < 0;
				}				
			}
			break;

		case kEconStoreSortType_ItemDefIndex:
			return pItemDefA->GetDefinitionIndex() < pItemDefB->GetDefinitionIndex();
			
		case kEconStoreSortType_ReverseItemDefIndex:
			return pItemDefB->GetDefinitionIndex() < pItemDefA->GetDefinitionIndex();
		}
	}

	// default, highest to lowest price
	return pItemA->GetCurrentPrice( eCurrency ) > pItemB->GetCurrentPrice( eCurrency );
}

bool MakeMoneyString( wchar_t *wzLocalizedPrice, uint32 unNumChars, int iPrice, ECurrency eCurrencyCode, const char* pCountryCode, bool bAlwaysDisplayFractionalPart )
{							  
	// select symbol
	const wchar_t *pchSymbol = L"";
	switch( eCurrencyCode )
	{
	case k_ECurrencyUSD:
		pchSymbol = L"$";
		break;

	case k_ECurrencyGBP:
		pchSymbol = L"\xA3";
		break;

	case k_ECurrencyEUR:
		pchSymbol = L"\x20AC";
		break;

	case k_ECurrencyRUB:
		if ( bAlwaysDisplayFractionalPart || ( iPrice % 100 ) != 0)
		{
			V_snwprintf( wzLocalizedPrice, unNumChars, L"%d,%2.2d \x440\x443\x431", iPrice / 100, abs( iPrice % 100 ) );
		}
		else
		{
			V_snwprintf( wzLocalizedPrice, unNumChars, L"%d \x440\x443\x431", iPrice / 100 );
		}
		return true;

	case k_ECurrencyBRL:
		pchSymbol = L"R$";
		break;

	default:
		AssertMsg( false, "Unknown currency code" );
		pchSymbol = L"$";
		eCurrencyCode = k_ECurrencyUSD;
		break;
	}

	if ( eCurrencyCode == k_ECurrencyEUR )		
	{
		if ( bAlwaysDisplayFractionalPart || ( iPrice % 100 ) != 0)
		{
			V_snwprintf( wzLocalizedPrice, unNumChars, L"%d,%2.2d%ls", iPrice / 100, abs( iPrice % 100 ), pchSymbol );
		}
		else
		{
			V_snwprintf( wzLocalizedPrice, unNumChars, L"%d%ls", iPrice / 100, pchSymbol );
		}
	}
	else
	{
		bool bAddUSD = k_ECurrencyUSD == eCurrencyCode && Q_strcmp( pCountryCode, "US" ) != 0;
		if ( bAlwaysDisplayFractionalPart || ( iPrice % 100 ) != 0)
		{
			V_snwprintf( wzLocalizedPrice, unNumChars, L"%ls%d.%2.2d%ls", pchSymbol, iPrice / 100, abs( iPrice % 100 ), bAddUSD ? L" USD" : L"" );
		}
		else
		{
			V_snwprintf( wzLocalizedPrice, unNumChars, L"%ls%d%ls", pchSymbol, iPrice / 100, bAddUSD ? L" USD" : L"" );
		}		
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool ShouldUseNewStore()
{
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int GetStoreVersion()
{
	return 1;
}
