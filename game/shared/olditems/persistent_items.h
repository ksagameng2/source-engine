//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef PERSISTENT_ITEMS_H
#define PERSISTENT_ITEMS_H
#ifdef _WIN32
#pragma once
#endif

#if defined(CLIENT_DLL) || defined(GAME_DLL)
#include "engine/ivmodelinfo.h"
#include "engine/ivmodelrender.h"
#include "weapon_parse.h"
#endif

#if !defined(CLIENT_DLL) && !defined(GAME_DLL)
#define CNetworkVar( vartype, varname )			vartype varname;
#endif

#if defined(CLIENT_DLL) 
#define CScriptCreatedItem C_ScriptCreatedItem
#endif

// The Steam backend representation of a unique item index
typedef uint64 globalindex_t;

// Maximum number of items in a single player's inventory
#define INVENTORY_MAX_ITEMS				40

//-----------------------------------------------------------------------------
// Current item level range
#define MIN_ITEM_LEVEL					0
#define MAX_ITEM_LEVEL					100

// Maximum number of attributes allowed on a single item
#define MAX_ATTRIBUTES_PER_ITEM					15
// The maximum length of a single attribute's description
#define MAX_ATTRIBUTE_DESCRIPTION_LENGTH		96

// The maximum length of an item's name
#define MAX_ITEM_NAME_LENGTH					128
// The maximum length of an item description. (Extra +1 line is for the base item type line)
#define MAX_ITEM_DESCRIPTION_LENGTH				((MAX_ATTRIBUTES_PER_ITEM+1) * MAX_ATTRIBUTE_DESCRIPTION_LENGTH)


//-----------------------------------------------------------------------------
// Purpose: Quality types of items
//-----------------------------------------------------------------------------
enum entityquality_t
{
	AE_UNDEFINED = -1,

	AE_NORMAL = 0,
	AE_COMMON,
	AE_RARE,
	AE_UNIQUE,

	AE_MAX_TYPES,
};
#define AE_USE_SCRIPT_VALUE			AE_UNDEFINED
extern char *g_szQualityStrings[AE_MAX_TYPES];

// Utility function that'll get you an item quality from a string
entityquality_t GetItemQualityFromString( const char *sQuality );

//-----------------------------------------------------------------------------
// Purpose: Slots for items within loadouts
//-----------------------------------------------------------------------------
enum loadout_positions_t
{
	LOADOUT_POSITION_INVALID = -1,
	LOADOUT_POSITION_PRIMARY = 0,
	LOADOUT_POSITION_SECONDARY,
	LOADOUT_POSITION_MELEE,
	LOADOUT_POSITION_GRENADE,
	LOADOUT_POSITION_BUILDING,
	LOADOUT_POSITION_PDA,
	LOADOUT_POSITION_PDA2,

	LOADOUT_POSITION_COUNT,
};

// The total number of loadouts to track for each player.
// Right now, hardcoded to match TF's 10 classes.
#define LOADOUT_COUNT					(10+1)	// 0th class is undefined


//-----------------------------------------------------------------------------
// Purpose: Methods of formatting the attribute value into its description string
//-----------------------------------------------------------------------------
enum
{
	ATTDESCFORM_VALUE_IS_PERCENTAGE,			// Printed as:	((m_flValue*100)-100.0)
	ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE,	// Printed as:	((m_flValue*100)-100.0) if it's > 1.0, or ((1.0-m_flModifier)*100) if it's < 1.0
	ATTDESCFORM_VALUE_IS_ADDITIVE,				// Printed as:	m_flValue
	ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE,	// Printed as:	(m_flValue*100)
	ATTDESCFORM_VALUE_IS_OR,					// Printed as:  m_flValue, but results are ORd together instead of added
};

//-----------------------------------------------------------------------------
// Purpose: This is the static data contained inside the attribute definition file.
//			Each attribute has an index telling it which definition it's based off.
//-----------------------------------------------------------------------------
struct attribute_scriptfile_data
{
	// ---------------------------------------------
	// Display related data
	// ---------------------------------------------
	// If true, this attribute isn't shown in the item description
	bool		m_bHidden;
	// Attributes affix text to their item's name. 
	// This is the word this attribute wants to affix to the item name.
	const char	*m_pszAffixText;
	// This is the position where the word should be affixed. It's relative to the item base name.
	// So -1 would be a prefix, 1 word to the left of the name. 2 would be a suffix, two words to the right.
	int			m_iAffixPosition;

	// Contains the description format & string for this attribute
	int			m_iDescriptionFormat;
	const char	*m_pszDescriptionString;


	// ---------------------------------------------
	// Creation related data
	// ---------------------------------------------
	// Items specify a list of keys that describe the kinds of attributes that can be attached to them.
	// This contains the key that this attribute needs to see in the item's list to be able to contain this attribute.
	const char	*m_pszRequiredKV;

	// Used to allow unique items to specify attributes by name.
	const char	*m_pszDefinitionName;

	// These values specify the range of item levels that an item must be within to be able to contain this attribute.
	int			m_iMinAttributeLevel;
	int			m_iMaxAttributeLevel;

	// These values specify the range of the value of this attribute whenever it's instanced.
	float		m_flMinValue;
	float		m_flMaxValue;

	// The raw keyvalues for this attribute definition. Passed into attributes that are instanced from this definition.
	KeyValues	*pKVAttribute;

	// The class name of this attribute. Used in creation, and to hook the attribute into the actual code that uses it.
	const char	*m_pszAttributeClass;
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	string_t	m_iszAttributeClass;	// Same as the above, but used for fast lookup when applying attributes.
#endif
};

//-----------------------------------------------------------------------------
// Purpose: An attribute that knows how to read itself from a datafile, describe itself to the user,
//			and serialize itself between Servers, Clients, and Steam.
//			Unlike the attributes created in the Game DLL, this attribute doesn't know how to actually
//			do anything in the game, it just knows how to describe itself.
//-----------------------------------------------------------------------------
class CScriptCreatedAttribute
{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	DECLARE_CLASS_NOBASE( CScriptCreatedAttribute );
public:
	DECLARE_EMBEDDED_NETWORKVAR();
#endif

	CScriptCreatedAttribute( int iAttributeIndex );

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	virtual int	Save( ISave &save );
	virtual int	Restore( IRestore &restore );
#endif

	CScriptCreatedAttribute& operator=( const CScriptCreatedAttribute *val )
	{
		m_iAttributeDefinitionIndex = val->m_iAttributeDefinitionIndex;
		m_flValue = val->m_flValue;
		UpdateDescription();
		return *this;
	}

	virtual void	UpdateDescription( void );

	// Get the index of this attribute's definition inside the script file
	uint32			GetAttribIndex( void ) { return m_iAttributeDefinitionIndex; }
	void			SetAttribIndex( uint32 iIndex ) { m_iAttributeDefinitionIndex = iIndex; }

	// Get the static data contained in this attribute's definition
	attribute_scriptfile_data *GetStaticData( void );

	// Get & Set the value of this attribute.
	void			SetValue( float flValue ) { m_flValue = flValue; }
	float			GetValue( void ) { return m_flValue; }

	// Get at the details of how to affix this attribute to the item name
	int				GetAffixPosition( void );
	const char		*GetAffixText( void );

	// Return a single-line string describing this attribute
	virtual wchar_t *GetDescription( void ) { return m_wszDescription; }

	//--------------------------------------------------------
public:
	// This is the index of the attribute into the attributes read from the data files
	CNetworkVar( uint32, m_iAttributeDefinitionIndex );

	// This is the value of the attribute. Used to modify the item's variables.
	CNetworkVar( float,	m_flValue );

	// The generated single-line description of this attribute.
	wchar_t m_wszDescription[MAX_ATTRIBUTE_DESCRIPTION_LENGTH];

public:
	// Used for copy constructor only
	CScriptCreatedAttribute( void );
};

//-----------------------------------------------------------------------------
// Visual data storage
struct attachedmodel_t
{
	const char *pszModelName;
	const char *pszAttachmentName;
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	const model_t			*m_Model;	
	ModelInstanceHandle_t	m_ModelInstance;
	bool m_bViewModelOnly;
	bool m_bWorldModelOnly;
#endif
};

struct attachedparticlesystem_t
{
	const char *pszSystemName;
	const char *pszAttachmentName;
	int			iCustomType;
};

#define MAX_VISUALS_CUSTOM_SOUNDS		2

struct perteamvisuals_t
{
	perteamvisuals_t()
	{
		iHideParentBodyGroup = -1;
		iSkin = -1;
		pszMaterialOverride = NULL;
		for ( int i = 0; i < MAX_VISUALS_CUSTOM_SOUNDS; i++ )
		{
			pszCustomSounds[i] = NULL;
		}
#if defined(CLIENT_DLL) || defined(GAME_DLL)
		for ( int i = 0; i < NUM_SHOOT_SOUND_TYPES; i++ )
		{
			pszWeaponSoundReplacements[i] = NULL;
		}
#endif
	}

	int			iHideParentBodyGroup;
	int			iSkin;
	CUtlVector<attachedmodel_t>	m_AttachedModels;
	CUtlVector<attachedparticlesystem_t> m_AttachedParticles;
	const char *pszMaterialOverride;
	const char *pszCustomSounds[MAX_VISUALS_CUSTOM_SOUNDS];
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	const char *pszWeaponSoundReplacements[NUM_SHOOT_SOUND_TYPES];
#endif
};

#define TEAM_VISUAL_SECTIONS			4

//-----------------------------------------------------------------------------
// Purpose: This is the static data contained inside the item definition file.
//			Each item has an index telling it which definition it's based off.
//
//			All the char * variables in this are just fast lookups, pointing
//			to entries within the pKVItem keyvalues block.
//-----------------------------------------------------------------------------
struct item_scriptfile_data
{
	// ---------------------------------------------
	// Display related data
	// ---------------------------------------------
	// The base name of this item. i.e. "The Over-healer".
	const char		*m_pszItemBaseName;
	// The base type of this item. i.e. "Rocket Launcher" or "Shotgun".
	// This is often the same as the base name, but not always.
	const char		*m_pszItemTypeName;

	// The .mdl file used for this item when it's displayed in inventory-style boxes.
	const char		*m_pszInventoryModel;

	// The .mdl file used for this item when it's being carried by a player.
	const char		*m_pszPlayerDisplayModel;

	// If set, we use the base hands model for a viewmodel, and bonemerge the above player model
	bool			m_bAttachToHands;

	// The load-out slot that this item can be placed into.
	int				m_iLoadoutSlot;
	int				m_iAnimationSlot;

	// Specifies which class can use this item.
	CBitVec<LOADOUT_COUNT> m_vbClassUsability;

	// A list of per-team visual data used to modify base model for visual recognition
	perteamvisuals_t	*m_PerTeamVisuals[TEAM_VISUAL_SECTIONS];

	// ---------------------------------------------
	// Creation related data
	// ---------------------------------------------
	// The entity classname for this item.
	const char		*m_pszItemClassname;

	// The entity name that will be displayed in log files.
	const char		*m_pszItemLogClassname;

	// The name of the icon used in the death notices.
	const char		*m_pszItemIconClassname;

	// This is the script file name of this definition. Debugging tool used to generate items by script name.
	const char		*m_pszDefinitionName;

	// These values specify the range of item levels that an item based off this definition can be generated within.
	int				m_iMinItemLevel;
	int				m_iMaxItemLevel;

	// This specifies an item quality that items from this definition must be set to. Used mostly to specify unique item definitions.
	entityquality_t	m_itemQuality;

	// Items that aren't enabled won't be generated
	bool			m_bEnabled;

	// The raw keyvalues for this item definition. Passed into items that are instanced from this definition.
	KeyValues		*pKVItem;
};

//-----------------------------------------------------------------------------
// Purpose: An item that knows how to read itself from a datafile, describe itself to the user,
//			and serialize itself between Servers, Clients, and Steam.
//-----------------------------------------------------------------------------
class CScriptCreatedItem
{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	DECLARE_CLASS_NOBASE( CScriptCreatedItem );
public:
	DECLARE_EMBEDDED_NETWORKVAR();
	DECLARE_DATADESC();
#endif

public:
	CScriptCreatedItem();
	CScriptCreatedItem( const CScriptCreatedItem &src );
	~CScriptCreatedItem();
	CScriptCreatedItem&	operator=( const CScriptCreatedItem &src );

	bool					IsValid( void ) { return m_bInitialized; }
	void					Invalidate( void ) { m_bInitialized = false; }

	// Initialize from the specified data
	void					Init( int iDefIndex, int iQuality, int iLevel, bool bGenerateAttributes );

	// Get the static data contained in this attribute's definition
	item_scriptfile_data	*GetStaticData( void );

	// Generate attributes on this item
	void					GenerateAttributes( void );

	// Tell the item to recalculate its description
	void					UpdateDescription( void );

	// Set & Get the index of this item's definition inside the script file
	void					SetItemIndex( uint32 iIndex ) { m_iItemDefinitionIndex = iIndex; }
	uint32					GetItemIndex( void ) { return m_iItemDefinitionIndex; }

	// Set & Get the quality & level of this item.
	void					SetItemQuality( int iQuality ) { m_iEntityQuality = iQuality; }
	int						GetItemQuality( void ) { return m_iEntityQuality; }
	void					SetItemLevel( int iLevel ) { m_iEntityLevel = iLevel; }
	int						GetItemLevel( void ) { return m_iEntityLevel; }

	// Access the worldwide global index of this item
	void					SetGlobalIndex( globalindex_t iIdx ) { m_iGlobalIndex = iIdx; }
	globalindex_t			GetGlobalIndex( void ) { return m_iGlobalIndex; }

	// Access the inventory position of this item
	void					SetInventoryPosition( uint32 iPosition ) { m_iInventoryPosition = iPosition; }
	const uint32			GetInventoryPosition( void ) const { return m_iInventoryPosition; } 

	// Return the single-line name of this item.
	const wchar_t			*GetItemName( void ) { return m_wszItemName; }
	const char				*GetItemNameAscii( void ) { return m_szItemName; }

	void					SetItemName( const wchar_t *wszItemName );
	void					SetItemName( const char *szItemName );

	// Return the multi-line description of all the attributes on this item.
	const wchar_t			*GetAttributeDescription( void ) { return m_szAttributeDescription; }

	// Return the model to use for model panels containing this item
	const char				*GetInventoryModel( void );

	// Return the model to use when displaying this model on the player character model, if any
	const char				*GetPlayerDisplayModel( void );

	// Return the load-out slot that this item must be placed into
	int						GetLoadoutSlot( void );
	int						GetAnimationSlot( void );

	// Remove all attributes on this item
	void					DestroyAllAttributes( void );

	// Add an attribute to this item
	void					AddAttribute( CScriptCreatedAttribute *pAttribute );

	// Do the value modification for a specific attribute and return it
	float					GetAppliedAttributeValue( float flValue, const char *pszAttribHook );

	// Returns the attribute matching the specified class, carried by this entity, if it exists.
	CScriptCreatedAttribute *GetAttributeByClass( const char *szAttribClass );

	// Attribute accessing
	int						GetNumAttributes( void ) { return m_Attributes.Count(); }
	CScriptCreatedAttribute *GetAttribute( int iIndex ) { Assert( iIndex >= 0 && iIndex < m_Attributes.Count()); return &m_Attributes[iIndex]; }

	// Visuals
	// Attached models
	int						GetNumAttachedModels( int iTeam );
	attachedmodel_t			*GetAttachedModelData( int iTeam, int iIdx );
	// Attached particle systems
	int						GetNumAttachedParticles( int iTeam );
	attachedparticlesystem_t *GetAttachedParticleData( int iTeam, int iIdx );
	// Materials
	const char				*GetMaterialOverride( int iTeam );
	// Sounds
	const char				*GetCustomSound( int iTeam, int iSound );
	const char				*GetWeaponReplacementSound( int iTeam, WeaponSound_t iSound );
	// Bodygroups
	int						GetHiddenParentBodygroup( int iTeam );
	// Skins
	int						GetSkin( int iTeam );


protected:
	void					BuildItemName( void );
	virtual void			BuildAttributeDescription( void );
	int						GetBestVisualTeamData( int iTeam );

protected:
	// Index of the item definition in the item script file.
	CNetworkVar( uint32,	m_iItemDefinitionIndex );	

	// The quality of this item. Used to determine the number of random attributes.
	CNetworkVar( int,		m_iEntityQuality );

	// The level of this item. Used to generate attributes.
	CNetworkVar( uint32,	m_iEntityLevel );

	// The global index of this item, worldwide.
	CNetworkVar( globalindex_t,		m_iGlobalIndex );

	// Position inside the player's inventory
	CNetworkVar( uint32,	m_iInventoryPosition );

	// The single-line name of this item.
	wchar_t					m_wszItemName[MAX_ITEM_NAME_LENGTH];
	char					m_szItemName[MAX_ITEM_NAME_LENGTH];

	// The multi-line attribute descriptions for this item.
	wchar_t					m_szAttributeDescription[MAX_ITEM_DESCRIPTION_LENGTH];

	// Our list of attributes
	CUtlVector<CScriptCreatedAttribute>		m_Attributes;

	CNetworkVar( bool,		m_bInitialized );
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
inline int CScriptCreatedItem::GetNumAttachedModels( int iTeam ) 
{
	iTeam = GetBestVisualTeamData( iTeam );
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS || !GetStaticData()->m_PerTeamVisuals[iTeam] )
		return 0;
	return GetStaticData()->m_PerTeamVisuals[iTeam]->m_AttachedModels.Count(); 
}
inline attachedmodel_t *CScriptCreatedItem::GetAttachedModelData( int iTeam, int iIdx )
{
	iTeam = GetBestVisualTeamData( iTeam );
	Assert( GetStaticData()->m_PerTeamVisuals[iTeam] );
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS || !GetStaticData()->m_PerTeamVisuals[iTeam] )
		return NULL;

	Assert( iIdx < GetStaticData()->m_PerTeamVisuals[iTeam]->m_AttachedModels.Count() );
	if ( iIdx >= GetStaticData()->m_PerTeamVisuals[iTeam]->m_AttachedModels.Count() )
		return NULL;

	return &GetStaticData()->m_PerTeamVisuals[iTeam]->m_AttachedModels[iIdx];
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
inline int	CScriptCreatedItem::GetNumAttachedParticles( int iTeam ) 
{ 
	iTeam = GetBestVisualTeamData( iTeam );
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS || !GetStaticData()->m_PerTeamVisuals[iTeam] )
		return 0;
	return GetStaticData()->m_PerTeamVisuals[iTeam]->m_AttachedParticles.Count(); 
}
inline attachedparticlesystem_t *CScriptCreatedItem::GetAttachedParticleData( int iTeam, int iIdx )
{
	iTeam = GetBestVisualTeamData( iTeam );
	Assert( GetStaticData()->m_PerTeamVisuals[iTeam] );
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS || !GetStaticData()->m_PerTeamVisuals[iTeam] )
		return NULL;

	Assert( iIdx < GetStaticData()->m_PerTeamVisuals[iTeam]->m_AttachedParticles.Count() );
	if ( iIdx >= GetStaticData()->m_PerTeamVisuals[iTeam]->m_AttachedParticles.Count() )
		return NULL;

	return &GetStaticData()->m_PerTeamVisuals[iTeam]->m_AttachedParticles[iIdx];
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
inline const char *CScriptCreatedItem::GetMaterialOverride( int iTeam )
{
	iTeam = GetBestVisualTeamData( iTeam );
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS || !GetStaticData()->m_PerTeamVisuals[iTeam] )
		return NULL;
	return GetStaticData()->m_PerTeamVisuals[iTeam]->pszMaterialOverride;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
inline int CScriptCreatedItem::GetHiddenParentBodygroup( int iTeam )
{
	iTeam = GetBestVisualTeamData( iTeam );
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS || !GetStaticData()->m_PerTeamVisuals[iTeam] )
		return -1;
	return GetStaticData()->m_PerTeamVisuals[iTeam]->iHideParentBodyGroup;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
inline int CScriptCreatedItem::GetSkin( int iTeam )
{
	iTeam = GetBestVisualTeamData( iTeam );
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS || !GetStaticData()->m_PerTeamVisuals[iTeam] )
		return -1;
	return GetStaticData()->m_PerTeamVisuals[iTeam]->iSkin;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
inline const char *CScriptCreatedItem::GetCustomSound( int iTeam, int iSound )
{
	iTeam = GetBestVisualTeamData( iTeam );
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS || !GetStaticData()->m_PerTeamVisuals[iTeam] )
		return NULL;
	if ( iSound < 0 || iSound >= MAX_VISUALS_CUSTOM_SOUNDS )
		return NULL;
	return GetStaticData()->m_PerTeamVisuals[iTeam]->pszCustomSounds[iSound];
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
inline const char *CScriptCreatedItem::GetWeaponReplacementSound( int iTeam, WeaponSound_t iSound )
{
	iTeam = GetBestVisualTeamData( iTeam );
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS || !GetStaticData()->m_PerTeamVisuals[iTeam] )
		return NULL;
	if ( iSound < 0 || iSound >= NUM_SHOOT_SOUND_TYPES )
		return NULL;
	return GetStaticData()->m_PerTeamVisuals[iTeam]->pszWeaponSoundReplacements[iSound];
}
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
inline int CScriptCreatedItem::GetBestVisualTeamData( int iTeam )
{
	Assert( iTeam >= 0 && iTeam < TEAM_VISUAL_SECTIONS );
	// If we don't have data for the specified team, try to fall back to the base
	if ( (iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS) || (iTeam > 0 && !GetStaticData()->m_PerTeamVisuals[iTeam]) )
		return 0;
	return iTeam;
}

// Utility function to convert datafile strings to ints.
int StringFieldToInt( const char *szValue, const char **pValueStrings, int iNumStrings );


#endif // PERSISTENT_ITEMS_H
