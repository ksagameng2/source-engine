
#include "cbase.h"
#include "econ_item_interface.h"
#include "rtime.h"

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
static bool IsTemporaryItem( const IEconItemInterface *pItem )
{
	Assert( pItem );

	// store preview items are also temporary
	if ( pItem->GetOrigin() == kEconItemOrigin_PreviewItem )
		return true;

	// any item with an expiration date is temporary
	static CSchemaAttributeDefHandle pAttrib_ExpirationDate( "expiration date" );
	if ( pAttrib_ExpirationDate && pItem->FindAttribute( pAttrib_ExpirationDate ) )
		return true;

	return false;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
bool IEconItemInterface::IsTradable() const
{
	if ( GetItemDefinition() == NULL )
		return false;

	// check attributes
	static CSchemaAttributeDefHandle pAttrib_TradableAfter( "tradable after date" );
	static CSchemaAttributeDefHandle pAttrib_AlwaysTradable( "always tradable" );
	static CSchemaAttributeDefHandle pAttrib_CannotTrade( "cannot trade" );

	Assert( pAttrib_TradableAfter != NULL );
	Assert( pAttrib_AlwaysTradable != NULL );
	Assert( pAttrib_CannotTrade != NULL );

	if ( pAttrib_TradableAfter == NULL || pAttrib_AlwaysTradable == NULL || pAttrib_CannotTrade == NULL )
		return false;

	RTime32 rtTimestamp = 0;
	if ( FindAttribute( pAttrib_TradableAfter, (float *)&rtTimestamp ) )
	{
		if ( rtTimestamp > CRTime::RTime32TimeCur() )
			return false;
	}

	if ( FindAttribute( pAttrib_AlwaysTradable ) )
		return true;

	if ( FindAttribute( pAttrib_CannotTrade ) )
		return false;

	// items gained in this way are not tradable
	switch ( GetOrigin() )
	{
	case kEconItemOrigin_Invalid:
	case kEconItemOrigin_Achievement:
	case kEconItemOrigin_Foreign:
	case kEconItemOrigin_PreviewItem:
	case kEconItemOrigin_SteamWorkshopContribution:
		return false;
	}

	// certain quality levels are not tradable
	if ( GetQuality() >= AE_COMMUNITY && GetQuality() <= AE_SELFMADE )
		return false;

	// explicitly marked cannot trade?
	if ( ( kEconItemFlags_CheckFlags_CannotTrade & GetFlags() ) != 0 )
		return false;

	// tagged to not be a part of the economy?
	if ( ( kEconItemFlag_NonEconomy & GetFlags() ) != 0 )
		return false;

	return true;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
bool IEconItemInterface::IsUsableInCrafting() const
{
	if ( GetItemDefinition() == NULL )
		return false;

	// check attribute
	static CSchemaAttributeDefHandle pAttrib_AlwaysUsableInCraft( "always tradable" );
	Assert( pAttrib_AlwaysUsableInCraft );

	if ( FindAttribute( pAttrib_AlwaysUsableInCraft ) )
		return true;

	// temporary items (items that will expire for any reason) cannot be turned into
	// permanent items
	if ( IsTemporaryItem( this ) )
		return false;

	// explicitly marked not usable in crafting?
	if ( ( kEconItemFlags_CheckFlags_NotUsableInCrafting & GetFlags() ) != 0 )
		return false;

	// items gained in this way are not craftable
	switch ( GetOrigin() )
	{
	case kEconItemOrigin_Invalid:
	case kEconItemOrigin_Foreign:
	case kEconItemOrigin_Purchased:
	case kEconItemOrigin_StorePromotion:
	case kEconItemOrigin_SteamWorkshopContribution:
		return false;
	}

	// certain quality levels are not craftable
	if ( GetQuality() >= AE_COMMUNITY && GetQuality() <= AE_SELFMADE )
		return false;

	// tagged to not be a part of the economy?
	if ( ( kEconItemFlag_NonEconomy & GetFlags() ) != 0 )
		return false;

	return true;
}
