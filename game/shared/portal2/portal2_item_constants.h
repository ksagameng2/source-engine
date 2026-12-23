//====== Copyright 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef PORTAL2ITEMCONSTANTS_H		// ECON_ITEM_CONSTANTS_H is used by src/common/econ_item_view.h
#define PORTAL2ITEMCONSTANTS_H
#ifdef _WIN32
#pragma once
#endif

//-----------------------------------------------------------------------------
// Purpose: Slots for items within loadouts
//-----------------------------------------------------------------------------
enum loadout_positions_t
{
	LOADOUT_POSITION_INVALID = -1,

	// Weapons & Equipment
	LOADOUT_POSITION_HEAD,
	LOADOUT_POSITION_MISC,
	LOADOUT_POSITION_GESTURE,
	LOADOUT_POSITION_SKIN,

	LOADOUT_POSITION_COUNT,
};


enum
{
	PORTAL2_WPN_TYPE_PRIMARY = 0,
	PORTAL2_WPN_TYPE_SECONDARY,
	PORTAL2_WPN_TYPE_MELEE,
	PORTAL2_WPN_TYPE_GRENADE,
	PORTAL2_WPN_TYPE_BUILDING,
	PORTAL2_WPN_TYPE_PDA,
	PORTAL2_WPN_TYPE_ITEM1,
	PORTAL2_WPN_TYPE_ITEM2,
	PORTAL2_WPN_TYPE_HEAD,
	PORTAL2_WPN_TYPE_MISC,

	PORTAL2_WPN_TYPE_COUNT,
};


inline bool IsWearableSlot( int iSlot ) 
{
	return true;	// All items are wearables in Portal 2
}
inline bool SlotContainsBaseItems( int iSlot )
{
	return false;	// There are no base items in Portal 2
}

// The total number of loadouts to track for each player.
#define LOADOUT_COUNT					(2+1)	// Portal's 2 bots. 0th Bot is undefined.

//-----------------------------------------------------------------------------
// The maximum number of presets per class - Portal doesn't actually use all 10
// right now, though.
//-----------------------------------------------------------------------------
#define MAX_LOADOUT_PRESET_COUNT	10


#endif // PORTAL2ITEMCONSTANTS_H