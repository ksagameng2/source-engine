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
// Purpose: Sobi Mask
//-----------------------------------------------------------------------------
class CDOTA_Item_SobiMask : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_SobiMask, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_sobi_mask"; }
};

LINK_ENTITY_TO_CLASS( item_sobi_mask, CDOTA_Item_SobiMask );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_SobiMask : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_SobiMask, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierPercentageManaRegen( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_mana_regen;
};

LINK_MODIFIER_TO_CLASS( modifier_item_sobi_mask, CDOTA_Modifier_Item_SobiMask );

void CDOTA_Modifier_Item_SobiMask::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MANA_REGEN_PERCENTAGE, &CDOTA_Modifier_Item_SobiMask::GetModifierPercentageManaRegen );
}

ScriptVariant_t CDOTA_Modifier_Item_SobiMask::GetModifierPercentageManaRegen( KeyValues *pKV )
{
	return bonus_mana_regen;
}

void CDOTA_Modifier_Item_SobiMask::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

	DOTA_RETRIEVE_VALUE( bonus_mana_regen );
}