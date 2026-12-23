//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: ASW melee weapons
//
// $NoKeywords: $
//=====================================================================================//
#include "cbase.h"

#ifdef GAME_DLL
#include "asw_marine.h"
#include "particle_parse.h"
#else
#include "c_asw_marine.h"
#endif

#include "asw_melee_system.h"
#include "asw_marine_gamemovement.h"
#include "asw_weapon_melee_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Melee, DT_ASW_Weapon_Melee )

BEGIN_NETWORK_TABLE( CASW_Weapon_Melee, DT_ASW_Weapon_Melee )
#ifdef CLIENT_DLL
// recvprops
#else
// send props
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Melee )
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_melee, CASW_Weapon_Melee );
PRECACHE_REGISTER( asw_weapon_melee );

static const float CHARGE_DURATION = 1.5f; // This needs to be replaced with information on duration of available charge transitions

CASW_Weapon_Melee::CASW_Weapon_Melee()
{
	m_bASWIsMeleeWeapon = true;
	m_bPartialCharge = false;
#ifdef CLIENT_DLL
	m_bCanCharge = false;
#endif
}

CASW_Weapon_Melee::~CASW_Weapon_Melee()
{
#ifdef CLIENT_DLL
	if ( m_hChargeEffect )
	{
		m_hChargeEffect->StopEmission();
	}
#endif
}

void CASW_Weapon_Melee::Spawn()
{
	BaseClass::Spawn();
}

void CASW_Weapon_Melee::Precache()
{
	BaseClass::Precache();
	PrecacheParticleSystem( "melee_release" );
	PrecacheParticleSystem( "melee_charging" );
	PrecacheParticleSystem( "melee_charged" );
	PrecacheScriptSound( "ASW_Weapon_Melee.Charge" );
	PrecacheScriptSound( "ASW_Weapon_Melee.ChargeFull" );
}

void CASW_Weapon_Melee::OnMeleeAttackBegin( CASW_Melee_Attack *pAttack, CASW_Melee_Attack *pPrevAttack )
{
	if ( pPrevAttack )
	{
		// Remove the charging effect if we didn't hold long enough and are doing a non-charge release attack
		if ( pPrevAttack->m_AttackType == ASW_MA_CHARGE )
		{
			if ( pAttack->m_AttackType == ASW_MA_CHARGE_RELEASE )
			{
				DispatchParticleEffect( "melee_release", PATTACH_POINT_FOLLOW, this, "melee_charge" );
#ifdef CLIENT_DLL
				if ( m_hChargeEffect )
				{
					m_hChargeEffect->StopEmission( false, true );
				}
#endif
			}
			else if ( pAttack->m_AttackType != ASW_MA_CHARGE  )
			{
#ifdef CLIENT_DLL
				if ( m_hChargeEffect )
				{
					m_hChargeEffect->StopEmission();	
				}
#endif
				StopSound( "ASW_Weapon_Melee.Charge" );
				m_bPartialCharge = true;
			}
		}
	}
	else if ( pAttack->m_AttackType == ASW_MA_CHARGE )
	{
		EmitSound( "ASW_Weapon_Melee.Charge" );
	}
}

void CASW_Weapon_Melee::OnMeleeAttackEnd( CASW_Melee_Attack *pAttack )
{
	m_bPartialCharge = false;
}

void CASW_Weapon_Melee::OnMeleeAttackAvailable( CUtlSortVector< CASW_Melee_Attack *, CASW_Melee_Attack_LessFunc > &AvailableAttacks )
{
#ifdef CLIENT_DLL
	if ( AvailableAttacks.Count() == 0 )
	{
		return;
	}

	m_bChargeReleaseAvailable = false;
	// Check to see if we have a charge release attack available (to play the appropriate effect)
	float flHighestPriority = AvailableAttacks.Tail()->m_flPriority;
	for ( int i = AvailableAttacks.Count() - 1; i >= 0; i-- )
	{
		if ( AvailableAttacks[i]->m_flPriority == flHighestPriority )
		{
			if ( AvailableAttacks[i]->m_AttackType == ASW_MA_CHARGE_RELEASE )
			{
				m_bChargeReleaseAvailable = true;
				break;
			}
		}
		else
		{
			break;
		}
	}
#endif
}

void CASW_Weapon_Melee::ModifyDamage( CTakeDamageInfo *pInfo )
{
	if ( m_bPartialCharge )
	{
		float flCycle = clamp( (gpGlobals->curtime - GetMarine()->m_flMeleeHeavyKeyHoldStart) / CHARGE_DURATION, 0.0f, 1.0f );
		pInfo->ScaleDamage( 1.0 + 1.0 * flCycle );
	}
}

#ifdef CLIENT_DLL
static const Vector CHARGE_COLOR_START( 1.0f, 1.0f, 1.0f );
static const Vector CHARGE_COLOR_END( 2.0f, 0.0f, 0.0f );
static const Vector CHARGED_COLOR( 2.0f, 0.0f, 0.0f );
#define MELEE_CHARGED_START_VALUE 0.25f

void CASW_Weapon_Melee::UpdateEffects()
{
	if ( !m_bCanCharge )
	{
		return;
	}

	CASW_Marine *pMarine = GetMarine();
	CASW_Melee_Attack *pAttack = pMarine ? pMarine->GetCurrentMeleeAttack() : NULL;

	if ( !pMarine || !pAttack )
	{
		if ( m_hChargeEffect )
		{
			m_hChargeEffect->StopEmission();
		}
		m_bFullyCharged = false;
		return;
	}

	if ( pAttack->m_AttackType == ASW_MA_CHARGE )
	{
		float flCycle = (gpGlobals->curtime - pMarine->m_flMeleeHeavyKeyHoldStart) / CHARGE_DURATION;

		// Play charge effects
		if ( !m_hChargeEffect && !m_bFullyCharged )
		{
			m_hChargeEffect = ParticleProp()->Create( "melee_charging", PATTACH_POINT_FOLLOW, "melee_charge" );
			// position 0 in the vector for control point 1 scales the radius and alpha of the effect, 0.85 was a good starting number
			// the other two positions currently do nothing
			m_hChargeEffect->SetControlPoint( 1, Vector( MELEE_CHARGED_START_VALUE, 0, 0 ) );
		}

		if ( m_hChargeEffect )
		{
			if ( m_bChargeReleaseAvailable && !m_bFullyCharged )
			{
				m_hChargeEffect->StopEmission( false, true );
				m_hChargeEffect = ParticleProp()->Create( "melee_charged", PATTACH_POINT_FOLLOW, "melee_charge" );
				//m_hChargeEffect->SetControlPoint( 1, Vector( 1.0f, 0, 0 ) );
				m_bFullyCharged = true;
				StopSound( "ASW_Weapon_Melee.Charge" );
				EmitSound( "ASW_Weapon_Melee.ChargeFull" );
			}

			//Vector lerp;
			//VectorLerp( CHARGE_COLOR_START, CHARGE_COLOR_END, flCycle, lerp );
			float flValue = FLerp( MELEE_CHARGED_START_VALUE, 1.0f, flCycle );
			m_hChargeEffect->SetControlPoint( 1, Vector( flValue, 0, 0 ) );

		}
	}
}
#endif