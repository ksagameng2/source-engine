//=========== Copyright © Valve Corporation, All rights reserved. ============//
//
//
//
//===========================================================================//
#ifndef DOTA_DICTS_H
#define DOTA_DICTS_H
#ifdef _WIN32
#pragma once
#endif

#include "datamap.h"
#include "utlsymbollarge.h"

struct DotaDictEntry_t
{
	EHANDLE			m_hEntity;
	CUtlSymbolLarge	m_symName;
	fieldtype_t		m_FieldType;
	int				m_nFieldOffset;
	unsigned short	m_nFieldSize;

	DotaDictEntry_t()		{ m_FieldType = FIELD_VOID; }
	bool IsValid()			{ return ( m_FieldType != FIELD_VOID ); }
	void Print();
	void GetPrintableValue( char *pszValue, int nMaxLength );
};

//=============================================================================
//
// DOTA Dictionary
//
class CDotaDict
{
public:

	// Constructor/Destructor.
	CDotaDict( CUtlSymbolLarge symName );
	~CDotaDict();

	// Creation/Destruction.
	DotaDictEntry_t *CreateEntry( CBaseEntity *pEntity, const char *szVarName, const char *szEntryName );
	void DestroyEntry( const char *szEntryName );
	void DestroyAllEntries();

	// Utility.
	CUtlSymbolLarge GetDictionaryNameSymbol()			{ return m_symDictionaryName; }
	void Dump();

private:

	// Want to have an owner??
	EHANDLE m_hOwner;

	CUtlSymbolLarge m_symDictionaryName;
	CUtlSymbolTableLarge m_symNameTable;
	CUtlMap<CUtlSymbolLarge, DotaDictEntry_t*, unsigned short> m_Dict;
};

//=============================================================================
//
//	DOTA Dictionary Manager
//
class CDotaDictManager
{
public:

	// Constructor/Destructor.
	CDotaDictManager();
	~CDotaDictManager();

	// Creation/Destruction.
	CDotaDict *CreateDictionary( const char *szDictionaryName );
	void DestroyDictionary( const char *szDictionaryName );
	void DestroyAllDictionaries();

	// Utility.
	int Count()		{ return m_DictionaryList.Count(); }
	void Dump();

private:

	CUtlSymbolTableLarge m_symDictionaryNameTable;
	CUtlMap<CUtlSymbolLarge, CDotaDict*, unsigned short> m_DictionaryList; 
};

extern CDotaDictManager *DotaDictMgr();

#endif // DOTA_DICTS_H