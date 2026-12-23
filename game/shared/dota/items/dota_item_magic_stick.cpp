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
// Purpose: Magic Stick
//-----------------------------------------------------------------------------
class CDOTA_Item_MagicStick : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_MagicStick, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_magic_stick"; }
	virtual void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( item_magic_stick, CDOTA_Item_MagicStick );

void CDOTA_Item_MagicStick::OnSpellStart( void )
{
#ifdef GAME_DLL
	int newHealth = GetCaster()->GetHealth() + ( GetCurrentCharges() * 15 );
	int newMana = GetCaster()->GetMana() + ( GetCurrentCharges() * 15 );

	GetCaster()->SetHealth( MIN( newHealth, GetCaster()->GetMaxHealth() ) );
	GetCaster()->SetMana( MIN( newMana, GetCaster()->GetMaxMana() ) );

	SetCurrentCharges( 0 );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_MagicStick : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_MagicStick, CDOTA_Buff_Item );

	ScriptVariant_t OnAbilityExecuted( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int charge_radius;
	int max_charges;
};

LINK_MODIFIER_TO_CLASS( modifier_item_magic_stick, CDOTA_Modifier_Item_MagicStick );

void CDOTA_Modifier_Item_MagicStick::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( charge_radius );
	DOTA_RETRIEVE_VALUE( max_charges );
}

void CDOTA_Modifier_Item_MagicStick::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_ABILITY_EXECUTED, &CDOTA_Modifier_Item_MagicStick::OnAbilityExecuted );
}

ScriptVariant_t CDOTA_Modifier_Item_MagicStick::OnAbilityExecuted( KeyValues *pKV )
{

#ifdef GAME_DLL
	if ( pKV->GetPtr( "unit" ) )
	{
		CDOTA_BaseNPC *pNPC = (CDOTA_BaseNPC *)pKV->GetPtr( "unit" );

		if ( pNPC && pNPC->InSameTeam( GetParent() ) == false )
		{
			if ( GetParent()->IsEntityInRange( pNPC, charge_radius ) )
			{
				if ( GetItem()->GetCurrentCharges() < max_charges )
				{
					GetItem()->AddCharges( 1 );
				}
			}
		}
	}
#endif

	return 0;
}