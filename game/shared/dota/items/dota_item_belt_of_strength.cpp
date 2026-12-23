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
// Purpose: Belt of Strength
//-----------------------------------------------------------------------------
class CDOTA_Item_BeltOfStrength : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_BeltOfStrength, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_belt_of_strength"; }
};

LINK_ENTITY_TO_CLASS( item_belt_of_strength, CDOTA_Item_BeltOfStrength );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_BeltOfStrength : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_BeltOfStrength, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierBonusStats_Strength( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_strength;
};

LINK_MODIFIER_TO_CLASS( modifier_item_belt_of_strength, CDOTA_Modifier_Item_BeltOfStrength );

void CDOTA_Modifier_Item_BeltOfStrength::OnCreated( KeyValues *pKV )
{
#ifdef GAME_DLL
	DOTA_RETRIEVE_VALUE( bonus_strength );
#endif
}

void CDOTA_Modifier_Item_BeltOfStrength::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_STRENGTH_BONUS, &CDOTA_Modifier_Item_BeltOfStrength::GetModifierBonusStats_Strength );
}

ScriptVariant_t CDOTA_Modifier_Item_BeltOfStrength::GetModifierBonusStats_Strength( KeyValues *pKV )
{
	return bonus_strength;
}