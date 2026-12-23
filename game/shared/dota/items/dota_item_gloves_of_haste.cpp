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
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Item_GlovesOfHaste : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_GlovesOfHaste, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_gloves_of_haste"; }
};

LINK_ENTITY_TO_CLASS( item_gloves, CDOTA_Item_GlovesOfHaste );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifer_Item_GlovesOfHaste : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifer_Item_GlovesOfHaste, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierAttackSpeedBonus_Constant( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );

private:
	
	int bonus_attack_speed;
};

LINK_MODIFIER_TO_CLASS( modifier_item_gloves_of_haste, CDOTA_Modifer_Item_GlovesOfHaste );

void CDOTA_Modifer_Item_GlovesOfHaste::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_ATTACKSPEED_BONUS_CONSTANT, &CDOTA_Modifer_Item_GlovesOfHaste::GetModifierAttackSpeedBonus_Constant );
}

ScriptVariant_t CDOTA_Modifer_Item_GlovesOfHaste::GetModifierAttackSpeedBonus_Constant( KeyValues *pKV )
{
	return bonus_attack_speed;
}

void CDOTA_Modifer_Item_GlovesOfHaste::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_attack_speed );
}