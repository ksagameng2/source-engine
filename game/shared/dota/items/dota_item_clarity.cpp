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
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Item_Clarity : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_Clarity, CDOTA_Item );

	void OnSpellStart( void );
	void Precache( void );
};

LINK_ENTITY_TO_CLASS( item_clarity, CDOTA_Item_Clarity );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CDOTA_Item_Clarity::OnSpellStart( void )
{
	BaseClass::OnSpellStart();

#ifdef GAME_DLL
	KeyValues *pKV = new KeyValues( "CDOTA_Item_Clarity::OnSpellStart" );
	pKV->SetInt( "total_mana", GetLevelSpecialValueFor( "total_mana" ) );
	pKV->SetInt( "duration", GetLevelSpecialValueFor( "buff_duration" ) );

	GetCaster()->AddNewModifier( GetCaster(), this, "modifier_clarity_potion", pKV );

	SpendCharge();
#endif

}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CDOTA_Item_Clarity::Precache( void )
{
	PrecacheParticleSystem( "healing_clarity" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_ClarityPotion : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_ClarityPotion, CDOTA_Buff );

	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
	ScriptVariant_t GetModifierConstantManaRegen( KeyValues *pKV );
	ScriptVariant_t OnTakeDamage( KeyValues *pKV );
	const char *GetTexture( void ) { return "vgui/hud/itemicons/item_clarity"; }

private:
	int m_iManaAmount;
};

LINK_MODIFIER_TO_CLASS( modifier_clarity_potion, CDOTA_Modifier_ClarityPotion );

void CDOTA_Modifier_ClarityPotion::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MANA_REGEN_CONSTANT, &CDOTA_Modifier_ClarityPotion::GetModifierConstantManaRegen );
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_TAKEDAMAGE, &CDOTA_Modifier_ClarityPotion::OnTakeDamage );
}

void CDOTA_Modifier_ClarityPotion::OnCreated( KeyValues *pKV )
{
	m_iManaAmount = pKV->GetInt( "total_mana" );

	if ( IsClientDll() )
	{
		AddParticle( GetParticleManager()->CreateParticle( "healing_clarity", PATTACH_ABSORIGIN_FOLLOW, GetParent() ) );
	}
}

ScriptVariant_t CDOTA_Modifier_ClarityPotion::GetModifierConstantManaRegen( KeyValues *pKV )
{
	return m_iManaAmount / GetDuration();
}

ScriptVariant_t CDOTA_Modifier_ClarityPotion::OnTakeDamage( KeyValues *pKV )
{
	//Just got hit, destroy the clarity buff
	if ( pKV->GetPtr("unit") == GetParent() )
	{
		Destroy();
	}

	return 0;
}