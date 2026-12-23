//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"

#ifdef CLIENT_DLL
#include "dota\c_dota_base_ability.h"
#define CDOTABaseAbility C_DOTABaseAbility
#define CDOTA_BaseNPC C_DOTA_BaseNPC
#define CDOTA_BaseNPC_Hero C_DOTA_BaseNPC_Hero
#define CDOTA_Unit_Hero_StormSpirit C_DOTA_Unit_Hero_StormSpirit
#else
#include "dota_base_ability.h"
#endif

#include "dota\dota_particle_manager.h"
#include "activitylist.h"

#ifdef GAME_DLL
CDOTA_BaseNPC *Thinker_Create( CBaseEntity *pCaster, CBaseEntity *pAbility, const char *pScriptName, KeyValues *pKV, Vector vOrigin, int iTeam, bool bExactPosition );
#endif

class CDOTA_Unit_Hero_StormSpirit : public CDOTA_BaseNPC_Hero
{
public:
	DECLARE_CLASS( CDOTA_Unit_Hero_StormSpirit, CDOTA_BaseNPC_Hero );
	DECLARE_NETWORKCLASS();
};

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_Unit_Hero_StormSpirit, DT_DOTA_Unit_Hero_StormSpirit )

BEGIN_NETWORK_TABLE( CDOTA_Unit_Hero_StormSpirit, DT_DOTA_Unit_Hero_StormSpirit )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( npc_dota_hero_storm_spirit, CDOTA_Unit_Hero_StormSpirit );

//-----------------------------------------------------------------------------
// Purpose: Storm Spirit's Static Remnant
//-----------------------------------------------------------------------------
class CDOTA_Ability_StormSpirit_StaticRemnant : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_StormSpirit_StaticRemnant, CDOTABaseAbility );

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( storm_spirit_static_remnant, CDOTA_Ability_StormSpirit_StaticRemnant );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CDOTA_Ability_StormSpirit_StaticRemnant::OnSpellStart( void )
{
	BaseClass::OnSpellStart();

#ifdef GAME_DLL
	KeyValues *pKV = new KeyValues( "modifier_storm_spirit_static_remnant_thinker" );

	pKV->SetInt( "static_remnant_radius", GetLevelSpecialValueFor( "static_remnant_radius" ) );
	pKV->SetInt( "static_remnant_damage_radius", GetLevelSpecialValueFor( "static_remnant_damage_radius" ) );
	pKV->SetFloat( "static_remnant_delay", GetLevelSpecialValueFor( "static_remnant_delay" ) );

	Thinker_Create( GetCaster(), this, "modifier_storm_spirit_static_remnant_thinker", pKV, GetCaster()->WorldSpaceCenter(), GetTeamNumber(), true );

	pKV->deleteThis();
#endif

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_StormSpirit_StaticRemnantThinker : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_StormSpirit_StaticRemnantThinker, CDOTA_Buff );

	void OnCreated( KeyValues *pKV );
	void OnIntervalThink( void );

private:

	int m_iSearchRadius;
	int m_iDamageRadius;
};

LINK_MODIFIER_TO_CLASS( modifier_storm_spirit_static_remnant_thinker, CDOTA_Modifier_StormSpirit_StaticRemnantThinker );

void CDOTA_Modifier_StormSpirit_StaticRemnantThinker::OnCreated( KeyValues *pKV )
{
	if ( IsServerDll() )
	{
		StartIntervalThink( pKV->GetFloat( "static_remnant_delay" ) );
	}

	m_iSearchRadius = pKV->GetInt( "static_remnant_radius" );
	m_iDamageRadius = pKV->GetInt( "static_remnant_damage_radius" );

#ifdef CLIENT_DLL
	AddParticle( GetParticleManager()->CreateParticle( "stormspirit_static_remnant", PATTACH_ABSORIGIN, GetCaster() ) );
#endif

}

void CDOTA_Modifier_StormSpirit_StaticRemnantThinker::OnIntervalThink( void )
{
#ifdef GAME_DLL

	bool bRemove = false;

	CUtlVector< EHANDLE > entities;
	FindUnitsInRadius( GetParent()->GetTeamNumber(), GetParent()->WorldSpaceCenter(), m_iSearchRadius, &entities, FIND_GET_ALL_ENEMIES );

	if ( entities.Count() > 0 )
	{
		entities.RemoveAll();

		FindUnitsInRadius( GetParent()->GetTeamNumber(), GetParent()->WorldSpaceCenter(), m_iDamageRadius, &entities, FIND_GET_ALL_ENEMIES );

		for ( int i = 0; i < entities.Count(); i++ )
		{
			CDOTA_BaseNPC *pUnit = (CDOTA_BaseNPC *)entities[i].Get();

			if ( pUnit == NULL )
				continue;
	
			GetParent()->ApplyDamage( pUnit, GetAbility()->GetAbilityDamage(), DAMAGE_TYPE_MAGICAL );
		}

		bRemove = true;
		
	}

	if ( (gpGlobals->curtime - GetCreationTime()) >= GetAbility()->GetDuration() || bRemove == true )
	{
		UTIL_Remove( GetParent() );
	}

	StartIntervalThink( 0.1 );
#endif

}

//-----------------------------------------------------------------------------
// Purpose: Storm Spirit's Electric Vortex
//-----------------------------------------------------------------------------
class CDOTA_Ability_StormSpirit_ElectricVortex : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_StormSpirit_ElectricVortex, CDOTABaseAbility );

	void OnSpellStart( void );

};

LINK_ENTITY_TO_CLASS( storm_spirit_electric_vortex, CDOTA_Ability_StormSpirit_ElectricVortex );

void CDOTA_Ability_StormSpirit_ElectricVortex::OnSpellStart( void )
{
	BaseClass::OnSpellStart();

#ifdef GAME_DLL
	KeyValues *pKV = new KeyValues( "modifier_storm_spirit_electric_vortex_pull" );

	//This is the grapple
	pKV->SetFloat( "duration", GetDuration() );
	pKV->SetInt( "electric_vortex_pull_units_per_second", GetLevelSpecialValueFor( "electric_vortex_pull_units_per_second" ) );
	((CDOTA_BaseNPC*)GetCursorTarget())->AddNewModifier( GetCaster(), this, "modifier_storm_spirit_electric_vortex_pull", pKV );

	//This is the self slow buff
	pKV->SetInt( "duration", GetLevelSpecialValueFor( "electric_vortex_self_slow_duration" ) );
	pKV->SetInt( "electric_vortex_self_slow", GetLevelSpecialValueFor( "electric_vortex_self_slow" ) );
	GetCaster()->AddNewModifier( GetCaster(), this, "modifier_storm_spirit_electric_vortex_self_slow", pKV );

	pKV->deleteThis();
#endif

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_StormSpirit_ElectricVortex_SelfSlow : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_StormSpirit_ElectricVortex_SelfSlow, CDOTA_Buff );

	void DeclareFunctions( void );
	ScriptVariant_t GetModifierMoveSpeedBonus_Percentage( KeyValues *pKV );
	bool IsDebuff( void ) { return true; }
	virtual const char *GetTexture( void ) { return "vgui/hud/spellicons/storm_spirit_electric_vortex"; }
	void OnCreated( KeyValues *pKV );

private:

	int electric_vortex_self_slow;
};

LINK_MODIFIER_TO_CLASS( modifier_storm_spirit_electric_vortex_self_slow, CDOTA_Modifier_StormSpirit_ElectricVortex_SelfSlow );

void CDOTA_Modifier_StormSpirit_ElectricVortex_SelfSlow::OnCreated( KeyValues *pKV )
{
	electric_vortex_self_slow = pKV->GetInt( "electric_vortex_self_slow" );
}

void CDOTA_Modifier_StormSpirit_ElectricVortex_SelfSlow::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MOVESPEED_BONUS_PERCENTAGE, &CDOTA_Modifier_StormSpirit_ElectricVortex_SelfSlow::GetModifierMoveSpeedBonus_Percentage );
}

ScriptVariant_t CDOTA_Modifier_StormSpirit_ElectricVortex_SelfSlow::GetModifierMoveSpeedBonus_Percentage( KeyValues *pKV )
{
	return electric_vortex_self_slow;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_StormSpirit_ElectricVortex_Pull : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_StormSpirit_ElectricVortex_Pull, CDOTA_Buff );

	void OnCreated( KeyValues *pKV );
	void OnIntervalThink( void );
	int CheckState( modifierstate state );

private:

	Vector m_vDestination;
	Vector m_vDirection;

	int electric_vortex_pull_units_per_second;
};

LINK_MODIFIER_TO_CLASS( modifier_storm_spirit_electric_vortex_pull, CDOTA_Modifier_StormSpirit_ElectricVortex_Pull );

void CDOTA_Modifier_StormSpirit_ElectricVortex_Pull::OnCreated( KeyValues *pKV )
{
	m_vDestination = GetCaster()->GetAbsOrigin();
	m_vDirection = GetCaster()->Forward();

#ifdef GAME_DLL
	StartIntervalThink( 0.0 );

	int iParticleIndex = GetParticleManager()->CreateParticle( "stormspirit_electric_vortex", PATTACH_CUSTOMORIGIN, GetParent() );
	Vector vParticlePos = m_vDestination;
	vParticlePos.z += 4;
	vParticlePos += m_vDirection * 64;
	GetParticleManager()->SetParticleControl( iParticleIndex, 0, vParticlePos );
	GetParticleManager()->SetParticleControlEnt( iParticleIndex, 1, GetParent(), PATTACH_POINT_FOLLOW, "attach_hitloc" );

	AddParticle( iParticleIndex, false );
#endif

	electric_vortex_pull_units_per_second = pKV->GetInt( "electric_vortex_pull_units_per_second" );
}

void CDOTA_Modifier_StormSpirit_ElectricVortex_Pull::OnIntervalThink( void )
{
	if ( IsServerDll() )
	{
		Vector vPullDirection = m_vDestination - GetParent()->GetAbsOrigin();

		VectorNormalize( vPullDirection );
		GetParent()->SetAbsOrigin( GetParent()->GetAbsOrigin() + vPullDirection * ( electric_vortex_pull_units_per_second * 0.1 ) );
	}
}

int CDOTA_Modifier_StormSpirit_ElectricVortex_Pull::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_STUNNED )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}

//-----------------------------------------------------------------------------
// Purpose: Storm Spirit's Overload
//-----------------------------------------------------------------------------
class CDOTA_Ability_StormSpirit_Overload : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_StormSpirit_Overload, CDOTABaseAbility );

	const char *GetIntrinsicModifierName()
	{
		return "modifier_storm_spirit_overload_passive";
	}

	void Precache( void );
};
int ACT_STORM_SPIRIT_OVERLOAD_IDLE_OVERRIDE = 0;
int ACT_STORM_SPIRIT_OVERLOAD_RUN_OVERRIDE = 0;

LINK_ENTITY_TO_CLASS( storm_spirit_overload, CDOTA_Ability_StormSpirit_Overload );


void CDOTA_Ability_StormSpirit_Overload::Precache( void )
{
	BaseClass::Precache();

	ACT_STORM_SPIRIT_OVERLOAD_IDLE_OVERRIDE = ActivityList_RegisterPrivateActivity( "ACT_STORM_SPIRIT_OVERLOAD_IDLE_OVERRIDE" );
	ACT_STORM_SPIRIT_OVERLOAD_RUN_OVERRIDE = ActivityList_RegisterPrivateActivity( "ACT_STORM_SPIRIT_OVERLOAD_RUN_OVERRIDE" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_StormSpirit_Overload_Passive : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_StormSpirit_Overload_Passive, CDOTA_Buff );

	void DeclareFunctions( void );
	virtual const char *GetTexture( void ) { return "vgui/hud/spellicons/storm_spirit_overload"; }
	ScriptVariant_t OnAbilityExecuted( KeyValues *pKV );
	ScriptVariant_t OnAttacked( KeyValues *pKV );
	ScriptVariant_t GetOverrideAnimation( KeyValues *pKV );
	void OnCreated( KeyValues *pKV );

	CDOTA_Modifier_StormSpirit_Overload_Passive()
	{
		m_bActive = false;
	}

private:

	int m_iParticleIndex;
	bool m_bActive;
	int overload_aoe;
};

LINK_MODIFIER_TO_CLASS( modifier_storm_spirit_overload_passive, CDOTA_Modifier_StormSpirit_Overload_Passive );

void CDOTA_Modifier_StormSpirit_Overload_Passive::OnCreated( KeyValues *pKV )
{
	overload_aoe = ((CDOTABaseAbility *)GetAbility())->GetLevelSpecialValueFor( "overload_aoe" );
}

void CDOTA_Modifier_StormSpirit_Overload_Passive::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_ABILITY_EXECUTED, &CDOTA_Modifier_StormSpirit_Overload_Passive::OnAbilityExecuted );
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_ATTACKED, &CDOTA_Modifier_StormSpirit_Overload_Passive::OnAttacked );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_OVERRIDE_ANIMATION, &CDOTA_Modifier_StormSpirit_Overload_Passive::GetOverrideAnimation );
}

ScriptVariant_t CDOTA_Modifier_StormSpirit_Overload_Passive::GetOverrideAnimation( KeyValues *pKV )
{
	if ( m_bActive == true )
	{
		int iSequence = GetParent()->GetBaseAnimating()->GetSequence();

		if ( GetParent()->GetBaseAnimating()->GetSequenceActivity( iSequence ) == ACT_DOTA_IDLE )
			return ACT_STORM_SPIRIT_OVERLOAD_IDLE_OVERRIDE;
		else if ( GetParent()->GetBaseAnimating()->GetSequenceActivity( iSequence ) == ACT_DOTA_RUN )
			return ACT_STORM_SPIRIT_OVERLOAD_RUN_OVERRIDE;
	}


	return ACT_INVALID;
}

ScriptVariant_t CDOTA_Modifier_StormSpirit_Overload_Passive::OnAbilityExecuted( KeyValues *pKV )
{
	if ( pKV->GetPtr( "unit" ) == GetParent() )
	{
		if ( m_bActive == false )
		{
			m_iParticleIndex = GetParticleManager()->CreateParticle( "stormspirit_overload_ambient", PATTACH_CUSTOMORIGIN, GetParent() );
			GetParticleManager()->SetParticleControlEnt( m_iParticleIndex, 0, GetParent(), PATTACH_POINT_FOLLOW, "attach_attack1" );
		}

		m_bActive = true;
	}
	
	return 0;
}

ScriptVariant_t CDOTA_Modifier_StormSpirit_Overload_Passive::OnAttacked( KeyValues *pKV )
{
#ifdef GAME_DLL
	if ( pKV->GetPtr( "attacker" ) == GetParent() && m_bActive == true && pKV->GetPtr( "unit" ) )
	{
		CBaseEntity *pTarget = (CBaseEntity *)pKV->GetPtr( "unit" );

		m_bActive = false;

		GetParticleManager()->DestroyParticleEffect( m_iParticleIndex, false );

		CUtlVector< EHANDLE > entities;
		FindUnitsInRadius( GetParent()->GetTeamNumber(), pTarget->GetAbsOrigin(), overload_aoe, &entities, FIND_GET_ALL_ENEMIES );

		GetParticleManager()->ReleaseParticleIndex( GetParticleManager()->CreateParticle( "stormspirit_overload_discharge", PATTACH_ABSORIGIN, pTarget ) );

		for ( int i = 0; i < entities.Count(); i++ )
		{
			CDOTA_BaseNPC *pUnit = (CDOTA_BaseNPC *)entities[i].Get();

			if ( pUnit == NULL )
				continue;

			KeyValues *pNewKV = new KeyValues( "modifier_storm_spirit_overload_debuff" );
			pNewKV->SetFloat( "duration", GetAbility()->GetDuration() );

			GetParent()->AddNewModifier( pUnit, GetAbility(), "modifier_storm_spirit_overload_debuff", pNewKV );

			pNewKV->deleteThis();
		}
	}

#endif

	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_StormSpirit_OverloadSlow : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_StormSpirit_OverloadSlow, CDOTA_Buff );

	void DeclareFunctions( void );
	ScriptVariant_t GetModifierMoveSpeedBonus_Percentage( KeyValues *pKV );
	ScriptVariant_t GetModifierAttackSpeedBonus_Constant( KeyValues *pKV );
	virtual const char *GetTexture( void ) { return "vgui/hud/spellicons/storm_spirit_overload"; }
	void OnCreated( KeyValues *pKV );

private:

	int overload_move_slow;
	int overload_attack_slow;

};

LINK_MODIFIER_TO_CLASS( modifier_storm_spirit_overload_debuff, CDOTA_Modifier_StormSpirit_OverloadSlow );

void CDOTA_Modifier_StormSpirit_OverloadSlow::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( overload_move_slow );
	DOTA_RETRIEVE_VALUE( overload_move_slow );
}

void CDOTA_Modifier_StormSpirit_OverloadSlow::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MOVESPEED_BONUS_PERCENTAGE, &CDOTA_Modifier_StormSpirit_OverloadSlow::GetModifierMoveSpeedBonus_Percentage );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_ATTACKSPEED_BONUS_CONSTANT, &CDOTA_Modifier_StormSpirit_OverloadSlow::GetModifierAttackSpeedBonus_Constant );
}

ScriptVariant_t CDOTA_Modifier_StormSpirit_OverloadSlow::GetModifierMoveSpeedBonus_Percentage( KeyValues *pKV )
{
	return overload_move_slow;
}

ScriptVariant_t CDOTA_Modifier_StormSpirit_OverloadSlow::GetModifierAttackSpeedBonus_Constant( KeyValues *pKV )
{
	return overload_attack_slow;
}


//-----------------------------------------------------------------------------
// Purpose: Storm Spirit's Ball Lightning
//-----------------------------------------------------------------------------
class CDOTA_Ability_StormSpirit_BallLightning : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_StormSpirit_BallLightning, CDOTABaseAbility );

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( storm_spirit_ball_lightning, CDOTA_Ability_StormSpirit_BallLightning );

void CDOTA_Ability_StormSpirit_BallLightning::OnSpellStart( void )
{
	BaseClass::OnSpellStart();

#ifdef GAME_DLL
	KeyValues *pKV = new KeyValues( "modifier_storm_spirit_ball_lightning" );

	pKV->SetFloat( "duration", -1 );
	pKV->SetString( "destination", UTIL_VarArgs( "%f %f %f", GetCursorPosition().x, GetCursorPosition().y, GetCursorPosition().z ) );
	pKV->SetInt( "ball_lightning_move_speed", GetLevelSpecialValueFor( "ball_lightning_move_speed" ) );
	pKV->SetInt( "ball_lightning_initial_mana_base", GetLevelSpecialValueFor( "ball_lightning_initial_mana_base" ) );
	pKV->SetInt( "ball_lightning_initial_mana_percentage", GetLevelSpecialValueFor( "ball_lightning_initial_mana_percentage" ) );
	pKV->SetInt( "ball_lightning_aoe", GetLevelSpecialValueFor( "ball_lightning_aoe" ) );

	GetCaster()->AddNewModifier( GetCaster(), this, "modifier_storm_spirit_ball_lightning", pKV );

	pKV->deleteThis();
#endif

}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_StormSpirit_BallLightning : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_StormSpirit_BallLightning, CDOTA_Buff );

	CDOTA_Modifier_StormSpirit_BallLightning()
	{
		m_flDistanceTraveled = 0.0;
	}

	virtual const char *GetTexture( void ) { return "vgui/hud/spellicons/storm_spirit_ball_lightning"; }
	virtual int CheckState( modifierstate state );

	void OnCreated( KeyValues *pKV );
	void OnIntervalThink( void );

	float GetTravelManaCost( void );
	int GetTravelSpeed( void );

private:

	Vector m_vDestination;
	Vector m_vStartPosition;
	float m_flDistanceTraveled;

	int ball_lightning_initial_mana_base; 
	int ball_lightning_initial_mana_percentage; 
	int ball_lightning_move_speed;
	int ball_lightning_aoe;
};

LINK_MODIFIER_TO_CLASS( modifier_storm_spirit_ball_lightning, CDOTA_Modifier_StormSpirit_BallLightning );


void CDOTA_Modifier_StormSpirit_BallLightning::OnCreated( KeyValues *pKV )
{
	if ( IsServerDll() )
	{
		float flVec[3];
		UTIL_StringToVector( flVec, pKV->GetString( "destination") );

		m_vDestination = Vector( flVec[0], flVec[1], flVec[2] );
		m_vStartPosition = GetParent()->GetAbsOrigin();

		ball_lightning_move_speed = pKV->GetInt( "ball_lightning_move_speed" );
		ball_lightning_initial_mana_base = pKV->GetInt( "ball_lightning_initial_mana_base" );
		ball_lightning_initial_mana_percentage = pKV->GetInt( "ball_lightning_initial_mana_percentage" );

		ball_lightning_aoe = pKV->GetInt( "ball_lightning_aoe" );

		StartIntervalThink( 0.0 );
	}
	else
	{
		int iParticleIndex = GetParticleManager()->CreateParticle( "stormspirit_ball_lightning", PATTACH_CUSTOMORIGIN, GetParent() );
		GetParticleManager()->SetParticleControlEnt( iParticleIndex, 0, GetParent(), PATTACH_POINT_FOLLOW, "attach_hitloc" );
		AddParticle( iParticleIndex, false );
	}
}


float CDOTA_Modifier_StormSpirit_BallLightning::GetTravelManaCost( void )
{
	return ball_lightning_initial_mana_base + ( GetParent()->GetMaxMana() * ( ball_lightning_initial_mana_percentage / 100.0 ) );
}

int CDOTA_Modifier_StormSpirit_BallLightning::GetTravelSpeed( void )
{
	return ball_lightning_move_speed; 
}

void CDOTA_Modifier_StormSpirit_BallLightning::OnIntervalThink( void )
{
#ifdef GAME_DLL

	Vector vDirection = m_vDestination - GetParent()->GetAbsOrigin();
		VectorNormalize( vDirection );

		GetParent()->SetAbsOrigin( GetParent()->GetAbsOrigin() + vDirection * ( GetTravelSpeed() * 0.1 ) );

		Vector vDirPost = m_vDestination - GetParent()->GetAbsOrigin();
		float flLength = vDirPost.Length2D();
		VectorNormalize( vDirPost );

		//Check to see if we've gone past the target, velocity might be too high.
		float flDot = DotProduct( vDirection, vDirPost );

		if ( flLength <= GetParent()->CollisionProp()->BoundingRadius2D() || flDot < 0.0 )
		{
			Destroy();
		}

		m_flDistanceTraveled += flLength;

		//Reduce mana and do damage
		if ( m_flDistanceTraveled > 100 )
		{
			m_flDistanceTraveled -= 100;
			GetParent()->ReduceMana( GetTravelManaCost() );

			CUtlVector< EHANDLE > entities;
			FindUnitsInRadius( GetParent()->GetTeamNumber(), GetParent()->WorldSpaceCenter(), ball_lightning_aoe, &entities, FIND_GET_ALL_ENEMIES );

			for ( int i = 0; i < entities.Count(); i++ )
			{
				GetParent()->ApplyDamage( entities[i], GetAbility()->GetDamage(), DAMAGE_TYPE_MAGICAL );
			}
		}

		//Out of mana? Then we're done
		if ( GetParent()->GetMana() <= GetTravelManaCost() )
		{
			Destroy();
		}
#endif

}

int CDOTA_Modifier_StormSpirit_BallLightning::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_STUNNED )
		return MODIFIER_STATE_VALUE_ENABLED;

	if ( state == MODIFIER_STATE_INVULNERABLE )
		return MODIFIER_STATE_VALUE_ENABLED;

	if ( state == MODIFIER_STATE_NO_UNIT_COLLISION )
		return MODIFIER_STATE_VALUE_ENABLED;

	if ( state == MODIFIER_STATE_NO_ATTACK )
		return MODIFIER_STATE_VALUE_ENABLED;

	if ( state == MODIFIER_STATE_NO_ORDERS )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}
