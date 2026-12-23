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
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Item_EmptyBottle : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_EmptyBottle, CDOTA_Item );

	void OnSpellStart( void );
	void Precache( void );
	const char *GetIntrinsicModifierName( void ) { return "modifier_item_empty_bottle"; }
};

LINK_ENTITY_TO_CLASS( item_bottle, CDOTA_Item_EmptyBottle );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CDOTA_Item_EmptyBottle::OnSpellStart( void )
{
	BaseClass::OnSpellStart();

#ifdef GAME_DLL
	CAutoKeyValues kv( "CDOTA_Item_Tango::OnSpellStart" );
	kv.SetInt( "health_restore", GetLevelSpecialValueFor( "health_restore" ) );
	kv.SetInt( "mana_restore", GetLevelSpecialValueFor( "mana_restore" ) );
	kv.SetInt( "duration", GetLevelSpecialValueFor( "restore_time" ) );

	GetCaster()->AddNewModifier( GetCaster(), this, "modifier_bottle_regeneration", kv );

	SpendCharge();
#endif

}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CDOTA_Item_EmptyBottle::Precache( void )
{
	PrecacheParticleSystem( "healing_tango" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_EmptyBottle : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_EmptyBottle, CDOTA_Buff_Item );

	void OnCreated( KeyValues *pKV );
	void OnIntervalThink( void );

private:

};

LINK_MODIFIER_TO_CLASS( modifier_item_empty_bottle, CDOTA_Modifier_Item_EmptyBottle );

void CDOTA_Modifier_Item_EmptyBottle::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

	if( IsServerDll() )
	{
		StartIntervalThink( 1.0 );
	}
}

void CDOTA_Modifier_Item_EmptyBottle::OnIntervalThink( void )
{
#ifdef GAME_DLL
	CDOTA_Buff *pFountainBuff = ((CDOTA_BaseNPC*)GetParent())->FindModifierByName( "modifier_fountain_aura" );

	if ( pFountainBuff )
	{
		if ( ((CDOTA_Item*)GetAbility())->GetCurrentCharges() != ((CDOTA_Item*)GetAbility())->GetInitialCharges() )
		{
			((CDOTA_Item*)GetAbility())->SetCurrentCharges( ((CDOTA_Item*)GetAbility())->GetInitialCharges() );
		}
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_BottleRegeneration : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_BottleRegeneration, CDOTA_Buff );

	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );

	ScriptVariant_t GetModifierConstantHealthRegen( KeyValues *pKV );
	ScriptVariant_t GetModifierConstantManaRegen( KeyValues *pKV );

	ScriptVariant_t OnTakeDamage( KeyValues *pKV );

	const char *GetTexture( void ) { return "vgui/hud/itemicons/item_bottle"; }

private:
	int health_restore;
	int mana_restore;
};

LINK_MODIFIER_TO_CLASS( modifier_bottle_regeneration, CDOTA_Modifier_BottleRegeneration );

void CDOTA_Modifier_BottleRegeneration::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_HEALTH_REGEN_CONSTANT, &CDOTA_Modifier_BottleRegeneration::GetModifierConstantHealthRegen );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MANA_REGEN_CONSTANT, &CDOTA_Modifier_BottleRegeneration::GetModifierConstantManaRegen );
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_TAKEDAMAGE, &CDOTA_Modifier_BottleRegeneration::OnTakeDamage );
}

void CDOTA_Modifier_BottleRegeneration::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

	health_restore = pKV->GetInt( "health_restore" );
	mana_restore = pKV->GetInt( "mana_restore" );

	if ( IsClientDll() )
	{
		AddParticle( GetParticleManager()->CreateParticle( "healing_tango", PATTACH_ABSORIGIN_FOLLOW, GetParent() ) );
	}
}

ScriptVariant_t CDOTA_Modifier_BottleRegeneration::GetModifierConstantHealthRegen( KeyValues *pKV )
{
	return health_restore / GetDuration();
}

ScriptVariant_t CDOTA_Modifier_BottleRegeneration::GetModifierConstantManaRegen( KeyValues *pKV )
{
	return mana_restore / GetDuration();
}

ScriptVariant_t CDOTA_Modifier_BottleRegeneration::OnTakeDamage( KeyValues *pKV )
{
#ifdef GAME_DLL
	if ( pKV->GetPtr("unit") == GetParent() )
	{
		Destroy();
	}
#endif

	return 0;
}