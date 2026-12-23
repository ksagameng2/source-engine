//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#ifndef ASW_PERSISTENT_ITEM_SYSTEM_H
#define ASW_PERSISTENT_ITEM_SYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "persistent_item_system.h"
#include "asw_persistent_items.h"

//==================================================================================
// ITEM SYSTEM
//==================================================================================

//-----------------------------------------------------------------------------
// Purpose: Container for all the static item definitions in the item data files
//-----------------------------------------------------------------------------
class CASWPersistentItemSystem : public CPersistentItemSystem
{
public:
	DECLARE_CLASS( CASWPersistentItemSystem, CPersistentItemSystem );

	// Return the static item data for the specified item index
	asw_item_scriptfile_data *GetASWStaticDataForItem( int iItemIndex ) 
	{ 
		UtlHashFastHandle_t hHash = m_Items.Find( Hash4( &iItemIndex ) );

		Assert( hHash != m_Items.InvalidHandle() );
		if ( hHash != m_Items.InvalidHandle() )
		{
			return static_cast<asw_item_scriptfile_data*>( m_Items[ hHash ] );
		}

		return NULL;
	}
protected:
	// create a pointer to a new instance of item_scriptfile_data or whatever our game specific item data is
	virtual item_scriptfile_data*	CreateNewItemData( void );

	// Allow games to get data from the the specified item data file and add them to our global item list
	virtual void		GetGameSpecificItemData( KeyValues *pKVItem, item_scriptfile_data *pItem );
};

CASWPersistentItemSystem *ASWItemSystem( void );

#endif // ASW_PERSISTENT_ITEM_SYSTEM_H
