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
#define CDOTA_Unit_Hero_SandKing C_DOTA_Unit_Hero_SandKing
#else
#include "dota_base_ability.h"
#endif

#include "dota_utils.h"
#include "dota\dota_particle_manager.h"

class CDOTA_Unit_Hero_SandKing : public CDOTA_BaseNPC_Hero
{
public:
	DECLARE_CLASS( CDOTA_Unit_Hero_SandKing, CDOTA_BaseNPC_Hero );
	DECLARE_NETWORKCLASS();
};

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_Unit_Hero_SandKing, DT_DOTA_Unit_Hero_SandKing )

BEGIN_NETWORK_TABLE( CDOTA_Unit_Hero_SandKing, DT_DOTA_Unit_Hero_SandKing )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( npc_dota_hero_sand_king, CDOTA_Unit_Hero_SandKing );

//-----------------------------------------------------------------------------
// Sand King's Burrow Strike
//-----------------------------------------------------------------------------
class CDOTA_Ability_SandKing_BurrowStrike : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_SandKing_BurrowStrike, CDOTABaseAbility );

	virtual void OnUpgrade( void );

	virtual bool OnActionPhaseStart( void );
	virtual void OnSpellStart( void );

private:
	int burrow_radius;
	int burrow_segments;
	float burrow_duration;
	float burrow_airtime;
	int burrow_damage;
};

LINK_ENTITY_TO_CLASS( sandking_burrowstrike, CDOTA_Ability_SandKing_BurrowStrike );

//-----------------------------------------------------------------------------

void CDOTA_Ability_SandKing_BurrowStrike::OnUpgrade( void )
{
	DOTA_ABILITY_RETRIEVE_VALUE( burrow_radius );
	DOTA_ABILITY_RETRIEVE_VALUE( burrow_segments );
	DOTA_ABILITY_RETRIEVE_VALUE( burrow_duration );
	DOTA_ABILITY_RETRIEVE_VALUE( burrow_airtime );
	DOTA_ABILITY_RETRIEVE_VALUE( burrow_damage );
}

//-----------------------------------------------------------------------------

bool CDOTA_Ability_SandKing_BurrowStrike::OnActionPhaseStart( void )
{
#ifdef GAME_DLL
	CAutoKeyValues kv( "modifier_sandking_burrowstrike" );
	kv.SetFloat( "duration", GetSpecialValueFor( "burrow_anim_time" ) );

	GetCaster()->AddNewModifier( GetCaster(), this, "modifier_sandking_burrowstrike", kv );
#endif

	return true;
}

//-----------------------------------------------------------------------------

void CDOTA_Ability_SandKing_BurrowStrike::OnSpellStart( void )
{
#ifdef GAME_DLL
	Vector vPos = GetCursorPosition();
	Vector vDirection = vPos - GetCaster()->GetAbsOrigin();
	float fLength = vDirection.Length();
	vDirection.NormalizeInPlace();

	if ( fLength > GetCastRange() )
	{
		vPos = GetCaster()->GetAbsOrigin() + ( vDirection * GetCastRange() );
	}

	CUtlVector<EHANDLE> entities;
	for ( int i = 0; i < burrow_segments; i++ )
	{
		Vector vBurrowLoc = GetCaster()->GetAbsOrigin() + ( vDirection * GetCastRange() * ( i + 1 ) / burrow_segments );

		FindUnitsInRadius( GetCaster()->GetTeamNumber(), GetCaster()->GetAbsOrigin(), burrow_radius, &entities, FIND_GET_ALL_ENEMIES );
	}
	
	CUtlVector<EHANDLE> entitiesBurrowed;
	for ( int i = 0; i < entities.Count(); i++ )
	{
		if ( entitiesBurrowed.Find( entities[i] ) != entitiesBurrowed.InvalidIndex() )
			continue;

		GetCaster()->ApplyDamage( entities[i], burrow_damage, DAMAGE_TYPE_MAGICAL );
		AirTime( ToDOTABaseNPC( entities[i] ), burrow_airtime + burrow_duration, this, GetCaster() );

		entitiesBurrowed.AddToTail( entities[i] );
	}

	Vector vValidPos;
	FindClearSpaceForUnit( this, vPos, vValidPos );

	// Particle Effects
	int nBurrowStrikeParticleIndex = GetParticleManager()->CreateParticle( "sandking_burrowstrike", PATTACH_WORLDORIGIN, NULL );
	GetParticleManager()->SetParticleControl( nBurrowStrikeParticleIndex, 0, GetCaster()->GetAbsOrigin() );
	GetParticleManager()->SetParticleControl( nBurrowStrikeParticleIndex, 1, vValidPos );
	GetParticleManager()->ReleaseParticleIndex( nBurrowStrikeParticleIndex );

	GetCaster()->SetAbsOrigin( vValidPos );
#endif

}

//-----------------------------------------------------------------------------
// Sand King's Burrow Strike Modifier
//-----------------------------------------------------------------------------

class CDOTA_Modifier_Sand_King_BurrowStrike : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Sand_King_BurrowStrike, CDOTA_Buff );

	void DeclareFunctions( void );

	ScriptVariant_t GetOverrideAnimation( KeyValues *pKV );

};

LINK_MODIFIER_TO_CLASS( modifier_sandking_burrowstrike, CDOTA_Modifier_Sand_King_BurrowStrike );

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Sand_King_BurrowStrike::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_OVERRIDE_ANIMATION, &CDOTA_Modifier_Sand_King_BurrowStrike::GetOverrideAnimation );
}

//-----------------------------------------------------------------------------

ScriptVariant_t CDOTA_Modifier_Sand_King_BurrowStrike::GetOverrideAnimation( KeyValues *pKV )
{
	return ACT_DOTA_OVERRIDE_ABILITY_1;
}

//-----------------------------------------------------------------------------
// Sand King's Sand Storm
//-----------------------------------------------------------------------------
class CDOTA_Ability_SandKing_SandStorm: public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_SandKing_SandStorm, CDOTABaseAbility );

	virtual void OnSpellStart( void );
	virtual void OnSpellFinish( void );

};

LINK_ENTITY_TO_CLASS( sandking_sand_storm, CDOTA_Ability_SandKing_SandStorm );

//-----------------------------------------------------------------------------

void CDOTA_Ability_SandKing_SandStorm::OnSpellStart( void )
{
#ifdef GAME_DLL
	CAutoKeyValues kv( "modifier_sandking_sand_storm" );
	kv.SetFloat( "duration", GetDuration() );

	GetCaster()->AddNewModifier( GetCaster(), this, "modifier_sandking_sand_storm", kv );

	if ( !GetCaster()->IsMagicImmune() )
	{
		GetCaster()->AddNewModifier( GetCaster(), this, "modifier_sandking_sand_storm_invis", kv );
	}
#endif
}

//-----------------------------------------------------------------------------

void CDOTA_Ability_SandKing_SandStorm::OnSpellFinish( void )
{
#ifdef GAME_DLL
	GetCaster()->RemoveModifierByName( "modifier_sandking_sand_storm" );

	CDOTA_Buff *pInvisBuff = GetCaster()->FindModifierByName( "modifier_sandking_sand_storm_invis" );
	if ( pInvisBuff )
	{
		CAutoKeyValues kv( "modifier_sandking_sand_storm_invis" );
		kv.SetFloat( "duration", GetLevelSpecialValueFor( "sand_storm_invis_delay" ) );

		GetCaster()->AddNewModifier( GetCaster(), this, "modifier_sandking_sand_storm_invis", kv );
	}
#endif
}

//-----------------------------------------------------------------------------
// Sand King's Sand Storm Modifier
//-----------------------------------------------------------------------------

class CDOTA_Modifier_SandKing_SandStorm : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_SandKing_SandStorm, CDOTA_Buff );

	virtual void OnCreated( KeyValues *pKV );
	virtual void OnIntervalThink( void );
	virtual void DeclareFunctions( void );

	ScriptVariant_t GetOverrideAnimation( KeyValues *pKV );

private:

	int sand_storm_radius;
};

LINK_MODIFIER_TO_CLASS( modifier_sandking_sand_storm, CDOTA_Modifier_SandKing_SandStorm );

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_SandStorm::OnCreated( KeyValues *pKV )
{
#ifdef GAME_DLL
	StartIntervalThink( 1.0f );
#endif

	DOTA_RETRIEVE_VALUE( sand_storm_radius );

#ifdef GAME_DLL
	// Particle Effects
	Vector vecAOE = Vector( sand_storm_radius, sand_storm_radius, sand_storm_radius );
	int nSandStormParticleIndex1 = GetParticleManager()->CreateParticle( "sandking_sandstorm", PATTACH_ABSORIGIN, GetCaster() );
	GetParticleManager()->SetParticleControl( nSandStormParticleIndex1, 1, vecAOE );
	AddParticle( nSandStormParticleIndex1, false );

	int nSandStormParticleIndex2 = GetParticleManager()->CreateParticle( "sandking_sandstorm_cloud", PATTACH_ABSORIGIN, GetCaster() );
	GetParticleManager()->SetParticleControl( nSandStormParticleIndex2, 1, vecAOE );
	AddParticle( nSandStormParticleIndex2, false );

	int nSandStormParticleIndex3 = GetParticleManager()->CreateParticle( "sandking_sandstorm_sand", PATTACH_ABSORIGIN, GetCaster() );
	GetParticleManager()->SetParticleControl( nSandStormParticleIndex3, 1, vecAOE );
	AddParticle( nSandStormParticleIndex3, false );
#endif
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_SandStorm::OnIntervalThink( void )
{
#ifdef GAME_DLL
	CUtlVector<EHANDLE> entities;
	FindUnitsInRadius( GetCaster()->GetTeamNumber(), GetCaster()->GetAbsOrigin(), sand_storm_radius, &entities, FIND_GET_ALL_ENEMIES );

	for ( int i = 0; i < entities.Count(); i++ )
	{
		GetParent()->ApplyDamage( entities[i], GetAbility()->GetAbilityDamage(), DAMAGE_TYPE_MAGICAL );
	}
#endif
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_SandStorm::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_OVERRIDE_ANIMATION, &CDOTA_Modifier_SandKing_SandStorm::GetOverrideAnimation );
}

//-----------------------------------------------------------------------------

ScriptVariant_t CDOTA_Modifier_SandKing_SandStorm::GetOverrideAnimation( KeyValues *pKV )
{
	return ACT_DOTA_OVERRIDE_ABILITY_2;
}


//-----------------------------------------------------------------------------
// Sand King's Sand Storm Invis Modifier
//-----------------------------------------------------------------------------

class CDOTA_Modifier_SandKing_SandStorm_Invis : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_SandKing_SandStorm_Invis, CDOTA_Buff );

	virtual int CheckState( modifierstate state );
};

LINK_MODIFIER_TO_CLASS( modifier_sandking_sand_storm_invis, CDOTA_Modifier_SandKing_SandStorm_Invis );

int CDOTA_Modifier_SandKing_SandStorm_Invis::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_INVISIBLE )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}

//-----------------------------------------------------------------------------
// Sand King's Caustic Finale
//-----------------------------------------------------------------------------
class CDOTA_Ability_SandKing_CausticFinale : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_SandKing_CausticFinale, CDOTABaseAbility );

	const char *GetIntrinsicModifierName()	{ return "modifier_sand_king_caustic_finale";	}


};

LINK_ENTITY_TO_CLASS( sandking_caustic_finale, CDOTA_Ability_SandKing_CausticFinale );


//-----------------------------------------------------------------------------
// Sand King's Caustic Finale Modifier
//-----------------------------------------------------------------------------

class CDOTA_Modifier_SandKing_CausticFinale : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_SandKing_CausticFinale, CDOTA_Buff );

	bool IsHidden() { return true; }

	virtual void OnCreated( KeyValues *pKV );
	virtual void DeclareFunctions( void );

	ScriptVariant_t OnOrbEffect( KeyValues *pKV );

private:
	
	float caustic_finale_duration;
};

LINK_MODIFIER_TO_CLASS( modifier_sand_king_caustic_finale, CDOTA_Modifier_SandKing_CausticFinale );

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_CausticFinale::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( caustic_finale_duration );
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_CausticFinale::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_ORB_EFFECT, &CDOTA_Modifier_SandKing_CausticFinale::OnOrbEffect );
}

//-----------------------------------------------------------------------------

ScriptVariant_t CDOTA_Modifier_SandKing_CausticFinale::OnOrbEffect( KeyValues *pKV )
{
#ifdef GAME_DLL
	CDOTA_BaseNPC *pUnit = ToDOTABaseNPC( (CBaseEntity *)pKV->GetPtr( "unit" ) );
	CDOTA_BaseNPC *pTarget = ToDOTABaseNPC( (CBaseEntity *)pKV->GetPtr( "target" ) );
	if ( ( pUnit == GetParent() ) && ( pTarget != NULL ) )
	{
		CAutoKeyValues kv( "modifier_sandking_caustic_finale_orb" );
		kv.SetFloat( "duration", caustic_finale_duration );

		pTarget->AddNewModifier( GetParent(), GetAbility(), "modifier_sand_king_caustic_finale_orb", kv );
	}
#endif

	return 0;
}

//-----------------------------------------------------------------------------
// Sand King's Caustic Finale Orb Modifier
//-----------------------------------------------------------------------------

class CDOTA_Modifier_SandKing_CausticFinaleOrb : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_SandKing_CausticFinaleOrb, CDOTA_Buff );

	bool IsDebuff() { return true; }

	virtual void OnCreated( KeyValues *pKV );
	virtual void OnDestroy( void );

private:

	int caustic_finale_radius;
	int caustic_finale_damage;
};

LINK_MODIFIER_TO_CLASS( modifier_sand_king_caustic_finale_orb, CDOTA_Modifier_SandKing_CausticFinaleOrb );

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_CausticFinaleOrb::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( caustic_finale_radius );
	DOTA_RETRIEVE_VALUE( caustic_finale_damage );
#ifdef GAME_DLL
	// Particle Effects
	GetParticleManager()->ReleaseParticleIndex( GetParticleManager()->CreateParticle( "sandking_caustic_finale_debuff", PATTACH_ABSORIGIN, GetParent() ) );
#endif
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_CausticFinaleOrb::OnDestroy( void )
{
#ifdef GAME_DLL
	if ( GetParent()->GetHealth() <= 0 )
	{
		CUtlVector<EHANDLE> entities;
		FindUnitsInRadius( GetCaster()->GetTeamNumber(), GetParent()->GetAbsOrigin(), caustic_finale_radius, &entities, FIND_GET_ALL_ENEMIES );

		// Particle Effects
		GetParticleManager()->ReleaseParticleIndex( GetParticleManager()->CreateParticle( "sandking_caustic_finale_explode", PATTACH_ABSORIGIN, GetParent() ) );

		for ( int i = 0; i < entities.Count(); i++ )
		{
			GetCaster()->ApplyDamage( entities[i], caustic_finale_damage, DAMAGE_TYPE_MAGICAL );
		}
	}
#endif
}

//-----------------------------------------------------------------------------
// Sand King's Epicenter
//-----------------------------------------------------------------------------
class CDOTA_Ability_SandKing_Epicenter : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_SandKing_Epicenter, CDOTABaseAbility );

	virtual void OnSpellStart( void );

};

LINK_ENTITY_TO_CLASS( sandking_epicenter, CDOTA_Ability_SandKing_Epicenter );

//-----------------------------------------------------------------------------

void CDOTA_Ability_SandKing_Epicenter::OnSpellStart( void )
{
#ifdef GAME_DLL
	CAutoKeyValues kv( "modifier_sand_king_epicenter" );
	kv.SetFloat( "duration", GetDuration() );
		
	GetCaster()->AddNewModifier( GetCaster(), this, "modifier_sand_king_epicenter", kv );
#endif
}

//-----------------------------------------------------------------------------
// Sand King's Epicenter Modifier
//-----------------------------------------------------------------------------

#define EPICENTER_MAX_PULSES 11

class CDOTA_Modifier_SandKing_Epicenter : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_SandKing_Epicenter, CDOTA_Buff );

	virtual void OnCreated( KeyValues *pKV );
	virtual void OnIntervalThink( void );

private:

	int epicenter_pulses;
	int epicenter_radius[EPICENTER_MAX_PULSES];

	int m_iPulseCount;
};

LINK_MODIFIER_TO_CLASS( modifier_sand_king_epicenter, CDOTA_Modifier_SandKing_Epicenter );

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_Epicenter::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( epicenter_pulses );

	m_iPulseCount = 0;

#ifdef GAME_DLL
	if ( epicenter_pulses > 0 )
	{
		for ( int i = 0; i < epicenter_pulses && i < EPICENTER_MAX_PULSES; i++ )
		{
			epicenter_radius[i] = GetAbility()->GetLevelSpecialValueFor( "epicenter_radius", i );
		}

		StartIntervalThink( pKV->GetFloat( "duration" ) / epicenter_pulses );
	}
#endif
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_Epicenter::OnIntervalThink( void )
{
#ifdef GAME_DLL
	if ( m_iPulseCount > epicenter_pulses )
		return;

	CUtlVector<EHANDLE> entities;
	FindUnitsInRadius( GetParent()->GetTeamNumber(), GetParent()->GetAbsOrigin(), epicenter_radius[ m_iPulseCount ], &entities, FIND_GET_ALL_ENEMIES );

	for ( int i = 0; i < entities.Count(); i++ )
	{
		CDOTA_BaseNPC *pNPC = ToDOTABaseNPC( entities[i] );
		if ( pNPC )
		{
			GetParent()->ApplyDamage( pNPC, GetAbility()->GetAbilityDamage(), DAMAGE_TYPE_MAGICAL );

			CAutoKeyValues kv( "modifier_sand_king_epicenter_slow" );
			kv.SetFloat( "duration", GetAbility()->GetDuration() );

			pNPC->AddNewModifier( GetParent(), GetAbility(), "modifier_sand_king_epicenter_slow", kv );
		}
	}
	// Particle Effects
	Vector vecAOE = Vector( epicenter_radius[ m_iPulseCount ], epicenter_radius[ m_iPulseCount ], epicenter_radius[ m_iPulseCount ] );
	int nEpicenterParticleIndex = GetParticleManager()->CreateParticle( "sandking_epicenter", PATTACH_WORLDORIGIN, NULL );
	GetParticleManager()->SetParticleControl( nEpicenterParticleIndex, 0, GetParent()->GetAbsOrigin() );
	GetParticleManager()->SetParticleControl( nEpicenterParticleIndex, 1, vecAOE );
	GetParticleManager()->ReleaseParticleIndex( nEpicenterParticleIndex );

	m_iPulseCount++;
#endif
}

//-----------------------------------------------------------------------------
// Sand King's Epicenter Slow Modifier
//-----------------------------------------------------------------------------

class CDOTA_Modifier_SandKing_Epicenter_Slow : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_SandKing_Epicenter_Slow, CDOTA_Buff );

	bool IsDebuff() { return true; }

	virtual void OnCreated( KeyValues *pKV );

	void DeclareFunctions( void );
	ScriptVariant_t GetModifierMoveSpeedBonus_Percentage( KeyValues *pKV );

private:

	int epicenter_slow;
};

LINK_MODIFIER_TO_CLASS( modifier_sand_king_epicenter_slow, CDOTA_Modifier_SandKing_Epicenter_Slow );

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_Epicenter_Slow::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( epicenter_slow );
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_SandKing_Epicenter_Slow::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MOVESPEED_BONUS_PERCENTAGE, &CDOTA_Modifier_SandKing_Epicenter_Slow::GetModifierMoveSpeedBonus_Percentage );
}

//-----------------------------------------------------------------------------

ScriptVariant_t CDOTA_Modifier_SandKing_Epicenter_Slow::GetModifierMoveSpeedBonus_Percentage( KeyValues *pKV )
{
	return epicenter_slow;
}

//-----------------------------------------------------------------------------
