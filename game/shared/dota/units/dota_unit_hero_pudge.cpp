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
	#define CDOTA_Unit_Hero_Pudge C_DOTA_Unit_Hero_Pudge
#else
	#include "dota_base_ability.h"
#endif

#include "dota\dota_particle_manager.h"


class CDOTA_Unit_Hero_Pudge : public CDOTA_BaseNPC_Hero
{
public:
	DECLARE_CLASS( CDOTA_Unit_Hero_Pudge, CDOTA_BaseNPC_Hero );
	DECLARE_NETWORKCLASS();
	
	void Spawn( void );
	void Event_Killed( const CTakeDamageInfo &info );
	CDOTA_Unit_Hero_Pudge()
	{
		m_iParticleFliesIndex = -1;
		m_iParticleChain_1_Index = -1;
		m_iParticleChain_2_Index = -1;
	}

private:
	int m_iParticleFliesIndex;
	int m_iParticleChain_1_Index;
	int m_iParticleChain_2_Index;
};

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_Unit_Hero_Pudge, DT_DOTA_Unit_Hero_Pudge )

BEGIN_NETWORK_TABLE( CDOTA_Unit_Hero_Pudge, DT_DOTA_Unit_Hero_Pudge )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( npc_dota_hero_pudge, CDOTA_Unit_Hero_Pudge );


//************************************
// Method:    Spawn
// FullName:  CDOTA_Unit_Hero_Pudge::Spawn
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Unit_Hero_Pudge::Spawn( void )
{
	BaseClass::Spawn();

#ifdef GAME_DLL
	if ( m_iParticleChain_1_Index == -1 )
	{
		m_iParticleChain_1_Index = GetParticleManager()->CreateParticle( "pudge_ambient_chain", PATTACH_CUSTOMORIGIN, this );

		GetParticleManager()->SetParticleControlEnt( m_iParticleChain_1_Index, 0, this, PATTACH_POINT_FOLLOW, "attach_weapon_chain_lf" );
		GetParticleManager()->SetParticleControlEnt( m_iParticleChain_1_Index, 1, this, PATTACH_POINT_FOLLOW, "attach_arm_chain_lf" );	
	}
	
	if ( m_iParticleChain_2_Index == -1 )
	{
		m_iParticleChain_2_Index = GetParticleManager()->CreateParticle( "pudge_ambient_chain", PATTACH_CUSTOMORIGIN, this );

		GetParticleManager()->SetParticleControlEnt( m_iParticleChain_2_Index, 0, this, PATTACH_POINT_FOLLOW, "attach_weapon_chain_rt" );
		GetParticleManager()->SetParticleControlEnt( m_iParticleChain_2_Index, 1, this, PATTACH_POINT_FOLLOW, "attach_arm_chain_rt" );
	}

	m_iParticleFliesIndex = GetParticleManager()->CreateParticle( "pudge_ambient_flies", PATTACH_ABSORIGIN_FOLLOW, this );

	SetBodygroup( 1, 1 );
#endif
	
}

//************************************
// Method:    Event_Killed
// FullName:  CDOTA_Unit_Hero_Pudge::Event_Killed
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: const CTakeDamageInfo & info
//************************************
void CDOTA_Unit_Hero_Pudge::Event_Killed( const CTakeDamageInfo &info )
{
#ifdef GAME_DLL
	BaseClass::Event_Killed( info );

	GetParticleManager()->DestroyParticleEffect( m_iParticleFliesIndex, false );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Pudge's Meat Hook
//-----------------------------------------------------------------------------
class CDOTA_Ability_Pudge_MeatHook : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Pudge_MeatHook, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( pudge_meat_hook, CDOTA_Ability_Pudge_MeatHook );

//-----------------------------------------------------------------------------
// Purpose: Pudge's Rot
//-----------------------------------------------------------------------------
class CDOTA_Ability_Pudge_Rot : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Pudge_Rot, CDOTABaseAbility );

	void OnToggle( void );
};

LINK_ENTITY_TO_CLASS( pudge_rot, CDOTA_Ability_Pudge_Rot );

//************************************
// Method:    OnToggle
// FullName:  CDOTA_Ability_Pudge_Rot::OnToggle
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Ability_Pudge_Rot::OnToggle( void )
{
	BaseClass::OnToggle();

#ifdef GAME_DLL
	if ( GetToggleState() )
	{
		KeyValues *pKV = new KeyValues( "modifier_Pudge_enfeeble" );
		pKV->SetBool( "aura", true );
		pKV->SetString( "aura_apply_modifier", "modifier_pudge_rot" );
		pKV->SetInt( "aura_radius", GetLevelSpecialValueFor( "rot_radius" ) );
		pKV->SetInt( "aura_search_pattern", FIND_GET_ALL_ENEMIES );
		
		GetCaster()->AddNewModifier( GetCaster(), this, "modifier_pudge_rot", pKV );

		pKV->deleteThis();
	}
	else
	{
		GetCaster()->RemoveModifierByName( "modifier_pudge_rot" );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Pudge's Rot 
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Pudge_Rot : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Pudge_Rot, CDOTA_Buff );

	void OnCreated( KeyValues *pKV );
	void OnIntervalThink( void );
	bool IsHidden( void ) { return false; }
	bool IsDebuff( void ) { return true; }
	const char *GetTooltip( void ) { return "#DOTA_Tooltip_Modifier_Pudge_Rot"; }
	virtual bool	IsAura( void );

	ScriptVariant_t GetModifierMoveSpeedBonus_Percentage( KeyValues *pKV );
	void DeclareFunctions( void );

	virtual const char *GetTexture( void ) { return "vgui/hud/spellicons/pudge_rot"; }

private:

	int rot_slow;
};

LINK_MODIFIER_TO_CLASS( modifier_pudge_rot, CDOTA_Modifier_Pudge_Rot );

//************************************
// Method:    OnCreated
// FullName:  CDOTA_Modifier_Pudge_Rot_Self::OnCreated
// Access:    private 
// Returns:   void
// Qualifier:
// Parameter: KeyValues * pKV
//************************************
void CDOTA_Modifier_Pudge_Rot::OnCreated( KeyValues *pKV )
{
#ifdef CLIENT_DLL
	int iIndex = GetParticleManager()->CreateParticle( "pudge_rot", PATTACH_ABSORIGIN_FOLLOW, GetParent() );
	GetParticleManager()->SetParticleControl( iIndex, 1, Vector( pKV->GetInt( "aura_radius" ), 1, pKV->GetInt( "aura_radius" ) ) );

	AddParticle( iIndex, false );
#else
	StartIntervalThink( GetAbility()->GetLevelSpecialValueFor( "rot_tick" ) );
#endif

}

//************************************
// Method:    DeclareFunctions
// FullName:  CDOTA_Modifier_Pudge_Rot_Self::DeclareFunctions
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Modifier_Pudge_Rot::DeclareFunctions( void )
{
	//Pudge doesn't slow himself
	if ( GetCaster() != GetParent() )
	{
		DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_MOVESPEED_BONUS_PERCENTAGE, &CDOTA_Modifier_Pudge_Rot::GetModifierMoveSpeedBonus_Percentage );
	}
}

//************************************
// Method:    GetModifierMoveSpeedBonus_Percentage
// FullName:  CDOTA_Modifier_Pudge_Rot_Aura::GetModifierMoveSpeedBonus_Percentage
// Access:    private 
// Returns:   ScriptVariant_t
// Qualifier:
// Parameter: KeyValues * pKV
//************************************
ScriptVariant_t CDOTA_Modifier_Pudge_Rot::GetModifierMoveSpeedBonus_Percentage( KeyValues *pKV )
{
	return rot_slow;
}

//************************************
// Method:    OnIntervalThink
// FullName:  CDOTA_Modifier_Pudge_Rot_Self::OnIntervalThink
// Access:    private 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Modifier_Pudge_Rot::OnIntervalThink( void )
{
#ifdef GAME_DLL
	CDOTA_BaseNPC *pAttacker = GetCaster();

	//Pudge hurts himself
	if ( GetCaster() == GetParent() )
	{
		pAttacker = GetParent();
	}

	pAttacker->ApplyDamage( GetParent(), GetAbility()->GetAbilityDamage(), DAMAGE_TYPE_MAGICAL );
#endif
}

bool CDOTA_Modifier_Pudge_Rot::IsAura( void )
{
	if ( GetCaster() == GetParent() )
		return true;

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Pudge's Flesh Heap
//-----------------------------------------------------------------------------
class CDOTA_Ability_Pudge_FleshHeap : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Pudge_FleshHeap, CDOTABaseAbility );

	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_pudge_flesh_heap"; }
	virtual void OnUnitDiedNearby( CDOTA_BaseNPC *pVictim, CDOTA_BaseNPC *pKiller );

private:
	
};

LINK_ENTITY_TO_CLASS( pudge_flesh_heap, CDOTA_Ability_Pudge_FleshHeap );


void CDOTA_Ability_Pudge_FleshHeap::OnUnitDiedNearby( CDOTA_BaseNPC *pVictim, CDOTA_BaseNPC *pKiller )
{
	BaseClass::OnUnitDiedNearby( pVictim, pKiller );

#ifdef GAME_DLL
	if ( GetLevel() > 0 && pVictim->IsHero() && pVictim->InSameTeam( GetCaster() ) == false )
	{
		int flesh_heap_range = GetLevelSpecialValueFor( "flesh_heap_range" );
		int flesh_heap_strength_buff_amount = GetLevelSpecialValueFor( "flesh_heap_strength_buff_amount" );

		if ( pKiller == GetCaster() || GetCaster()->IsEntityInRange( pVictim, flesh_heap_range ) )
		{	
			((CDOTA_BaseNPC_Hero*)GetCaster())->ModifyStrength( flesh_heap_strength_buff_amount );
		}
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Pudge's Flesh Heap mod
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Pudge_FleshHeap : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Pudge_FleshHeap, CDOTA_Buff );

	ScriptVariant_t GetModifierIncomingSpellDamage_Percentage( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );

private:

	int flesh_heap_damage_percent;
};

LINK_MODIFIER_TO_CLASS( modifier_pudge_flesh_heap, CDOTA_Modifier_Pudge_FleshHeap );

void CDOTA_Modifier_Pudge_FleshHeap::OnCreated( KeyValues *pKV )
{
	DOTA_RETRIEVE_VALUE( flesh_heap_damage_percent );
}

void CDOTA_Modifier_Pudge_FleshHeap::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_PROPERTY_INCOMING_SPELL_DAMAGE_PERCENTAGE, &CDOTA_Modifier_Pudge_FleshHeap::GetModifierIncomingSpellDamage_Percentage );
}

ScriptVariant_t CDOTA_Modifier_Pudge_FleshHeap::GetModifierIncomingSpellDamage_Percentage( KeyValues *pKV )
{
	return flesh_heap_damage_percent;
}

//-----------------------------------------------------------------------------
// Purpose: Pudge's Dismember
//-----------------------------------------------------------------------------
class CDOTA_Ability_Pudge_Dismember : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Pudge_Dismember, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( pudge_dismember, CDOTA_Ability_Pudge_Dismember );