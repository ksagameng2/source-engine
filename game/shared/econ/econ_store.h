//====== Copyright ©, Valve Corporation, All rights reserved. =================
//
// Purpose: Common objects and utilities related to the in-game item store
//
//=============================================================================

#ifndef ECON_STORE_H
#define ECON_STORE_H
#ifdef _WIN32
#pragma once
#endif

#include "utlsortvector.h"
#include "vstdlib/ikeyvaluessystem.h"

//-----------------------------------------------------------------------------
// Purpose: Error code enum for purchase messages
//-----------------------------------------------------------------------------
enum EPurchaseResult
{
	k_EPurchaseResultOK	= 1,					// Success
	k_EPurchaseResultFail = 2,					// Generic error
	k_EPurchaseResultInvalidParam = 3,			// Invalid parameter
	k_EPurchaseResultInternalError = 4,			// Internal error
	k_EPurchaseResultNotApproved = 5,			// Tried to finalize a transaction that has not yet been approved
	k_EPurchaseResultAlreadyCommitted = 6,		// Tried to finalize a transaction that has already been committed
	k_EPurchaseResultUserNotLoggedIn = 7,		// User is not logged into Steam
	k_EPurchaseResultWrongCurrency = 8,			// Microtransaction's currency does not match user's wallet currency
	k_EPurchaseResultAccountError = 9,			// User's account does not exist or is temporarily unavailable
	k_EPurchaseResultInvalidItem = 10,			// User is trying to purchase an item that doesn't exist or is not for sale
	k_EPurchaseResultNotEnoughBackpackSpace = 11,	// User did not have enough backpack space

	k_EPurchaseResultInsufficientFunds = 100,	// User does not have wallet funds
	k_EPurchaseResultTimedOut = 101,			// Time limit for finalization has been exceeded
	k_EPurchaseResultAcctDisabled = 102,		// Steam account is disabled
	k_EPurchaseResultAcctCannotPurchase = 103,	// Steam account is not allowed to make a purchase
	k_EMicroTxnResultFailedFraudChecks = 104,   // Fraud checks inside of Steam failed

	k_EPurchaseResultOldPriceSheet = 150,		// Information on the purchase didn't match the current price sheet
	k_EPurchaseResultTxnNotFound = 151			// Could not find the transaction specified
};


const char *PchNameFromEPurchaseResult( EPurchaseResult ePurchaseState );

//-----------------------------------------------------------------------------
// Purpose: State of a transaction
//
// WARNING: VALUES STORED IN DATABASE. DO NOT RENUMBER!!!
//-----------------------------------------------------------------------------
enum EPurchaseState
{
	k_EPurchaseStateInvalid = 0,				// Invalid
	k_EPurchaseStateInit = 1,					// We have sent InitPurchase to Steam
	k_EPurchaseStateWaitingForAuthorization = 2, // We have gotten initial authorization from Steam. Waiting for user to authorize.
	k_EPurchaseStatePending = 3,				// We are attempting to commit the transaction
	k_EPurchaseStateComplete = 4,				// The transaction was successful
	k_EPurchaseStateFailed = 5,					// The transaction failed
	k_EPurchaseStateCanceled = 6,				// The transaction was canceled
	k_EPurchaseStateRefunded = 7,				// The transaction was refunded
	k_EPurchaseStateChargeback = 8,				// The transaction was charged back
	k_EPurchaseStateChargebackReversed = 9,		// A chargeback has failed and we got the money
};

const char *PchNameFromEPurchaseState( EPurchaseState ePurchaseState );


//-----------------------------------------------------------------------------
// Purpose: Currencies we support
//
// WARNING: VALUES STORED IN DATABASE. DO NOT RENUMBER!!!
//-----------------------------------------------------------------------------
enum ECurrency
{
	k_ECurrencyFirst = 0,
	k_ECurrencyUSD = 0,
	k_ECurrencyGBP = 1,
	k_ECurrencyEUR = 2,
	k_ECurrencyRUB = 3,
	k_ECurrencyBRL = 4,

	// Must be last
	k_ECurrencyMax = 5,

	// make this a big number so we can avoid having to move it when we add another currency type
	k_ECurrencyInvalid = 255, 
};

const char *PchNameFromECurrency( ECurrency eCurrency );	// NOTE: Defined with ENUMSTRINGS_START/ENUMSTRINGS_REVERSE macros
ECurrency ECurrencyFromName( const char *pchName );			//

inline bool BIsCurrencyValid( ECurrency eCurrency )
{
	return eCurrency >= k_ECurrencyFirst && eCurrency < k_ECurrencyMax;
}

//-----------------------------------------------------------------------------
// Purpose: Simple struct for pairing a sort type with a localization string
//-----------------------------------------------------------------------------
struct ItemSortTypeData_t
{
	const char *szSortDesc;		// localization string
	uint32		iSortType;		// maps to the GC-specific sort value
};

struct econ_store_section_t;

// Description of a single item for sale
struct econ_store_entry_t
{
	// Constructor
	econ_store_entry_t()
	{
		V_memset( m_unBaseCosts, 0, sizeof(m_unBaseCosts) );
		V_memset( m_unSaleCosts, 0, sizeof(m_unSaleCosts) );
	}

	// Copy constructor, required for the CUtlMap.  Needed to add this because CUtlVector has a private copy constructor
	econ_store_entry_t( const econ_store_entry_t &other )
	{
		m_pchCategoryTags = other.m_pchCategoryTags;
		m_vecTagIds = other.m_vecTagIds;
		m_usDefIndex = other.m_usDefIndex;
		V_memcpy( m_unBaseCosts, other.m_unBaseCosts, sizeof( m_unBaseCosts ) );
		V_memcpy( m_unSaleCosts, other.m_unSaleCosts, sizeof( m_unSaleCosts ) );
		m_usQuantity = other.m_usQuantity;
		m_bLimited = other.m_bLimited;
		m_bNew = other.m_bNew;
	}

	void InitCategoryTags( const char *pTags );	// Sets m_pchCategoryTags and initializes m_vecTagIds

	bool ShouldInsertToCategory( HKeySymbol hCategory )
	{
		return m_vecTagIds.Find( hCategory ) != m_vecTagIds.InvalidIndex();
	}

	item_definition_index_t GetItemDefinitionIndex() const
	{
		return m_usDefIndex;
	}

	bool IsOnSale( ECurrency eCurrency ) const;
#ifdef CLIENT_DLL
	bool HasDiscount( ECurrency eCurrency, item_price_t *out_punOptionalBasePrice ) const;			// returns true if we're on sale or if we're a bundle with a discounted total price
#endif // CLIENT_DLL
	item_price_t GetCurrentPrice( ECurrency eCurrency ) const;

	item_price_t GetBasePrice( ECurrency eCurrency ) const
	{
		Assert( eCurrency >= 0 && eCurrency < k_ECurrencyMax );
		if ( !( eCurrency >= 0 && eCurrency < k_ECurrencyMax ) )
			return 0;

		// Weird-looking pattern: we're making sure that the value we're about to return fits correctly
		// into the variable we're about to put it into. We do this to avoid integer conversion problems,
		// especially overflow (!) where someone changes one of the return type or the storage type but
		// not the other.
		Assert( (item_price_t)m_unBaseCosts[eCurrency] == m_unBaseCosts[eCurrency] );
		return m_unBaseCosts[eCurrency];
	}

	item_price_t GetSalePrice( ECurrency eCurrency ) const
	{
		Assert( eCurrency >= 0 && eCurrency < k_ECurrencyMax );
		if ( !( eCurrency >= 0 && eCurrency < k_ECurrencyMax ) )
			return 0;

		// Weird-looking pattern: we're making sure that the value we're about to return fits correctly
		// into the variable we're about to put it into. We do this to avoid integer conversion problems,
		// especially overflow (!) where someone changes one of the return type or the storage type but
		// not the other. 
		Assert( (item_price_t)m_unSaleCosts[eCurrency] == m_unSaleCosts[eCurrency] );
		return m_unSaleCosts[eCurrency];
	}

	uint16 GetQuantity() const
	{
		return m_usQuantity;
	}

	bool CanPreview() const
	{
		if ( Q_strstr( m_pchCategoryTags, "New" ) )
			return false;
		if ( Q_strstr( m_pchCategoryTags, "Weapons" ) )
			return true;
		return false;
	}

	void SetQuantity( uint16 usQuantity )
	{
		Assert( usQuantity > 0 );
		m_usQuantity = usQuantity;
	}

	void SetBasePrice( ECurrency eCurrency, item_price_t unPrice )
	{
		Assert( eCurrency >= 0 && eCurrency < k_ECurrencyMax );
		if ( !( eCurrency >= 0 && eCurrency < k_ECurrencyMax ) )
			return;

		Assert( unPrice > 0 );
		m_unBaseCosts[eCurrency] = unPrice;
	}

	void SetSalePrice( ECurrency eCurrency, item_price_t unPrice )
	{
		Assert( eCurrency >= 0 && eCurrency < k_ECurrencyMax );
		if ( !( eCurrency >= 0 && eCurrency < k_ECurrencyMax ) )
			return;

		// It's legal to have a sale price of zero, meaninig "this item is not on sale" in this
		// currency.
		// Assert( unPrice > 0 );
		m_unSaleCosts[eCurrency] = unPrice;
	}

	const char			   *m_pchCategoryTags;				// Category tags, e.g. "Weapons" or "Headgear+New" or "Headgear+New+Weapons"
	CUtlVector<HKeySymbol>	m_vecTagIds;					// A vector of symbols for fast comparison - parallel to the listing in m_pchCategoryTags
	item_definition_index_t	m_usDefIndex;					// DefIndex of the item
	bool					m_bLimited;						// Item is a limited sale
	bool					m_bNew;							// Item is new

private:
	// Private data so that we can check in the accessor functions that the data fits before returning it.
	item_price_t			m_unBaseCosts[k_ECurrencyMax];		// Costs of the items indexed by ECurrency -- if the items are on sale, this will be the current sale price
	item_price_t			m_unSaleCosts[k_ECurrencyMax];	// Original costs of the items indexed by ECurrency -- if the items are on sale, this will be the pre-sale price
	uint16					m_usQuantity;					// Quantity sold

};

#ifdef GC_DLL
struct econ_store_timed_sale_item_t
{
	item_definition_index_t m_unItemDef;
	float					m_fPricePercentage;	// 100.0 = regular price; 50.0 = half price
};

struct econ_store_timed_sale_t
{
	bool m_bSaleCurrentlyActive;				// set in ::UpdatePricesForTimedSales()
	CUtlConstString m_sIdentifier;				// can't point to memory in the base KV because we toss it afterwards
	RTime32	m_SaleStartTime;
	RTime32	m_SaleEndTime;
	CUtlVector<econ_store_timed_sale_item_t> m_vecSaleItems;

	// Work around protected default vector constructor.
	econ_store_timed_sale_t() { }
	econ_store_timed_sale_t( const econ_store_timed_sale_t& other )
		: m_bSaleCurrentlyActive( other.m_bSaleCurrentlyActive )
		, m_sIdentifier( other.m_sIdentifier )
		, m_SaleStartTime( other.m_SaleStartTime )
		, m_SaleEndTime( other.m_SaleEndTime )
	{
		m_vecSaleItems.CopyArray( other.m_vecSaleItems.Base(), other.m_vecSaleItems.Count() );
	}
};
#endif // GC_DLL

// sort by price highest to lowest
class CEconStoreEntryLess
{
public:
	bool Less( const uint16& lhs, const uint16& rhs, void *pContext );
};

// Description of one tab in the store
struct econ_store_section_t
{
	econ_store_section_t() { V_memset( this, 0, sizeof( econ_store_section_t ) ); }

	int GetNumSubcategories() const { return m_vecSubcategories.Count(); }
	bool HasSubcategories() const { return m_vecSubcategories.Count() > 1; }

	bool		m_bIsHome;					// Home page?
	const char *m_pchName;					// Name of the tab
	const char *m_pchPageClass;				// Code class of the store page.
	const char *m_pchSortType;				// How to sort the page.
	const char *m_pchPageRes;				// Res file to use for the page.
	CUtlVector<HKeySymbol>	m_vecSubcategories;	// A list of keys for subcategories
	CUtlStringList			m_vecSubcategoryNames;	// Parallel to m_vecSubcategories
	CUtlSortVector<uint16, CEconStoreEntryLess>	m_vecEntries;		// Vector of items for sale
};

// Spend xxx amount of money, get a free item from the loot list
struct store_promotion_spend_for_free_item_t
{
	const CEconLootListDefinition *m_pLootList;
	uint16	m_rgusPriceThreshold[k_ECurrencyMax];	// Price threshold to get an item from the loot list indexed by ECurrency
};


//-----------------------------------------------------------------------------
// Purpose: Class that represents what's currently for sale in TF
//-----------------------------------------------------------------------------
typedef enum
{
	kEconStoreSortType_Price_HighestToLowest = 0,
	kEconStoreSortType_Price_LowestToHighest = 1,
	kEconStoreSortType_DevName_AToZ = 2,
	kEconStoreSortType_DevName_ZToA = 3,
	kEconStoreSortType_Name_AToZ = 4,
	kEconStoreSortType_Name_ZToA = 5,
	kEconStoreSortType_ItemDefIndex = 6,
	kEconStoreSortType_ReverseItemDefIndex = 7,
	kEconStoreSortType_DateNewest = 8,
	kEconStoreSortType_DateOldest = 9,
} eEconStoreSortType;

class CEconStorePriceSheet
{
public:
	typedef CUtlMap<item_definition_index_t, econ_store_entry_t> StoreEntryMap_t;

	CEconStorePriceSheet();
	~CEconStorePriceSheet();

	bool InitFromKV( KeyValues *pKVPrices );

	// Gets or sets the version stamp. This is just a number the GC can use
	// to know if the client is in sync without sending it down on every
	// request.
	RTime32 GetVersionStamp( void ) const { return m_RTimeVersionStamp; }
	void SetVersionStamp( RTime32 stamp ) { m_RTimeVersionStamp = stamp; }

	const CUtlVector<econ_store_section_t> &GetContents() const { return m_vecContents; }
	const econ_store_entry_t *GetEntry( item_definition_index_t usDefIndex ) const;
#ifdef GC_DLL
	econ_store_entry_t *GetEntryWriteable( item_definition_index_t usDefIndex );
#endif // GC_DLL
	int	GetNumSections( void ) { return m_vecContents.Count(); }
	const econ_store_section_t *GetSection( int i ) { Assert(i >= 0 && i < m_vecContents.Count()); return &m_vecContents[i]; }
	const econ_store_section_t *GetFeaturedItems( void ) { return &m_FeaturedItems; }

	const StoreEntryMap_t &GetEntries() const { return m_mapEntries; }

	uint32 GetFeaturedItemIndex() const { return m_unFeaturedItemIndex; }
	void SetFeaturedItemIndex( uint32 unIdx ) { m_unFeaturedItemIndex = unIdx; }

	void SetEconStoreSortType( eEconStoreSortType eType ) { m_eEconStoreSortType = eType; }
	eEconStoreSortType GetEconStoreSortType() { return m_eEconStoreSortType; }

	const store_promotion_spend_for_free_item_t *GetStorePromotion_SpendForFreeItem() const { return &m_StorePromotionSpendForFreeItem; }
	CEconItemDefinition * GetStorePromotion_FirstTimePurchaseItem() const { return m_pStorePromotionFirstTimePurchaseItem; }

	uint32 GetPreviewPeriod() const { return m_unPreviewPeriod; }
	uint32 GetBonusDiscountPeriod() const { return m_unBonusDiscountPeriod; }
	float GetPreviewPeriodDiscount() const { return m_flPreviewPeriodDiscount; }

#ifdef GC_DLL
	void UpdatePricesForTimedSales( const RTime32 curTime );
	void DumpTimeSaleState( const RTime32 curTime ) const;
#endif // GC_DLL

private:
	void InitEntryFromKV( KeyValues *pKVEntry );
	void InitSection( econ_store_section_t *pSection, KeyValues *pKVTab );
#ifdef GC_DLL
	bool InitTimedSaleEntryFromKV( KeyValues *pKVTimedSaleEntry );
	bool VerifyTimedSaleEntries();
#endif // GC_DLL

private:
	void Clear();
	
	KeyValues	*m_pKVRaw;
	RTime32		m_RTimeVersionStamp;
	econ_store_section_t	m_FeaturedItems;		// Special section, not a tab, kept outside m_vecContents
	CUtlVector<econ_store_section_t> m_vecContents;
	StoreEntryMap_t m_mapEntries;
	store_promotion_spend_for_free_item_t m_StorePromotionSpendForFreeItem;
	CEconItemDefinition* m_pStorePromotionFirstTimePurchaseItem;
#ifdef GC_DLL
	CUtlVector<econ_store_timed_sale_t> m_vecTimedSales;
#endif // GC_DLL

	// changes based on experiments
	uint32	m_unFeaturedItemIndex;
	eEconStoreSortType m_eEconStoreSortType;

	uint32 m_unPreviewPeriod;
	uint32 m_unBonusDiscountPeriod;
	float m_flPreviewPeriodDiscount;
};

bool MakeMoneyString( wchar_t *wzLocalizedPrice, uint32 unNumChars, int iPrice, ECurrency eCurrencyCode, const char* pCountryCode, bool bAlwaysDisplayFractionalPart = false );

bool ShouldUseNewStore();
int GetStoreVersion();

#endif // ECON_STORE_H
