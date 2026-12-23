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
class CDOTA_Item_BootsOfSpeed : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_BootsOfSpeed, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_boots_of_speed"; }
};

LINK_ENTITY_TO_CLASS( item_boots, CDOTA_Item_BootsOfSpeed );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_BootsOfSpeed : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_BootsOfSpeed, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierMoveSpeedBonus_Special_Boots( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );

private:

	int bonus_movement_speed;
};

LINK_MODIFIER_TO_CLASS( modifier_item_boots_of_speed, CDOTA_Modifier_Item_BootsOfSpeed );

void CDOTA_Modifier_Item_BootsOfSpeed::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MOVESPEED_BONUS_UNIQUE, &CDOTA_Modifier_Item_BootsOfSpeed::GetModifierMoveSpeedBonus_Special_Boots );
}

ScriptVariant_t CDOTA_Modifier_Item_BootsOfSpeed::GetModifierMoveSpeedBonus_Special_Boots( KeyValues *pKV )
{
	return bonus_movement_speed;
}

void CDOTA_Modifier_Item_BootsOfSpeed::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_movement_speed );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Item_Recipe_BootsOfTravel : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_Recipe_BootsOfTravel, CDOTA_Item );
};

LINK_ENTITY_TO_CLASS( item_recipe_travel_boots, CDOTA_Item_Recipe_BootsOfTravel );


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Item_BootsOfTravel : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_BootsOfTravel, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_boots_of_travel"; }

	void Precache( void );
	void OnSpellStart( void );
	void OnSpellFinish();
	void OnSpellInterrupted();

	bool ContinueCasting( void ) { return m_hTeleportTarget != NULL; }
	bool OnActionPhaseStart( void );
private:

	int m_iTeleportParticle;
	EHANDLE m_hTeleportTarget;
};

LINK_ENTITY_TO_CLASS( item_travel_boots, CDOTA_Item_BootsOfTravel );

void CDOTA_Item_BootsOfTravel::Precache( void )
{
	BaseClass::Precache();

	PrecacheParticleSystem( "teleport_start" );
	PrecacheParticleSystem( "teleport_end" );

	m_iTeleportParticle = -1;
}

bool CDOTA_Item_BootsOfTravel::OnActionPhaseStart( void )
{
	m_iTeleportParticle = -1;

#ifdef GAME_DLL
	CUtlVector< EHANDLE > entities;
	FindUnitsInRadius( GetCaster()->GetTeamNumber(), GetCursorPosition(), FIND_UNITS_EVERYWHERE, &entities, FIND_GET_ALLIED_BASIC | FIND_GET_ALLIED_MECHANICALS | FIND_GET_ALLIED_BUILDINGS, FIND_CLOSEST );

	if ( entities.Count() )
	{
		m_hTeleportTarget = entities[0];
		return true;
	}
#endif

	return false;
}

void CDOTA_Item_BootsOfTravel::OnSpellStart( void )
{
	BaseClass::OnSpellStart();

#ifdef GAME_DLL
	if ( m_hTeleportTarget )
	{
		m_iTeleportParticle = GetParticleManager()->CreateParticle( "teleport_start", PATTACH_ABSORIGIN, GetCaster() );
		GetParticleManager()->SetParticleControl( m_iTeleportParticle, 1, m_hTeleportTarget->GetAbsOrigin() );

		KeyValues *pKV = new KeyValues( "modifier_boots_of_travel_incoming" );
		((CDOTA_BaseNPC*)m_hTeleportTarget.Get())->AddNewModifier( GetCaster(), this, "modifier_boots_of_travel_incoming", pKV );
		pKV->deleteThis();
	}
#endif
}

void CDOTA_Item_BootsOfTravel::OnSpellFinish()
{
#ifdef GAME_DLL

	if ( m_hTeleportTarget )
	{
		Vector vDestination; 
		FindClearSpaceForUnit( GetCaster(), m_hTeleportTarget->GetAbsOrigin(), vDestination );

		GetCaster()->Teleport( &vDestination, &vec3_angle, &vec3_origin );

		((CDOTA_BaseNPC*)m_hTeleportTarget.Get())->GetModifierManager()->RemoveModifierByName( "modifier_boots_of_travel_incoming" );
	}
	
	if ( m_iTeleportParticle != -1 )
		GetParticleManager()->DestroyParticleEffect( m_iTeleportParticle, false );

	m_hTeleportTarget = NULL;
#endif
}

void CDOTA_Item_BootsOfTravel::OnSpellInterrupted()
{
#ifdef GAME_DLL
	if ( m_iTeleportParticle != -1 )
		GetParticleManager()->DestroyParticleEffect( m_iTeleportParticle, true );

	if ( m_hTeleportTarget )
	{
		((CDOTA_BaseNPC*)m_hTeleportTarget.Get())->GetModifierManager()->RemoveModifierByName( "modifier_boots_of_travel_incoming" );
	}

	m_hTeleportTarget = NULL;
#endif
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_BootsOfTravel : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_BootsOfTravel, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierMoveSpeedBonus_Special_Boots( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );

private:

	int bonus_movement_speed;
};

LINK_MODIFIER_TO_CLASS( modifier_item_boots_of_travel, CDOTA_Modifier_Item_BootsOfTravel );

void CDOTA_Modifier_Item_BootsOfTravel::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MOVESPEED_BONUS_UNIQUE, &CDOTA_Modifier_Item_BootsOfTravel::GetModifierMoveSpeedBonus_Special_Boots );
}

ScriptVariant_t CDOTA_Modifier_Item_BootsOfTravel::GetModifierMoveSpeedBonus_Special_Boots( KeyValues *pKV )
{
	return bonus_movement_speed;
}

void CDOTA_Modifier_Item_BootsOfTravel::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_movement_speed );
}

class CDOTA_Modifier_BootsOfTravel_Incoming : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_BootsOfTravel_Incoming, CDOTA_Buff );

	int CheckState( modifierstate state );
	bool IsDebuff( void ) { return true; }
	int	GetAttributes( void ) { return MODIFIER_ATTRIBUTE_MULTIPLE; }
};

LINK_MODIFIER_TO_CLASS( modifier_boots_of_travel_incoming, CDOTA_Modifier_BootsOfTravel_Incoming );

int CDOTA_Modifier_BootsOfTravel_Incoming::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_STUNNED )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Item_Recipe_PowerTreads : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_Recipe_PowerTreads, CDOTA_Item );
};

LINK_ENTITY_TO_CLASS( item_recipe_power_treads, CDOTA_Item_Recipe_PowerTreads );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_PowerTreads : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_PowerTreads, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierMoveSpeedBonus_Special_Boots( KeyValues *pKV );
	ScriptVariant_t GetModifierAttackSpeedBonus_Constant( KeyValues *pKV );
	ScriptVariant_t GetModifierBonusStats_All( KeyValues *pKV );
	
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
	void SwitchStat( int iStat );

private:

	int bonus_movement_speed;
	int bonus_attack_speed;
	int bonus_stat;
};

LINK_MODIFIER_TO_CLASS( modifier_item_power_treads, CDOTA_Modifier_Item_PowerTreads );

void CDOTA_Modifier_Item_PowerTreads::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MOVESPEED_BONUS_UNIQUE, &CDOTA_Modifier_Item_PowerTreads::GetModifierMoveSpeedBonus_Special_Boots );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_ATTACKSPEED_BONUS_CONSTANT, &CDOTA_Modifier_Item_PowerTreads::GetModifierAttackSpeedBonus_Constant );
}

void CDOTA_Modifier_Item_PowerTreads::SwitchStat( int iStat )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_STRENGTH_BONUS, NULL );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_AGILITY_BONUS, NULL );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_INTELLECT_BONUS, NULL );

	//Strength 
	switch ( iStat )
	{
		case 0:
		default:
			{
				//Strength
				DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_STRENGTH_BONUS, &CDOTA_Modifier_Item_PowerTreads::GetModifierBonusStats_All );
				break;
			}
		case 1:
			{
				//Agility
				DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_AGILITY_BONUS, &CDOTA_Modifier_Item_PowerTreads::GetModifierBonusStats_All );
				break;
			}
		case 2:
			{
				//Intellect
				DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_STATS_INTELLECT_BONUS, &CDOTA_Modifier_Item_PowerTreads::GetModifierBonusStats_All );
				break;
			}
	}
}

ScriptVariant_t CDOTA_Modifier_Item_PowerTreads::GetModifierMoveSpeedBonus_Special_Boots( KeyValues *pKV )
{
	return bonus_movement_speed;
}

ScriptVariant_t CDOTA_Modifier_Item_PowerTreads::GetModifierAttackSpeedBonus_Constant( KeyValues *pKV )
{
	return bonus_attack_speed;
}

ScriptVariant_t CDOTA_Modifier_Item_PowerTreads::GetModifierBonusStats_All( KeyValues *pKV )
{
	return bonus_stat;
}

void CDOTA_Modifier_Item_PowerTreads::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_movement_speed );
	DOTA_RETRIEVE_VALUE( bonus_attack_speed );
	DOTA_RETRIEVE_VALUE( bonus_stat );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Item_PowerTreads : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_PowerTreads, CDOTA_Item );
	
	const char *GetIntrinsicModifierName( void ){ return "modifier_item_power_treads"; }
	void OnCombine( int i );
	void OnSpellStart( void );
	void SetStat( int iStat );
	void OnEquip( void );

private:

	int m_iStat;
};

LINK_ENTITY_TO_CLASS( item_power_treads, CDOTA_Item_PowerTreads );

void CDOTA_Item_PowerTreads::OnCombine( int i )
{
	SetStat( i );
}

void CDOTA_Item_PowerTreads::OnSpellStart( void )
{
	BaseClass::OnSpellStart();

	//Toggle between all of the 3 attributes
	SetStat( ( m_iStat + 1 ) % 3 );
}

void CDOTA_Item_PowerTreads::OnEquip( void )
{
#ifdef GAME_DLL
	BaseClass::OnEquip();
	
	SetStat( m_iStat );
#endif
}

void CDOTA_Item_PowerTreads::SetStat( int iStat )
{
#ifdef GAME_DLL
	m_iStat = iStat;
	
	if ( GetIntrinsicBuff() )
	{
		((CDOTA_Modifier_Item_PowerTreads*)GetIntrinsicBuff())->SwitchStat( m_iStat );

		if ( GetCaster()->IsHero() )
		{
			((CDOTA_BaseNPC_Hero*)GetCaster())->CalculateStatBonus();
		}
	}
#endif
}



//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Item_Recipe_PhaseBoots : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_Recipe_PhaseBoots, CDOTA_Item );
};

LINK_ENTITY_TO_CLASS( item_recipe_phase_boots, CDOTA_Item_Recipe_PhaseBoots );


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Item_PhaseBoots : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_PhaseBoots, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_phase_boots"; }

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( item_phase_boots, CDOTA_Item_PhaseBoots );

void CDOTA_Item_PhaseBoots::OnSpellStart( void )
{
	BaseClass::OnSpellStart();

#ifdef GAME_DLL
	KeyValues *pKV = new KeyValues( "modifier_item_phase_boots_active" );
	pKV->SetFloat( "duration", GetLevelSpecialValueFor("phase_duration") );
	pKV->SetInt( "phase_movement_speed", GetLevelSpecialValueFor("phase_movement_speed") );

	GetCaster()->AddNewModifier( GetCaster(), this, "modifier_item_phase_boots_active", pKV );

	pKV->deleteThis();
#endif
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_PhaseBoots : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_PhaseBoots, CDOTA_Buff_Item );

	ScriptVariant_t GetModifierMoveSpeedBonus_Special_Boots( KeyValues *pKV );
	ScriptVariant_t GetModifierPreAttack_BonusDamage( KeyValues *pKV );

	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );

private:

	int bonus_movement_speed;
	int bonus_damage;
};

LINK_MODIFIER_TO_CLASS( modifier_item_phase_boots, CDOTA_Modifier_Item_PhaseBoots );

void CDOTA_Modifier_Item_PhaseBoots::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MOVESPEED_BONUS_UNIQUE, &CDOTA_Modifier_Item_PhaseBoots::GetModifierMoveSpeedBonus_Special_Boots );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE, &CDOTA_Modifier_Item_PhaseBoots::GetModifierPreAttack_BonusDamage );
}

ScriptVariant_t CDOTA_Modifier_Item_PhaseBoots::GetModifierMoveSpeedBonus_Special_Boots( KeyValues *pKV )
{
	return bonus_movement_speed;
}

ScriptVariant_t CDOTA_Modifier_Item_PhaseBoots::GetModifierPreAttack_BonusDamage( KeyValues *pKV )
{
	return bonus_damage;
}

void CDOTA_Modifier_Item_PhaseBoots::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( bonus_movement_speed );
	DOTA_RETRIEVE_VALUE( bonus_damage );
}

class CDOTA_Modifier_Item_PhaseBoots_Active : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_PhaseBoots_Active, CDOTA_Buff );

	int CheckState( modifierstate state );
	ScriptVariant_t GetModifierMoveSpeedBonus_Percentage( KeyValues *pKV );
	ScriptVariant_t OnAbilityExecuted( KeyValues *pKV );

	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
	const char *GetTexture( void ) { return "vgui/hud/itemicons/item_phase_boots"; }

private:

	int phase_movement_speed;
};

LINK_MODIFIER_TO_CLASS( modifier_item_phase_boots_active, CDOTA_Modifier_Item_PhaseBoots_Active );

int CDOTA_Modifier_Item_PhaseBoots_Active::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_NO_UNIT_COLLISION )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}

void CDOTA_Modifier_Item_PhaseBoots_Active::OnCreated( KeyValues *pKV )
{
#ifdef GAME_DLL
	phase_movement_speed = pKV->GetInt( "phase_movement_speed" );
#endif

}

void CDOTA_Modifier_Item_PhaseBoots_Active::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MOVESPEED_BONUS_PERCENTAGE, &CDOTA_Modifier_Item_PhaseBoots_Active::GetModifierMoveSpeedBonus_Percentage );
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_ABILITY_EXECUTED, &CDOTA_Modifier_Item_PhaseBoots_Active::OnAbilityExecuted );
}

ScriptVariant_t CDOTA_Modifier_Item_PhaseBoots_Active::GetModifierMoveSpeedBonus_Percentage( KeyValues *pKV )
{
	return phase_movement_speed;
}

ScriptVariant_t CDOTA_Modifier_Item_PhaseBoots_Active::OnAbilityExecuted( KeyValues *pKV )
{
	if ( pKV->GetPtr( "unit" ) == GetParent() )
	{
		Destroy();
	}

	return 0;
}