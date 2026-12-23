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
// Purpose: Void Stone
//-----------------------------------------------------------------------------
class CDOTA_Item_VoidStone : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_VoidStone, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_void_stone"; }
};

LINK_ENTITY_TO_CLASS( item_void_stone, CDOTA_Item_VoidStone );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_VoidStone : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_VoidStone, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierPercentageManaRegen( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_mana_regen;
};

LINK_MODIFIER_TO_CLASS( modifier_item_void_stone, CDOTA_Modifier_Item_VoidStone );

void CDOTA_Modifier_Item_VoidStone::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MANA_REGEN_PERCENTAGE, &CDOTA_Modifier_Item_VoidStone::GetModifierPercentageManaRegen );
}

ScriptVariant_t CDOTA_Modifier_Item_VoidStone::GetModifierPercentageManaRegen( KeyValues *pKV )
{
	return bonus_mana_regen;
}

void CDOTA_Modifier_Item_VoidStone::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

	DOTA_RETRIEVE_VALUE( bonus_mana_regen );
}