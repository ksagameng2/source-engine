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
// Purpose: Ultimate Orb
//-----------------------------------------------------------------------------
class CDOTA_Item_UltimateOrb : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_UltimateOrb, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_ultimate_orb"; }
};

LINK_ENTITY_TO_CLASS( item_ultimate_orb, CDOTA_Item_UltimateOrb );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_UltimateOrb : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_UltimateOrb, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierBonusStats_All( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_all_stats;
};

LINK_MODIFIER_TO_CLASS( modifier_item_ultimate_orb, CDOTA_Modifier_Item_UltimateOrb );

void CDOTA_Modifier_Item_UltimateOrb::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_all_stats );
}

void CDOTA_Modifier_Item_UltimateOrb::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_STRENGTH_BONUS, &CDOTA_Modifier_Item_UltimateOrb::GetModifierBonusStats_All );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_AGILITY_BONUS, &CDOTA_Modifier_Item_UltimateOrb::GetModifierBonusStats_All );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_INTELLECT_BONUS, &CDOTA_Modifier_Item_UltimateOrb::GetModifierBonusStats_All );
}

ScriptVariant_t CDOTA_Modifier_Item_UltimateOrb::GetModifierBonusStats_All( KeyValues *pKV )
{
	return bonus_all_stats;
}