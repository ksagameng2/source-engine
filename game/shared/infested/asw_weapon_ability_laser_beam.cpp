#include "cbase.h"
#include "asw_weapon_ability_laser_beam.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_marine.h"
#include "c_asw_pet.h"
#include "c_asw_alien.h"
#include "asw_input.h"
#include "prediction.h"
#include "shake.h"
#else
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_alien.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"
#include "ndebugoverlay.h"
#endif
#include "asw_util_shared.h"
#include "takedamageinfo.h"
#include "asw_marine_skills.h"
#include "asw_trace_filter_shot.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_Laser_Beam, DT_ASW_Weapon_Ability_Laser_Beam )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_Laser_Beam, DT_ASW_Weapon_Ability_Laser_Beam )
#ifdef CLIENT_DLL
	RecvPropTime( RECVINFO( m_flLaserStateChangeTime ) ),
	RecvPropTime( RECVINFO( m_flNextLaserDamageTime ) ),
	RecvPropInt( RECVINFO( m_LaserState ) ),
#else
	SendPropTime( SENDINFO( m_flLaserStateChangeTime ) ),
	SendPropTime( SENDINFO( m_flNextLaserDamageTime ) ),
	SendPropInt( SENDINFO( m_LaserState ) ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_Laser_Beam )
	DEFINE_PRED_FIELD_TOL( m_flLaserStateChangeTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE, TD_MSECTOLERANCE ),	
	DEFINE_PRED_FIELD_TOL( m_flNextLaserDamageTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE, TD_MSECTOLERANCE ),	
	DEFINE_PRED_FIELD( m_LaserState, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( asw_weapon_ability_laser_beam, CASW_Weapon_Ability_Laser_Beam );
PRECACHE_WEAPON_REGISTER( asw_weapon_ability_laser_beam );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_Laser_Beam )

END_DATADESC()

#endif /* not client */

CASW_Weapon_Ability_Laser_Beam::CASW_Weapon_Ability_Laser_Beam()
{
	m_flLaserStateChangeTime = 0.0f;
	m_LaserState = ASW_LASER_OFF;
}

void CASW_Weapon_Ability_Laser_Beam::Precache()
{
	BaseClass::Precache();

	PrecacheScriptSound( "ASW_Laser_Beam.Charging" );
	PrecacheScriptSound( "ASW_Laser_Beam.Fire" );
	PrecacheScriptSound( "ASW_Laser_Beam.EndLaser" );
}

void CASW_Weapon_Ability_Laser_Beam::PrimaryAttack()
{	
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return;

	if ( !pMarine->GetActiveWeapon() )
		return;

	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

	if ( m_LaserState != ASW_LASER_OFF )
		return;

	GetMarine()->RemoveSuitPower( GetAbilityCost() );
	GetMarine()->EndCastSelectedSuitAbility();

	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return;

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
	SetLaserState( ASW_LASER_CHARGING );
	ActivateAbilitySound();
}

void CASW_Weapon_Ability_Laser_Beam::ItemPostFrame()
{
	BaseClass::ItemPostFrame();

	UpdateLaser();
}

void CASW_Weapon_Ability_Laser_Beam::ItemBusyFrame()
{
	BaseClass::ItemBusyFrame();

	UpdateLaser();
}

void CASW_Weapon_Ability_Laser_Beam::UpdateLaser()
{
	if ( m_LaserState == ASW_LASER_OFF )
		return;

	UpdateLaserState();

	// on the server, only update the beam when we need to do damage
	if ( gpGlobals->curtime >= m_flNextLaserDamageTime && m_LaserState == ASW_LASER_FIRING )
	{
		DoLaserBeamDamage();
	}
}

// handle laser state changes
void CASW_Weapon_Ability_Laser_Beam::UpdateLaserState()
{
	if ( gpGlobals->curtime < m_flLaserStateChangeTime )
		return;

	if ( m_LaserState == ASW_LASER_DISCHARGE )
	{
		SetLaserState( ASW_LASER_OFF );
		return;
	}

	// advance to next state
	SetLaserState( m_LaserState + 1 );
}

void CASW_Weapon_Ability_Laser_Beam::SetLaserState( int iNewState )
{
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;
	
	m_LaserState = iNewState;

	switch( iNewState )
	{
	case ASW_LASER_CHARGING:
		{
			m_flLaserStateChangeTime = gpGlobals->curtime + 1.0f;
			m_flNextLaserDamageTime = gpGlobals->curtime + 1.0f;
		}
		break;
	case ASW_LASER_FIRING:
		{
			

#ifdef CLIENT_DLL
			if ( prediction->InPrediction() && prediction->IsFirstTimePredicted() )
			{
				ScreenShake_t shake;
				shake.command	= SHAKE_START;
				shake.amplitude = 20.0f;
				shake.frequency = 1.0f;
				shake.duration	= 0.4f;
				shake.direction = Vector(0, 0, 1);
				ASW_TransmitShakeEvent( pPlayer, shake );
			}
#endif

			CPASAttenuationFilter filter( this, "ASW_Laser_Beam.Fire" );
			if ( IsPredicted() && CBaseEntity::GetPredictionPlayer() )
			{
				filter.UsePredictionRules();
			}
			EmitSound( filter, entindex(), "ASW_Laser_Beam.Fire" );

			CASW_Skill_Details *pSkill = GetSkillDetails();
			if ( pSkill )
			{
				m_flLaserStateChangeTime = gpGlobals->curtime + pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() );
			}
		}
		break;
	case ASW_LASER_DISCHARGE:
		{
			CPASAttenuationFilter filter( this, "ASW_Laser_Beam.EndLaser" );
			if ( IsPredicted() && CBaseEntity::GetPredictionPlayer() )
			{
				filter.UsePredictionRules();
			}
			EmitSound( filter, entindex(), "ASW_Laser_Beam.EndLaser" );

			m_flLaserStateChangeTime = gpGlobals->curtime + 1.0f;
		}
		break;
	case ASW_LASER_OFF:
		{
			m_flLaserStateChangeTime = 0.0f;
		}
		break;
	}
	//Msg( "%s: SetLaserState %d next time = %f\n", IsServerDll() ? "S" : "C", m_LaserState.Get(), m_flLaserStateChangeTime.Get() );
}

void CASW_Weapon_Ability_Laser_Beam::DoLaserBeamDamage()
{
	const float flLaserRange = 1024.0f;
	CASW_Marine *pMarine = GetMarine();
	CASW_Player *pPlayer = GetCommander();
	CASW_Skill_Details *pSkill = GetSkillDetails();

	if ( !pMarine || !pPlayer || !pSkill )
		return;

	// TODO: Lag comp on server?

	Vector vecStart = pMarine->Weapon_ShootPosition();
	Vector vecDir = pPlayer->GetAutoaimVectorForMarine( pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount() );
	trace_t tr;

	CASWTraceFilterShot traceFilter( pMarine, NULL, COLLISION_GROUP_NONE );
	UTIL_TraceLine( vecStart, vecStart + vecDir * flLaserRange, MASK_SHOT, &traceFilter, &tr);
	//UTIL_TraceLine( vecStart, vecStart + vecDir * flLaserRange, MASK_SHOT, pMarine, COLLISION_GROUP_NONE, &tr );

	// TODO: Hit triggers that respond to damage along the shot
	if ( tr.m_pEnt )
	{	
		float flDamage = pSkill->GetValue( CASW_Skill_Details::Damage, GetSkillPoints() );

		ClearMultiDamage();
		CTakeDamageInfo info( this, pMarine, flDamage, DMG_ENERGYBEAM );
		CalculateMeleeDamageForce( &info, vecDir, tr.endpos );
		tr.m_pEnt->DispatchTraceAttack( info, vecDir, &tr );
		ApplyMultiDamage();
		
		//DoImpactEffect( tr, nDamageType );
	}
	m_flNextLaserDamageTime = gpGlobals->curtime + pSkill->GetValue( CASW_Skill_Details::Interval, GetSkillPoints() );
}

void CASW_Weapon_Ability_Laser_Beam::AdjustMovementScale( float &flMovementScale )
{
	if ( m_LaserState != ASW_LASER_FIRING && m_LaserState != ASW_LASER_DISCHARGE )
		return;

	flMovementScale = MIN( flMovementScale, 0.5f );
}

#ifdef CLIENT_DLL
ConVar asw_laser_beam_turn_scale( "asw_laser_beam_turn_scale", "0.05", FCVAR_CHEAT, "Turning rate scale while using the laser beam ability" );

float CASW_Weapon_Ability_Laser_Beam::GetTurnRateModifier()
{
	return ( m_LaserState != ASW_LASER_FIRING && m_LaserState != ASW_LASER_DISCHARGE ) ? 1.0f : asw_laser_beam_turn_scale.GetFloat();
}

// client effects
void CASW_Weapon_Ability_Laser_Beam::PostDataUpdate( DataUpdateType_t updateType )
{	
	BaseClass::PostDataUpdate(updateType);

	if ( updateType == DATA_UPDATE_CREATED )
	{
		// We want to think every frame.
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

void CASW_Weapon_Ability_Laser_Beam::ClientThink()
{
	BaseClass::ClientThink();

	UpdateLaserBeamEffect();
}

// update particle effect position
void CASW_Weapon_Ability_Laser_Beam::UpdateLaserBeamEffect()
{
	const float flLaserRange = 1024.0f;
	CASW_Marine *pMarine = GetMarine();
	CASW_Player *pPlayer = GetCommander();
	CASW_Skill_Details *pSkill = GetSkillDetails();

	if ( !pMarine || !pPlayer || !pSkill )
		return;

	// update charge effect
	if ( m_LaserState == ASW_LASER_CHARGING && !m_pChargeEffect )
	{
		m_hEffectOwner = pMarine->GetActiveWeapon();
		m_pChargeEffect = m_hEffectOwner->ParticleProp()->Create( "sw_laser_charge", PATTACH_POINT_FOLLOW, "muzzle" );
	}
	else if ( m_LaserState != ASW_LASER_CHARGING && m_pChargeEffect && m_hEffectOwner.Get() )
	{
		m_hEffectOwner->ParticleProp()->StopEmissionAndDestroyImmediately( m_pChargeEffect );
		m_pChargeEffect = NULL;
	}

	// update firing effect
	if ( m_LaserState == ASW_LASER_FIRING && !m_pFiringEffect )
	{
		m_hEffectOwner = pMarine->GetActiveWeapon();
		m_pFiringEffect = m_hEffectOwner->ParticleProp()->Create( "sw_laser_beam", PATTACH_POINT_FOLLOW, "muzzle" );
	}
	else if ( m_LaserState != ASW_LASER_FIRING && m_pFiringEffect && m_hEffectOwner.Get() )
	{
		m_hEffectOwner->ParticleProp()->StopEmissionAndDestroyImmediately( m_pFiringEffect );
		m_pFiringEffect = NULL;
	}

	// update discharge effect
	if ( m_LaserState == ASW_LASER_DISCHARGE && !m_pDischargeEffect )
	{
		m_hEffectOwner = pMarine->GetActiveWeapon();
		m_pDischargeEffect = m_hEffectOwner->ParticleProp()->Create( "sw_laser_discharge", PATTACH_POINT_FOLLOW, "muzzle" );
	}
	else if ( m_LaserState != ASW_LASER_DISCHARGE && m_pDischargeEffect && m_hEffectOwner.Get() )
	{
		m_hEffectOwner->ParticleProp()->StopEmissionAndDestroyImmediately( m_pDischargeEffect );
		m_pDischargeEffect = NULL;
	}

	// update beam end position
	if ( m_LaserState == ASW_LASER_FIRING || m_LaserState == ASW_LASER_DISCHARGE )
	{
		Vector vecStart = pMarine->Weapon_ShootPosition();
		Vector vecDir = pPlayer->GetAutoaimVectorForMarine( pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount() );
		trace_t tr;
		//UTIL_TraceLine( vecStart, vecStart + vecDir * flLaserRange, MASK_SHOT, pMarine, COLLISION_GROUP_NONE, &tr );
		CASWTraceFilterShot traceFilter( pMarine, NULL, COLLISION_GROUP_NONE );
		UTIL_TraceLine( vecStart, vecStart + vecDir * flLaserRange, MASK_SHOT, &traceFilter, &tr);
			
		Vector vecImpactX, vecImpactY, vecImpactZ;
		vecImpactX = -tr.plane.normal;
		VectorVectors( vecImpactX, vecImpactY, vecImpactZ ); 
		vecImpactY *= -1.0f;

		if ( m_pFiringEffect )
		{
			m_pFiringEffect->SetControlPointOrientation( 1, vecImpactX, vecImpactY, vecImpactZ );
			m_pFiringEffect->SetControlPoint( 1, tr.endpos );
		}
		if ( m_pDischargeEffect )
		{
			m_pDischargeEffect->SetControlPointOrientation( 1, vecImpactX, vecImpactY, vecImpactZ );
			m_pDischargeEffect->SetControlPoint( 1, tr.endpos );
		}
	}
}
#endif