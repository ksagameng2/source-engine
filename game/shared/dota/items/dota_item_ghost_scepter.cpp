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
// Purpose: Ghost Scepter
//-----------------------------------------------------------------------------
class CDOTA_Item_GhostScepter: public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_GhostScepter, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_ghost_scepter"; }

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( item_ghost, CDOTA_Item_GhostScepter );

void CDOTA_Item_GhostScepter::OnSpellStart( void )
{
#ifdef GAME_DLL
	if ( !GetCaster()->IsMagicImmune() )
	{
		CAutoKeyValues kv( "modifier_item_ghost_scepter" );
		kv.SetFloat( "duration", GetLevelSpecialValueFor( "duration" ) );
		kv.SetInt( "extra_spell_damage_percent", GetLevelSpecialValueFor( "extra_spell_damage_percent" ) );

		GetCaster()->AddNewModifier( GetCaster(), this, "modifier_ghost_state", kv );
	}
#endif

}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_GhostScepter : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_GhostScepter, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierBonusStats_All( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_all_stats;
};

LINK_MODIFIER_TO_CLASS( modifier_item_belt_of_strength, CDOTA_Modifier_Item_GhostScepter );

void CDOTA_Modifier_Item_GhostScepter::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_all_stats );
}

void CDOTA_Modifier_Item_GhostScepter::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_STRENGTH_BONUS, &CDOTA_Modifier_Item_GhostScepter::GetModifierBonusStats_All );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_AGILITY_BONUS, &CDOTA_Modifier_Item_GhostScepter::GetModifierBonusStats_All );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_INTELLECT_BONUS, &CDOTA_Modifier_Item_GhostScepter::GetModifierBonusStats_All );
}

ScriptVariant_t CDOTA_Modifier_Item_GhostScepter::GetModifierBonusStats_All ( KeyValues *pKV )
{
	return bonus_all_stats;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_GhostScepter_Active : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_GhostScepter_Active, CDOTA_Buff );

	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
	int CheckState( modifierstate state );

	ScriptVariant_t GetModifierIncomingSpellDamage_Percentage( KeyValues *pKV );
	ScriptVariant_t OnStateChanged( KeyValues *pKV );

private:
	int extra_spell_damage_percent;
};

void CDOTA_Modifier_GhostScepter_Active::OnCreated( KeyValues *pKV )
{
#ifdef GAME_DLL
	DeselectAsEnemy( GetParent() );
#endif

	extra_spell_damage_percent = pKV->GetInt( "extra_spell_damage_percent" );
}

void CDOTA_Modifier_GhostScepter_Active::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_INCOMING_SPELL_DAMAGE_PERCENTAGE, &CDOTA_Modifier_GhostScepter_Active::GetModifierIncomingSpellDamage_Percentage );
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_STATE_CHANGED, &CDOTA_Modifier_GhostScepter_Active::OnStateChanged );
}

ScriptVariant_t CDOTA_Modifier_GhostScepter_Active::GetModifierIncomingSpellDamage_Percentage( KeyValues *pKV )
{
	return extra_spell_damage_percent;
}

int CDOTA_Modifier_GhostScepter_Active::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_NO_ATTACK )
		return MODIFIER_STATE_VALUE_ENABLED;

	if ( state == MODIFIER_STATE_NO_ATTACKED )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}

ScriptVariant_t CDOTA_Modifier_GhostScepter_Active::OnStateChanged( KeyValues *pKV )
{

#ifdef GAME_DLL
	if ( pKV->GetPtr( "unit" ) == GetParent() )
	{
		if ( GetParent()->IsMagicImmune() )
		{
			Destroy();
		}
	}
#endif

	return 0;
}