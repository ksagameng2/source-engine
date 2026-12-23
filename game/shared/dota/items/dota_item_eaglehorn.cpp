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
// Purpose: Eaglehorn
//-----------------------------------------------------------------------------
class CDOTA_Item_Eaglehorn : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_Eaglehorn, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_eaglehorn"; }
};

LINK_ENTITY_TO_CLASS( item_eagle, CDOTA_Item_Eaglehorn );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_EagleHorn : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_EagleHorn, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierBonusStats_Agility( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_agility;
};

LINK_MODIFIER_TO_CLASS( modifier_item_eaglehorn, CDOTA_Modifier_Item_EagleHorn );

void CDOTA_Modifier_Item_EagleHorn::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_AGILITY_BONUS, &CDOTA_Modifier_Item_EagleHorn::GetModifierBonusStats_Agility );
}

ScriptVariant_t CDOTA_Modifier_Item_EagleHorn::GetModifierBonusStats_Agility( KeyValues *pKV )
{
	return bonus_agility;
}

void CDOTA_Modifier_Item_EagleHorn::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

	DOTA_RETRIEVE_VALUE( bonus_agility );
}