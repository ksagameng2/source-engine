//======= Copyright (c) 1996-2009, Valve Corporation, All rights reserved. ======
//
// asw_weapon_effectvolume_shared.cpp
//
// Purpose: This entity is spawned by code to leave behind some sort of weapon
//          effect (electricity, radiation, etc)
//
// TODO: This sort of functionality is ripe for Lua implementation once that feature
// TODO: is in
//
//===============================================================================

#include "cbase.h"
#include "asw_weapon_effectvolume_shared.h"
#include "asw_shareddefs.h"
#include "asw_marine_skills.h"
#include "asw_marine_profile.h"
#include "asw_persistent_items.h"
#include "asw_gamerules.h"

#ifdef GAME_DLL
#include "asw_alien.h"
#include "asw_weapon.h"
#include "asw_marine.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SQRT2 (1.4142135623730950488016887242097f)

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_EffectVolume, DT_ASW_Weapon_EffectVolume )
BEGIN_NETWORK_TABLE( CASW_Weapon_EffectVolume, DT_ASW_Weapon_EffectVolume )
#ifdef CLIENT_DLL
RecvPropInt		( RECVINFO( m_nEffectType ) ),
#else
SendPropInt		( SENDINFO( m_nEffectType ) ),
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_EffectVolume )
END_PREDICTION_DATA()

// EFF_DAMAGE_INTERVAL - how frequently we apply effects to entities inside our volume
static const float EFF_DAMAGE_INTERVAL = 1.0f;

// ASW_RAD_DAMAGE - radiation damage
static const float RAD_DAMAGE = 10.0f;

// ASW_SCORCH_DAMAGE - radiation damage
static const float ASW_SCORCH_DAMAGE = 40.0f;	// dps

// ASW_ELECTRICITY_DAMAGE - electrical damage
static const float ELECTRICITY_DAMAGE = 5.0f;

// ASW_WEV_FF_SCALE - friendly fire scale on effect volume damege
static const float FF_SCALE = 0.5;

LINK_ENTITY_TO_CLASS( asw_weapon_effect_volume, CASW_Weapon_EffectVolume );
PRECACHE_REGISTER( asw_weapon_effect_volume );

#ifndef CLIENT_DLL
BEGIN_DATADESC( CASW_Weapon_EffectVolume )
DEFINE_FUNCTION( EffectTouch ),
DEFINE_THINKFUNC( EffectThink ),
DEFINE_FIELD( m_flDieTime, FIELD_FLOAT ),
END_DATADESC()
#endif

CASW_Weapon_EffectVolume::CASW_Weapon_EffectVolume()
{
	m_nEffectType = 0;
	m_flDieTime = 0.0f;
	m_hWeapon = NULL;
#ifdef CLIENT_DLL
	m_flNextBurnEffectTime = 0;
	m_flHoverBurnZPos = 0;
#endif
}

void CASW_Weapon_EffectVolume::Spawn( void )
{
	BaseClass::Spawn();

	// make us invisible, a cube, non solid, but still firing touch triggers
	AddEffects( EF_NODRAW );
	SetSolid( SOLID_BBOX );
#ifndef CLIENT_DLL
	float boxWidth = 64.0f;
	UTIL_SetSize(this, Vector(-boxWidth,-boxWidth,0),Vector(boxWidth,boxWidth,5));
	SetCollisionGroup( ASW_COLLISION_GROUP_PASSABLE );	
	AddSolidFlags( FSOLID_TRIGGER );
	SetTouch( &CASW_Weapon_EffectVolume::EffectTouch );
	SetThink( &CASW_Weapon_EffectVolume::EffectThink );
#endif

	SetNextThink( gpGlobals->curtime );

#ifdef CLIENT_DLL
	SetNextClientThink( gpGlobals->curtime );
#else
	SetNextThink( gpGlobals->curtime + 1.0f );
#endif
}

#ifdef CLIENT_DLL
//
// ==================================== Client-only Portion ====================================
//
void CASW_Weapon_EffectVolume::ClientThink()
{
	if ( m_nEffectType & ASW_WEV_SCORCH )
	{
		Vector vecOrigin = GetAbsOrigin();
		if ( m_flHoverBurnZPos == 0 )
			m_flHoverBurnZPos = vecOrigin.z; 

		if ( gpGlobals->curtime > m_flNextBurnEffectTime )
		{
			// attach some burning effect
			if ( !m_pEffect )
			{
				m_pEffect = ParticleProp()->Create( "immolate_hover_main", PATTACH_ABSORIGIN_FOLLOW );
				ParticleProp()->AddControlPoint( m_pEffect, 1, this, PATTACH_CUSTOMORIGIN );
				m_pEffect->SetControlPointEntity( 1, this );
			}
			
			if ( m_pEffect )
			{
				m_pEffect->SetControlPoint( 0, vecOrigin );

				// trace down to set the end of the effect
				trace_t tr;
				UTIL_TraceHull( vecOrigin + Vector( 0, 0, -10.0f ),
					vecOrigin + Vector( 0, 0, -300.0f ),
					Vector(-16,-16,0), Vector(16,16,0),
					MASK_PLAYERSOLID_BRUSHONLY,
					this,
					COLLISION_GROUP_NONE,
					&tr );

				m_flHoverBurnZPos = tr.endpos.z + 16;
			}
			m_flNextBurnEffectTime = gpGlobals->curtime + 0.1f;
		}

		if ( m_pEffect )
		{
			m_pEffect->SetControlPoint( 1, Vector( vecOrigin.x, vecOrigin.y, m_flHoverBurnZPos ) ); // - GetAbsOrigin()
		}
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
	else if( !m_pEffect )
	{
		if ( m_nEffectType & ASW_WEV_ELECTRIC_BIG )
		{
			m_pEffect = ParticleProp()->Create( "electric_field_ground", PATTACH_ABSORIGIN );
			if ( m_pEffect )
			{
				m_pEffect->SetControlPoint( 0, GetAbsOrigin() );
				m_pEffect->SetControlPoint( 1, GetAbsOrigin() );
				m_pEffect->SetControlPoint( 2, Vector( SQRT2 * 128, 0, 0 ) );
			}
		}
	}
}
#else
//
// ==================================== Server-only Portion ====================================
//
void CASW_Weapon_EffectVolume::SetDuration( float flDuration )
{
	m_flDieTime = gpGlobals->curtime + flDuration;
	if ( GetNextThink() == TICK_NEVER_THINK )
	{
		SetNextThink( gpGlobals->curtime );
	}
}

bool CASW_Weapon_EffectVolume::IsValidEffectTarget( CBaseEntity *pOther )
{
	if ( !pOther )
	{
		return false;
	}

	if ( pOther->Classify() == CLASS_ASW_MARINE && !(m_nEffectType & ASW_WEV_FF) )
	{
		return false;
	}

	return pOther->IsNPC();
}

void CASW_Weapon_EffectVolume::EffectTouch( CBaseEntity *pOther )
{
	// if other is a valid entity to radiate, add it to our list
	if ( IsValidEffectTarget( pOther ) && m_hEffectTouching.Find( pOther ) == m_hEffectTouching.InvalidIndex() )
	{
		m_hEffectTouching.AddToTail( pOther );
		m_hEffectTouchingTimes.AddToTail( gpGlobals->curtime );

		// Wake up if we've been sleeping
		if ( GetNextThink() == TICK_NEVER_THINK )
		{				
			SetNextThink( gpGlobals->curtime );
		}

		// Immediately effect entering entities
		if ( EffectTouching( pOther ) )
		{
			EffectHurt( pOther );
		}
	}
}

bool CASW_Weapon_EffectVolume::EffectTouching( CBaseEntity *pEnt )
{
	if( !pEnt || !pEnt->CollisionProp() || !CollisionProp() )
	{
		return false;
	}

	Vector vecNearest;
	pEnt->CollisionProp()->CalcNearestPoint( GetAbsOrigin(), &vecNearest );
	return CollisionProp()->IsPointInBounds(vecNearest);
}

void CASW_Weapon_EffectVolume::EffectHurt( CBaseEntity *pEnt )
{
	if ( !pEnt )
	{
		return;
	}

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(GetOwnerEntity());
	if ( !pMarine )
	{
		return;
	}

	CBaseEntity *pAttacker = this;
	if ( pMarine && pEnt->Classify() != CLASS_ASW_MARINE )	// don't deal friendly fire damage from rad barrels
	{
		pAttacker = pMarine;
	}

	// TODO: these damage amounts aren't scalable, they need to come from somewhere other than these hardcoded numbers
	float fDamage = 0.0f;
	int iDamageType = DMG_GENERIC;
	if ( m_nEffectType & ASW_WEV_ELECTRIC_BIG )
	{
		fDamage = ELECTRICITY_DAMAGE;
		iDamageType = DMG_SHOCK;
	}
	else if ( m_nEffectType & ASW_WEV_RADIATION )
	{
		int iLevel = pMarine->GetMarineProfile()->GetLevel();
		CASW_Weapon *pWeapon = m_hWeapon.Get();
		if ( pWeapon )
		{
			CASWScriptCreatedItem* pScriptCreatedItem = static_cast<CASWScriptCreatedItem*>( pWeapon->GetAttributeContainer() ? pWeapon->GetAttributeContainer()->GetItem() : NULL );
			if ( pScriptCreatedItem )
			{
				iLevel = pScriptCreatedItem->GetItemLevel();
			}
		}

		fDamage = ASWGameRules()->ModifyDamageByLevel( RAD_DAMAGE, iLevel );
		iDamageType = DMG_RADIATION;
	}
	else if ( m_nEffectType & ASW_WEV_SCORCH )
	{
		CASW_Marine_Profile *pProfile = pMarine->GetMarineProfile();
		if ( !pProfile )
			return;
		CASW_Skill_Details* pSkill = MarineSkills()->GetSkillDetails( pProfile->GetMarineClass(), "Hover" );
		if ( !pSkill )
			return;
		fDamage = pSkill->GetValue( CASW_Skill_Details::Damage, pProfile->GetMarineSkill( pSkill->m_iSkillIndex ) );
		iDamageType = DMG_BURN;
	}	

	if ( pEnt->Classify() == CLASS_ASW_MARINE )
	{
		fDamage *= FF_SCALE;
	}

	// TODO: if we add more volume types, make this a little more robust

	CTakeDamageInfo info( this, pAttacker, fDamage, iDamageType );
	info.SetDamagePosition( pEnt->GetAbsOrigin() );
	
	if ( m_nEffectType & ASW_WEV_SCORCH )
	{
		// NOTE:!  We don't do initial damage to them, we just ignite passing in the burn damage for the hover scorch
		IASW_Spawnable_NPC *pSpawnable = dynamic_cast<IASW_Spawnable_NPC*>(pEnt);
		if (pSpawnable)
		{		
			if ( pSpawnable->CanIgnite( pAttacker, GetAbsOrigin() ) )
			{
				pSpawnable->ASW_Ignite( 3.0f, MAX( 1, fDamage/3 ), pAttacker );
			}
		}
		// NOTE!  we return just doing ignite damage
		return;
	}
	else if ( m_nEffectType & ASW_WEV_ELECTRIC_BIG )
	{
		// Electricity damage uses the attributes of the weapon that created it
		if ( m_hWeapon.Get() )
		{
			// Dispatch an actual attribute attack for electric shock
			pMarine->InitDamageAttributeEffects( m_hWeapon );
			pMarine->m_iDamageAttributeEffects |= BULLET_ATT_ELECTRIC;
			pMarine->DoDamageAttributeEffects( pEnt, info, pEnt->GetAbsOrigin() - GetAbsOrigin(), NULL );
		}
		ApplyMultiDamage();

		CPASFilter filter( GetAbsOrigin() );
		UserMessageBegin( filter, "ASWMiningLaserZap" );
		WRITE_SHORT( entindex() );
		WRITE_SHORT( pEnt->entindex() );
		WRITE_SHORT( -1 ); // attach to origin rather than a bone
		WRITE_FLOAT( GetAbsOrigin().x );
		WRITE_FLOAT( GetAbsOrigin().y );
		WRITE_FLOAT( GetAbsOrigin().z );
		MessageEnd();

#ifdef GAME_DLL
		if ( pEnt->IsNPC() )
		{
			CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>(pEnt);
			if ( pAlien )
			{ 
				pAlien->ElectroShockBig( Vector( 0, 0, 0 ), pAlien->GetAbsOrigin() - GetAbsOrigin() );
			}
		}
#endif //GAME_DLL
	}

	pEnt->TakeDamage( info );

	if ( m_nEffectType & ASW_WEV_STUMBLE )
	{
		if ( pEnt->IsNPC() )
		{
			CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>(pEnt);
			if ( pAlien )
			{
				pAlien->ForceFlinch( pEnt->GetAbsOrigin() - GetAbsOrigin() ); 
			}
		}
	}
}

void CASW_Weapon_EffectVolume::EffectThink()
{
	// remove people who aren't in our volume
	if ( m_flDieTime >= 0.0 && gpGlobals->curtime >= m_flDieTime )
	{
		Remove();
		return;
	}

	for (int i = 0; i < m_hEffectTouching.Count();)
	{
		if ( !m_hEffectTouching[ i ] || (m_hEffectTouching[ i ]->GetHealth() <= 0) || !EffectTouching( m_hEffectTouching[ i ] ) )
		{
			m_hEffectTouching.Remove( i );
			m_hEffectTouchingTimes.Remove( i );
		}
		else
		{
			i++;
		}
	}
	
	if ( m_nEffectType & ASW_WEV_ELECTRIC_BIG || m_nEffectType & ASW_WEV_RADIATION || m_nEffectType & ASW_WEV_SCORCH )
	{
		// go through our list, hurting people
		for ( int i = 0; i < m_hEffectTouching.Count(); i++ )
		{
			if ( (gpGlobals->curtime - m_hEffectTouchingTimes[ i ]) > EFF_DAMAGE_INTERVAL )
			{
				EffectHurt( m_hEffectTouching[ i ] );
			}
		}
	}

	if ( m_hEffectTouching.Count() > 0 || m_flDieTime != 0 )
	{
		SetNextThink( gpGlobals->curtime + EFF_DAMAGE_INTERVAL );
	}
	else
	{
		SetNextThink( TICK_NEVER_THINK );
	}
}
#endif