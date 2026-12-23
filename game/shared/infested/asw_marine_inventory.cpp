//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "asw_marine_inventory.h"
#include "item_creation.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"

#ifdef CLIENT_DLL
	#include "c_user_message_register.h"
	#include "hud_macros.h"
	#include "hud_basechat.h"
	#include "asw_persistent_marines.h"
	#include "asw_marine_profile.h"
	#include "c_asw_player.h"
	#include "c_asw_marine.h"
	#include "c_asw_marine_resource.h"
	#include "c_asw_weapon.h"
	#include "c_asw_ammo.h"
	#include "c_asw_game_resource.h"
#else
	#include "asw_player.h"
	#include "asw_marine.h"
	#include "asw_weapon.h"
	#include "asw_marine_resource.h"
	#include "asw_ammo.h"
	#include "asw_game_resource.h"
	#include "recipientfilter.h"
#endif
#include "asw_equipment_list.h"
#include "asw_weapon_parse.h"
#include "asw_gamerules.h"
#include "asw_buff.h"
#include "asw_shareddefs.h"
#include "asw_marine_skills.h"
#include "asw_marine_profile.h"
#include "asw_persistent_items.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar asw_steam_items_debug;
extern ConVar asw_use_item_identification;

//-----------------------------------------------------------------------------
//	MarineInventory shared
//-----------------------------------------------------------------------------
bool CASW_MarineInventory::IsItemAllowedInPosition( CScriptCreatedItem *pItem, int iPosition )
{
	int iSlot = ASWInventoryManager()->ExtractBagSlotFromBackendPosition( iPosition );
	if ( iSlot < 0 )
		return false;

	// this is the end of our item slots, we can't place anything above this slot
	if ( iSlot > GetEndInventorySuitUpgradeSlot() )
		return false;

	CASWScriptCreatedItem *pASWItem = static_cast<CASWScriptCreatedItem*>(pItem);
	if ( !pASWItem )
		return false;

	asw_item_scriptfile_data *pScriptData = pASWItem->GetASWStaticData();
	if ( !pScriptData )
		return false;

	KeyValues *pKV = pScriptData->pKVItem;
	if ( !pKV )
		return false;

	// all items should have an item_type now, if we don't have one, bail
	pKV = pKV->FindKey( "item_type", false );
	if ( !pKV )
		return false;

#ifdef CLIENT_DLL
	CBaseHudChat *hudChat = CBaseHudChat::GetHudChat();
#endif //CLIENT_DLL

	bool bSuitSlot = ( iSlot >= GetStartInventorySuitUpgradeSlot() && iSlot <= GetEndInventorySuitUpgradeSlot() );
	bool bEquipSlot = ( iSlot >= GetStartInventoryEquipSlot() && iSlot <= GetEndInventoryEquipSlot() );
	bool bSuitUpgrade = pKV->GetBool( "suit_upgrade", false );
	int iSuitSlot = -1;
	if ( bSuitSlot )		// only allowed in suit upgrade slots if it's a suit upgrade
	{	
		if ( !bSuitUpgrade )
			return false;

		// specific slots
		iSuitSlot = iSlot - GetStartInventorySuitUpgradeSlot();
		const char *szRequiredKey = GetItemTypeForSuitSlot( (SuitSlotOffset_t) iSuitSlot );
		if ( szRequiredKey && !pKV->FindKey( szRequiredKey, false ) )
			return false;
	}
	else if ( bEquipSlot && bSuitUpgrade )
		return false;

	if ( iSlot > GetEndInventoryEquipSlot() )				// don't allow special abilities to be places anywhere but the hotbar slots
	{
		if ( pKV->FindKey( "special_ability", false ) )
			return false;
	}

	// check for invalid class suit pieces
	CASW_Player *pPlayer = CASW_Player::GetPlayerBySteamID( GetOwner() );
	if ( pPlayer && ASWGameResource() )
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetFirstMarineResourceForPlayer( pPlayer );
		if ( pMR )
		{
			// check marine class
			ASW_Marine_Class marineClass = pMR->GetProfile() ? pMR->GetProfile()->GetMarineClass() : MARINE_CLASS_UNDEFINED;
			if ( marineClass != MARINE_CLASS_UNDEFINED && ( bSuitSlot || bEquipSlot ) )
			{
				if ( !pASWItem->IsUsableByMarineClass( marineClass ) )
				{
#ifdef CLIENT_DLL
					if ( !hudChat )
						return false;
					int iPlayerIndex = pPlayer->entindex();
					hudChat->ChatPrintf( iPlayerIndex, CHAT_FILTER_SERVERMSG, "%s", "Your class cannot equip this item.\n" );
#endif //CLIENT_DLL
					return false;
				}
			}

			// check level
			CASW_Marine_Profile *pProfile = pMR->GetProfile();
			if ( pProfile && pProfile->GetLevel() < pASWItem->GetRequiredLevel() )
			{
				return false;
			}
		}
	}

	//	TODO: skip this for now, need to make GetFirstEmptySlot know what item it's trying to 
	//	place so it can check this function to see if the empty slot that it finds is a valid one
	//if ( iSlot < GetInventoryEquipSlots() )				// don't allow ammo to be placed in the hotbar slots
	//{
	//	if ( pKV->FindKey( "ammo", false ) )
	//		return false;
	//}

	return BaseClass::IsItemAllowedInPosition( pItem, iPosition );
}

void CASW_MarineInventory::SetPersistentMarineID( int iPersistentMarineID )
{
	m_iPersistentMarineID = iPersistentMarineID;
	SetBag( BAG_MARINES_START + iPersistentMarineID );
}

void CASW_MarineInventory::InventoryReceived( EItemRequestResult eResult, int iItems )
{
	BaseClass::InventoryReceived( eResult, iItems );	

	ASWInventoryManager()->ItemLog( "%s CASW_MarineInventory::InventoryReceived.  Bag %d Num items = %d\n", IsServerDll() ? "Server" : "Client", GetBag(), GetItemCount() );

#ifdef GAME_DLL
	/*if ( m_bMovingBeltItemsToBackpack )
	{
		m_bMovingBeltItemsToBackpack = false;
		MoveBeltItemsToBackpack();
	}*/
	Msg( "Marine Inventory received\n" );
	if ( GetMarineResource() && GetMarineResource()->GetProfile() && GetMarineResource()->GetProfile()->m_bFreshRecruit )
	{
		AddStartingWeapons( GetMarineResource(), true );
	}
	else if ( GetMarineResource() )
	{
		Msg( "  Marine resource isn't a fresh recruit\n" );
	}
	else
	{
		Msg( "  No marine resource!\n" );
	}
#else

#endif
}

#ifdef CLIENT_DLL

//-----------------------------------------------------------------------------
//	MarineInventory Client
//-----------------------------------------------------------------------------
CASW_MarineInventory::CASW_MarineInventory( int iPersistentMarineID ) //: BaseClass()
{
	SetPersistentMarineID( iPersistentMarineID );
}

void CASW_MarineInventory::ItemHasBeenUpdated( CScriptCreatedItem *pItem )
{
	BaseClass::ItemHasBeenUpdated( pItem );

	if ( pItem )
	{
		ASWInventoryManager()->ItemLog( "CASW_MarineInventory::ItemHasBeenUpdated itemID = %I64d name = %s\n", pItem->GetGlobalIndex(), pItem->GetItemNameAscii() );
	}
	else
	{
		ASWInventoryManager()->ItemLog( "CASW_MarineInventory::ItemHasBeenUpdated but item is NULL\n" );
	}
}

CASW_MarineInventory* CASW_InventoryManager::GetMarineInventory( int iPersistentMarineID )
{
	if ( iPersistentMarineID == -1 || !SteamClient() || !steamapicontext )
		return NULL;

	for ( int i = 0 ; i < m_MarineInventory.Count() ; i++ )
	{
		if ( m_MarineInventory[i]->GetPersistentMarineID() == iPersistentMarineID )
			return m_MarineInventory[i];
	}

	// need to make the inventory for this marine
	CASW_MarineInventory *pInventory = new CASW_MarineInventory( iPersistentMarineID );
	m_MarineInventory.AddToTail( pInventory );

	// have steam fill in the new inventory
	CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
	ASWInventoryManager()->SteamRequestInventory( pInventory, steamID );

	return pInventory;
}

void asw_move_all_items_to_backpack_f()
{
	CASW_Marine_Profile *pProfile = ASWPersistentMarines()->GetCurrentPersistentMarine();
	if ( !pProfile )
		return;

	CASW_MarineInventory *pMarineInventory = ASWInventoryManager()->GetMarineInventory( pProfile->GetPersistentMarineID() );
	if ( !pMarineInventory )
		return;

	pMarineInventory->MoveItemsToBackpack( MTB_ALL );
}

ConCommand asw_move_all_items_to_backpack( "asw_move_all_items_to_backpack", asw_move_all_items_to_backpack_f, "Moves all equipment from your currently selected persistent marine's loadout to the backpack", 0);

#else

//-----------------------------------------------------------------------------
//	MarineInventory Server
//-----------------------------------------------------------------------------
CASW_MarineInventory::CASW_MarineInventory()
{
	m_iPersistentMarineID = -1;
	//m_bMovingBeltItemsToBackpack = false;
}

const char* CASW_MarineInventory::GetDefaultHelmetFor( CASW_Marine *pMarine )
{
	return "suit_default_head";
}

const char* CASW_MarineInventory::GetDefaultLegsFor( CASW_Marine *pMarine )
{
	if ( pMarine && pMarine->GetMarineProfile() )
	{
		switch ( pMarine->GetMarineProfile()->GetMarineClass() )
		{
		case MARINE_CLASS_NCO: return "suit_legs_officer_0";
		case MARINE_CLASS_SPECIAL_WEAPONS: return "suit_legs_sw_0";
		case MARINE_CLASS_MEDIC: return "suit_legs_medic_0";
		case MARINE_CLASS_TECH: return "suit_legs_tech_0";
		}
	}
	return "suit_legs_officer_0";
}

const char* CASW_MarineInventory::GetDefaultShouldersFor( CASW_Marine *pMarine )
{
	if ( pMarine && pMarine->GetMarineProfile() )
	{
		switch ( pMarine->GetMarineProfile()->GetMarineClass() )
		{
		case MARINE_CLASS_NCO: return "suit_shoulders_officer_0";
		case MARINE_CLASS_SPECIAL_WEAPONS: return "suit_shoulders_sw_0";
		case MARINE_CLASS_MEDIC: return "suit_shoulders_medic_0";
		case MARINE_CLASS_TECH: return "suit_shoulders_tech_0";
		}
	}
	return "suit_shoulders_officer_0";
}

// create each item in this bag and give it to the marine
void CASW_MarineInventory::GiveInventoryToMarine( CASW_Marine *pMarine )
{
	if ( asw_steam_items_debug.GetBool() )
	{
		DumpInventoryToConsole( true );
	}

	// count number of items
	ASWInventoryManager()->ItemLog( "%s CASW_MarineInventory::GiveInventoryToMarine.  Bag %d Num items = %d\n", IsServerDll() ? "Server" : "Client", GetBag(), GetItemCount() );
	DumpInventoryToItemLog( true );

	bool bActivatedWeapon = false;
	for ( int i=0; i< GetInventoryBeltSlots() + GetInventoryEquipSlots() + GetInventorySuitUpgradeSlots(); i++ )
	{
		CScriptCreatedItem *pItem = GetItemBySlot( i );
		if ( !pItem )
			continue;

		Msg( "Giving item %s to marine from slot %d has %d attributes\n", pItem->GetItemNameAscii(), i, pItem->GetNumAttributes() );

		CASW_Weapon* pWeapon = dynamic_cast<CASW_Weapon*>( ItemGeneration()->GenerateItemFromScriptData( pItem, vec3_origin, vec3_angle ) );
		int iPrimaryAmmo = pWeapon->GetDefaultClip1();	
		int iSecondaryAmmo = pWeapon->GetDefaultClip2();

		// adjust here for medical satchel charges if the marine has the skill for it
		if ( !stricmp( pWeapon->GetClassname(), "asw_weapon_medical_satchel" ) )
		{
			if ( pMarine->GetMarineProfile() && pMarine->GetMarineProfile()->GetMarineClass() == MARINE_CLASS_MEDIC )
			{
				iPrimaryAmmo = 4; //MarineSkills()->GetSkillBasedValueByMarine( pMarine, ASW_MARINE_SKILL_HEALING, ASW_MARINE_SUBSKILL_HEALING_CHARGES );
				// don't give secondary ammo as we don't use it and HasAmmo() comes back true if there is secondary ammo in the clip
				//iSecondaryAmmo = MarineSkills()->GetSkillBasedValueByMarine( pMarine, ASW_MARINE_SKILL_HEALING, ASW_MARINE_SUBSKILL_SELF_HEALING_CHARGES );
			}
		}

		pWeapon->SetClip1( iPrimaryAmmo );
		pWeapon->SetClip2( iSecondaryAmmo );

		// all weapons you start the mission with are identified
		// TODO: think about this system for real and update the code
		pWeapon->SetIdentified( true );

		ASWInventoryManager()->ItemLog( "  For slot %d Giving item %s\n", i, pItem->GetItemNameAscii() );

		// equip the weapon
		pMarine->Weapon_Equip_In_Index( pWeapon, i );

		if ( pWeapon->IsOffensiveWeapon() && !bActivatedWeapon && i < GetInventoryEquipSlots() )
		{
			CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( pWeapon->GetAttributeContainer()->GetItem() );
			if ( !pItem || pItem->IsUsableByMarineClass( pMarine ) )
			{
				pMarine->Weapon_Switch( pWeapon );
				bActivatedWeapon = true;
			}
		}
		pWeapon->InitWeaponVisibility();
		// give the marine ammo for the weapon that he chose to take into the mission
		GiveAmmoForChosenWeapons( pMarine, pWeapon );

		Msg( "  Equipped item %s to marine from slot %d has %d attributes\n", pWeapon->GetAttributeContainer()->GetItem()->GetItemNameAscii(), i, pWeapon->GetAttributeContainer()->GetItem()->GetNumAttributes() );
	}

	MarineSkills()->GiveAbilities( pMarine );

	// all marines get level zero helmet and legs by default
	randomitemcriteria_t pCriteria;
	pCriteria.iItemLevel = 1;
	pCriteria.iItemQuality = AE_NORMAL;
	pCriteria.vecAbsOrigin = pMarine->GetLocalOrigin();
	pCriteria.vecAbsAngles = vec3_angle;

	// No default pieces with new model for now
	/*
	pCriteria.pszItemName = GetDefaultHelmetFor( pMarine );
	CASW_Weapon* pWeapon = dynamic_cast<CASW_Weapon*>( ItemGeneration()->GenerateRandomItem( &pCriteria ) );
	if ( pWeapon )
	{
		pMarine->Weapon_Equip_In_Index( pWeapon, GetLevelZeroHelmetSlot() );
		pWeapon->InitWeaponVisibility();
	}

	pCriteria.pszItemName = GetDefaultLegsFor( pMarine );
	pWeapon = dynamic_cast<CASW_Weapon*>( ItemGeneration()->GenerateRandomItem( &pCriteria ) );
	if ( pWeapon )
	{
		pMarine->Weapon_Equip_In_Index( pWeapon, GetLevelZeroLegsSlot() );
		pWeapon->InitWeaponVisibility();
	}

	pCriteria.pszItemName = GetDefaultShouldersFor( pMarine );
	pWeapon = dynamic_cast<CASW_Weapon*>( ItemGeneration()->GenerateRandomItem( &pCriteria ) );
	if ( pWeapon )
	{
		pMarine->Weapon_Equip_In_Index( pWeapon, GetLevelZeroShouldersSlot() );
		pWeapon->InitWeaponVisibility();
	}
	*/
}

// give ammo to the marine for the weapons that they've chosen to take into the mission with them
void CASW_MarineInventory::GiveAmmoForChosenWeapons( CASW_Marine *pMarine, CASW_Weapon *pWeapon )
{
	int iStartClips = 100;
	//const char *pszAmmoClass = "";
	if ( FStrEq("asw_weapon_rifle", pWeapon->GetClassname()) || FStrEq("asw_weapon_prifle", pWeapon->GetClassname() ) )	
	{
		//pszAmmoClass = "asw_ammo_rifle";
		iStartClips = 200;
	}
	else if ( FStrEq("asw_weapon_autogun", pWeapon->GetClassname() ) )
	{
		//pszAmmoClass = "asw_ammo_autogun";
		iStartClips = 350;
	}
	else if ( FStrEq("asw_weapon_flamer", pWeapon->GetClassname() )	||
			FStrEq("asw_weapon_chainsaw", pWeapon->GetClassname() ) ||
			FStrEq("asw_weapon_fire_extinguisher", pWeapon->GetClassname() )
		)	
	{		
		//pszAmmoClass = "asw_ammo_fuel";
		iStartClips = 250;
	}
	else if ( FStrEq("asw_weapon_pdw", pWeapon->GetClassname() ) || FStrEq("asw_weapon_pistol", pWeapon->GetClassname() ) )		
	{		
		//pszAmmoClass = "asw_ammo_pistol";
		iStartClips = 240;
	}
	else if ( FStrEq("asw_weapon_shotgun", pWeapon->GetClassname() ) || FStrEq("asw_weapon_vindicator", pWeapon->GetClassname() ) )	
	{		
		//pszAmmoClass = "asw_ammo_shotgun";
		iStartClips = 40;
	}
	else if ( FStrEq("asw_weapon_railgun", pWeapon->GetClassname() ) )
	{
		//pszAmmoClass = "asw_ammo_railgun";
		iStartClips = 50;
	}
	else if ( FStrEq("asw_weapon_mining_laser", pWeapon->GetClassname() ) )
	{
		//pszAmmoClass = "asw_ammo_railgun";
		iStartClips = 100;
	}
	else if ( FStrEq("asw_weapon_flechette", pWeapon->GetClassname() ) || FStrEq("asw_weapon_grenades", pWeapon->GetClassname() ) )	
	{		
		//pszAmmoClass = "asw_ammo_explosive";
		iStartClips = 200;
	}

	pMarine->GiveAmmo( iStartClips, pWeapon->GetPrimaryAmmoType() );

	// no longer supporting ammo is inventory items - matt
	/*
	if ( strcmp( pszAmmoClass, "" ) != 0 )
	{
		randomitemcriteria_t pCriteria;
		pCriteria.iItemLevel = 1;
		pCriteria.pszItemName = pszAmmoClass;
		pCriteria.iItemQuality = AE_NORMAL;
		CASW_Ammo *pAmmo = dynamic_cast<CASW_Ammo*>( ItemGeneration()->GenerateRandomItem( &pCriteria ) );
		if ( pAmmo )
		{
			pAmmo->SetClips(iStartClips);
			bool bExists = false;
			for ( int i=GetStartInventoryBeltSlot() ; i <= GetEndInventoryBeltSlot(); i++ )
			{
				CASW_Ammo *pOtherAmmo = dynamic_cast<CASW_Ammo*>( pMarine->GetASWWeapon( i ) );
				if ( pOtherAmmo && pMarine->CanStackAmmo( pAmmo, pOtherAmmo ) )
				{
					bExists = true;
					pMarine->TakeAmmoPickup( pAmmo, i );
					pAmmo->SetIdentified( true );
					break;
				}
			}

			if ( bExists )
				return;

			// if this ammo is new, find the first empty slot to put it in
			for ( int i=GetStartInventoryBeltSlot() ; i <= GetEndInventoryBeltSlot(); i++ )
			{
				if ( !pMarine->GetASWWeapon( i ) )
				{
					pMarine->Weapon_Equip_In_Index(pAmmo, i);
					pAmmo->InitWeaponVisibility();
					pAmmo->SetIdentified( true );
					break;
				}
			}
		}
	}
	*/
}
#endif