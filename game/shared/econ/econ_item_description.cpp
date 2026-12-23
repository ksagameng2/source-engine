
#include "cbase.h"
#include "econ_item_description.h"
#include "econ_item_interface.h"
#include "econ_holidays.h"
#include "localize/ilocalize.h"
#include "localization_provider.h"
#include "rtime.h"

#ifdef GC
	// the GC needs accountdetails to get persona names
	#include "gcsdk/accountdetails.h"
#else // !GC

	#ifndef EXTERNALTESTS_DLL
		#include "econ_item_inventory.h"
	#endif

	#ifdef CLIENT_DLL
		#include "gc_clientsystem.h"
	#endif // CLIENT_DLL
#endif // GC


#ifdef PROJECT_TF
	#include "tf_duel_summary.h"
	#include "econ_contribution.h"
	#include "tf_player_info.h"
#endif

#ifdef VPROF_ENABLED
	static const char *g_pszEconDescriptionVprofGroup = _T("Econ Description");
#endif


// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void IEconItemDescription::YieldingFillOutEconItemDescription( IEconItemDescription *out_pDescription, CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	VPROF_BUDGET( "IEconItemDescription::YieldingFillOutEconItemDescription()", g_pszEconDescriptionVprofGroup );

	Assert( out_pDescription );
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	out_pDescription->YieldingCacheDescriptionData( pLocalizationProvider, pEconItem );
	out_pDescription->GenerateDescriptionLines( pLocalizationProvider, pEconItem );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
const econ_item_description_line_t *IEconItemDescription::GetFirstLineWithMetaType( uint32 unMetaTypeSearchFlags ) const
{
	for ( unsigned int i = 0; i < GetLineCount(); i++ )
	{
		const econ_item_description_line_t& pLine = GetLine(i);
		if ( (pLine.unMetaType & unMetaTypeSearchFlags) == unMetaTypeSearchFlags )
			return &pLine;
	}

	return NULL;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
#ifdef BUILD_ITEM_NAME_AND_DESC

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------

template < typename T >
class TypedKeyValuesStringHelper
{
public:
	static const T *Read( KeyValues *pKeyValues, const char *pKeyName, const T *pDefaultValue );
	static void	Write( KeyValues *pKeyValues, const char *pKeyName, const T *pValue );
};

// --------------------------------------------------------------------------

template < >
class TypedKeyValuesStringHelper<char>
{
public:
	static const char *Read( KeyValues *pKeyValues, const char *pKeyName, const char *pDefaultValue ) { return pKeyValues->GetString( pKeyName, pDefaultValue ); }
	static void Write( KeyValues *pKeyValues, const char *pKeyName, const char *pValue ) { pKeyValues->SetString( pKeyName, pValue ); }
};

// --------------------------------------------------------------------------

template < >
class TypedKeyValuesStringHelper<wchar_t>
{
public:
	static const wchar_t *Read( KeyValues *pKeyValues, const char *pKeyName, const wchar_t *pDefaultValue ) { return pKeyValues->GetWString( pKeyName, pDefaultValue ); }
	static void Write( KeyValues *pKeyValues, const char *pKeyName, const wchar_t *pValue ) { pKeyValues->SetWString( pKeyName, pValue ); }
};

// --------------------------------------------------------------------------
// Purpose: CLocalizedStringArg<> is a class that will take a variable of any
//			arbitary type and convert it to a string of whatever character type
//			we're using for localization (locchar_t).
//
//			Independently it isn't very useful, though it can be used to sort-of-
//			intelligently fill out the correct format string. It's designed to be
//			used for the arguments of CConstructLocalizedString, which can be of
//			arbitrary number and type.
//
//			If you pass in a (non-specialized) pointer, the code will assume that
//			you meant that pointer to be used as a localized string. This will
//			still fail to compile if some non-string type is passed in, but will
//			handle weird combinations of const/volatile/whatever automatically.
// --------------------------------------------------------------------------

// The base implementation doesn't do anything except fail to compile if you
// use it. Getting an "incomplete type" error here means that you tried to construct
// a localized string with a type that doesn't have a specialization.
template < typename T >
class CLocalizedStringArg;

// --------------------------------------------------------------------------

template < typename T >
class CLocalizedStringArgStringImpl
{
public:
	enum { kIsValid = true };

	CLocalizedStringArgStringImpl( const locchar_t *pStr ) : m_pStr( pStr ) { }

	const locchar_t *GetLocArg() const { return m_pStr; }

private:
	const locchar_t *m_pStr;
};

// --------------------------------------------------------------------------

template < typename T >
class CLocalizedStringArg<T *> : public CLocalizedStringArgStringImpl<T>
{
public:
	CLocalizedStringArg( const locchar_t *pStr ) : CLocalizedStringArgStringImpl<T>( pStr ) { }
};

// --------------------------------------------------------------------------

template < typename T >
class CLocalizedStringArgPrintfImpl
{
public:
	enum { kIsValid = true };

	CLocalizedStringArgPrintfImpl( T value, const locchar_t *loc_Format ) { loc_snprintf( m_cBuffer, kBufferSize, loc_Format, value ); }

	const locchar_t *GetLocArg() const { return m_cBuffer; }

private:
	enum { kBufferSize = 128, };
	locchar_t m_cBuffer[ kBufferSize ];
};

// --------------------------------------------------------------------------

template < >
class CLocalizedStringArg<uint32> : public CLocalizedStringArgPrintfImpl<uint32>
{
public:
	CLocalizedStringArg( uint32 unValue ) : CLocalizedStringArgPrintfImpl<uint32>( unValue, LOCCHAR("%u") ) { }
};

// --------------------------------------------------------------------------

template < >
class CLocalizedStringArg<float> : public CLocalizedStringArgPrintfImpl<float>
{
public:
	// Display one decimal point if we've got a value less than one, and no point
	// if we're greater.
	CLocalizedStringArg( float fValue )
		: CLocalizedStringArgPrintfImpl<float>( fValue,
												fabsf( fValue ) < 1.0f ? LOCCHAR("%.1f") : LOCCHAR("%.0f") )
	{
		//
	}
};

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
struct CLocalizedRTime32
{
	RTime32 m_unTime;
	bool m_bForceGMT;
	const CLocalizationProvider *m_pLocalizationProvider;
};

template < >
class CLocalizedStringArg<CLocalizedRTime32>
{
public:
	enum { kIsValid = true };

	CLocalizedStringArg( const CLocalizedRTime32& cTime );

	const locchar_t *GetLocArg() const { return m_Str.Get(); }

private:
	CUtlConstStringBase<locchar_t> m_Str;
};

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
class CConstructLocalizedString
{
public:
	template < typename T >
	CConstructLocalizedString( const locchar_t *loc_Format, T arg0 )
	{
		Assert( CLocalizedStringArg<T>::kIsValid );

		m_loc_Buffer[0] = '\0';

		if ( loc_Format && g_pVGuiLocalize )
		{
			g_pVGuiLocalize->ConstructString( m_loc_Buffer, sizeof( m_loc_Buffer ), loc_Format, 1, CLocalizedStringArg<T>( arg0 ).GetLocArg() );
		}
	}

	template < typename T, typename U >
	CConstructLocalizedString( const locchar_t *loc_Format, T arg0, U arg1 )
	{
		Assert( CLocalizedStringArg<T>::kIsValid );
		Assert( CLocalizedStringArg<U>::kIsValid );

		m_loc_Buffer[0] = '\0';

		if ( loc_Format && g_pVGuiLocalize )
		{
			g_pVGuiLocalize->ConstructString( m_loc_Buffer, sizeof( m_loc_Buffer ), loc_Format, 2, CLocalizedStringArg<T>( arg0 ).GetLocArg(), CLocalizedStringArg<U>( arg1 ).GetLocArg() );
		}
	}

	template < typename T, typename U, typename V, typename W >
	CConstructLocalizedString( const locchar_t *loc_Format, T arg0, U arg1, V arg2, W arg3 )
	{
		Assert( CLocalizedStringArg<T>::kIsValid );
		Assert( CLocalizedStringArg<U>::kIsValid );
		Assert( CLocalizedStringArg<V>::kIsValid );
		Assert( CLocalizedStringArg<W>::kIsValid );

		m_loc_Buffer[0] = '\0';

		if ( loc_Format && g_pVGuiLocalize )
		{
			g_pVGuiLocalize->ConstructString( m_loc_Buffer,
										sizeof( m_loc_Buffer ),
										loc_Format,
										4,
										CLocalizedStringArg<T>( arg0 ).GetLocArg(),
										CLocalizedStringArg<U>( arg1 ).GetLocArg(),
										CLocalizedStringArg<V>( arg2 ).GetLocArg(),
										CLocalizedStringArg<W>( arg3 ).GetLocArg() );
		}
	}

	CConstructLocalizedString( const locchar_t *loc_Format, KeyValues *pKeyValues )
	{
		m_loc_Buffer[0] = '\0';

		if ( loc_Format && pKeyValues && g_pVGuiLocalize )
		{
			g_pVGuiLocalize->ConstructString( m_loc_Buffer, sizeof( m_loc_Buffer ), loc_Format, pKeyValues );
		}
	}

	operator const locchar_t *() const
	{
		return m_loc_Buffer;
	}

private:
	enum { kBufferSize = 512, };
	locchar_t m_loc_Buffer[ kBufferSize ];
};

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
CLocalizedStringArg<CLocalizedRTime32>::CLocalizedStringArg( const CLocalizedRTime32& time )
{
	CRTime cTime( time.m_unTime );
	cTime.SetToGMT( time.m_bForceGMT );

	const locchar_t *loc_LocalizationFormat = time.m_pLocalizationProvider->Find( time.m_bForceGMT ? "Econ_DateFormat_GMT" : "Econ_DateFormat" );

	KeyValues *pKeyValues = new KeyValues( "DateTokens" );

	pKeyValues->SetString( "day", CRTime::RTime32ToDayString( cTime.GetRTime32(), time.m_bForceGMT ) );
	pKeyValues->SetInt( "year", cTime.GetYear() );
	pKeyValues->SetInt( "hour", cTime.GetHour() );
	pKeyValues->SetString( "min", CFmtStr( "%02u", cTime.GetMinute() ).Access() );
	pKeyValues->SetString( "sec", CFmtStr( "%02u", cTime.GetSecond() ).Access() );

	m_Str = CConstructLocalizedString( loc_LocalizationFormat, pKeyValues );

	pKeyValues->deleteThis();
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::YieldingFillOutAccountPersonaName( const CLocalizationProvider *pLocalizationProvider, uint32 unAccountID )
{
	Assert( pLocalizationProvider );

	// Never cache invalid accounts.
	if ( unAccountID == 0 )
		return;

	const char *utf8_PersonaName = NULL;

#ifdef GC
	CSteamID steamID( unAccountID, GCSDK::GGCHost()->GetUniverse(), k_EAccountTypeIndividual );
	GCSDK::CAccountDetails *pAccountDetails = GGCGameBase()->YieldingGetAccountDetails( steamID );

	if ( pAccountDetails )
	{
		utf8_PersonaName = pAccountDetails->GetPersonaName();
	}
#else // if defined( CLIENT_DLL )
	utf8_PersonaName = InventoryManager()->PersonaName_Get( unAccountID );
#endif																																									  
	// We should have filled this in with something by now, even if that something is "we couldn't
	// find useful information".
	//Assert( utf8_PersonaName );

	// Fill out our cache structure, including converting our UTF8 to whatever we're using for localized display, and done.
	CEconItemDescription::steam_account_persona_name_t& AccountPersona = vecPersonaNames[ vecPersonaNames.AddToTail() ];

	AccountPersona.unAccountID = unAccountID;
	pLocalizationProvider->ConvertUTF8ToLocchar( utf8_PersonaName, &AccountPersona.loc_sPersonaName );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
const locchar_t *CEconItemDescription::FindAccountPersonaName( uint32 unAccountID ) const
{
	FOR_EACH_VEC( vecPersonaNames, i )
	{
		if ( vecPersonaNames[i].unAccountID == unAccountID )
			return vecPersonaNames[i].loc_sPersonaName.Get();
	}

	// FIXME: add localization token
	return LOCCHAR("Unknown User");
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::YieldingFillOutAccountTypeCache( uint32 unAccountID, int nClassID )
{
	if( !unAccountID )
		return;

#ifdef GC
	CEconSharedObjectCache *pSOCache = GGCEcon()->YieldingFindOrLoadEconSOCache( CSteamID( unAccountID, GCSDK::GGCHost()->GetUniverse(), k_EAccountTypeIndividual ) );
#else // if defined( CLIENT_DLL )
	EUniverse eUniverse = steamapicontext && steamapicontext->SteamUtils()
						? steamapicontext->SteamUtils()->GetConnectedUniverse()
						: k_EUniverseInvalid;

	if ( eUniverse == k_EUniverseInvalid )
		return;

	GCSDK::CGCClientSharedObjectCache *pSOCache = GCClientSystem()->GetSOCache( CSteamID( unAccountID, eUniverse, k_EAccountTypeIndividual ) );
#endif
	if ( !pSOCache )
		return;

	GCSDK::CSharedObjectTypeCache *pTypeCache = pSOCache->GetTypeCache( nClassID, false );
	if ( !pTypeCache )
		return;

	CEconItemDescription::steam_account_type_cache_t& AccountTypeCache = vecTypeCaches[ vecTypeCaches.AddToTail() ];

	AccountTypeCache.unAccountID = unAccountID;
	AccountTypeCache.nClassID	 = nClassID;
	AccountTypeCache.pTypeCache	 = pTypeCache;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
GCSDK::CSharedObjectTypeCache *CEconItemDescription::FindAccountTypeCache( uint32 unAccountID, int nClassID ) const
{
	FOR_EACH_VEC( vecTypeCaches, i )
	{
		if ( vecTypeCaches[i].unAccountID == unAccountID &&
			 vecTypeCaches[i].nClassID == nClassID )
		{
			return vecTypeCaches[i].pTypeCache;
		}
	}

	return NULL;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
template < typename T >
const T *CEconItemDescription::FindAccountTypeCacheSingleton( uint32 unAccountID, int nClassID ) const
{
	GCSDK::CSharedObjectTypeCache *pSOTypeCache = FindAccountTypeCache( unAccountID, nClassID );
	if ( !pSOTypeCache )
		return NULL;

	if ( pSOTypeCache->GetCount() != 1 )
		return NULL;

	return dynamic_cast<T *>( pSOTypeCache->GetObject( 0 ) );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::YieldingCacheDescriptionData( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	VPROF_BUDGET( "CEconItemDescription::YieldingCacheDescriptionData()", g_pszEconDescriptionVprofGroup );
	
	vecPersonaNames.Purge();
	vecTypeCaches.Purge();

	// For each attribute that is set to display as an account ID, load the persona name for that account
	// ID in advance so that we don't yield somewhere crazy down below.
	class CSteamAccountIDAttributeCollector : public IEconItemAttributeIterator
	{
	public:
		virtual bool PassesFilter( const CEconItemAttributeDefinition *pAttrDef ) const
		{
			return pAttrDef->GetDescriptionFormat() == ATTDESCFORM_VALUE_IS_ACCOUNT_ID;
		}

		virtual void Callback( const CEconItemAttributeDefinition *pAttrDef, attrib_value_t value )
		{
			m_vecSteamAccountIDs.AddToTail( value );
		}

		CUtlVector<uint32>& GetAccountIDs()
		{
			return m_vecSteamAccountIDs;
		}

	private:
		CUtlVector<uint32> m_vecSteamAccountIDs;
	};

	// Walk our attribute list and accumulate IDs.
	CSteamAccountIDAttributeCollector YieldingAccountIDCollector;
	pEconItem->IterateAttributes( &YieldingAccountIDCollector );
	CUtlVector<uint32>& vecSteamAccountIDs = YieldingAccountIDCollector.GetAccountIDs();

	// Look up the persona names for each account.
	FOR_EACH_VEC( vecSteamAccountIDs, i )
	{
		YieldingFillOutAccountPersonaName( pLocalizationProvider, vecSteamAccountIDs[i] );
	}

#ifdef PROJECT_TF
	uint32 unAccountID = pEconItem->GetAccountID();

	// Duel summary.
	{
		// We'll need to access other information about our duel stats later, but we also need to precache
		// the account name of whoever our last kill was beforehand.
		YieldingFillOutAccountTypeCache( unAccountID, CTFDuelSummary::k_nTypeID );

		// In TF, we also store information about our previous duel target, stored way way down inside some
		// other structures.
		const CTFDuelSummary *pDuelSummary = FindAccountTypeCacheSingleton<CTFDuelSummary>( unAccountID, CTFDuelSummary::k_nTypeID );

		if ( pDuelSummary )
		{
			YieldingFillOutAccountPersonaName( pLocalizationProvider, pDuelSummary->Obj().last_duel_account_id() );
		}
	}

	// Map contributions.
	YieldingFillOutAccountTypeCache( unAccountID, CTFMapContribution::k_nTypeID );

	// New users helped.
	YieldingFillOutAccountTypeCache( unAccountID, CTFPlayerInfo::k_nTypeID );
#endif // PROJECT_TF
}

void CEconItemDescription::GenerateDescriptionLines( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	VPROF_BUDGET( "CEconItemDescription::GenerateDescriptionLines()", g_pszEconDescriptionVprofGroup );

	Assert( pLocalizationProvider );
	Assert( pEconItem );

	m_vecDescLines.Purge();

	Generate_ItemName( pLocalizationProvider, pEconItem );
	Generate_ItemLevelDesc( pLocalizationProvider, pEconItem );
#if defined( DEBUG ) && defined( CLIENT_DLL )
	Generate_DebugInformation( pLocalizationProvider, pEconItem );
#endif

#if 0
	// ...
	// ...
	if ( !___greyed_out )
#endif
	{
		Generate_CraftTag( pLocalizationProvider, pEconItem );
		Generate_StyleDesc( pLocalizationProvider, pEconItem );

		Generate_HolidayRestriction( pLocalizationProvider, pEconItem );	
#ifdef PROJECT_TF
		Generate_SaxxyAwardDesc( pLocalizationProvider, pEconItem );
#endif // PROJECT_TF
		Generate_VisibleAttributes( pLocalizationProvider, pEconItem );

		Generate_QualityDesc( pLocalizationProvider, pEconItem );		
		Generate_ItemDesc( pLocalizationProvider, pEconItem );
		Generate_Bundle( pLocalizationProvider, pEconItem );
		Generate_GiftedBy( pLocalizationProvider, pEconItem );
#ifdef PROJECT_TF
		Generate_DuelingMedal( pLocalizationProvider, pEconItem );
#endif // PROJECT_TF
		Generate_Painted( pLocalizationProvider, pEconItem );
#ifdef PROJECT_TF
		Generate_MapContributor( pLocalizationProvider, pEconItem );
		Generate_FriendlyHat( pLocalizationProvider, pEconItem );
#endif // PROJECT_TF

		Generate_LootListDesc( pLocalizationProvider, pEconItem );
		Generate_ItemSetDesc( pLocalizationProvider, pEconItem );
		Generate_ExpirationDesc( pLocalizationProvider, pEconItem );
	}

	// Certain information (tradeability, etc.) used to only get displayed if we were the owning player, or
	// if we were looking at an unowned item (ie., a store preview) and want to show what it will look like
	// when it *is* owned. Unfortunately this led to problems where you wouldn't know if the item you were
	// about to be traded (currently not owned by you) would be craftable, etc.
	Generate_FlagsAttributes( pLocalizationProvider, pEconItem );
}

// --------------------------------------------------------------------------
// Purpose: Code to build up the item display name, including any relevant quality
//			strings, custom renaming, craft numbers, and anything else we decide
//			to throw at it.
// --------------------------------------------------------------------------

// The item backend may add craft numbers well past what we want to display in the game. This
// function determines whether a given number should be visible rather than always showing
// whatever the GC shows.
bool ShouldDisplayCraftCounterValue( int iValue )
{
	return iValue > 0 && iValue <= 100;
}

#ifdef PROJECT_TF
// For now, kill eater functionality lives only in TF-land. This function will return the
// localized string (ie., "Face-Melting") for a specific item based on the score it has
// accumulated.
static locchar_t *GetKillEaterRankLocalizationToken( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem, uint32 unKillEaterEventType, uint32 *out_punKillCount )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	static CSchemaAttributeDefHandle pAttrDef_KillEater( "kill eater" );

	// Use the kill-eater prefix if the weapon has one.
	uint32 unKillCount;
	if ( !pEconItem->FindAttribute( pAttrDef_KillEater, &unKillCount ) )
		return NULL;

	const char *pszLevelingDataName = GetItemSchema()->GetKillEaterScoreTypeLevelingDataName( unKillEaterEventType );
	if ( pszLevelingDataName == NULL )
	{
		pszLevelingDataName = KILL_EATER_RANK_LEVEL_BLOCK_NAME;
	}

	const CItemLevelingDefinition *pLevelDef = GetItemSchema()->GetItemLevelForScore( pszLevelingDataName, unKillCount );
	if ( !pLevelDef )
		return NULL;

	if ( out_punKillCount )
	{
		*out_punKillCount = unKillCount;
	}

	return pLocalizationProvider->Find( pLevelDef->GetNameLocalizationKey() );
}

#endif // PROJECT_TF

// Given the item in pEconItem and the localization provider passed in, stuff the correct *localized*
// string into out_pItemName.
static void GenerateLocalizedFullItemName
(
	locchar_t (&out_pItemName)[MAX_ITEM_NAME_LENGTH],
	const CLocalizationProvider	*pLocalizationProvider,
	const IEconItemInterface	*pEconItem
)
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	static const locchar_t *s_pUnknownItemName = LOCCHAR("Unknown Item");

	const CEconItemDefinition *pEconItemDefinition = pEconItem->GetItemDefinition();
	if ( !pEconItemDefinition )
	{
		out_pItemName[0] = (locchar_t)0;
		return;
	}

	// Figure out which localization pattern we're using. By default we assume we're using the common "[Quality] [Item Name]"
	// format, but if we're a unique item with an article we'll change this later on.
	const char *pszLocalizationPattern = "ItemNameWithQualityFormat";

	// Start with the base name.
	locchar_t szItemName[ MAX_ITEM_NAME_LENGTH ];
	if ( pEconItemDefinition->GetItemBaseName() )
	{
		const locchar_t *pLocalizedItemName = pLocalizationProvider->Find( pEconItemDefinition->GetItemBaseName() );
		if ( !pLocalizedItemName || !pLocalizedItemName[0] )
		{
			// Couldn't localize it, just use it raw
			pLocalizationProvider->ConvertUTF8ToLocchar( pEconItemDefinition->GetItemBaseName(), szItemName, ARRAYSIZE( szItemName ) );
		}
		else
		{
			loc_sncpy( szItemName, pLocalizedItemName, ARRAYSIZE( szItemName ) );
		}
	}
	else
	{
		loc_sncpy( szItemName, s_pUnknownItemName, ARRAYSIZE( szItemName ) );
	}

	// Generate our quality string.
	enum { kQualityLength = 128, };
	locchar_t szQuality[ kQualityLength ] = LOCCHAR("");

	// Unique names may have a prefix or not, and so use a different format. (This is less to deal
	// with the space after "The" and more to deal with foreign languages that want to display unique
	// and non-unique items differently.
	const uint8 unQuality = pEconItem->GetQuality();

	if ( unQuality == AE_NORMAL || unQuality == AE_UNIQUE )
	{
		pszLocalizationPattern = "ItemNameUniqueFormat";
	}

	if ( unQuality != AE_NORMAL )
	{
		// It's possible to get in here with a quality of -1 if we're dealing with an item view that has no
		// associated item. In that case we're probably doing something like browsing the armory, and in any
		// event don't have an item and so don't have a quality and so we just don't show a quality string.
		const char *pszQualityLocalizationString = EconQuality_GetLocalizationString( (EEconItemQuality)unQuality );
		if ( unQuality > 0 && pszQualityLocalizationString )
		{
			if ( unQuality == AE_UNIQUE )
			{
				const locchar_t *pszArticleContent = pEconItemDefinition->HasProperName()
												   ? pLocalizationProvider->Find( "TF_Unique_Prepend_Proper" )
												   : NULL;

				// If the language isn't supposed to have articles or we just haven't provided one yet, fall
				// back to the empty string.
				if ( !pszArticleContent )
				{
					pszArticleContent = LOCCHAR("");
				}

				loc_sncpy( szQuality, pszArticleContent, ARRAYSIZE( szQuality ) );
			}
			// Any quality besides unique ignores "proper name" articles.
			else
			{
				const locchar_t *pQualityLocalizedString = pLocalizationProvider->Find( pszQualityLocalizationString );
				if ( pQualityLocalizedString )
				{
					loc_sncpy( szQuality, pQualityLocalizedString, ARRAYSIZE( szQuality ) );
				}
			}
		}

#ifdef PROJECT_TF
		{
			static CSchemaAttributeDefHandle pAttrDef_KillEaterScoreType( "kill eater score type" );

			extern uint32 GetScoreTypeForKillEaterAttr( const IEconItemInterface *pEconItem, const CEconItemAttributeDefinition *pAttribDef );
			const uint32 unKillEaterBaseType = GetScoreTypeForKillEaterAttr( pEconItem, pAttrDef_KillEaterScoreType );

			locchar_t *szKillEaterRank = GetKillEaterRankLocalizationToken( pLocalizationProvider, pEconItem, unKillEaterBaseType, NULL );
			if ( szKillEaterRank )
			{
				loc_sncpy( szQuality, szKillEaterRank, ARRAYSIZE( szQuality ) );
			}
		}
#endif // PROJECT_TF
	}

	// Were we one of the first couple that were crafted? If so, output our craft number as well.
	locchar_t *pCraftNumberLocFormat = pLocalizationProvider->Find( "ItemNameCraftNumberFormat" );

	enum { kLocalizedCraftIndexLength = 128, };
	locchar_t szLocalizedCraftIndex[ kLocalizedCraftIndexLength ] = LOCCHAR("");

	if ( pCraftNumberLocFormat )
	{
		static CSchemaAttributeDefHandle pAttrDef_UniqueCraftIndex( "unique craft index" );

		uint32 unCraftIndex;
		if ( pEconItem->FindAttribute( pAttrDef_UniqueCraftIndex, &unCraftIndex ) &&
			 ShouldDisplayCraftCounterValue( unCraftIndex ) )
		{
			locchar_t szCraftNumber[ kLocalizedCraftIndexLength ];
			loc_snprintf( szCraftNumber, ARRAYSIZE( szCraftNumber ), LOCCHAR("%i"), unCraftIndex );
				
			g_pVGuiLocalize->ConstructString( szLocalizedCraftIndex,
										kLocalizedCraftIndexLength * sizeof( locchar_t ),
										pCraftNumberLocFormat,
										1,
										szCraftNumber );
		}
	}

	locchar_t *pNameLocalizationFormat = pLocalizationProvider->Find( pszLocalizationPattern );

	if ( pNameLocalizationFormat )
	{
		g_pVGuiLocalize->ConstructString( out_pItemName,
									ARRAYSIZE( out_pItemName ) * sizeof( locchar_t ),
									pNameLocalizationFormat,
									3,
									szQuality,
									szItemName,
									szLocalizedCraftIndex );
	}
	else
	{
		loc_sncpy( out_pItemName, s_pUnknownItemName, ARRAYSIZE( out_pItemName ) );
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::Generate_ItemName( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	// If this item has a custom name, use it instead of doing our crazy name compositing based on quality,
	// type, etc.
	const char *utf8_CustomName = pEconItem->GetCustomName();

	if ( utf8_CustomName && utf8_CustomName[0] )
	{
		locchar_t loc_CustomName[ MAX_ITEM_NAME_LENGTH ];
		pLocalizationProvider->ConvertUTF8ToLocchar( utf8_CustomName, loc_CustomName, sizeof( loc_CustomName ) );

		// Store it in the item name, wrapped in quotes to prevent item name spoofing
		// We use two single quotes, because the double quote isn't very visible in the TF2 font
		locchar_t loc_CustomNameWithQuotes[ MAX_ITEM_NAME_LENGTH ];
		loc_sncpy( loc_CustomNameWithQuotes, LOCCHAR("''"), ARRAYSIZE( loc_CustomNameWithQuotes ) );
		loc_sncat( loc_CustomNameWithQuotes, loc_CustomName, ARRAYSIZE( loc_CustomNameWithQuotes ) );
		loc_sncat( loc_CustomNameWithQuotes, LOCCHAR("''"), ARRAYSIZE( loc_CustomNameWithQuotes ) );

		AddDescLine( loc_CustomNameWithQuotes, /* this will be ignored: */ ATTRIB_COL_LEVEL, kDescLineFlag_Name );
	}
	else
	{
		locchar_t loc_ItemName[MAX_ITEM_NAME_LENGTH];
		GenerateLocalizedFullItemName( loc_ItemName, pLocalizationProvider, pEconItem );

		AddDescLine( loc_ItemName, /* this will be ignored: */ ATTRIB_COL_LEVEL, kDescLineFlag_Name );
	}
}

#ifdef PROJECT_TF
// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
/*static*/ uint32 GetScoreTypeForKillEaterAttr( const IEconItemInterface *pEconItem, const CEconItemAttributeDefinition *pAttribDef )
{
	// What sort of event are we tracking? If we don't have an attribute at all we're one of the
	// old kill-eater weapons that didn't specify what it was tracking.
	uint32 unKillEaterEventType = 0;

	// This will overwrite our default 0 value if we have a value set but leave it if not.
	{
		float fKillEaterEventType;
		if ( pEconItem->FindAttribute( pAttribDef, &fKillEaterEventType ) )
		{
			unKillEaterEventType = fKillEaterEventType;
		}
	}

	return unKillEaterEventType;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
static const locchar_t *GetLocalizedStringForKillEaterTypeAttr( const CLocalizationProvider *pLocalizationProvider, uint32 unKillEaterEventType )
{
	Assert( pLocalizationProvider );
	
	// Generate localized string.
	const char *pszLocString = GetItemSchema()->GetKillEaterScoreTypeLocString( unKillEaterEventType );

	return pszLocString != NULL
		 ? pLocalizationProvider->Find( pszLocString )
		 : LOCCHAR("");
}

#endif // PROJECT_TF

void CEconItemDescription::Generate_ItemLevelDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	const GameItemDefinition_t *pItemDef = pEconItem->GetItemDefinition();
	if ( !pItemDef )
		return;

	const locchar_t *pTypename = pLocalizationProvider->Find( pItemDef->GetItemTypeName() );

#ifdef PROJECT_TF
	// Kill-eating weapons replace the standard weapon name/level line with a label
	// describing the current class of the item instead of the level. This overrides
	// even "force_level_display".
	static CSchemaAttributeDefHandle pAttrDef_KillEaterScoreType( "kill eater score type" );

	const uint32 unKillEaterBaseType = GetScoreTypeForKillEaterAttr( pEconItem, pAttrDef_KillEaterScoreType );

	uint32 unKillCount = 0;
	const locchar_t *szKillEaterRank = GetKillEaterRankLocalizationToken( pLocalizationProvider, pEconItem, unKillEaterBaseType, &unKillCount );
	if ( szKillEaterRank )
	{
		AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( "ItemTypeDescKillEater" ),
												szKillEaterRank,
												pTypename,
												unKillCount,
												GetLocalizedStringForKillEaterTypeAttr( pLocalizationProvider, unKillEaterBaseType ) ),
				     ATTRIB_COL_LEVEL,
					 kDescLineFlag_Type );

		// Are we tracking alternate stats as well?
		for ( int i = 1; i < GetKillEaterAttrPairCount(); i++ )
		{
			const CEconItemAttributeDefinition *pKillEaterAltAttrDef			= GetKillEaterAttrPair_Score(i),
											   *pKillEaterAltScoreTypeAttrDef	= GetKillEaterAttrPair_Type(i);
			if ( !pKillEaterAltAttrDef || !pKillEaterAltScoreTypeAttrDef )
				continue;

			uint32 unKillEaterAltScore;
			uint32 unKillEaterAltType;
			if ( pEconItem->FindAttribute( pKillEaterAltAttrDef, &unKillEaterAltScore ) &&
				 pEconItem->FindAttribute( pKillEaterAltScoreTypeAttrDef, &unKillEaterAltType ) )
			{
				const uint32 unKillEaterAltType = GetScoreTypeForKillEaterAttr( pEconItem, pKillEaterAltScoreTypeAttrDef );

				AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( "ItemTypeDescKillEaterAlt" ),
														unKillEaterAltScore,
														GetLocalizedStringForKillEaterTypeAttr( pLocalizationProvider, unKillEaterAltType ) ),
						     ATTRIB_COL_LEVEL,
							 kDescLineFlag_Type );
			}
		}
	}
	else
#endif // PROJECT_TF
	{
		// By default, items will only show the level if there is an item type to go along with it.
		// Combined, these will build a string like "Level 10 Shotgun". We allow a custom attribute
		// to force the level to be displayed by itself even if there is no item class ("Level 10").
		static CSchemaAttributeDefHandle pAttrDef_ForceLevelDisplay( "force_level_display" );

		float fForceLevelDisplayValue;
		bool bForceLevelDisplay = pEconItem->FindAttribute( pAttrDef_ForceLevelDisplay, &fForceLevelDisplayValue )
							   && fForceLevelDisplayValue > 0.0f;
		
		if ( ( pTypename && *pTypename ) || bForceLevelDisplay )
		{
			if ( pTypename )
			{
				AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find("ItemTypeDesc"), pEconItem->GetItemLevel(), pTypename ), ATTRIB_COL_LEVEL, kDescLineFlag_Type );
			}
			else
			{
				Assert( bForceLevelDisplay );
				AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find("ItemTypeDescNoLevel"), pEconItem->GetItemLevel() ), ATTRIB_COL_LEVEL, kDescLineFlag_Type );
			}
		}
	}
}

#if defined( DEBUG ) && defined( CLIENT_DLL )
ConVar econ_include_debug_item_description( "econ_include_debug_item_description", "1", FCVAR_CLIENTDLL, "Controls display of the additional debug fields in CEconItemDescription (definition index, etc.)." );

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::Generate_DebugInformation( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	if ( !econ_include_debug_item_description.GetBool() )
		return;

	AddDescLine( CConstructLocalizedString( LOCCHAR("([ Item Definition Index: %s1 ])"), (uint32)pEconItem->GetItemDefinition()->GetDefinitionIndex() ), ATTRIB_COL_POSITIVE, kDescLineFlag_Misc );
	AddDescLine( CConstructLocalizedString( LOCCHAR("([ In Use?: %s1 ])"), pEconItem->GetInUse() ? LOCCHAR("true") : LOCCHAR("false") ), ATTRIB_COL_POSITIVE, kDescLineFlag_Misc );
}
#endif // defined( DEBUG ) && defined( CLIENT_DLL )

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::Generate_CraftTag( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	static CSchemaAttributeDefHandle pAttribDef_MakersMarkId( "makers mark id" );

	attrib_value_t value;
	if ( !pEconItem->FindAttribute( pAttribDef_MakersMarkId, &value ) )
		return;

	AddAttributeDescription( pLocalizationProvider, pAttribDef_MakersMarkId, value );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::Generate_StyleDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	const GameItemDefinition_t *pItemDef = pEconItem->GetItemDefinition();
	if ( !pItemDef )
		return;

	const CEconStyleInfo *pStyle = pItemDef->GetStyleInfo( pEconItem->GetStyle() );
	if ( !pStyle )
		return;

	const locchar_t *loc_StyleName = pLocalizationProvider->Find( pStyle->GetName() );
	if ( !loc_StyleName )
		return;
	
	AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( "#Econ_Style_Desc" ), loc_StyleName ), ATTRIB_COL_LEVEL, kDescLineFlag_Misc );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemDescription::Generate_HolidayRestriction( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	const GameItemDefinition_t *pItemDef = pEconItem->GetItemDefinition();
	if ( !pItemDef )
		return;

	const char *pszHolidayRestriction = pItemDef->GetHolidayRestriction();
	if ( !pszHolidayRestriction )
		return;

	// Report any special restrictions. We'll output in a different color depending on whether or not
	// the restriction currently prevents the item from showing up.
	LocalizedAddDescLine( pLocalizationProvider,
						  CFmtStr( "Econ_holiday_restriction_%s", pszHolidayRestriction ).Access(),
						  EconHolidays_IsHolidayActive( EconHolidays_GetHolidayForString( pszHolidayRestriction ), CRTime::RTime32TimeCur() ) ? ATTRIB_COL_LEVEL : ATTRIB_COL_NEGATIVE,
						  kDescLineFlag_Misc );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemDescription::Generate_QualityDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	// Does this item quality have additional description information that goes along with
	// besides the usual name/coloration changes?
	const char *pszQualityDescLocalizationKey = NULL;

	switch( pEconItem->GetQuality() )
	{
	case AE_SELFMADE:
		pszQualityDescLocalizationKey = "Attrib_Selfmade_Description";
		break;
	case AE_COMMUNITY:
		pszQualityDescLocalizationKey = "Attrib_Community_Description";
		break;
	}

	// We don't need to do anything special.
	if ( !pszQualityDescLocalizationKey )
		return;

	// If this item has a particle system attached but doesn't have the attribute that we usually use
	// to attach particles, we hack it and dump out an extra line to show the particle system description
	// as well.
	static CSchemaAttributeDefHandle pAttrDef_ParticleEffect( "attach particle effect" );
	static attachedparticlesystem_t *pSparkleSystem = GetItemSchema()->FindAttributeControlledParticleSystem( "community_sparkle" );

	// If the schema understands these properties...
	if ( pAttrDef_ParticleEffect && pSparkleSystem )
	{
		// ...and we don't have a real particle effect attribute attribute...
		if ( !pEconItem->FindAttribute( pAttrDef_ParticleEffect ) )
		{
			// ...then manually add the description as if we did.
			AddAttributeDescription( pLocalizationProvider, pAttrDef_ParticleEffect, (uint32)pSparkleSystem->nSystemID );
		}
	}

	LocalizedAddDescLine( pLocalizationProvider, pszQualityDescLocalizationKey, ATTRIB_COL_NEUTRAL, kDescLineFlag_Misc );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemDescription::Generate_ItemDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	// Show the custom description if it has one.
	const char *utf8_CustomDesc = pEconItem->GetCustomDesc();
	if ( utf8_CustomDesc && utf8_CustomDesc[0] )
	{
		locchar_t loc_CustomDesc[ MAX_ITEM_DESC_LENGTH ];
		pLocalizationProvider->ConvertUTF8ToLocchar( utf8_CustomDesc, loc_CustomDesc, sizeof( loc_CustomDesc ) );

		locchar_t loc_CustomDescWithQuotes[ MAX_ITEM_DESC_LENGTH ];
		loc_sncpy( loc_CustomDescWithQuotes, LOCCHAR("''"), ARRAYSIZE( loc_CustomDescWithQuotes ) );
		loc_sncat( loc_CustomDescWithQuotes, loc_CustomDesc, ARRAYSIZE( loc_CustomDescWithQuotes ) );
		loc_sncat( loc_CustomDescWithQuotes, LOCCHAR("''"), ARRAYSIZE( loc_CustomDescWithQuotes ) );

		AddDescLine( loc_CustomDescWithQuotes, ATTRIB_COL_NEUTRAL, kDescLineFlag_Desc );
		return;
	}

	// No custom description -- see if the item has a default description as part of the definition.
	const GameItemDefinition_t *pItemDef = pEconItem->GetItemDefinition();
	if ( !pItemDef )
		return;

	// Add any additional item description
	if ( pItemDef->GetItemDesc() )
	{
		LocalizedAddDescLine( pLocalizationProvider, pItemDef->GetItemDesc(), ATTRIB_COL_NEUTRAL, kDescLineFlag_Desc );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------

// If we have at least this many items in our bundle then display multiple entries
// per line. Otherwise display one item per line for clarity.
enum { kDescription_CompositeBundleEntriesCount = 15 };

void CEconItemDescription::Generate_Bundle( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	const GameItemDefinition_t *pItemDef = pEconItem->GetItemDefinition();
	if ( !pItemDef )
		return;

	const bundleinfo_t *pBundleInfo = pItemDef->GetBundleInfo();
	if ( !pBundleInfo )
		return;

	enum EBundleEntryDisplayStyle
	{
		kBundleDisplay_SingleEntry,			// one entry per line
		kBundleDisplay_PairEntry,			// "Some Item, Some Other Item," (with ending comma)
		kBundleDisplay_PairEntryFinal,		// "Some Item, Some Other Item" (with no ending comma)
	};

	FOR_EACH_VEC( pBundleInfo->vecItemDefIDs, i )
	{

		// Sanity check.
		const CEconItemDefinition *pBundleItem = GetItemSchema()->GetItemDefinition( pBundleInfo->vecItemDefIDs[i] );
		if ( !pBundleItem )
			continue;

		// Figure out which display style to use for this item. By default we put one item one each line...
		EBundleEntryDisplayStyle eDisplayStyle = kBundleDisplay_SingleEntry;
		
		// ...but if we have a whole bunch of items in a single bundle, we lump them together two per line to
		// save space.
		if ( pBundleInfo->vecItemDefIDs.Count() >= kDescription_CompositeBundleEntriesCount )
		{
			const int iRemainingItems = pBundleInfo->vecItemDefIDs.Count() - i;

			// We distinguish between "there are at least three entries left", which means we'll end the line
			// with a comma, etc.
			if ( iRemainingItems > 2 )
			{
				eDisplayStyle = kBundleDisplay_PairEntry;
			}
			// ...or if these are our very last two items, we list our last two items and that's it.
			else if ( iRemainingItems == 2 )
			{
				eDisplayStyle = kBundleDisplay_PairEntryFinal;
			}
		}

		if ( eDisplayStyle == kBundleDisplay_SingleEntry )
		{
			LocalizedAddDescLine( pLocalizationProvider, pBundleItem->GetItemBaseName(), ATTRIB_COL_BUNDLE_ITEM, kDescLineFlag_Misc );
		}
		else
		{
			Assert( eDisplayStyle == kBundleDisplay_PairEntry || eDisplayStyle == kBundleDisplay_PairEntryFinal );

			const CEconItemDefinition *pOtherBundleItem = GetItemSchema()->GetItemDefinition( pBundleInfo->vecItemDefIDs[i + 1] );
			const char *pOtherBundleItemBaseName = pOtherBundleItem ? pOtherBundleItem->GetItemBaseName() : "";

			AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( eDisplayStyle == kBundleDisplay_PairEntryFinal ? "Econ_Bundle_Double" : "Econ_Bundle_DoubleContinued" ),
													pLocalizationProvider->Find( pBundleItem->GetItemBaseName() ),
													pLocalizationProvider->Find( pOtherBundleItemBaseName ) ),
						 ATTRIB_COL_BUNDLE_ITEM,
						 kDescLineFlag_Misc );

			// We consumed a second element as well.
			i++;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemDescription::Generate_GiftedBy( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	static CSchemaAttributeDefHandle pAttrDef_GiftedBy( "gifter account id" );
	static CSchemaAttributeDefHandle pAttrDef_EventDate( "event date" );

	attrib_value_t val_GifterId;
	if ( pAttrDef_GiftedBy && pEconItem->FindAttribute( pAttrDef_GiftedBy, &val_GifterId ) )
	{
		// Who gifted us this present?
		AddAttributeDescription( pLocalizationProvider, pAttrDef_GiftedBy, val_GifterId );

		// Do we also have (optional) information about when it happened?
		attrib_value_t val_EventData;
		if ( pAttrDef_EventDate && pEconItem->FindAttribute( pAttrDef_EventDate, &val_EventData ) )
		{
			AddAttributeDescription( pLocalizationProvider, pAttrDef_EventDate, val_EventData );
		}
	}
}

#ifdef PROJECT_TF
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
static bool IsDuelingMedal( const GameItemDefinition_t *pItemDef )
{
	static CSchemaItemDefHandle pAttrDef_DuelingMedals[] =
	{
		CSchemaItemDefHandle( "Duel Medal Bronze" ),	
		CSchemaItemDefHandle( "Duel Medal Silver" ),
		CSchemaItemDefHandle( "Duel Medal Gold" ),
		CSchemaItemDefHandle( "Duel Medal Plat" ),
	};

	Assert( pItemDef );

	for ( int i = 0; i < ARRAYSIZE( pAttrDef_DuelingMedals ); i++ )
		if ( pItemDef == pAttrDef_DuelingMedals[i] )
			return true;

	return false;
}

void CEconItemDescription::Generate_DuelingMedal( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	static CSchemaAttributeDefHandle pAttrDef_EventDate( "event date" );

	const GameItemDefinition_t *pItemDef = pEconItem->GetItemDefinition();
	if ( !pItemDef )
		return;

	if ( !IsDuelingMedal( pItemDef ) )
		return;

	const CTFDuelSummary *pDuelSummary = FindAccountTypeCacheSingleton<CTFDuelSummary>( pEconItem->GetAccountID(), CTFDuelSummary::k_nTypeID );
	if ( !pDuelSummary )
		return;

	// Add the date received first.
	attrib_value_t value;
	if ( !pEconItem->FindAttribute( pAttrDef_EventDate, &value ) )
		return;

	// We feed our format-string parameters in via KeyValues.
	KeyValues *pKeyValues = new KeyValues( "DuelStrings" );

	CLocalizedRTime32 time = { pDuelSummary->Obj().last_duel_timestamp(), false, pLocalizationProvider };

	TypedKeyValuesStringHelper<locchar_t>::Write( pKeyValues, "last_date",	 CLocalizedStringArg<CLocalizedRTime32>( time ).GetLocArg() );
	TypedKeyValuesStringHelper<locchar_t>::Write( pKeyValues, "wins",		 CLocalizedStringArg<uint32>( pDuelSummary->Obj().duel_wins() ).GetLocArg() );
	TypedKeyValuesStringHelper<locchar_t>::Write( pKeyValues, "last_target", FindAccountPersonaName( pDuelSummary->Obj().last_duel_account_id() ) );

	// What happened in our last duel? This will be used as a format string to wrap the above data.
	const char *pszTextFormat;
	switch ( pDuelSummary->Obj().last_duel_status() )
	{
	case kDuelStatus_Loss: 
		pszTextFormat = "#TF_Duel_Desc_Lost";
		break;
	case kDuelStatus_Tie:
		pszTextFormat = "#TF_Duel_Desc_Tied";
		break;
	case kDuelStatus_Win:
	default:
		pszTextFormat = "#TF_Duel_Desc_Won";
		break;
	}

	// Output our whole description.
	AddEmptyDescLine();
	AddAttributeDescription( pLocalizationProvider, pAttrDef_EventDate, value );
	AddEmptyDescLine();
	AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( pszTextFormat ), pKeyValues ), ATTRIB_COL_NEUTRAL, kDescLineFlag_Misc );

	pKeyValues->deleteThis();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemDescription::Generate_MapContributor( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	static CSchemaItemDefHandle pItemDef_WorldTraveler( "World Traveler" );
	if ( !pItemDef_WorldTraveler || pEconItem->GetItemDefinition() != pItemDef_WorldTraveler )
		return;

	GCSDK::CSharedObjectTypeCache *pTypeCache = FindAccountTypeCache( pEconItem->GetAccountID(), CTFMapContribution::k_nTypeID );
	if ( !pTypeCache )
		return;

	static const char *kDonationLevels[] =
	{
		"#TF_MapDonationLevel_Bronze",
		"#TF_MapDonationLevel_Silver",
		"#TF_MapDonationLevel_Gold",
		"#TF_MapDonationLevel_Platinum",
		"#TF_MapDonationLevel_Diamond",
		"#TF_MapDonationLevel_Australium1",
		"#TF_MapDonationLevel_Australium2",
		"#TF_MapDonationLevel_Australium3",
		"#TF_MapDonationLevel_Unobtainium"
	};
	const int kNumDonationLevels = ARRAYSIZE( kDonationLevels );
	const int kNumDonationsPerLevel = 25;

	CUtlVector<const CTFMapContribution *> vecContributionsPerLevel[ kNumDonationLevels ];

	for ( uint32 i = 0; i < pTypeCache->GetCount(); ++i )
	{
		CTFMapContribution *pMapContribution = (CTFMapContribution*)( pTypeCache->GetObject( i ) );
		const CEconItemDefinition *pMapItemDef = GetItemSchema()->GetItemDefinition( pMapContribution->Obj().def_index() );
		if ( pMapItemDef )
		{
			int iLevel = min( pMapContribution->Obj().contribution_level() / kNumDonationsPerLevel, kNumDonationLevels - 1 );
			vecContributionsPerLevel[iLevel].AddToTail( pMapContribution );
		}
	}
	for ( int i = 0; i < kNumDonationLevels; ++i )
	{
		const CUtlVector<const CTFMapContribution *>& vecContributions = vecContributionsPerLevel[i];
		if ( vecContributions.Count() > 0 )
		{
			// Add header like "Silver:" to show the level of contribution for each of the maps following.
			LocalizedAddDescLine( pLocalizationProvider, kDonationLevels[i], ATTRIB_COL_ITEMSET_NAME, kDescLineFlag_Misc );

			// Add a label showing the map names and number of contributions for each map.
			FOR_EACH_VEC( vecContributions, j )
			{
				const CTFMapContribution *pMapContribution = vecContributions[j];
				const CEconItemDefinition *pMapItemDef = GetItemSchema()->GetItemDefinition( pMapContribution->Obj().def_index() );
				Assert( pMapItemDef );

				const char *pszMapNameLocalizationToken = pMapItemDef->GetRawDefinition()->GetString( "map_name", NULL );
				if ( pszMapNameLocalizationToken )
				{
					AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( "#Attrib_MapDonation" ),
															pLocalizationProvider->Find( pszMapNameLocalizationToken ),
															(uint32)pMapContribution->Obj().contribution_level() ),
								 ATTRIB_COL_POSITIVE,
								 kDescLineFlag_Misc );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemDescription::Generate_FriendlyHat( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	static CSchemaItemDefHandle pItemDef_FriendlyHat( "Friendly Item" );
	if ( !pItemDef_FriendlyHat || pEconItem->GetItemDefinition() != pItemDef_FriendlyHat )
		return;

	const CTFPlayerInfo *pPlayerInfo = FindAccountTypeCacheSingleton<CTFPlayerInfo>( pEconItem->GetAccountID(), CTFPlayerInfo::k_nTypeID );
	if ( !pPlayerInfo )
		return;

	AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( "#Attrib_NewUsersHelped" ), (uint32)pPlayerInfo->Obj().num_new_users_helped() ), ATTRIB_COL_POSITIVE, kDescLineFlag_Misc );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemDescription::Generate_SaxxyAwardDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	// Don't display anything for items besides the Saxxy itself.
	static CSchemaItemDefHandle pItemDef_Saxxy( "Saxxy" );
	if ( !pItemDef_Saxxy || pEconItem->GetItemDefinition() != pItemDef_Saxxy )
		return;

	// Output our award category if present, or abort if absent.
	static CSchemaAttributeDefHandle pAttrDef_SaxxyAwardCategory( "saxxy award category" );
	static CSchemaAttributeDefHandle pAttrDef_EventDate( "event date" );

	uint32 unAwardCategory,
		   unEventDate;
	if ( !pEconItem->FindAttribute( pAttrDef_SaxxyAwardCategory, &unAwardCategory ) ||
		 !pEconItem->FindAttribute( pAttrDef_EventDate, &unEventDate ) )
	{
		return;
	}

	CRTime cTime( unEventDate );
	cTime.SetToGMT( false );

	AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( "#Attrib_SaxxyAward" ),
											pLocalizationProvider->Find( CFmtStr( "Replay_Contest_Category%d", unAwardCategory ).Access() ),
											(uint32)cTime.GetYear() ),
			     ATTRIB_COL_POSITIVE,
				 kDescLineFlag_Misc );
}
#endif // PROJECT_TF

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemDescription::Generate_Painted( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	static CSchemaAttributeDefHandle pAttrDef_PaintEffect( "Paint Effect" );

	float fPaintEffectType;
	if ( pAttrDef_PaintEffect && pEconItem->FindAttribute( pAttrDef_PaintEffect, &fPaintEffectType ) )
	{
		if ( fPaintEffectType == 1 )
		{
			LocalizedAddDescLine( pLocalizationProvider, "Econ_Paint_Effect_Oscillating", ATTRIB_COL_NEUTRAL, kDescLineFlag_Misc );
		}
		else if ( fPaintEffectType == 2 )
		{
			LocalizedAddDescLine( pLocalizationProvider, "Econ_Paint_Effect_Position", ATTRIB_COL_NEUTRAL, kDescLineFlag_Misc );
		}
		else if ( fPaintEffectType == 3 )
		{
			LocalizedAddDescLine( pLocalizationProvider, "Econ_Paint_Effect_LowHealthWarning", ATTRIB_COL_NEUTRAL, kDescLineFlag_Misc );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemDescription::Generate_Uses( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	// don't display a quantity if we have the unlimited quantity attribute
	static CSchemaAttributeDefHandle unlimitedQuantityAttribute( "unlimited quantity" );
	if ( pEconItem->FindAttribute( unlimitedQuantityAttribute ) )
		return;

	// Collection tools don't display this.
	const GameItemDefinition_t *pItemDef = pEconItem->GetItemDefinition();
	if ( !pItemDef )
		return;

	const IEconTool *pEconTool = pItemDef->GetEconTool();
	if ( !pEconTool->ShouldDisplayQuantity( pEconItem ) )
		return;

	int iQuantity = pEconItem->GetQuantity();
	bool bIsTool = !Q_strcmp( pItemDef->GetItemClass(), "tool" );
	bool bIsConsumable = ( pItemDef->GetCapabilities() & ITEM_CAP_USABLE_GC ) != 0 && iQuantity != 0;	

	if ( bIsTool || bIsConsumable )
	{
		locchar_t wszQuantity[10];
		loc_snprintf( wszQuantity, ARRAYSIZE( wszQuantity ), LOCCHAR("%d"), iQuantity );

		// Add an empty line before the usage display.
		AddEmptyDescLine();
		
		// Display our usage count.
		AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( "#Attrib_LimitedUse" ), &wszQuantity[0] ), ATTRIB_COL_LIMITED_USE, kDescLineFlag_Misc );
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::Generate_LootListDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	const CEconItemDefinition *pItemDef = pEconItem->GetItemDefinition();
	if ( !pItemDef )
		return;

	// Don't add this description if the item is a special crate type.
	const IEconTool *pEconTool = pItemDef->GetEconTool();
	const bool bIsRestrictedCrate = pEconTool && pEconTool->GetUsageRestriction()
								  ? !V_stricmp( pEconTool->GetUsageRestriction(), "winter" ) || !V_stricmp( pEconTool->GetUsageRestriction(), "summer" )
								  : false;

	if ( bIsRestrictedCrate )
		return;
	
	// Look for our supply crate series.
	static CSchemaAttributeDefHandle pAttrDef_SupplyCrateSeries( "set supply crate series" );
	if ( !pAttrDef_SupplyCrateSeries )
		return;

	// No series set, or set to series #0 (invalid)? Display nothing.
	uint32 unSupplyCrateSeries;
	{
		float fSupplyCrateSeries;
		if ( !pEconItem->FindAttribute( pAttrDef_SupplyCrateSeries, &fSupplyCrateSeries ) ||
			 fSupplyCrateSeries == 0.0f )
		{
			return;
		}
		unSupplyCrateSeries = fSupplyCrateSeries;
	}

	// Sometimes crates may have multiple locks on them, requiring multiple keys to open. If this is the case,
	// we explicitly list the number of locks remaining. We display nothing special for crates that have one
	// lock remaining.
	static CSchemaAttributeDefHandle pAttrDef_LocksRemaining( "locks remaining" );
	float fLocksRemaining = 1.0f;
	if ( pAttrDef_LocksRemaining &&
		 pEconItem->FindAttribute( pAttrDef_LocksRemaining, &fLocksRemaining ) &&
		 fLocksRemaining > 1.0f )
	{
		AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( "#Econ_Crate_Locks_Remaining" ), (uint32)fLocksRemaining ), ATTRIB_COL_POSITIVE, kDescLineFlag_Misc );
	}

	// Our index is an index into the revolving-loot-lists list. From that list we'll be able to
	// get a loot list name, which we'll use to look up the actual contents.
	const CEconItemSchema::RevolvingLootListDefinitionMap_t& mapRevolvingLootLists = GetItemSchema()->GetRevolvingLootLists();
	int iLootListIndex = mapRevolvingLootLists.Find( unSupplyCrateSeries );
	if ( !mapRevolvingLootLists.IsValidIndex( iLootListIndex ) )
		return;

	const CEconLootListDefinition *pLootListDef = GetItemSchema()->GetLootListByName( mapRevolvingLootLists[ iLootListIndex ] );
	if ( !pLootListDef )
		return;

	AddEmptyDescLine();
	LocalizedAddDescLine( pLocalizationProvider, "#Econ_Revolving_Loot_List", ATTRIB_COL_NEUTRAL, kDescLineFlag_Misc );
	Generate_RecursiveAddLootListContents( pLocalizationProvider, pLootListDef );

	const char *pszRareLootListFooterLocalizationKey = pItemDef->GetRawDefinition()->GetString( "loot_list_rare_item_footer", "#Econ_Revolving_Loot_List_Rare_Item" );
	LocalizedAddDescLine( pLocalizationProvider, pszRareLootListFooterLocalizationKey, ATTRIB_COL_POSITIVE, kDescLineFlag_Misc );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::Generate_RecursiveAddLootListContents( const CLocalizationProvider *pLocalizationProvider, const CEconLootListDefinition *pLootListDef )
{
	Assert( pLocalizationProvider );
	
	// Loot lists have the option of specifying that their contents should not be publicly
	// listed. This is used on the GC for things like the "rare item drop list" to prevent
	// every single potentially-unusual hat from showing up.
	if ( !pLootListDef || !pLootListDef->GetPublicListContents() )
		return;

	FOR_EACH_VEC( pLootListDef->GetLootListContents(), i )
	{
		int iID = pLootListDef->GetLootListContents()[i];

		// Nested loot lists are stored as negative indices.
		if ( iID < 0 )
		{
			Generate_RecursiveAddLootListContents( pLocalizationProvider, GetItemSchema()->GetLootListByIndex( (-iID) - 1 ) );
		}
		else
		{
			const GameItemDefinition_t *pItemDef = dynamic_cast<GameItemDefinition_t *>( GetItemSchema()->GetItemDefinition( iID ) );
			if ( !pItemDef )
				continue;

			AddDescLine( CEconItemLocalizedFullNameGenerator( pLocalizationProvider, pItemDef ).GetFullName(), ATTRIB_COL_ITEMSET_MISSING, kDescLineFlag_Misc );
		}
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
#ifdef CLIENT_DLL

static bool IsItemEquipped( uint32 unAccountID, const CEconItemDefinition *pItemDef )
{
	CPlayerInventory *pInv = InventoryManager()->GetInventoryForAccount( unAccountID );
	if ( !pInv )
		return false;

	for ( int i = 0; i < pInv->GetItemCount(); i++ )
	{
		const CEconItemView *pScriptItem = pInv->GetItem( i );
		if ( !pScriptItem )
			continue;

		if ( pScriptItem->GetItemDefinition() != pItemDef )
			continue;

		if ( !pScriptItem->IsEquipped() )
			continue;

		return true;
	}

	return false;
}

#endif // CLIENT_DLL

void CEconItemDescription::Generate_ItemSetDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	const GameItemDefinition_t *pItemDef = pEconItem->GetItemDefinition();
	if ( !pItemDef || pItemDef->GetItemSetIndex() < 0 )
		return;

	const CEconItemSetDefinition *pItemSetDef = GetItemSchema()->GetItemSetByIndex( pItemDef->GetItemSetIndex() );
	if ( !pItemSetDef )
		return;

	// Output the set name only for non-collections.
	const bool bIsCollection = pItemSetDef->m_bIsCollection;

	if ( !bIsCollection )
	{
		AddEmptyDescLine();
		LocalizedAddDescLine( pLocalizationProvider, pItemSetDef->m_pszLocalizedName, ATTRIB_COL_ITEMSET_NAME, kDescLineFlag_Set );
	}

	// ...
	static CSchemaAttributeDefHandle pAttrDef_CollectionBits( "collection bits" );

	uint32 unCollectionBits;
	pEconItem->FindAttribute( pAttrDef_CollectionBits, &unCollectionBits );

	// Iterate over the items in the set. We'll output a line in different colors to show
	// the current state of this item. For normal item sets, the color is based on whether
	// the owner has the item in question equipped (except on the GC, where we always say
	// "it's not equipped" to avoid confusion). For collections, the color is based on whether
	// the item has been collected.
	bool bAllItemsEquipped = true;

	FOR_EACH_VEC( pItemSetDef->m_iItemDefs, i )
	{
		const GameItemDefinition_t *pItemDef = dynamic_cast<const GameItemDefinition_t *>( GetItemSchema()->GetItemDefinition( pItemSetDef->m_iItemDefs[i] ) );
		if ( !pItemDef )
			continue;

		const bool bItemPresent = bIsCollection
								? (unCollectionBits & (1 << i)) != 0						// if we're a collection, find out whether we've collected this item
#ifndef CLIENT_DLL
								: false;													// the GC always treats set items as unequipped for clarity in trading
#else
								: IsItemEquipped( pEconItem->GetAccountID(), pItemDef );	// non-GC display will find out whether the player in question has this item actively equipped
#endif

		AddDescLine( CEconItemLocalizedFullNameGenerator( pLocalizationProvider, pItemDef ).GetFullName(), bItemPresent ? ATTRIB_COL_ITEMSET_EQUIPPED : ATTRIB_COL_ITEMSET_MISSING, kDescLineFlag_Set );

		bAllItemsEquipped &= bItemPresent;
	}

	// If the item set is a collection, check also to see if we should list a redemption reward.
	if ( bIsCollection )
	{
		static CSchemaAttributeDefHandle pAttrDef_CompletedCollectionId( "completed collection id" ),	// Incomplete collections have this property.
										 pAttrDef_CollectionRewardId( "collection reward id" );

		uint32 unRewardId;
		if ( pEconItem->FindAttribute( pAttrDef_CollectionRewardId, &unRewardId ) && unRewardId > 0 )
		{
			const CEconItemDefinition* pRewardDef = GetItemSchema()->GetItemDefinition( unRewardId );
			if ( pRewardDef )
			{
				AddEmptyDescLine();
				LocalizedAddDescLine( pLocalizationProvider,
									  pEconItem->FindAttribute( pAttrDef_CompletedCollectionId ) ? "#ECON_COLLECTION_REWARD" : "#ECON_COLLECTION_REWARD_COMPLETE",
									  ATTRIB_COL_NEUTRAL,
									  kDescLineFlag_Set );

				AddDescLine( CEconItemLocalizedFullNameGenerator( pLocalizationProvider, pItemDef ).GetFullName() , ATTRIB_COL_POSITIVE, kDescLineFlag_Set );
			}
		}
	}

	// Show the set only attributes if we have the entire set and we have bonus attributes to display.
	bool bHasVisible = false;
	FOR_EACH_VEC( pItemSetDef->m_iAttributes, i )
	{
		const CEconItemSetDefinition::itemset_attrib_t& attrib = pItemSetDef->m_iAttributes[i];
		const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinition( attrib.m_iAttribDefIndex );

		if ( !pAttrDef->IsHidden() )
		{
			bHasVisible = true;
			break;
		}
	}

	if ( !bHasVisible )
		return;

	AddEmptyDescLine();
	LocalizedAddDescLine( pLocalizationProvider, "#Econ_Set_Bonus", ATTRIB_COL_ITEMSET_NAME, kDescLineFlag_Set );

	FOR_EACH_VEC( pItemSetDef->m_iAttributes, i )
	{
		const CEconItemSetDefinition::itemset_attrib_t& attrib = pItemSetDef->m_iAttributes[i];
		const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinition( attrib.m_iAttribDefIndex );

		if ( pAttrDef )
		{
			// Add the attribute description. Override the color to be grayed out if we don't have the
			// full set equipped.
			AddAttributeDescription( pLocalizationProvider,
									 pAttrDef,
									 *(attrib_value_t *)&attrib.m_flValue,
									 bAllItemsEquipped ? /* "do not override": */ NUM_ATTRIB_COLORS : ATTRIB_COL_ITEMSET_MISSING );
		}
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::Generate_ExpirationDesc( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	const CEconItemDefinition *pItemDef = pEconItem->GetItemDefinition();
	if ( !pItemDef )
		return;

	// Look for schema-specified static expiration date.
	RTime32 timeSchemaExpiration = pItemDef->GetExpirationDate();
	
	// Look also for a dynamic attribute -- this could come from item tryouts.
	static CSchemaAttributeDefHandle pAttrDef_ExpirationDate( "expiration date" );

	RTime32 timeAttrExpiration = 0;
	pEconItem->FindAttribute( pAttrDef_ExpirationDate, &timeAttrExpiration );		// if we don't have the attribute we'll use our starting value of 0
	
	// Which will have us expire first?
	RTime32 timeExpiration = max( timeSchemaExpiration, timeAttrExpiration );

	// If we still don't have an expiration date we don't display anything.
	if ( !timeExpiration )
		return;

	AddEmptyDescLine();

	CLocalizedRTime32 time = { timeExpiration, false, pLocalizationProvider };
	AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( "#Attrib_ExpirationDate" ),
											time ),
				 ATTRIB_COL_NEGATIVE,
				 kDescLineFlag_Misc );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
struct localized_localplayer_line_t
{
	localized_localplayer_line_t( const char *pLocalizationKey, attrib_colors_t eAttribColor ) : m_pLocalizationKey( pLocalizationKey ), m_eAttribColor( eAttribColor ) { }

	const char *m_pLocalizationKey;
	attrib_colors_t m_eAttribColor;
};

void CEconItemDescription::Generate_FlagsAttributes( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	const CEconItemDefinition *pItemDef = pEconItem->GetItemDefinition();
	if ( pItemDef && pItemDef->GetEconTool() && pItemDef->GetEconTool()->ShouldDisplayQuantity( pEconItem ) )
	{
		AddEmptyDescLine();
		AddDescLine( CConstructLocalizedString( pLocalizationProvider->Find( "#Attrib_LimitedUse" ), (uint32)pEconItem->GetQuantity() ),
					 ATTRIB_COL_LIMITED_USE,
					 kDescLineFlag_Misc );
	}

	
	CUtlVector<localized_localplayer_line_t> vecLines;

	// Is this item in use? (ie., being used as part of a cross-game trade)
	if ( pEconItem->GetInUse() )
	{
		vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_InUse", ATTRIB_COL_NEUTRAL ) );
	}

	static CSchemaAttributeDefHandle pAttrDef_TradableAfter( "tradable after date" );
	static CSchemaAttributeDefHandle pAttrDef_AlwaysTradableAndUsableInCrafting( "always tradable" );

	uint32 value;
	const bool bIsTradableAfter = pEconItem->FindAttribute( pAttrDef_TradableAfter, &value );

#ifdef CLIENT_DLL
	const bool bIsStoreItem = !!( pEconItem->GetFlags() & kEconItemFlagClient_StoreItem );
#else
	const bool bIsStoreItem = false;
#endif

	if ( bIsStoreItem )
	{
		// Last-minute rel hack: don't display this line for map stamps because they can't be traded.
		if ( !pItemDef || strcmp( pItemDef->GetItemClass(), "map_token" ) )
		{
			static CSchemaAttributeDefHandle pAttrib_CannotTrade( "cannot trade" );
			Assert( pAttrib_CannotTrade );

			// Some items cannot ever be traded, so don't indicate to the users that they'll be tradeable after a few days.
			if ( !pItemDef->HasStaticAttribute( pAttrib_CannotTrade->GetDefinitionIndex() ) )
			{
				vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_Store_TradableAfterDate", ATTRIB_COL_NEGATIVE ) );
			}
		}

		vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_CannotCraft", ATTRIB_COL_NEGATIVE ) );
	}
	else if ( bIsTradableAfter )
	{
		if ( value > CRTime::RTime32TimeCur() )
		{
			AddAttributeDescription( pLocalizationProvider, pAttrDef_TradableAfter, value );
		}

		if ( !pEconItem->IsUsableInCrafting() )
		{
			vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_CannotCraft", ATTRIB_COL_NEUTRAL ) );
		}
	}
	else if ( pEconItem->FindAttribute( pAttrDef_AlwaysTradableAndUsableInCrafting ) )
	{
		// do nothing if we are always tradable or usable in crafting
	}
	else
	{
		const int32			  iQuality = pEconItem->GetQuality();
		const eEconItemOrigin eOrigin  = pEconItem->GetOrigin();

		if ( iQuality >= AE_COMMUNITY && iQuality <= AE_SELFMADE )
		{
			vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_SpecialItem", ATTRIB_COL_NEUTRAL ) );
		}
		else if ( eOrigin == kEconItemOrigin_Achievement )
		{
			vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_AchievementItem", ATTRIB_COL_NEUTRAL ) );
		}
		else if ( eOrigin == kEconItemOrigin_CollectionReward )
		{
			vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_CollectionReward", ATTRIB_COL_NEUTRAL ) );
		}
		else if ( eOrigin == kEconItemOrigin_PreviewItem )
		{
			vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_PreviewItem", ATTRIB_COL_NEUTRAL ) );
		}
		else if ( eOrigin == kEconItemOrigin_Invalid )
		{
			// do nothing, but skip the below "cannot trade/cannot craft" block below"
		}
		else if ( (pEconItem->GetFlags() & kEconItemFlag_NonEconomy) != 0 )
		{
			vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_NonEconomyItem", ATTRIB_COL_NEUTRAL ) );
		}
		else
		{
			const bool bIsTradable = pEconItem->IsTradable(),
					   bIsCraftable = pEconItem->IsUsableInCrafting();

			if ( !bIsTradable && !bIsCraftable )
			{
				vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_CannotTradeOrCraft", ATTRIB_COL_NEUTRAL ) );
			}
			else
			{
				if ( !bIsTradable )
				{
					vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_CannotTrade", ATTRIB_COL_NEUTRAL ) );
				}

				if ( !bIsCraftable )
				{
					vecLines.AddToTail( localized_localplayer_line_t( "#Attrib_CannotCraft", ATTRIB_COL_NEUTRAL ) );
				}
			}
		}
	}

	if ( vecLines.Count() > 0 )
	{
		AddEmptyDescLine();

		const locchar_t *loc_AttribFormat_AdditionalNode = pLocalizationProvider->Find( "#AttribFormat_AdditionalNote" );
		if ( loc_AttribFormat_AdditionalNode )
		{
			FOR_EACH_VEC( vecLines, i )
			{
				AddDescLine( CConstructLocalizedString( loc_AttribFormat_AdditionalNode, pLocalizationProvider->Find( vecLines[i].m_pLocalizationKey ) ),
							 vecLines[i].m_eAttribColor,
							 kDescLineFlag_Misc );
			}
		}
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::Generate_VisibleAttributes( const CLocalizationProvider *pLocalizationProvider, const IEconItemInterface *pEconItem )
{
	Assert( pLocalizationProvider );
	Assert( pEconItem );

	class CVisibleAttributeDisplayer : public IEconItemAttributeIterator
	{
	public:
		CVisibleAttributeDisplayer( CEconItemDescription *pEconItemDescription, const CLocalizationProvider *pLocalizationProvider )
			: m_pEconItemDescription( pEconItemDescription )
			, m_pLocalizationProvider( pLocalizationProvider )
		{
			//
		}

		virtual bool PassesFilter( const CEconItemAttributeDefinition *pAttrDef ) const
		{
			return !pAttrDef->IsHidden();
		}

		virtual void Callback( const CEconItemAttributeDefinition *pAttrDef, attrib_value_t value )
		{
			m_pEconItemDescription->AddAttributeDescription( m_pLocalizationProvider, pAttrDef, value );
		}

	private:
		CEconItemDescription *m_pEconItemDescription;
		const CLocalizationProvider *m_pLocalizationProvider;
	};

	CVisibleAttributeDisplayer AttributeDisplayer( this, pLocalizationProvider );
	pEconItem->IterateAttributes( &AttributeDisplayer );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
static attrib_colors_t GetAttributeDefaultColor( const CEconItemAttributeDefinition *pAttribDef )
{
	// positive attribute?
	if ( pAttribDef->GetEffectType() == ATTRIB_EFFECT_POSITIVE )
		return ATTRIB_COL_POSITIVE;

	// negative attribute?
	if ( pAttribDef->GetEffectType() == ATTRIB_EFFECT_NEGATIVE )
		return ATTRIB_COL_NEGATIVE;

	// hell if we know
	return ATTRIB_COL_NEUTRAL;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconAttributeDescription::InternalConstruct( const CLocalizationProvider *pLocalizationProvider, const CEconItemAttributeDefinition *pAttribDef, attrib_value_t value, IAccountPersonaLocalizer *pOptionalAccountPersonaLocalizer )
{
	Assert( pAttribDef != NULL );

	const float& value_as_float = (float&)value;
	const uint32& value_as_uint32 = (uint32&)value;

	// Calculate our color first -- if we don't know what to do, we'll wind up as neutral.
	m_eDefaultColor = GetAttributeDefaultColor( pAttribDef );

	// Early out abort if we don't have a localization string for this attribute.
	locchar_t *loc_String = pAttribDef->GetDescriptionString() && pLocalizationProvider
						  ? pLocalizationProvider->Find( pAttribDef->GetDescriptionString() )
						  : NULL;

	if ( !loc_String )
		return;

	// How do we format an attribute value of this type?
	switch ( pAttribDef->GetDescriptionFormat() )
	{
	case ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE:
		m_loc_sValue = CLocalizedStringArg<float>( value_as_float * 100.0f ).GetLocArg();
		break;

	case ATTDESCFORM_VALUE_IS_ACCOUNT_ID:
#ifdef CLIENT_DLL
		// If this assert fires, it means that the client fed in an attribute that should be localized
		// as a Steam persona name but didn't feed it any way to get that information. The GC won't
		// assert, but also won't generate anything for the attribute text.
		//
		// It's still totally fine to pass in NULL for the persona localizer as long as you don't
		// expect to have any attributes that have account IDs.
		Assert( pOptionalAccountPersonaLocalizer );
#endif		
		if ( pOptionalAccountPersonaLocalizer )
		{
			m_loc_sValue = pOptionalAccountPersonaLocalizer->FindAccountPersonaName( value_as_uint32 );
		}
		break;

	case ATTDESCFORM_VALUE_IS_ADDITIVE:
		m_loc_sValue = pAttribDef->IsStoredAsFloat()
					 ? CLocalizedStringArg<float>( value_as_float ).GetLocArg()
					 : CLocalizedStringArg<uint32>( value_as_uint32 ).GetLocArg();
		break;

	case ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE:
		if ( value_as_float < 1.0 )
		{
			m_loc_sValue = CLocalizedStringArg<float>( (1.0 - value_as_float) * 100.0f ).GetLocArg();
			break;
		}

		// We intentionally fall through when value_as_float >= 1.0f to treat it the same as "value as
		// percentage".
	case ATTDESCFORM_VALUE_IS_PERCENTAGE:
		m_loc_sValue = CLocalizedStringArg<float>( (value_as_float * 100.0f) - 100.0f ).GetLocArg();
		break;

	case ATTDESCFORM_VALUE_IS_DATE:
		{
			bool bUseGMT = false;

#ifdef PROJECT_TF
			static CSchemaAttributeDefHandle pAttribDef_SetEmployeeNumber( "custom employee number" );

			// only use GMT for custom employee number -- not doing this generated a bunch of support
			// tickets because items were granted based on GC time but would display local time, causing
			// people on the border to think they deserved a better badge, etc.
			bUseGMT = (pAttribDef == pAttribDef_SetEmployeeNumber);
#endif // PROJECT_TF

			CLocalizedRTime32 time = { value_as_uint32, bUseGMT, pLocalizationProvider };
			m_loc_sValue = CLocalizedStringArg<CLocalizedRTime32>( time ).GetLocArg();
			break;
		}

	case ATTDESCFORM_VALUE_IS_PARTICLE_INDEX:
		{
			CUtlConstString utf8_ParticleKeyName( CFmtStr( "#Attrib_Particle%i", (int)value_as_float ).Access() );	// this value is stored as a float but interpreted as an int (1.0 -> 1)
			if ( utf8_ParticleKeyName.IsEmpty() )
				return;

			m_loc_sValue = pLocalizationProvider->Find( utf8_ParticleKeyName.Get() );
			break;
		}

	// Don't output any value for bitmasks, but let the attribute text display.
	case ATTDESCFORM_VALUE_IS_OR:
		break;

	default:
#ifdef CLIENT_DLL
		// Only assert on the client -- the GC will just silently fail rather than crash if we ever run into
		// this case, but if we are adding a new display type this will help us catch a reason why it isn't
		// showing up.
		Assert( !"Unhandled attribute value display type in AddAttributeDescription()." );

		// Anywhere besides the client, we intentionally fall through to return immediately.
#endif
	case ATTDESCFORM_VALUE_IS_ITEM_DEF:			// referencing definitions is handled per-attribute
		return;
	}

	// Combine the value string we just generated with the localized display for that value. (ie., the value
	// might be "10" and the display would be "health is increased by 10%".)
	m_loc_sValue = CConstructLocalizedString( loc_String, m_loc_sValue.Get() );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::AddAttributeDescription( const CLocalizationProvider *pLocalizationProvider, const CEconItemAttributeDefinition *pAttribDef, attrib_value_t value, attrib_colors_t eOverrideDisplayColor /* = NUM_ATTRIB_COLORS */ )
{
	Assert( pLocalizationProvider );
	Assert( pAttribDef );

	CEconAttributeDescription AttrDesc( pLocalizationProvider, pAttribDef, value, this );

	if ( AttrDesc.GetDescription().IsEmpty() )
		return;

	AddDescLine( AttrDesc.GetDescription().Get(),
				 eOverrideDisplayColor != NUM_ATTRIB_COLORS ?					// are we overriding the output color?
					eOverrideDisplayColor :										// we are
					GetAttributeDefaultColor( pAttribDef ),						// fall back to normal attribute color
				 kDescLineFlag_Misc );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::AddDescLine( const locchar_t *pString, attrib_colors_t eColor, uint32 unMetaType )
{
	econ_item_description_line_t& line = m_vecDescLines[ m_vecDescLines.AddToTail() ];

	line.eColor		= eColor;
	line.unMetaType = unMetaType;
	line.sText		= pString;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::AddEmptyDescLine()
{
	AddDescLine( LOCCHAR(" "), ATTRIB_COL_NEUTRAL, kDescLineFlag_Empty );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItemDescription::LocalizedAddDescLine( const CLocalizationProvider *pLocalizationProvider, const char *pLocalizationToken, attrib_colors_t eColor, uint32 unMetaType )
{
	const locchar_t *pTextToAdd = pLocalizationProvider->Find( pLocalizationToken );

	if ( pTextToAdd )
	{
		AddDescLine( pTextToAdd, eColor, unMetaType );
	}
	else if ( pLocalizationToken && (pLocalizationToken[0] != '#') )
	{
		// If we couldn't localize correctly, we might be a string literal like "My temp item desc.". In
		// this case, we use that string as-is.
		CUtlConstStringBase<locchar_t> loc_sText;
		pLocalizationProvider->ConvertUTF8ToLocchar( pLocalizationToken, &loc_sText );
		AddDescLine( loc_sText.Get(), eColor, unMetaType );
	}
	else
	{
		// We couldn't localize this token, but also don't think it was a string meant to be user-facing so
		// just silently fail.
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
class CGameItemDefinition_EconItemInterfaceWrapper : public IEconItemInterface
{
public:
	CGameItemDefinition_EconItemInterfaceWrapper( const GameItemDefinition_t *pEconItemDefinition, entityquality_t eQuality )
		: m_pEconItemDefinition( pEconItemDefinition )
		, m_eQuality( eQuality )
	{
		Assert( m_pEconItemDefinition );
	}

	virtual const GameItemDefinition_t *GetItemDefinition() const { return m_pEconItemDefinition; }

	virtual uint32			GetAccountID() const { return 0; }
	virtual int32			GetQuality() const { return m_eQuality; }
	virtual style_index_t	GetStyle() const { return INVALID_STYLE_INDEX; }
	virtual uint8			GetFlags() const { return 0; }
	virtual eEconItemOrigin GetOrigin() const { return kEconItemOrigin_Invalid; }
	virtual int				GetQuantity() const { return 1; }
	virtual uint32			GetItemLevel() const { return 0; }
	virtual bool			GetInUse() const { return false; }

	virtual const char	   *GetCustomName() const { return NULL; }
	virtual const char	   *GetCustomDesc() const { return NULL; }

	// IEconItemInterface attribute iteration interface. This is not meant to be used for
	// attribute lookup! This is meant for anything that requires iterating over the full
	// attribute list.
	virtual void IterateAttributes( class IEconItemAttributeIterator *pIterator ) const
	{
		Assert( pIterator );

		const CUtlVector<static_attrib_t>& vecStaticAttribs = m_pEconItemDefinition->GetStaticAttributes();
		
		FOR_EACH_VEC( vecStaticAttribs, i )
		{
			const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinition( vecStaticAttribs[i].iDefIndex );
			if ( pAttrDef && pIterator->PassesFilter( pAttrDef ) )
			{
				pIterator->Callback( pAttrDef, *(attrib_value_t *)&(vecStaticAttribs[i].flValue) );
			}
		}
	}

private:
	virtual bool FindAttributeInternal( const CEconItemAttributeDefinition *pAttrDef, float *out_pValue ) const
	{
		return pAttrDef
			 ? m_pEconItemDefinition->HasStaticAttribute( pAttrDef->GetDefinitionIndex(), out_pValue )
			 : false;
	}

private:
	const GameItemDefinition_t *m_pEconItemDefinition;
	entityquality_t m_eQuality;
};

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
CEconItemLocalizedFullNameGenerator::CEconItemLocalizedFullNameGenerator( const CLocalizationProvider *pLocalizationProvider, const GameItemDefinition_t *pItemDef, entityquality_t eQuality )
{
	Assert( pItemDef );

	CGameItemDefinition_EconItemInterfaceWrapper EconItemDefinitionWrapper( pItemDef, eQuality );
	GenerateLocalizedFullItemName( m_loc_LocalizedItemName, pLocalizationProvider, &EconItemDefinitionWrapper );
}

#endif // BUILD_ITEM_NAME_AND_DESC
