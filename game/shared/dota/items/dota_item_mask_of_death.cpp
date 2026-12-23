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
// Purpose: Mask of Death
//-----------------------------------------------------------------------------
class CDOTA_Item_MaskOfDeath : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_MaskOfDeath, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_mask_of_death"; }
};

LINK_ENTITY_TO_CLASS( item_lifesteal, CDOTA_Item_MaskOfDeath );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_MaskOfDeath : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_MaskOfDeath, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierPostAttack( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int lifesteal_percent;
};

LINK_MODIFIER_TO_CLASS( modifier_item_mask_of_death, CDOTA_Modifier_Item_MaskOfDeath );

void CDOTA_Modifier_Item_MaskOfDeath::OnCreated( KeyValues *pKV )
{
#ifdef GAME_DLL
	DOTA_RETRIEVE_VALUE( lifesteal_percent );
#endif
}

void CDOTA_Modifier_Item_MaskOfDeath::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_POST_ATTACK, &CDOTA_Modifier_Item_MaskOfDeath::GetModifierPostAttack );
}

ScriptVariant_t CDOTA_Modifier_Item_MaskOfDeath::GetModifierPostAttack( KeyValues *pKV )
{
	float flLifeSteal = pKV->GetFloat( "damage") * (lifesteal_percent / 100);

	GetParent()->SetHealth( MIN( GetParent()->GetHealth() + flLifeSteal, GetParent()->GetMaxHealth() ) );

	return lifesteal_percent;
}