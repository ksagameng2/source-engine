//========= Copyright (c), Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "econ/game_item_schema.h"
#include "schemainitutils.h"

#ifndef GC_DLL
	#include "econ/econ_item_system.h"
#else
	#include "econ_item_view.h"
#endif // !GC_DLL


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortal2ItemDefinition::BInitFromKV( KeyValues *pKVItem, CEconItemSchema &schemaa, CUtlVector<CUtlString> *pVecErrors )
{
	CEconItemDefinition::BInitFromKV( pKVItem, schemaa, pVecErrors );

	// Our superclass should initialize our raw definition, including any prefab work.
	KeyValues *pKVInitValues = GetRawDefinition();
	Assert( pKVInitValues );

	CPortal2ItemSchema *pSchema = GetItemSchema();

	// Get the default loadout slot
	m_iDefaultLoadoutSlot = StringFieldToInt( pKVInitValues->GetString("item_slot"), pSchema->GetLoadoutStrings() );
	for ( int i = 0; i < LOADOUT_COUNT; i++ )
	{
		m_iLoadoutSlots[i] = LOADOUT_POSITION_INVALID;
	}

	// Class usability--use our copy of kv item
	KeyValues *pClasses = pKVInitValues->FindKey( "used_by_classes" );
	if ( pClasses )
	{
		m_vbClassUsability.ClearAll();

		KeyValues *pKVClass = pClasses->GetFirstSubKey();
		while ( pKVClass )
		{
			int iClass = StringFieldToInt( pKVClass->GetName(), pSchema->GetClassUsabilityStrings() );
			if ( iClass > -1 )
			{
				m_vbClassUsability.Set(iClass);
				m_iLoadoutSlots[iClass] = m_iDefaultLoadoutSlot;

				// If the value is "1", the class uses this item in the default loadout slot.
				const char *pszValue = pKVClass->GetString();
				if ( pszValue[0] != '1' )
				{
					int iSlot = StringFieldToInt( pszValue, pSchema->GetLoadoutStrings() );
					Assert( iSlot != -1 );
					if ( iSlot != -1 )
					{
						m_iLoadoutSlots[iClass] = iSlot;
					}
				}
			}

			pKVClass = pKVClass->GetNextKey();
		}

		// add "all_class" if applicable
		if ( CanBeUsedByAllClasses() )
		{
			KeyValues *pKVAllClassKey = new KeyValues( "all_class", "all_class", "1" );
			pClasses->AddSubKey( pKVAllClassKey );
		}
	}

	// Verify that no items are set up to be equipped in a wearable slot for some classes and a
	// non-wearable slot other times. "Is this in a wearable slot?" is used to determine whether
	// or not content can be allowed to stream, so we don't allow an item to overlap.
	bool bHasAnyWearableSlots = false,
		 bHasAnyNonwearableSlots = false;

	for ( int i = 0; i < LOADOUT_COUNT; i++ )
	{
		if ( m_iLoadoutSlots[i] != LOADOUT_POSITION_INVALID )
		{
			const bool bThisIsWearableSlot = IsWearableSlot( m_iLoadoutSlots[i] );

			(bThisIsWearableSlot ? bHasAnyWearableSlots : bHasAnyNonwearableSlots) = true;
		}
	}

	SCHEMA_INIT_CHECK(
		!(bHasAnyWearableSlots && bHasAnyNonwearableSlots),
		CFmtStr( "Item definition %i \"%s\" used in both wearable and not wearable slots!", GetDefinitionIndex(), GetItemBaseName() ) );

	// "anim_slot"
	m_iAnimationSlot = -1;
	const char *pszAnimSlot = pKVInitValues->GetString("anim_slot");
	if ( pszAnimSlot && pszAnimSlot[0] )
	{
		if ( Q_stricmp(pszAnimSlot, "FORCE_NOT_USED") == 0 )
		{
			m_iAnimationSlot = -2;
		}
		else
		{
			m_iAnimationSlot = StringFieldToInt( pszAnimSlot, pSchema->GetWeaponTypeSubstrings() );
		}
	}

	// Initialize player display model.
	for ( int i = 0; i < LOADOUT_COUNT; i++ )
	{
		m_pszPlayerDisplayModel[i] = NULL;
	}

	// "model_player_per_class"
	KeyValues *pPerClassModels = pKVInitValues->FindKey( "model_player_per_class" );
	if ( pPerClassModels )
	{
		for ( int i = 1; i < LOADOUT_COUNT; i++ )
		{
			m_pszPlayerDisplayModel[i] = pPerClassModels->GetString( pSchema->GetClassUsabilityStrings()[i], NULL );

			if ( m_pszPlayerDisplayModel[0] == NULL )
			{
				m_pszPlayerDisplayModel[0] = m_pszPlayerDisplayModel[i];
			}
		}
	}

	// Stomp duplicate properties.
	if ( !m_pszPlayerDisplayModel[0] )
	{
		m_pszPlayerDisplayModel[0] = GetBasePlayerDisplayModel();
	}

	return SCHEMA_INIT_SUCCESS();
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortal2ItemDefinition::BInitFromTestItemKVs( int iNewDefIndex, KeyValues *pKVItem, CEconItemSchema &schemaa )
{
	if ( !CEconItemDefinition::BInitFromTestItemKVs( iNewDefIndex, pKVItem, schemaa ) )
		return false;

	// Use the tester's class usage choices, even when testing existing items
	m_vbClassUsability.ClearAll();
	int iClassUsage = pKVItem->GetInt( "class_usage", 0 );
	for ( int i = 0; i < LOADOUT_COUNT; i++ )
	{
		if ( iClassUsage & (1 << i) || (iClassUsage & 1) )
		{
			m_vbClassUsability.Set(i);
			m_iLoadoutSlots[i] = m_iDefaultLoadoutSlot;
		}
	}

	// Initialize player display model.
	for ( int i = 0; i < LOADOUT_COUNT; i++ )
	{
		m_pszPlayerDisplayModel[i] = NULL;
	}

	// "model_player_per_class"
	KeyValues *pPerClassModels = pKVItem->FindKey( "model_player_per_class" );
	for ( int i = 1; i < LOADOUT_COUNT; i++ )
	{
		if ( pPerClassModels )
		{
			m_pszPlayerDisplayModel[i] = pPerClassModels->GetString( ((CPortal2ItemSchema&)schemaa).GetClassUsabilityStrings()[i], NULL );

			if ( m_pszPlayerDisplayModel[0] == NULL )
			{
				m_pszPlayerDisplayModel[0] = m_pszPlayerDisplayModel[i];
			}
		}
	}

	// Stomp duplicate properties.
	if ( !m_pszPlayerDisplayModel[0] )
	{
		m_pszPlayerDisplayModel[0] = GetBasePlayerDisplayModel();
	}

	return true;
}
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2ItemDefinition::CopyPolymorphic( const CEconItemDefinition *pSourceDef )
{
	Assert( dynamic_cast<const CPortal2ItemDefinition *>( pSourceDef ) != NULL );

	*this = *(const CPortal2ItemDefinition *)pSourceDef;
}


#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CPortal2ItemDefinition::GeneratePrecacheModelStrings( bool bDynamicLoad, CUtlVector<const char *> *out_pVecModelStrings )
{
	Assert( out_pVecModelStrings );

	// Is this definition supposed to use dynamic-loaded content or precache it?
	if ( !bDynamicLoad || !IsContentStreamable() )
	{
		// Parent class base meshes, if relevant.
		CEconItemDefinition::GeneratePrecacheModelStrings( bDynamicLoad, out_pVecModelStrings );

		// Per-class models.
		for ( int i = 0; i < LOADOUT_COUNT; i++ )
		{
			const char *pszModel = GetPlayerDisplayModel(i);
			if ( pszModel && pszModel[0] )
			{
				out_pVecModelStrings->AddToTail( pszModel );
			}
		}

		const char *pszModel = GetWorldDisplayModel();
		if ( pszModel && pszModel[0] )
		{
			out_pVecModelStrings->AddToTail( pszModel );
		}
	}
}

#endif // defined(CLIENT_DLL) || defined(GAME_DLL)

//-----------------------------------------------------------------------------
// Purpose: Return the load-out slot that this item must be placed into
//-----------------------------------------------------------------------------
int CPortal2ItemDefinition::GetLoadoutSlot( int iLoadoutClass ) const
{
	if ( iLoadoutClass <= 0 || iLoadoutClass >= LOADOUT_COUNT )
		return m_iDefaultLoadoutSlot;

	return m_iLoadoutSlots[iLoadoutClass];
}

#ifndef GC_DLL
//-----------------------------------------------------------------------------
// Purpose: Returns true if this item is in a wearable slot, or is acting as a wearable
//-----------------------------------------------------------------------------
bool CPortal2ItemDefinition::IsAWearable() const
{
	if ( IsWearableSlot( GetDefaultLoadoutSlot() ) )
		return true;

	if ( IsActingAsAWearable() )
		return true;

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Returns true if the content for this item view should be streamed. If false,
//			it should be preloaded.
//-----------------------------------------------------------------------------
ConVar item_enable_content_streaming( "item_enable_content_streaming", "0", FCVAR_DEVELOPMENTONLY | FCVAR_REPLICATED );

bool CPortal2ItemDefinition::IsContentStreamable() const
{
	if ( !IsAWearable() )
		return false;

	return item_enable_content_streaming.GetBool()
		&& CEconItemDefinition::IsContentStreamable();
}
#endif // !GC_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2ItemDefinition::FilloutSlotUsage( CBitVec<LOADOUT_COUNT> *pBV ) const
{
	pBV->ClearAll();

	for ( int i = 0; i < LOADOUT_COUNT; i++ )
	{
		if ( m_iLoadoutSlots[i] == LOADOUT_POSITION_INVALID )
			continue;

		pBV->Set( m_iLoadoutSlots[i] );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortal2ItemDefinition::CanBeUsedByAllClasses( void ) const
{
	// Right now, Civilian isn't a real class, so we only have 9 classes in this check
	for ( int iClass = 1; iClass < (LOADOUT_COUNT-1); iClass++ )
	{
		if ( !CanBeUsedByClass(iClass) )
			return false;
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortal2ItemDefinition::CanBePlacedInSlot( int nSlot ) const
{
	for ( int i = 0; i < LOADOUT_COUNT; i++ )
	{
		if ( m_iLoadoutSlots[i] == nSlot )
			return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Used to convert strings to ints for class usability
const char *g_ClassUsabilityStrings[] =
{
	"undefined",
	"eggbot",		// P2BOT_PBODY
	"ballbot",		// P2BOT_ATLAS
};


// Loadout positions
const char *g_szLoadoutStrings[ /*LOADOUT_POSITION_COUNT*/ ] = 
{
	"head",		// LOADOUT_POSITION_HEAD,
	"misc",		// LOADOUT_POSITION_MISC,
	"gesture",	// LOADOUT_POSITION_GESTURE,
	"skin",		// LOADOUT_POSITION_SKIN
};


// Loadout positions used to display loadout slots to players (localized)
const char *g_szLoadoutStringsForDisplay[ /*LOADOUT_POSITION_COUNT*/ ] = 
{
	"#LoadoutSlot_Head",		// LOADOUT_POSITION_HEAD,
	"#LoadoutSlot_Misc",		// LOADOUT_POSITION_MISC,
	"#LoadoutSlot_Gesture",		// LOADOUT_POSITION_GESTURE,
	"#LoadoutSlot_Skin",		// LOADOUT_POSITION_SKIN,
};


// Weapon types
const char *g_szWeaponTypeSubstrings[PORTAL2_WPN_TYPE_COUNT] =
{
	// Weapons & Equipment
	"PRIMARY",
	"SECONDARY",
	"MELEE",
	"GRENADE",
	"BUILDING",
	"PDA",
	"ITEM1",
	"ITEM2",
	"HEAD",
	"MISC",
};


CPortal2ItemSchema::CPortal2ItemSchema()
{
	InitializeStringTable( &g_ClassUsabilityStrings[0],			ARRAYSIZE(g_ClassUsabilityStrings),			&m_vecClassUsabilityStrings );
	Assert( m_vecClassUsabilityStrings.Count() == LOADOUT_COUNT );

	InitializeStringTable( &g_szLoadoutStrings[0],				ARRAYSIZE(g_szLoadoutStrings),				&m_vecLoadoutStrings );
	Assert( m_vecLoadoutStrings.Count() <= LOADOUT_POSITION_COUNT );

	InitializeStringTable( &g_szLoadoutStringsForDisplay[0],	ARRAYSIZE(g_szLoadoutStringsForDisplay),	&m_vecLoadoutStringsForDisplay );
	Assert( m_vecLoadoutStringsForDisplay.Count() == LOADOUT_POSITION_COUNT );

	InitializeStringTable( &g_szWeaponTypeSubstrings[0],		ARRAYSIZE(g_szWeaponTypeSubstrings),		&m_vecWeaponTypeSubstrings );
	Assert( m_vecWeaponTypeSubstrings.Count() == PORTAL2_WPN_TYPE_COUNT );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2ItemSchema::InitializeStringTable( const char **ppStringTable, unsigned int unStringCount, CUtlVector<const char *> *out_pvecStringTable )
{
	Assert( ppStringTable != NULL );
	Assert( out_pvecStringTable != NULL );
	Assert( out_pvecStringTable->Count() == 0 );

	for ( unsigned int i = 0; i < unStringCount; i++ )
	{
		Assert( ppStringTable[i] != NULL );
		out_pvecStringTable->AddToTail( ppStringTable[i] );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Parses game specific items_master data.
//-----------------------------------------------------------------------------
bool CPortal2ItemSchema::BInitSchema( KeyValues *pKVRawDefinition, CUtlVector<CUtlString> *pVecErrors )
{
	return CEconItemSchema::BInitSchema( pKVRawDefinition, pVecErrors );
}
