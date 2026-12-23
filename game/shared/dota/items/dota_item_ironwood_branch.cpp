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
// Purpose: Ironwood Branch
//-----------------------------------------------------------------------------
class CDOTA_Item_IronwoodBranch : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_IronwoodBranch, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_ironwood_branch"; }
};

LINK_ENTITY_TO_CLASS( item_branches, CDOTA_Item_IronwoodBranch );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_IronwoodBranch : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_IronwoodBranch, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierBonusStats_All( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_all_stats;
};

LINK_MODIFIER_TO_CLASS( modifier_item_ironwood_branch, CDOTA_Modifier_Item_IronwoodBranch );

void CDOTA_Modifier_Item_IronwoodBranch::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_all_stats );
}

void CDOTA_Modifier_Item_IronwoodBranch::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_STRENGTH_BONUS, &CDOTA_Modifier_Item_IronwoodBranch::GetModifierBonusStats_All );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_AGILITY_BONUS, &CDOTA_Modifier_Item_IronwoodBranch::GetModifierBonusStats_All );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_INTELLECT_BONUS, &CDOTA_Modifier_Item_IronwoodBranch::GetModifierBonusStats_All );
}

ScriptVariant_t CDOTA_Modifier_Item_IronwoodBranch::GetModifierBonusStats_All( KeyValues *pKV )
{
	return bonus_all_stats;
}