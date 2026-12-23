//=========== Copyright © Valve Corporation, All rights reserved. ============//
//
//
//
//===========================================================================//
#include "cbase.h"
#include "dota_dicts.h"
#include "gamestringpool.h"

// DOTA dictionary singleton.
static CDotaDictManager s_DotaDictMgr;
CDotaDictManager *DotaDictMgr()
{
	return &s_DotaDictMgr;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &lhs - 
//			&rhs - 
// Output : Returns true on success, false on failure
//-----------------------------------------------------------------------------
bool DotaDictSymbolLessFunc( const CUtlSymbolLarge &lhs, const CUtlSymbolLarge &rhs )	
{ 
	// Compare the hashes.
	if ( lhs == rhs )
	{
		return V_stricmp( lhs.String(), rhs.String() ) < 0;
	}
	else
	{
		return lhs < rhs;
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : const char
//-----------------------------------------------------------------------------
void DotaDictEntry_t::GetPrintableValue( char *pszValue, int nMaxLength )
{
	// Set as empty.
	*pszValue = '\0';

	// Is our entity still valid?
	CBaseEntity *pEntity = m_hEntity.Get();
	if ( !pEntity )
		return;

	// Hold the temporary value.
	void const *pData = ( void const* )( ( char* )pEntity + m_nFieldOffset );

	// Print the data...
	switch( m_FieldType )
	{
	case FIELD_FLOAT:
		{
			float flValue = *( ( float* )pData );
			V_snprintf( pszValue, nMaxLength, "%4.2f", flValue );
			break;
		}
	case FIELD_INTEGER:
		{
			int nValue = *( ( int* )pData );
			V_snprintf( pszValue, nMaxLength, "%d", nValue );
			break;
		}
	case FIELD_VOID:
	default:
		{
			break;
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void DotaDictEntry_t::Print()
{
	char szTemp[256];
	GetPrintableValue( szTemp, sizeof( szTemp ) );
	Msg( "%s = %s\n", m_symName.String(), szTemp );
}


//=============================================================================
//
// DOTA Dictionary Functions.
//

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
CDotaDict::CDotaDict( CUtlSymbolLarge symName )
{
	m_symDictionaryName = symName;
	m_Dict.SetLessFunc( DotaDictSymbolLessFunc );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
CDotaDict::~CDotaDict()
{
	// Clean-up.
	DestroyAllEntries();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : DotaDictEntry_t
//-----------------------------------------------------------------------------
DotaDictEntry_t *CDotaDict::CreateEntry( CBaseEntity *pEntity, const char *pszVarName, const char *pszEntryName )
{
	// Verify the data.
	if ( !pEntity )
		return NULL;

	// Does this exist in the datamap?
	datamap_t *pDataMap = pEntity->GetDataDescMap();
	if ( !pDataMap )
	{
		DevMsg( 1, "DoTADictMgr: No data map found for entity %s.\n", pEntity->GetClassname() );
		return NULL;
	}

	// Find or create a symbol.	
	CUtlSymbolLarge symName = m_symNameTable.Find( pszEntryName );
	if ( symName == UTL_INVAL_SYMBOL_LARGE )
	{
		// We didn't find the dictionary name, create one.
		symName = m_symNameTable.AddString( pszEntryName );
		if ( symName == UTL_INVAL_SYMBOL_LARGE )
		{
			DevMsg( 1, "DoTADictMgr: Failed to create entry name %s.\n", pszEntryName );
			return NULL;
		}
	}

	// Does this entry already exist?  If so, we are done.
	unsigned short nIndex = m_Dict.Find( symName );
	if ( m_Dict.IsValidIndex( nIndex ) )
		return m_Dict.Element( nIndex );

	// Get the data we need.
	typedescription_t *pDescription = NULL;
	int nFieldCount = pDataMap->dataNumFields;
	for ( int iField = 0; iField < nFieldCount; ++iField )
	{
		if ( FStrEq( pDataMap->dataDesc[iField].fieldName, pszVarName ) )
		{
			pDescription = &pDataMap->dataDesc[iField];
			break;
		}
	}

	// Did we find the field?
	if ( !pDescription )
	{
		DevMsg( 1, "DoTADictMgr: %s(%s) was not found in the data map.\n", pszEntryName, pEntity->GetClassname() );
		return NULL;
	}

	// Create a new entry.
	DotaDictEntry_t *pEntry = new DotaDictEntry_t;
	if ( pEntry )
	{
		pEntry->m_hEntity = pEntity;
		pEntry->m_symName = symName;
		pEntry->m_FieldType = pDescription->fieldType;
		pEntry->m_nFieldOffset = pDescription->fieldOffset;
		pEntry->m_nFieldSize = pDescription->fieldSize;

		// Insert the entry into the dictionary.
		m_Dict.Insert( symName, pEntry );
	}

	return pEntry;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : iszEntryName - 
//-----------------------------------------------------------------------------
void CDotaDict::DestroyEntry( const char *pszEntryName )
{
	// Find or create a symbol.	
	CUtlSymbolLarge symName = m_symNameTable.Find( pszEntryName );
	if ( symName == UTL_INVAL_SYMBOL_LARGE )
	{
		DevMsg( 1, "DoTADictMgr: Failed to find entry name %s in %s.\n", pszEntryName, m_symDictionaryName.String() );
		return;
	}

	// Does this entry exist.
	unsigned short nIndex = m_Dict.Find( symName );
	if ( !m_Dict.IsValidIndex( nIndex ) )
	{
		DevMsg( 1, "DoTADictMgr: Entry %s not found.\n", pszEntryName );
		return;
	}

	// Destroy and entry.
	DotaDictEntry_t *pEntry = m_Dict.Element( nIndex );
	if ( pEntry )
	{
		delete pEntry;
	}

	m_Dict.RemoveAt( nIndex );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDotaDict::DestroyAllEntries()
{
	// Destruct all entries and purge the list.
	int nEntryCount = m_Dict.Count();
	for ( int iEntry = 0; iEntry < nEntryCount; ++iEntry )
	{
		// Destroy and entry.
		DotaDictEntry_t *pEntry = m_Dict.Element( iEntry );
		if ( pEntry )
		{
			delete pEntry;
		}
	}

	m_Dict.Purge();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDotaDict::Dump()
{
	// Print all entries.
	int nEntryCount = m_Dict.Count();
	for ( int iEntry = 0; iEntry < nEntryCount; ++iEntry )
	{
		// Destroy and entry.
		DotaDictEntry_t *pEntry = m_Dict.Element( iEntry );
		if ( pEntry )
		{
			pEntry->Print();
		}
	}
}


//=============================================================================
//
// DOTA Dictionary  Manager Functions.
//

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
CDotaDictManager::CDotaDictManager()
{
	m_DictionaryList.Purge();

	// Set the compare function on the dictionary list.
	m_DictionaryList.SetLessFunc( DotaDictSymbolLessFunc );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
CDotaDictManager::~CDotaDictManager()
{
	// Clean-up.
	DestroyAllDictionaries();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : iszDictionaryName - 
// Output : CUtlDict<DotaDictEntry_t, string_t>*
//-----------------------------------------------------------------------------
CDotaDict *CDotaDictManager::CreateDictionary( const char *pszDictionaryName )
{
	// Find or create a symbol for the dictionary name.
	CUtlSymbolLarge symName = m_symDictionaryNameTable.Find( pszDictionaryName );
	if ( symName == UTL_INVAL_SYMBOL_LARGE )
	{
		// We didn't find the dictionary name, create one.
		symName = m_symDictionaryNameTable.AddString( pszDictionaryName );
		if ( symName == UTL_INVAL_SYMBOL_LARGE )
		{
			DevMsg( 1, "DoTADictMgr: Failed to create dictionary name %s.\n", pszDictionaryName );
			return NULL;
		}
	}

	// Find or create the dictionary.
	unsigned short nIndex = m_DictionaryList.Find( symName );
	if ( m_DictionaryList.IsValidIndex( nIndex ) )
		return m_DictionaryList.Element( nIndex );

	// We didn't find the dictionary, create one.
	CDotaDict *pDictionary = new CDotaDict( symName );
	if ( pDictionary )
	{
		// Insert the new dictionary into the dictionary list.
		nIndex = m_DictionaryList.Insert( symName, pDictionary );
		return m_DictionaryList.Element( nIndex );
	}

	// Failed to create new dictionary.
	DevMsg( 1, "DoTADictMgr: Failed to dictionary %s.\n", pszDictionaryName );
	return NULL;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : iszDictionaryName - 
//-----------------------------------------------------------------------------
void CDotaDictManager::DestroyDictionary( const char *pszDictionaryName )
{
	// Does this dictionary name exist?
	CUtlSymbolLarge symName = m_symDictionaryNameTable.Find( pszDictionaryName );
	if ( symName == UTL_INVAL_SYMBOL_LARGE )
	{
		DevMsg( 1, "DoTADictMgr: Dictionary %s name not found.\n", pszDictionaryName );
		return;
	}

	// Locate the dictionary to remove.
	unsigned short nIndex = m_DictionaryList.Find( symName );
	if ( !m_DictionaryList.IsValidIndex( nIndex ) )
	{
		DevMsg( 1, "DoTADictMgr: Dictionary %s not found.\n", pszDictionaryName );
		return;
	}

	// Destroy the dictionary.
	CDotaDict *pDictionary = m_DictionaryList.Element( nIndex );
	if ( pDictionary )
	{
		delete pDictionary;
	}

	// Remove the dictionary from the dictionary list.
	m_DictionaryList.RemoveAt( nIndex );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDotaDictManager::DestroyAllDictionaries()
{
	int nDictionaryCount = m_DictionaryList.Count();
	for ( int iDict = 0; iDict < nDictionaryCount; ++iDict )
	{
		CDotaDict *pDictionary = m_DictionaryList.Element( iDict );
		if ( pDictionary )
		{
			delete pDictionary;
		}
	}

	m_DictionaryList.Purge();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDotaDictManager::Dump()
{
	int nDictionaryCount = m_DictionaryList.Count();
	for ( int iDict = 0; iDict < nDictionaryCount; ++iDict )
	{
		CDotaDict *pDictionary = m_DictionaryList.Element( iDict );
		if ( pDictionary )
		{
			Msg( "Dictionary: %s...\n", pDictionary->GetDictionaryNameSymbol().String() );
			pDictionary->Dump();				
		}
	}
}
