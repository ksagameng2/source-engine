//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "asw_persistent_item_system.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
// Purpose: Get at the global item system
//-----------------------------------------------------------------------------
CPersistentItemSystem *ItemSystem( void )
{
	static CASWPersistentItemSystem *pSystem = NULL;
	if ( !pSystem )
	{
		pSystem = new CASWPersistentItemSystem();
	}

	return pSystem;
}

//-----------------------------------------------------------------------------
// Purpose: Get at the global ASW item system
//-----------------------------------------------------------------------------
CASWPersistentItemSystem *ASWItemSystem( void )
{
	return static_cast< CASWPersistentItemSystem* > ( ItemSystem() );
}

item_scriptfile_data* CASWPersistentItemSystem::CreateNewItemData( void )
{
	return new asw_item_scriptfile_data;
}

void CASWPersistentItemSystem::GetGameSpecificItemData( KeyValues *pKVItem, item_scriptfile_data *pItem )
{
	BaseClass::GetGameSpecificItemData( pKVItem, pItem );

	asw_item_scriptfile_data *pData = static_cast<asw_item_scriptfile_data*>( pItem );

	// weapon data
	pData->m_flDamage		= pKVItem->GetFloat( "base_damage", 0.0f );
	pData->m_flFireRate		= pKVItem->GetFloat( "fire_rate", 0.1f );
	pData->m_iNumPellets	= MAX( 1, pKVItem->GetInt( "num_pellets", 1 ) );
	pData->m_iMaxClip1		= pKVItem->GetInt( "clip_size", 1 );
	pData->m_flReloadTime	= pKVItem->GetFloat( "reload_time", 1.0f );
	pData->m_pszTriggeredMeleeAttack = pKVItem->GetString( "melee_attack", NULL );
	pData->m_iRequiredLevel = pKVItem->GetInt( "required_level", 1 );

	pData->m_flBurnDamage		= pKVItem->GetFloat( "burn_damage", 0.0f );
	pData->m_flBurnDuration		= pKVItem->GetFloat( "burn_duration", 0.0f );

	pData->m_flElectricDamage	= pKVItem->GetFloat( "base_electrical", 0.0f );
	pData->m_iBaseFreezing		= pKVItem->GetFloat( "base_freezing", 0 );
	pData->m_iBasePiercing		= pKVItem->GetFloat( "base_piercing", 0 );
	pData->m_iBaseExploding		= pKVItem->GetFloat( "base_explosive", 0 );

	pData->m_iBaseArmorValue	= pKVItem->GetFloat( "armor_value", 0 );

	// display data
	pData->m_iInventoryModelSkin	= pKVItem->GetInt( "model_inventory_skin", 0 );
	pData->m_iPlayerModelSkin		= pKVItem->GetInt( "model_player_skin", 0 );
	pData->m_pszMuzzleEffectName	= pKVItem->GetString( "muzzle_effect", "muzzle_default" );
	pData->m_pszTracerEffectName	= pKVItem->GetString( "tracer_effect", "tracer_default" );

	for ( int k = 0; k < HIDDEN_BODYGROUPS_PER_ITEM; k++ )
	{
#ifdef GAME_DLL
		pData->m_pszHideBodygroup[k] = pKVItem->GetString( UTIL_VarArgs( "hide_bodygroup%d", k ), NULL );
#else
		pData->m_pszHideBodygroup[k] = pKVItem->GetString( VarArgs( "hide_bodygroup%d", k ), NULL );
#endif
	}

	// item classification
	KeyValues *pType = pKVItem->FindKey( "item_type" );
	if ( pType )
	{
		pData->m_bIsAmmo			= pType->FindKey( "ammo", false ) ? true : false;
		pData->m_bIsWeapon			= pType->FindKey( "weapon", false ) ? true : false;
		pData->m_bIsSuitAbility		= pType->FindKey( "special_ability", false ) ? true : false;
		pData->m_bIsSuitUpgrade		= pType->FindKey( "suit_upgrade", false ) ? true : false;
		pData->m_bIsMeleeWeapon		= pType->FindKey( "melee", false ) ? true : false;
		pData->m_bIsQuestItem		= pType->FindKey( "questitem", false ) ? true : false;
		pData->m_bUsableByClass[ MARINE_CLASS_NCO ] = pType->FindKey( "officer", false ) ? true : false;
		pData->m_bUsableByClass[ MARINE_CLASS_SPECIAL_WEAPONS ] = pType->FindKey( "special_weapons", false ) ? true : false;
		pData->m_bUsableByClass[ MARINE_CLASS_MEDIC ] = pType->FindKey( "medic", false ) ? true : false;
		pData->m_bUsableByClass[ MARINE_CLASS_TECH ] = pType->FindKey( "tech", false ) ? true : false;
	}
	else
	{
		pData->m_bIsAmmo			= false;
		pData->m_bIsWeapon			= false;
		pData->m_bIsSuitAbility		= false;
		pData->m_bIsSuitUpgrade		= false;
		pData->m_bIsMeleeWeapon		= false;
		pData->m_bIsQuestItem		= false;
		pData->m_bUsableByClass[ MARINE_CLASS_NCO ] = false;
		pData->m_bUsableByClass[ MARINE_CLASS_SPECIAL_WEAPONS ] = false;
		pData->m_bUsableByClass[ MARINE_CLASS_MEDIC ] = false;
		pData->m_bUsableByClass[ MARINE_CLASS_TECH ] = false;
	}
}

