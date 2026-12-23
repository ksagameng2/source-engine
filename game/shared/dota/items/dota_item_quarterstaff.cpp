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
// Purpose: Quarterstaff
//-----------------------------------------------------------------------------
class CDOTA_Item_Quarterstaff : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_Quarterstaff, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_quarterstaff"; }
};

LINK_ENTITY_TO_CLASS( item_quarterstaff, CDOTA_Item_Quarterstaff );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_Quarterstaff : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_Quarterstaff, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierPreAttack_BonusDamage( KeyValues *pKV );
	ScriptVariant_t GetModifierAttackSpeedBonus( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_damage;
	int bonus_speed;
};

LINK_MODIFIER_TO_CLASS( modifier_item_quarterstaff, CDOTA_Modifier_Item_Quarterstaff );

void CDOTA_Modifier_Item_Quarterstaff::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE, &CDOTA_Modifier_Item_Quarterstaff::GetModifierPreAttack_BonusDamage );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_ATTACKSPEED_BONUS_CONSTANT, &CDOTA_Modifier_Item_Quarterstaff::GetModifierAttackSpeedBonus );
}

ScriptVariant_t CDOTA_Modifier_Item_Quarterstaff::GetModifierPreAttack_BonusDamage( KeyValues *pKV )
{
	return bonus_damage;
}

ScriptVariant_t CDOTA_Modifier_Item_Quarterstaff::GetModifierAttackSpeedBonus( KeyValues *pKV )
{
	return bonus_speed;
}

void CDOTA_Modifier_Item_Quarterstaff::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );
	
	DOTA_RETRIEVE_VALUE( bonus_damage );
	DOTA_RETRIEVE_VALUE( bonus_speed );
}