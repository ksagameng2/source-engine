#include "cbase.h"
#ifdef GAME_DLL
#include "asw_item_store.h"
#include "asw_weapon.h"
#else
#include "c_asw_item_store.h"
#include "c_asw_weapon.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CScriptCreatedItem* CASW_Item_Store::GetScriptItem( int index )
{
	if ( index < 0 || index >= ASW_MAX_STORE_ITEMS )
		return NULL;

	CASW_Weapon *pWeapon = GetWeapon( index );
	if ( !pWeapon )
		return NULL;

	return pWeapon->GetAttributeContainer()->GetItem();
}

CASW_Weapon* CASW_Item_Store::GetWeapon( int index )
{
	if ( index < 0 || index >= ASW_MAX_STORE_ITEMS )
		return NULL;

	return static_cast<CASW_Weapon*>( m_Items[ index ].Get() );
}