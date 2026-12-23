//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "gamestringpool.h"
#include "persistent_items.h"
#include "persistent_item_system.h"

// For localization
#include "tier3/tier3.h"
#include "vgui/ILocalize.h"

#if defined(CLIENT_DLL) || defined(GAME_DLL)
#include "isaverestore.h"
#include "dt_utlvector_send.h"
#include "dt_utlvector_recv.h"
#endif

#include "vprof.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Container for an attribute affix data
struct affixpos_t
{
	affixpos_t()
	{
		iPos = 0;
		pszText = NULL;
		szText[0] = '\0';
	}

	wchar_t *pszText;
	wchar_t szText[512];
	int iPos;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
char *g_szQualityStrings[AE_MAX_TYPES] =
{
	"Normal",
	"Common",
	"Rare",
	"Unique",
};
entityquality_t GetItemQualityFromString( const char *sQuality )
{
	for ( int i = 0; i < AE_MAX_TYPES; i++ )
	{
		if ( !Q_strnicmp( sQuality, g_szQualityStrings[i], 16 ) )
			return (entityquality_t)i;
	}

	return AE_NORMAL;
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
// Networking tables for attributes
BEGIN_NETWORK_TABLE_NOBASE( CScriptCreatedAttribute, DT_ScriptCreatedAttribute )
#ifndef CLIENT_DLL
	SendPropInt( SENDINFO(m_iAttributeDefinitionIndex), -1, SPROP_UNSIGNED ),
	SendPropFloat( SENDINFO(m_flValue), 0, SPROP_NOSCALE ),
#else
	RecvPropInt( RECVINFO(m_iAttributeDefinitionIndex) ),
	RecvPropFloat( RECVINFO(m_flValue) ),
#endif
END_NETWORK_TABLE()
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CScriptCreatedAttribute::CScriptCreatedAttribute( void )
{
	m_iAttributeDefinitionIndex = 0;
	m_flValue = 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CScriptCreatedAttribute::CScriptCreatedAttribute( int iAttributeIndex )
{
	m_iAttributeDefinitionIndex = iAttributeIndex;

	// Calculate a random value
	attribute_scriptfile_data *pData = GetStaticData();
	m_flValue = ClampToMsec( RandomFloat( pData->m_flMinValue, pData->m_flMaxValue ) );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
attribute_scriptfile_data *CScriptCreatedAttribute::GetStaticData( void ) 
{ 
	return ItemSystem()->GetStaticDataForAttribute( m_iAttributeDefinitionIndex ); 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CScriptCreatedAttribute::UpdateDescription( void )
{
#ifndef _LINUX
	Assert( !GetStaticData()->m_bHidden );
	attribute_scriptfile_data *pData = GetStaticData();

	wchar_t wzValue[10];
	switch ( pData->m_iDescriptionFormat )
	{
	case ATTDESCFORM_VALUE_IS_PERCENTAGE:
		_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%.0f", ((m_flValue*100)-100.0) );
		break;

	case ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE:
		if ( m_flValue > 1.0 )
		{
			_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%.0f", ((m_flValue*100)-100.0) );
		}
		else if ( m_flValue < 1.0 )
		{
			_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%.0f", ((1.0-m_flValue)*100) );
		}
		break;

	case ATTDESCFORM_VALUE_IS_OR:
	case ATTDESCFORM_VALUE_IS_ADDITIVE:
		_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%.0f", m_flValue.Get() );
		break;

	case ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE:
		_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%.0f", (m_flValue*100) );
		break;

	default:
		// Unknown value format. 
		Assert( 0 );
		_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%.0f", m_flValue );
		break;
	}

	g_pVGuiLocalize->ConstructString( m_wszDescription,sizeof( m_wszDescription ), g_pVGuiLocalize->Find(pData->m_pszDescriptionString), 1, wzValue );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Get at the details of how to affix this attribute to the item name
//-----------------------------------------------------------------------------
int	CScriptCreatedAttribute::GetAffixPosition( void )
{
	attribute_scriptfile_data *pData = GetStaticData();
	return pData->m_iAffixPosition;
}

//-----------------------------------------------------------------------------
// Purpose: Get at the details of how to affix this attribute to the item name
//-----------------------------------------------------------------------------
const char *CScriptCreatedAttribute::GetAffixText( void )
{
	attribute_scriptfile_data *pData = GetStaticData();
	return pData->m_pszAffixText;
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
int CScriptCreatedAttribute::Save( ISave &save )
{
	save.WriteInt( &m_iAttributeDefinitionIndex.Get() );
	save.WriteFloat( &m_flValue.Get() );
	return true;
}

int CScriptCreatedAttribute::Restore( IRestore &restore )
{
	// loops through the data description list, restoring each data desc block in order
	m_iAttributeDefinitionIndex = restore.ReadInt();
	return restore.ReadFloat( &m_flValue.GetForModify() );
}
#endif

//===========================================================================================================================
// SCRIPT CREATED ITEMS
//===========================================================================================================================
#if defined(CLIENT_DLL) || defined(GAME_DLL)
BEGIN_NETWORK_TABLE_NOBASE( CScriptCreatedItem, DT_ScriptCreatedItem )
#if !defined( CLIENT_DLL )
	SendPropInt( SENDINFO( m_iItemDefinitionIndex ), 10, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iEntityLevel ), 8 ),
	SendPropInt( SENDINFO( m_iGlobalIndex ), 64, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iEntityQuality ), 4 ),
	SendPropUtlVectorDataTable( m_Attributes, MAX_ATTRIBUTES_PER_ITEM, DT_ScriptCreatedAttribute ),
	SendPropBool( SENDINFO( m_bInitialized ) ),
#else
	RecvPropInt( RECVINFO( m_iItemDefinitionIndex ) ),
	RecvPropInt( RECVINFO( m_iEntityLevel ) ),
	RecvPropInt( RECVINFO( m_iGlobalIndex ) ),
	RecvPropInt( RECVINFO( m_iEntityQuality ) ),
	RecvPropUtlVectorDataTable( m_Attributes, MAX_ATTRIBUTES_PER_ITEM, DT_ScriptCreatedAttribute ),
	RecvPropBool( RECVINFO( m_bInitialized ) ),
#endif // CLIENT_DLL
END_NETWORK_TABLE()

BEGIN_DATADESC_NO_BASE( CScriptCreatedItem )
	DEFINE_FIELD( m_iItemDefinitionIndex, FIELD_INTEGER ),
	DEFINE_FIELD( m_iEntityQuality, FIELD_INTEGER ),
	DEFINE_FIELD( m_iEntityLevel, FIELD_INTEGER ),
	DEFINE_FIELD( m_iGlobalIndex, FIELD_INTEGER ),
	//	DEFINE_FIELD( m_wszItemName, FIELD_STRING ),		Regenerated post-save
	//	DEFINE_FIELD( m_szItemName, FIELD_STRING ),		Regenerated post-save
	//	DEFINE_FIELD( m_szAttributeDescription, FIELD_STRING ),		Regenerated post-save
	//  m_Attributes			// Custom handling in Save()/Restore()
	DEFINE_FIELD( m_bInitialized, FIELD_BOOLEAN ),
END_DATADESC()
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CScriptCreatedItem::CScriptCreatedItem( void )
{
	m_iItemDefinitionIndex = 0;
	m_iEntityQuality = AE_UNDEFINED;
	m_iEntityLevel = 0;
	m_iGlobalIndex = 0;
	m_wszItemName[0] = '\0';
	m_szItemName[0] = '\0';
	m_szAttributeDescription[0] = '\0';
	m_iInventoryPosition = 0;
	m_bInitialized = false;
	m_Attributes.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CScriptCreatedItem::~CScriptCreatedItem( void )
{
	DestroyAllAttributes();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CScriptCreatedItem::CScriptCreatedItem( const CScriptCreatedItem &src )
{
	*this = src;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CScriptCreatedItem::Init( int iDefIndex, int iQuality, int iLevel, bool bGenerateAttributes )
{
	m_Attributes.Purge();

	m_iItemDefinitionIndex = iDefIndex;
	item_scriptfile_data *pData = GetStaticData();
	if ( !pData )
	{
		// We've got an item that we don't have static data for.
		return;
	}

	m_iGlobalIndex = 0;
	m_bInitialized = true;

	if ( iQuality == AE_USE_SCRIPT_VALUE )
	{
		m_iEntityQuality = pData->m_itemQuality;
	}
	else
	{
		m_iEntityQuality = iQuality;
	}

	if ( iLevel == AE_USE_SCRIPT_VALUE )
	{
		m_iEntityLevel = RandomInt( pData->m_iMinItemLevel, pData->m_iMaxItemLevel );
	}
	else
	{
		m_iEntityLevel = iLevel;
	}

	if ( bGenerateAttributes )
	{
		// This also calls UpdateDescription() for us.
		GenerateAttributes();
	}
	else
	{
		UpdateDescription();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CScriptCreatedItem&	CScriptCreatedItem::operator=( const CScriptCreatedItem& src )
{
	VPROF("CScriptCreatedItem::operator=()");
	m_iItemDefinitionIndex = src.m_iItemDefinitionIndex;
	m_iEntityQuality = src.m_iEntityQuality;
	m_iEntityLevel = src.m_iEntityLevel;
	m_iGlobalIndex = src.m_iGlobalIndex;
	m_iInventoryPosition = src.m_iInventoryPosition;
	m_bInitialized = src.m_bInitialized;

	DestroyAllAttributes();
	for ( int i = 0; i < src.m_Attributes.Count(); i++ )
	{
		m_Attributes.AddToTail( src.m_Attributes[i] );
	}

	UpdateDescription();
	return *this;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
item_scriptfile_data *CScriptCreatedItem::GetStaticData( void ) 
{ 
	item_scriptfile_data *pRet = ItemSystem()->GetStaticDataForItem( m_iItemDefinitionIndex ); 
	Assert(pRet);
	return pRet;
}

//-----------------------------------------------------------------------------
// Purpose: Generate attributes on this item
//-----------------------------------------------------------------------------
void CScriptCreatedItem::GenerateAttributes( void )
{
	m_Attributes.Purge();

	KeyValues *pKVData = GetStaticData()->pKVItem;
	if ( !pKVData )
		return;

	// Generate any specific attributes specified in the keyvalues data (for uniques, etc)
	KeyValues *pKVAttribKey = pKVData->FindKey( "attributes" );
	if ( pKVAttribKey )
	{
		KeyValues *pKVKey = pKVAttribKey->GetFirstSubKey();
		while ( pKVKey )
		{
			// Create the attribute & add it to the item
			CScriptCreatedAttribute *pAttribute = ItemSystem()->GenerateAttribute( pKVKey );
			if ( pAttribute )
			{
				AddAttribute( pAttribute );
				delete pAttribute;
			}

			pKVKey = pKVKey->GetNextKey();
		}
	}

	randomattributecriteria_t pRandomCriteria;
	pRandomCriteria.entityType = (entityquality_t)m_iEntityQuality.Get();
	pRandomCriteria.iAttributeLevel = m_iEntityLevel;
	pRandomCriteria.pItem = this;

	// Determine number of random attributes
	int iAttributes = ItemSystem()->GenerateNumRandomAttributes( &pRandomCriteria );

	if ( iAttributes )
	{
		KeyValues *pKVAllowedAttributes = pKVData->FindKey( "allowed_attributes" );	

		// Now generate the random attributes
		for ( int i = 0; i < iAttributes; i++ )
		{
			CScriptCreatedAttribute *pAttribute = ItemSystem()->GenerateRandomAttribute( &pRandomCriteria, pKVAllowedAttributes );
			if ( pAttribute )
			{
				AddAttribute( pAttribute );
			}
		}
	}

	UpdateDescription();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CScriptCreatedItem::UpdateDescription( void )
{
#ifndef _LINUX
	BuildItemName();
	BuildAttributeDescription();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CScriptCreatedItem::BuildItemName( void )
{
#ifndef _LINUX
	memset( m_wszItemName, 0, sizeof(m_wszItemName) );
	memset( m_szItemName, 0, sizeof(m_szItemName) );

	// TODO: Rare items. They have too many attributes to build names out of.
	//if ( GetItemQuality() == AE_RARE )
	//return;

	item_scriptfile_data *pData = GetStaticData();

	// Start with the base name
	CUtlVector<affixpos_t>	aItemStrings;
	aItemStrings.AddToTail();
	if ( pData->m_pszItemBaseName )
	{
		aItemStrings[0].pszText = g_pVGuiLocalize->Find( pData->m_pszItemBaseName );
		if ( !aItemStrings[0].pszText )
		{
			// Couldn't localize it, just use it raw
			g_pVGuiLocalize->ConvertANSIToUnicode( pData->m_pszItemBaseName, aItemStrings[0].szText, sizeof(aItemStrings[0].szText) );
		}
	}
	else
	{
		Q_wcsncpy( aItemStrings[0].szText, L"NamelessItem", sizeof( aItemStrings[0].szText ) );
	}

	// Don't do anything with uniques, they have their name in the script files
	if ( GetItemQuality() != AE_UNIQUE )
	{
		// Loop through attributes and affix them in the right position
		int iAttribs = GetNumAttributes();
		for ( int i = 0; i < iAttribs; i++ )
		{
			CScriptCreatedAttribute *pAttribute = GetAttribute(i);

			bool bInserted = false;
			int iIdx = -1;
			int iAffixPos = pAttribute->GetAffixPosition();

			// Find the right place in the name
			for ( int pos = 0; pos < aItemStrings.Count(); pos++ )
			{
				// Shouldn't have multiple affixes with the same position on a single item
				//Assert( iAffixPos != aItemStrings[pos].iPos );
				if ( iAffixPos <= aItemStrings[pos].iPos )
				{
					iIdx = aItemStrings.InsertBefore( pos );
					bInserted = true;
					break;
				}
			}

			if ( !bInserted )
			{
				// Didn't find a spot. Must come after.
				iIdx = aItemStrings.AddToTail();
			}

			Assert( iIdx != -1 && iIdx < aItemStrings.Count() );
			aItemStrings[iIdx].iPos = iAffixPos;

			const char *pszAffix = pAttribute->GetAffixText();
			aItemStrings[iIdx].pszText = g_pVGuiLocalize->Find( pszAffix );
			if ( !aItemStrings[iIdx].pszText )
			{
				// Couldn't localize it, just use it raw
				g_pVGuiLocalize->ConvertANSIToUnicode( pszAffix, aItemStrings[iIdx].szText, sizeof(aItemStrings[iIdx].szText) );
			}
		}

		// If we added a suffix, we need to insert the "of the".
		if ( iAttribs )
		{
			if ( aItemStrings[ aItemStrings.Count()-1 ].iPos > 0 )
			{
				for ( int pos = 0; pos < aItemStrings.Count(); pos++ )
				{
					if ( aItemStrings[pos].iPos > 0 )
					{
						affixpos_t newAffix;
						newAffix.pszText = g_pVGuiLocalize->Find( "#of" );
						aItemStrings.InsertBefore( pos, newAffix );
						break;
					}
				}
			}
		}
	}

	// Now copy the strings into the name
	for ( int i = 0; i < aItemStrings.Count(); i++ )
	{
		if ( i > 0 )
		{
			Q_wcsncat( m_wszItemName, L" ", sizeof(m_wszItemName) );
		}

		if ( aItemStrings[i].pszText )
		{
			Q_wcsncat( m_wszItemName, aItemStrings[i].pszText, sizeof(m_wszItemName)-1 );
		}
		else
		{
			Q_wcsncat( m_wszItemName, aItemStrings[i].szText, sizeof(m_wszItemName)-1 );
		}
	}

	// Store the ascii as well.
	g_pVGuiLocalize->ConvertUnicodeToANSI( m_wszItemName, m_szItemName, sizeof(m_szItemName) );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CScriptCreatedItem::BuildAttributeDescription( void )
{
#ifndef _LINUX
	memset( m_szAttributeDescription, 0, sizeof(m_szAttributeDescription) );

	// Start with a single line for the item name & type
	wchar_t wzLevel[10];
	_snwprintf( wzLevel, ARRAYSIZE( wzLevel ), L"%d", GetItemLevel() );
	wchar_t *pTypename = g_pVGuiLocalize->Find( GetStaticData()->m_pszItemTypeName );
	if ( pTypename )
	{
		g_pVGuiLocalize->ConstructString( m_szAttributeDescription, sizeof( m_szAttributeDescription ), g_pVGuiLocalize->Find("ItemTypeDesc"), 2, wzLevel, pTypename );
	}

	int iAttribs = GetNumAttributes();
	if ( !iAttribs )
		return;

	// Append each attribute's description
	for ( int i = 0; i < iAttribs; i++ )
	{
		Q_wcsncat( m_szAttributeDescription, L"\n", sizeof(m_szAttributeDescription) );

		CScriptCreatedAttribute *pAttribute = GetAttribute(i);

		// Don't include hidden attributes in the description
		if ( pAttribute->GetStaticData()->m_bHidden )
			continue;

		pAttribute->UpdateDescription();
		Q_wcsncat( m_szAttributeDescription, pAttribute->GetDescription(), sizeof(m_szAttributeDescription)-1 );
	}
#endif
}

void CScriptCreatedItem::SetItemName( const wchar_t *wszItemName )
{
	Q_wcsncpy( m_wszItemName, wszItemName, sizeof( m_wszItemName ) );
	g_pVGuiLocalize->ConvertUnicodeToANSI( m_wszItemName, m_szItemName, sizeof( m_szItemName ) );
}

void CScriptCreatedItem::SetItemName( const char *szItemName )
{
	Q_strcpy( m_szItemName, szItemName );

	wchar_t *pLocalizedText = g_pVGuiLocalize->Find( m_szItemName );

	if ( !pLocalizedText )
	{
		g_pVGuiLocalize->ConvertANSIToUnicode( m_szItemName, m_wszItemName, sizeof( m_wszItemName ) );
	}
	else
	{
		Q_wcsncpy( m_wszItemName, pLocalizedText, sizeof( m_wszItemName ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return the model to use for model panels containing this item
//-----------------------------------------------------------------------------
const char *CScriptCreatedItem::GetInventoryModel( void )
{
	return GetStaticData()->m_pszInventoryModel;
}

//-----------------------------------------------------------------------------
// Purpose: Return the model to use when displaying this model on the player character model, if any
//-----------------------------------------------------------------------------
const char *CScriptCreatedItem::GetPlayerDisplayModel( void )
{
	return GetStaticData()->m_pszPlayerDisplayModel;
}

//-----------------------------------------------------------------------------
// Purpose: Return the load-out slot that this item must be placed into
//-----------------------------------------------------------------------------
int CScriptCreatedItem::GetLoadoutSlot( void )
{
	return GetStaticData()->m_iLoadoutSlot;
}

//-----------------------------------------------------------------------------
// Purpose: Return the load-out slot that this item must be placed into
//-----------------------------------------------------------------------------
int CScriptCreatedItem::GetAnimationSlot( void )
{
	return GetStaticData()->m_iAnimationSlot;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CScriptCreatedItem::DestroyAllAttributes( void )
{
	if ( m_Attributes.Count() )
	{
		m_Attributes.Purge();
		NetworkStateChanged();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CScriptCreatedItem::AddAttribute( CScriptCreatedAttribute *pAttribute )
{
	int iIdx = m_Attributes.AddToTail();
	m_Attributes[iIdx] = *pAttribute;
	NetworkStateChanged();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CScriptCreatedItem::GetAppliedAttributeValue( float flValue, const char *pszAttribHook )
{
	string_t iszAttribHook = AllocPooledString(pszAttribHook);

	// Apply all the attributes within this manager
	int iAttributes = GetNumAttributes();
	for ( int i = 0; i < iAttributes; i++ )
	{
		CScriptCreatedAttribute *pAttribute = GetAttribute(i);
		attribute_scriptfile_data *pData = pAttribute->GetStaticData();

		// The first time we try to compare to an attribute, we alloc this for faster future lookup
		if ( pData->m_iszAttributeClass == NULL_STRING && pData->m_pszAttributeClass )
		{
			pData->m_iszAttributeClass = AllocPooledString( pData->m_pszAttributeClass );
		}

		if ( pData->m_iszAttributeClass == iszAttribHook )
		{
			switch ( pData->m_iDescriptionFormat )
			{
			case ATTDESCFORM_VALUE_IS_PERCENTAGE:
			case ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE:
				{
					flValue *= pAttribute->GetValue();
				}
				break;

			case ATTDESCFORM_VALUE_IS_ADDITIVE:
			case ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE:
				{
					flValue += pAttribute->GetValue();
				}
				break;

			case ATTDESCFORM_VALUE_IS_OR:
				{
					int iTmp = flValue;
					iTmp |= (int)pAttribute->GetValue();
					flValue = iTmp;
				}
				break;

			default:
				// Unknown value format. 
				Assert( 0 );
				break;
			}
		}
	}

	return flValue;
}

//-----------------------------------------------------------------------------
// Purpose: Returns the attribute matching the specified class, carried by this entity, if it exists.
//-----------------------------------------------------------------------------
CScriptCreatedAttribute *CScriptCreatedItem::GetAttributeByClass( const char *szAttribClass )
{
	int iAttributes = m_Attributes.Count();
	for ( int i = 0; i < iAttributes; i++ )
	{
		if ( !strcmp( m_Attributes[i].GetStaticData()->m_pszAttributeClass, szAttribClass ) )
			return &m_Attributes[i];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Utility function to convert datafile strings to ints.
//-----------------------------------------------------------------------------
int StringFieldToInt( const char *szValue, const char **pValueStrings, int iNumStrings )
{
	if ( !szValue || !szValue[0] )
		return -1;

	for ( int i = 0; i < iNumStrings; i++ )
	{
		if ( FStrEq(szValue, pValueStrings[i]) )
			return i;
	}

	Assert(0);
	return -1;
}

