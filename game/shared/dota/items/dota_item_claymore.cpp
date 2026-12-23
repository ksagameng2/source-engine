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
// Purpose: Claymore
//-----------------------------------------------------------------------------
class CDOTA_Item_Claymore : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_Claymore, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_claymore"; }
};

LINK_ENTITY_TO_CLASS( item_claymore, CDOTA_Item_Claymore );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_Claymore : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_Claymore, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierPreAttack_BonusDamage( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_damage;
};

LINK_MODIFIER_TO_CLASS( modifier_item_claymore, CDOTA_Modifier_Item_Claymore );

void CDOTA_Modifier_Item_Claymore::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE, &CDOTA_Modifier_Item_Claymore::GetModifierPreAttack_BonusDamage );
}

ScriptVariant_t CDOTA_Modifier_Item_Claymore::GetModifierPreAttack_BonusDamage( KeyValues *pKV )
{
	return bonus_damage;
}

void CDOTA_Modifier_Item_Claymore::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );
	
	DOTA_RETRIEVE_VALUE( bonus_damage );
}