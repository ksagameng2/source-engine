#include "cbase.h"
#include "asw_weapon_ability_hook.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_marine.h"
#include "c_asw_pet.h"
#include "c_asw_alien.h"
#include "asw_input.h"
#include "prediction.h"
#include "engine/IVDebugOverlay.h"
#else
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_pet.h"
#include "asw_alien.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"
#include "asw_firewall_piece.h"
#include "ndebugoverlay.h"
#endif
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_Hook, DT_ASW_Weapon_Ability_Hook )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_Hook, DT_ASW_Weapon_Ability_Hook )
#ifdef CLIENT_DLL
	RecvPropVector	( RECVINFO( m_vecHookAttachPoint ) ),
	RecvPropVector	( RECVINFO( m_vecHookDirection ) ),
	RecvPropFloat	( RECVINFO( m_flHookLength ) ),
	RecvPropInt		( RECVINFO( m_iHookState ) ),
#else
	SendPropVector	( SENDINFO( m_vecHookAttachPoint ), 0, SPROP_NOSCALE ),
	SendPropVector	( SENDINFO( m_vecHookDirection ), 0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_flHookLength ) ),
	SendPropInt		( SENDINFO( m_iHookState ) ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_Hook )
	DEFINE_PRED_FIELD_TOL( m_vecHookAttachPoint, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 0.125f ),
	DEFINE_PRED_FIELD_TOL( m_vecHookDirection, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 0.125f ),
	DEFINE_PRED_FIELD( m_flHookLength, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_iHookState, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( asw_weapon_ability_hook, CASW_Weapon_Ability_Hook );

ConVar asw_hook_speed( "asw_hook_speed", "2000", FCVAR_REPLICATED | FCVAR_CHEAT, "Speed of hook as it grows out" );
ConVar asw_hook_cancel_speed( "asw_hook_cancel_speed", "2500", FCVAR_REPLICATED | FCVAR_CHEAT, "Speed of hook as it retracts" );


#ifndef CLIENT_DLL
//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_Hook )

END_DATADESC()

PRECACHE_WEAPON_REGISTER( asw_weapon_ability_hook );

#endif /* not client */

CASW_Weapon_Ability_Hook::CASW_Weapon_Ability_Hook()
{
	m_iHookState = ASW_HOOK_IDLE;
}

void CASW_Weapon_Ability_Hook::PrimaryAttack()
{	
	if ( GetHookState() != ASW_HOOK_IDLE )
		return;

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return;

	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;
	
	Vector vecForward;
	AngleVectors( pPlayer->EyeAngles(), &vecForward );

	// force hook aiming to be horizontal
	vecForward.z = 0;
	vecForward.NormalizeInPlace();
	
	m_vecHookDirection = vecForward;
	m_flHookLength = 0;
	m_iHookState = ASW_HOOK_GROWING;

	ActivateAbilitySound();

	GetMarine()->RemoveSuitPower( GetAbilityCost() );
	GetMarine()->EndCastSelectedSuitAbility();

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
}

void CASW_Weapon_Ability_Hook::ItemPostFrame()
{
	BaseClass::ItemPostFrame();

	UpdateHook();
}

void CASW_Weapon_Ability_Hook::ItemBusyFrame()
{
	BaseClass::ItemBusyFrame();

	UpdateHook();
}

void CASW_Weapon_Ability_Hook::UpdateHook()
{
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
	{
		m_iHookState = ASW_HOOK_IDLE;
		return;
	}

	if ( GetHookState() == ASW_HOOK_GROWING )
	{
		// grow the hook
		m_flHookLength = GetHookLength() + gpGlobals->frametime * asw_hook_speed.GetFloat();

		// trace from start to end, see if we attach to something
		trace_t tr;
		UTIL_TraceLine( GetHookStart(), GetHookEnd(), MASK_SOLID, pMarine, COLLISION_GROUP_PLAYER_MOVEMENT, &tr );
		if ( tr.DidHit() )
		{
			//Msg( "%s Hook collided, attaching!\n", IsServerDll() ? "S" : "C" );
#ifdef CLIENT_DLL
			//debugoverlay->AddLineOverlay( GetHookStart(), GetHookEnd(), 255, 0, 0, true, 3.0f );
#endif
			m_iHookState = ASW_HOOK_ATTACHED;
			pMarine->m_hRetractingHook = this;
			m_vecHookAttachPoint = tr.endpos;

			CPASAttenuationFilter filter( this, "ASW_Hook.Impact" );
			if ( IsPredicted() && CBaseEntity::GetPredictionPlayer() )
			{
				filter.UsePredictionRules();
			}
			EmitSound( filter, entindex(), "ASW_Hook.Impact" );
		}
		else
		{
			CASW_Skill_Details *pSkill = GetSkillDetails();
			if ( !pSkill )
				return;

			if ( GetHookLength() >= pSkill->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() ) )
			{
				// cancel hook
				//Msg( "%s Hook went too far, canceling!\n", IsServerDll() ? "S" : "C" );
				m_iHookState = ASW_HOOK_CANCELING;
				pMarine->RefundSuitPower( GetAbilityCost() );
			}
		}
	}
	else if ( GetHookState() == ASW_HOOK_CANCELING )
	{
		m_flHookLength = GetHookLength() - gpGlobals->frametime * asw_hook_cancel_speed.GetFloat();
		if ( GetHookLength() <= 0 )
		{
			m_iHookState = ASW_HOOK_IDLE;
			m_flHookLength = 0;
		}
	}
}

#ifdef GAME_DLL
void CASW_Weapon_Ability_Hook::HaltPersistentActivity()
{
	if ( GetHookState() != ASW_HOOK_IDLE )
	{
		m_iHookState = ASW_HOOK_CANCELING;
	}
}
#endif 

#ifdef CLIENT_DLL
void CASW_Weapon_Ability_Hook::PostDataUpdate( DataUpdateType_t updateType )
{	
	BaseClass::PostDataUpdate(updateType);
	
	if ( updateType == DATA_UPDATE_CREATED )
	{
		// We want to think every frame.
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

void CASW_Weapon_Ability_Hook::ClientThink()
{
	BaseClass::ClientThink();
	if ( GetHookState() == ASW_HOOK_IDLE )
	{
		// destroy particle effect
		if ( m_pHookEffect )
		{
			ParticleProp()->StopEmission( m_pHookEffect );
		}
	}
	else
	{
		CASW_Marine *pMarine = GetMarine();
		if ( !pMarine )
			return;

		if ( !m_pHookEffect )
		{
			m_pHookEffect = ParticleProp()->Create( "buffgrenade_attach_arc", PATTACH_ABSORIGIN_FOLLOW );
			ParticleProp()->AddControlPoint( m_pHookEffect, 1, this, PATTACH_CUSTOMORIGIN );
		}
		if ( m_pHookEffect )
		{
			m_pHookEffect->SetControlPoint( 1, GetHookEnd() );
		}
		//debugoverlay->AddLineOverlay( GetHookStart(), GetHookEnd(), 255, 255, 0, true, 0.01f );
	}
}
#else
void CASW_Weapon_Ability_Hook::Precache()
{
	BaseClass::Precache();

	PrecacheScriptSound( "ASW_Hook.Fire" );
	PrecacheScriptSound( "ASW_Hook.Impact" );
	PrecacheScriptSound( "ASW_Hook.Detach" );
}
#endif

const Vector& CASW_Weapon_Ability_Hook::GetHookStart()
{
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return vec3_origin;

	return pMarine->WorldSpaceCenter();
}

const Vector& CASW_Weapon_Ability_Hook::GetHookEnd()
{
	if ( GetHookState() == ASW_HOOK_ATTACHED )
	{
		return m_vecHookAttachPoint.Get();
	}
	static Vector vecHookEnd;
	vecHookEnd = GetHookStart() + GetHookDirection() * GetHookLength();
	return vecHookEnd;
}