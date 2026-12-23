//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: PersistentItemSchema: Defines a schema for persistent items
//
//=============================================================================

#ifndef PERSISTENTITEMSCHEMA_H
#define PERSISTENTITEMSCHEMA_H
#ifdef _WIN32
#pragma once
#endif

#include "KeyValues.h"
#include "item_selection_criteria.h"

class CPersistentItemSchema;


//-----------------------------------------------------------------------------
// CPersistentItemDefinition
// Template Definition of a randomly created item
//-----------------------------------------------------------------------------
class CPersistentQualityDefinition
{
public:
	CPersistentQualityDefinition( void );
	CPersistentQualityDefinition( const CPersistentQualityDefinition &that );
	CPersistentQualityDefinition &operator=( const CPersistentQualityDefinition& rhs );

	~CPersistentQualityDefinition( void ) { }

	bool		BInitFromKV( KeyValues *pKVItem, const CPersistentItemSchema &schema, CUtlVector<CUtlString> *pVecErrors = NULL );

	int32		GetDBValue( void ) const			{ return m_nValue; }
	const char	*GetName( void ) const				{ return !m_strName.IsEmpty() ? m_strName.String() : "unknown"; }
	uint32		GetWeight( void ) const				{ return m_unWeight; }
	uint32		GetMinAttributes( void ) const		{ return m_unMinAttrs; }
	uint32		GetMaxAttributes( void ) const		{ return m_unMaxAttrs; }
	uint32		GetLevelsPerAttrRoll( void ) const	{ return m_unLevelsPerChance; }
	bool		GetRequiresExplicitMatches( void ) const { return m_bExplicitMatchesOnly; }
	uint32		GetMinLevel( void ) const			{ return m_unMinLevel; }
	uint32		GetMaxLevel( void ) const			{ return m_unMaxLevel; }

#ifdef DBGFLAG_VALIDATE
	void Validate( CValidator &validator, const char *pchName )
	{
		VALIDATE_SCOPE();
		ValidateObj( m_strName );
	}
#endif // DBGFLAG_VALIDATE

private:

	// The value that the game/DB will know this quality by
	int32		m_nValue;

	// The English name of the quality
	CUtlString	m_strName; 

	// The weight used for choosing the quality. The higher the weight, the more likely it will be chosen.
	uint32		m_unWeight; 

	// The minimum number of attributes allowed on an item of this quality
	uint32		m_unMinAttrs; 

	// The maximum number of attributes allowed on an item of this quality
	uint32		m_unMaxAttrs; 

	// For each n levels the item has, it can have an additional attribute
	uint32		m_unLevelsPerChance; 

	// Whether or not items chosen to be of this quality only match item definitions that are explicitly defined as being of this quality
	bool		m_bExplicitMatchesOnly;

	// In TF, these levels correspond to the min/max item level that these qualities can match to
	uint32		m_unMinLevel;
	uint32		m_unMaxLevel;
};


//-----------------------------------------------------------------------------
// CPersistentAttributeDefinition
// Template definition of a randomly created attribute
//-----------------------------------------------------------------------------
class CPersistentAttributeDefinition
{
public:
	CPersistentAttributeDefinition( void );
	CPersistentAttributeDefinition( const CPersistentAttributeDefinition &that );
	CPersistentAttributeDefinition &operator=( const CPersistentAttributeDefinition& rhs );

	~CPersistentAttributeDefinition( void );

	bool	BInitFromKV( KeyValues *pKVAttribute, const CPersistentItemSchema &schema, CUtlVector<CUtlString> *pVecErrors = NULL );

	int32		GetDefinitionIndex( void ) const	{ return m_nDefIndex; }
	// Attribute name referenced in the db.
	const char	*GetDefinitionName( void ) const	{ return m_pKVAttribute->GetString( "name" ); }
	// Items specify a list of keys that describe the kinds of attributes that can be attached to them.
	// This contains the key that this attribute needs to see in the item's list to be able to contain this attribute.
	const char	*GetGroupName( void ) const			{ return m_pKVAttribute->GetString( "group" ); }
	uint32		GetMinLevel( void ) const			{ return m_unMinAttributeLevel; }
	uint32		GetMaxLevel( void ) const			{ return m_unMaxAttributeLevel; }
	float		GetMinValue( void ) const			{ return m_flMinValue; }
	float		GetMaxValue( void ) const			{ return m_flMaxValue; }
	KeyValues	*GetRawDefinition( void ) const		{ return m_pKVAttribute; }

	const CUtlVector<int> &GetIncompatileAttrIndices( void ) const { return m_vecIncompatibleAttrs; }

#ifdef DBGFLAG_VALIDATE
	void Validate( CValidator &validator, const char *pchName )
	{
		VALIDATE_SCOPE();
		ValidateObj( m_vecIncompatibleAttrs );
		ValidatePtr( m_pKVAttribute );
	}
#endif // DBGFLAG_VALIDATE

private:
	// The raw keyvalues for this attribute definition.
	KeyValues	*m_pKVAttribute;

	// Required valued from m_pKVAttribute:

	// The number used to refer to this definition in the DB
	int32		m_nDefIndex;

	// These values specify the range of item levels that an item must be within to be able to contain this attribute.
	uint32		m_unMinAttributeLevel;
	uint32		m_unMaxAttributeLevel;

	// These values specify the range of the value of this attribute whenever it's instanced.
	float		m_flMinValue;
	float		m_flMaxValue;

	// This vector specifies a list of attributes that cannot be on the same
	// item with this attribute
	CUtlVector<int> m_vecIncompatibleAttrs;
};


//-----------------------------------------------------------------------------
// CPersistentItemDefinition
// Template Definition of a randomly created item
//-----------------------------------------------------------------------------
class CPersistentItemDefinition
{
public:
	CPersistentItemDefinition( void );
	CPersistentItemDefinition( const CPersistentItemDefinition &that );
	CPersistentItemDefinition &operator=( const CPersistentItemDefinition& rhs );

	~CPersistentItemDefinition( void );

	bool		BInitFromKV( KeyValues *pKVItem, const CPersistentItemSchema &schema, CUtlVector<CUtlString> *pVecErrors = NULL );

	int32		GetDefinitionIndex( void ) const	{ return m_nDefIndex; }
	bool		BEnabled( void ) const				{ return m_bEnabled; }
	// Get the db identifier for this definition
	const char	*GetDefinitionName( void ) const	{ return m_pKVItem->GetString( "name" ); }
	uint32		GetMinLevel( void ) const			{ return m_unMinItemLevel; }
	uint32		GetMaxLevel( void ) const			{ return m_unMaxItemLevel; }
	int32		GetQuality( void ) const			{ return m_nItemQuality; }
	KeyValues	*GetRawDefinition( void ) const		{ return m_pKVItem; }
	const CUtlVector<int> &GetAllowedAttributes( void ) const	{ return m_vecAllowedAttributes; }

#ifdef DBGFLAG_VALIDATE
	void Validate( CValidator &validator, const char *pchName )
	{
		VALIDATE_SCOPE();
		ValidateObj( m_vecAllowedAttributes );
		ValidatePtr( m_pKVItem );
	}
#endif // DBGFLAG_VALIDATE

private:
	// Pointer to the raw KeyValue definition of the item
	KeyValues *	m_pKVItem;

	// Required values from m_pKVItem:

	// The number used to refer to this definition in the DB
	int32		m_nDefIndex;

	// False if this definition has been turned off and we're not using it to generate items
	bool		m_bEnabled;

	// These values specify the range of item levels that an item based off this definition can be generated within.
	uint32		m_unMinItemLevel;
	uint32		m_unMaxItemLevel;

	// This specifies an item quality that items from this definition must be set to. Used mostly to specify unique item definitions.
	int32		m_nItemQuality;

	//The attributes that can be attached to this item
	CUtlVector<int> m_vecAllowedAttributes;
};


//-----------------------------------------------------------------------------
// CTimedItemRewardDefinition
// Describes a periodic item reward
//-----------------------------------------------------------------------------
class CTimedItemRewardDefinition
{
public:
	CTimedItemRewardDefinition( void );
	CTimedItemRewardDefinition( const CTimedItemRewardDefinition &that );
	CTimedItemRewardDefinition &operator=( const CTimedItemRewardDefinition& rhs );

	~CTimedItemRewardDefinition( void ) { }

	bool		BInitFromKV( KeyValues *pKVTimedReward, const CPersistentItemSchema &schema, CUtlVector<CUtlString> *pVecErrors = NULL );

	// Get the db identifier for this definition
	uint32		GetFrequency( void ) const			{ return m_unFreq; }
	float		GetChance( void ) const				{ return m_flChance; }
	const CItemSelectionCriteria &GetCriteria( void ) const		{ return m_criteria; }

#ifdef DBGFLAG_VALIDATE
	void Validate( CValidator &validator, const char *pchName )
	{
		VALIDATE_SCOPE();
		ValidateObj( m_criteria );
	}
#endif // DBGFLAG_VALIDATE

private:
	// Frequency of how often the item is awarded
	uint32		m_unFreq;

	// The chance, between 0 and 1, that the item is rewarded
	float		m_flChance;

	// The criteria to use to select the item to reward
	CItemSelectionCriteria m_criteria;
};


//-----------------------------------------------------------------------------
// CPersistentItemSchema
// Defines the way persistent items can be used in a game
//-----------------------------------------------------------------------------
class CPersistentItemSchema
{
public:
	CPersistentItemSchema(  );
	CPersistentItemSchema( const CPersistentItemSchema &that );
	CPersistentItemSchema &operator=( const CPersistentItemSchema & rhs );
	~CPersistentItemSchema( void ) { Reset(); };

	// Setup & parse in the item data files.
	bool		BInit( KeyValues *pKVRawDefinition, CUtlVector<CUtlString> *pVecErrors = NULL );

	// Accessors to the base properties
	uint32		GetMinLevel() const						{ return m_unMinLevel; }
	uint32		GetMaxLevel() const						{ return m_unMaxLevel; }
	uint32		GetSumQualityWeights() const			{ return m_unSumQualityWeights; }

	// Accessors to the underlying sections
	const CUtlMap<int, CPersistentQualityDefinition, int > &GetQualityDefinitionMap() const { return m_mapQualities; }
	const CUtlMap<int, CPersistentItemDefinition, int > &GetItemDefinitionMap() const { return m_mapItems; }
	const CUtlMap<int, CPersistentAttributeDefinition, int > &GetAttributeDefinitionMap() const { return m_mapAttributes; }
	const CUtlVector<CTimedItemRewardDefinition> &GetTimedRewards() const { return m_vecTimedRewards; }

	// Common lookup methods
	bool BGetItemQualityFromName( const char *pchName, int32 *nQuality ) const;
	const CPersistentQualityDefinition *GetQualityDefinition( int nQuality ) const;
	const CPersistentItemDefinition *GetItemDefinition( int iItemIndex ) const;
	const CPersistentAttributeDefinition *GetAttributeDefinition( int iAttribIndex ) const;
	bool BCanGSCreateItems( uint32 unIP ) const;

#ifdef DBGFLAG_VALIDATE
	void Validate( CValidator &validator, const char *pchName );
#endif // DBGFLAG_VALIDATE

private:
	void Reset( void );

	bool BInitQualities( KeyValues *pKVAttributes, CUtlVector<CUtlString> *pVecErrors );
	bool BInitAttributes( KeyValues *pKVAttributes, CUtlVector<CUtlString> *pVecErrors );
	bool BInitItems( KeyValues *pKVAttributes, CUtlVector<CUtlString> *pVecErrors );
	bool BInitTimedRewards( KeyValues *pKVTimeRewards, CUtlVector<CUtlString> *pVecErrors );

	// Allowable range of item levels for this app
	uint32			m_unMinLevel;
	uint32			m_unMaxLevel;

	// Total value of all the weights of the qualities
	uint32			m_unSumQualityWeights;

	// Contains the list of item definitions read in from all data files.
	CUtlMap<int, CPersistentQualityDefinition, int >		m_mapQualities;

	// Contains the list of item definitions read in from all data files.
	CUtlMap<int, CPersistentItemDefinition, int >		m_mapItems;

	// Contains the list of attribute definitions read in from all data files.
	CUtlMap<int, CPersistentAttributeDefinition, int >	m_mapAttributes;

	// List of events that award items based on time played
	CUtlVector<CTimedItemRewardDefinition>	m_vecTimedRewards;
};


#endif //PERSISTENTITEMSCHEMA_H
