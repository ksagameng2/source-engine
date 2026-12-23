

#include "cbase.h"
#include "game_item_schema.h"
#include "econ_item_interface.h"
#include "econ_item_tools.h"

bool BStringsEqual( const char *pszA, const char *pszB )
{
	if ( pszA == NULL )
		return pszB == NULL;

	if ( pszB == NULL )
		return false;

	return !V_strcmp( pszA, pszB );
}

#define WITH_COLLECTION_TOOLS	1

const unsigned int g_CapabilityApplicationMap[] =
{
															// if we have a tool that has this capability...
	// ...then we check to see if the tool target has
	// this capability

	ITEM_CAP_PAINTABLE,										// ITEM_CAP_PAINTABLE
	ITEM_CAP_NAMEABLE,										// ITEM_CAP_NAMEABLE
	ITEM_CAP_DECODABLE,										// ITEM_CAP_DECODABLE
	0,														// ITEM_CAP_UNUSED; was ITEM_CAP_CAN_MOD_SOCKET
	ITEM_CAP_CAN_CUSTOMIZE_TEXTURE,							// ITEM_CAP_CAN_CUSTOMIZE_TEXTURE
	0,														// ITEM_CAP_USABLE
	0,														// ITEM_CAP_USABLE_GC
	ITEM_CAP_CAN_GIFT_WRAP,									// ITEM_CAP_CAN_GIFT_WRAP
	0,														// ITEM_CAP_USABLE_OUT_OF_GAME
	ITEM_CAP_CAN_COLLECT,									// ITEM_CAP_CAN_COLLECT
	0,														// ITEM_CAP_CAN_CRAFT_COUNT
	0,														// ITEM_CAP_CAN_CRAFT_MARK
	ITEM_CAP_PAINTABLE_TEAM_COLORS | ITEM_CAP_PAINTABLE,	// ITEM_CAP_PAINTABLE_TEAM_COLORS
};

COMPILE_TIME_ASSERT( ARRAYSIZE( g_CapabilityApplicationMap ) == NUM_ITEM_CAPS );

//---------------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------------
bool IEconTool::ShouldDisplayQuantity( const IEconItemInterface *pTool ) const
{
	Assert( pTool );

	const GameItemDefinition_t *pItemDef = pTool->GetItemDefinition();
	if ( !pItemDef )
		return false;

	static CSchemaAttributeDefHandle pAttrDef_UnlimitedQuantity( "unlimited quantity" );
	if ( pTool->FindAttribute( pAttrDef_UnlimitedQuantity ) )
		return false;

	if ( pTool->GetQuantity() > 0 )
	{
		if ( (pItemDef->GetCapabilities() & ITEM_CAP_USABLE_GC) != 0 )
			return true;

		if ( pItemDef->IsTool() )
			return true;
	}

	return false;
}

//---------------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------------
bool CEconTool_WrappedGift::CanApplyTo( const IEconItemInterface *pTool, const IEconItemInterface *pToolSubject ) const
{
	Assert( pTool );
	Assert( pToolSubject );

	if ( pToolSubject->GetQuality() == AE_SELFMADE ||
		 pToolSubject->GetQuality() == AE_COMMUNITY ||
		 pToolSubject->GetQuality() == AE_CUSTOMIZED ||
		 pToolSubject->GetQuality() == AE_NORMAL )
	{
		return false;
	}

	// is the target item tagged to not be a part of the economy?
	if ( (pToolSubject->GetFlags() & kEconItemFlag_NonEconomy) != 0 )
		return false;

	return IEconTool::CanApplyTo( pTool, pToolSubject );
}

//---------------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------------
bool CEconTool_Collection::CanApplyTo( const IEconItemInterface *pTool, const IEconItemInterface *pToolSubject ) const
{
	Assert( pTool );
	Assert( pToolSubject );

	if ( !CEconSharedToolSupport::CanCollect( pTool, pToolSubject ) )
		return false;

	return IEconTool::CanApplyTo( pTool, pToolSubject );
}

//---------------------------------------------------------------------------------------
// Purpose: given a tool and an item to apply the tool's effects upon, return true if the
//			tool is allowed to affect the subject. This is used on the client for UI and
//			on the GC for actual application validity testing.
//---------------------------------------------------------------------------------------
/* static */ bool CEconSharedToolSupport::ToolCanApplyTo( const IEconItemInterface *pTool, const IEconItemInterface *pToolSubject )
{
	if ( pTool == NULL || pToolSubject == NULL )
		return false;

	const GameItemDefinition_t *pToolDef = pTool->GetItemDefinition();
	if ( pToolDef == NULL )
		return false;

	const GameItemDefinition_t *pToolSubjectDef = pToolSubject->GetItemDefinition();
	if ( pToolSubjectDef == NULL )
		return false;

	if ( pToolSubject->GetOrigin() == kEconItemOrigin_PreviewItem )
		return false; // Cannot modify preview items.

	if ( !ToolCanApplyToDefinition( pToolDef, pToolSubjectDef ) )
		return false;

	// If we can apply to the definition then we should be known to have valid tool data.
	// If our tool has no tool metadata then we don't allow it to be applied to anything.
	const IEconTool *pEconTool = pToolDef->GetEconTool();
	Assert( pEconTool );

	return pEconTool->CanApplyTo( pTool, pToolSubject );
}

/* static */ bool CEconSharedToolSupport::ToolCanApplyToDefinition( const GameItemDefinition_t *pToolDef, const GameItemDefinition_t *pToolSubjectDef )
{
	if ( !BStringsEqual( pToolDef->GetItemClass(), "tool" ) )
	{
		// not a tool
		return false;
	}

	// If our tool has no tool metadata then we don't allow it to be applied to anything.
	const IEconTool *pEconTool = pToolDef->GetEconTool();
	if ( !pEconTool )
		return false;

	unsigned int unToolUsageCaps = 0;
	if ( pEconTool->GetCapabilities() )
	{
		for ( unsigned int i = 0; i < NUM_ITEM_CAPS; i++ )
		{
			if ( pEconTool->GetCapabilities() & (1 << i) )
			{
				unToolUsageCaps |= g_CapabilityApplicationMap[i];
			}
		}
	}
	
	// Check for base applicability of this tool to this object.
	if ( (unToolUsageCaps & pToolSubjectDef->GetCapabilities()) == 0 )
		return false;

	// check to see if either the tool or the tool target have usage restriction
	const IEconTool *pSubjectEconTool = pToolSubjectDef->GetEconTool();

	if ( pSubjectEconTool )
	{
		// If this tool can apply to anything then we don't care about the checks below
		// making sure restrictions match.
		const char *pszToolRestriction = BStringsEqual( pEconTool->GetUsageRestriction(), "any" )
									   ? pSubjectEconTool->GetUsageRestriction()
									   : pEconTool->GetUsageRestriction();

		if ( !BStringsEqual( pszToolRestriction, pSubjectEconTool->GetUsageRestriction() ) )
			return false;
	}

	return true;
}

/* static */ bool CEconSharedToolSupport::CanCollect( const IEconItemInterface *pTool, const IEconItemInterface *pToolSubject )
{
#if WITH_COLLECTION_TOOLS
	if ( pTool == NULL || pToolSubject == NULL )
		return false;

	const GameItemDefinition_t *pToolDef = pTool->GetItemDefinition();
	if ( pToolDef == NULL )
		return false;

	int iItemSetIndex = pToolDef->GetItemSetIndex();
	if ( iItemSetIndex < 0 )
		return false;

	const CEconItemSetDefinition *pItemSet = GetItemSchema()->GetItemSetByIndex( iItemSetIndex );
	if ( !pItemSet )
		return false;

	if ( !pItemSet->m_bIsCollection )
		return false;

	// Check and see if subject is in our item set.
	for ( int i=0; i<pItemSet->m_iItemDefs.Count(); i++ )
	{
		unsigned int iIndex = pItemSet->m_iItemDefs[i];

		const CEconItemDefinition *pItemDef = GetItemSchema()->GetItemDefinition( iIndex );
		if ( !pItemDef )
			continue;

		if ( pToolSubject->GetItemDefinition()->GetDefinitionIndex() != pItemDef->GetDefinitionIndex() )
			continue; // Is the item we're trying to collect the current list element?

		// Check and see if this item is already collected.

		CEconItemAttributeDefinition* pCollectionAttrib = GetItemSchema()->GetAttributeDefinitionByName( "collection bits" );
		if ( !pCollectionAttrib )
			continue;

		float flValue = 0;
		pTool->FindAttribute( pCollectionAttrib, &flValue );
		uint32 iCollectionBits = *(int *) &flValue;

		if ( iCollectionBits & (1 << i) )
		{
			return false;
		}
		else
		{
			return true;
		}
	}
#endif // WITH_COLLECTION_TOOLS

	return false;
}

/* static */ bool CEconSharedToolSupport::CollectionCompleted( const IEconItemInterface *pTool )
{
	if ( pTool == NULL )
		return false;

	const GameItemDefinition_t *pToolDef = pTool->GetItemDefinition();
	if ( pToolDef == NULL )
		return false;

	int iItemSetIndex = pToolDef->GetItemSetIndex();
	if ( iItemSetIndex < 0 )
		return false;

	const CEconItemSetDefinition *pItemSet = GetItemSchema()->GetItemSetByIndex( iItemSetIndex );
	if ( !pItemSet )
		return false;

	if ( !pItemSet->m_bIsCollection )
		return false;

	CEconItemAttributeDefinition* pCollectionAttrib = GetItemSchema()->GetAttributeDefinitionByName( "collection bits" );
	if ( !pCollectionAttrib )
		return false;

	float flValue = 0;
	pTool->FindAttribute( pCollectionAttrib, &flValue );
	uint32 iCollectionBits = *(int *) &flValue;

	// Check and see if every item in the set has been collected.
	for ( int i=0; i<pItemSet->m_iItemDefs.Count(); i++ )
	{
		if ( (iCollectionBits & (1 << i)) == 0 )
			return false;
	}

	return true;
}