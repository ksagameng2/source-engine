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
// Purpose: Ring of Health
//-----------------------------------------------------------------------------
class CDOTA_Item_RingOfHealth : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_RingOfHealth, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_ring_of_health"; }
};

LINK_ENTITY_TO_CLASS( item_ring_of_health, CDOTA_Item_RingOfHealth );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_RingOfHealth : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_RingOfHealth, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierConstantHealthRegen( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_health_regen;
};

LINK_MODIFIER_TO_CLASS( modifier_item_ring_of_health, CDOTA_Modifier_Item_RingOfHealth );

void CDOTA_Modifier_Item_RingOfHealth::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_HEALTH_REGEN_CONSTANT, &CDOTA_Modifier_Item_RingOfHealth::GetModifierConstantHealthRegen );
}

ScriptVariant_t CDOTA_Modifier_Item_RingOfHealth::GetModifierConstantHealthRegen( KeyValues *pKV )
{
	return bonus_health_regen;
}

void CDOTA_Modifier_Item_RingOfHealth::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

	DOTA_RETRIEVE_VALUE( bonus_health_regen );
}