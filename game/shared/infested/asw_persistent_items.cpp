//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "asw_persistent_items.h"
#include "asw_persistent_item_system.h"
#include "asw_marine_profile.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#include "c_asw_marine_resource.h"
#else
#include "asw_marine.h"
#include "asw_marine_resource.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//===========================================================================================================================
// SCRIPT CREATED ITEMS
//===========================================================================================================================
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
asw_item_scriptfile_data *CASWScriptCreatedItem::GetASWStaticData( void ) 
{ 
	item_scriptfile_data *pRet = ASWItemSystem()->GetASWStaticDataForItem( m_iItemDefinitionIndex ); 
	Assert(pRet);
	return static_cast<asw_item_scriptfile_data*>(pRet);
}

//-----------------------------------------------------------------------------
// Purpose: Return the unmodified base damage of the weapon per shot
//-----------------------------------------------------------------------------
float CASWScriptCreatedItem::GetBaseDamage( void )
{
	return GetASWStaticData()->m_flDamage;
}

//-----------------------------------------------------------------------------
// Purpose: Return the unmodified rate of fire for the weapon
//-----------------------------------------------------------------------------
float CASWScriptCreatedItem::GetBaseFireRate( void )
{
	return GetASWStaticData()->m_flFireRate;
}

//-----------------------------------------------------------------------------
// Purpose: Return the number of pellets this weapon fires per shots (e.g. shotguns)
//-----------------------------------------------------------------------------
int CASWScriptCreatedItem::GetBaseNumPellets( void )
{
	return GetASWStaticData()->m_iNumPellets;
}

//-----------------------------------------------------------------------------
// Purpose: Return the base max clip 1 for this weapon
//-----------------------------------------------------------------------------
int CASWScriptCreatedItem::GetBaseMaxClip1( void )
{
	return GetASWStaticData()->m_iMaxClip1;
}

//-----------------------------------------------------------------------------
// Purpose: Return the time it takes for this weapon to reload
//-----------------------------------------------------------------------------
float CASWScriptCreatedItem::GetBaseReloadTime( void )
{
	return GetASWStaticData()->m_flReloadTime;
}

//-----------------------------------------------------------------------------
// Purpose: Return the base burn damage for weapons (flamethrower)
//-----------------------------------------------------------------------------
float CASWScriptCreatedItem::GetBaseBurnDamage( void )
{
	return GetASWStaticData()->m_flBurnDamage;
}

//-----------------------------------------------------------------------------
// Purpose: Return the base duration that this weapon makes its enemy burn for
//-----------------------------------------------------------------------------
float CASWScriptCreatedItem::GetBaseBurnDuration( void )
{
	return GetASWStaticData()->m_flBurnDuration;
}

//-----------------------------------------------------------------------------
// Purpose: Return the base arc damage this does if it has electrical arc built in
//-----------------------------------------------------------------------------
float CASWScriptCreatedItem::GetBaseElectricDamage( void )
{
	return GetASWStaticData()->m_flElectricDamage;
}

//-----------------------------------------------------------------------------
// Purpose: Return whether this weapon freezes by default
//-----------------------------------------------------------------------------
int CASWScriptCreatedItem::GetBaseFreezing( void )
{
	return GetASWStaticData()->m_iBaseFreezing;
}

//-----------------------------------------------------------------------------
// Purpose: Return whether this weapon pierces by default
//-----------------------------------------------------------------------------
int CASWScriptCreatedItem::GetBasePiercing( void )
{
	return GetASWStaticData()->m_iBasePiercing;
}

//-----------------------------------------------------------------------------
// Purpose: Return whether this weapon explodes by default
//-----------------------------------------------------------------------------
int CASWScriptCreatedItem::GetBaseExploding( void )
{
	return GetASWStaticData()->m_iBaseExploding;
}

//-----------------------------------------------------------------------------
// Purpose: Return the base armor value
//-----------------------------------------------------------------------------
int CASWScriptCreatedItem::GetBaseArmorValue( void )
{
	return GetASWStaticData()->m_iBaseArmorValue;
}

//-----------------------------------------------------------------------------
// Purpose: Return the skin that the inventory model should use
//-----------------------------------------------------------------------------
int CASWScriptCreatedItem::GetInventoryModelSkin( void )
{
	return GetASWStaticData()->m_iInventoryModelSkin;
}

//-----------------------------------------------------------------------------
// Purpose: Return the skin that the inventory model should use
//-----------------------------------------------------------------------------
int CASWScriptCreatedItem::GetPlayerModelSkin( void )
{
	return GetASWStaticData()->m_iPlayerModelSkin;
}

//-----------------------------------------------------------------------------
// Purpose: Return the particle effect name used for muzzle flashes
//-----------------------------------------------------------------------------
const char *CASWScriptCreatedItem::GetMuzzleEffectName( void )
{
	return GetASWStaticData()->m_pszMuzzleEffectName;
}

//-----------------------------------------------------------------------------
// Purpose: Return the particle effect name used for tracers
//-----------------------------------------------------------------------------
const char *CASWScriptCreatedItem::GetTracerEffectName( void )
{
	return GetASWStaticData()->m_pszTracerEffectName;
}

//-----------------------------------------------------------------------------
// Purpose: Return the bodygroup to hide when this item is equipped
//-----------------------------------------------------------------------------
const char *CASWScriptCreatedItem::GetHiddenBodyGroup( int i )
{
	return GetASWStaticData()->m_pszHideBodygroup[ i ];
}

//-----------------------------------------------------------------------------
// Purpose: Is this item ammo?
//-----------------------------------------------------------------------------
bool CASWScriptCreatedItem::IsAmmo( void )
{
	return GetASWStaticData()->m_bIsAmmo;
}

//-----------------------------------------------------------------------------
// Purpose: Is this item a weapon?
//-----------------------------------------------------------------------------
bool CASWScriptCreatedItem::IsWeapon( void )
{
	return GetASWStaticData()->m_bIsWeapon;
}

//-----------------------------------------------------------------------------
// Purpose: Is this item a suit ability?
//-----------------------------------------------------------------------------
bool CASWScriptCreatedItem::IsSuitAbility( void )
{
	return GetASWStaticData()->m_bIsSuitAbility;
}

//-----------------------------------------------------------------------------
// Purpose: Is this item a suit upgrade?
//-----------------------------------------------------------------------------
bool CASWScriptCreatedItem::IsSuitUpgrade( void )
{
	return GetASWStaticData()->m_bIsSuitUpgrade;
}

//-----------------------------------------------------------------------------
// Purpose: Is this item a quest item?
//-----------------------------------------------------------------------------
bool CASWScriptCreatedItem::IsQuestItem( void )
{
	return GetASWStaticData()->m_bIsQuestItem;
}

//-----------------------------------------------------------------------------
// Purpose: Is this item a suit upgrade?
//-----------------------------------------------------------------------------
bool CASWScriptCreatedItem::IsMeleeWeapon( void )
{
	return GetASWStaticData()->m_bIsMeleeWeapon;
}

//-----------------------------------------------------------------------------
// Purpose: Return the min marine level to use this item
//-----------------------------------------------------------------------------
int CASWScriptCreatedItem::GetRequiredLevel( void )
{
	return GetASWStaticData()->m_iRequiredLevel;
}

//-----------------------------------------------------------------------------
// Purpose: Get the cost of the item
//-----------------------------------------------------------------------------
int CASWScriptCreatedItem::GetItemCost( bool bIsInStore )
{
	int iSellAmount = ASW_MONEY_WAGER_MIN * 0.25f;

	if ( !IsSuitAbility() )
	{
		if ( IsWeapon() )
			iSellAmount = ASW_MONEY_WAGER_MIN * 0.3f;
		else if ( IsSuitUpgrade() )
			iSellAmount = ASW_MONEY_WAGER_MIN * 0.75f;

		iSellAmount += iSellAmount * GetNumAttributes();
	}
	else
	{
		// Can't sell suit abilities!
		return 0;
	}

	if ( bIsInStore )
	{
		// Things from the store cost more!
		iSellAmount *= 5;
	}

	return iSellAmount;
}

// helpers for determining if marine can use this item

bool CASWScriptCreatedItem::IsUsableByMarineClass( ASW_Marine_Class marineClass )
{
	if ( marineClass < 0 || marineClass >= NUM_MARINE_CLASSES )
		return false;

	return GetASWStaticData()->m_bUsableByClass[ (int) marineClass ];
}

bool CASWScriptCreatedItem::IsUsableByMarineClass( CASW_Marine *pMarine )
{
	if ( pMarine )
	{
		CASW_Marine_Profile *pProfile = pMarine->GetMarineProfile();
		if ( pProfile )
		{
			return IsUsableByMarineClass( pProfile->GetMarineClass() );
		}
	}
	return false;
}
bool CASWScriptCreatedItem::IsUsableByMarineClass( CASW_Marine_Resource *pMR )
{
	if ( pMR )
	{
		CASW_Marine_Profile *pProfile = pMR->GetProfile();
		if ( pProfile )
		{
			return IsUsableByMarineClass( pProfile->GetMarineClass() );
		}
	}
	return false;
}

bool CASWScriptCreatedItem::IsUsableByMarineClass( CASW_Marine_Profile *pProfile )
{
	return pProfile && IsUsableByMarineClass( pProfile->GetMarineClass() );
}