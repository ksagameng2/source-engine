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
class CDOTA_Item_Recipe_NullTalisman : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_Recipe_NullTalisman, CDOTA_Item );
};

LINK_ENTITY_TO_CLASS( item_recipe_null_talisman, CDOTA_Item_Recipe_NullTalisman );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Item_NullTalisman : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_NullTalisman, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_null_talisman"; }
};

LINK_ENTITY_TO_CLASS( item_null_talisman, CDOTA_Item_NullTalisman );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_NullTalisman : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_NullTalisman, CDOTA_Buff_Item );

private:

	ScriptVariant_t GetModifierBonusStats_Strength( KeyValues *pKV );
	ScriptVariant_t GetModifierBonusStats_Intellect( KeyValues *pKV );
	ScriptVariant_t GetModifierBonusStats_Agility( KeyValues *pKV );

	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
	int bonus_strength;
	int bonus_agility;
	int bonus_intellect;
};

LINK_MODIFIER_TO_CLASS( modifier_item_null_talisman, CDOTA_Modifier_Item_NullTalisman );

void CDOTA_Modifier_Item_NullTalisman::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_strength );
	DOTA_RETRIEVE_VALUE( bonus_agility );
	DOTA_RETRIEVE_VALUE( bonus_intellect );
}

void CDOTA_Modifier_Item_NullTalisman::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_STRENGTH_BONUS, &CDOTA_Modifier_Item_NullTalisman::GetModifierBonusStats_Strength );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_AGILITY_BONUS, &CDOTA_Modifier_Item_NullTalisman::GetModifierBonusStats_Agility );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_INTELLECT_BONUS, &CDOTA_Modifier_Item_NullTalisman::GetModifierBonusStats_Intellect );
}

ScriptVariant_t CDOTA_Modifier_Item_NullTalisman::GetModifierBonusStats_Strength( KeyValues *pKV )
{
	return bonus_strength;
}

ScriptVariant_t CDOTA_Modifier_Item_NullTalisman::GetModifierBonusStats_Agility( KeyValues *pKV )
{
	return bonus_agility;
}

ScriptVariant_t CDOTA_Modifier_Item_NullTalisman::GetModifierBonusStats_Intellect( KeyValues *pKV )
{
	return bonus_intellect;
}
