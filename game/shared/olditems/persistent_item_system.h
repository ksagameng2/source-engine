//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#ifndef PERSISTENT_ITEM_SYSTEM_H
#define PERSISTENT_ITEM_SYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "persistent_items.h"

//==================================================================================
// ITEM SYSTEM
//==================================================================================

#define INVALID_ITEM_INDEX			((uint32)-1)

// The item system parses and creates a list of item classes from the item_classes.txt file.

//-----------------------------------------------------------------------------
// Criteria used by the system to generate a random item
struct randomitemcriteria_t
{
	randomitemcriteria_t()
	{
		pszItemName = NULL;
		pszItemClassName = NULL;
		iItemLevel = -1;
		iItemQuality = AE_MAX_TYPES;
		vecAbsOrigin = vec3_origin;
		vecAbsAngles = vec3_angle;
	}

	const char			*pszItemName;
	const char			*pszItemClassName;
	int					iItemLevel;
	entityquality_t		iItemQuality;
	Vector				vecAbsOrigin;
	QAngle				vecAbsAngles;
};

//-----------------------------------------------------------------------------
// Criteria used by the system to generate a base item for a slot in a class's loadout
struct baseitemcriteria_t
{
	baseitemcriteria_t()
	{
		iClass = TF_CLASS_UNDEFINED;
		iSlot = LOADOUT_POSITION_INVALID;
		vecAbsOrigin = vec3_origin;
		vecAbsAngles = vec3_angle;
	}

	int					iClass;
	int					iSlot;
	Vector				vecAbsOrigin;
	QAngle				vecAbsAngles;
};

//-----------------------------------------------------------------------------
// Criteria used by the system to generate a random attribute
struct randomattributecriteria_t
{
	randomattributecriteria_t()
	{
		entityType = AE_MAX_TYPES;
		iAttributeLevel = 0;
		pItem = NULL;
	}

	entityquality_t		entityType;
	int					iAttributeLevel;
	CScriptCreatedItem	*pItem;
};

//-----------------------------------------------------------------------------
// Purpose: Container for all the static item definitions in the item data files
//-----------------------------------------------------------------------------
class CPersistentItemSystem
{
public:
	CPersistentItemSystem( void );
	~CPersistentItemSystem( void );

	// Setup & parse in the item data files.
	void		Init( void );
	void		Shutdown( void );

	// Return the number of item definitions
	int			GetNumItemDefinitions( void ) { return m_Items.Count(); }
	int			GetNumAttributeDefinitions( void ) { return m_Attributes.Count(); }

	// Get the keyvalues chunk for a parsed item index
	KeyValues	*GetKeyvaluesForItem( int iItemIndex ) { Assert(iItemIndex >= 0 && iItemIndex < m_Items.Count()); return m_Items[ iItemIndex ].pKVItem; }

	// Return the static item data for the specified item index
	item_scriptfile_data *GetStaticDataForItem( int iItemIndex ) 
	{ 
		Assert(iItemIndex >= 0 && iItemIndex < m_Items.Count()); 
		if ( iItemIndex >= 0 && iItemIndex < m_Items.Count() )
			return &m_Items[iItemIndex]; 
		return NULL;
	}

	// Return the static attribute data for the specified attribute index
	attribute_scriptfile_data *GetStaticDataForAttribute( int iAttribIndex ) 
	{ 
		Assert(iAttribIndex >= 0 && iAttribIndex < m_Attributes.Count()); 
		if ( iAttribIndex >= 0 && iAttribIndex < m_Attributes.Count() )
			return &m_Attributes[iAttribIndex]; 
		return NULL;
	}

	// Select and return a random item's definition index matching the specified criteria
	int				GenerateRandomItem( randomitemcriteria_t *pCriteria, entityquality_t *outEntityQuality );

	// Select and return the base item definition index for a class's load-out slot 
	int				GenerateBaseItem( baseitemcriteria_t *pCriteria );

	// Return a random item quality
	entityquality_t GetRandomQualityForItem( bool bPreventUnique = false );

	// Get a random attribute matching the specified criteria
	CScriptCreatedAttribute	*GenerateRandomAttribute( randomattributecriteria_t *pCriteria, KeyValues *pKVAttribData );

	// Return a random number of attributes to generate for the attribute level
	int				GenerateNumRandomAttributes( randomattributecriteria_t *pCriteria );

	// Generate an attribute from a keyvalues block. Used by unique items to embed specific attributes.
	CScriptCreatedAttribute *GenerateAttribute( KeyValues *pKV );

	// Decrypt the item files and return the keyvalue
	bool	DecryptItemFiles( KeyValues *pKV, const char *pName );		

protected:
	// Read the specified item data file. Add the items found within to our global item list.
	void		ParseItemDataFile( const char *pFilename, KeyValues *pFileKV );

	// Read the specified attribute data file. Add the attributes found within to our global attribute list.
	void		ParseAttributeDataFile( const char *pFilename, KeyValues *pFileKV );

	// Generate an attribute of the specified definition
	CScriptCreatedAttribute *GenerateAttribute( int iAttributeDefinition );

	// Return true if the specified attribute definition passes the specifed criteria 
	bool		AttributePassesCriteria( attribute_scriptfile_data *pAttribute, randomattributecriteria_t *pCriteria, KeyValues *pKVAllowedAttributes );

	// Key to decrypt the item description files
	const unsigned char *GetEncryptionKey( void ) { return (unsigned char *)"A5fSXbf7"; }

private:
	// Contains the entire keyvalues block read in from the item data file.
	KeyValues	*m_pKVItemData;

	// Contains the list of item definitions read in from the item data files.
	CUtlVector<item_scriptfile_data>		m_Items;

	// Contains the entire keyvalues block read in from the attributes data file.
	KeyValues	*m_pKVAttributeData;

	// Contains the list of attribute definitions read in from all data files.
	CUtlVector<attribute_scriptfile_data>	m_Attributes;

	
};

CPersistentItemSystem *ItemSystem( void );

#endif // PERSISTENT_ITEM_SYSTEM_H
