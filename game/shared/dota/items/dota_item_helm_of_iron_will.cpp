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
// Purpose: Helm of Iron Will
//-----------------------------------------------------------------------------
class CDOTA_Item_HelmOfIronWill : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_HelmOfIronWill, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_helm_of_iron_will"; }
};

LINK_ENTITY_TO_CLASS( item_helm_of_iron_will, CDOTA_Item_HelmOfIronWill );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_HelmOfIronWill : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_HelmOfIronWill, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierPhysicalArmorBonus( KeyValues *pKV );
	ScriptVariant_t GetModifierConstantHealthRegen( KeyValues *pKV );

	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_armor;
	int bonus_regen;
};

LINK_MODIFIER_TO_CLASS( modifier_item_helm_of_iron_will, CDOTA_Modifier_Item_HelmOfIronWill );

void CDOTA_Modifier_Item_HelmOfIronWill::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_PHYSICAL_ARMOR_BONUS, &CDOTA_Modifier_Item_HelmOfIronWill::GetModifierPhysicalArmorBonus );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_HEALTH_REGEN_CONSTANT, &CDOTA_Modifier_Item_HelmOfIronWill::GetModifierConstantHealthRegen );
}

ScriptVariant_t CDOTA_Modifier_Item_HelmOfIronWill::GetModifierPhysicalArmorBonus( KeyValues *pKV )
{
	return bonus_armor;
}

ScriptVariant_t CDOTA_Modifier_Item_HelmOfIronWill::GetModifierConstantHealthRegen( KeyValues *pKV )
{
	return bonus_regen;
}

void CDOTA_Modifier_Item_HelmOfIronWill::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );
	
	DOTA_RETRIEVE_VALUE( bonus_armor );
	DOTA_RETRIEVE_VALUE( bonus_regen );
}