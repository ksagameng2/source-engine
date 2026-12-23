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
// Purpose: Talisman of Evasion
//-----------------------------------------------------------------------------
class CDOTA_Item_TalismanOfEvasion : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_TalismanOfEvasion, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_talisman_of_evasion"; }
};

LINK_ENTITY_TO_CLASS( item_talisman_of_evasion, CDOTA_Item_TalismanOfEvasion );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_TalismanOfEvasion : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_TalismanOfEvasion, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierEvasion_Constant( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_evasion;
};

LINK_MODIFIER_TO_CLASS( modifier_item_talisman_of_evasion, CDOTA_Modifier_Item_TalismanOfEvasion );

void CDOTA_Modifier_Item_TalismanOfEvasion::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_evasion );
}

void CDOTA_Modifier_Item_TalismanOfEvasion::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_EVASION_CONSTANT, &CDOTA_Modifier_Item_TalismanOfEvasion::GetModifierEvasion_Constant );
}

ScriptVariant_t CDOTA_Modifier_Item_TalismanOfEvasion::GetModifierEvasion_Constant( KeyValues *pKV )
{
	return bonus_evasion;
}