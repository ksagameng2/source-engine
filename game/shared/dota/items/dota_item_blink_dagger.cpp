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
// Purpose: Blink Dagger
//-----------------------------------------------------------------------------
class CDOTA_Item_BlinkDagger : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_BlinkDagger, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_blink_dagger"; }

	void OnSpellStart( void );
};

LINK_ENTITY_TO_CLASS( item_blink, CDOTA_Item_BlinkDagger );

void CDOTA_Item_BlinkDagger::OnSpellStart( void )
{
#ifdef GAME_DLL
	Vector vDirection = GetCursorPosition() - GetCaster()->GetAbsOrigin();
	float flLength = vDirection.Length();

	vDirection.NormalizeInPlace();

	GetCaster()->EmitSound( "Ability.Blink" );

	Vector vPos = GetCursorPosition();

	int iBlinkRange = GetLevelSpecialValueFor( "blink_range" );

	//Clamp blink distance to our max.
	if ( flLength > iBlinkRange )
	{
		vPos = GetCaster()->GetAbsOrigin() + vDirection * iBlinkRange;
	}

	Vector vValidPos;
	FindClearSpaceForUnit( GetCaster(), vPos, vValidPos );

	//ParticleEffectPosition( "antimage_spell_blink" , GetCaster().GetOrigin() );

	GetCaster()->SetAbsOrigin( vValidPos );

	//ParticleEffectPosition( "antimage_spell_blink" , vValidPos );
#endif
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_BlinkDagger : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_BlinkDagger, CDOTA_Buff_Item );

	ScriptVariant_t OnTakeDamage( KeyValues *pKV );
	void DeclareFunctions( void );
	void OnCreated( KeyValues *pKV );
private:

	int blink_damage_cooldown;
};

LINK_MODIFIER_TO_CLASS( modifier_item_blink_dagger, CDOTA_Modifier_Item_BlinkDagger );

void CDOTA_Modifier_Item_BlinkDagger::DeclareFunctions( void )
{
	DOTA_LINK_FUNCTION( MODIFIER_EVENT_ON_TAKEDAMAGE, &CDOTA_Modifier_Item_BlinkDagger::OnTakeDamage );
}

ScriptVariant_t CDOTA_Modifier_Item_BlinkDagger::OnTakeDamage( KeyValues *pKV )
{
	CDOTA_BaseNPC *pTarget = (CDOTA_BaseNPC *)pKV->GetPtr( "target" );
	CDOTA_BaseNPC *pAttacker = (CDOTA_BaseNPC *)pKV->GetPtr( "attacker" );

	if ( pTarget == NULL || pAttacker == NULL )
		return 0;

#ifdef GAME_DLL
	if ( pTarget == GetParent() && pAttacker != GetParent() && pAttacker->IsHero() )
	{
		if ( GetAbility()->GetCooldownTimeRemaining() < blink_damage_cooldown )
		{
			GetAbility()->StartCooldown( blink_damage_cooldown );
		}
	}
#endif

	return 0;
}

void CDOTA_Modifier_Item_BlinkDagger::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );
	
	DOTA_RETRIEVE_VALUE( blink_damage_cooldown );
}