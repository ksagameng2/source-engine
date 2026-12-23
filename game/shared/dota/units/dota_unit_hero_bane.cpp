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
	#define CDOTA_Unit_Hero_Bane C_DOTA_Unit_Hero_Bane
#else
	#include "dota_base_ability.h"
#endif

#include "dota\dota_particle_manager.h"

class CDOTA_Unit_Hero_Bane : public CDOTA_BaseNPC_Hero
{
public:
	DECLARE_CLASS( CDOTA_Unit_Hero_Bane, CDOTA_BaseNPC_Hero );
	DECLARE_NETWORKCLASS();

	void Spawn( void );
	void Event_Killed( const CTakeDamageInfo &info );

private:
	int m_iParticleSlimeTrailIndex;
	int m_iParticleHandDrip_1_Index;
	int m_iParticleHandDrip_2_index;
};

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_Unit_Hero_Bane, DT_DOTA_Unit_Hero_Bane )

BEGIN_NETWORK_TABLE( CDOTA_Unit_Hero_Bane, DT_DOTA_Unit_Hero_Bane )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( npc_dota_hero_bane, CDOTA_Unit_Hero_Bane );


//************************************
// Method:    Spawn
// FullName:  CDOTA_Unit_Hero_Bane::Spawn
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Unit_Hero_Bane::Spawn( void )
{
	BaseClass::Spawn();

#ifdef GAME_DLL
	m_iParticleSlimeTrailIndex = GetParticleManager()->CreateParticle( "bane_slime_trail", PATTACH_ABSORIGIN_FOLLOW, this );
	m_iParticleHandDrip_1_Index = GetParticleManager()->CreateParticle( "bane_hand_drip", PATTACH_ABSORIGIN_FOLLOW, this );
	m_iParticleHandDrip_2_index = GetParticleManager()->CreateParticle( "bane_hand_drip", PATTACH_ABSORIGIN_FOLLOW, this );

	GetParticleManager()->SetParticleControlEnt( m_iParticleHandDrip_1_Index, 0, this, PATTACH_POINT_FOLLOW, "attach_attack1" );
	GetParticleManager()->SetParticleControlEnt( m_iParticleHandDrip_2_index, 0, this, PATTACH_POINT_FOLLOW, "attach_attack2" );
#endif
}

//************************************
// Method:    Event_Killed
// FullName:  CDOTA_Unit_Hero_Bane::Event_Killed
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: const CTakeDamageInfo & info
//************************************
void CDOTA_Unit_Hero_Bane::Event_Killed( const CTakeDamageInfo &info )
{
#ifdef GAME_DLL
	BaseClass::Event_Killed( info );

	GetParticleManager()->DestroyParticleEffect( m_iParticleSlimeTrailIndex, false );
	GetParticleManager()->DestroyParticleEffect( m_iParticleHandDrip_1_Index, false );
	GetParticleManager()->DestroyParticleEffect( m_iParticleHandDrip_2_index, false );
#endif
}


//-----------------------------------------------------------------------------
// Purpose: Bane's Enfeeble
//-----------------------------------------------------------------------------
class CDOTA_Ability_Bane_Enfeeble : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Bane_Enfeeble, CDOTABaseAbility );

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( bane_enfeeble, CDOTA_Ability_Bane_Enfeeble );


//************************************
// Method:    OnSpellStart
// FullName:  CDOTA_Ability_Bane_Enfeeble::OnSpellStart
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Ability_Bane_Enfeeble::OnSpellStart( void )
{
#ifdef GAME_DLL
	GetCaster()->EmitSound( "Ability.Enfeeble" ); 

	CAutoKeyValues kv( "modifier_bane_enfeeble" );
	kv.SetFloat( "duration", GetDuration() );
	
	((CDOTA_BaseNPC*)GetCursorTarget())->AddNewModifier( GetCaster(), this, "modifier_bane_enfeeble", kv );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Bane's Enfeeble Debuff
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Bane_Enfeeble : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Bane_Enfeeble, CDOTA_Buff );

	void OnCreated( KeyValues *pKV );
	ScriptVariant_t GetModifierBaseDamageOutgoing_Percentage( KeyValues *pKV );
	void DeclareFunctions( void );

private:
	
	int enfeeble_attack_reduction;
	
};

LINK_MODIFIER_TO_CLASS( modifier_bane_enfeeble, CDOTA_Modifier_Bane_Enfeeble );

//************************************
// Method:    DeclareFunctions
// FullName:  CDOTA_Modifier_Bane_Enfeeble::DeclareFunctions
// Access:    private 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Modifier_Bane_Enfeeble::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_BASEDAMAGEOUTGOING_PERCENTAGE, &CDOTA_Modifier_Bane_Enfeeble::GetModifierBaseDamageOutgoing_Percentage );
}

//************************************
// Method:    OnCreated
// FullName:  CDOTA_Modifier_Bane_Enfeeble::OnCreated
// Access:    private 
// Returns:   void
// Qualifier:
// Parameter: KeyValues * pKV
//************************************
void CDOTA_Modifier_Bane_Enfeeble::OnCreated( KeyValues *pKV )
{
#ifdef CLIENT_DLL
	AddParticle( GetParticleManager()->CreateParticle( "bane_enfeeble", PATTACH_ABSORIGIN_FOLLOW, GetParent() ) );
#endif

	DOTA_RETRIEVE_VALUE( enfeeble_attack_reduction );
}

//************************************
// Method:    GetModifierBaseDamageOutgoing_Percentage
// FullName:  CDOTA_Modifier_Bane_Enfeeble::GetModifierBaseDamageOutgoing_Percentage
// Access:    private 
// Returns:   ScriptVariant_t
// Qualifier:
// Parameter: KeyValues * pKV
//************************************
ScriptVariant_t CDOTA_Modifier_Bane_Enfeeble::GetModifierBaseDamageOutgoing_Percentage( KeyValues *pKV )
{
	return enfeeble_attack_reduction;
}

//-----------------------------------------------------------------------------
// Purpose: Bane's Brain Sap
//-----------------------------------------------------------------------------
class CDOTA_Ability_Bane_BrainSap : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Bane_BrainSap, CDOTABaseAbility );

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( bane_brain_sap, CDOTA_Ability_Bane_BrainSap );

//************************************
// Method:    OnSpellStart
// FullName:  CDOTA_Ability_Bane_BrainSap::OnSpellStart
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Ability_Bane_BrainSap::OnSpellStart( void )
{
#ifdef GAME_DLL
	GetCaster()->EmitSound( "Ability.BrainSap" );
	GetCaster()->ApplyDamage( GetCursorTarget(), GetAbilityDamage(), DAMAGE_TYPE_PURE );

	GetCaster()->Heal( GetAbilityDamage() );

	int iIndex = GetParticleManager()->CreateParticle( "bane_sap", PATTACH_CUSTOMORIGIN, GetCaster() );
	GetParticleManager()->SetParticleControlEnt( iIndex, 0, GetCaster(), PATTACH_POINT_FOLLOW, "attach_ability1" );
	GetParticleManager()->SetParticleControlEnt( iIndex, 1, GetCursorTarget(), PATTACH_POINT_FOLLOW, "attach_hitloc" );
	GetParticleManager()->ReleaseParticleIndex( iIndex );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Bane's Nightmare
//-----------------------------------------------------------------------------
class CDOTA_Ability_Bane_Nightmare : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Bane_Nightmare, CDOTABaseAbility );

	void OnSpellStart( void );
};


LINK_ENTITY_TO_CLASS( bane_nightmare, CDOTA_Ability_Bane_Nightmare );

//************************************
// Method:    OnSpellStart
// FullName:  CDOTA_Ability_Bane_Nightmare::OnSpellStart
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Ability_Bane_Nightmare::OnSpellStart( void ) 
{
#ifdef GAME_DLL
	GetCaster()->EmitSound( "Ability.Nightmare" ); 
	
	CAutoKeyValues kv( "modifier_bane_nightmare" );
	kv.SetFloat( "duration", GetDuration() );
	kv.SetInt( "dot_damage", GetAbilityDamage() );
	kv.SetFloat( "dot_interval", GetLevelSpecialValueFor( "nightmare_dot_interval" ) );
	kv.SetFloat( "invuln_time", GetLevelSpecialValueFor( "nightmare_invuln_time" ) );

	((CDOTA_BaseNPC*)GetCursorTarget())->AddNewModifier( GetCaster(), this, "modifier_bane_nightmare", kv );

	DeselectAsEnemy( GetCursorTarget() );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Bane's Nightmare Debuff
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Bane_Nightmare : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Bane_Nightmare, CDOTA_Buff );

	int CheckState( modifierstate state );
	void OnCreated( KeyValues *pKV );
	void OnIntervalThink( void );
	void DeclareFunctions( void );
	ScriptVariant_t GetOverrideAnimation( KeyValues *pKV );
	ScriptVariant_t OnTakeDamage( KeyValues *pKV );
	virtual bool	ShouldTargetParent( void ) { return false; }
	
	CDOTA_Modifier_Bane_Nightmare()
	{
		m_bInvulnerable = true;
	}

private:

	bool m_bInvulnerable;
};

LINK_MODIFIER_TO_CLASS( modifier_bane_nightmare, CDOTA_Modifier_Bane_Nightmare );

//************************************
// Method:    DeclareFunctions
// FullName:  CDOTA_Modifier_Bane_Nightmare::DeclareFunctions
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Modifier_Bane_Nightmare::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_OVERRIDE_ANIMATION, &CDOTA_Modifier_Bane_Nightmare::GetOverrideAnimation );
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_TAKEDAMAGE, &CDOTA_Modifier_Bane_Nightmare::OnTakeDamage );
}

//************************************
// Method:    CheckState
// FullName:  CDOTA_Modifier_Bane_Nightmare::CheckState
// Access:    public 
// Returns:   int
// Qualifier:
// Parameter: modifierstate state
//************************************
int CDOTA_Modifier_Bane_Nightmare::CheckState( modifierstate state )
{
	switch( state )
	{
		case MODIFIER_STATE_STUNNED:
			{
				return MODIFIER_STATE_VALUE_ENABLED;
				break;
			}

		case MODIFIER_STATE_INVULNERABLE:
			{
				return m_bInvulnerable ? MODIFIER_STATE_VALUE_ENABLED : MODIFIER_STATE_VALUE_DISABLED;
				break;
			}

		default:
			return BaseClass::CheckState( state );
	}
	
	
	return BaseClass::CheckState( state );
}

//************************************
// Method:    OnCreated
// FullName:  CDOTA_Modifier_Bane_Nightmare::OnCreated
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: KeyValues * pKV
//************************************
void CDOTA_Modifier_Bane_Nightmare::OnCreated( KeyValues *pKV )
{
	if ( IsServerDll() )
	{
		StartIntervalThink( pKV->GetFloat( "invuln_time", -1 ) );
	}

	if ( IsClientDll() )
	{
		AddParticle( GetParticleManager()->CreateParticle( "bane_nightmare", PATTACH_ABSORIGIN_FOLLOW, GetParent() ) );
	}
}

//************************************
// Method:    OnIntervalThink
// FullName:  CDOTA_Modifier_Bane_Nightmare::OnIntervalThink
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Modifier_Bane_Nightmare::OnIntervalThink( void )
{
	m_bInvulnerable = false;

	//Turn off think
	StartIntervalThink( -1 );
}


//************************************
// Method:    GetOverrideAnimation
// FullName:  CDOTA_Modifier_Bane_Nightmare::GetOverrideAnimation
// Access:    public 
// Returns:   ScriptVariant_t
// Qualifier:
// Parameter: KeyValues * pKV
//************************************
ScriptVariant_t CDOTA_Modifier_Bane_Nightmare::GetOverrideAnimation( KeyValues *pKV )
{
	return (int)ACT_DOTA_DISABLED;
}


//************************************
// Method:    OnTakeDamage
// FullName:  CDOTA_Modifier_Bane_Nightmare::OnTakeDamage
// Access:    public 
// Returns:   ScriptVariant_t
// Qualifier:
// Parameter: KeyValues * pKV
//************************************
ScriptVariant_t CDOTA_Modifier_Bane_Nightmare::OnTakeDamage( KeyValues *pKV )
{
#ifdef GAME_DLL
	if ( pKV->GetPtr("unit") == GetParent() && pKV->GetPtr("inflictor") != GetAbility() && pKV->GetPtr("attacker") )
	{
		CDOTA_BaseNPC *pTransferUnit = (CDOTA_BaseNPC*)pKV->GetPtr("attacker");

		pTransferUnit->AddNewModifier( GetCaster(), GetAbility(), "modifier_bane_nightmare", GetInitialValues() );

		Destroy();
	}
#endif

	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: Bane's Fiend's Grip
//-----------------------------------------------------------------------------
class CDOTA_Ability_Bane_FiendsGrip : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Bane_FiendsGrip, CDOTABaseAbility );

	void OnSpellStart( void );
	void OnSpellFinish( void );
	int GetAbilityDamage( void );

private:
	EHANDLE m_hGripTarget;
	int fiend_grip_damage_scepter;
};

LINK_ENTITY_TO_CLASS( bane_fiends_grip, CDOTA_Ability_Bane_FiendsGrip );


//************************************
// Method:    OnSpellStart
// FullName:  CDOTA_Ability_Bane_FiendsGrip::OnSpellStart
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Ability_Bane_FiendsGrip::OnSpellStart( void )
{
#ifdef GAME_DLL
	GetCaster()->EmitSound( "Ability.Grip" ); 

	CAutoKeyValues kv( "modifier_bane_fiends_grip" );
	kv.SetFloat( "duration", GetChannelTime() );
	kv.SetFloat( "griptick", GetLevelSpecialValueFor( "fiend_grip_tick_interval" ) );
	
	((CDOTA_BaseNPC*)GetCursorTarget())->AddNewModifier( GetCaster(), this, "modifier_bane_fiends_grip", kv );

	m_hGripTarget = GetCursorTarget();

	fiend_grip_damage_scepter = GetLevelSpecialValueFor( "fiend_grip_damage_scepter" );
#endif
}

//************************************
// Method:    GetAbilityDamage
// FullName:  CDOTA_Ability_Bane_FiendsGrip::GetAbilityDamage
// Access:    public 
// Returns:   int
// Qualifier:
// Parameter: void
//************************************
int CDOTA_Ability_Bane_FiendsGrip::GetAbilityDamage( void )
{
	if ( GetCaster()->HasItemInInventory( "item_scepter" ) )
	{
		return fiend_grip_damage_scepter;
	}

	return BaseClass::GetAbilityDamage();
}

//************************************
// Method:    OnSpellFinish
// FullName:  CDOTA_Ability_Bane_FiendsGrip::OnSpellFinish
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Ability_Bane_FiendsGrip::OnSpellFinish( void )
{
#ifdef GAME_DLL
	if ( m_hGripTarget )
	{
		((CDOTA_BaseNPC*)m_hGripTarget.Get())->RemoveModifierByName( "modifier_bane_fiends_grip" );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Bane's Fiend's Grip
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Bane_FiendsGrip : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Bane_FiendsGrip, CDOTA_Buff );

	void OnCreated( KeyValues *pKV );
	void OnIntervalThink( void );
	void DeclareFunctions( void );
	int CheckState( modifierstate state );
		
	ScriptVariant_t GetOverrideAnimation( KeyValues *pKV );
	ScriptVariant_t OnAbilityEndChannel( KeyValues *pKV );

private:
	float fiend_grip_mana_drain;
};

LINK_MODIFIER_TO_CLASS( modifier_bane_fiends_grip, CDOTA_Modifier_Bane_FiendsGrip );

//************************************
// Method:    DeclareFunctions
// FullName:  CDOTA_Modifier_Bane_FiendsGrip::DeclareFunctions
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Modifier_Bane_FiendsGrip::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_ABILITY_END_CHANNEL, &CDOTA_Modifier_Bane_FiendsGrip::OnAbilityEndChannel );
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_OVERRIDE_ANIMATION, &CDOTA_Modifier_Bane_FiendsGrip::GetOverrideAnimation );
}

//************************************
// Method:    OnCreated
// FullName:  CDOTA_Modifier_Bane_FiendsGrip::OnCreated
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: KeyValues * pKV
//************************************
void CDOTA_Modifier_Bane_FiendsGrip::OnCreated( KeyValues *pKV )
{
	StartIntervalThink( pKV->GetInt("griptick") );

	if ( IsClientDll() )
	{
		AddParticle( GetParticleManager()->CreateParticle( "bane_fiends_grip", PATTACH_ABSORIGIN_FOLLOW, GetParent() ) );
	}
	
	DOTA_RETRIEVE_VALUE( fiend_grip_mana_drain );
}

//************************************
// Method:    CheckState
// FullName:  CDOTA_Modifier_Bane_FiendsGrip::CheckState
// Access:    public 
// Returns:   int
// Qualifier:
// Parameter: modifierstate state
//************************************
int CDOTA_Modifier_Bane_FiendsGrip::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_STUNNED )
		return MODIFIER_STATE_VALUE_ENABLED;
	
	return BaseClass::CheckState( state );
}

//************************************
// Method:    OnIntervalThink
// FullName:  CDOTA_Modifier_Bane_FiendsGrip::OnIntervalThink
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Modifier_Bane_FiendsGrip::OnIntervalThink( void )
{
#ifdef GAME_DLL
	CDOTA_BaseNPC *pParent = GetParent();
	CDOTABaseAbility *pAbility = GetAbility();

	if ( pParent == NULL || pAbility == NULL )
		return;

	if ( pParent->IsMagicImmune() == false )
	{
		GetCaster()->ApplyDamageInflictor( GetParent(), pAbility->GetAbilityDamage(), DAMAGE_TYPE_MAGICAL, GetAbility() );
	}
	
	float flManaDrain = pParent->GetMaxMana() * fiend_grip_mana_drain;

	pParent->ReduceMana( flManaDrain );
	GetCaster()->IncreaseMana( flManaDrain );
#endif
}


//************************************
// Method:    OnAbilityEndChannel
// FullName:  CDOTA_Modifier_Bane_FiendsGrip::OnAbilityEndChannel
// Access:    public 
// Returns:   ScriptVariant_t
// Qualifier:
// Parameter: KeyValues * pKV
//************************************
ScriptVariant_t CDOTA_Modifier_Bane_FiendsGrip::OnAbilityEndChannel( KeyValues *pKV )
{
	if ( pKV->GetPtr( "ability") != GetAbility() )
		return false;

	Destroy();

	return true;
}

//************************************
// Method:    GetOverrideAnimation
// FullName:  CDOTA_Modifier_Bane_FiendsGrip::GetOverrideAnimation
// Access:    public 
// Returns:   ScriptVariant_t
// Qualifier:
// Parameter: KeyValues * pKV
//************************************
ScriptVariant_t CDOTA_Modifier_Bane_FiendsGrip::GetOverrideAnimation( KeyValues *pKV )
{
	return (int)ACT_DOTA_DISABLED;
}