//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "KeyValues.h"
#include "persistent_item_system.h"

#include "utldict.h"
#include "filesystem.h"

#if defined(CLIENT_DLL) || defined(GAME_DLL)
#include "gamestringpool.h"
#include "ihasattributes.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if (defined(GAME_DLL) || defined(CLIENT_DLL)) && defined(_DEBUG)
ConVar item_debug( "item_debug", "0", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY );
#endif

// Used to convert strings to ints for class usability
const char *g_ClassUsabilityStrings[] =
{
	"Undefined",
	"Scout",
	"Sniper",
	"Soldier",
	"Demoman",
	"Medic",
	"Heavy",
	"Pyro",
	"Spy",
	"Engineer"
};

const char *g_AttributeDescriptionFormats[] =
{
	"value_is_percentage",				// ATTDESCFORM_VALUE_IS_PERCENTAGE,
	"value_is_inverted_percentage",		// ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE
	"value_is_additive",				// ATTDESCFORM_VALUE_IS_ADDITIVE
	"value_is_additive_percentage",		// ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE
	"value_is_or",						// ATTDESCFORM_VALUE_IS_OR
};

const char *g_TeamVisualSections[TEAM_VISUAL_SECTIONS] = 
{
	"visuals",		// TF_TEAM_UNASSIGNED. Visual changes applied to both teams.
	NULL,			// TF_TEAM_SPECTATOR. Unused.
	"visuals_red",	// TF_TEAM_RED
	"visuals_blu",	// TF_TEAM_BLUE
};

static ConVar item_quality_chance_unique( "item_quality_chance_unique", "0.1", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY, "Percentage chance that a random item is unique." );
static ConVar item_quality_chance_rare( "item_quality_chance_rare", "0.5", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY, "Percentage chance that a random item is a rare." );
static ConVar item_quality_chance_common( "item_quality_chance_common", "1.0", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY, "Percentage chance that a random item is common." );


//-----------------------------------------------------------------------------
// Purpose: Get at the global item system
//-----------------------------------------------------------------------------
CPersistentItemSystem *ItemSystem( void )
{
	static CPersistentItemSystem *pSystem = NULL;
	if ( !pSystem )
	{
		pSystem = new CPersistentItemSystem();
	}

	return pSystem;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPersistentItemSystem::CPersistentItemSystem( void )
{
	m_pKVItemData = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPersistentItemSystem::~CPersistentItemSystem( void )
{
	Shutdown();
}


//-----------------------------------------------------------------------------
// Purpose: Parse in our data files.
//-----------------------------------------------------------------------------
void CPersistentItemSystem::Init( void )
{
	Assert( m_Items.Count() == 0 );

	ParseItemDataFile( "scripts/items/items", m_pKVItemData );
	ParseAttributeDataFile( "scripts/items/attributes", m_pKVAttributeData );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPersistentItemSystem::Shutdown( void )
{
	if ( m_pKVItemData )
	{
		m_pKVItemData->deleteThis();
		m_pKVItemData = NULL;
	}

	m_Items.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPersistentItemSystem::DecryptItemFiles( KeyValues *pKV, const char *pName )
{
	char szFullName[512];
	Q_snprintf(szFullName,sizeof(szFullName), "%s.txt", pName );

	if ( !pKV->LoadFromFile( filesystem, szFullName ) )
	{
		Q_snprintf(szFullName,sizeof(szFullName), "%s.ctx", pName );

		FileHandle_t f = filesystem->Open( szFullName, "rb", "MOD" );

		if (!f)
		{
			Warning("No %s file found. May be unable to create items.\n", pName );
			return false;
		}

		int fileSize = filesystem->Size(f);
		char *buffer = (char*)MemAllocScratch(fileSize + 1);

		Assert(buffer);

		filesystem->Read(buffer, fileSize, f); // read into local buffer
		buffer[fileSize] = 0; // null terminate file as EOF
		filesystem->Close( f );	// close file after reading

		UTIL_DecodeICE( (unsigned char*)buffer, fileSize, GetEncryptionKey() );

		bool retOK = pKV->LoadFromBuffer( szFullName, buffer, filesystem );

		MemFreeScratch();

		if ( !retOK )
			return false;
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Read the specified item data file. Add the items found within to our global item list.
//-----------------------------------------------------------------------------
void CPersistentItemSystem::ParseItemDataFile( const char *pFilename, KeyValues *pFileKV )
{
	pFileKV = new KeyValues( "ItemDatafile" );

	if ( DecryptItemFiles( pFileKV, pFilename ) == false )
	{
		pFileKV->deleteThis();
		return;
	}
	
	// Now parse all the items
	KeyValues *pKVItem = pFileKV->GetFirstSubKey();
	while ( pKVItem )
	{
		// Get the item class
		const char *pszItemClass = pKVItem->GetString( "item_class", NULL );
		if ( pszItemClass )
		{
			int index = m_Items.AddToTail();

			// Display data
			m_Items[index].m_pszItemBaseName = pKVItem->GetString( "item_name", NULL );
			m_Items[index].m_pszItemTypeName = pKVItem->GetString( "item_type_name", NULL );
			m_Items[index].m_pszInventoryModel = pKVItem->GetString( "model_inventory", NULL );
			m_Items[index].m_pszPlayerDisplayModel = pKVItem->GetString( "model_player", NULL );
			m_Items[index].m_bAttachToHands = pKVItem->GetInt( "attach_to_hands", 0 ) != 0;
			m_Items[index].m_iLoadoutSlot = StringFieldToInt( pKVItem->GetString("item_slot"), g_szLoadoutStrings, ARRAYSIZE(g_szLoadoutStrings) );
			m_Items[index].m_iAnimationSlot = StringFieldToInt( pKVItem->GetString("anim_slot"), g_szWeaponTypeSubstrings, ARRAYSIZE(g_szWeaponTypeSubstrings) );

			// Class usability
			KeyValues *pClasses = pKVItem->FindKey( "used_by_classes" );
			if ( pClasses )
			{
				m_Items[index].m_vbClassUsability.ClearAll();

				KeyValues *pKVClass = pClasses->GetFirstSubKey();
				while ( pKVClass )
				{
					int iClass = StringFieldToInt( pKVClass->GetName(), g_ClassUsabilityStrings, ARRAYSIZE(g_ClassUsabilityStrings) );
					if ( iClass > -1 )
					{
						m_Items[index].m_vbClassUsability.Set(iClass);
					}

					pKVClass = pKVClass->GetNextKey();
				}
			}
			else
			{
				// If no classes are specified, all classes can use it.
				m_Items[index].m_vbClassUsability.SetAll();
			}

			// Creation data
			m_Items[index].m_pszItemClassname = pszItemClass;
			m_Items[index].m_pszDefinitionName = pKVItem->GetString( "name", NULL );
			m_Items[index].m_iMinItemLevel = pKVItem->GetInt( "min_ilevel", MIN_ITEM_LEVEL );
			m_Items[index].m_iMaxItemLevel = pKVItem->GetInt( "max_ilevel", MAX_ITEM_LEVEL );
			m_Items[index].m_bEnabled = pKVItem->GetInt( "enabled", 1 ) != 0;

			m_Items[index].m_pszItemLogClassname = pKVItem->GetString( "item_logname", NULL );
			m_Items[index].m_pszItemIconClassname = pKVItem->GetString( "item_iconname", NULL );

			// Item quality
			m_Items[index].m_itemQuality = AE_UNDEFINED;
			const char *itemquality = pKVItem->GetString( "item_quality", "" );
			if ( itemquality && itemquality[0] )
			{
				m_Items[index].m_itemQuality = GetItemQualityFromString( itemquality );
			}

			// Visuals
			for ( int team = 0; team < TEAM_VISUAL_SECTIONS; team++ )
			{
				m_Items[index].m_PerTeamVisuals[team] = NULL;

				if ( !g_TeamVisualSections[team] )
					continue;

				KeyValues *pVisualsKV = pKVItem->FindKey( g_TeamVisualSections[team] );
				if ( pVisualsKV )
				{
					perteamvisuals_t *pVisData = new perteamvisuals_t();

					KeyValues *pKVEntry = pVisualsKV->GetFirstSubKey();
					while ( pKVEntry )
					{
						const char *pszEntry = pKVEntry->GetName();

						if ( !Q_strnicmp( pszEntry, "attached_model", 14 ) )
						{
							int iAtt = pVisData->m_AttachedModels.AddToTail();
							pVisData->m_AttachedModels[iAtt].m_bViewModelOnly = ( pKVEntry->GetInt( "view_model", 0 ) > 0 );
							pVisData->m_AttachedModels[iAtt].m_bWorldModelOnly = ( pKVEntry->GetInt( "world_model", 0 ) > 0 );
							pVisData->m_AttachedModels[iAtt].pszModelName = pKVEntry->GetString( "model", NULL );
							pVisData->m_AttachedModels[iAtt].pszAttachmentName = pKVEntry->GetString( "attachment", NULL );
							pVisData->m_AttachedModels[iAtt].m_ModelInstance = MODEL_INSTANCE_INVALID;
						}
						else if ( !Q_strnicmp( pszEntry, "attached_particlesystem", 23 ) )
						{
							int iAtt = pVisData->m_AttachedParticles.AddToTail();
							pVisData->m_AttachedParticles[iAtt].pszSystemName = pKVEntry->GetString( "system", NULL );
							pVisData->m_AttachedParticles[iAtt].pszAttachmentName = pKVEntry->GetString( "attachment", NULL );
							pVisData->m_AttachedParticles[iAtt].iCustomType = 0;
						}
						else if ( !Q_strnicmp( pszEntry, "custom_particlesystem2", 22 ) )
						{
							int iAtt = pVisData->m_AttachedParticles.AddToTail();
							pVisData->m_AttachedParticles[iAtt].pszSystemName = pKVEntry->GetString( "system", NULL );
							pVisData->m_AttachedParticles[iAtt].iCustomType = 2;
						}
						else if ( !Q_strnicmp( pszEntry, "custom_particlesystem", 21 ) )
						{
							int iAtt = pVisData->m_AttachedParticles.AddToTail();
							pVisData->m_AttachedParticles[iAtt].pszSystemName = pKVEntry->GetString( "system", NULL );
							pVisData->m_AttachedParticles[iAtt].iCustomType = 1;
						}
						else if ( !Q_strnicmp( pszEntry, "hide_player_bodygroup", 21 ) )
						{
							pVisData->iHideParentBodyGroup = pKVEntry->GetInt();
						}
						else if ( !Q_strnicmp( pszEntry, "skin", 4 ) )
						{
							pVisData->iSkin = pKVEntry->GetInt();
						}
						else if ( !Q_strnicmp( pszEntry, "custom_sound", 12 ) )
						{
							int iIndex = 0;
							if ( pszEntry[12] )
							{
								iIndex = clamp( atoi( &pszEntry[12] ), 0, MAX_VISUALS_CUSTOM_SOUNDS-1 );
							}
							pVisData->pszCustomSounds[iIndex] = pKVEntry->GetString();
						}
						else if ( !Q_strnicmp( pszEntry, "material_override", 17 ) )
						{
							pVisData->pszMaterialOverride = pKVEntry->GetString();
						}
						else if ( !Q_strnicmp( pszEntry, "sound_", 6 ) )
						{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
							int iIndex = GetWeaponSoundFromString( &pszEntry[6] );
							if ( iIndex != -1 )
							{
								pVisData->pszWeaponSoundReplacements[iIndex] = pKVEntry->GetString();
							}
#endif
						}

						pKVEntry = pKVEntry->GetNextKey();
					}

					m_Items[index].m_PerTeamVisuals[team] = pVisData;
				}
			}

			// Store off the keyvalue data for later instancing
			m_Items[index].pKVItem = pKVItem;

#if defined(GAME_DLL) && defined(_DEBUG)
			if ( item_debug.GetBool() )
			{
				Msg("Parsed: %s (%s)\n", pKVItem->GetName(), pKVItem->GetString("item_name", "Item") );
			}
#endif
		}
		else
		{
			Warning("Item \"%s\" has no specified 'item_class'\n", pKVItem->GetName() );
		}

		pKVItem = pKVItem->GetNextKey();
	}
}	

//-----------------------------------------------------------------------------
// Purpose: Read the specified attribute data file. Add the attributes found within to our global attribute list.
//-----------------------------------------------------------------------------
void CPersistentItemSystem::ParseAttributeDataFile( const char *pFilename, KeyValues *pFileKV )
{
	pFileKV = new KeyValues( "AttributeDatafile" );

	if ( DecryptItemFiles( pFileKV, pFilename ) == false )
	{
		pFileKV->deleteThis();
		return;
	}

	// Now parse all the attributes
	KeyValues *pKVAttribute = pFileKV->GetFirstSubKey();
	while ( pKVAttribute )
	{
		int index = m_Attributes.AddToTail();
		m_Attributes[index].m_pszDefinitionName = pKVAttribute->GetString( "name", NULL );
		m_Attributes[index].m_bHidden = pKVAttribute->GetInt( "hidden", 0 ) != 0;
		m_Attributes[index].m_pszAffixText = pKVAttribute->GetString( "affix_text", NULL );
		m_Attributes[index].m_iAffixPosition = pKVAttribute->GetInt( "affix_position", NULL );
		m_Attributes[index].m_iDescriptionFormat = StringFieldToInt( pKVAttribute->GetString("description_format"), g_AttributeDescriptionFormats, ARRAYSIZE(g_AttributeDescriptionFormats) );
		m_Attributes[index].m_pszDescriptionString = pKVAttribute->GetString( "description_string", NULL );
		m_Attributes[index].m_pszRequiredKV = pKVAttribute->GetString( "group", NULL );
		m_Attributes[index].m_iMinAttributeLevel = pKVAttribute->GetInt( "min_alevel", NULL );
		m_Attributes[index].m_iMaxAttributeLevel = pKVAttribute->GetInt( "max_alevel", NULL );
		m_Attributes[index].m_flMinValue = pKVAttribute->GetFloat( "min_value", NULL );
		m_Attributes[index].m_flMaxValue = pKVAttribute->GetFloat( "max_value", NULL );
		m_Attributes[index].pKVAttribute = pKVAttribute;
		m_Attributes[index].m_pszAttributeClass = pKVAttribute->GetString( "attribute_class", NULL );
		m_Attributes[index].m_iszAttributeClass = NULL_STRING;

		pKVAttribute = pKVAttribute->GetNextKey();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Generate a random item matching the specified criteria
//-----------------------------------------------------------------------------
int CPersistentItemSystem::GenerateRandomItem( randomitemcriteria_t *pCriteria, entityquality_t *outEntityQuality )
{
	if ( !m_Items.Count() )
		return INVALID_ITEM_INDEX;

	// First, pick a random item quality (use the one passed in first)
	entityquality_t entityQuality = pCriteria->iItemQuality;
	if ( entityQuality == AE_MAX_TYPES )
	{
		entityQuality = GetRandomQualityForItem();
	}

	// Go through our list of items and create a new list of 
	// items that pass the specified criteria
	CUtlVector<int>	pValidItems;
	int iNumItems = m_Items.Count();

HackMakeValidList:
	for ( int i = 0; i < iNumItems; i++ )
	{
		// Check the quality, if the item's specified one, or if we're searching for a unique
		if ( entityQuality != AE_USE_SCRIPT_VALUE && 
			(m_Items[i].m_itemQuality != AE_UNDEFINED || entityQuality == AE_UNIQUE ) && 
			m_Items[i].m_itemQuality != entityQuality )
			continue;

		// Make sure it's within the item level
		if ( pCriteria->iItemLevel == -1 ||
			(pCriteria->iItemLevel >= m_Items[i].m_iMinItemLevel && 
			pCriteria->iItemLevel <= m_Items[i].m_iMaxItemLevel ) )
		{
			// Do we have a specific item we're looking for? If so, make sure this is it.
			if ( pCriteria->pszItemName && pCriteria->pszItemName[0] )
			{
				if ( Q_stricmp( m_Items[i].m_pszDefinitionName, pCriteria->pszItemName) )
					continue;
			}

			// Are we looking for items of a specific class?
			if ( pCriteria->pszItemClassName && pCriteria->pszItemClassName[0] )
			{
				if ( Q_stricmp( m_Items[i].m_pszItemClassname, pCriteria->pszItemClassName) )
					continue;
			}

			pValidItems.AddToTail( i );
		}
	}

	// No valid items?
	int iValidItems = pValidItems.Count();
	if ( !iValidItems )
	{
		// If we were searching for a unique item, drop back to a non-unique
		if ( entityQuality == AE_UNIQUE )
		{
			entityQuality = GetRandomQualityForItem( true );
			goto HackMakeValidList;
		}
		return INVALID_ITEM_INDEX;
	}

	// Now randomly select one
	int iChosenIdx = RandomInt( 0, (iValidItems-1) );
	int iChosenItem = pValidItems[iChosenIdx];

	// If we haven't specified an entity quality, we want to use the item's specified one
	if ( entityQuality == AE_USE_SCRIPT_VALUE )
	{
		entityquality_t iScriptQuality = m_Items[iChosenItem].m_itemQuality;
		entityQuality = (iScriptQuality == AE_UNDEFINED ? GetRandomQualityForItem( true ) : iScriptQuality);
	}

	// If we haven't specified an item level, we want to use the item's specified one
	if ( pCriteria->iItemLevel == -1 )
	{
		pCriteria->iItemLevel = RandomInt( m_Items[iChosenItem].m_iMinItemLevel, m_Items[iChosenItem].m_iMaxItemLevel );
	}

	*outEntityQuality = entityQuality;
	return iChosenItem;
}

//-----------------------------------------------------------------------------
// Purpose: Generate the base item for a class's loadout slot 
//-----------------------------------------------------------------------------
int CPersistentItemSystem::GenerateBaseItem( baseitemcriteria_t *pCriteria )
{
	if ( !m_Items.Count() )
		return INVALID_ITEM_INDEX;

	Assert( pCriteria->iClass != TF_CLASS_UNDEFINED );
	Assert( pCriteria->iSlot != LOADOUT_POSITION_INVALID );

	entityquality_t entityQuality = AE_NORMAL;

	// Find the base item for the class & loadout slot 
	int iChosenItem = INVALID_ITEM_INDEX;
	int iNumItems = m_Items.Count();
	for ( int i = 0; i < iNumItems; i++ )
	{
		// Check the quality, if the item's specified one, or if we're searching for a unique
		if ( m_Items[i].m_itemQuality != entityQuality )
			continue;
		if ( m_Items[i].m_iLoadoutSlot != pCriteria->iSlot )
			continue;
		if ( !m_Items[i].m_vbClassUsability.IsBitSet(pCriteria->iClass) )
			continue;

		iChosenItem = i;
		break;
	}

	return iChosenItem;
}

//-----------------------------------------------------------------------------
// Purpose: Return a random quality for the item specified
//-----------------------------------------------------------------------------
entityquality_t CPersistentItemSystem::GetRandomQualityForItem( bool bPreventUnique )
{
	// Start on the rarest, and work backwards
	if ( !bPreventUnique )
	{
		if ( RandomFloat(0,1) < item_quality_chance_unique.GetFloat() )
			return AE_UNIQUE;
	}

	if ( RandomFloat(0,1) < item_quality_chance_rare.GetFloat() )
		return AE_RARE;

	if ( RandomFloat(0,1) < item_quality_chance_common.GetFloat() )
		return AE_COMMON;

	return AE_NORMAL;
}

//-----------------------------------------------------------------------------
// Purpose: Get a random attribute matching the specified criteria
//-----------------------------------------------------------------------------
CScriptCreatedAttribute *CPersistentItemSystem::GenerateRandomAttribute( randomattributecriteria_t *pCriteria, KeyValues *pKVAllowedAttributes )
{
	if ( !m_Attributes.Count() )
		return NULL;

	// Go through our list of attributes and create a new list of 
	// attributes that pass the specified criteria
	CUtlVector<int>	pValidAttributes;
	int iNumAttributes = m_Attributes.Count();
	for ( int i = 0; i < iNumAttributes; i++ )
	{
		attribute_scriptfile_data *pData = GetStaticDataForAttribute(i);
		if ( AttributePassesCriteria( pData, pCriteria, pKVAllowedAttributes ) )
		{
			// Make sure we don't already have one of the same class
			if ( !pCriteria->pItem->GetAttributeByClass( pData->m_pszAttributeClass ) )
			{
				pValidAttributes.AddToTail( i );
			}
		}
	}

	// No valid attributes?
	int iValidAttributes = pValidAttributes.Count();
	if ( !iValidAttributes )
		return NULL;

	// Now randomly select one
	int iChosenAttribute = RandomInt( 0, (iValidAttributes-1) );
	return GenerateAttribute( pValidAttributes[iChosenAttribute] );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CScriptCreatedAttribute *CPersistentItemSystem::GenerateAttribute( int iAttributeDefinition )
{
	Assert ( iAttributeDefinition >= 0 && iAttributeDefinition < m_Attributes.Count() );
	if ( iAttributeDefinition < 0 || iAttributeDefinition >= m_Attributes.Count() )
		return NULL;

	// Create a new instance of the chosen attribute
	CScriptCreatedAttribute *pAttribute = new CScriptCreatedAttribute( iAttributeDefinition );
	return pAttribute;
}

//-----------------------------------------------------------------------------
// Purpose: Generate an attribute from a keyvalues block. Used by unique items to embed specific attributes.
//-----------------------------------------------------------------------------
CScriptCreatedAttribute *CPersistentItemSystem::GenerateAttribute( KeyValues *pKV )
{
	const char *pszAttributeDefinition = pKV->GetName();
	Assert(pszAttributeDefinition && pszAttributeDefinition[0]);

	// Find the attribute index matching the class
	for ( int i = 0; i < m_Attributes.Count(); i++ )
	{
		attribute_scriptfile_data *pData = GetStaticDataForAttribute(i);
		if ( Q_stricmp(pszAttributeDefinition, pData->m_pszDefinitionName) )
			continue;

		CScriptCreatedAttribute *pAttribute = GenerateAttribute(i);
		KeyValues *pValue = pKV->FindKey( "value" );
		if ( pValue )
		{
			pAttribute->SetValue( pValue->GetFloat() );
		}
		return pAttribute;
	}

	Warning( "Invalid attribute specified in item. '%s' could not be found in attributes definition file.\n", pszAttributeDefinition );
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPersistentItemSystem::AttributePassesCriteria( attribute_scriptfile_data *pAttribute, randomattributecriteria_t *pCriteria, KeyValues *pKVAllowedAttributes )
{
	// Within the attribute level?
	if ( pCriteria->iAttributeLevel < pAttribute->m_iMinAttributeLevel )
		return false;
	if ( pCriteria->iAttributeLevel > pAttribute->m_iMaxAttributeLevel )
		return false;

	// Ensure we're allowed to attach this attribute to the target entity
	if ( pAttribute->m_pszRequiredKV )
	{
		bool bFound = false;

		// See if it shows in the list of allowed attributes
		if ( pKVAllowedAttributes )
		{
			KeyValues *pKVAttrib = pKVAllowedAttributes->GetFirstSubKey();
			while ( pKVAttrib )
			{
				if ( !Q_strcmp(pKVAttrib->GetName(), pAttribute->m_pszRequiredKV) )
				{
					bFound = true;
					break;
				}

				pKVAttrib = pKVAttrib->GetNextKey();
			}
		}

		if ( !bFound )
			return false;
	}

	// Ensure the entity doesn't already have an attribute in the affix position.
	// Only done for common entities, because higher quality entities use different naming methods.
	if ( pCriteria->pItem->GetItemQuality() == AE_COMMON )
	{
		int iAttribs = pCriteria->pItem->GetNumAttributes();
		for ( int i = 0; i < iAttribs; i++ )
		{
			if ( pCriteria->pItem->GetAttribute(i)->GetAffixPosition() == pAttribute->m_iAffixPosition )
				return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Return a random number of attributes to generate for the attribute level
//-----------------------------------------------------------------------------
int CPersistentItemSystem::GenerateNumRandomAttributes( randomattributecriteria_t *pCriteria )
{
	int iAttributes = 0;

	switch ( pCriteria->entityType )
	{
	case AE_NORMAL:
		{
			iAttributes = 0;
		}
		break;

	case AE_COMMON:
		{
#define MIN_COMMON_ATT		1
#define MAX_COMMON_ATT		4

			// Start with the minimum
			iAttributes = MIN_COMMON_ATT;

			// Random 0-1 per 20 attribute levels
			int iLevel = pCriteria->iAttributeLevel;
			while ( iLevel > 0 )
			{
				iAttributes += RandomInt( 0, 1 );
				iLevel -= 20;
			}

			// Clamp to max
			clamp( iAttributes, MIN_COMMON_ATT, MAX_COMMON_ATT );
		}
		break;

	case AE_RARE:
		{
#define MIN_RARE_ATT		3
#define MAX_RARE_ATT		8

			// Start with the minimum
			iAttributes = MIN_RARE_ATT;

			// Random 0-1 per 10 attribute levels
			int iLevel = pCriteria->iAttributeLevel;
			while ( iLevel > 0 )
			{
				iAttributes += RandomInt( 0, 1 );
				iLevel -= 10;
			}

			// Clamp to max
			clamp( iAttributes, MIN_RARE_ATT, MAX_RARE_ATT );
		}
		break;

	case AE_UNIQUE:
		{
			// Uniques have no random attributes.
			iAttributes = 0;
		}
		break;

	default:
		Assert(0);
		break;
	}

	return iAttributes;
}

