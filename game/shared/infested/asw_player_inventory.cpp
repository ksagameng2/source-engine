//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "asw_player_inventory.h"
#include "item_creation.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"

#ifdef CLIENT_DLL
	#include "c_user_message_register.h"
	#include "hud_macros.h"
	#include "asw_persistent_marines.h"
	#include "asw_marine_profile.h"
	#include "c_asw_player.h"
	#include "c_asw_marine.h"
	#include "c_asw_marine_resource.h"
	#include "c_asw_weapon.h"
	#include "c_asw_ammo.h"
#else
	#include "asw_player.h"
	#include "asw_marine.h"
	#include "asw_weapon.h"
	#include "asw_marine_resource.h"
	#include "asw_ammo.h"
#endif
#include "asw_gamerules.h"
#include "asw_buff.h"
#include "asw_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar asw_steam_items_debug;

//-----------------------------------------------------------------------------
//	StashInventory
//-----------------------------------------------------------------------------
bool CASW_StashInventory::IsItemAllowedInPosition( CScriptCreatedItem *pItem, int iPosition )
{
	int iSlot = ASWInventoryManager()->ExtractBagSlotFromBackendPosition( iPosition );
	if ( iSlot < 0 )
		return false;

	item_scriptfile_data *pScriptData = pItem->GetStaticData();
	if ( !pScriptData )
		return false;

	KeyValues *pKV = pScriptData->pKVItem;
	if ( !pKV )
		return false;

	// all items should have an item_type now, if we don't have one, bail
	pKV = pKV->FindKey( "item_type", false );
	if ( !pKV )
		return false;

	// don't allow special abilities to be places anywhere but the hotbar slots
	if ( pKV->FindKey( "special_ability", false ) )
		return false;

	return BaseClass::IsItemAllowedInPosition( pItem, iPosition );
}


#ifdef CLIENT_DLL

void CASW_PlayerInventory::ItemHasBeenUpdated( CScriptCreatedItem *pItem )
{
	BaseClass::ItemHasBeenUpdated( pItem );	
}

#endif
