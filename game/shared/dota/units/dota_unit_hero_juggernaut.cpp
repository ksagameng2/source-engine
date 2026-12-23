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
	#define CDOTA_Unit_Hero_Juggernaut C_DOTA_Unit_Hero_Juggernaut
#else
	#include "dota_base_ability.h"
#endif

#include "dota_utils.h"
#include "soundenvelope.h"
#include "dota\dota_particle_manager.h"


class CDOTA_Unit_Hero_Juggernaut : public CDOTA_BaseNPC_Hero
{
public:
	DECLARE_CLASS( CDOTA_Unit_Hero_Juggernaut, CDOTA_BaseNPC_Hero );
	DECLARE_NETWORKCLASS();
	
	void Spawn( void );
	void Event_Killed( const CTakeDamageInfo &info );
	CDOTA_Unit_Hero_Juggernaut()
	{
		m_iParticleSwordGlowIndex = -1;
	}

private:
	int m_iParticleSwordGlowIndex;
};

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_Unit_Hero_Juggernaut, DT_DOTA_Unit_Hero_Juggernaut )

BEGIN_NETWORK_TABLE( CDOTA_Unit_Hero_Juggernaut, DT_DOTA_Unit_Hero_Juggernaut )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( npc_dota_hero_juggernaut, CDOTA_Unit_Hero_Juggernaut );


//************************************
// Method:    Spawn
// FullName:  CDOTA_Unit_Hero_Juggernaut::Spawn
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Unit_Hero_Juggernaut::Spawn( void )
{
	BaseClass::Spawn();

#ifdef GAME_DLL
	if ( m_iParticleSwordGlowIndex == -1 )
	{
		m_iParticleSwordGlowIndex = GetParticleManager()->CreateParticle( "jugg_weapon_glow", PATTACH_CUSTOMORIGIN, this );

		GetParticleManager()->SetParticleControlEnt( m_iParticleSwordGlowIndex, 0, this, PATTACH_POINT_FOLLOW, "blade_attachment" );
	}
	
	SetBodygroup( 1, 1 );
#endif
	
}

//************************************
// Method:    Event_Killed
// FullName:  CDOTA_Unit_Hero_Juggernaut::Event_Killed
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: const CTakeDamageInfo & info
//************************************
void CDOTA_Unit_Hero_Juggernaut::Event_Killed( const CTakeDamageInfo &info )
{
#ifdef GAME_DLL
	BaseClass::Event_Killed( info );

	GetParticleManager()->DestroyParticleEffect( m_iParticleSwordGlowIndex, true );

	SetBodygroup( 1, 0 );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Juggernaut's Blade Fury
//-----------------------------------------------------------------------------
class CDOTA_Ability_Juggernaut_BladeFury : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Juggernaut_BladeFury, CDOTABaseAbility );

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( juggernaut_blade_fury, CDOTA_Ability_Juggernaut_BladeFury );

void CDOTA_Ability_Juggernaut_BladeFury::OnSpellStart( void )
{
#ifdef GAME_DLL
	CAutoKeyValues kv( "modifier_juggernaught_blade_fury" );

	kv.SetFloat( "duration", GetDuration() );
	kv.SetInt( "damage", GetAbilityDamage() );
	kv.SetFloat( "blade_fury_damage_tick", GetLevelSpecialValueFor( "blade_fury_damage_tick" ) );
	kv.SetInt( "blade_fury_radius", GetLevelSpecialValueFor( "blade_fury_radius" ) );

	GetCaster()->AddNewModifier( GetCaster(), this, "modifier_juggernaut_blade_fury", kv );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Juggernaut's Blade Fury Buff
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Juggernaut_BladeFury : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Juggernaut_BladeFury, CDOTA_Buff );

	void OnCreated( KeyValues *pKV );
	void OnDestroy( void );
	void OnIntervalThink( void );
	void DeclareFunctions( void );
	ScriptVariant_t GetOverrideAnimation( KeyValues *pKV );
	bool IsMagicImmune( void ) { return true; }
	bool IsSilenced( void ) { return true; }

	CDOTA_Modifier_Juggernaut_BladeFury()
	{
#ifdef CLIENT_DLL
		m_pBladeFurySoundPatch = NULL;
#endif
	}

private:

	float blade_fury_radius;
	float blade_fury_damage_tick;

#ifdef CLIENT_DLL
	CSoundPatch *m_pBladeFurySoundPatch;
#endif
};

LINK_MODIFIER_TO_CLASS( modifier_juggernaut_blade_fury, CDOTA_Modifier_Juggernaut_BladeFury );

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_BladeFury::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_OVERRIDE_ANIMATION, &CDOTA_Modifier_Juggernaut_BladeFury::GetOverrideAnimation );
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_BladeFury::OnCreated( KeyValues *pKV )
{
	blade_fury_radius = pKV->GetInt( "blade_fury_radius" );
	blade_fury_damage_tick = pKV->GetFloat( "blade_fury_damage_tick" );
#ifdef GAME_DLL
	StartIntervalThink( blade_fury_damage_tick );
#else
	int iIndex = GetParticleManager()->CreateParticle( "juggernaut_blade_fury", PATTACH_ABSORIGIN_FOLLOW, GetParent() );
	GetParticleManager()->SetParticleControl( iIndex, 5, Vector( blade_fury_radius, 0, 0 ) );
	AddParticle( iIndex );

	CLocalPlayerFilter filter;
	m_pBladeFurySoundPatch = CSoundEnvelopeController::GetController().SoundCreate( filter, GetParent()->entindex(), "Hero_Juggernaut.BladeFuryStart" );
	CSoundEnvelopeController::GetController().Play( m_pBladeFurySoundPatch, 1.0f, 100.0f );
#endif
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_BladeFury::OnDestroy( void )
{
	BaseClass::OnDestroy();

#ifdef CLIENT_DLL
	CSoundEnvelopeController::GetController().SoundDestroy( m_pBladeFurySoundPatch );
	m_pBladeFurySoundPatch = NULL;

	GetParent()->EmitSound( "Hero_Juggernaut.BladeFuryStop" ); 
#endif

}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_BladeFury::OnIntervalThink( void )
{
#ifdef GAME_DLL
	CDOTA_BaseNPC *pParent = GetParent();
	CDOTABaseAbility *pAbility = GetAbility();

	if ( pParent == NULL || pAbility == NULL )
		return;

	CUtlVector<EHANDLE> entities;
	FindUnitsInRadius( GetParent()->GetTeamNumber(), GetParent()->GetAbsOrigin(), blade_fury_radius, &entities, FIND_GET_ALL_ENEMIES );

	for ( int i = 0; i < entities.Count(); i++ )
	{
		GetCaster()->ApplyDamageInflictor( entities[i], pAbility->GetAbilityDamage() * blade_fury_damage_tick, DAMAGE_TYPE_MAGICAL, pAbility );
	}
#endif
}

//-----------------------------------------------------------------------------

ScriptVariant_t CDOTA_Modifier_Juggernaut_BladeFury::GetOverrideAnimation( KeyValues *pKV )
{
	return (int)ACT_DOTA_OVERRIDE_ABILITY_1;
}

//-----------------------------------------------------------------------------
// Juggernaut's Healing Ward
//-----------------------------------------------------------------------------
class CDOTA_Ability_Juggernaut_HealingWard : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Juggernaut_HealingWard, CDOTABaseAbility );

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( juggernaut_healing_ward, CDOTA_Ability_Juggernaut_HealingWard );

//-----------------------------------------------------------------------------

void CDOTA_Ability_Juggernaut_HealingWard::OnSpellStart( void )
{
#ifdef GAME_DLL
	CAutoKeyValues kv( "modifier_juggernaut_healing_ward" );
	kv.SetInt( "healing_ward_heal_tick", GetLevelSpecialValueFor( "healing_ward_heal_tick" ) );
	kv.SetInt( "healing_ward_aura_radius", GetLevelSpecialValueFor( "healing_ward_aura_radius" ) );

	CDOTA_BaseNPC *pWard = DOTA_CreateUnitByName( "npc_dota_juggernaut_healing_ward", GetCursorPosition() );
	if ( pWard )
	{
		kv.SetFloat( "duration", -1 );
		pWard->AddNewModifier( GetCaster(), this, "modifier_magic_immune", kv );
		pWard->AddNewModifier( GetCaster(), this, "modifier_phased", kv );
	
		kv.SetFloat( "duration", GetDuration() );
		pWard->AddNewModifier( GetCaster(), this, "modifier_kill", kv );
	
		CAutoKeyValues kvaura( "modifier_juggernaut_healing_ward_aura" );
		kvaura.SetBool( "aura", true );
		kvaura.SetString( "aura_apply_modifier", "modifier_juggernaut_healing_ward_heal" );
		kvaura.SetInt( "aura_radius", GetLevelSpecialValueFor( "healing_ward_aura_radius" ) );
		kvaura.SetInt( "aura_search_pattern", FIND_GET_ALL_ALLIES );

		pWard->AddNewModifier( GetCaster(), this, "modifier_juggernaut_healing_ward_aura", kvaura );

		pWard->ChangeTeam( GetCaster()->GetTeamNumber() );
		pWard->SetOwnerEntity( GetCaster() );

		CDOTAPlayer *pPlayer = ToDOTAPlayer( GetParent()->GetOwnerEntity() );

		if ( pPlayer )
		{
			pWard->SetControllableByPlayer( pPlayer->entindex() );
			pPlayer->AddUnitToSelection( pWard );		
		}
	}
#endif
}

//-----------------------------------------------------------------------------
// Juggernaut's Healing Ward Aura
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Juggernaut_Healing_Ward_Aura : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Juggernaut_Healing_Ward_Aura, CDOTA_Buff );

	CDOTA_Modifier_Juggernaut_Healing_Ward_Aura()
	{
		m_pHealingWardSoundPatch = NULL;
	}

	void OnCreated( KeyValues *pKV );
	void OnDestroy( void );

private:

	CSoundPatch *m_pHealingWardSoundPatch;
};

LINK_MODIFIER_TO_CLASS( modifier_juggernaut_healing_ward_aura, CDOTA_Modifier_Juggernaut_Healing_Ward_Aura );

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_Healing_Ward_Aura::OnCreated( KeyValues *pKV )
{
#ifdef CLIENT_DLL
	float fAuraRadius = pKV->GetInt( "aura_radius");

	int iIndex = GetParticleManager()->CreateParticle( "juggernaut_healing_ward", PATTACH_ABSORIGIN_FOLLOW, GetParent() );
	GetParticleManager()->SetParticleControl( iIndex, 1, Vector( fAuraRadius, 0, -fAuraRadius ) );
	AddParticle( iIndex );

	CLocalPlayerFilter filter;
	m_pHealingWardSoundPatch = CSoundEnvelopeController::GetController().SoundCreate( filter, GetParent()->entindex(), "Hero_Juggernaut.HealingWardStart" );
	CSoundEnvelopeController::GetController().Play( m_pHealingWardSoundPatch, 1.0f, 100.0f );
#endif
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_Healing_Ward_Aura::OnDestroy( void )
{
#ifdef CLIENT_DLL
	if ( m_pHealingWardSoundPatch )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pHealingWardSoundPatch );
		m_pHealingWardSoundPatch = NULL;

		GetParent()->EmitSound( "Hero_Juggernaut.HealingWardStop" ); 
	}
#endif
}

//-----------------------------------------------------------------------------
// Juggernaut's Healing Ward Heal
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Juggernaut_Healing_Ward_Heal : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Juggernaut_Healing_Ward_Heal, CDOTA_Buff );

	void OnCreated( KeyValues *pKV );
	void DeclareFunctions( void );

	ScriptVariant_t GetModifierPercentageHealthRegen( KeyValues *pKV );

private:

	int healing_ward_heal_amount;
};

LINK_MODIFIER_TO_CLASS( modifier_juggernaut_healing_ward_heal, CDOTA_Modifier_Juggernaut_Healing_Ward_Heal );

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_Healing_Ward_Heal::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_HEALTH_REGEN_PERCENTAGE, &CDOTA_Modifier_Juggernaut_Healing_Ward_Heal::GetModifierPercentageHealthRegen );
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_Healing_Ward_Heal::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( healing_ward_heal_amount );
}

//-----------------------------------------------------------------------------

ScriptVariant_t CDOTA_Modifier_Juggernaut_Healing_Ward_Heal::GetModifierPercentageHealthRegen( KeyValues *pKV )
{
	return healing_ward_heal_amount;
}

//-----------------------------------------------------------------------------
// Juggernaut's Blade Dance
//-----------------------------------------------------------------------------
class CDOTA_Ability_Juggernaut_BladeDance : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Juggernaut_BladeDance, CDOTABaseAbility );

	const char *GetIntrinsicModifierName()
	{
		return "modifier_juggernaut_blade_dance";
	}
};

LINK_ENTITY_TO_CLASS( juggernaut_blade_dance, CDOTA_Ability_Juggernaut_BladeDance );

//-----------------------------------------------------------------------------
// Juggernaut's Blade Dance Buff
//-----------------------------------------------------------------------------

class CDOTA_Modifier_Juggernaut_BladeDance : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Juggernaut_BladeDance, CDOTA_Buff );

	void DeclareFunctions( void );
	virtual const char *GetTexture( void ) { return "vgui/hud/spellicons/juggernaut_blade_dance"; }

	ScriptVariant_t GetModifierPreAttack_CriticalStrike( KeyValues *pKV );

	void OnCreated( KeyValues *pKV );
	void OnRefresh( KeyValues *pKV );

private:

	float blade_dance_crit_mult;
	int blade_dance_crit_chance;
};

void CDOTA_Modifier_Juggernaut_BladeDance::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_PREATTACK_CRITICALSTRIKE, &CDOTA_Modifier_Juggernaut_BladeDance::GetModifierPreAttack_CriticalStrike );
}

void CDOTA_Modifier_Juggernaut_BladeDance::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( blade_dance_crit_mult );
	DOTA_RETRIEVE_VALUE( blade_dance_crit_chance );
}

void CDOTA_Modifier_Juggernaut_BladeDance::OnRefresh( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( blade_dance_crit_chance );
}

ScriptVariant_t CDOTA_Modifier_Juggernaut_BladeDance::GetModifierPreAttack_CriticalStrike( KeyValues *pKV )
{
	if ( blade_dance_crit_chance > RandomInt( 0, 100 ) )
	{
		GetParent()->EmitSound( "Hero_Juggernaut.SwordAttackSpecial" );
		return blade_dance_crit_mult;
	}

	return 0.0f;
}

LINK_MODIFIER_TO_CLASS( modifier_juggernaut_blade_dance, CDOTA_Modifier_Juggernaut_BladeDance );

//-----------------------------------------------------------------------------
// Juggernaut's Omnislash
//-----------------------------------------------------------------------------
class CDOTA_Ability_Juggernaut_Omnislash : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Juggernaut_Omnislash, CDOTABaseAbility );

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( juggernaut_omni_slash, CDOTA_Ability_Juggernaut_Omnislash );


void CDOTA_Ability_Juggernaut_Omnislash::OnSpellStart( void )
{
#ifdef GAME_DLL
	CAutoKeyValues kv( "modifier_juggernaught_omnislash" );

	kv.SetFloat( "omni_slash_bounce_tick", GetSpecialValueFor( "omni_slash_bounce_tick" ) );

	GetCaster()->AddNewModifier( GetCaster(), this, "modifier_juggernaut_omnislash", kv );
#endif
}

//-----------------------------------------------------------------------------
// Juggernaut's Omnislash Buff
//-----------------------------------------------------------------------------

class CDOTA_Modifier_Juggernaut_Omnislash : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Juggernaut_Omnislash, CDOTA_Buff );

	void OnCreated( KeyValues *pKV );
	void OnDestroy( KeyValues *pKV );
	void OnIntervalThink( void );
	void DeclareFunctions( void );

	ScriptVariant_t GetOverrideAnimation( KeyValues *pKV );

	virtual int CheckState( modifierstate state );

private:

	EHANDLE m_hTarget;
	int m_nJumps;

	int omni_slash_radius;
	int omni_slash_jumps;

};

LINK_MODIFIER_TO_CLASS( modifier_juggernaut_omnislash, CDOTA_Modifier_Juggernaut_Omnislash );

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_Omnislash::OnCreated( KeyValues *pKV )
{
#ifdef GAME_DLL

	m_hTarget = GetAbility()->GetCursorTarget();
	m_nJumps = 0;

	GetParent()->GetBodyInterface()->StartAnimation( ACT_DOTA_OVERRIDE_ABILITY_4 );

#endif

	DOTA_RETRIEVE_VALUE( omni_slash_radius );
	DOTA_RETRIEVE_VALUE( omni_slash_jumps );

	StartIntervalThink( pKV->GetFloat( "omni_slash_bounce_tick", -1 ) );
	OnIntervalThink();
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_Omnislash::OnDestroy( KeyValues *pKV )
{
#ifdef GAME_DLL
	GetParent()->RemoveGesture( ACT_DOTA_OVERRIDE_ABILITY_4 );
#endif
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_Omnislash::OnIntervalThink( void )
{
#ifdef GAME_DLL
	
	CBaseEntity *pEntity = m_hTarget;
	if ( pEntity == NULL )
	{
		CUtlVector<EHANDLE> entities;
		FindUnitsInRadius( GetParent()->GetTeamNumber(), GetParent()->GetAbsOrigin(), omni_slash_radius, &entities, FIND_GET_ALL_ENEMIES );

		if ( entities.Count() > 0 )
		{
			pEntity = entities[ RandomInt( 0, entities.Count() - 1 ) ];
		}
		else
		{
			pEntity = NULL;
		}
	}
	else
	{
		m_hTarget = NULL;
	}

	if ( pEntity == NULL )
	{
		Destroy();
		return;
	}

	Vector vOldOrigin = GetParent()->GetAbsOrigin();
	Vector vDirection = pEntity->GetAbsOrigin() - vOldOrigin;
	vDirection.NormalizeInPlace();
	Vector vTo = pEntity->GetAbsOrigin() + ( vDirection * 256.0f );
	Vector vClosest;
	CalcClosestPointOnLine( pEntity->GetAbsOrigin() + ( vDirection * 64.0f ), GetParent()->GetAbsOrigin(), vTo, vClosest );

	Vector vValidPos;
	FindClearSpaceForUnit( GetParent(), vClosest, vValidPos );

	Vector vFaceDirection = pEntity->GetAbsOrigin() - GetParent()->GetAbsOrigin();
	vFaceDirection.NormalizeInPlace();

	QAngle angles; 
	VectorAngles( vFaceDirection, angles ); 
	
	GetParent()->Teleport( &vValidPos, &angles, NULL );

	int iSlashMin = GetAbility()->GetLevelSpecialValueFor( "omni_slash_damage", 0 );
	int iSlashMax = GetAbility()->GetLevelSpecialValueFor( "omni_slash_damage", 1 );

	GetParent()->ApplyDamage( pEntity, RandomInt( iSlashMin, iSlashMax ), DAMAGE_TYPE_PHYSICAL );

	DispatchParticleEffect( "juggernaut_omni_slash_trail", vOldOrigin, GetParent()->GetAbsOrigin(), vec3_angle );

	if ( m_nJumps == omni_slash_jumps )
	{
		Destroy();
		return;
	}

	m_nJumps++;

#else

	( ( CBaseAnimating * ) GetParent() )->SetPoseParameter( "omni", RandomInt( 1, 5 ) );

	int iSlashGlow = GetParticleManager()->CreateParticle( "jugg_weapon_glow", PATTACH_ABSORIGIN_FOLLOW, GetParent() );
	AddParticle( iSlashGlow );

#endif
}

//-----------------------------------------------------------------------------

void CDOTA_Modifier_Juggernaut_Omnislash::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_OVERRIDE_ANIMATION, &CDOTA_Modifier_Juggernaut_Omnislash::GetOverrideAnimation );
}

//-----------------------------------------------------------------------------

ScriptVariant_t CDOTA_Modifier_Juggernaut_Omnislash::GetOverrideAnimation( KeyValues *pKV )
{
	return ACT_DOTA_OVERRIDE_ABILITY_4;
}

//-----------------------------------------------------------------------------

int CDOTA_Modifier_Juggernaut_Omnislash::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_MAGIC_IMMUNE )
		return MODIFIER_STATE_VALUE_ENABLED;

	if ( state == MODIFIER_STATE_INVULNERABLE )
		return MODIFIER_STATE_VALUE_ENABLED;

	if ( state == MODIFIER_STATE_NO_ORDERS)
		return MODIFIER_STATE_VALUE_ENABLED;

	if ( state == MODIFIER_STATE_ROOTED )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}

