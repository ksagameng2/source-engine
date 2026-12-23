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
// Purpose: Sacred Relic
//-----------------------------------------------------------------------------
class CDOTA_Item_SacredRelic : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_SacredRelic, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_sacred_relic"; }
};

LINK_ENTITY_TO_CLASS( item_relic, CDOTA_Item_SacredRelic );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_SacredRelic : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_SacredRelic, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierPreAttack_BonusDamage( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_damage;
};

LINK_MODIFIER_TO_CLASS( modifier_item_sacred_relic, CDOTA_Modifier_Item_SacredRelic );

void CDOTA_Modifier_Item_SacredRelic::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE, &CDOTA_Modifier_Item_SacredRelic::GetModifierPreAttack_BonusDamage );
}

ScriptVariant_t CDOTA_Modifier_Item_SacredRelic::GetModifierPreAttack_BonusDamage( KeyValues *pKV )
{
	return bonus_damage;
}

void CDOTA_Modifier_Item_SacredRelic::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

	DOTA_RETRIEVE_VALUE( bonus_damage );
}