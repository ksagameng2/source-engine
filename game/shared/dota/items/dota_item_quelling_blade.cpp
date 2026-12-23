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
#include "dota_tree.h"
#endif

#include "dota\dota_particle_manager.h"


//-----------------------------------------------------------------------------
// Purpose: Quelling Blade
//-----------------------------------------------------------------------------
class CDOTA_Item_QuellingBlade : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_QuellingBlade, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_quelling_blade"; }

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( item_quelling_blade, CDOTA_Item_QuellingBlade );

void CDOTA_Item_QuellingBlade::OnSpellStart( void )
{
#ifdef GAME_DLL
	if ( GetCursorTarget() )
	{
		((CDOTA_Tree*)GetCursorTarget())->SetActive( false );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_QuellingBlade : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_QuellingBlade, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierDamageOutgoing_Percentage( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int damage_bonus;
	int damage_bonus_ranged;
};

LINK_MODIFIER_TO_CLASS( modifier_item_quelling_blade, CDOTA_Modifier_Item_QuellingBlade );

void CDOTA_Modifier_Item_QuellingBlade::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_DAMAGEOUTGOING_PERCENTAGE, &CDOTA_Modifier_Item_QuellingBlade::GetModifierDamageOutgoing_Percentage );
}

ScriptVariant_t CDOTA_Modifier_Item_QuellingBlade::GetModifierDamageOutgoing_Percentage( KeyValues *pKV )
{
	CDOTA_BaseNPC *pTarget = (CDOTA_BaseNPC *)pKV->GetPtr( "target" );
	CDOTA_BaseNPC *pAttacker = (CDOTA_BaseNPC *)pKV->GetPtr( "attacker" );

	if ( pTarget == NULL || pAttacker == NULL )
		return 0;

#ifdef GAME_DLL
	if ( pTarget->IsHero() == false )
	{
		if ( pAttacker->IsRangedAttacker() )
		{
			return damage_bonus_ranged;
		}
		else
		{
			return damage_bonus;
		}
	}
#endif

	return 0;
}

void CDOTA_Modifier_Item_QuellingBlade::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );
	
	DOTA_RETRIEVE_VALUE( damage_bonus );
	DOTA_RETRIEVE_VALUE( damage_bonus_ranged );
}