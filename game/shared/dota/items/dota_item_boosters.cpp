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
// Purpose: Energy Booster
//-----------------------------------------------------------------------------
class CDOTA_Item_EnergyBooster : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_EnergyBooster, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_energy_booster"; }
};

LINK_ENTITY_TO_CLASS( item_energy_booster, CDOTA_Item_EnergyBooster );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_EnergyBooster : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_EnergyBooster, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierManaBonus( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_mana;
};

LINK_MODIFIER_TO_CLASS( modifier_item_energy_booster, CDOTA_Modifier_Item_EnergyBooster );

void CDOTA_Modifier_Item_EnergyBooster::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MANA_BONUS, &CDOTA_Modifier_Item_EnergyBooster::GetModifierManaBonus );
}

ScriptVariant_t CDOTA_Modifier_Item_EnergyBooster::GetModifierManaBonus( KeyValues *pKV )
{
	return bonus_mana;
}

void CDOTA_Modifier_Item_EnergyBooster::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

	DOTA_RETRIEVE_VALUE( bonus_mana );
}



//-----------------------------------------------------------------------------
// Purpose: Point Booster
//-----------------------------------------------------------------------------
class CDOTA_Item_PointBooster : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_PointBooster, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_point_booster"; }
};

LINK_ENTITY_TO_CLASS( item_point_booster, CDOTA_Item_PointBooster );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_PointBooster : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_PointBooster, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierManaBonus( KeyValues *pKV );
	ScriptVariant_t GetModifierHealthBonus( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_mana;
	int bonus_health;
};

LINK_MODIFIER_TO_CLASS( modifier_item_point_booster, CDOTA_Modifier_Item_PointBooster );

void CDOTA_Modifier_Item_PointBooster::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MANA_BONUS, &CDOTA_Modifier_Item_PointBooster::GetModifierManaBonus );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_HEALTH_BONUS, &CDOTA_Modifier_Item_PointBooster::GetModifierHealthBonus );
}

ScriptVariant_t CDOTA_Modifier_Item_PointBooster::GetModifierManaBonus( KeyValues *pKV )
{
	return bonus_mana;
}

ScriptVariant_t CDOTA_Modifier_Item_PointBooster::GetModifierHealthBonus( KeyValues *pKV )
{
	return bonus_health;
}

void CDOTA_Modifier_Item_PointBooster::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

#ifdef GAME_DLL
	DOTA_RETRIEVE_VALUE( bonus_mana );
	DOTA_RETRIEVE_VALUE( bonus_health );
#endif
}


//-----------------------------------------------------------------------------
// Purpose: Vitality Booster
//-----------------------------------------------------------------------------
class CDOTA_Item_VitalityBooster : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_VitalityBooster, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_vitality_booster"; }
};

LINK_ENTITY_TO_CLASS( item_vitality_booster, CDOTA_Item_VitalityBooster );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_VitalityBooster : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_VitalityBooster, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierHealthBonus( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int bonus_health;
};

LINK_MODIFIER_TO_CLASS( modifier_item_vitality_booster, CDOTA_Modifier_Item_VitalityBooster );

void CDOTA_Modifier_Item_VitalityBooster::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MANA_BONUS, &CDOTA_Modifier_Item_VitalityBooster::GetModifierHealthBonus );
}

ScriptVariant_t CDOTA_Modifier_Item_VitalityBooster::GetModifierHealthBonus( KeyValues *pKV )
{
	return bonus_health;
}

void CDOTA_Modifier_Item_VitalityBooster::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

	DOTA_RETRIEVE_VALUE( bonus_health );
}