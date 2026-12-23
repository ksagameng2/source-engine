//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: EconItemFactory: Manages rolling for items requested by the game server
//
//=============================================================================

#ifndef ECONITEMFACTORY_H
#define ECONITEMFACTORY_H
#ifdef _WIN32
#pragma once
#endif

class CEconItem;
class CEconGameAccount;

namespace GCSDK
{
	class CGCSharedObjectCache;
}

#include "game_item_schema.h"

//-----------------------------------------------------------------------------
// CEconItemFactory
// Factory responsible for rolling random items
//-----------------------------------------------------------------------------
class CEconItemFactory
{
public:
	CEconItemFactory( );
	virtual ~CEconItemFactory() { }

	virtual void InitPostSchema( void ) { return; }

	// Gets a pointer to the underlying item schema the factory is using
	GameItemSchema_t &GetSchema() { return m_schema; }

	// Create a random item based on the incoming item selection criteria
	virtual CEconItem *CreateRandomItem( const CEconGameAccount *pGameAccount, const CItemSelectionCriteria &criteria );
	virtual CEconItem *CreateRandomItem( GCSDK::CGCSharedObjectCache *pUserSOCache, const CItemSelectionCriteria &criteria );

	// Create an item from a specific definition index
	CEconItem *CreateSpecificItem( const CEconGameAccount *pGameAccount, uint16 usDefinitionIndex ) ;
	CEconItem *CreateSpecificItem( GCSDK::CGCSharedObjectCache *pUserSOCache, uint16 usDefinitionIndex ) ;

	uint64 GetNextID() { return m_ulNextObjID++; }

	bool BYieldingInit();

#ifdef DBGFLAG_VALIDATE
	virtual void Validate( CValidator &validator, const char *pchName )
	{
		VALIDATE_SCOPE();
		ValidateObj( m_schema );
	}
#endif // DBGFLAG_VALIDATE

	static uint32					 sRollItemLevel( const CEconItemDefinition *pData );

	virtual uint32					 RunAttribCustomValueGenerator( const CEconGameAccount *pGameAccount, float flBaseValue, const char *pszCustomGen ) const;

protected:
	// Functions to create random items
	int32							 RollItemQuality( ) const;
	CEconItemDefinition				*RollItemDefinition( const CItemSelectionCriteria &criteria );
	virtual void					 AddStaticAttributesToItem( const CEconGameAccount *pGameAccount, CEconItem *pItem );
	uint32							 RollNumCustomAttributes( int32 nQuality, uint32 unItemLevel ) const;
	float							 RollAttributeValue( CEconItemAttributeDefinition *pAttribute ) const;

	// The schema this factory uses to create items
	GameItemSchema_t m_schema;

private:

	// the next item ID to give out
	uint64 m_ulNextObjID;
};


//-----------------------------------------------------------------------------
// CTFEconItemFactory
// TF2 specific factory responsible for rolling random items
//-----------------------------------------------------------------------------
class CTFEconItemFactory : public CEconItemFactory
{
public:
	CTFEconItemFactory( );
	virtual ~CTFEconItemFactory() { }

	enum attrib_effect_types_t
	{
		ATTRIB_EFFECT_NEUTRAL = 0,
		ATTRIB_EFFECT_POSITIVE,
		ATTRIB_EFFECT_NEGATIVE,

		NUM_EFFECT_TYPES,
	};

public:
	virtual void					InitPostSchema( void );
	virtual CEconItem			   *CreateRandomItem( const CEconGameAccount *pGameAccount, const CItemSelectionCriteria &criteria );
	virtual uint32					RunAttribCustomValueGenerator( const CEconGameAccount *pGameAccount, float flBaseValue, const char *pszCustomGen ) const;

	static int						AttributeScoreListLess( const int *pLhs, const int *pRhs );

protected:
	uint32							RollItemLevel( ) const;
	int32							GetItemQualityFromLevel( uint32 iLevel );
	
#ifdef DBGFLAG_VALIDATE
	virtual void Validate( CValidator &validator, const char *pchName )
	{
		VALIDATE_SCOPE();
		CEconItemFactory::Validate( validator, pchName );
		ValidateObj( m_mapAttribScores );
		ValidateObj( m_mapAttribEffectTypes );
		ValidateObj( m_mapAttribClassMatches );
	}
#endif // DBGFLAG_VALIDATE

private:
	// Precomputed list of data for attributes. Matches indices in the schema attribute definitions.
	CUtlMap< int, int >				m_mapAttribScores;
	CUtlMap< int, int >				m_mapAttribEffectTypes;
	CUtlMap< int, int >				m_mapAttribClassMatches;
};

#endif //ECONITEMFACTORY_H
