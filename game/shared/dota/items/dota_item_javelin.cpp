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
// Purpose: Javelin
//-----------------------------------------------------------------------------
class CDOTA_Item_Javelin : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_Javelin, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_javelin"; }
};

LINK_ENTITY_TO_CLASS( item_javelin, CDOTA_Item_Javelin );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_Javelin : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_Javelin, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierPreAttack_BonusDamage( KeyValues *pKV );
	ScriptVariant_t GetModifierProcAttack_BonusDamage_Magical( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_damage;
	int bonus_chance;
	int bonus_chance_damage;
};

LINK_MODIFIER_TO_CLASS( modifier_item_javelin, CDOTA_Modifier_Item_Javelin );

void CDOTA_Modifier_Item_Javelin::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE, &CDOTA_Modifier_Item_Javelin::GetModifierPreAttack_BonusDamage );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_MAGICAL, &CDOTA_Modifier_Item_Javelin::GetModifierProcAttack_BonusDamage_Magical );
}

ScriptVariant_t CDOTA_Modifier_Item_Javelin::GetModifierPreAttack_BonusDamage( KeyValues *pKV )
{
	return bonus_damage;
}

ScriptVariant_t CDOTA_Modifier_Item_Javelin::GetModifierProcAttack_BonusDamage_Magical( KeyValues *pKV )
{
	if ( RandomInt( 0, 100 ) <= bonus_chance ) 
	{
		return bonus_chance_damage;
	}

	return 0.0;
}

void CDOTA_Modifier_Item_Javelin::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );
	
	DOTA_RETRIEVE_VALUE( bonus_damage );
	DOTA_RETRIEVE_VALUE( bonus_chance );
	DOTA_RETRIEVE_VALUE( bonus_chance_damage );
}