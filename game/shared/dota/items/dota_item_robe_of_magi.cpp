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
class CDOTA_Item_RobeOfMagi : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_RobeOfMagi, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_robe_of_magi"; }
};

LINK_ENTITY_TO_CLASS( item_robe, CDOTA_Item_RobeOfMagi );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_RobeOfMagi : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_RobeOfMagi, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierBonusStats_Intellect( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );

private:
	
	int bonus_intellect;
};

LINK_MODIFIER_TO_CLASS( modifier_item_robe_of_magi, CDOTA_Modifier_Item_RobeOfMagi );

void CDOTA_Modifier_Item_RobeOfMagi::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_INTELLECT_BONUS, &CDOTA_Modifier_Item_RobeOfMagi::GetModifierBonusStats_Intellect );
}

ScriptVariant_t CDOTA_Modifier_Item_RobeOfMagi::GetModifierBonusStats_Intellect( KeyValues *pKV )
{
	return bonus_intellect;
}

void CDOTA_Modifier_Item_RobeOfMagi::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_intellect );
}