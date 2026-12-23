//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: EconItemFactory: Manages rolling for items requested by the game server
//
//=============================================================================

#include "cbase.h"
#include "econ_item_factory.h"
#include "econ_item.h"
#include "gcsdk\gclogger.h"
#include "tier2\tier2.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


using namespace GCSDK;

int StringFieldToInt( const char *szValue, const char **pValueStrings, int iNumStrings );
extern const char *g_EffectTypes[CTFEconItemFactory::NUM_EFFECT_TYPES];

//-----------------------------------------------------------------------------
// Purpose:	Constructor
//-----------------------------------------------------------------------------
CEconItemFactory::CEconItemFactory(  )
: m_ulNextObjID( 0 )
{
}


//-----------------------------------------------------------------------------
// Purpose:	Initializes the item factory and schema. Return false if init failed
//-----------------------------------------------------------------------------
bool CEconItemFactory::BYieldingInit()
{
	CUtlVector< CUtlString > vecErrors;
	bool bRet = m_schema.BInit( "scripts/items/unencrypted/items_master.txt", "GAME", &vecErrors );

	FOR_EACH_VEC( vecErrors, nError )
	{
		EmitError( SPEW_GC, "%s\n", vecErrors[nError].Get() );
	}

	static const char *pchMaxIDQuery = "SELECT MAX( ID ) FROM "
		"( select max(ID) AS ID FROM Item UNION SELECT MAX(ID) AS ID FROM ForeignItem ) as tbl";

	CSQLAccess sqlAccess;
	if( !sqlAccess.BYieldingExecuteSingleResult<uint64, uint64>( NULL, pchMaxIDQuery, k_EGCSQLType_int64, &m_ulNextObjID, NULL ) )
	{
		EmitError( SPEW_GC, "Failed to read max item ID" );
		return false;
	}
	m_ulNextObjID++; // our next ID is one past the current max ID

	InitPostSchema();

	return bRet;
}


//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
CEconItem *CEconItemFactory::CreateRandomItem( CGCSharedObjectCache *pUserSOCache, const CItemSelectionCriteria &criteria )
{
	if ( pUserSOCache->GetTypeCache( CEconGameAccount::k_nTypeID, true )->GetCount() < 1 )
		return NULL;

	CEconGameAccount *pGameAccount = (CEconGameAccount *)pUserSOCache->GetTypeCache( CEconGameAccount::k_nTypeID )->GetObject( 0 );
	if ( !pGameAccount )
		return NULL;

	return CreateRandomItem( pGameAccount, criteria );
}


//-----------------------------------------------------------------------------
// Purpose:	Creates an item matching the incoming item selection criteria
// Input:	pItem - Pointer to the item to fill in
//			criteria - The criteria that the generated item must match
// Output:	True if a matching item could be generated, false otherwise
//-----------------------------------------------------------------------------
CEconItem *CEconItemFactory::CreateRandomItem( const CEconGameAccount *pGameAccount, const CItemSelectionCriteria &criteriaParam )
{
	CItemSelectionCriteria criteria = criteriaParam;

	// If the quality is any, roll it now
	if ( criteria.BQualitySet() )
	{ 
		if ( k_unItemQuality_Any == criteria.GetQuality() )
		{
			criteria.SetQuality( RollItemQuality() );
		}
		else if ( NULL == m_schema.GetQualityDefinition( criteria.GetQuality() ) )
		{
			EmitWarning( SPEW_GC, 2, "Item creation request with unknown quality %d\n", criteria.GetQuality() );
			return NULL;
		}
	}

	// Find a matching item
	const CEconItemDefinition *pItemDef = RollItemDefinition( criteria );
	if ( NULL == pItemDef )
		return NULL;

	CEconItem *pItem = new CEconItem();
	pItem->SetDefinitionIndex( pItemDef->GetDefinitionIndex() );

	if ( criteria.BItemLevelSet() )
	{
		// Level came from the request
		pItem->SetItemLevel( criteria.GetItemLevel() );
	}
	else
	{
		// Level defined by the item definition
		pItem->SetItemLevel( RandomInt( pItemDef->GetMinLevel(), pItemDef->GetMaxLevel() ) );
	}

	if ( criteria.BQualitySet() )
	{
		// Quality came from the request
		pItem->SetQuality( criteria.GetQuality() );
	}
	else
	{
		// Quality defined by the item definition
		if ( k_unItemQuality_Any == pItemDef->GetQuality() )
		{
			pItem->SetQuality( RollItemQuality() );
		}
		else if ( NULL == m_schema.GetQualityDefinition( pItemDef->GetQuality() ) )
		{
			AssertMsg2( false, "Unknown quality %d on item definition %d", pItemDef->GetQuality(), pItemDef->GetDefinitionIndex() );
			delete pItem;
			return NULL;
		}
		else
		{
			pItem->SetQuality( pItemDef->GetQuality() );
		}
	}

	pItem->SetInventoryToken( criteria.GetInitialInventory() );
	pItem->SetQuantity( criteria.GetInitialQuantity() );

	// Add any custom attributes we need
	AddStaticAttributesToItem( pGameAccount, pItem );

	pItem->SetItemID( GetNextID() );
	return pItem;
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
CEconItem *CEconItemFactory::CreateSpecificItem( CGCSharedObjectCache *pUserSOCache, uint16 usDefinitionIndex ) 
{
	if ( pUserSOCache->GetTypeCache( CEconGameAccount::k_nTypeID, true )->GetCount() < 1 )
		return NULL;

	CEconGameAccount *pGameAccount = (CEconGameAccount *)pUserSOCache->GetTypeCache( CEconGameAccount::k_nTypeID )->GetObject( 0 );
	if ( !pGameAccount )
		return NULL;

	return CreateSpecificItem( pGameAccount, usDefinitionIndex );
}

//-----------------------------------------------------------------------------
// Purpose:	Creates an item based on a specific item definition index
// Input:	pItem - Pointer to the item to fill in
//			unDefinitionIndex - The definition index of the item to create
// Output:	True if a matching item could be generated, false otherwise
//-----------------------------------------------------------------------------
CEconItem *CEconItemFactory::CreateSpecificItem( const CEconGameAccount *pGameAccount, uint16 usDefinitionIndex ) 
{
	// Find the matching index
	const CEconItemDefinition *pItemDef = m_schema.GetItemDefinition( usDefinitionIndex );
	if ( NULL == pItemDef )
		return NULL;

	if ( pItemDef->BRandomProxy() )
	{
		return CreateRandomItem( pGameAccount, *pItemDef->PProxyCriteria() );
	}

	CEconItem *pItem = new CEconItem();
	pItem->SetDefinitionIndex( usDefinitionIndex );
	pItem->SetAccountID( pGameAccount->Obj().m_unAccountID );

	// Set the item level and quality from the item definition
	pItem->SetItemLevel( pItemDef->RollItemLevel() );

	if ( k_unItemQuality_Any == pItemDef->GetQuality() )
	{
		pItem->SetQuality( RollItemQuality() );
	}
	else if ( NULL == m_schema.GetQualityDefinition( pItemDef->GetQuality() ) )
	{
		AssertMsg2( false, "Unknown quality %d on item definition %d", pItemDef->GetQuality(), pItemDef->GetDefinitionIndex() );
		delete pItem;
		return NULL;
	}
	else
	{
		pItem->SetQuality( pItemDef->GetQuality() );
	}

	// Add any custom attributes we need
	AddStaticAttributesToItem( pGameAccount, pItem );

	pItem->SetItemID( GetNextID() );
	pItem->SetQuantity( max( 1, pItemDef->GetDefaultDropQuantity() ) );

	return pItem;
}


//-----------------------------------------------------------------------------
// Purpose:	Chooses a random item quality
// Output:	The randomly chosen quality
//-----------------------------------------------------------------------------
int32 CEconItemFactory::RollItemQuality( ) const
{
	uint32 unChoice = RandomInt( 0, m_schema.GetSumQualityWeights() - 1 );
	uint32 unCur = 0;

	FOR_EACH_MAP_FAST( m_schema.GetQualityDefinitionMap(), i )
	{
		unCur += m_schema.GetQualityDefinitionMap()[i].GetWeight();
		if ( unChoice < unCur )
			return m_schema.GetQualityDefinitionMap().Key( i );
	}

	AssertMsg( false, "No quality chosen in RollItemQuality" );
	return 0;
}


//-----------------------------------------------------------------------------
// Purpose:	Randomly chooses an item definition that matches the criteria
// Input:	sCriteria - The criteria that the generated item must match
// Output:	The chosen item definition, or NULL if no item could be selected
//-----------------------------------------------------------------------------
CEconItemDefinition *CEconItemFactory::RollItemDefinition( const CItemSelectionCriteria &criteria )
{
	// Determine which item templates match the criteria
	CUtlVector<int> vecMatches;
	const CEconItemSchema::ItemDefinitionMap_t &mapDefs = m_schema.GetItemDefinitionMap();

	FOR_EACH_MAP_FAST( mapDefs, i )
	{
		if ( criteria.BEvaluate( mapDefs[i], m_schema ) )
		{
			vecMatches.AddToTail( mapDefs.Key( i ) );
		}
	}

	if ( 0 == vecMatches.Count() )
		return NULL;

	// Choose a random match
	int iIndex = RandomInt( 0, vecMatches.Count() - 1 );
	return m_schema.GetItemDefinition( vecMatches[iIndex] );
}


//-----------------------------------------------------------------------------
// Purpose:	Generate the number of custom attributes that should apply to an
//			item being generated
// Input:	eQuality	- The quality (rarity) of the item
//			iItemLevel	- The level of the item
// Output:	The number of custom attributes the item should have
//-----------------------------------------------------------------------------
uint32 CEconItemFactory::RollNumCustomAttributes( int32 nQuality, uint32 unItemLevel ) const
{
	const CEconItemQualityDefinition *pQuality = m_schema.GetQualityDefinition( nQuality );

	AssertMsg1( NULL != pQuality, "UnknownQuality %d passed to RollNumCustomAttributes()", nQuality );
	if ( NULL == pQuality )
		return 0;

	// Start with the minimum
	uint32 unAttributes = pQuality->GetMinAttributes();

	// A <= 0 value would cause an infinite loop. Should be checked in the WebUI
	Assert( pQuality->GetLevelsPerAttrRoll() > 0 );
	if ( pQuality->GetLevelsPerAttrRoll() <= 0 )
		return 0;

	uint32 unCurLevel = m_schema.GetMinLevel();

	// Random 0-1 per iLevelsPerChance
	while ( unCurLevel > unItemLevel )
	{
		unAttributes += RandomInt( 0, 1 );
		unCurLevel += pQuality->GetLevelsPerAttrRoll();
	}

	// Clamp to max
	unAttributes = clamp( unAttributes, pQuality->GetMinAttributes(), pQuality->GetMaxAttributes() );

	return unAttributes;
}

//-----------------------------------------------------------------------------
// Purpose:	Generates attributes that the item definition insists it always has, but must be generated by the GC
// Input:	
//-----------------------------------------------------------------------------
void CEconItemFactory::AddStaticAttributesToItem( const CEconGameAccount *pGameAccount, CEconItem *pItem )
{
	const CEconItemDefinition *pDef = m_schema.GetItemDefinition( pItem->GetDefinitionIndex() );
	if ( !pDef )
		return;

	const CUtlVector<static_attrib_t> &vecStaticAttribs = pDef->GetStaticAttributes();

	// Only generate attributes that force the GC to generate them (so they vary per item created)
	FOR_EACH_VEC( vecStaticAttribs, i )
	{
		if ( vecStaticAttribs[i].bForceGCToGenerate )
		{
			float flValue = vecStaticAttribs[i].flValue;

			if ( vecStaticAttribs[i].m_pszCustomLogic )
			{
				*(uint32 *)&flValue = RunAttribCustomValueGenerator( pGameAccount, flValue, vecStaticAttribs[i].m_pszCustomLogic );
			}

			pItem->AddCustomAttribute( vecStaticAttribs[i].iDefIndex, flValue );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
uint32 CEconItemFactory::RunAttribCustomValueGenerator( const CEconGameAccount *pGameAccount, float flBaseValue, const char *pszCustomGen ) const
{
	// If we hit this on the GC because that means we're pushing content in the schema that's out of sync with the
	// code.
	EmitWarning( SPEW_GC, 2, "Cannot run non-existent custom attribute logic: %s\n", pszCustomGen );
	return 0;
}

//-----------------------------------------------------------------------------
// Purpose:	Constructor
//-----------------------------------------------------------------------------
CTFEconItemFactory::CTFEconItemFactory( )
{
	SetDefLessFunc( m_mapAttribEffectTypes );
	SetDefLessFunc( m_mapAttribScores );
	SetDefLessFunc( m_mapAttribClassMatches );
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
void CTFEconItemFactory::InitPostSchema( void )
{
	// Parse our attribute definitions to pull out some data we want
	FOR_EACH_MAP_FAST( m_schema.GetAttributeDefinitionMap(), i )
	{
		int iIndex = m_schema.GetAttributeDefinitionMap().Key( i );
		CEconItemAttributeDefinition *pAttrDef = m_schema.GetAttributeDefinition( iIndex );

		m_mapAttribEffectTypes.Insert( iIndex, pAttrDef->GetEffectType() );
		m_mapAttribScores.Insert( iIndex, pAttrDef->GetScore() );
		m_mapAttribClassMatches.Insert( iIndex, pAttrDef->GetAttribRandomClassMatch() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Attribute sorting function. Used to sort attributes by their scores.
//-----------------------------------------------------------------------------
CUtlMap< int, int > *g_pMapAttribScores = NULL;
int CTFEconItemFactory::AttributeScoreListLess( const int *pLhs, const int *pRhs )
{
	int iIndexLHS = g_pMapAttribScores->Find( *pLhs );
	int iIndexRHS = g_pMapAttribScores->Find( *pRhs );
	Assert( iIndexLHS != g_pMapAttribScores->InvalidIndex() && iIndexRHS != g_pMapAttribScores->InvalidIndex() );
	return ( g_pMapAttribScores->Element(iIndexRHS) - g_pMapAttribScores->Element(iIndexLHS) );
};

//-----------------------------------------------------------------------------
// Purpose:	We're generating an attribute that wants custom logic to determine
//			its value. Find the logic and run it.
//-----------------------------------------------------------------------------
uint32 CTFEconItemFactory::RunAttribCustomValueGenerator( const CEconGameAccount *pGameAccount, float flBaseValue, const char *pszCustomGen ) const
{
	Assert( pGameAccount );

	if ( Q_stricmp( pszCustomGen, "employee_number" ) == 0 )
		return pGameAccount->Obj().m_rtime32FirstPlayed;

	if ( Q_stricmp( pszCustomGen, "date" ) == 0 )
		return CRTime::RTime32TimeCur();

	if ( Q_stricmp( pszCustomGen, "gifts_given_out" ) == 0 )
		return pGameAccount->Obj().m_unNumGiftsGiven;

	if ( Q_stricmp( pszCustomGen, "expiration_period_hours_from_now" ) == 0 )
		return CRTime::RTime32DateAdd( CRTime::RTime32TimeCur(), flBaseValue, k_ETimeUnitHour );

	return CEconItemFactory::RunAttribCustomValueGenerator( pGameAccount, flBaseValue, pszCustomGen );
}

//-----------------------------------------------------------------------------
// Purpose:	Creates an item matching the incoming item selection criteria
// Input:	pItem - Pointer to the item to fill in
//			criteria - The criteria that the generated item must match
// Output:	True if a matching item could be generated, false otherwise
//-----------------------------------------------------------------------------
CEconItem *CTFEconItemFactory::CreateRandomItem( const CEconGameAccount *pGameAccount, const CItemSelectionCriteria &criteriaParam )
{
	CItemSelectionCriteria criteria = criteriaParam;
	uint32 iLevel;

	// TF2 rolls for item level first, then sets quality based on it.
	if ( criteria.BItemLevelSet() )
	{
		// Level came from the request
		iLevel = criteria.GetItemLevel();
	}
	else
	{
		iLevel = RollItemLevel();
	}

	if ( criteria.BQualitySet() )
	{
		if ( k_unItemQuality_Any != criteria.GetQuality() )
		{ 
			// We've got a non-Any quality specified by the generation request, so we'll obey that.
			if ( NULL == m_schema.GetQualityDefinition( criteria.GetQuality() ) )
			{
				EmitWarning( SPEW_GC, 2, "Item creation request with unknown quality %d\n", criteria.GetQuality() );
				return NULL;
			}
		}
		else 
		{
			// The criteria specified Any quality. So we set the quality based on the item level.
			criteria.SetQuality( GetItemQualityFromLevel( iLevel ) );
		}
	}

	// Find a matching item
	const CEconItemDefinition *pItemDef = RollItemDefinition( criteria );
	if ( NULL == pItemDef )
		return NULL;

	CEconItem *pItem = new CEconItem();
	pItem->SetItemLevel( iLevel );
	pItem->SetDefinitionIndex( pItemDef->GetDefinitionIndex() );

	if ( criteria.BQualitySet() )
	{
		// Quality came from the request, or from GetItemQualityFromLevel() above.
		pItem->SetQuality( criteria.GetQuality() );
	}
	else
	{
		// Quality defined by the item definition
		if ( k_unItemQuality_Any == pItemDef->GetQuality() )
		{
			pItem->SetQuality( GetItemQualityFromLevel( pItem->GetItemLevel() ) );
		}
		else if ( NULL == m_schema.GetQualityDefinition( pItemDef->GetQuality() ) )
		{
			AssertMsg2( false, "Unknown quality %d on item definition %d", pItemDef->GetQuality(), pItemDef->GetDefinitionIndex());
			delete pItem;
			return NULL;
		}
		else
		{
			pItem->SetQuality( pItemDef->GetQuality() );
		}
	}

	// If the quality requires explicit matching, we use its item level explicitly
	const CEconItemQualityDefinition *pQuality = m_schema.GetQualityDefinition( pItem->GetQuality() );
	// HACK: External TF doesn't have quality definition yet, so if the schema quality is unique, we know it shouldn't have random levels
	if ( pQuality && (pQuality->GetRequiresExplicitMatches() || pQuality->GetDBValue() == 3 ) )
	{
		pItem->SetItemLevel( RandomInt( pItemDef->GetMinLevel(), pItemDef->GetMaxLevel() ) );
	}

	pItem->SetInventoryToken( criteria.GetInitialInventory() );
	pItem->SetQuantity( criteria.GetInitialQuantity() );

	// Add any custom attributes we need
	AddStaticAttributesToItem( pGameAccount, pItem );

	pItem->SetItemID( GetNextID() );
	return pItem;
}

//-----------------------------------------------------------------------------
// Purpose:	Roll a random level for this item
// Input:	
//-----------------------------------------------------------------------------
uint32 CTFEconItemFactory::RollItemLevel( ) const
{
	if ( GGCHost()->GetUniverse() != k_EUniversePublic )
	{
		// Hack rarities for beta
		float flRnd = RandomFloat();
		if ( flRnd < 0.4 )
			return RandomInt( 1, 10 );
		if ( flRnd < 0.6 )
			return RandomInt( 11, 20 );
		if ( flRnd < 0.75 )
			return RandomInt( 21, 30 );
		if ( flRnd < 0.9 )
			return RandomInt( 31, 40 );
		return RandomInt( 41, 50 );
	}

	return RandomInt( m_schema.GetMinLevel(), m_schema.GetMaxLevel() );
}

//-----------------------------------------------------------------------------
// Purpose:	Returns a quality that has a definition with min/max level around the item's level
// Input:	
//-----------------------------------------------------------------------------
int32 CTFEconItemFactory::GetItemQualityFromLevel( uint32 iLevel )
{
	// Set the level of the item from the quality
	FOR_EACH_MAP_FAST( m_schema.GetQualityDefinitionMap(), i )
	{
		// Ignore quality levels with unset min/max levels
		if ( m_schema.GetQualityDefinitionMap()[i].GetMinLevel() == 0 && m_schema.GetQualityDefinitionMap()[i].GetMaxLevel() == 0 )
			continue;

		if ( m_schema.GetQualityDefinitionMap()[i].GetMinLevel() <= iLevel && m_schema.GetQualityDefinitionMap()[i].GetMaxLevel() >= iLevel )
			return m_schema.GetQualityDefinitionMap().Key( i );
	}

	AssertMsg( false, "No quality chosen in GetItemQualityFromLevel()" );
	return 0;
}
