//====== Copyright ?, Valve Corporation, All rights reserved. =======
//
// Purpose: EconItemSchema: Defines a schema for econ items
//
//=============================================================================

#include "cbase.h"
#include "econ_item_schema.h"
#include "tier1/fmtstr.h"
#include "tier2/tier2.h"
#include "filesystem.h"
#include "schemainitutils.h"
#include "gcsdk/gcsdk_auto.h"
#include "rtime.h"

// Only used for startup testing.
#include "econ_item_tools.h"

#if defined(CLIENT_DLL) || defined(GAME_DLL)
#include "econ_item_system.h"
#include "econ_item.h"
#include "activitylist.h"
#endif

#ifdef GC_DLL
#include "gcgamebase.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"




using namespace GCSDK;


CEconItemSchema & GEconItemSchema()
{
#if defined( EXTERNALTESTS_DLL )
	static CEconItemSchema g_econItemSchema;
	return g_econItemSchema;
#elif defined( GC_DLL )
	return *GEconManager()->GetItemSchema();
#else
	return *ItemSystem()->GetItemSchema();
#endif
}

const char *g_szDropTypeStrings[] =
{
	"",		 // Blank and none mean the same thing: stay attached to the body.
	"none",
	"drop",	 // The item drops off the body.
	"break", // Not implemented, but an example of a type that could be added.
};

const char *g_TeamVisualSections[TEAM_VISUAL_SECTIONS] = 
{
	"visuals",		// TF_TEAM_UNASSIGNED. Visual changes applied to both teams.
	NULL,			// TF_TEAM_SPECTATOR. Unused.
	"visuals_red",	// TF_TEAM_RED
	"visuals_blu",	// TF_TEAM_BLUE
};

#if defined(CLIENT_DLL) || defined(GAME_DLL)
// Used to convert strings to ints for wearable animation types
const char *g_WearableAnimTypeStrings[NUM_WAP_TYPES] =
{
	"on_spawn",			// WAP_ON_SPAWN,
	"start_building",	// WAP_START_BUILDING,
	"stop_building",	// WAP_STOP_BUILDING,
};
#endif

const char *g_AttributeDescriptionFormats[] =
{
	"value_is_percentage",				// ATTDESCFORM_VALUE_IS_PERCENTAGE,
	"value_is_inverted_percentage",		// ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE
	"value_is_additive",				// ATTDESCFORM_VALUE_IS_ADDITIVE
	"value_is_additive_percentage",		// ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE
	"value_is_or",						// ATTDESCFORM_VALUE_IS_OR
	"value_is_date",					// ATTDESCFORM_VALUE_IS_DATE
	"value_is_account_id",				// ATTDESCFORM_VALUE_IS_ACCOUNT_ID
	"value_is_particle_index",			// ATTDESCFORM_VALUE_IS_PARTICLE_INDEX -> Could change to "string index"
	"value_is_item_def",				// ATTDESCFORM_VALUE_IS_ITEM_DEF
};

const char *g_EffectTypes[NUM_EFFECT_TYPES] =
{
	"neutral",		// ATTRIB_EFFECT_NEUTRAL = 0,
	"positive",		// ATTRIB_EFFECT_POSITIVE,
	"negative",		// ATTRIB_EFFECT_NEGATIVE,
};

//-----------------------------------------------------------------------------
// Purpose: Set the capabilities bitfield based on whether the entry is true/false.
//-----------------------------------------------------------------------------
const char *g_Capabilities[] =
{
	"paintable",				// ITEM_CAP_PAINTABLE
	"nameable",					// ITEM_CAP_NAMEABLE
	"decodable",				// ITEM_CAP_DECODABLE
	"unused",					// ITEM_CAP_UNUSED
	"can_customize_texture",	// ITEM_CAP_CAN_CUSTOMIZE_TEXTURE
	"usable",					// ITEM_CAP_USABLE
	"usable_gc",				// ITEM_CAP_USABLE_GC
	"can_gift_wrap",			// ITEM_CAP_CAN_GIFT_WRAP
	"usable_out_of_game",		// ITEM_CAP_USABLE_OUT_OF_GAME
	"can_collect",				// ITEM_CAP_CAN_COLLECT
	"can_craft_count",			// ITEM_CAP_CAN_CRAFT_COUNT
	"can_craft_mark",			// ITEM_CAP_CAN_CRAFT_MARK
	"paintable_team_colors",	// ITEM_CAP_PAINTABLE_TEAM_COLORS
};

static void ParseCapability( item_capabilities_t &capsBitfield, KeyValues* pEntry )
{
	COMPILE_TIME_ASSERT( ARRAYSIZE(g_Capabilities) == NUM_ITEM_CAPS );
	int idx = StringFieldToInt(  pEntry->GetName(), g_Capabilities, ARRAYSIZE(g_Capabilities) );
	if ( idx < 0 )
	{
		return;
	}
	int bit = 1 << idx;
	if ( pEntry->GetBool() )
	{
		(int&)capsBitfield |= bit;
	}
	else
	{
		(int&)capsBitfield &= ~bit;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEconItemQualityDefinition::CEconItemQualityDefinition( void )
:	m_nValue( INT_MAX ),
m_unWeight( 0 ),
m_unMinAttrs( 0 ),
m_unMaxAttrs( 0 ),
m_unLevelsPerChance( UINT_MAX ),
m_bExplicitMatchesOnly( false ),
m_unMinLevel( 0 ),
m_unMaxLevel( 0 ),
m_bCanSupportSet( false )
{
}


//-----------------------------------------------------------------------------
// Purpose:	Copy constructor
//-----------------------------------------------------------------------------
CEconItemQualityDefinition::CEconItemQualityDefinition( const CEconItemQualityDefinition &that )
{
	(*this) = that;
}


//-----------------------------------------------------------------------------
// Purpose:	Operator=
//-----------------------------------------------------------------------------
CEconItemQualityDefinition &CEconItemQualityDefinition::operator=( const CEconItemQualityDefinition &rhs )
{
	m_nValue = rhs.m_nValue; 
	m_strName =	rhs.m_strName; 
	m_unWeight = rhs.m_unWeight; 
	m_unMinAttrs = rhs.m_unMinAttrs; 
	m_unMaxAttrs = rhs.m_unMaxAttrs; 
	m_unLevelsPerChance = rhs.m_unLevelsPerChance; 
	m_bExplicitMatchesOnly = rhs.m_bExplicitMatchesOnly;
	m_unMinLevel = rhs.m_unMinLevel;
	m_unMaxLevel = rhs.m_unMaxLevel;
	m_bCanSupportSet = rhs.m_bCanSupportSet;

	return *this;
}


//-----------------------------------------------------------------------------
// Purpose:	Initialize the quality definition
// Input:	pKVQuality - The KeyValues representation of the quality
//			schema - The overall item schema for this attribute
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemQualityDefinition::BInitFromKV( KeyValues *pKVQuality, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{

	m_nValue = pKVQuality->GetInt( "value", -1 );
	m_strName = pKVQuality->GetName();	
	m_unWeight = pKVQuality->GetInt( "weight" );
	m_unMinAttrs = pKVQuality->GetInt( "minAttrs" );
	m_unMaxAttrs = pKVQuality->GetInt( "maxAttrs" );
	m_unLevelsPerChance = pKVQuality->GetInt( "levelsPerAttrChance" );
	m_bExplicitMatchesOnly = pKVQuality->GetBool( "requiresExplicitMatch" );
	m_unMinLevel = pKVQuality->GetInt( "minLevel" );
	m_unMaxLevel = pKVQuality->GetInt( "maxLevel" );
	m_bCanSupportSet = pKVQuality->GetBool( "canSupportSet" );
#ifdef GC_DLL
	m_strHexColor = pKVQuality->GetString( "hexColor" );
#endif // GC_DLL

	// Check for required fields
	SCHEMA_INIT_CHECK( 
		NULL != pKVQuality->FindKey( "value" ), 
		CFmtStr( "Quality definition %s: Missing required field \"value\"", pKVQuality->GetName() ) );

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	return SCHEMA_INIT_SUCCESS();
#endif // GC_DLL

	SCHEMA_INIT_CHECK( 
		NULL != pKVQuality->FindKey( "weight" ), 
		CFmtStr( "Quality definition %s: Missing required field \"weight\"", pKVQuality->GetName() ) );

	SCHEMA_INIT_CHECK( 
		NULL != pKVQuality->FindKey( "minAttrs" ), 
		CFmtStr( "Quality definition %s: Missing required field \"minAttrs\"", pKVQuality->GetName() ) );

	SCHEMA_INIT_CHECK( 
		NULL != pKVQuality->FindKey( "maxAttrs" ), 
		CFmtStr( "Quality definition %s: Missing required field \"maxAttrs\"", pKVQuality->GetName() ) );

	SCHEMA_INIT_CHECK( 
		NULL != pKVQuality->FindKey( "levelsPerAttrChance" ), 
		CFmtStr( "Quality definition %s: Missing required field \"levelsPerAttrChance\"", pKVQuality->GetName() ) );

	// Check for data consistency
	SCHEMA_INIT_CHECK( 
		0 != Q_stricmp( GetName(), "any" ), 
		CFmtStr( "Quality definition any: The quality name \"any\" is a reserved keyword and cannot be used." ) );

	SCHEMA_INIT_CHECK( 
		m_nValue != k_unItemQuality_Any, 
		CFmtStr( "Quality definition %s: Invalid value (%d). It is reserved for Any", GetName(), k_unItemQuality_Any ) );

	SCHEMA_INIT_CHECK( 
		m_nValue >= 0, 
		CFmtStr( "Quality definition %s: \"value\" must be greater than or equal to 0", GetName() ) );

	SCHEMA_INIT_CHECK( 
		pKVQuality->GetInt( "weight" ) >= 0, 
		CFmtStr( "Quality definition %s: \"weight\" must be greater than or equal to 0", GetName() ) );

	SCHEMA_INIT_CHECK( 
		pKVQuality->GetInt( "minAttrs" ) >= 0, 
		CFmtStr( "Quality definition %s: \"minAttrs\" must be greater than or equal to 0", GetName() ) );

	SCHEMA_INIT_CHECK( 
		pKVQuality->GetInt( "maxAttrs" ) >= 0, 
		CFmtStr( "Quality definition %s: \"maxAttrs\" must be greater than or equal to 0", GetName() ) );

	SCHEMA_INIT_CHECK( 
		pKVQuality->GetInt( "levelsPerAttrChance" ) > 0, 
		CFmtStr( "Quality definition %s: \"levelsPerAttrChance\" must be greater than 0", GetName() ) );

	SCHEMA_INIT_CHECK( 
		m_unMaxAttrs >= m_unMinAttrs, 
		CFmtStr( "Quality definition %s: \"minAttrs\" must be greater than or equal to \"maxAttrs\"", GetName() ) );

	bool bHasMinLevel = (pKVQuality->FindKey("minLevel") != NULL);
	bool bHasMaxLevel = (pKVQuality->FindKey("maxLevel") != NULL);
	if ( bHasMinLevel )
	{
		SCHEMA_INIT_CHECK( 
			pKVQuality->GetInt( "minLevel" ) >= 0, 
			CFmtStr( "Quality definition %s: \"minLevel\" must be greater than or equal to 0", GetName() ) );
	}

	if ( bHasMaxLevel )
	{
		SCHEMA_INIT_CHECK( 
			pKVQuality->GetInt( "maxLevel" ) >= 0, 
			CFmtStr( "Quality definition %s: \"maxLevel\" must be greater than or equal to 0", GetName() ) );
	}

	if ( bHasMinLevel || bHasMaxLevel )
	{
		SCHEMA_INIT_CHECK( 
			pKVQuality->GetInt( "minLevel" ) <= pKVQuality->GetInt( "maxLevel" ), 
			CFmtStr( "Quality definition %s: \"maxLevel\" must be greater than or equal to  \"minLevel\"", GetName() ) );
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CEconColorDefinition::BInitFromKV( KeyValues *pKVColor, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	m_strName		= pKVColor->GetName();
	m_strColorName	= pKVColor->GetString( "color_name" );
#ifdef GC_DLL
	m_strHexColor	= pKVColor->GetString( "hex_color" );
#endif // GC_DLL

	SCHEMA_INIT_CHECK(
		!m_strColorName.IsEmpty(),
		CFmtStr( "Quality definition %s: missing \"color_name\"", GetName() ) );

#ifdef GC_DLL
	SCHEMA_INIT_CHECK(
		!m_strHexColor.IsEmpty(),
		CFmtStr( "Quality definition %s: missing \"hex_color\"", GetName() ) );
#endif // GC_DLL

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
CEconItemSetDefinition::CEconItemSetDefinition( void )
{
	m_bIsCollection = false;
}

//-----------------------------------------------------------------------------
// Purpose:	Copy constructor
//-----------------------------------------------------------------------------
CEconItemSetDefinition::CEconItemSetDefinition( const CEconItemSetDefinition &that )
{
	(*this) = that;
}

//-----------------------------------------------------------------------------
// Purpose:	Operator=
//-----------------------------------------------------------------------------
CEconItemSetDefinition &CEconItemSetDefinition::operator=( const CEconItemSetDefinition &other )
{
	m_pszName = other.m_pszName;
	m_pszLocalizedName = other.m_pszLocalizedName;
	m_iItemDefs = other.m_iItemDefs;
	m_iAttributes = other.m_iAttributes;
	m_iBundleItemDef = other.m_iBundleItemDef;
	m_bIsCollection = other.m_bIsCollection;

	return *this;
}

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
bool CEconItemSetDefinition::BInitFromKV( KeyValues *pKVItemSet, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors )
{
	m_pszName = pKVItemSet->GetName();

	m_iBundleItemDef = 0;
	const char *pszBundleName = pKVItemSet->GetString( "store_bundle" );
	if ( pszBundleName && pszBundleName[0] )
	{
		CEconItemDefinition *pDef = pschema.GetItemDefinitionByName( pszBundleName );
		if ( pDef )
		{
			m_iBundleItemDef = pDef->GetDefinitionIndex();
		}

		SCHEMA_INIT_CHECK( 
			pDef != NULL,
			CFmtStr( "Item Set %s: Bundle definition \"%s\" was not found", m_pszName, pszBundleName ) );
	}

	FOR_EACH_SUBKEY( pKVItemSet, pKVSetItem )
	{
		const char *pszName = pKVSetItem->GetName();

		if ( !Q_strcmp( pszName, "name" ) )
		{
			m_pszLocalizedName = pKVSetItem->GetString();
		}
		else if ( !Q_strcmp( pszName, "is_collection" ) )
		{
			m_bIsCollection = pKVSetItem->GetBool();
		}
		else if ( !Q_strcmp( pszName, "items" ) )
		{
			FOR_EACH_SUBKEY( pKVSetItem, pKVItem )
			{
				pszName = pKVItem->GetName();

				int iDef = 0;

				CEconItemDefinition *pDef = pschema.GetItemDefinitionByName( pszName );
				if ( pDef )
				{
					iDef = pDef->GetDefinitionIndex();
				}

				SCHEMA_INIT_CHECK( 
					pDef != NULL,
					CFmtStr( "Item set %s: Item definition \"%s\" was not found", m_pszName, pszName ) );

				m_iItemDefs.AddToTail( iDef );
			}
		}
		else if ( !Q_strcmp( pszName, "attributes" ) )
		{
			FOR_EACH_SUBKEY( pKVSetItem, pKVAttribute )
			{
				pszName = pKVAttribute->GetName();

				const CEconItemAttributeDefinition *pDef = pschema.GetAttributeDefinitionByName( pszName );
//				SCHEMA_INIT_CHECK( 
//					pDef != NULL,
//					CFmtStr( "Item set %s: Attribute definition \"%s\" was not found", m_pszName, pszName ) );

				if ( pDef )
				{
					int iIndex = m_iAttributes.AddToTail();
					m_iAttributes[iIndex].m_iAttribDefIndex = pDef->GetDefinitionIndex();
					m_iAttributes[iIndex].m_flValue = pKVAttribute->GetFloat( "value" );
				}
			}
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
CEconLootListDefinition::CEconLootListDefinition( void )
{
#ifdef GC_DLL
	m_flTotalWeight = 0;
	m_bPublicListContents = true;
#endif
}

//-----------------------------------------------------------------------------
// Purpose:	Copy constructor
//-----------------------------------------------------------------------------
CEconLootListDefinition::CEconLootListDefinition( const CEconLootListDefinition &that )
{
	(*this) = that;
}

//-----------------------------------------------------------------------------
// Dtor
//-----------------------------------------------------------------------------
CEconLootListDefinition::~CEconLootListDefinition( void )
{
#ifdef GC_DLL
	m_RandomAttribs.PurgeAndDeleteElements();
#endif
}


//-----------------------------------------------------------------------------
// Purpose:	Operator=
//-----------------------------------------------------------------------------
CEconLootListDefinition &CEconLootListDefinition::operator=( const CEconLootListDefinition &other )
{
	m_pszName = other.m_pszName;
	m_iItemDefs = other.m_iItemDefs;
#ifdef GC_DLL
	m_bPublicListContents = other.m_bPublicListContents;
	m_flTotalWeight = other.m_flTotalWeight;
	m_flWeights = other.m_flWeights;
	m_AdditionalDrops = other.m_AdditionalDrops;
	
	for ( int i=0; i<other.m_RandomAttribs.Count(); ++i )
	{
		random_attrib_t* rattr = new random_attrib_t;
		rattr->m_flChanceOfRandomAttribute = other.m_RandomAttribs[i]->m_flChanceOfRandomAttribute;
		rattr->m_flTotalAttributeWeight = other.m_RandomAttribs[i]->m_flTotalAttributeWeight;
		rattr->m_RandomAttributes = other.m_RandomAttribs[i]->m_RandomAttributes;
		m_RandomAttribs.AddToTail( rattr );
	}
#endif // GC_DLL

	return *this;
}

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
bool CEconLootListDefinition::BInitFromKV( KeyValues *pKVLootList, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors )
{
	m_pszName = pKVLootList->GetName();

	FOR_EACH_SUBKEY( pKVLootList, pKVListItem )
	{
		const char *pszName = pKVListItem->GetName();

#ifdef GC_DLL
		if ( !Q_strcmp( pszName, "random_attributes" ) )
		{
			// We've found the random attribute block. Parse it.
			SCHEMA_INIT_CHECK( 
				NULL != pKVListItem->FindKey( "chance" ), 
				CFmtStr( "Loot List %s: Missing required field \"chance\" in the \"random_attributes\" block.", m_pszName ) );

			random_attrib_t* randomAttrib = new random_attrib_t;

			randomAttrib->m_flChanceOfRandomAttribute = pKVListItem->GetFloat( "chance" );
			randomAttrib->m_flTotalAttributeWeight = 0;

			FOR_EACH_TRUE_SUBKEY( pKVListItem, pKVAttribute )
			{
				pszName = pKVAttribute->GetName();

				if ( !Q_strcmp( pszName, "chance" ) )
					continue;

				const CEconItemAttributeDefinition *pDef = pschema.GetAttributeDefinitionByName( pszName );
				SCHEMA_INIT_CHECK( 
					pDef != NULL,
					CFmtStr( "Loot list %s: Attribute definition \"%s\" was not found", m_pszName, pszName ) );

				if ( pDef )
				{
					lootlist_attrib_t lootListAttrib;

					SCHEMA_INIT_SUBSTEP( lootListAttrib.BInitFromKV( m_pszName, pKVAttribute, pschema, pVecErrors ) );

					randomAttrib->m_flTotalAttributeWeight += lootListAttrib.m_flWeight;

					randomAttrib->m_RandomAttributes.AddToTail( lootListAttrib );
				}
			}

			m_RandomAttribs.AddToTail( randomAttrib );

			continue;
		}
		else if ( !Q_strcmp( pszName, "public_list_contents" ) )
		{
			m_bPublicListContents = pKVListItem->GetBool( NULL, true );
			continue;
		}
		else if ( !Q_strcmp( pszName, "additional_drop" ) )
		{
			float		fChance		 = pKVListItem->GetFloat( "chance", 0.0f );
			bool		bPremiumOnly = pKVListItem->GetBool( "premium_only", false );
			const char *pszLootList	 = pKVListItem->GetString( "loot_list", "" );

			SCHEMA_INIT_CHECK(
				fChance > 0.0f && fChance <= 1.0f,
				CFmtStr( "Loot list %s: Invalid \"additional_drop\" chance %.2f", m_pszName, fChance ) );

			SCHEMA_INIT_CHECK(
				pszLootList && pszLootList[0],
				CFmtStr( "Loot list %s: Missing \"additional_drop\" loot list name", m_pszName ) );

			if ( pszLootList )
			{
				const CEconLootListDefinition *pLootListDef = pschema.GetLootListByName( pszLootList );
				SCHEMA_INIT_CHECK(
					pLootListDef,
					CFmtStr( "Loot list %s: Invalid \"additional_drop\" loot list \"%s\"", m_pszName, pszLootList ) );

				if ( pLootListDef )
				{
					loot_list_additional_drop_t additionalDrop = { fChance, bPremiumOnly, pszLootList };
					m_AdditionalDrops.AddToTail( additionalDrop );
				}
			}
			continue;
		}
#endif // GC_DLL

		int iDef = 0;
		// First, see if we've got a loot list name, for embedded loot lists
		int iIdx = 0;
		if ( pschema.GetLootListByName( pszName, &iIdx ) )
		{
			// HACKY: Store loot list indices as negatives, starting from -1, because 0 is a valid item index
			iDef = 0 - 1 - iIdx;
		}
		else
		{
			// Not a loot list. See if it's an item index. Check the first character.
			if ( pszName[0] >= '0' && pszName[0] <= '9' )
			{
				iDef = atoi( pszName );
			}
			else
			{
				// Not a number. See if we can find an item def with a matching name.
				CEconItemDefinition *pDef = pschema.GetItemDefinitionByName( pszName );
				if ( pDef )
				{
					iDef = pDef->GetDefinitionIndex();
				}

				SCHEMA_INIT_CHECK( 
					pDef != NULL,
					CFmtStr( "Loot list %s: Item definition \"%s\" was not found", m_pszName, pszName ) );
			}
		}

		// Make sure we never put non-enabled items into loot lists
		if ( iDef > 0 )
		{
			const CEconItemDefinition *pItemDef = pschema.GetItemDefinition( iDef );
			SCHEMA_INIT_CHECK( 
				pItemDef != NULL,
				CFmtStr( "Loot list %s: Item definition index \"%s\" (%d) was not found", m_pszName, pszName, iDef ) );

#ifdef GC_DLL
			if ( pItemDef )
			{
				SCHEMA_INIT_CHECK( 
					true == pItemDef->BEnabled(), 
					CFmtStr( "Loot list %s: Item definition \"%s\" (%d) isn't enabled, not allowed in loot lists", m_pszName, pItemDef->GetDefinitionName(), iDef ) );
			}
#endif // GC_DLL
		}

		m_iItemDefs.AddToTail( iDef );
#ifdef GC_DLL
		float fItemWeight = pKVListItem->GetFloat();
		SCHEMA_INIT_CHECK( 
			fItemWeight > 0.0f,
			CFmtStr( "Loot list %s: Item definition index \"%s\" (%d) has invalid weight %.2f", m_pszName, pszName, fItemWeight ) );

		m_flWeights.AddToTail( fItemWeight );
		m_flTotalWeight += fItemWeight;
#endif // GC_DLL
	}

	return SCHEMA_INIT_SUCCESS();
}

#ifdef GC_DLL
//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
bool CEconLootListDefinition::GenerateSingleRollRandomItems( const CEconGameAccount *pGameAccount, const CEconSharedObjectCache *pSOCache, CUtlVector<CEconItem *> *out_pvecItems ) const
{
	Assert( pGameAccount );
	Assert( pSOCache );
	Assert( out_pvecItems );

	bool bCreatedItems = false;

	// Roll to see what item we get from this loot list.
	CEconItem *pPrimaryItem = GenerateSingleRollSingleItem( pGameAccount, kInternalFlag_IgnoreAdditionalLootLists );
	if ( pPrimaryItem )
	{
		bCreatedItems = true;
		out_pvecItems->AddToTail( pPrimaryItem );
	}
	
	// Do we have additional drops?	
	FOR_EACH_VEC( m_AdditionalDrops, i )
	{
		if ( !bCreatedItems )
			break;

		// Does this only apply to premium accounts?
		if ( m_AdditionalDrops[i].m_bPremiumOnly && pSOCache->GetIsFreeAccount() )
			continue;

		// Random chance is in the range 0-1 so generate a value in that range to "roll".
		if ( RandomFloat( 0.0f, 1.0f ) > m_AdditionalDrops[i].m_fChance )
			continue;

		// Roll!
		const CEconLootListDefinition *pLootListDef = GetItemSchema()->GetLootListByName( m_AdditionalDrops[i].m_pszLootListDefName );
		Assert( pLootListDef );

		bCreatedItems &= pLootListDef->GenerateSingleRollRandomItems( pGameAccount, pSOCache, out_pvecItems );
	}

	// If we failed to create some items, we might still have created some before those failures. In that case, clean up
	// whatever items we already created.
	if ( !bCreatedItems )
	{
		out_pvecItems->PurgeAndDeleteElements();
	}

	Assert( bCreatedItems == (out_pvecItems->Count() > 0) );

	return bCreatedItems;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItem *CEconLootListDefinition::GenerateSingleRollSingleItem( const CEconGameAccount *pGameAccount, EInternalArg eAdditionalLootListsBehavior /* = kInternalFlag_ErrorOnAdditionalLootLists */ ) const
{
	Assert( pGameAccount );
	Assert( eAdditionalLootListsBehavior == kInternalFlag_ErrorOnAdditionalLootLists || eAdditionalLootListsBehavior == kInternalFlag_IgnoreAdditionalLootLists );

	// Make sure we aren't trying to generate single item from a loot list that's going to try to produce multiple
	// items.
	if ( eAdditionalLootListsBehavior == kInternalFlag_ErrorOnAdditionalLootLists &&
		 m_AdditionalDrops.Count() > 0 )
	{
		EmitError( SPEW_GC, "Loot list %s: GenerateSingleRollSingleItem() called but additional drops are specified.\n", GetName() );
		return NULL;
	}

	// Roll to see what item drops.
	float flRand = RandomFloat(0.f, 1.f) * m_flTotalWeight;

	float flAccum = 0.f;
	for ( int i=0; i<m_flWeights.Count(); ++i )
	{
		flAccum += m_flWeights[i];
		if ( flRand <= flAccum )
		{
			int iItemDef = m_iItemDefs[i];

			CEconItem *pItem = NULL;

			if ( iItemDef >= 0 )
			{
				// Got the item definition. Now generate the item.
				pItem = GEconManager()->GetItemFactory().CreateSpecificItem( pGameAccount, iItemDef );
			}
			else
			{
				// In the case where iItemDef is negative, it's a nested loot list. Ask that list to choose an item.
				// HACKY: Store loot list indices as negatives, starting from -1, because 0 is a valid item index
				int iLLIndex = (iItemDef * -1) - 1;
				const CEconLootListDefinition *pLL = GetItemSchema()->GetLootListByIndex( iLLIndex );
				if ( pLL )
				{
					pItem = pLL->GenerateSingleRollSingleItem( pGameAccount );
				}
			}

			// Did we generate an item? Assign additional properties if so.
			if ( pItem )
			{
				const CEconItemDefinition *pItemDef = pItem->GetItemDefinition();
				if ( pItemDef )
				{
					pItem->SetQuantity( max( 1, pItemDef->GetDefaultDropQuantity() ) );
				}

				// Attach our own attributes as well. Allows lootlists to append attributes to items generated by nested lootlists.
				// We intentionally don't do this below because we don't want to include additional drops.
				AttachLootListAttributes( pGameAccount, pItem );
			}

			// This might return NULL if we failed to generate an item. We want to abort here in any event so that we only
			// attempt to generate a single item.
			return pItem;
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconLootListDefinition::AttachLootListAttributes( const CEconGameAccount *pGameAccount, CEconItem *pItem ) const
{
	static CSchemaAttributeDefHandle pAttr_ElevateQuality( "elevate quality" );

	for ( int i=0; i<m_RandomAttribs.Count(); ++i )
	{
		const random_attrib_t* rattr = m_RandomAttribs[i];
		if ( rattr->m_flChanceOfRandomAttribute && RandomFloat() <= rattr->m_flChanceOfRandomAttribute )
		{
			// We're attaching a random attribute. Determine which attribute.
			float flRand = RandomFloat(0.f, 1.f) * rattr->m_flTotalAttributeWeight;
			float flAccum = 0.f;
			for ( int iAttrib = 0; iAttrib < rattr->m_RandomAttributes.Count(); ++iAttrib )
			{
				const lootlist_attrib_t& randomAttrib = rattr->m_RandomAttributes[iAttrib];

				flAccum += randomAttrib.m_flWeight;
				if ( flRand <= flAccum )
				{
					// Special-case the elevate-quality attribute.
					if ( pAttr_ElevateQuality &&
						 randomAttrib.m_staticAttrib.iDefIndex == pAttr_ElevateQuality->GetDefinitionIndex() )
					{
						pItem->SetQuality( (int)randomAttrib.m_staticAttrib.flValue );
					}

					// Even if we got the elevate-quality attribute, leave it in the list so as to avoid breaking
					// backwards compatability with the older code bits (crate opening, bundles).
					const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinition( randomAttrib.m_staticAttrib.iDefIndex );	
					if ( pAttrDef )
					{
						// Custom attribute initialization code?
						if ( randomAttrib.m_staticAttrib.m_pszCustomLogic )
						{
							const uint32 unAttrValue = GEconManager()->GetItemFactory().RunAttribCustomValueGenerator( pGameAccount, randomAttrib.m_staticAttrib.flValue, randomAttrib.m_staticAttrib.m_pszCustomLogic );
							pItem->AddCustomIntAttribute( pAttrDef->GetDefinitionIndex(), unAttrValue );
						}
						else if ( pAttrDef->IsStoredAsInteger() )
						{
							pItem->AddCustomIntAttribute( pAttrDef->GetDefinitionIndex(), randomAttrib.m_staticAttrib.flValue );
						}
						else
						{
							pItem->AddCustomAttribute( pAttrDef->GetDefinitionIndex(), randomAttrib.m_staticAttrib.flValue );
						}
					}

					break;
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CEconLootListDefinition::lootlist_attrib_t::BInitFromKV( const char *pszContext, KeyValues *pKVKey, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors )
{
	SCHEMA_INIT_SUBSTEP( m_staticAttrib.BInitFromKV( pszContext, pKVKey, pschema, pVecErrors ) );

	SCHEMA_INIT_CHECK(
		pKVKey->FindKey( "weight" ),
		CFmtStr( "Loot definition %s: Attribute \"%s\" missing required 'weight' field", pszContext, pKVKey->GetName() ) );

	m_flWeight = pKVKey->GetFloat( "weight" );

	return SCHEMA_INIT_SUCCESS();
}
#endif // GC_DLL

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEconCraftingRecipeDefinition::CEconCraftingRecipeDefinition( void )
{
	m_nDefIndex = 0;
}

//-----------------------------------------------------------------------------
// Purpose:	Initialize the attribute definition
// Input:	pKVAttribute - The KeyValues representation of the attribute
//			schema - The overall item schema for this attribute
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconCraftingRecipeDefinition::BInitFromKV( KeyValues *pKVRecipe, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	m_nDefIndex = Q_atoi( pKVRecipe->GetName() );
	
	// Check for required fields
	SCHEMA_INIT_CHECK( 
		NULL != pKVRecipe->FindKey( "input_items" ), 
		CFmtStr( "Recipe definition %d: Missing required field \"input_items\"", m_nDefIndex ) );

	SCHEMA_INIT_CHECK( 
		NULL != pKVRecipe->FindKey( "output_items" ), 
		CFmtStr( "Recipe definition %d: Missing required field \"output_items\"", m_nDefIndex ) );

	m_bDisabled = pKVRecipe->GetBool( "disabled" );
	m_strName = pKVRecipe->GetString( "name" );	
	m_strN_A = pKVRecipe->GetString( "n_A" );	 
	m_strDescInputs = pKVRecipe->GetString( "desc_inputs" );	
	m_strDescOutputs = pKVRecipe->GetString( "desc_outputs" );	 
	m_strDI_A = pKVRecipe->GetString( "di_A" );	 
	m_strDI_B = pKVRecipe->GetString( "di_B" );	 
	m_strDI_C = pKVRecipe->GetString( "di_C" );	 
	m_strDO_A = pKVRecipe->GetString( "do_A" );	 
	m_strDO_B = pKVRecipe->GetString( "do_B" );	 
	m_strDO_C = pKVRecipe->GetString( "do_C" );	 

	m_bRequiresAllSameClass = pKVRecipe->GetBool( "all_same_class" );
	m_bRequiresAllSameSlot = pKVRecipe->GetBool( "all_same_slot" );
	m_iCacheClassUsageForOutputFromItem = pKVRecipe->GetInt( "add_class_usage_to_output", -1 );
	m_iCacheSlotUsageForOutputFromItem = pKVRecipe->GetInt( "add_slot_usage_to_output", -1 );
	m_iCacheSetForOutputFromItem = pKVRecipe->GetInt( "add_set_to_output", -1 );
	m_bAlwaysKnown = pKVRecipe->GetBool( "always_known", true );
	m_bPremiumAccountOnly = pKVRecipe->GetBool( "premium_only", false );
	m_iCategory = (recipecategories_t)StringFieldToInt( pKVRecipe->GetString("category"), g_szRecipeCategoryStrings, ARRAYSIZE(g_szRecipeCategoryStrings) );

	// Read in all the input items
	KeyValues *pKVInputItems = pKVRecipe->FindKey( "input_items" );
	if ( NULL != pKVInputItems )
	{
		FOR_EACH_TRUE_SUBKEY( pKVInputItems, pKVInputItem )
		{
			int index = m_InputItemsCriteria.AddToTail();
			SCHEMA_INIT_SUBSTEP( m_InputItemsCriteria[index].BInitFromKV( pKVInputItem, pschema ) );

			// Recipes ignore the enabled flag when generating items
			m_InputItemsCriteria[index].SetIgnoreEnabledFlag( true );

			index = m_InputItemDupeCounts.AddToTail();
			m_InputItemDupeCounts[index] = atoi( pKVInputItem->GetName() );
		}
	}

	// Read in all the output items
	KeyValues *pKVOutputItems = pKVRecipe->FindKey( "output_items" );
	if ( NULL != pKVOutputItems )
	{
		FOR_EACH_TRUE_SUBKEY( pKVOutputItems, pKVOutputItem )
		{
			int index = m_OutputItemsCriteria.AddToTail();
			SCHEMA_INIT_SUBSTEP( m_OutputItemsCriteria[index].BInitFromKV( pKVOutputItem, pschema ) );

			// Recipes ignore the enabled flag when generating items
			m_OutputItemsCriteria[index].SetIgnoreEnabledFlag( true );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose: Serializes the criteria to and from messages
//-----------------------------------------------------------------------------
bool CEconCraftingRecipeDefinition::BSerializeToMsg( CSOItemRecipe & msg ) const
{
	msg.set_def_index( m_nDefIndex );
	msg.set_name( m_strName );
	msg.set_n_a( m_strN_A );
	msg.set_desc_inputs( m_strDescInputs );
	msg.set_desc_outputs( m_strDescOutputs );
	msg.set_di_a( m_strDI_A );
	msg.set_di_b( m_strDI_B );
	msg.set_di_c( m_strDI_C );
	msg.set_do_a( m_strDO_A );
	msg.set_do_b( m_strDO_B );
	msg.set_do_c( m_strDO_C );
	msg.set_requires_all_same_class( m_bRequiresAllSameClass );
	msg.set_requires_all_same_slot( m_bRequiresAllSameSlot );
	msg.set_class_usage_for_output( m_iCacheClassUsageForOutputFromItem );
	msg.set_slot_usage_for_output( m_iCacheSlotUsageForOutputFromItem );
	msg.set_set_for_output( m_iCacheSetForOutputFromItem );

	FOR_EACH_VEC( m_InputItemsCriteria, i )
	{
		CSOItemCriteria *pCrit = msg.add_input_items_criteria();
		if ( !m_InputItemsCriteria[i].BSerializeToMsg( *pCrit ) )
			return false;
	}

	FOR_EACH_VEC( m_InputItemDupeCounts, i )
	{
		msg.add_input_item_dupe_counts( m_InputItemDupeCounts[i] );
	}

	FOR_EACH_VEC( m_OutputItemsCriteria, i )
	{
		CSOItemCriteria *pCrit = msg.add_output_items_criteria();
		if ( !m_OutputItemsCriteria[i].BSerializeToMsg( *pCrit ) )
			return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Serializes the criteria to and from messages
//-----------------------------------------------------------------------------
bool CEconCraftingRecipeDefinition::BDeserializeFromMsg( const CSOItemRecipe & msg )
{
	m_nDefIndex = msg.def_index();
	m_strName = msg.name().c_str();
	m_strN_A = msg.n_a().c_str();
	m_strDescInputs = msg.desc_inputs().c_str();
	m_strDescOutputs = msg.desc_outputs().c_str();
	m_strDI_A = msg.di_a().c_str();
	m_strDI_B = msg.di_b().c_str();
	m_strDI_C = msg.di_c().c_str();
	m_strDO_A = msg.do_a().c_str();
	m_strDO_B = msg.do_b().c_str();
	m_strDO_C = msg.do_c().c_str();

	m_bRequiresAllSameClass = msg.requires_all_same_class();
	m_bRequiresAllSameSlot = msg.requires_all_same_slot();
	m_iCacheClassUsageForOutputFromItem = msg.class_usage_for_output();
	m_iCacheSlotUsageForOutputFromItem = msg.slot_usage_for_output();
	m_iCacheSetForOutputFromItem = msg.set_for_output();

	// Read how many input items there are
	uint32 unCount = msg.input_items_criteria_size();
	m_InputItemsCriteria.SetSize( unCount );
	for ( uint32 i = 0; i < unCount; i++ )
	{
		if ( !m_InputItemsCriteria[i].BDeserializeFromMsg( msg.input_items_criteria( i ) ) )
			return false;
	}

	// Read how many input item dupe counts there are
	unCount = msg.input_item_dupe_counts_size();
	m_InputItemDupeCounts.SetSize( unCount );
	for ( uint32 i = 0; i < unCount; i++ )
	{
		m_InputItemDupeCounts[i] = msg.input_item_dupe_counts( i );
	}

	// Read how many output items there are
	unCount = msg.output_items_criteria_size();
	m_OutputItemsCriteria.SetSize( unCount );
	for ( uint32 i = 0; i < unCount; i++ )
	{
		if ( !m_OutputItemsCriteria[i].BDeserializeFromMsg( msg.output_items_criteria( i ) ) )
			return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Returns true if the vector contains a set of items that matches the inputs for this recipe
//			Note it will fail if the vector contains extra items that aren't needed.
//
//-----------------------------------------------------------------------------
bool CEconCraftingRecipeDefinition::ItemListMatchesInputs( CUtlVector<CEconItem*> *vecCraftingItems, KeyValues *out_pkvCraftParams, bool bIgnoreSlop, CUtlVector<uint64> *vecChosenItems ) const
{
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
int CEconCraftingRecipeDefinition::GetTotalInputItemsRequired( void ) const
{
	int iCount = 0;
	FOR_EACH_VEC( m_InputItemsCriteria, i )
	{
		if ( m_InputItemDupeCounts[i] )
		{
			iCount += m_InputItemDupeCounts[i];
		}
		else
		{
			iCount++;
		}
	}
	return iCount;
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition::CEconItemAttributeDefinition( void )
:	m_pKVAttribute( NULL ),
	m_unMinAttributeLevel( 0 ),
	m_unMaxAttributeLevel( 100 ),
	m_flMinValue( 0.0f ),
	m_flMaxValue( 0.0f ),
	m_flTotalWeight( 0.0f ),
	m_bHidden( false ),
	m_bWebSchemaOutputForced( false ),
	m_bStoredAsInteger( false ),
	m_iEffectType( ATTRIB_EFFECT_NEUTRAL ),
	m_pszAffixText( NULL ),
	m_iAffixPosition( 0 ),
	m_iDescriptionFormat( 0 ),
	m_pszDescriptionString( NULL ),
	m_pszArmoryDesc( NULL ),
	m_iScore( 0 ),
	m_iRandomClassMatch( 0 ),
	m_pszGroupRequired( NULL ),
	m_pszDefinitionName( NULL ),
	m_pszAttributeClass( NULL )
#if defined(CLIENT_DLL) || defined(GAME_DLL) || defined(GC)
  , m_iszAttributeClass( NULL_STRING )
#endif
{
}


//-----------------------------------------------------------------------------
// Purpose:	Copy constructor
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition::CEconItemAttributeDefinition( const CEconItemAttributeDefinition &that )
{
	(*this) = that;
}


//-----------------------------------------------------------------------------
// Purpose:	Operator=
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition &CEconItemAttributeDefinition::operator=( const CEconItemAttributeDefinition &rhs )
{
	m_nDefIndex = rhs.m_nDefIndex;
	m_unMinAttributeLevel = rhs.m_unMinAttributeLevel;
	m_unMaxAttributeLevel = rhs.m_unMaxAttributeLevel;
	m_flMinValue = rhs.m_flMinValue;
	m_flMaxValue = rhs.m_flMaxValue;
	m_flTotalWeight = rhs.m_flTotalWeight;
	m_flWeights = rhs.m_flWeights;
	m_vecValidValues = rhs.m_vecValidValues;
	m_bHidden = rhs.m_bHidden;
	m_bWebSchemaOutputForced = rhs.m_bWebSchemaOutputForced;
	m_bStoredAsInteger = rhs.m_bStoredAsInteger;
	m_bInstanceData = rhs.m_bInstanceData;
	m_iEffectType = rhs.m_iEffectType;
	m_pszAffixText = rhs.m_pszAffixText;
	m_iAffixPosition = rhs.m_iAffixPosition;
	m_iDescriptionFormat = rhs.m_iDescriptionFormat;
	m_pszDescriptionString = rhs.m_pszDescriptionString;
	m_pszArmoryDesc = rhs.m_pszArmoryDesc;
	m_iScore = rhs.m_iScore;
	m_iRandomClassMatch = rhs.m_iRandomClassMatch;
	m_pszGroupRequired = rhs.m_pszGroupRequired;
	m_pszDefinitionName = rhs.m_pszDefinitionName;
	m_pszAttributeClass = rhs.m_pszAttributeClass;
#if defined(CLIENT_DLL) || defined(GAME_DLL) || defined(GC)
	m_iszAttributeClass = rhs.m_iszAttributeClass;
#endif

	m_pKVAttribute = NULL;
	if ( NULL != rhs.m_pKVAttribute )
	{
		m_pKVAttribute = rhs.m_pKVAttribute->MakeCopy();

		// Re-assign string pointers
		m_pszDefinitionName = m_pKVAttribute->GetString("name");
		m_pszDescriptionString = m_pKVAttribute->GetString( "description_string", NULL );
		m_pszArmoryDesc = m_pKVAttribute->GetString( "armory_desc", NULL );
		m_pszGroupRequired = m_pKVAttribute->GetString( "group", NULL );
		m_pszAttributeClass = m_pKVAttribute->GetString( "attribute_class", NULL );

		Assert( V_strcmp( m_pszDefinitionName, rhs.m_pszDefinitionName ) == 0 );
		Assert( V_strcmp( m_pszDescriptionString, rhs.m_pszDescriptionString ) == 0 );
		Assert( V_strcmp( m_pszArmoryDesc, rhs.m_pszArmoryDesc ) == 0 );
		Assert( V_strcmp( m_pszGroupRequired, rhs.m_pszGroupRequired ) == 0 );
		Assert( V_strcmp( m_pszAttributeClass, rhs.m_pszAttributeClass ) == 0 );
	}
	else
	{
		Assert( m_pszDefinitionName == NULL && m_pszDescriptionString == NULL );
		Assert( m_pszArmoryDesc == NULL && m_pszGroupRequired == NULL );
		Assert( m_pszAttributeClass == NULL );
	}
	return *this;
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition::~CEconItemAttributeDefinition( void )
{
	if ( m_pKVAttribute )
		m_pKVAttribute->deleteThis();
	m_pKVAttribute = NULL;
}


//-----------------------------------------------------------------------------
// Purpose:	Initialize the attribute definition
// Input:	pKVAttribute - The KeyValues representation of the attribute
//			schema - The overall item schema for this attribute
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemAttributeDefinition::BInitFromKV( KeyValues *pKVAttribute, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	m_pKVAttribute = pKVAttribute->MakeCopy();
	m_nDefIndex = Q_atoi( m_pKVAttribute->GetName() );
	m_unMinAttributeLevel = m_pKVAttribute->GetInt( "min_alevel", pschema.GetMinLevel() );
	m_unMaxAttributeLevel = m_pKVAttribute->GetInt( "max_alevel", pschema.GetMaxLevel() );
	m_flMinValue = m_pKVAttribute->GetFloat( "min_value" );
	m_flMaxValue = m_pKVAttribute->GetFloat( "max_value" );

	m_pszDefinitionName = m_pKVAttribute->GetString("name");
	m_bHidden = m_pKVAttribute->GetInt( "hidden", 0 ) != 0;
	m_bWebSchemaOutputForced = m_pKVAttribute->GetInt( "force_output_description", 0 ) != 0;
	m_bStoredAsInteger = m_pKVAttribute->GetInt( "stored_as_integer", 0 ) != 0;
	m_iScore = m_pKVAttribute->GetInt( "score", 0 );
	m_iRandomClassMatch = m_pKVAttribute->GetInt( "class_match", 0 );
	m_iEffectType = (attrib_effect_types_t)StringFieldToInt( m_pKVAttribute->GetString("effect_type"), g_EffectTypes, ARRAYSIZE(g_EffectTypes) );
	m_iDescriptionFormat = StringFieldToInt( m_pKVAttribute->GetString("description_format"), g_AttributeDescriptionFormats, ARRAYSIZE(g_AttributeDescriptionFormats) );
	m_pszDescriptionString = m_pKVAttribute->GetString( "description_string", NULL );
	m_pszArmoryDesc = m_pKVAttribute->GetString( "armory_desc", NULL );
	m_pszGroupRequired = m_pKVAttribute->GetString( "group", NULL );
	m_pszAttributeClass = m_pKVAttribute->GetString( "attribute_class", NULL );
	m_bInstanceData = pKVAttribute->GetBool( "instance_data", false );

	// These aren't used right now, so lets not waste memory storing them
	//m_pszAffixText = m_pKVAttribute->GetString( "affix_text", NULL );
	//m_iAffixPosition = m_pKVAttribute->GetInt( "affix_position", NULL );

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	m_iszAttributeClass = NULL_STRING;
#endif

	// Check for required fields
	SCHEMA_INIT_CHECK( 
		NULL != m_pKVAttribute->FindKey( "name" ), 
		CFmtStr( "Attribute definition %s: Missing required field \"name\"", m_pKVAttribute->GetName() ) );

#ifdef GC_DLL
	SCHEMA_INIT_CHECK( 
		NULL != m_pKVAttribute->FindKey( "group" ), 
		CFmtStr( "Attribute definition %s: Missing required field \"group\"", GetDefinitionName() ) );

	KeyValues *pKVValidValues = m_pKVAttribute->FindKey( "valid_values" );
	if ( pKVValidValues )
	{
		FOR_EACH_SUBKEY( pKVValidValues, pKVValue )
		{
			float flValue = atof( pKVValue->GetName() );
			float flWeight = pKVValue->GetFloat();

			m_vecValidValues.AddToTail( flValue );
			m_flWeights.AddToTail( flWeight );
			m_flTotalWeight += flWeight;
		}
	}
	else
	{
		SCHEMA_INIT_CHECK( 
			NULL != m_pKVAttribute->FindKey( "min_value" ), 
			CFmtStr( "Attribute definition %s: Missing required field \"min_value\"", GetDefinitionName() ) );

		SCHEMA_INIT_CHECK( 
			NULL != m_pKVAttribute->FindKey( "max_value" ), 
			CFmtStr( "Attribute definition %s: Missing required field \"max_value\"", GetDefinitionName() ) );
	}

	// Check value ranges
	SCHEMA_INIT_CHECK( 
		m_pKVAttribute->GetInt( "min_alevel" ) >= 0, 
		CFmtStr( "Attribute definition %s: \"min_alevel\" must be greater than or equal to 0", GetDefinitionName() ) );

	SCHEMA_INIT_CHECK( 
		m_pKVAttribute->GetInt( "max_alevel" ) >= 0, 
		CFmtStr( "Attribute definition %s: \"max_alevel\" must be greater than or equal to 0", GetDefinitionName() ) );

	// Check for data consistency
	SCHEMA_INIT_CHECK( 
		m_unMinAttributeLevel >= pschema.GetMinLevel(), 
		CFmtStr( "Attribute definition %s: min_alevel (%d) must be greater or equal to the Minimum Item Level (%d)", GetDefinitionName(), m_unMinAttributeLevel, pschema.GetMinLevel() ) );

	SCHEMA_INIT_CHECK( 
		m_unMinAttributeLevel <= m_unMaxAttributeLevel, 
		CFmtStr( "Attribute definition %s: max_alevel (%d) must be greater or equal to min_alevel (%d)", GetDefinitionName(), m_unMaxAttributeLevel, m_unMinAttributeLevel ) );

	SCHEMA_INIT_CHECK( 
		m_unMaxAttributeLevel <= pschema.GetMaxLevel(), 
		CFmtStr( "Attribute definition %s: max_alevel (%d) must be less than or equal to Maximum Item Level (%d)", GetDefinitionName(), m_unMaxAttributeLevel, pschema.GetMaxLevel() ) );
#endif // GC_DLL

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
bool CEconItemAttributeDefinition::IsValueInvalid( float flValue ) const
{
	return ( flValue < min( m_flMinValue, m_flMaxValue ) || flValue > max( m_flMinValue, m_flMaxValue ) );
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
float CEconItemAttributeDefinition::GenerateRandomValue( void ) const
{
	// If we have fixed valid values, use them.
	if ( m_vecValidValues.Count() )
	{
		float flRand = RandomFloat(0.f, 1.f) * m_flTotalWeight;
		float flAccum = 0.f;
		for ( int i=0; i<m_flWeights.Count(); ++i )
		{
			flAccum += m_flWeights[i];
			if ( flRand <= flAccum )
				return m_vecValidValues[i];
		}
	}

	return RandomFloat( m_flMinValue, m_flMaxValue );
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
float CEconItemAttributeDefinition::GetLinearValue( float flRatio ) const
{
	// If we have valid values, 
	if ( m_vecValidValues.Count() )
		return GenerateRandomValue();

	return ( m_flMinValue + ((m_flMaxValue - m_flMinValue) * flRatio) );
}

//-----------------------------------------------------------------------------
// Purpose:	Constructor
//-----------------------------------------------------------------------------
CEconItemDefinition::CEconItemDefinition( void )
:	m_pKVItem( NULL ),
m_bEnabled( false ),
m_unMinItemLevel( 0 ),
m_unMaxItemLevel( 100 ),
m_iArmoryRemap( 0 ),
m_iStoreRemap( 0 ),
m_nItemQuality( k_unItemQuality_Any ),
m_nForcedItemQuality( k_unItemQuality_Any ),
m_nDefaultDropQuantity( 1 ),
m_pProxyCriteria( NULL ),
m_bLoadOnDemand( false ),
m_pTool( NULL ),
m_rtExpiration( 0 ),
m_BundleInfo( NULL ),
m_unNumConcreteItems( 0 ),
m_nPopularitySeed( 0 ),
m_pszDefinitionName( NULL ),
m_pszItemClassname( NULL ),
m_pszClassToken( NULL ),
m_pszSlotToken( NULL ),
m_pszItemBaseName( NULL ),
m_pszItemTypeName( NULL ),
m_pszItemDesc( NULL ),
m_pszArmoryDesc( NULL ),
m_pszInventoryModel( NULL ),
m_pszInventoryImage( NULL ),
m_pszHolidayRestriction( NULL ),
m_iSubType( 0 ),
m_pszBaseDisplayModel( NULL ),
m_pszWorldDisplayModel( NULL ),
m_pszWorldExtraWearableModel( NULL ),
m_pszBrassModelOverride( NULL ),
m_bHideBodyGroupsDeployedOnly( false ),
m_bAttachToHands( false ),
m_bAttachToHandsVMOnly( false ),
m_bProperName( false ),
m_bFlipViewModel( false ),
m_bActAsWearable( false ),
m_iDropType( 1 ),
m_bHidden( false ),
m_bShouldShowInArmory( false ),
m_bBaseItem( false ),
m_pszItemLogClassname( NULL ),
m_pszItemIconClassname( NULL ),
m_pszDatabaseAuditTable( NULL ),
m_bImported( false ),
m_pszItemSet( NULL ),
m_pszArmoryRemap( NULL ),
m_pszStoreRemap( NULL )
{
	for ( int team = 0; team < TEAM_VISUAL_SECTIONS; team++ )
	{
		m_PerTeamVisuals[team] = NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEconItemDefinition::~CEconItemDefinition( void )
{
	if ( m_pKVItem )
		m_pKVItem->deleteThis();
	m_pKVItem = NULL;
	delete m_pProxyCriteria;
	delete m_pTool;
	delete m_BundleInfo;
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose: Stomp our base data with extra testing data specified by the player
//-----------------------------------------------------------------------------
bool CEconItemDefinition::BInitFromTestItemKVs( int iNewDefIndex, KeyValues *pKVItem, CEconItemSchema &pschema )
{
	// The KeyValues are stored in the player entity, so we can cache our name there

	m_nDefIndex = iNewDefIndex;

	bool bTestingExistingItem = pKVItem->GetInt( "test_existing_item", 0 ) != 0;
	if ( !bTestingExistingItem )
	{
		m_pszDefinitionName = pKVItem->GetString( "name", NULL );
		m_pszItemBaseName = pKVItem->GetString( "name", NULL );

#ifdef CLIENT_DLL
		pKVItem->SetString( "name", VarArgs("Test Item %d", iNewDefIndex) );
#else
		pKVItem->SetString( "name", UTIL_VarArgs("Test Item %d", iNewDefIndex) );
#endif

		m_pszBaseDisplayModel = pKVItem->GetString( "model_player", NULL );
		m_bAttachToHands = pKVItem->GetInt( "attach_to_hands", 0 ) != 0;

		BInitVisualBlockFromKV( pKVItem, pschema );
	}

	// Handle attributes
	m_vecStaticAttributes.Purge();
	int iPaintCanIndex = pKVItem->GetInt("paintcan_index", 0);
	if ( iPaintCanIndex )
	{
		const CEconItemDefinition *pCanDef = pschema.GetItemDefinition(iPaintCanIndex);
		if ( pCanDef && pCanDef->GetRawDefinition() )
		{
			KeyValues *pAttribs = pCanDef->GetRawDefinition()->FindKey( "attributes" );
			if ( pAttribs )
			{
				KeyValues *pRGBAttrib = pAttribs->FindKey( "set item tint RGB" );
				if ( pRGBAttrib )
				{
					float flRGBVal = pRGBAttrib->GetFloat( "value", -1 );
					if ( flRGBVal != -1 )
					{
						const CEconItemAttributeDefinition *pAttrDef = pschema.GetAttributeDefinitionByName( "set item tint RGB" );
						if ( pAttrDef )
						{
							int iIndex = m_vecStaticAttributes.AddToTail();
							m_vecStaticAttributes[iIndex].iDefIndex = pAttrDef->GetDefinitionIndex();
							m_vecStaticAttributes[iIndex].bForceGCToGenerate = false;
							m_vecStaticAttributes[iIndex].m_pszCustomLogic = NULL;
							m_vecStaticAttributes[iIndex].flValue = flRGBVal;
						}
					}
				}
			}
		}
	}

	int iUnusualEffectIndex = pKVItem->GetInt( "unusual_index", 0 );
	if ( iUnusualEffectIndex )
	{
		const attachedparticlesystem_t *pSystem = ItemSystem()->GetItemSchema()->GetAttributeControlledParticleSystem( iUnusualEffectIndex );
		if ( pSystem )
		{
			const CEconItemAttributeDefinition *pAttrDef = pschema.GetAttributeDefinitionByName( "attach particle effect" );
			if ( pAttrDef )
			{
				int iIndex = m_vecStaticAttributes.AddToTail();
				m_vecStaticAttributes[iIndex].iDefIndex = pAttrDef->GetDefinitionIndex();
				m_vecStaticAttributes[iIndex].bForceGCToGenerate = false;
				m_vecStaticAttributes[iIndex].m_pszCustomLogic = NULL;
				m_vecStaticAttributes[iIndex].flValue = iUnusualEffectIndex;
			}
		}
	}

	return true;
}
#endif

//-----------------------------------------------------------------------------
// Purpose: Handle parsing the per-team visual block from the keyvalues
//-----------------------------------------------------------------------------
void CEconItemDefinition::BInitVisualBlockFromKV( KeyValues *pKVItem, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors )
{
	// Visuals
	for ( int team = 0; team < TEAM_VISUAL_SECTIONS; team++ )
	{
		m_PerTeamVisuals[team] = NULL;

		if ( !g_TeamVisualSections[team] )
			continue;

		KeyValues *pVisualsKV = pKVItem->FindKey( g_TeamVisualSections[team] );
		if ( pVisualsKV )
		{
			perteamvisuals_t *pVisData = new perteamvisuals_t();
#if defined(CLIENT_DLL) || defined(GAME_DLL)
			KeyValues *pKVEntry = pVisualsKV->GetFirstSubKey();
			while ( pKVEntry )
			{
				const char *pszEntry = pKVEntry->GetName();

				if ( !Q_stricmp( pszEntry, "attached_models" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVAttachedModelData )
					{
						int iAtt = pVisData->m_AttachedModels.AddToTail();
						pVisData->m_AttachedModels[iAtt].m_iModelDisplayFlags = pKVAttachedModelData->GetInt( "model_display_flags", kAttachedModelDisplayFlag_MaskAll );
						pVisData->m_AttachedModels[iAtt].m_pszModelName = pKVAttachedModelData->GetString( "model", NULL );
					}
				}
				else if ( !Q_stricmp( pszEntry, "attached_particlesystem" ) )
				{
					int iAtt = pVisData->m_AttachedParticles.AddToTail();
					pVisData->m_AttachedParticles[iAtt].pszSystemName = pKVEntry->GetString( "system", NULL );
					pVisData->m_AttachedParticles[iAtt].pszAttachmentName = pKVEntry->GetString( "attachment", NULL );
					pVisData->m_AttachedParticles[iAtt].bFollowRootBone = pKVEntry->GetBool( "attach_to_rootbone" );
					pVisData->m_AttachedParticles[iAtt].iCustomType = 0;
				}
				else if ( !Q_stricmp( pszEntry, "custom_particlesystem2" ) )
				{
					int iAtt = pVisData->m_AttachedParticles.AddToTail();
					pVisData->m_AttachedParticles[iAtt].pszSystemName = pKVEntry->GetString( "system", NULL );
					pVisData->m_AttachedParticles[iAtt].iCustomType = 2;
				}
				else if ( !Q_stricmp( pszEntry, "custom_particlesystem" ) )
				{
					int iAtt = pVisData->m_AttachedParticles.AddToTail();
					pVisData->m_AttachedParticles[iAtt].pszSystemName = pKVEntry->GetString( "system", NULL );
					pVisData->m_AttachedParticles[iAtt].iCustomType = 1;
				}
				else if ( !Q_stricmp( pszEntry, "animation" ) )
				{
					int iAtt = pVisData->m_Animations.AddToTail();
					pVisData->m_Animations[iAtt].iActivity = -2;	// We can't look it up yet, the activity list hasn't been populated.
					pVisData->m_Animations[iAtt].pszActivity = pKVEntry->GetString( "activity", NULL );

					const char* playback = pKVEntry->GetString( "playback" );
					if ( playback )
					{
						pVisData->m_Animations[iAtt].iPlayback = (wearableanimplayback_t)StringFieldToInt( pKVEntry->GetString("playback"), g_WearableAnimTypeStrings, ARRAYSIZE(g_WearableAnimTypeStrings) );
					}

					pVisData->m_Animations[iAtt].iReplacement = kActivityLookup_Unknown;
					pVisData->m_Animations[iAtt].pszReplacement = pKVEntry->GetString( "replacement", NULL );

					pVisData->m_Animations[iAtt].pszSequence = pKVEntry->GetString( "sequence", NULL );
					pVisData->m_Animations[iAtt].pszScene = pKVEntry->GetString( "scene", NULL );
					pVisData->m_Animations[iAtt].pszRequiredItem = pKVEntry->GetString( "required_item", NULL );
				}
				else if ( !Q_stricmp( pszEntry, "player_bodygroups" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVBodygroupKey )
					{
						const char *pszBodygroupName = pKVBodygroupKey->GetName();
						int iValue = pKVBodygroupKey->GetInt();

						// Track bodygroup information for this item in particular.
						pVisData->m_ModifiedBodyGroupNames.Insert( pszBodygroupName, iValue );

						// Track global schema state.
						pschema.AssignDefaultBodygroupState( pszBodygroupName, iValue );
					}
				}
				else if ( !Q_stricmp( pszEntry, "skin" ) )
				{
					pVisData->iSkin = pKVEntry->GetInt();
				}
				else if ( !Q_stricmp( pszEntry, "use_per_class_bodygroups" ) )
				{
					pVisData->bUsePerClassBodygroups = pKVEntry->GetBool();
				}
				else if ( !Q_stricmp( pszEntry, "muzzle_flash" ) )
				{
					pVisData->pszMuzzleFlash = pKVEntry->GetString();
				}
				else if ( !Q_stricmp( pszEntry, "tracer_effect" ) )
				{
					pVisData->pszTracerEffect = pKVEntry->GetString();
				}
				else if ( !Q_stricmp( pszEntry, "particle_effect" ) )
				{
					pVisData->pszParticleEffect = pKVEntry->GetString();
				}
				else if ( !Q_strnicmp( pszEntry, "custom_sound", 12 ) )			// intentionally comparing prefixes
				{
					int iIndex = 0;
					if ( pszEntry[12] )
					{
						iIndex = clamp( atoi( &pszEntry[12] ), 0, MAX_VISUALS_CUSTOM_SOUNDS-1 );
					}
					pVisData->pszCustomSounds[iIndex] = pKVEntry->GetString();
				}
				else if ( !Q_stricmp( pszEntry, "material_override" ) )
				{
					pVisData->pszMaterialOverride = pKVEntry->GetString();
				}
				else if ( !Q_strnicmp( pszEntry, "sound_", 6 ) )				// intentionally comparing prefixes
				{
					int iIndex = GetWeaponSoundFromString( &pszEntry[6] );
					if ( iIndex != -1 )
					{
						pVisData->pszWeaponSoundReplacements[iIndex] = pKVEntry->GetString();
					}
				}
				else if ( !Q_stricmp( pszEntry, "code_controlled_bodygroup" ) )
				{
					const char *pBodyGroupName = pKVEntry->GetString( "bodygroup", NULL );
					const char *pFuncName = pKVEntry->GetString( "function", NULL );
					if ( pBodyGroupName && pFuncName )
					{
						codecontrolledbodygroupdata_t ccbgd = { pFuncName, NULL };
						pVisData->m_CodeControlledBodyGroupNames.Insert( pBodyGroupName, ccbgd );
					}
				}
				else if ( !Q_stricmp( pszEntry, "vm_bodygroup_override" ) )
				{
					pVisData->m_iViewModelBodyGroupOverride = pKVEntry->GetInt();
				}
				else if ( !Q_stricmp( pszEntry, "vm_bodygroup_state_override" ) )
				{
					pVisData->m_iViewModelBodyGroupStateOverride = pKVEntry->GetInt();
				}
				else if ( !Q_stricmp( pszEntry, "wm_bodygroup_override" ) )
				{
					pVisData->m_iWorldModelBodyGroupOverride = pKVEntry->GetInt();
				}
				else if ( !Q_stricmp( pszEntry, "wm_bodygroup_state_override" ) )
				{
					pVisData->m_iWorldModelBodyGroupStateOverride = pKVEntry->GetInt();
				}

				pKVEntry = pKVEntry->GetNextKey();
			}
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)
			KeyValues *pStylesDataKV = pVisualsKV->FindKey( "styles" );
			if ( pStylesDataKV )
			{
				// Styles are only valid in the base "visuals" section.
				if ( team == 0 )
				{
					BInitStylesBlockFromKV( pStylesDataKV, pschema, pVisData, pVecErrors );
				}
				// ...but they used to be valid everywhere, so spit out a warning if people are trying to use
				// the old style of per-team styles.
				else
				{
					pVecErrors->AddToTail( "Per-team styles blocks are no longer valid. Use \"skin_red\" and \"skin_blu\" in a style entry instead." );
				}
			}

			m_PerTeamVisuals[team] = pVisData;
		}
	}
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CEconItemDefinition::GeneratePrecacheModelStrings( bool bDynamicLoad, CUtlVector<const char *> *out_pVecModelStrings )
{
	Assert( out_pVecModelStrings );

	// Add base model.
	out_pVecModelStrings->AddToTail( GetBasePlayerDisplayModel() );

	// Add styles.
	if ( GetNumStyles() )
	{
		for ( style_index_t i=0; i<GetNumStyles(); ++i )
		{
			const CEconStyleInfo *pStyle = GetStyleInfo( i );
			Assert( pStyle );

			pStyle->GeneratePrecacheModelStringsForStyle( out_pVecModelStrings );
		}
	}

	// Precache all the attached models
	for ( int team = 0; team < TEAM_VISUAL_SECTIONS; team++ )
	{
		perteamvisuals_t *pPerTeamVisuals = GetPerTeamVisual( team );
		if ( !pPerTeamVisuals )
			continue;

		for ( int model = 0; model < pPerTeamVisuals->m_AttachedModels.Count(); model++ )
		{
			out_pVecModelStrings->AddToTail( pPerTeamVisuals->m_AttachedModels[model].m_pszModelName );
		}
	}

	// We don't need to cache the inventory model, because it's never loaded by the game
}
#endif // #if defined(CLIENT_DLL) || defined(GAME_DLL)

//-----------------------------------------------------------------------------
// Purpose: Parse the styles sub-section of the visuals block.
//-----------------------------------------------------------------------------
void CEconItemDefinition::BInitStylesBlockFromKV( KeyValues *pKVStyles, CEconItemSchema &pschema, perteamvisuals_t *pVisData, CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_SUBKEY( pKVStyles, pKVStyle )
	{
		CEconStyleInfo *pStyleInfo = pschema.CreateEconStyleInfo();
		Assert( pStyleInfo );

		pStyleInfo->BInitFromKV( pKVStyle, pschema, pVecErrors );

		pVisData->m_Styles.AddToTail( pStyleInfo );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Parse one style from the styles block.
//-----------------------------------------------------------------------------
void CEconStyleInfo::BInitFromKV( KeyValues *pKVStyle, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors )
{
	enum { kInvalidSkinKey = -1, };

	Assert( pKVStyle );

	// A "skin" entry means "use this index for all of our teams, no matter how many we have".
	int iCommonSkin = pKVStyle->GetInt( "skin", kInvalidSkinKey );
	if ( iCommonSkin != kInvalidSkinKey )
	{
		for ( int i = 0; i < TEAM_VISUAL_SECTIONS; i++ )
		{
			m_iSkins[i] = iCommonSkin;
		}
	}

	// If we don't have a base entry, we look for a unique entry for each team. This will be
	// handled in a subclass if necessary.

	// Are we hiding additional bodygroups when this style is active?
	KeyValues *pKVHideBodygroups = pKVStyle->FindKey( "additional_hidden_bodygroups" );
	if ( pKVHideBodygroups )
	{
		FOR_EACH_SUBKEY( pKVHideBodygroups, pKVBodygroup )
		{
			m_vecAdditionalHideBodygroups.AddToTail( pKVBodygroup->GetName() );
		}
	}

	// Remaining common properties.
	m_pszName = pKVStyle->GetString( "name", "#TF_UnknownStyle" );
	m_pszBasePlayerModel = pKVStyle->GetString( "model_player", NULL );
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CEconStyleInfo::GeneratePrecacheModelStringsForStyle( CUtlVector<const char *> *out_pVecModelStrings ) const
{
	Assert( out_pVecModelStrings );

	if ( GetBasePlayerDisplayModel() != NULL )
	{
		out_pVecModelStrings->AddToTail( GetBasePlayerDisplayModel() );
	}
}
#endif

//-----------------------------------------------------------------------------
// Purpose:	Item definition initialization helpers.
//-----------------------------------------------------------------------------
static void RecursiveInheritKeyValues( KeyValues *out_pValues, KeyValues *pInstance )
{
	FOR_EACH_SUBKEY( pInstance, pSubKey )
	{
		KeyValues::types_t eType = pSubKey->GetDataType();
		switch ( eType )
		{
		case KeyValues::TYPE_STRING:		out_pValues->SetString( pSubKey->GetName(), pSubKey->GetString() );			break;
		case KeyValues::TYPE_INT:			out_pValues->SetInt( pSubKey->GetName(), pSubKey->GetInt() );				break;
		case KeyValues::TYPE_FLOAT:			out_pValues->SetFloat( pSubKey->GetName(), pSubKey->GetFloat() );			break;
		case KeyValues::TYPE_WSTRING:		out_pValues->SetWString( pSubKey->GetName(), pSubKey->GetWString() );		break;
		case KeyValues::TYPE_COLOR:			out_pValues->SetColor( pSubKey->GetName(), pSubKey->GetColor() ) ;			break;
		case KeyValues::TYPE_UINT64:		out_pValues->SetUint64( pSubKey->GetName(), pSubKey->GetUint64() ) ;		break;

		// "NONE" means "KeyValues"
		case KeyValues::TYPE_NONE:
		{
			// We may already have this part of the tree to stuff data into/overwrite, or we
			// may have to make a new block.
			KeyValues *pNewChild = out_pValues->FindKey( pSubKey->GetName() );
			if ( !pNewChild )
			{
				pNewChild = out_pValues->CreateNewKey();
				pNewChild->SetName( pSubKey->GetName() );
			}

			RecursiveInheritKeyValues( pNewChild, pSubKey );
			break;
		}

		case KeyValues::TYPE_PTR:
		default:
			Assert( !"Unhandled data type for KeyValues inheritance!" );
			break;
		}
	}
}

static KeyValues *InheritKeyValues( KeyValues *pParent, KeyValues *pInstance )
{
	Assert( pInstance );

	// Fallback case -- we have no parent to inherit values from so just clone our instance values
	// and use those.
	if ( !pParent )
		return pInstance->MakeCopy();

	// Complex case -- clone the parent values and then overwrite all of them with the child values.
	KeyValues *pMergeValues = pParent->MakeCopy();
	pMergeValues->SetName( pInstance->GetName() );
	RecursiveInheritKeyValues( pMergeValues, pInstance );

	return pMergeValues;
}

KeyValues *CEconItemSchema::FindDefinitionPrefabByName( const char *pszPrefabName ) const
{
	int iIndex = m_mapDefinitionPrefabs.Find( pszPrefabName );
	if ( m_mapDefinitionPrefabs.IsValidIndex( iIndex ) )
		return m_mapDefinitionPrefabs[iIndex];

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:	Initialize the item definition
// Input:	pKVItem - The KeyValues representation of the item
//			schema - The overall item schema for this item
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemDefinition::BInitFromKV( KeyValues *pKVItem, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	// Do we have a prefab?
	const char *svPrefabName = pKVItem->GetString( "prefab", NULL );
	KeyValues *pKVPrefab = svPrefabName ? pschema.FindDefinitionPrefabByName( svPrefabName ) : NULL;

	// Set standard members
	m_pKVItem = InheritKeyValues( pKVPrefab, pKVItem );
	m_bEnabled = m_pKVItem->GetBool( "enabled" );
	m_bLoadOnDemand = m_pKVItem->GetBool( "loadondemand" );
	m_nDefIndex = Q_atoi( m_pKVItem->GetName() );
	m_unMinItemLevel = (uint32)m_pKVItem->GetInt( "min_ilevel", pschema.GetMinLevel() );
	m_unMaxItemLevel = (uint32)m_pKVItem->GetInt( "max_ilevel", pschema.GetMaxLevel() );
	m_nDefaultDropQuantity = m_pKVItem->GetInt( "default_drop_quantity", 1 );

	m_nPopularitySeed = m_pKVItem->GetInt( "popularity_seed", 0 );

	// initializing this one first so that it will be available for all the errors below
	m_pszDefinitionName = m_pKVItem->GetString( "name", NULL );

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	// We read this manually here in the game dlls. The GC reads it below while checking pschema.
	pschema.BGetItemQualityFromName( m_pKVItem->GetString( "item_quality" ), &m_nItemQuality );
	pschema.BGetItemQualityFromName( m_pKVItem->GetString( "forced_item_quality" ), &m_nForcedItemQuality );
#endif

	// Check for required fields
	SCHEMA_INIT_CHECK( 
		NULL != m_pKVItem->FindKey( "name" ), 
		CFmtStr( "Item definition %s: Missing required field \"name\"", m_pKVItem->GetName() ) );

	SCHEMA_INIT_CHECK( 
		NULL != m_pKVItem->FindKey( "item_class" ), 
		CFmtStr( "Item definition %s: Missing required field \"item_class\"", m_pKVItem->GetName() ) );

	// Check value ranges
	SCHEMA_INIT_CHECK( 
		m_pKVItem->GetInt( "min_ilevel" ) >= 0, 
		CFmtStr( "Item definition %s: \"min_ilevel\" must be greater than or equal to 0", GetDefinitionName() ) );

	SCHEMA_INIT_CHECK( 
		m_pKVItem->GetInt( "max_ilevel" ) >= 0, 
		CFmtStr( "Item definition %s: \"max_ilevel\" must be greater than or equal to 0", GetDefinitionName() ) );

	// Check for consistency
#ifdef GC_DLL
	// We don't do these consistency checks in the game, because it doesn't have the data to do them
	SCHEMA_INIT_CHECK( 
		m_unMinItemLevel >= pschema.GetMinLevel(), 
		CFmtStr( "Item definition %s: min_ilevel (%d) must be greater or equal to Minimum Item Level (%d)", GetDefinitionName(), m_unMinItemLevel, pschema.GetMinLevel() ) );

	SCHEMA_INIT_CHECK( 
		m_unMinItemLevel <= m_unMaxItemLevel,
		CFmtStr( "Item definition %s: min_ilevel (%d) must be greater or equal to min_ilevel (%d)", GetDefinitionName(), m_unMaxItemLevel, m_unMinItemLevel ) );

	SCHEMA_INIT_CHECK( 
		m_unMaxItemLevel <= pschema.GetMaxLevel(),
		CFmtStr( "Item definition %s: max_ilevel (%d) must be less than or equal to Maximum Item Level", GetDefinitionName(), m_unMaxItemLevel, pschema.GetMaxLevel() ) );

	// Read the item quality
	if ( m_pKVItem->FindKey( "item_quality" ) )
	{
		SCHEMA_INIT_CHECK( 
			pschema.BGetItemQualityFromName( m_pKVItem->GetString( "item_quality" ), &m_nItemQuality ),
			CFmtStr( "Item definition %s: Undefined item_quality \"%s\"", GetDefinitionName(), m_pKVItem->GetString( "item_quality" ) ) );
	}
	if ( m_pKVItem->FindKey( "forced_item_quality" ) )
	{
		SCHEMA_INIT_CHECK( 
			pschema.BGetItemQualityFromName( m_pKVItem->GetString( "forced_item_quality" ), &m_nForcedItemQuality ),
			CFmtStr( "Item definition %s: Undefined item_quality \"%s\"", GetDefinitionName(), m_pKVItem->GetString( "forced_item_quality" ) ) );
	}

	if ( m_pKVItem->GetInt( "bRandomProxy" ) )
	{
		KeyValues *pKVCriteria = m_pKVItem->FindKey( "criteria" );
		SCHEMA_INIT_CHECK( 
			pKVCriteria,
			CFmtStr( "Item definition %s: Items with bRandomProxy set must have a \"criteria\" key as well", GetDefinitionName() ) );

		if ( pKVCriteria )
		{
			CItemSelectionCriteria criteria;
			bool bCriteriaOK = criteria.BInitFromKV( pKVCriteria, pschema );
			SCHEMA_INIT_CHECK( 
				bCriteriaOK,
				CFmtStr( "Item definition %s: Could not parse criteria on this random proxy item", GetDefinitionName() ) );

			if ( bCriteriaOK )
			{
				m_pProxyCriteria = new CItemSelectionCriteria( criteria );
			}
		}
	}
#endif

	// Get the item class
	m_pszItemClassname = m_pKVItem->GetString( "item_class", NULL );

	m_pszClassToken = m_pKVItem->GetString( "class_token_id", NULL );
	m_pszSlotToken = m_pKVItem->GetString( "slot_token_id", NULL );

	// expiration data
	const char *pchExpiration = m_pKVItem->GetString( "expiration_date", NULL );
	if( pchExpiration )
	{
		m_rtExpiration = CRTime::RTime32FromFmtString( "YYYY-MM-DD hh:mm:ss" , pchExpiration );
	}

	// Display data
	m_pszItemBaseName = m_pKVItem->GetString( "item_name", "" ); // non-NULL to ensure we can sort
	m_pszItemTypeName = m_pKVItem->GetString( "item_type_name", "" ); // non-NULL to ensure we can sort
	m_pszItemDesc = m_pKVItem->GetString( "item_description", NULL );
	m_pszArmoryDesc = m_pKVItem->GetString( "armory_desc", NULL );
	m_pszInventoryModel = m_pKVItem->GetString( "model_inventory", NULL );
	m_pszInventoryImage = m_pKVItem->GetString( "image_inventory", NULL );

	const char* pOverlay = m_pKVItem->GetString( "image_inventory_overlay", NULL );
	if ( pOverlay )
	{
		m_pszInventoryOverlayImages.AddToTail( pOverlay );
	}
	pOverlay = m_pKVItem->GetString( "image_inventory_overlay2", NULL );
	if ( pOverlay )
	{
		m_pszInventoryOverlayImages.AddToTail( pOverlay );
	}

	m_iInventoryImagePosition[0] = atoi( m_pKVItem->GetString( "image_inventory_pos_x", "0" ) );
	m_iInventoryImagePosition[1] = atoi( m_pKVItem->GetString( "image_inventory_pos_y", "0" ) );
	m_iInventoryImageSize[0] = atoi( m_pKVItem->GetString( "image_inventory_size_w", "0" ) );
	m_iInventoryImageSize[1] = atoi( m_pKVItem->GetString( "image_inventory_size_h", "0" ) );
	m_pszHolidayRestriction = m_pKVItem->GetString( "holiday_restriction", NULL );
	m_iSubType = atoi( m_pKVItem->GetString( "subtype", "0" ) );
	m_pszBaseDisplayModel = m_pKVItem->GetString( "model_player", NULL );
	m_pszWorldDisplayModel = m_pKVItem->GetString( "model_world", NULL ); // Not the ideal method. c_models are better, but this is to solve a retrofit problem with the sticky launcher.
	m_pszWorldExtraWearableModel = m_pKVItem->GetString( "extra_wearable", NULL ); 
	m_pszBrassModelOverride = m_pKVItem->GetString( "brass_eject_model", NULL );
	m_bHideBodyGroupsDeployedOnly = m_pKVItem->GetBool( "hide_bodygroups_deployed_only" );
	m_bAttachToHands = m_pKVItem->GetInt( "attach_to_hands", 0 ) != 0;
	m_bAttachToHandsVMOnly = m_pKVItem->GetInt( "attach_to_hands_vm_only", 0 ) != 0;
	m_bProperName = m_pKVItem->GetInt( "propername", 0 ) != 0;
	m_bFlipViewModel = m_pKVItem->GetInt( "flip_viewmodel", 0 ) != 0;
	m_bActAsWearable = m_pKVItem->GetInt( "act_as_wearable", 0 ) != 0;
	m_iDropType = StringFieldToInt( m_pKVItem->GetString("drop_type"), g_szDropTypeStrings, ARRAYSIZE(g_szDropTypeStrings) );

	// Creation data
	m_bHidden = m_pKVItem->GetInt( "hidden", 0 ) != 0;
	m_bShouldShowInArmory = m_pKVItem->GetInt( "show_in_armory", 0 ) != 0;
	m_bBaseItem = m_pKVItem->GetInt( "baseitem", 0 ) != 0;
	m_pszItemLogClassname = m_pKVItem->GetString( "item_logname", NULL );
	m_pszItemIconClassname = m_pKVItem->GetString( "item_iconname", NULL );
	m_pszDatabaseAuditTable = m_pKVItem->GetString( "database_audit_table", NULL );
	m_bImported = m_pKVItem->FindKey( "import_from" ) != NULL;

	// Tool data
	m_pTool = NULL;
	KeyValues *pToolDataKV = m_pKVItem->FindKey( "tool" );
	if ( pToolDataKV )
	{
		const char *pszType = pToolDataKV->GetString( "type", NULL );
		SCHEMA_INIT_CHECK( pszType != NULL, CFmtStr( "Tool '%s' missing required type.", m_pKVItem->GetName() ) );

		// Common-to-all-tools settings.
		const char *pszUseString = pToolDataKV->GetString( "use_string", NULL );
		const char *pszUsageRestriction = pToolDataKV->GetString( "restriction", NULL );
		KeyValues *pToolUsageKV = pToolDataKV->FindKey( "usage" );

		// Common-to-all-tools usage capability flags.
		item_capabilities_t usageCapabilities = (item_capabilities_t)ITEM_CAP_TOOL_DEFAULT;
		KeyValues *pToolUsageCapsKV = pToolDataKV->FindKey( "usage_capabilities" );
		if ( pToolUsageCapsKV )
		{
			KeyValues *pEntry = pToolUsageCapsKV->GetFirstSubKey();
			while ( pEntry )
			{
				ParseCapability( usageCapabilities, pEntry );
				pEntry = pEntry->GetNextKey();
			}
		}

		m_pTool = pschema.CreateEconToolImpl( pszType, pszUseString, pszUsageRestriction, usageCapabilities, pToolUsageKV );
		SCHEMA_INIT_CHECK( m_pTool != NULL, CFmtStr( "Unable to create tool implementation for '%s', of type '%s'.", m_pKVItem->GetName(), pszType ) );
	}

	// Bundle
	KeyValues *pBundleDataKV = m_pKVItem->FindKey( "bundle" );
	if ( pBundleDataKV )
	{
		m_BundleInfo = new bundleinfo_t();
		FOR_EACH_SUBKEY( pBundleDataKV, m_pKVItem )
		{
			m_BundleInfo->vecItemNames.AddToTail( m_pKVItem->GetName() );
		}
	}

	// capabilities
	m_iCapabilities = (item_capabilities_t)ITEM_CAP_DEFAULT;
	KeyValues *pCapsKV = m_pKVItem->FindKey( "capabilities" );
	if ( pCapsKV )
	{
		KeyValues *pEntry = pCapsKV->GetFirstSubKey();
		while ( pEntry )
		{
			ParseCapability( m_iCapabilities, pEntry );
			pEntry = pEntry->GetNextKey();
		}
	}

	// item_set
	m_iItemSet = -2;
	m_pszItemSet = m_pKVItem->GetString( "item_set", NULL );

	// cache item map names
	m_pszArmoryRemap = m_pKVItem->GetString( "armory_remap", NULL );
	m_pszStoreRemap = m_pKVItem->GetString( "store_remap", NULL );

	// Init our visuals blocks.
	BInitVisualBlockFromKV( m_pKVItem, pschema, pVecErrors );

	// Calculate our equip region mask.
	{
		m_unEquipRegionMask = 0;
		m_unEquipRegionConflictMask = 0;

		// Our equip region will come from one of two places -- either we have an "equip_regions" (plural) section,
		// in which case we have any number of regions specified; or we have an "equip_region" (singular) section
		// which will have one and exactly one region. If we have "equip_regions" (plural), we ignore whatever is
		// in "equip_region" (singular).
		//
		// Yes, this is sort of dumb.
		CUtlVector<const char *> vecEquipRegionNames;

		KeyValues *pKVMultiEquipRegions = m_pKVItem->FindKey( "equip_regions" ),
				  *pKVSingleEquipRegion = m_pKVItem->FindKey( "equip_region" );

		// Maybe we have multiple entries?
		if ( pKVMultiEquipRegions )
		{
			for ( KeyValues *pKVRegion = pKVMultiEquipRegions->GetFirstSubKey(); pKVRegion; pKVRegion = pKVRegion->GetNextKey() )
			{
				vecEquipRegionNames.AddToTail( pKVRegion->GetName() );
			}
		}
		// This is our one-and-only-one equip region.
		else if ( pKVSingleEquipRegion )
		{
			const char *pEquipRegionName = pKVSingleEquipRegion->GetString( (const char *)NULL, NULL );
			if ( pEquipRegionName )
			{
				vecEquipRegionNames.AddToTail( pEquipRegionName );
			}
		}

		// For each of our regions, add to our conflict mask both ourself and all the regions
		// that we conflict with.
		FOR_EACH_VEC( vecEquipRegionNames, i )
		{
			const char *pszEquipRegionName = vecEquipRegionNames[i];
			equip_region_mask_t unThisRegionMask = pschema.GetEquipRegionMaskByName( pszEquipRegionName );

			SCHEMA_INIT_CHECK(
				unThisRegionMask != 0,
				CFmtStr( "Item definition %s: Unable to find equip region mask for region named \"%s\"", GetDefinitionName(), vecEquipRegionNames[i] ) );

			m_unEquipRegionMask |= pschema.GetEquipRegionBitMaskByName( pszEquipRegionName );
			m_unEquipRegionConflictMask |= unThisRegionMask;
		}
	}

	// Parse the static attributes for this definition
	KeyValues *pKVAttribKey = m_pKVItem->FindKey( "attributes" );
	if ( pKVAttribKey )
	{
		FOR_EACH_SUBKEY( pKVAttribKey, pKVKey )
		{
			static_attrib_t staticAttrib;

			SCHEMA_INIT_SUBSTEP( staticAttrib.BInitFromKV( GetDefinitionName(), pKVKey, pschema, pVecErrors ) );

			m_vecStaticAttributes.AddToTail( staticAttrib );
		}
	}

// These come from the generated file scripts/items/unencrypted/item_icons_config.txt now
//#ifdef GC_DLL
//	char rchFilename[ MAX_PATH ];
//	Q_FileBase( GetInventoryImage(), rchFilename, Q_ARRAYSIZE( rchFilename ) );
//	if( Q_strlen( rchFilename ) )
//	{
//		m_sIconURLSmall.Format( "%s/icons/%s.png", GCSDK::GGCBase()->GetCDNURL(), rchFilename );
//		m_sIconURLLarge.Format( "%s/icons/%s_large.png", GCSDK::GGCBase()->GetCDNURL(), rchFilename );
//	}
//#endif

	return SCHEMA_INIT_SUCCESS();
}

bool static_attrib_t::BInitFromKV( const char *pszContext, KeyValues *pKVKey, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors )
{
	const CEconItemAttributeDefinition *pAttrDef = pschema.GetAttributeDefinitionByName( pKVKey->GetName() );

	SCHEMA_INIT_CHECK( 
		NULL != pAttrDef,
		CFmtStr( "Context '%s': Attribute \"%s\" in \"attributes\" did not match any attribute definitions", pszContext, pKVKey->GetName() ) );

	if ( pAttrDef )
	{
		iDefIndex			= pAttrDef->GetDefinitionIndex();
		bForceGCToGenerate	= pKVKey->GetBool( "force_gc_to_generate" );
		m_pszCustomLogic	= pKVKey->GetString( "use_custom_logic", NULL );

		SCHEMA_INIT_CHECK(
			m_pszCustomLogic == NULL || bForceGCToGenerate,
			CFmtStr( "Context '%s': Attribute \"%s\" is set to have custom logic but is not GC-generated so that logic will never get used!", pszContext, pKVKey->GetName() ) );

		SCHEMA_INIT_CHECK(
			m_pszCustomLogic != NULL || pKVKey->FindKey( "value" ),
			CFmtStr( "Context '%s': Attribute \"%s\" has no value set", pszContext, pKVKey->GetName() ) );

		flValue = pKVKey->GetFloat( "value" );
	}

	return SCHEMA_INIT_SUCCESS();
}

bool CEconItemDefinition::BInitItemMappings( CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors )
{
	// Armory remapping
	if ( m_pszArmoryRemap && m_pszArmoryRemap[0] )
	{
		CEconItemDefinition *pDef = pschema.GetItemDefinitionByName( m_pszArmoryRemap );
		if ( pDef )
		{
			m_iArmoryRemap = pDef->GetDefinitionIndex();
		}

		SCHEMA_INIT_CHECK( 
			pDef != NULL,
			CFmtStr( "Item %s: Armory remap definition \"%s\" was not found", m_pszItemBaseName, m_pszArmoryRemap ) );
	}

	// Store remapping
	if ( m_pszStoreRemap && m_pszStoreRemap[0] )
	{
		CEconItemDefinition *pDef = pschema.GetItemDefinitionByName( m_pszStoreRemap );
		if ( pDef )
		{
			m_iStoreRemap = pDef->GetDefinitionIndex();
		}

		SCHEMA_INIT_CHECK(
			pDef != NULL,
			CFmtStr( "Item %s: Store remap definition \"%s\" was not found", m_pszItemBaseName, m_pszStoreRemap ) );
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconItemDefinition::HasStaticAttribute( uint32 unAttribDefIndex, float *pflValue ) const
{
	bool bFound = false;
	const CUtlVector<static_attrib_t> &vecStaticAttribs = GetStaticAttributes();
	FOR_EACH_VEC( vecStaticAttribs, i )
	{
		const static_attrib_t &attrib = vecStaticAttribs[i];
		if ( attrib.iDefIndex == (int32)unAttribDefIndex )
		{
			bFound = true;
			if ( pflValue )
			{
				*pflValue = attrib.flValue;
			}
			break;
		}
	}
	return bFound;
}

//-----------------------------------------------------------------------------
// Purpose: Return our item set index.
//-----------------------------------------------------------------------------
int	CEconItemDefinition::GetItemSetIndex( void ) const
{
	CEconItemSchema *pSchema = &GEconItemSchema();

	if ( m_pszItemSet && m_iItemSet == -2 && pSchema )
	{
		// Cache off the set index.
		m_iItemSet = -1;
		pSchema->GetItemSet( m_pszItemSet, &m_iItemSet );
	}

	return m_iItemSet;
}

//-----------------------------------------------------------------------------
// Purpose: Return the bundle info
//-----------------------------------------------------------------------------
bundleinfo_t *CEconItemDefinition::GetBundleInfo( void )
{
	if ( m_BundleInfo == NULL )
	{
		return NULL;
	}
	CEconItemSchema *pSchema = &GEconItemSchema();
	if ( m_BundleInfo->vecItemNames.Count() != m_BundleInfo->vecItemDefIDs.Count() )
	{
		FOR_EACH_VEC( m_BundleInfo->vecItemNames, i )
		{
			CEconItemDefinition *pItemDef = pSchema->GetItemDefinitionByName( m_BundleInfo->vecItemNames[i] );
			m_BundleInfo->vecItemDefIDs.AddToTail( pItemDef != NULL ? pItemDef->GetDefinitionIndex() : -1 );
		}
	}
	return m_BundleInfo;
}

const bundleinfo_t *CEconItemDefinition::GetBundleInfo( void ) const
{
	return const_cast<CEconItemDefinition *>(this)->GetBundleInfo();
}

//-----------------------------------------------------------------------------
// Purpose: Generate and return a random level according to whatever leveling
//			curve this definition uses.
//-----------------------------------------------------------------------------
uint32 CEconItemDefinition::RollItemLevel( void ) const
{
	KeyValues *pKVData = GetRawDefinition();

	// We want to allow certain attributes to override our level generation. This is a bit
	// of a hack because: we generate the level number before the attributes (so that the
	// attributes themselves can pull from the level of the item); and this allows the
	// level to be set initially and then not modified after UpdateDescription is called().
	//
	// The short version is that we manually walk the attributes list here looking for what
	// "random_level_curve_replacement", and if we find it, we use a new level generation
	// system. If we don't, we fall back to the default script "min_ilevel", etc.
	KeyValues *pKVAttribKey = pKVData->FindKey( "attributes" );
	if ( pKVAttribKey )
	{
		KeyValues *pKVLevelCurveReplacementAttr = pKVAttribKey->FindKey( "random level curve replacement" );
		if ( pKVLevelCurveReplacementAttr )
		{
			KeyValues *pKVLevelCurveReplacementAttrValue = pKVLevelCurveReplacementAttr->FindKey( "value" );
			if ( pKVLevelCurveReplacementAttrValue && pKVLevelCurveReplacementAttrValue->GetInt() )
			{
				// "Custom curve" right now is hard-coded to be 1-90, with roughly each 50%
				// of the range being half as likely as the range before.
				enum { kMaxLevel = 90 };

				uint32 uiCurrentMinLevel = 1,
					uiCurrentMaxLevel = 40;

				while ( RandomFloat() <= 0.5f && uiCurrentMinLevel < kMaxLevel )
				{
					// Bump up our range.
					uint32 uiNewUpperBound = uiCurrentMaxLevel + 1 + ((kMaxLevel - uiCurrentMaxLevel) / 2);

					uiCurrentMinLevel = uiCurrentMaxLevel;
					uiCurrentMaxLevel = min( uiNewUpperBound, kMaxLevel );
				}

				// Generate from our current range.
				return RandomInt( uiCurrentMinLevel, uiCurrentMaxLevel );
			}
		}
	}

	// We didn't find anything fancy, so fall back to our default item description level
	// range values.
	return RandomInt( GetMinLevel(), GetMaxLevel() );
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
Activity CEconItemDefinition::GetActivityOverride( int iTeam, Activity baseAct ) const
{
	int iAnims = GetNumAnimations( iTeam );
	for ( int i = 0; i < iAnims; i++ )
	{
		animation_on_wearable_t *pData = GetAnimationData( iTeam, i );
		if ( !pData )
			continue;
		if ( pData->iActivity == kActivityLookup_Unknown )
		{
			pData->iActivity = ActivityList_IndexForName( pData->pszActivity );
		}

		if ( pData->iActivity == baseAct )
		{
			if ( pData->iReplacement == kActivityLookup_Unknown )
			{
				pData->iReplacement = ActivityList_IndexForName( pData->pszReplacement );
			}

			if ( pData->iReplacement > 0 )
			{
				return (Activity) pData->iReplacement;
			}
		}
	}

	return baseAct;
}

//-----------------------------------------------------------------------------
// Purpose: Returns true if the content for this item view should be streamed. If false,
//			it should be preloaded.
//-----------------------------------------------------------------------------

// DO NOT MERGE THIS CONSOLE VARIABLE TO REL WE SHOULD NOT SHIP THIS OH GOD
ConVar item_enable_dynamic_loading( "item_enable_dynamic_loading", "1", FCVAR_REPLICATED, "Enable/disable dynamic streaming of econ content." );

bool CEconItemDefinition::IsContentStreamable() const
{
	if ( !BLoadOnDemand() )
		return false;

	return item_enable_dynamic_loading.GetBool();
}
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTimedItemRewardDefinition::CTimedItemRewardDefinition( void )
:	m_unMinFreq( 0 ),
	m_unMaxFreq( UINT_MAX ),
	m_flChance( 0.0f ),
	m_pLootList( NULL )
{
}


//-----------------------------------------------------------------------------
// Purpose:	Copy constructor
//-----------------------------------------------------------------------------
CTimedItemRewardDefinition::CTimedItemRewardDefinition( const CTimedItemRewardDefinition &that )
{
	(*this) = that;
}


//-----------------------------------------------------------------------------
// Purpose:	Operator=
//-----------------------------------------------------------------------------
CTimedItemRewardDefinition &CTimedItemRewardDefinition::operator=( const CTimedItemRewardDefinition &rhs )
{
	m_unMinFreq = rhs.m_unMinFreq;
	m_unMaxFreq = rhs.m_unMaxFreq;
	m_flChance = rhs.m_flChance;
	m_criteria = rhs.m_criteria;
	m_pLootList = rhs.m_pLootList;

	return *this;
}


//-----------------------------------------------------------------------------
// Purpose:	Initialize the attribute definition
// Input:	pKVTimedReward - The KeyValues representation of the timed reward
//			schema - The overall item schema
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CTimedItemRewardDefinition::BInitFromKV( KeyValues *pKVTimedReward, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	// Parse the basic values
	m_flChance = pKVTimedReward->GetFloat( "pctChance" );
	m_unMinFreq = pKVTimedReward->GetInt( "value_min", 0 );
	m_unMaxFreq = pKVTimedReward->GetInt( "value_max", UINT_MAX );

	// Check required fields
	SCHEMA_INIT_CHECK( 
		NULL != pKVTimedReward->FindKey( "value_min" ), 
		CFmtStr( "Time reward %s: Missing required field \"value_min\"", pKVTimedReward->GetName() ) );
	SCHEMA_INIT_CHECK( 
		NULL != pKVTimedReward->FindKey( "value_max" ), 
		CFmtStr( "Time reward %s: Missing required field \"value_max\"", pKVTimedReward->GetName() ) );

	SCHEMA_INIT_CHECK( 
		NULL != pKVTimedReward->FindKey( "pctChance" ), 
		CFmtStr( "Time reward %s: Missing required field \"pctChance\"", pKVTimedReward->GetName() ) );

	SCHEMA_INIT_CHECK( 
		NULL != pKVTimedReward->FindKey( "criteria" ) || NULL != pKVTimedReward->FindKey( "loot_list" ), 
		CFmtStr( "Time reward %s: Missing required field. Needs either \"loot_list\" or \"criteria\"", pKVTimedReward->GetName() ) );

	// Parse the criteria or loot_list
	if ( pKVTimedReward->FindKey( "criteria" ) )
	{
		bool bCriteriaOK = m_criteria.BInitFromKV( pKVTimedReward->FindKey( "criteria", true ), pschema );
		SCHEMA_INIT_CHECK( bCriteriaOK, CFmtStr( "Time Reward %s: Invalid criteria", pKVTimedReward->GetName() ) );

		// Check to make sure this criteria doesn't filter to an empty set
		if ( bCriteriaOK )
		{
			bool bMatch = false;
			FOR_EACH_MAP_FAST( pschema.GetItemDefinitionMap(), i )
			{
				if ( m_criteria.BEvaluate( pschema.GetItemDefinitionMap()[i], pschema ) )
				{
					bMatch = true;
					break;
				}
			}

			SCHEMA_INIT_CHECK(
				bMatch,
				CFmtStr( "Time Reward %s: No items match the critera", pKVTimedReward->GetName() ) );
		}
	}

	const char *pszLootList = pKVTimedReward->GetString("loot_list", NULL);
	if ( pszLootList && pszLootList[0] )
	{
		m_pLootList = pschema.GetLootListByName( pszLootList );

		// Make sure the item index is correct because we use this index as a reference
		SCHEMA_INIT_CHECK( 
			NULL != m_pLootList,
			CFmtStr( "Time Reward %s: loot_list (%s) does not exist", pKVTimedReward->GetName(), pszLootList ) );
	}

	// Other integrity checks
	SCHEMA_INIT_CHECK(
		m_flChance >= 0.0f,
		CFmtStr( "Time Reward %s: pctChance (%f) must be greater or equal to 0.0", pKVTimedReward->GetName(), m_flChance ) );

	SCHEMA_INIT_CHECK(
		m_flChance <= 1.0f,
		CFmtStr( "Time Reward %s: pctChance (%f) must be less than or equal to 1.0", pKVTimedReward->GetName(), m_flChance ) );

	SCHEMA_INIT_CHECK(
		pKVTimedReward->GetInt( "value_min" ) > 0, 
		CFmtStr( "Time Reward %s: value_min (%d) must be greater than 0", pKVTimedReward->GetName(), m_unMinFreq ) );
	SCHEMA_INIT_CHECK(
		pKVTimedReward->GetInt( "value_max" ) > 0, 
		CFmtStr( "Time Reward %s: value_max (%d) must be greater than 0", pKVTimedReward->GetName(), m_unMaxFreq ) );
	SCHEMA_INIT_CHECK(
		(m_unMaxFreq >= m_unMinFreq), 
		CFmtStr( "Time Reward %s: value_max (%d) must be greater than or equal to value_min (%d)", pKVTimedReward->GetName(), m_unMaxFreq, m_unMinFreq ) );

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose: Adds a foreign item definition to local definition mapping for a 
//			foreign app
//-----------------------------------------------------------------------------
void CForeignAppImports::AddMapping( uint16 unForeignDefIndex, const CEconItemDefinition *pDefn )
{
	m_mapDefinitions.InsertOrReplace( unForeignDefIndex, pDefn );
}


//-----------------------------------------------------------------------------
// Purpose: Adds a foreign item definition to local definition mapping for a 
//			foreign app
//-----------------------------------------------------------------------------
const CEconItemDefinition *CForeignAppImports::FindMapping( uint16 unForeignDefIndex ) const
{
	int i = m_mapDefinitions.Find( unForeignDefIndex );
	if( m_mapDefinitions.IsValidIndex( i ) )
		return m_mapDefinitions[i];
	else
		return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:	Less function comparator for revolving loot lists map
//-----------------------------------------------------------------------------
static bool LLLessFunc( const int& e1, const int&e2 )
{
	return e1 < e2;
}

//-----------------------------------------------------------------------------
// Purpose:	Constructor
//-----------------------------------------------------------------------------
CEconItemSchema::CEconItemSchema( )
: 	m_unResetCount( 0 )
,	m_pKVRawDefinition( NULL )
,	m_unVersion( 0 )
,	m_mapQualities( DefLessFunc(int) )
,	m_mapAttributes( DefLessFunc(int) )
,	m_mapRecipes( DefLessFunc(int) )
,	m_mapItems( DefLessFunc(int) )
#if defined(CLIENT_DLL) || defined(GAME_DLL)
,	m_pDefaultItemDefinition( NULL )
#endif
,	m_mapItemSets( DefLessFunc(const char*) )
,   m_mapLootLists( DefLessFunc(const char*) )
,	m_mapRevolvingLootLists( LLLessFunc )
,	m_mapDefinitionPrefabs( DefLessFunc(const char*) )
,	m_mapAchievementRewardsByData( DefLessFunc( uint32 ) )
,	m_mapAttributeControlledParticleSystems( DefLessFunc(int) )
,	m_mapDefaultBodygroupState( DefLessFunc(const char*) )
#ifdef GC_DLL
,	m_mapForeignImports( DefLessFunc(AppId_t) )
#elif defined(CLIENT_DLL) || defined(GAME_DLL)
,	m_pDelayedSchemaData( NULL )
#endif
{
	Reset();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
IEconTool *CEconItemSchema::CreateEconToolImpl( const char *pszToolType, const char *pszUseString, const char *pszUsageRestriction, item_capabilities_t unCapabilities, KeyValues *pUsageKV )
{
	if ( pszToolType )
	{
		if ( !V_stricmp( pszToolType, "duel_minigame" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( unCapabilities != ITEM_CAP_NONE )		return NULL;
			if ( pUsageKV )								return NULL;
				
			return new CEconTool_DuelingMinigame( pszToolType, pszUseString );
		}

		if ( !V_stricmp( pszToolType, "noise_maker" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( unCapabilities != ITEM_CAP_NONE )		return NULL;
			if ( pUsageKV )								return NULL;

			return new CEconTool_Noisemaker( pszToolType, pszUseString );
		}

		if ( !V_stricmp( pszToolType, "wrapped_gift" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( pUsageKV )								return NULL;

			return new CEconTool_WrappedGift( pszToolType, pszUseString, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "backpack_expander" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( unCapabilities != ITEM_CAP_NONE )		return NULL;

			return new CEconTool_BackpackExpander( pszToolType, pszUseString, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "claimcode" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( unCapabilities != ITEM_CAP_NONE )		return NULL;

			return new CEconTool_ClaimCode( pszToolType, pszUseString, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "collection" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( pUsageKV )								return NULL;

			return new CEconTool_Collection( pszToolType, pszUseString, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "gift" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( unCapabilities != ITEM_CAP_NONE )		return NULL;

			return new CEconTool_Gift( pszToolType, pszUseString, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "paint_can" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( pUsageKV )								return NULL;

			return new CEconTool_PaintCan( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "name" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( pUsageKV )								return NULL;

			return new CEconTool_NameTag( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "desc" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( pUsageKV )								return NULL;

			return new CEconTool_DescTag( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "decoder_ring" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pUsageKV )								return NULL;

			return new CEconTool_CrateKey( pszToolType, pszUsageRestriction, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "customize_texture_item" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( pUsageKV )								return NULL;

			return new CEconTool_CustomizeTexture( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "gift_wrap" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( pUsageKV )								return NULL;

			return new CEconTool_GiftWrap( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "wedding_ring" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return NULL;
			if ( pUsageKV )								return NULL;

			return new CEconTool_WeddingRing( pszToolType, pszUseString, unCapabilities );
		}
	}

	// Default behavior.
	return new CEconTool_Default( pszToolType, pszUseString, pszUsageRestriction, unCapabilities );
}

//-----------------------------------------------------------------------------
// Purpose:	Resets the schema to before BInit was called
//-----------------------------------------------------------------------------
void CEconItemSchema::Reset( void )
{
	++m_unResetCount;

	m_unFirstValidClass = 0;
	m_unLastValidClass = 0;
	m_unFirstValidItemSlot = 0;
	m_unLastValidItemSlot = 0;
	m_unNumItemPresets = 0;
	m_unMinLevel = 0;
	m_unMaxLevel = 0;
	m_unSumQualityWeights = 0;
	m_mapQualities.Purge();
	m_mapItems.Purge();
	m_mapAttributes.Purge();
	m_mapRecipes.Purge();
	m_vecTimedRewards.Purge();
	m_mapItemSets.Purge();
	m_mapLootLists.Purge();
	m_mapAttributeControlledParticleSystems.Purge();
	m_unVersion = 0;
	if ( m_pKVRawDefinition )
	{
		m_pKVRawDefinition->deleteThis();
		m_pKVRawDefinition = NULL;
	}

	// Free up our polymorphic definitions.
	FOR_EACH_MAP_FAST( m_mapItems, i )
	{
		delete m_mapItems[i];
	}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	delete m_pDefaultItemDefinition;
	m_pDefaultItemDefinition = NULL;
#endif

	FOR_EACH_MAP_FAST( m_mapRecipes, i )
	{
		delete m_mapRecipes[i];
	}

	FOR_EACH_MAP_FAST( m_mapDefinitionPrefabs, i )
	{
		m_mapDefinitionPrefabs[i]->deleteThis();
	}
	m_mapDefinitionPrefabs.Purge();

	m_vecEquipRegionsList.Purge();
}


//-----------------------------------------------------------------------------
// Purpose:	Operator=
//-----------------------------------------------------------------------------
CEconItemSchema &CEconItemSchema::operator=( CEconItemSchema &rhs )
{
	Reset();
	BInitSchema( rhs.m_pKVRawDefinition );
	return *this;
}

//-----------------------------------------------------------------------------
// Initializes the schema, given KV filename
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInit( const char *fileName, const char *pathID, CUtlVector<CUtlString> *pVecErrors /* = NULL */)
{
	Reset();
	m_pKVRawDefinition = new KeyValues( "CEconItemSchema" );
	if ( m_pKVRawDefinition->LoadFromFile( g_pFullFileSystem, fileName, pathID ) )
	{
		return BInitSchema( m_pKVRawDefinition, pVecErrors );
	}
	else
	{
#if !defined(CSTRIKE_DLL)
		Warning( "No %s file found. May be unable to create items.\n", fileName );
#endif // CSTRIKE_DLL
		return false;
	}	
}
//-----------------------------------------------------------------------------
// Initializes the schema, given KV in binary form
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitBinaryBuffer( CUtlBuffer &buffer, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	Reset();
	m_pKVRawDefinition = new KeyValues( "CEconItemSchema" );
	if ( m_pKVRawDefinition->ReadAsBinary( buffer ) )
	{
		return BInitSchema( m_pKVRawDefinition, pVecErrors );
	}
	if ( pVecErrors )
	{
		pVecErrors->AddToTail( "Error parsing keyvalues" );
	}
	return false;
}

//-----------------------------------------------------------------------------
// Initializes the schema, given KV in text form
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitTextBuffer( CUtlBuffer &buffer, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	Reset();
	m_pKVRawDefinition = new KeyValues( "CEconItemSchema" );
	if ( m_pKVRawDefinition->LoadFromBuffer( NULL, buffer ) )
	{
		return BInitSchema( m_pKVRawDefinition, pVecErrors );
	}
	if ( pVecErrors )
	{
		pVecErrors->AddToTail( "Error parsing keyvalues" );
	}
	return false;
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Set up the buffer to use to reinitialize our schema next time we can do so safely.
//-----------------------------------------------------------------------------
void CEconItemSchema::MaybeInitFromBuffer( IDelayedSchemaData *pDelayedSchemaData )
{
	// Use whatever our most current data block is.
	if ( m_pDelayedSchemaData )
	{
		delete m_pDelayedSchemaData;
	}

	m_pDelayedSchemaData = pDelayedSchemaData;

#ifdef CLIENT_DLL
	// If we aren't in a game we can parse immediately now.
	if ( !engine->IsInGame() )
	{
		BInitFromDelayedBuffer();
	}
#endif // CLIENT_DLL
}

//-----------------------------------------------------------------------------
// We're in a safe place to change the contents of the schema, so do so and clean
// up whatever memory we were using.
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitFromDelayedBuffer()
{
	if ( !m_pDelayedSchemaData )
		return true;
	bool bSuccess = m_pDelayedSchemaData->InitializeSchema( this );
	delete m_pDelayedSchemaData;
	m_pDelayedSchemaData = NULL;

	return bSuccess;
}
#endif // !GC_DLL

static void CalculateKeyValuesCRCRecursive( KeyValues *pKV, CRC32_t *crc, bool bIgnoreName = false )
{
	// Hash in the key name in LOWERCASE.  Keyvalues files are not deterministic due
	// to the case insensitivity of the keys and the dependence on the existing
	// state of the name table upon entry.
	if ( !bIgnoreName )
	{
		const char *s = pKV->GetName();  
		for (;;)
		{
			unsigned char x = tolower(*s);
			CRC32_ProcessBuffer( crc, &x, 1 ); // !SPEED! This is slow, but it works.
			if (*s == '\0') break;
			++s;
		}
	}

	// Now hash in value, depending on type
	// !FIXME! This is not byte-order independent!
	switch ( pKV->GetDataType() )
	{
	case KeyValues::TYPE_NONE:
		{
			FOR_EACH_SUBKEY( pKV, pChild )
			{
				CalculateKeyValuesCRCRecursive( pChild, crc );
			}
			break;
		}
	case KeyValues::TYPE_STRING:
		{
			const char *val = pKV->GetString();
			CRC32_ProcessBuffer( crc, val, strlen(val)+1 );
			break;
		}

	case KeyValues::TYPE_INT:
		{
			int val = pKV->GetInt();
			CRC32_ProcessBuffer( crc, &val, sizeof(val) );
			break;
		}

	case KeyValues::TYPE_UINT64:
		{
			uint64 val = pKV->GetUint64();
			CRC32_ProcessBuffer( crc, &val, sizeof(val) );
			break;
		}

	case KeyValues::TYPE_FLOAT:
		{
			float val = pKV->GetFloat();
			CRC32_ProcessBuffer( crc, &val, sizeof(val) );
			break;
		}
	case KeyValues::TYPE_COLOR:
		{
			int val = pKV->GetColor().GetRawColor();
			CRC32_ProcessBuffer( crc, &val, sizeof(val) );
			break;
		}

	default:
	case KeyValues::TYPE_PTR:
	case KeyValues::TYPE_WSTRING:
		{
			Assert( !"Unsupport data type!" );
			break;
		}
	}
}

uint32 CEconItemSchema::CalculateKeyValuesVersion( KeyValues *pKV )
{
	CRC32_t crc;
	CRC32_Init( &crc );

	// Calc CRC recursively.  Ignore the very top-most
	// key name, which isn't set consistently
	CalculateKeyValuesCRCRecursive( pKV, &crc, true );
	CRC32_Final( &crc );
	return crc;
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the schema
// Input:	pKVRawDefinition - The raw KeyValues representation of the schema
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitSchema( KeyValues *pKVRawDefinition, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
#if !defined( GC_DLL )
	m_unVersion = CalculateKeyValuesVersion( pKVRawDefinition );
#endif

	m_unMinLevel = pKVRawDefinition->GetInt( "item_level_min", 0 );
	m_unMaxLevel = pKVRawDefinition->GetInt( "item_level_max", 0 );

#ifdef GC_DLL
	// Validate the integrity of the base data.
	SCHEMA_INIT_CHECK( 0 <= m_unMinLevel, CFmtStr( "Minimum Item Level must be at least 0" ) );
	SCHEMA_INIT_CHECK( m_unMinLevel <= m_unMaxLevel, CFmtStr( "Minimum Item Level must be less than or equal to Maximum Item Level" ) );
#endif // GC_DLL

	// Parse the prefabs block first so the prefabs will be populated in case anything else wants
	// to use them later.
	KeyValues *pKVPrefabs = pKVRawDefinition->FindKey( "prefabs" );
	if ( NULL != pKVPrefabs )
	{
		SCHEMA_INIT_SUBSTEP( BInitDefinitionPrefabs( pKVPrefabs, pVecErrors ) );
	}

	// Initialize the game info block
	KeyValues *pKVGameInfo = pKVRawDefinition->FindKey( "game_info" );
	SCHEMA_INIT_CHECK( NULL != pKVGameInfo, CFmtStr( "Required key \"game_info\" missing.\n" ) );

	if ( NULL != pKVGameInfo )
	{
		SCHEMA_INIT_SUBSTEP( BInitGameInfo( pKVGameInfo, pVecErrors ) );
	}

	// Initialize the qualities block
	KeyValues *pKVQualities = pKVRawDefinition->FindKey( "qualities" );
	SCHEMA_INIT_CHECK( NULL != pKVQualities, CFmtStr( "Required key \"qualities\" missing.\n" ) );

	if ( NULL != pKVQualities )
	{
		SCHEMA_INIT_SUBSTEP( BInitQualities( pKVQualities, pVecErrors ) );
	}

	// Initialize the colors block
	KeyValues *pKVColors = pKVRawDefinition->FindKey( "colors" );
	SCHEMA_INIT_CHECK( NULL != pKVColors, CFmtStr( "Required key \"colors\" missing.\n" ) );

	if ( NULL != pKVColors )
	{
		SCHEMA_INIT_SUBSTEP( BInitColors( pKVColors, pVecErrors ) );
	}

	// Initialize the attributes block
	KeyValues *pKVAttributes = pKVRawDefinition->FindKey( "attributes" );
	SCHEMA_INIT_CHECK( NULL != pKVAttributes, CFmtStr( "Required key \"attributes\" missing.\n" ) );

	if ( NULL != pKVAttributes )
	{
		SCHEMA_INIT_SUBSTEP( BInitAttributes( pKVAttributes, pVecErrors ) );
	}

#ifdef GC
/*
	// Initialize the motd block
	KeyValues *pKVMOTD = pKVRawDefinition->FindKey( "motd_entries" );
	SCHEMA_INIT_CHECK( NULL != pKVMOTD, CFmtStr( "Required key \"motd_entries\" missing.\n" ) );

	if ( NULL != pKVMOTD )
	{
		SCHEMA_INIT_SUBSTEP( GGCGameBase()->GetMOTDManager().BInitMOTDEntries( pKVMOTD, pVecErrors ) );
	}
*/
#endif 

	// Initialize the "equip_regions_list" block -- this is an optional block
	KeyValues *pKVEquipRegions = pKVRawDefinition->FindKey( "equip_regions_list" );
	if ( NULL != pKVEquipRegions )
	{
		SCHEMA_INIT_SUBSTEP( BInitEquipRegions( pKVEquipRegions, pVecErrors ) );
	}

	// Initialize the "equip_conflicts" block -- this is an optional block, though it doesn't
	// make any sense and will probably fail internally if there is no corresponding "equip_regions"
	// block as well
	KeyValues *pKVEquipRegionConflicts = pKVRawDefinition->FindKey( "equip_conflicts" );
	if ( NULL != pKVEquipRegionConflicts )
	{
		SCHEMA_INIT_SUBSTEP( BInitEquipRegionConflicts( pKVEquipRegionConflicts, pVecErrors ) );
	}

	// Initialize the items block
	KeyValues *pKVItems = pKVRawDefinition->FindKey( "items" );
	SCHEMA_INIT_CHECK( NULL != pKVItems, CFmtStr( "Required key \"items\" missing.\n" ) );

	if ( NULL != pKVItems )
	{
		SCHEMA_INIT_SUBSTEP( BInitItems( pKVItems, pVecErrors ) );
	}

	// Parse the item_sets block.
	KeyValues *pKVItemSets = pKVRawDefinition->FindKey( "item_sets" );
	SCHEMA_INIT_SUBSTEP( BInitItemSets( pKVItemSets, pVecErrors ) );

	KeyValues *pKVParticleSystems = pKVRawDefinition->FindKey( "attribute_controlled_attached_particles" );
	SCHEMA_INIT_SUBSTEP( BInitAttributeControlledParticleSystems( pKVParticleSystems, pVecErrors ) );

	// Parse any recipes block
	KeyValues *pKVRecipes = pKVRawDefinition->FindKey( "recipes" );
	SCHEMA_INIT_SUBSTEP( BInitRecipes( pKVRecipes, pVecErrors ) );

	// Reset our loot lists.
	m_mapLootLists.RemoveAll();

#ifdef GC_DLL
	// Parse the loot lists block (on the GC)
	KeyValues *pKVLootLists = pKVRawDefinition->FindKey( "loot_lists" );
	SCHEMA_INIT_SUBSTEP( BInitLootLists( pKVLootLists, pVecErrors ) );

	// Initialize the periodic score accumulation block (this needs to take place after items)
	KeyValues *pKVPeriodicScoring = pKVRawDefinition->FindKey( "periodic_score_accumulation" );
	if ( NULL != pKVPeriodicScoring )
	{
		SCHEMA_INIT_SUBSTEP( BInitPeriodicScoring( pKVPeriodicScoring, pVecErrors ) );
	}
#endif // GC_DLL

	// Parse the client loot lists block (everywhere)
	KeyValues *pKVClientLootLists = pKVRawDefinition->FindKey( "client_loot_lists" );
	SCHEMA_INIT_SUBSTEP( BInitLootLists( pKVClientLootLists, pVecErrors ) );

	// Parse the revolving loot lists block
	KeyValues *pKVRevolvingLootLists = pKVRawDefinition->FindKey( "revolving_loot_lists" );
	SCHEMA_INIT_SUBSTEP( BInitRevolvingLootLists( pKVRevolvingLootLists, pVecErrors ) );

#if defined( GC_DLL )
	// Parse any time-based rewards
	KeyValues *pKVTimeRewards = pKVRawDefinition->FindKey( "time_rewards" );
	SCHEMA_INIT_SUBSTEP( BInitTimedRewards( pKVTimeRewards, pVecErrors ) );

	KeyValues *pKVExperiments = pKVRawDefinition->FindKey( "experiments" );
	SCHEMA_INIT_SUBSTEP( BInitExperiements( pKVExperiments, pVecErrors ) );

	SCHEMA_INIT_SUBSTEP( BInitForeignImports( pVecErrors ) );
#elif defined( CLIENT_DLL ) || defined( GAME_DLL )
	KeyValues *pKVArmoryData = pKVRawDefinition->FindKey( "armory_data" );
	SCHEMA_INIT_SUBSTEP( BInitArmoryData( pKVArmoryData, pVecErrors ) );
#endif // GC_DLL

	// Parse any achievement rewards
	KeyValues *pKVAchievementRewards = pKVRawDefinition->FindKey( "achievement_rewards" );
	SCHEMA_INIT_SUBSTEP( BInitAchievementRewards( pKVAchievementRewards, pVecErrors ) );

	// Compute the number of concrete items, for each item, and cache for quick access
	SCHEMA_INIT_SUBSTEP( BInitConcreteItemCounts( pVecErrors ) );

#ifdef GC_DLL
	SCHEMA_INIT_SUBSTEP( BGCPostSchemaInitStartupChecks( pVecErrors ) );
#endif // GC_DLL

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the "game_info" section of the schema
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitGameInfo( KeyValues *pKVGameInfo, CUtlVector<CUtlString> *pVecErrors )
{
	m_unFirstValidClass = pKVGameInfo->GetInt( "first_valid_class", 0 );
	m_unLastValidClass = pKVGameInfo->GetInt( "last_valid_class", 0 );
	SCHEMA_INIT_CHECK( 0 < m_unFirstValidClass, CFmtStr( "First valid class must be greater than 0." ) );
	SCHEMA_INIT_CHECK( m_unFirstValidClass <= m_unLastValidClass, CFmtStr( "First valid class must be less than or equal to last valid class." ) );

	m_unFirstValidItemSlot = pKVGameInfo->GetInt( "first_valid_item_slot", INVALID_EQUIPPED_SLOT );
	m_unLastValidItemSlot = pKVGameInfo->GetInt( "last_valid_item_slot", INVALID_EQUIPPED_SLOT );
	SCHEMA_INIT_CHECK( INVALID_EQUIPPED_SLOT != m_unFirstValidItemSlot, CFmtStr( "first_valid_item_slot not set!" ) );
	SCHEMA_INIT_CHECK( INVALID_EQUIPPED_SLOT != m_unFirstValidItemSlot, CFmtStr( "last_valid_item_slot not set!" ) );
	SCHEMA_INIT_CHECK( m_unFirstValidItemSlot <= m_unLastValidItemSlot, CFmtStr( "First valid item slot must be less than or equal to last valid item slot." ) );

	m_unNumItemPresets = pKVGameInfo->GetInt( "num_item_presets", -1 );
	SCHEMA_INIT_CHECK( (uint32)-1 != m_unNumItemPresets, CFmtStr( "num_item_presets not set!" ) );

	return SCHEMA_INIT_SUCCESS();
}

#ifdef GC_DLL
//-----------------------------------------------------------------------------
// Purpose:	Initializes the "periodic_score_accumulation" section of the schema
//-----------------------------------------------------------------------------
struct periodic_score_event_lookup_entry_t { const char *m_pszName; eEconPeriodicScoreEvents m_Value; };
static const periodic_score_event_lookup_entry_t sPeriodicScoreEvents[] =
{
	{ "gifts_distributed",				kPeriodicScoreEvent_GiftsDistributed },
	{ "duels_won",						kPeriodicScoreEvent_DuelsWon },
	{ "map_stamps_purchased",			kPeriodicScoreEvent_MapStampsPurchased },
	{ "bots_killed",					kPeriodicScoreEvent_BotsKilled },
};

struct periodic_score_duration_lookup_entry_t { const char *m_pszName; uint32 m_Value; };
static const periodic_score_duration_lookup_entry_t sPeriodicScoreDurations[] =
{
	{ "disabled",						0 },
	{ "hourly",							60 * 60 },
	{ "daily",							60 * 60 * 24 },
	{ "weekly",							60 * 60 * 24 * 7 },
	{ "monthly",						60 * 60 * 24 * 7 * 4 },			// four weeks, not necessarily a month boundary
};

template < typename return_type, typename search_entry_type, int search_entry_array_size >
static bool LookupValueFromString( const search_entry_type(&searchArray)[search_entry_array_size], const char *pszSearch, return_type *out_pResult )
{
	Assert( out_pResult );

	for ( int i = 0; i < search_entry_array_size; i++ )
	{
		if ( !V_stricmp( pszSearch, searchArray[i].m_pszName ) )
		{
			*out_pResult = searchArray[i].m_Value;
			return true;
		}
	}

	return false;
}	

bool CEconItemSchema::BInitPeriodicScoring( KeyValues *pKVPeriodicScoring, CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_TRUE_SUBKEY( pKVPeriodicScoring, pKVScoreType )
	{
		int index = Q_atoi( pKVScoreType->GetName() );
		SCHEMA_INIT_CHECK( index == m_vecPeriodicScoreTypes.Count(), CFmtStr( "Invalid or out-of-order periodic score type '%s'", pKVScoreType->GetName() ) );

		periodic_score_t PeriodicScore;

		// Reward item definition.
		const char *pszRewardItemDefName = pKVScoreType->GetString( "reward_item_def_name", NULL );
		PeriodicScore.m_pRewardItemDefinition = pszRewardItemDefName ? GetItemDefinitionByName( pszRewardItemDefName ) : NULL;
		SCHEMA_INIT_CHECK( PeriodicScore.m_pRewardItemDefinition, CFmtStr( "Periodic score type '%s' missing reward item definition name", pKVScoreType->GetName() ) );

		// Event type via string lookup.
		const char *pszEventName = pKVScoreType->GetString( "event", "" );
		SCHEMA_INIT_CHECK( LookupValueFromString( sPeriodicScoreEvents, pszEventName, &PeriodicScore.m_eEventType ),
						   CFmtStr( "Periodic score type '%s' could not find event name '%s'", pKVScoreType->GetName(), pszEventName ) );

		// Time period via string lookup.
		const char *pszTimePeriodName = pKVScoreType->GetString( "time_period", "" );
		SCHEMA_INIT_CHECK( LookupValueFromString( sPeriodicScoreDurations, pszTimePeriodName, &PeriodicScore.m_unTimePeriodLengthInSeconds ),
						   CFmtStr( "Periodic score type '%s' could not find time period name '%s'", pKVScoreType->GetName(), pszEventName ) );

		// Alternate time period specified for use in internal Steam?
		if ( GGCHost()->GetUniverse() != k_EUniversePublic )
		{
			const char *pszInternalTimePeriodName = pKVScoreType->GetString( "time_period_internal", NULL );
			if ( pszInternalTimePeriodName )
			{
				SCHEMA_INIT_CHECK( LookupValueFromString( sPeriodicScoreDurations, pszInternalTimePeriodName, &PeriodicScore.m_unTimePeriodLengthInSeconds ),
								   CFmtStr( "Periodic score type '%s' could not find internal time period name '%s'", pKVScoreType->GetName(), pszEventName ) );
			}
		}

		m_vecPeriodicScoreTypes.AddToTail( PeriodicScore );
	}

	return SCHEMA_INIT_SUCCESS();
}
#endif // GC_DLL

//-----------------------------------------------------------------------------
// Purpose:	Initializes the "prefabs" section of the schema
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitDefinitionPrefabs( KeyValues *pKVPrefabs, CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_TRUE_SUBKEY( pKVPrefabs, pKVPrefab )
	{
		const char *pszPrefabName = pKVPrefab->GetName();

		int nMapIndex = m_mapDefinitionPrefabs.Find( pszPrefabName );

		// Make sure the item index is correct because we use this index as a reference
		SCHEMA_INIT_CHECK( 
			!m_mapDefinitionPrefabs.IsValidIndex( nMapIndex ),
			CFmtStr( "Duplicate prefab name (%s)", pszPrefabName ) );

		m_mapDefinitionPrefabs.Insert( pszPrefabName, pKVPrefab->MakeCopy() );
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the qualities section of the schema
// Input:	pKVQualities - The qualities section of the KeyValues 
//				representation of the schema
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitQualities( KeyValues *pKVQualities, CUtlVector<CUtlString> *pVecErrors )
{
	// initialize the item definitions
	if ( NULL != pKVQualities )
	{
		FOR_EACH_TRUE_SUBKEY( pKVQualities, pKVQuality )
		{
			int nQualityIndex = pKVQuality->GetInt( "value" );
			int nMapIndex = m_mapQualities.Find( nQualityIndex );

			// Make sure the item index is correct because we use this index as a reference
			SCHEMA_INIT_CHECK( 
				!m_mapQualities.IsValidIndex( nMapIndex ),
				CFmtStr( "Duplicate quality value (%d)", nQualityIndex ) );

			nMapIndex = m_mapQualities.Insert( nQualityIndex );
			SCHEMA_INIT_SUBSTEP( m_mapQualities[nMapIndex].BInitFromKV( pKVQuality, *this, pVecErrors ) );
		}
	}

	// Check the integrity of the quality definitions

	// Check for duplicate quality names
	CUtlRBTree<const char *> rbQualityNames( CaselessStringLessThan );
	rbQualityNames.EnsureCapacity( m_mapQualities.Count() );
	FOR_EACH_MAP_FAST( m_mapQualities, i )
	{
		int iIndex = rbQualityNames.Find( m_mapQualities[i].GetName() );
		SCHEMA_INIT_CHECK( 
			!rbQualityNames.IsValidIndex( iIndex ),
			CFmtStr( "Quality definition %d: Duplicate quality name %s", m_mapQualities[i].GetDBValue(), m_mapQualities[i].GetName() ) );

		if( !rbQualityNames.IsValidIndex( iIndex ) )
			rbQualityNames.Insert( m_mapQualities[i].GetName() );
	}

#ifdef GC_DLL
	// Cache the sum of all the weights in the qualities (needed for rolling qualities) and check that it's actually non-zero
	FOR_EACH_MAP_FAST( m_mapQualities, i )
	{
		m_unSumQualityWeights += m_mapQualities[i].GetWeight();
	}

	SCHEMA_INIT_CHECK( m_unSumQualityWeights > 0, CFmtStr( "The sum of the weights on qualities must be greater than 0" ) );
#endif

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitColors( KeyValues *pKVColors, CUtlVector<CUtlString> *pVecErrors )
{
	// initialize the color definitions
	if ( NULL != pKVColors )
	{
		FOR_EACH_TRUE_SUBKEY( pKVColors, pKVColor )
		{
			CEconColorDefinition *pNewColorDef = new CEconColorDefinition;

			SCHEMA_INIT_SUBSTEP( pNewColorDef->BInitFromKV( pKVColor, *this, pVecErrors ) );
			m_vecColorDefs.AddToTail( pNewColorDef );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CEconItemSchema::GetEquipRegionIndexByName( const char *pRegionName ) const
{
	FOR_EACH_VEC( m_vecEquipRegionsList, i )
	{
		const char *szEntryRegionName = m_vecEquipRegionsList[i].m_sName.Get();
		if ( !V_stricmp( szEntryRegionName, pRegionName ) )
			return i;
	}

	return -1;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
equip_region_mask_t CEconItemSchema::GetEquipRegionBitMaskByName( const char *pRegionName ) const
{
	int iRegionIndex = GetEquipRegionIndexByName( pRegionName );
	if ( !m_vecEquipRegionsList.IsValidIndex( iRegionIndex ) )
		return 0;

	equip_region_mask_t unRegionMask = 1 << m_vecEquipRegionsList[iRegionIndex].m_unBitIndex;
	Assert( unRegionMask > 0 );

	return unRegionMask;
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
void CEconItemSchema::SetEquipRegionConflict( int iRegion, unsigned int unBit )
{
	Assert( m_vecEquipRegionsList.IsValidIndex( iRegion ) );

	equip_region_mask_t unRegionMask = 1 << unBit;
	Assert( unRegionMask > 0 );

	m_vecEquipRegionsList[iRegion].m_unMask |= unRegionMask;
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
equip_region_mask_t CEconItemSchema::GetEquipRegionMaskByName( const char *pRegionName ) const
{
	int iRegionIdx = GetEquipRegionIndexByName( pRegionName );
	if ( iRegionIdx < 0 )
		return 0;

	return m_vecEquipRegionsList[iRegionIdx].m_unMask;
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
void CEconItemSchema::AssignDefaultBodygroupState( const char *pszBodygroupName, int iValue )
{
	// Flip the value passed in -- if we specify in the schema that a region should be off, we assume that it's
	// on by default.
	int iDefaultValue = iValue == 0 ? 1 : 0;

	// Make sure that we're constantly reinitializing our default value to the same default value. This is sort
	// of dumb but it works for everything we've got now. In the event that conflicts start cropping up it would
	// be easy enough to make a new schema section.
	int iIndex = m_mapDefaultBodygroupState.Find( pszBodygroupName );
	if ( (m_mapDefaultBodygroupState.IsValidIndex( iIndex ) && m_mapDefaultBodygroupState[iIndex] != iDefaultValue) ||
		 (iValue < 0 || iValue > 1) )
	{
		EmitWarning( SPEW_GC, 4, "Unable to get accurate read on whether bodygroup '%s' is enabled or disabled by default. (The schema is fine, but the code is confused and could stand to be made smarter.)\n", pszBodygroupName );
	}

	if ( !m_mapDefaultBodygroupState.IsValidIndex( iIndex ) )
	{
		m_mapDefaultBodygroupState.Insert( pszBodygroupName, iDefaultValue );
	}
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitEquipRegions( KeyValues *pKVEquipRegions, CUtlVector<CUtlString> *pVecErrors )
{
	CUtlVector<const char *> vecNames;

	FOR_EACH_SUBKEY( pKVEquipRegions, pKVRegion )
	{
		const char *pRegionKeyName = pKVRegion->GetName();

		vecNames.Purge();

		// The "shared" name is special for equip regions -- it means that all of the sub-regions specified
		// will use the same bit to store equipped-or-not data, but that one bit can be accessed by a whole
		// bunch of different names. This is useful in TF where different classes have different regions, but
		// those regions cannot possibly conflict with each other. For example, "scout_backpack" cannot possibly
		// overlap with "pyro_shoulder" because they can't even be equipped on the same character.
		if ( pRegionKeyName && !Q_stricmp( pRegionKeyName, "shared" ) )
		{
			FOR_EACH_SUBKEY( pKVRegion, pKVSharedRegionName )
			{
				vecNames.AddToTail( pKVSharedRegionName->GetName() );
			}
		}
		// We have a standard name -- this one entry is its own equip region.
		else
		{
			vecNames.AddToTail( pRegionKeyName );
		}

		// What bit will this equip region use to mask against conflicts? If we don't have any equip regions
		// at all, we'll use the base bit, otherwise we just grab one higher than whatever we used last.
		unsigned int unNewBitIndex = m_vecEquipRegionsList.Count() <= 0 ? 0 : m_vecEquipRegionsList.Tail().m_unBitIndex + 1;
		
		FOR_EACH_VEC( vecNames, i )
		{
			const char *pRegionName = vecNames[i];

			// Make sure this name is unique.
			if ( GetEquipRegionIndexByName( pRegionName ) >= 0 )
			{
				pVecErrors->AddToTail( CFmtStr( "Duplicate equip region named \"%s\".", pRegionName ).Access() );
				continue;
			}

			// Make a new region.
			EquipRegion newEquipRegion;
			newEquipRegion.m_sName		= pRegionName;
			newEquipRegion.m_unMask		= 0;				// we'll update this mask later
			newEquipRegion.m_unBitIndex	= unNewBitIndex;

			int iIdx = m_vecEquipRegionsList.AddToTail( newEquipRegion );

			// Tag this region to conflict with itself so that if nothing else two items in the same
			// region can't equip over each other.
			SetEquipRegionConflict( iIdx, unNewBitIndex );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitEquipRegionConflicts( KeyValues *pKVEquipRegionConflicts, CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_TRUE_SUBKEY( pKVEquipRegionConflicts, pKVConflict )
	{
		// What region is the base of this conflict?
		const char *pRegionName = pKVConflict->GetName();
		int iRegionIdx = GetEquipRegionIndexByName( pRegionName );
		if ( iRegionIdx < 0 )
		{
			pVecErrors->AddToTail( CFmtStr( "Unable to find base equip region named \"%s\" for conflicts.", pRegionName ).Access() );
			continue;
		}

		FOR_EACH_SUBKEY( pKVConflict, pKVConflictOther )
		{
			const char *pOtherRegionName = pKVConflictOther->GetName();
			int iOtherRegionIdx = GetEquipRegionIndexByName( pOtherRegionName );
			if ( iOtherRegionIdx < 0 )
			{
				pVecErrors->AddToTail( CFmtStr( "Unable to find other equip region named \"%s\" for conflicts.", pOtherRegionName ).Access() );
				continue;
			}

			SetEquipRegionConflict( iRegionIdx,		 m_vecEquipRegionsList[iOtherRegionIdx].m_unBitIndex );
			SetEquipRegionConflict( iOtherRegionIdx, m_vecEquipRegionsList[iRegionIdx].m_unBitIndex );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:	Initializes the attributes section of the schema
// Input:	pKVAttributes - The attributes section of the KeyValues 
//				representation of the schema
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitAttributes( KeyValues *pKVAttributes, CUtlVector<CUtlString> *pVecErrors )
{
	// Initialize the attribute definitions
	FOR_EACH_TRUE_SUBKEY( pKVAttributes, pKVAttribute )
	{
		int nAttrIndex = Q_atoi( pKVAttribute->GetName() );
		int nMapIndex = m_mapAttributes.Find( nAttrIndex );

		// Make sure the index is positive
		SCHEMA_INIT_CHECK( 
			nAttrIndex >= 0,
			CFmtStr( "Attribute definition index %d must be greater than or equal to zero", nAttrIndex ) );

		// Make sure the attribute index is not repeated
		SCHEMA_INIT_CHECK( 
			!m_mapAttributes.IsValidIndex( nMapIndex ),
			CFmtStr( "Duplicate attribute definition index (%d)", nAttrIndex ) );

		nMapIndex = m_mapAttributes.Insert( nAttrIndex );

		SCHEMA_INIT_SUBSTEP( m_mapAttributes[nMapIndex].BInitFromKV( pKVAttribute, *this, pVecErrors ) );
	}

	// Check the integrity of the attribute definitions

	// Check for duplicate attribute definition names
	CUtlRBTree<const char *> rbAttributeNames( CaselessStringLessThan );
	rbAttributeNames.EnsureCapacity( m_mapAttributes.Count() );
	FOR_EACH_MAP_FAST( m_mapAttributes, i )
	{
		int iIndex = rbAttributeNames.Find( m_mapAttributes[i].GetDefinitionName() );
		SCHEMA_INIT_CHECK( 
			!rbAttributeNames.IsValidIndex( iIndex ),
			CFmtStr( "Attribute definition %d: Duplicate name \"%s\"", m_mapAttributes.Key( i ), m_mapAttributes[i].GetDefinitionName() ) );
		if( !rbAttributeNames.IsValidIndex( iIndex ) )
			rbAttributeNames.Insert( m_mapAttributes[i].GetDefinitionName() );
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:	Initializes the items section of the schema
// Input:	pKVItems - The items section of the KeyValues 
//				representation of the schema
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitItems( KeyValues *pKVItems, CUtlVector<CUtlString> *pVecErrors )
{
	// initialize the item definitions
	if ( NULL != pKVItems )
	{
		FOR_EACH_TRUE_SUBKEY( pKVItems, pKVItem )
		{
			if ( Q_stricmp( pKVItem->GetName(), "default" ) == 0 )
			{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
				SCHEMA_INIT_CHECK(
					m_pDefaultItemDefinition == NULL,
					CFmtStr( "Duplicate 'default' item definition." ) );

				m_pDefaultItemDefinition = CreateEconItemDefinition();
				SCHEMA_INIT_SUBSTEP( m_pDefaultItemDefinition->BInitFromKV( pKVItem, *this, pVecErrors ) );
#endif
			}
			else
			{
				int nItemIndex = Q_atoi( pKVItem->GetName() );
				int nMapIndex = m_mapItems.Find( nItemIndex );

				// Make sure the item index is correct because we use this index as a reference
				SCHEMA_INIT_CHECK( 
					!m_mapItems.IsValidIndex( nMapIndex ),
					CFmtStr( "Duplicate item definition (%d)", nItemIndex ) );

				// Check to make sure the index is positive
				SCHEMA_INIT_CHECK( 
					nItemIndex >= 0,
					CFmtStr( "Item definition index %d must be greater than or equal to zero", nItemIndex ) );

				CEconItemDefinition *pItemDef = CreateEconItemDefinition();
				nMapIndex = m_mapItems.Insert( nItemIndex, pItemDef );
				SCHEMA_INIT_SUBSTEP( m_mapItems[nMapIndex]->BInitFromKV( pKVItem, *this, pVecErrors ) );
			}
		}
	}

	// Check the integrity of the item definitions
	CUtlRBTree<const char *> rbItemNames( CaselessStringLessThan );
	rbItemNames.EnsureCapacity( m_mapItems.Count() );
	FOR_EACH_MAP_FAST( m_mapItems, i )
	{
		CEconItemDefinition *pItemDef = m_mapItems[ i ];

		// Check for duplicate item definition names
		int iIndex = rbItemNames.Find( pItemDef->GetDefinitionName() );
		SCHEMA_INIT_CHECK( 
			!rbItemNames.IsValidIndex( iIndex ),
			CFmtStr( "Item definition %s: Duplicate name on index %d", pItemDef->GetDefinitionName(), m_mapItems.Key( i ) ) );
		if( !rbItemNames.IsValidIndex( iIndex ) )
			rbItemNames.Insert( m_mapItems[i]->GetDefinitionName() );

		// Link up armory and store mappings for the item
		SCHEMA_INIT_SUBSTEP( pItemDef->BInitItemMappings( *this, pVecErrors ) );
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
const CEconItemSetDefinition* CEconItemSchema::GetItemSet( const char* pSetName, int *piIndex ) const
{
	for ( unsigned int i=0; i<m_mapItemSets.Count(); ++i )
	{
		if ( !Q_strcmp( m_mapItemSets.Key(i), pSetName ) )
		{
			if ( piIndex )
			{
				*piIndex = i;
			}
			return (CEconItemSetDefinition*) &(m_mapItemSets[i]);
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:	Parses the Item Sets section.
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitItemSets( KeyValues *pKVItemSets, CUtlVector<CUtlString> *pVecErrors )
{
	m_mapItemSets.RemoveAll();

	if ( NULL != pKVItemSets )
	{
		FOR_EACH_TRUE_SUBKEY( pKVItemSets, pKVItemSet )
		{
			const char* setName = pKVItemSet->GetName();

			SCHEMA_INIT_CHECK( setName != NULL, CFmtStr( "All itemsets must have names.") );

			if ( m_mapItemSets.Count() > 0 )
			{
				SCHEMA_INIT_CHECK( GetItemSet( setName ) == NULL, CFmtStr( "Duplicate itemset name (%s) found!", setName ) );
			}

			int idx = m_mapItemSets.Insert( setName );
			SCHEMA_INIT_SUBSTEP( m_mapItemSets[idx].BInitFromKV( pKVItemSet, *this, pVecErrors ) );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the timed rewards section of the schema
// Input:	pKVTimedRewards - The timed_rewards section of the KeyValues 
//				representation of the schema
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitTimedRewards( KeyValues *pKVTimedRewards, CUtlVector<CUtlString> *pVecErrors )
{
	m_vecTimedRewards.RemoveAll();

	// initialize the rewards sections
	if ( NULL != pKVTimedRewards )
	{
		FOR_EACH_TRUE_SUBKEY( pKVTimedRewards, pKVTimedReward )
		{
			int index = m_vecTimedRewards.AddToTail();
			SCHEMA_INIT_SUBSTEP( m_vecTimedRewards[index].BInitFromKV( pKVTimedReward, *this, pVecErrors ) );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
const CTimedItemRewardDefinition* CEconItemSchema::GetTimedReward( eTimedRewardType type ) const
{
	if ( (int)type < m_vecTimedRewards.Count() )
	{
		return &m_vecTimedRewards[type];
	}
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
const CEconLootListDefinition* CEconItemSchema::GetLootListByName( const char* pListName, int *out_piIndex ) const
{
	for ( unsigned int i=0; i<m_mapLootLists.Count(); ++i )
	{
		if ( !Q_strcmp( m_mapLootLists.Key(i), pListName ) )
		{
			if ( out_piIndex )
			{
				*out_piIndex = i;
			}
			return &(m_mapLootLists[i]);
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the loot lists section of the schema
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitLootLists( KeyValues *pKVLootLists, CUtlVector<CUtlString> *pVecErrors )
{
	if ( NULL != pKVLootLists )
	{
 		FOR_EACH_TRUE_SUBKEY( pKVLootLists, pKVLootList )
		{
			const char* listName = pKVLootList->GetName();

			SCHEMA_INIT_CHECK( listName != NULL, CFmtStr( "All lootlists must have names.") );

			if ( m_mapLootLists.Count() > 0 )
			{
				SCHEMA_INIT_CHECK( GetLootListByName( listName ) == NULL, CFmtStr( "Duplicate lootlist name (%s) found!", listName ) );
			}

			int idx = m_mapLootLists.Insert( listName );
			SCHEMA_INIT_SUBSTEP( m_mapLootLists[idx].BInitFromKV( pKVLootList, *this, pVecErrors ) );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the revolving loot lists section of the schema
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitRevolvingLootLists( KeyValues *pKVLootLists, CUtlVector<CUtlString> *pVecErrors )
{
	m_mapRevolvingLootLists.RemoveAll();

	if ( NULL != pKVLootLists )
	{
		FOR_EACH_SUBKEY( pKVLootLists, pKVList )
		{
			int iListIdx = pKVList->GetInt();
			const char* strListName = pKVList->GetName();
			m_mapRevolvingLootLists.Insert( iListIdx, strListName );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:	Initializes the recipes section of the schema
// Input:	pKVRecipes - The recipes section of the KeyValues 
//				representation of the schema
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitRecipes( KeyValues *pKVRecipes, CUtlVector<CUtlString> *pVecErrors )
{
	m_mapRecipes.RemoveAll();

	// initialize the rewards sections
	if ( NULL != pKVRecipes )
	{
		FOR_EACH_TRUE_SUBKEY( pKVRecipes, pKVRecipe )
		{
			int nRecipeIndex = Q_atoi( pKVRecipe->GetName() );
			int nMapIndex = m_mapRecipes.Find( nRecipeIndex );

			// Make sure the recipe index is correct because we use this index as a reference
			SCHEMA_INIT_CHECK( 
				!m_mapRecipes.IsValidIndex( nMapIndex ),
				CFmtStr( "Duplicate recipe definition (%d)", nRecipeIndex ) );

			// Check to make sure the index is positive
			SCHEMA_INIT_CHECK( 
				nRecipeIndex >= 0,
				CFmtStr( "Recipe definition index %d must be greater than or equal to zero", nRecipeIndex ) );

			CEconCraftingRecipeDefinition *recipeDef = CreateCraftingRecipeDefinition();
			SCHEMA_INIT_SUBSTEP( recipeDef->BInitFromKV( pKVRecipe, *this, pVecErrors ) );

			// On clients, toss out any recipes that aren't always known. (Really, the clients
			// shouldn't ever get these, but just in case.)
#if defined(CLIENT_DLL) || defined(GAME_DLL)
			if ( recipeDef->IsAlwaysKnown() )
#endif // !GC_DLL
			{
#ifdef _DEBUG
				// Sanity check in debug builds so that we know we aren't putting the same recipe in
				// multiple times.
				FOR_EACH_MAP_FAST( m_mapRecipes, i )
				{
					Assert( i != nRecipeIndex );
					Assert( m_mapRecipes[i] != recipeDef );
				}
#endif // _DEBUG

				// Store this recipe.
				m_mapRecipes.Insert( nRecipeIndex, recipeDef );
			}
		}
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:	Builds the name of a achievement in the form App<ID>.<AchName>
// Input:	unAppID - native app ID
//			pchNativeAchievementName - name of the achievement in its native app
// Returns: The combined achievement name
//-----------------------------------------------------------------------------
CUtlString CEconItemSchema::ComputeAchievementName( AppId_t unAppID, const char *pchNativeAchievementName ) 
{
	return CFmtStr1024( "App%u.%s", unAppID, pchNativeAchievementName ).Access();
}


//-----------------------------------------------------------------------------
// Purpose:	Initializes the achievement rewards section of the schema
// Input:	pKVAchievementRewards - The achievement_rewards section of the KeyValues 
//				representation of the schema
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitAchievementRewards( KeyValues *pKVAchievementRewards, CUtlVector<CUtlString> *pVecErrors )
{
	m_dictAchievementRewards.RemoveAll();
	m_mapAchievementRewardsByData.PurgeAndDeleteElements();

	// initialize the rewards sections
	if ( NULL != pKVAchievementRewards )
	{
		FOR_EACH_SUBKEY( pKVAchievementRewards, pKVReward )
		{
			AchievementAward_t award;
			if( pKVReward->GetDataType() == KeyValues::TYPE_NONE )
			{
				int32 nItemIndex = pKVReward->GetInt( "DefIndex", -1 );
				if( nItemIndex != -1 )
				{
					award.m_vecDefIndex.AddToTail( (uint16)nItemIndex );			
				}
				else
				{
					KeyValues *pkvItems = pKVReward->FindKey( "Items" );
					SCHEMA_INIT_CHECK( 
						pkvItems != NULL,
						CFmtStr( "Complex achievement %s must have an Items key or a DefIndex field", pKVReward->GetName() ) );
					if( !pkvItems )
					{
						continue;
					}

					FOR_EACH_VALUE( pkvItems, pkvItem )
					{
						award.m_vecDefIndex.AddToTail( (uint16)Q_atoi( pkvItem->GetName() ) );
					}
				}

			}
			else
			{
				award.m_vecDefIndex.AddToTail( (uint16)pKVReward->GetInt("", -1 ) );
			} 
		
			// make sure all the item types are valid
			bool bFoundAllItems = true;
			FOR_EACH_VEC( award.m_vecDefIndex, nItem )
			{
				const CEconItemDefinition *pDefn = GetItemDefinition( award.m_vecDefIndex[nItem] );
				SCHEMA_INIT_CHECK( 
					pDefn != NULL,
					CFmtStr( "Item definition index %d in achievement reward %s was not found", award.m_vecDefIndex[nItem], pKVReward->GetName() ) );
				if( !pDefn )
				{
					bFoundAllItems = false;
				}
			}
			if( !bFoundAllItems )
				continue;

			SCHEMA_INIT_CHECK( 
				award.m_vecDefIndex.Count() > 0,
				CFmtStr( "Achievement reward %s has no items!", pKVReward->GetName() ) );
			if( award.m_vecDefIndex.Count() == 0 )
				continue;

#ifdef GC_DLL
			award.m_unSourceAppId = GGCBase()->GetAppID();
#else		
			award.m_unSourceAppId = k_uAppIdInvalid;
#endif		
			if( pKVReward->GetDataType() == KeyValues::TYPE_NONE )
			{
				// cross game achievement
				award.m_sNativeName = pKVReward->GetName();
				award.m_unAuditData = pKVReward->GetInt( "AuditData", 0 );
				award.m_unSourceAppId = pKVReward->GetInt( "SourceAppID", award.m_unSourceAppId );
			}
			else
			{
				award.m_sNativeName = pKVReward->GetName();
				award.m_unAuditData = 0;
			}


#ifdef GC_DLL
			// Check to make sure the audit data is valid
			SCHEMA_INIT_CHECK( 
				award.m_unSourceAppId >= 0,
				CFmtStr( "Source App ID in achievement reward %s must be valid", award.m_unSourceAppId, pKVReward->GetName() ) );
			if( award.m_unSourceAppId == k_uAppIdInvalid )
				continue;

			if( !GGCGameBase()->BYieldingLoadStats( award.m_unSourceAppId ) )
			{
				// this will often fail in a dev universe
				if( GGCHost()->GetUniverse() != k_EUniverseDev )
				{
					SCHEMA_INIT_CHECK( 
						false,
						CFmtStr( "Unable to load stats schema for cross-game achievement %s for app %d", pKVReward->GetName(), award.m_unSourceAppId ) );
				}
				continue;
			}

			const CGCStatsSchema *pStatsSchema = GGCGameBase()->GetStatsSchema( award.m_unSourceAppId );
			if( !pStatsSchema )
			{
				SCHEMA_INIT_CHECK( 
					false,
					CFmtStr( "Unable to retrieve stats schema for cross-game achievement %s for app %d", pKVReward->GetName(), award.m_unSourceAppId ) );
				continue;
			}

			if( award.m_unAuditData == 0 )
			{
				uint16 usStatID, usBitID;
				if( !pStatsSchema->BGetAchievementBit( award.m_sNativeName, &usStatID, &usBitID ) )
				{
					SCHEMA_INIT_CHECK( 
						false,
						CFmtStr( "Unable to find achievement %s for app %d", award.m_sNativeName.Get(), award.m_unSourceAppId ) );
					continue;
				}

				award.m_unAuditData = ( usStatID <<16 ) | usBitID;
			}
#endif // GC_DLL


			AchievementAward_t *pAward = new AchievementAward_t;
			*pAward = award;

			m_dictAchievementRewards.Insert( ComputeAchievementName( pAward->m_unSourceAppId, pAward->m_sNativeName ), pAward );
			m_mapAchievementRewardsByData.Insert( pAward->m_unAuditData, pAward );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose: Go through all items and cache the number of concrete items in each.
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitConcreteItemCounts( CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_MAP_FAST( m_mapItems, i )
	{
		CEconItemDefinition *pItemDef = m_mapItems[ i ];
		pItemDef->m_unNumConcreteItems = CalculateNumberOfConcreteItems( pItemDef );
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Returns the number of actual "real" items referenced by the item definition
// (i.e. items that would take up space in the inventory)
//-----------------------------------------------------------------------------
int CEconItemSchema::CalculateNumberOfConcreteItems( const CEconItemDefinition *pItemDef )
{
	AssertMsg( pItemDef, "NULL item definition!  This should not happen!" );
	if ( !pItemDef )
		return 0;

	if ( pItemDef->IsBundle() )
	{
		uint32 unNumConcreteItems = 0;
		
		const bundleinfo_t *pBundle = pItemDef->GetBundleInfo();
		for ( int i = 0; i < pBundle->vecItemDefIDs.Count(); ++i )
		{
			item_definition_index_t usBundleItemDef = pBundle->vecItemDefIDs[i];
			CEconItemDefinition *pBundledItemDef = GetItemDefinition( usBundleItemDef );
			unNumConcreteItems += CalculateNumberOfConcreteItems( pBundledItemDef );
		}

		return unNumConcreteItems;
	}

	return 1;
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the attribute-controlled-particle-systems section of the schema
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitAttributeControlledParticleSystems( KeyValues *pKVParticleSystems, CUtlVector<CUtlString> *pVecErrors )
{
	m_mapAttributeControlledParticleSystems.RemoveAll();
	if ( NULL != pKVParticleSystems )
	{
		FOR_EACH_TRUE_SUBKEY( pKVParticleSystems, pKVEntry )
		{
			int32 nItemIndex = atoi( pKVEntry->GetName() );
			// Check to make sure the index is positive
			SCHEMA_INIT_CHECK( 
				nItemIndex > 0,
				CFmtStr( "Particle system index %d greater than zero", nItemIndex ) );
			if ( nItemIndex <= 0 )
				continue;
			int iIndex = m_mapAttributeControlledParticleSystems.Insert( nItemIndex );
			attachedparticlesystem_t &system = m_mapAttributeControlledParticleSystems[iIndex];
			system.pszSystemName = pKVEntry->GetString( "system", NULL );
			system.pszAttachmentName = pKVEntry->GetString( "attachment", NULL );
			system.bFollowRootBone = pKVEntry->GetInt( "attach_to_rootbone", 0 ) != 0;
			system.iCustomType = 0;
			system.nSystemID = nItemIndex;
		}
	}
	return SCHEMA_INIT_SUCCESS();
}

#ifdef GC_DLL
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const CEconItemSchema::periodic_score_t& CEconItemSchema::GetPeriodicScoreInfo( int iPeriodicScoreIndex ) const
{
	Assert( GetPeriodicScoreTypeList().IsValidIndex( iPeriodicScoreIndex ) );

	return GetPeriodicScoreTypeList()[ iPeriodicScoreIndex ];
}
#endif

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose:	Clones the specified item definition, and returns the new item def.
//-----------------------------------------------------------------------------
void CEconItemSchema::ItemTesting_CreateTestDefinition( int iCloneFromItemDef, int iNewDef, KeyValues *pNewKV )
{
	int nMapIndex = m_mapItems.Find( iNewDef );
	if ( !m_mapItems.IsValidIndex( nMapIndex ) )
	{
		nMapIndex = m_mapItems.Insert( iNewDef, CreateEconItemDefinition() );
	}

	// Find & copy the clone item def's data in
	CEconItemDefinition *pCloneDef = GetItemDefinition( iCloneFromItemDef );
	if ( !pCloneDef )
		return;
	m_mapItems[nMapIndex]->CopyPolymorphic( pCloneDef );

	// Then stomp it with the KV test contents
	m_mapItems[nMapIndex]->BInitFromTestItemKVs( iNewDef, pNewKV, *this );
}

//-----------------------------------------------------------------------------
// Purpose:	Discards the specified item definition
//-----------------------------------------------------------------------------
void CEconItemSchema::ItemTesting_DiscardTestDefinition( int iDef )
{
	m_mapItems.Remove( iDef );
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the armory data section of the schema
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitArmoryData( KeyValues *pKVArmoryData, CUtlVector<CUtlString> *pVecErrors )
{
	m_dictArmoryItemDataStrings.RemoveAll();
	m_dictArmoryAttributeDataStrings.RemoveAll();
	if ( NULL != pKVArmoryData )
	{
		KeyValues *pKVItemTypes = pKVArmoryData->FindKey( "armory_item_types" );
		if ( pKVItemTypes )
		{
			FOR_EACH_SUBKEY( pKVItemTypes, pKVEntry )
			{
				const char *pszDataKey = pKVEntry->GetName();
				const CUtlConstString sLocString( pKVEntry->GetString() );
				m_dictArmoryItemTypesDataStrings.Insert( pszDataKey, sLocString );
			}
		}

		pKVItemTypes = pKVArmoryData->FindKey( "armory_item_classes" );
		if ( pKVItemTypes )
		{
			FOR_EACH_SUBKEY( pKVItemTypes, pKVEntry )
			{
				const char *pszDataKey = pKVEntry->GetName();
				const CUtlConstString sLocString( pKVEntry->GetString() );
				m_dictArmoryItemClassesDataStrings.Insert( pszDataKey, sLocString );
			}
		}

		KeyValues *pKVAttribs = pKVArmoryData->FindKey( "armory_attributes" );
		if ( pKVAttribs )
		{
			FOR_EACH_SUBKEY( pKVAttribs, pKVEntry )
			{
				const char *pszDataKey = pKVEntry->GetName();
				const CUtlConstString sLocString( pKVEntry->GetString() );
				m_dictArmoryAttributeDataStrings.Insert( pszDataKey, sLocString );
			}
		}

		KeyValues *pKVItems = pKVArmoryData->FindKey( "armory_items" );
		if ( pKVItems )
		{
			FOR_EACH_SUBKEY( pKVItems, pKVEntry )
			{
				const char *pszDataKey = pKVEntry->GetName();
				const CUtlConstString sLocString( pKVEntry->GetString() );
				m_dictArmoryItemDataStrings.Insert( pszDataKey, sLocString );
			}
		}
	}
	return SCHEMA_INIT_SUCCESS();
}
#endif


#ifdef GC_DLL
//-----------------------------------------------------------------------------
// Purpose:	Returns the item awarded for an achievement.
// Input:	pchAchievementName - The achievement that was awarded.
// Output:	The achievement struct for this reward.
//-----------------------------------------------------------------------------
const AchievementAward_t * CEconItemSchema::GetAchievementReward( const char *pchAchievementName, AppId_t unAppID ) const
{
	int nRewardIndex = m_dictAchievementRewards.Find( ComputeAchievementName( unAppID, pchAchievementName ) );

	if( m_dictAchievementRewards.IsValidIndex( nRewardIndex ) )
		return m_dictAchievementRewards[ nRewardIndex ];
	else
		return NULL;
}


//-----------------------------------------------------------------------------
// Purpose:	Returns the achievement award that matches the provided data or NULL
//			if there is no such award.
// Input:	unData - The data field that would be stored in ItemAudit
//-----------------------------------------------------------------------------
const AchievementAward_t *CEconItemSchema::GetAchievementRewardByData( uint32 unData ) const
{
	uint nIndex = m_mapAchievementRewardsByData.Find( unData );
	if( m_mapAchievementRewardsByData.IsValidIndex( nIndex ) )
	{
		return m_mapAchievementRewardsByData[nIndex];
	}
	else
	{
		return NULL;
	}
}


#endif // GC_DLL


//-----------------------------------------------------------------------------
// Purpose:	Returns the achievement award that matches the provided defindex or NULL
//			if there is no such award.
// Input:	unData - The data field that would be stored in ItemAudit
//-----------------------------------------------------------------------------
const AchievementAward_t *CEconItemSchema::GetAchievementRewardByDefIndex( uint16 usDefIndex ) const
{
	FOR_EACH_MAP_FAST( m_mapAchievementRewardsByData, nIndex )
	{
		if( m_mapAchievementRewardsByData[nIndex]->m_vecDefIndex.HasElement( usDefIndex ) )
			return m_mapAchievementRewardsByData[nIndex];
	}
	return NULL;
}


//-----------------------------------------------------------------------------
// Purpose:	Gets a quality value for a name.
// Input:	pchName - The name to translate.
//			nQuality - (out)The quality number for this name, if found.
// Output:	True if the string matched a quality for this schema, false otherwise.
//-----------------------------------------------------------------------------
bool CEconItemSchema::BGetItemQualityFromName( const char *pchName, uint8 *nQuality ) const
{
	if ( 0 == Q_stricmp( "any", pchName ) )
	{
		*nQuality = k_unItemQuality_Any;
		return true;
	}

	FOR_EACH_MAP_FAST( m_mapQualities, i )
	{
		if ( 0 == Q_stricmp( m_mapQualities[i].GetName(), pchName ) )
		{
			*nQuality = m_mapQualities[i].GetDBValue();
			return true;
		}
	}

	return false;
}


//-----------------------------------------------------------------------------
// Purpose:	Gets a quality definition for an index
// Input:	nQuality - The quality to get.
// Output:	A pointer to the desired definition, or NULL if it is not found.
//-----------------------------------------------------------------------------
const CEconItemQualityDefinition *CEconItemSchema::GetQualityDefinition( int nQuality ) const
{ 
	int iIndex = m_mapQualities.Find( nQuality );
	if ( m_mapQualities.IsValidIndex( iIndex ) )
		return &m_mapQualities[iIndex]; 
	return NULL;
}

const CEconItemQualityDefinition *CEconItemSchema::GetQualityDefinitionByName( const char *pszDefName ) const
{
	FOR_EACH_MAP_FAST( m_mapQualities, i )
	{
		if ( V_stricmp( pszDefName, m_mapQualities[i].GetName()) == 0 )
			return &m_mapQualities[i]; 
	}
	return NULL;
}


//-----------------------------------------------------------------------------
// Purpose:	Gets an item definition for the specified definition index
// Input:	iItemIndex - The index of the desired definition.
// Output:	A pointer to the desired definition, or NULL if it is not found.
//-----------------------------------------------------------------------------
CEconItemDefinition *CEconItemSchema::GetItemDefinition( int iItemIndex )
{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
#if !defined(CSTRIKE_DLL)
	AssertMsg( GetDefaultItemDefinition(), "No default item definition set up for item schema." );
#endif // CSTRIKE_DLL
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)

	int iIndex = m_mapItems.Find( iItemIndex );
	if ( m_mapItems.IsValidIndex( iIndex ) )
		return m_mapItems[iIndex]; 

#if defined( GC_DLL ) || defined( EXTERNALTESTS_DLL )
	return NULL;
#else // !GC_DLL
	if ( GetDefaultItemDefinition() )
		return GetDefaultItemDefinition();

#if !defined(CSTRIKE_DLL)
	// We shouldn't ever get down here, but all the same returning a valid pointer is very slightly
	// a better plan than returning an invalid pointer to code that won't check to see if it's valid.
	static CEconItemDefinition *s_pEmptyDefinition = CreateEconItemDefinition();
	return s_pEmptyDefinition;
#else
	return NULL;
#endif // CSTRIKE_DLL

#endif // GC_DLL
}
const CEconItemDefinition *CEconItemSchema::GetItemDefinition( int iItemIndex ) const
{
	return const_cast<CEconItemSchema *>(this)->GetItemDefinition( iItemIndex );
}

//-----------------------------------------------------------------------------
// Purpose:	Gets an item definition that has a name matching the specified name.
// Input:	pszDefName - The name of the desired definition.
// Output:	A pointer to the desired definition, or NULL if it is not found.
//-----------------------------------------------------------------------------
CEconItemDefinition *CEconItemSchema::GetItemDefinitionByName( const char *pszDefName )
{
	// This shouldn't happen, but let's not crash if it ever does.
	Assert( pszDefName != NULL );
	if ( pszDefName == NULL )
		return NULL;

	FOR_EACH_MAP_FAST( m_mapItems, i )
	{
		if ( V_stricmp( pszDefName, m_mapItems[i]->GetDefinitionName()) == 0 )
			return m_mapItems[i]; 
	}
	return NULL;
}

const CEconItemDefinition *CEconItemSchema::GetItemDefinitionByName( const char *pszDefName ) const
{
	return const_cast<CEconItemSchema *>(this)->GetItemDefinitionByName( pszDefName );
}

//-----------------------------------------------------------------------------
// Purpose:	Gets an attribute definition for an index
// Input:	iAttribIndex - The index of the desired definition.
// Output:	A pointer to the desired definition, or NULL if it is not found.
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition *CEconItemSchema::GetAttributeDefinition( int iAttribIndex )
{ 
	int iIndex = m_mapAttributes.Find( iAttribIndex );
	if ( m_mapAttributes.IsValidIndex( iIndex ) )
		return &m_mapAttributes[iIndex]; 
	return NULL;
}
const CEconItemAttributeDefinition *CEconItemSchema::GetAttributeDefinition( int iAttribIndex ) const
{
	return const_cast<CEconItemSchema *>(this)->GetAttributeDefinition( iAttribIndex );
}

CEconItemAttributeDefinition *CEconItemSchema::GetAttributeDefinitionByName( const char *pszDefName )
{
	VPROF_BUDGET( "CEconItemSchema::GetAttributeDefinitionByName", VPROF_BUDGETGROUP_STEAM );
	FOR_EACH_MAP_FAST( m_mapAttributes, i )
	{
		if ( V_stricmp( pszDefName, m_mapAttributes[i].GetDefinitionName()) == 0 )
			return &m_mapAttributes[i]; 
	}
	return NULL;
}
const CEconItemAttributeDefinition *CEconItemSchema::GetAttributeDefinitionByName( const char *pszDefName ) const
{
	return const_cast<CEconItemSchema *>(this)->GetAttributeDefinitionByName( pszDefName );
}

//-----------------------------------------------------------------------------
// Purpose:	Gets a recipe definition for an index
// Input:	iRecipeIndex - The index of the desired definition.
// Output:	A pointer to the desired definition, or NULL if it is not found.
//-----------------------------------------------------------------------------
CEconCraftingRecipeDefinition *CEconItemSchema::GetRecipeDefinition( int iRecipeIndex )
{ 
	int iIndex = m_mapRecipes.Find( iRecipeIndex );
	if ( m_mapRecipes.IsValidIndex( iIndex ) )
		return m_mapRecipes[iIndex]; 
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CEconColorDefinition *CEconItemSchema::GetColorDefinitionByName( const char *pszDefName )
{
	FOR_EACH_VEC( m_vecColorDefs, i )
	{
		if ( !Q_stricmp( m_vecColorDefs[i]->GetName(), pszDefName ) )
			return m_vecColorDefs[i];
	}
	return NULL;
}
const CEconColorDefinition *CEconItemSchema::GetColorDefinitionByName( const char *pszDefName ) const
{
	return const_cast<CEconItemSchema *>(this)->GetColorDefinitionByName( pszDefName );
}

//-----------------------------------------------------------------------------
// Purpose:	Return the attribute specified attachedparticlesystem_t* associated with the given id.
//-----------------------------------------------------------------------------
attachedparticlesystem_t* CEconItemSchema::GetAttributeControlledParticleSystem( int id )
{
	int iIndex = m_mapAttributeControlledParticleSystems.Find( id );
	if ( m_mapAttributeControlledParticleSystems.IsValidIndex( iIndex ) )
		return &m_mapAttributeControlledParticleSystems[iIndex];
	return NULL;
}

attachedparticlesystem_t* CEconItemSchema::FindAttributeControlledParticleSystem( const char *pchSystemName )
{
	FOR_EACH_MAP_FAST( m_mapAttributeControlledParticleSystems, nSystem )
	{
		if( !Q_stricmp( m_mapAttributeControlledParticleSystems[nSystem].pszSystemName, pchSystemName ) )
			return &m_mapAttributeControlledParticleSystems[nSystem];
	}
	return NULL;
}


#ifdef GC_DLL
//-----------------------------------------------------------------------------
// Purpose: Returns all the foreign item imports for an app ID
//-----------------------------------------------------------------------------
const CEconItemDefinition *CEconItemSchema::GetAppItemImport( AppId_t unAppID, uint16 usDefIndex ) const
{
	int i = m_mapForeignImports.Find( unAppID );
	if( m_mapForeignImports.IsValidIndex( i ) )
		return m_mapForeignImports[i]->FindMapping( usDefIndex );
	else
		return NULL;
}


//-----------------------------------------------------------------------------
// Purpose: Returns all the foreign item imports for an app ID
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitForeignImports( CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_MAP_FAST( m_mapItems, nItem )
	{
		CEconItemDefinition *pDefn = m_mapItems[nItem];

		KeyValues *pkvImport = pDefn->GetRawDefinition()->FindKey( "import_from" );
		if( !pkvImport )
			continue;

		FOR_EACH_VALUE( pkvImport, pkvApp )
		{
			CForeignAppImports *pAppImports = FindOrAddAppImports( Q_atoi( pkvApp->GetName() ) );
			pAppImports->AddMapping( pkvApp->GetInt(), pDefn );
		}
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Returns all the foreign item imports for an app ID
//-----------------------------------------------------------------------------
CForeignAppImports *CEconItemSchema::FindOrAddAppImports( AppId_t unAppID )
{
	int i = m_mapForeignImports.Find( unAppID );
	if( m_mapForeignImports.IsValidIndex( i ) )
		return m_mapForeignImports[i];
	else
	{
		m_vecForeignApps.AddToTail( unAppID );
		CForeignAppImports *pApp = new CForeignAppImports();
		m_mapForeignImports.Insert( unAppID, pApp );
		return pApp;
	}
}
#endif // GC_DLL

//-----------------------------------------------------------------------------
// Purpose: Ensure that all of our internal structures are consistent, and
//			account for all memory that we've allocated.
// Input:	validator -		Our global validator object
//			pchName -		Our name (typically a member var in our container)
//-----------------------------------------------------------------------------
#ifdef DBGFLAG_VALIDATE
void CEconItemSchema::Validate( CValidator &validator, const char *pchName )
{
	VALIDATE_SCOPE();
	ValidateObj( m_mapQualities );

	FOR_EACH_MAP_FAST( m_mapQualities, i )
	{
		ValidateObj( m_mapQualities[i] );
	}

	ValidateObj( m_mapItems );

	FOR_EACH_MAP_FAST( m_mapItems, i )
	{
		ValidateObj( m_mapItems[i] );
	}

	ValidateObj( m_mapUpgradeableBaseItems );

	FOR_EACH_MAP_FAST( m_mapUpgradeableBaseItems, i )
	{
		ValidateObj( m_mapUpgradeableBaseItems[i] );
	}

	ValidateObj( m_mapAttributes );

	FOR_EACH_MAP_FAST( m_mapAttributes, i )
	{
		ValidateObj( m_mapAttributes[i] );
	}

	ValidateObj( m_mapRecipes );

	FOR_EACH_MAP_FAST( m_mapRecipes, i )
	{
		ValidateObj( m_mapRecipes[i] );
	}

	FOR_EACH_VEC( m_vecTimedRewards, i )
	{
		ValidateObj( m_vecTimedRewards[i] );
	}
	ValidateObj( m_vecTimedRewards );

}
#endif // DBGFLAG_VALIDATE

#ifdef GC_DLL

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitExperiements( KeyValues *pKVExperiments, CUtlVector<CUtlString> *pVecErrors )
{
	m_vecExperiments.RemoveAll();

	if ( NULL != pKVExperiments )
	{
		FOR_EACH_TRUE_SUBKEY( pKVExperiments, pKVEntry )
		{
			const char *listName = pKVEntry->GetName();

			SCHEMA_INIT_CHECK( listName != NULL, CFmtStr( "All experiments must have titles.") );

			int idx = m_vecExperiments.AddToTail();
			SCHEMA_INIT_SUBSTEP( m_vecExperiments[idx].BInitFromKV( pKVEntry, *this, pVecErrors ) );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// CExperimentDefinition
//-----------------------------------------------------------------------------
CExperimentDefinition::CExperimentDefinition( void )
	: m_bEnabled( false )
	, m_unExperimentID( 0 )
	, m_unNumParticipants( 0 )
	, m_unMaxParticipants( 0 )
	, m_pKeyValues( NULL )
{
}

CExperimentDefinition::~CExperimentDefinition( void )
{
	if ( m_pKeyValues )
	{
		m_pKeyValues->deleteThis();
	}
}

bool CExperimentDefinition::BInitFromKV( KeyValues *pKVExperiment, CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors )
{
	m_pKeyValues = pKVExperiment->MakeCopy();

	m_unExperimentID = Q_atoi( m_pKeyValues->GetName() );
	m_bEnabled = m_pKeyValues->GetBool( "enabled" );
	m_unNumParticipants = 0;
	m_unMaxParticipants = 0;
	
	KeyValues *pKVGroups = m_pKeyValues->FindKey( "groups" );
	if ( pKVGroups )
	{
		FOR_EACH_TRUE_SUBKEY( pKVGroups, pKVEntry )
		{
			int idx = m_vecGroups.AddToTail();
			experiment_group_t &group = m_vecGroups[idx];
			group.m_pKeyValues = pKVEntry;
			group.m_pName = pKVEntry->GetName();
			group.m_unNumParticipants = 0;
			group.m_unMaxParticipants = pKVEntry->GetInt( "num_participants", 0 );
			m_unMaxParticipants += group.m_unMaxParticipants;
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

bool CExperimentDefinition::ChooseGroup( uint32 &unGroup )
{
	CUtlVector< uint32 > vecGroupIndices;
	FOR_EACH_VEC( m_vecGroups, i )
	{
		experiment_group_t &group = m_vecGroups[i];
		if ( group.m_unNumParticipants < group.m_unMaxParticipants )
		{
			vecGroupIndices.AddToTail( i );
		}
	}
	if ( vecGroupIndices.Count() == 0 )
	{
		return false;
	}

	uint32 idx = vecGroupIndices[ RandomInt( 0, vecGroupIndices.Count() - 1 ) ];
	experiment_group_t &group = m_vecGroups[ idx ];
	++group.m_unNumParticipants;
	unGroup = idx;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Give the chance after the schema has been initialized to sanity-check
//			individual parts or interactions before moving forward.
//-----------------------------------------------------------------------------
#ifdef TF_GC_DLL
static bool BTestToolApplicability( CUtlVector<CUtlString> *pVecErrors )
{
	static CSchemaItemDefHandle pItem_TeamPaint				( "Paint Can Team Color" ),			// tools
								pItem_Paint					( "Paint Can 14" ),
								pItem_DescriptionTag		( "Description Tag" ),
								pItem_NameTag				( "Name Tag" ),
								pItem_Key					( "Decoder Ring" ),
								pItem_SummerKey				( "Summer Key" ),
								pItem_GiftWrap				( "Gift Wrap" ),
								pItem_CustomTextureTool		( "Customize Texture Tool" ),
								pItem_SupplyCrateGeneric	( "Supply Crate 2" ),				// tool targets
								pItem_SummerCrate			( "Summer Crate" ),
								pItem_PaintableItem			( "Summer Hat" ),
								//pItem_TeamPaintableItem	( "" ),
								pItem_UnpaintableItem		( "Big Steel Jaw of Summer Fun" ),
								//pItem_UnnameableWeapon	( "" ),
								pItem_NameableWeapon		( "The Axtinguisher" ),
								pItem_GiftWrappableItem		( "Supply Crate 3" ),
								pItem_NonGiftWrappableItem	( "Wrapped Gift" ),
								pItem_StampableObject		( "The Conscientious Objector" ),
								pItem_NonstampableObject	( "Spiral Sallet" );

	struct ToolValidityTest_t
	{
		const CEconItemDefinition *m_pTool;
		const CEconItemDefinition *m_pTarget;
		bool m_bExpectedValidity;
	};

	ToolValidityTest_t tests[] =
	{
		{ pItem_TeamPaint,					pItem_TeamPaint,				false },
		{ pItem_TeamPaint,					pItem_PaintableItem,			true },
		//{ pItem_TeamPaint,				pItem_TeamPaintableItem,		true },
		{ pItem_TeamPaint,					pItem_UnpaintableItem,			false },
		{ pItem_Paint,						pItem_PaintableItem,			true },
		//{ pItem_Paint,					pItem_TeamPaintableItem,		false },
		{ pItem_Paint,						pItem_UnpaintableItem,			false },
		{ pItem_Paint,						pItem_SupplyCrateGeneric,		false },
		{ pItem_Key,						pItem_SupplyCrateGeneric,		true },
		{ pItem_Key,						pItem_SummerCrate,				false },
		{ pItem_SummerKey,					pItem_SupplyCrateGeneric,		true },		// summer keys in staging are now regular keys and should...
		{ pItem_SummerKey,					pItem_SummerCrate,				false },	// ...be able to open regular crates
		{ pItem_NameTag,					pItem_NameableWeapon,			true },
		//{ pItem_NameTag,					pItem_UnnameableWeapon,			false },
		{ pItem_DescriptionTag,				pItem_NameableWeapon,			true },
		//{ pItem_DescriptionTag,			pItem_UnnameableWeapon,			false },
		{ pItem_GiftWrap,					pItem_GiftWrappableItem,		true },
		{ pItem_GiftWrap,					pItem_NonGiftWrappableItem,		false },
		{ pItem_CustomTextureTool,			pItem_StampableObject,			true },
		{ pItem_CustomTextureTool,			pItem_NonstampableObject,		false },
	};

	bool bAllSuccess = true;
	for ( int i = 0; i < ARRAYSIZE( tests ); i++ )
	{
		const GameItemDefinition_t *pToolDef   = dynamic_cast<const GameItemDefinition_t *>( tests[i].m_pTool ),
								   *pTargetDef = dynamic_cast<const GameItemDefinition_t *>( tests[i].m_pTarget );

		if ( !pToolDef )
		{
			bAllSuccess = false;
			pVecErrors->AddToTail( CFmtStr( "Tool validity test %i failed: Tool is NULL.", i ).Access() );
			continue;
		}

		if ( !pTargetDef )
		{
			bAllSuccess = false;
			pVecErrors->AddToTail( CFmtStr( "Tool validity test %i failed: Target is NULL.", i ).Access() );
			continue;
		}

		if ( CEconSharedToolSupport::ToolCanApplyToDefinition( pToolDef, pTargetDef ) != tests[i].m_bExpectedValidity )
		{
			bAllSuccess = false;
			pVecErrors->AddToTail( CFmtStr( "Tool validity test %i failed: %s %s have been able to apply to %s.",
											i,
											pToolDef->GetDefinitionName(),
											tests[i].m_bExpectedValidity ? "should" : "shouldn't",
											pTargetDef->GetDefinitionName() ).Access() );
		}
	}

	return bAllSuccess;
}
#endif // TF_GC_DLL

bool CEconItemSchema::BGCPostSchemaInitStartupChecks( CUtlVector<CUtlString> *pVecErrors ) const
{
	bool bAllSuccess = true;

#if TF_GC_DLL
	// Make sure our tool application code validity works correctly.
	if ( !BTestToolApplicability( pVecErrors ) )
	{
		bAllSuccess = false;
		pVecErrors->AddToTail( "Error with tool application validity." );
	}
#endif // TF_GC_DLL

	return bAllSuccess;
}

#endif // defined(GC_DLL)
