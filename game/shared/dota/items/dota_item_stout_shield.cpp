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
// Purpose: Stout Shield
//-----------------------------------------------------------------------------
class CDOTA_Item_StoutShield : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_StoutShield, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_stout_shield"; }
};

LINK_ENTITY_TO_CLASS( item_stout_shield, CDOTA_Item_StoutShield );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_StoutShield : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_StoutShield, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierPhysical_ConstantBlock( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int damage_block_melee;
	int damage_block_ranged;
	int block_chance;
};

LINK_MODIFIER_TO_CLASS( modifier_item_stout_shield, CDOTA_Modifier_Item_StoutShield );

void CDOTA_Modifier_Item_StoutShield::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_PHYSICAL_CONSTANT_BLOCK, &CDOTA_Modifier_Item_StoutShield::GetModifierPhysical_ConstantBlock );
}

ScriptVariant_t CDOTA_Modifier_Item_StoutShield::GetModifierPhysical_ConstantBlock( KeyValues *pKV )
{
#ifdef GAME_DLL
	if ( RandomInt( 0, 100 ) <= block_chance )
	{
		CDOTA_BaseNPC *pAttacker = (CDOTA_BaseNPC *)(pKV->GetPtr( "attacker" ));
		
		if ( pAttacker == NULL )
			return 0;

		if ( pAttacker->IsRangedAttacker() )
		{
			return damage_block_ranged;
		}
		else
		{
			return damage_block_melee;
		}
	}
#endif

	return 0;
}

void CDOTA_Modifier_Item_StoutShield::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );
	
	DOTA_RETRIEVE_VALUE( damage_block_melee );
	DOTA_RETRIEVE_VALUE( damage_block_ranged );
	DOTA_RETRIEVE_VALUE( block_chance );
}