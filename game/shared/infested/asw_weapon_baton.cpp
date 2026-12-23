#include "cbase.h"
#include "npcevent.h"
#include "Sprite.h"
#include "beam_shared.h"
#include "takedamageinfo.h"
#include "gamerules.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_baseplayer.h"
#include "c_asw_player.h"
#include "c_asw_marine.h"
#include "c_te_effect_dispatch.h"
#include "fx.h"
#include "c_asw_alien.h"
#else
#include "asw_lag_compensation.h"
#include "player.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "soundent.h"
#include "game.h"
#include "te_effect_dispatch.h"
#include "asw_marine_speech.h"
#include "asw_alien.h"
#endif
#include "debugoverlay_shared.h"

#include "vstdlib/random.h"
#include "engine/IEngineSound.h"
#include "IEffects.h"

#include "shake.h"
#include "asw_util_shared.h"
#include "asw_weapon_baton.h"

extern ConVar asw_melee_debug;
extern ConVar asw_stumble_knockback;
extern ConVar asw_stumble_lift;

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Baton, DT_ASW_Weapon_Baton );

BEGIN_NETWORK_TABLE( CASW_Weapon_Baton, DT_ASW_Weapon_Baton )
END_NETWORK_TABLE()    

#if defined( CLIENT_DLL )
BEGIN_PREDICTION_DATA( CASW_Weapon_Baton )
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( asw_weapon_baton, CASW_Weapon_Baton );
PRECACHE_WEAPON_REGISTER( asw_weapon_baton );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CASW_Weapon_Baton::CASW_Weapon_Baton()
{
#ifdef CLIENT_DLL
	// play charge FX
	m_bCanCharge = true;
#endif
}

void CASW_Weapon_Baton::Precache( void )
{
	BaseClass::Precache();
	PrecacheModel( "models/weapons/baton/baton.mdl" );
	PrecacheScriptSound( "ASW_Weapon_Baton.LightAttack" );
	PrecacheScriptSound( "ASW_Weapon_Baton.HeavyAttack" );
	PrecacheScriptSound( "ASW_Weapon_Baton.chargedAttack" );
}

bool CASW_Weapon_Baton::ShouldMarineMoveSlow()
{
	return false;
}

void CASW_Weapon_Baton::OnMeleeAttackBegin( CASW_Melee_Attack *pAttack, CASW_Melee_Attack *pPrevAttack )
{
	if ( pAttack->m_AttackType == ASW_MA_HEAVY )
	{
		EmitSound( "ASW_Weapon_Baton.HeavyAttack" );
	}
	else if ( pAttack->m_AttackType == ASW_MA_LIGHT )
	{
		EmitSound( "ASW_Weapon_Baton.LightAttack" );
	}
	else if ( pAttack->m_AttackType == ASW_MA_CHARGE_RELEASE )
	{
		EmitSound( "ASW_Weapon_Baton.chargedAttack" );
	}

	BaseClass::OnMeleeAttackBegin( pAttack, pPrevAttack );
}

void CASW_Weapon_Baton::ModifyDamage( CTakeDamageInfo *pInfo )
{
	BaseClass::ModifyDamage( pInfo );

	CASW_Melee_Attack *pAttack = GetMarine() ? GetMarine()->GetCurrentMeleeAttack() : NULL;

	if ( pAttack )
	{
		if ( pAttack->m_AttackType != ASW_MA_LIGHT )
		{
			// Add damage sonic to make melee traces stun enemies that have the combat stun behavior	
			pInfo->SetDamageType( DMG_SONIC );
		}
	}
}