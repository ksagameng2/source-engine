
#ifndef ECONITEMDESCRIPTION_H
#define ECONITEMDESCRIPTION_H

#ifdef _WIN32
#pragma once
#endif

#include "localization_provider.h"		// needed for locchar_t type

class IEconItemInterface;
namespace GCSDK
{
	class CSharedObjectTypeCache;
}

//-----------------------------------------------------------------------------
// Purpose: Generate a description block for an IEconItemInterface. What the
//			client does with the description is anyone's guess, but this will
//			generate a block of UTF16 lines of text with meta/color data that
//			can be used for whatever.
//-----------------------------------------------------------------------------

enum EDescriptionLineMetaFlags
{
	kDescLineFlag_Name		= 0x01,						// the item name (can be renamed by user)
	kDescLineFlag_Type		= 0x02,						// the item type (ie., "Level 5 Rocket Launcher")
	kDescLineFlag_Desc		= 0x04,						// base item description (description from the item definition, level, etc.)
	kDescLineFlag_Attribute	= 0x08,						// some sort of gameplay-affecting attribute
	kDescLineFlag_Misc		= 0x10,						// not an attribute, not name/level
	kDescLineFlag_Empty		= 0x20,						// line with no content that needs to be displayed; meant for spacing
	kDescLineFlag_Set		= 0x40,						// this line is associated with item sets somehow

	kDescLineFlagSet_DisplayInAttributeBlock = ~(kDescLineFlag_Name | kDescLineFlag_Type),
};

struct econ_item_description_line_t
{
	attrib_colors_t					eColor;						// desired color type for this line -- will likely be looked up either in VGUI or in the schema
	uint32							unMetaType;					// type information for this line -- "item name"? "item level"?; etc.; can be game-specific
	CUtlConstStringBase<locchar_t>	sText;						// actual text for this, post-localization
};

class IEconItemDescription
{
public:
	// This may yield on the GC and should never yield on the client.
	static void YieldingFillOutEconItemDescription( IEconItemDescription *out_pDescription, CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );

public:
	IEconItemDescription() { }
	virtual ~IEconItemDescription() { }

	uint32 GetLineCount() const { return m_vecDescLines.Count(); }
	const econ_item_description_line_t& GetLine( int i ) const { return m_vecDescLines[i]; }

	// Finds and returns the first line with *all* of the passed in search flags. Will return NULL if a line
	// will all of the flags cannot be found.
	const econ_item_description_line_t *GetFirstLineWithMetaType( uint32 unMetaTypeSearchFlags ) const;

private:
	// When generating an item description, this is guaranteed to be called once and only once before GenerateDescription()
	// is called. Any data that may yield but will be needed somewhere deep inside GenerateDescription() should be determined
	// and cached off here.
	virtual void YieldingCacheDescriptionData( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem ) { }

	// Take the properties off our pEconItem, and anything that we calculated in YieldingCacheDescriptionData() above and
	// fill out all of our description lines.
	virtual void GenerateDescriptionLines( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem ) = 0;

protected:
	CUtlVector<econ_item_description_line_t> m_vecDescLines;
};

// This will be defined as either 1 or 0 depending on which project we're in. We test its value explicitly
// rather than just checking defined() because otherwise failing to include this header file will silently
// result in it appearing to be undefined.
#define BUILD_ITEM_NAME_AND_DESC (defined( CLIENT_DLL ) || defined( GC_DLL ))

#if defined( TF_DLL ) || defined( TF_CLIENT_DLL ) || defined( TF_GC_DLL )
	#define PROJECT_TF
#endif

#if BUILD_ITEM_NAME_AND_DESC
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class IAccountPersonaLocalizer
{
public:
	virtual const locchar_t *FindAccountPersonaName( uint32 unAccountID ) const = 0;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CEconItemDescription : public IEconItemDescription, public IAccountPersonaLocalizer
{
public:
	// Instances should be filled out via YieldingFillOutEconItemDescription().
	CEconItemDescription() { }

	// External helper interface, also used internally. This should only be used to add lines
	// that are not a part of the properties of the item, but are instead a part of the environment
	// around the item (ie., "this item cannot be equipped in this slot because another item is
	// equipped that has conflicting regions").
	virtual void AddDescLine( const locchar_t *pString, attrib_colors_t eColor, uint32 unMetaType );
	virtual void AddEmptyDescLine();
	virtual void LocalizedAddDescLine( const CLocalizationProvider *pLocalizationProvider, const char *pLocalizationToken, attrib_colors_t eColor, uint32 unMetaType );

private:
	// IEconItemDescription interface.
	virtual void YieldingCacheDescriptionData( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void GenerateDescriptionLines( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );

private:
	// Internal.
	virtual void AddAttributeDescription( const CLocalizationProvider *pLocalizationProvider, const CEconItemAttributeDefinition *pAttribDef, attrib_value_t value, attrib_colors_t eOverrideDisplayColor = NUM_ATTRIB_COLORS );
	
	virtual void Generate_ItemName( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_ItemLevelDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
#if defined( DEBUG ) && defined( CLIENT_DLL )
	virtual void Generate_DebugInformation( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
#endif // defined( DEBUG ) && defined( CLIENT_DLL )
	virtual void Generate_CraftTag( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_StyleDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_HolidayRestriction( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_QualityDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_ItemDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_Bundle( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_GiftedBy( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
#ifdef PROJECT_TF
	virtual void Generate_DuelingMedal( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_MapContributor( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_FriendlyHat( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_SaxxyAwardDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
#endif // PROJECT_TF
	virtual void Generate_Painted( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_Uses( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_LootListDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_RecursiveAddLootListContents( const CLocalizationProvider *pLocalizationProvider, const CEconLootListDefinition *pLootListDef );
	virtual void Generate_ItemSetDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_ExpirationDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );
	virtual void Generate_FlagsAttributes( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );

	virtual void Generate_VisibleAttributes( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem );

	// Internal data.
	void YieldingFillOutAccountPersonaName( const CLocalizationProvider *pLocalizationProvider, uint32 unAccountID );
	const locchar_t *FindAccountPersonaName( uint32 unAccountID ) const;

	void YieldingFillOutAccountTypeCache( uint32 unAccountID, int nClassID );
	GCSDK::CSharedObjectTypeCache *FindAccountTypeCache( uint32 unAccountID, int nClassID ) const;

	// Defined in source file -- not meant for external access.
	template < typename T >
	const T *FindAccountTypeCacheSingleton( uint32 unAccountID, int nClassID ) const;

	// Precache data.
	struct steam_account_persona_name_t
	{
		uint32							unAccountID;
		CUtlConstStringBase<locchar_t>	loc_sPersonaName;
	};

	CUtlVector<steam_account_persona_name_t> vecPersonaNames;

	struct steam_account_type_cache_t
	{
		uint32							unAccountID;
		int								nClassID;
		GCSDK::CSharedObjectTypeCache  *pTypeCache;
	};

	CUtlVector<steam_account_type_cache_t> vecTypeCaches;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CEconAttributeDescription
{
private:
	// Internal constructor.
	void InternalConstruct( const CLocalizationProvider *pLocalizationProvider, const CEconItemAttributeDefinition *pAttribDef, attrib_value_t value, IAccountPersonaLocalizer *pOptionalAccountPersonaLocalizer );

public:
	// Outward-facing constructor. Pass in whatever you want for "value" and we'll
	// use the raw bits for their value interpreted however the attribute says.
	template < typename T >
	CEconAttributeDescription( const CLocalizationProvider *pLocalizationProvider, const CEconItemAttributeDefinition *pAttribDef, T value, IAccountPersonaLocalizer *pOptionalAccountPersonaLocalizer = NULL )
	{
		COMPILE_TIME_ASSERT( sizeof( T ) == sizeof( attrib_value_t ) );

		InternalConstruct( pLocalizationProvider, pAttribDef, *(attrib_value_t *)&value, pOptionalAccountPersonaLocalizer );
	}

	const CUtlConstStringBase<locchar_t>& GetDescription() const { return m_loc_sValue; }
	attrib_colors_t GetDefaultColor() const { return m_eDefaultColor; }

private:
	CUtlConstStringBase<locchar_t> m_loc_sValue;
	attrib_colors_t m_eDefaultColor;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CEconItemLocalizedFullNameGenerator
{
public:
	CEconItemLocalizedFullNameGenerator( const CLocalizationProvider *pLocalizationProvider, const GameItemDefinition_t *pItemDef, entityquality_t eQuality = AE_UNIQUE );

	const locchar_t *GetFullName() const { return m_loc_LocalizedItemName; }

private:
	locchar_t m_loc_LocalizedItemName[ MAX_ITEM_NAME_LENGTH ];
};
#endif // BUILD_ITEM_NAME_AND_DESC

#endif // ECONITEMDESCRIPTION_H