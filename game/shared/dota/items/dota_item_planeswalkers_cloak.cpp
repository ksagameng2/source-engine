//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"

#ifdef CLIENT_DLL
#include "dota\c_dota_item.h"
#define CDOTA_Item C_DOTA_Item
#define CDOTABaseAbility C_DOTABaseAbility
#define CDOTA_BaseNPC C_DOTA_BaseNPC
#define CDOTA_BaseNPC_Hero C_DOTA_BaseNPC_Hero
#else
#include "dota_item.h"
#endif

#include "dota\dota_particle_manager.h"


//-----------------------------------------------------------------------------
// Purpose: Planeswalker's Cloak
//-----------------------------------------------------------------------------
class CDOTA_Item_PlaneswalkersCloak : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_PlaneswalkersCloak, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_planeswalkers_cloak"; }
};

LINK_ENTITY_TO_CLASS( item_cloak, CDOTA_Item_PlaneswalkersCloak );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_PlaneswalkersCloak : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_PlaneswalkersCloak, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierMagicalArmorBonus( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_magical_armor;
};

LINK_MODIFIER_TO_CLASS( modifier_item_planeswalkers_cloak, CDOTA_Modifier_Item_PlaneswalkersCloak );

void CDOTA_Modifier_Item_PlaneswalkersCloak::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_magical_armor );
}

void CDOTA_Modifier_Item_PlaneswalkersCloak::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MAGICAL_ARMOR_BONUS, &CDOTA_Modifier_Item_PlaneswalkersCloak::GetModifierMagicalArmorBonus );
}

ScriptVariant_t CDOTA_Modifier_Item_PlaneswalkersCloak::GetModifierMagicalArmorBonus( KeyValues *pKV )
{
	return bonus_magical_armor;
}