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
// Purpose: Ring of Protection
//-----------------------------------------------------------------------------
class CDOTA_Item_RingOfProtection : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_RingOfProtection, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_ring_of_protection"; }
};

LINK_ENTITY_TO_CLASS( item_ring_of_protection, CDOTA_Item_RingOfProtection );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_RingOfProtection : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_RingOfProtection, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierPhysicalArmorBonus( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_armor;
};

LINK_MODIFIER_TO_CLASS( modifier_item_ring_of_protection, CDOTA_Modifier_Item_RingOfProtection );

void CDOTA_Modifier_Item_RingOfProtection::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_PHYSICAL_ARMOR_BONUS, &CDOTA_Modifier_Item_RingOfProtection::GetModifierPhysicalArmorBonus );
}

ScriptVariant_t CDOTA_Modifier_Item_RingOfProtection::GetModifierPhysicalArmorBonus( KeyValues *pKV )
{
	return bonus_armor;
}

void CDOTA_Modifier_Item_RingOfProtection::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );
	
	DOTA_RETRIEVE_VALUE( bonus_armor );
}