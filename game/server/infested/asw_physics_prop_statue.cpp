//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "asw_physics_prop_statue.h"
#include "particle_parse.h"
#include "asw_alien.h"
#include "asw_loot_manager.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Networking
//-----------------------------------------------------------------------------
LINK_ENTITY_TO_CLASS( asw_physics_prop_statue, CASWStatueProp );

IMPLEMENT_SERVERCLASS_ST( CASWStatueProp, DT_ASWStatueProp )
END_SEND_TABLE()

BEGIN_DATADESC( CASWStatueProp )
END_DATADESC()

extern ConVar asw_drop_money;
extern ConVar asw_money;
extern ConVar asw_alien_money_chance;

//ConVarRef *s_vcollide_wireframe = NULL;


CASWStatueProp::CASWStatueProp( void )
{
	m_pszSourceClass = NULL;
	m_SourceQuality = NPC_QUALITY_NORMAL;
}

void CASWStatueProp::Spawn( void )
{
	BaseClass::Spawn();
	SetHealth( 10 );

	//AddFlag( FL_AIMTARGET );
	if ( m_hInitBaseAnimating.Get() )
	{
		CASW_Alien *pAlien = dynamic_cast< CASW_Alien* >( m_hInitBaseAnimating.Get() );
		if ( pAlien )
		{
			m_pszSourceClass = pAlien->GetClassname();
			m_SourceQuality = pAlien->GetAlienQuality();
		}
		SetModelScale( m_hInitBaseAnimating->GetModelScale() );
	}

	m_flFrozen = 1.0f;
}

void CASWStatueProp::Precache( void )
{
	PrecacheScriptSound("IceBody.Shatter");
}

int	CASWStatueProp::OnTakeDamage( const CTakeDamageInfo &info )
{
	return BaseClass::OnTakeDamage( info );
}

void CASWStatueProp::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );

	// FIXME: Short delay before we actually remove so that the client statue gets a network update before we need it
	// This isn't a reliable way to do this and needs to be rethought.
	AddSolidFlags( FSOLID_NOT_SOLID );

	CPASAttenuationFilter filter2( this, "IceBody.Shatter" );
	EmitSound( filter2, entindex(), "IceBody.Shatter" );

	if ( m_pszSourceClass )
	{
		ASWLootManager()->SpawnLoot( this, info, m_pszSourceClass, m_SourceQuality );
	}

	SetNextThink( gpGlobals->curtime + 0.05f );
	SetThink( &CBaseEntity::SUB_Remove );
}

void CASWStatueProp::Freeze( float flFreezeAmount, CBaseEntity *pFreezer, Ray_t *pFreezeRay )
{
	// Can't freeze a statue
	TakeDamage( CTakeDamageInfo( pFreezer, pFreezer, 1, DMG_GENERIC ) );
}

CBaseEntity *CreateASWServerStatue( CBaseAnimating *pAnimating, int collisionGroup )
{
	CASWStatueProp *pStatue = static_cast<CASWStatueProp *>( CreateEntityByName( "asw_physics_prop_statue" ) );

	if ( pStatue )
	{
		pStatue->m_hInitBaseAnimating = pAnimating;
		pStatue->SetModelName( pAnimating->GetModelName() );
		pStatue->SetAbsOrigin( pAnimating->GetAbsOrigin() );
		pStatue->SetAbsAngles( pAnimating->GetAbsAngles() );
		DispatchSpawn( pStatue );
		pStatue->Activate();
	}

	return pStatue;
}

CBaseEntity *CreateASWServerStatueFromOBBs( const CUtlVector<outer_collision_obb_t> &vecSphereOrigins, CBaseAnimating *pAnimating )
{
	Assert( vecSphereOrigins.Count() > 0 );

	if ( vecSphereOrigins.Count() <= 0 )
		return NULL;

	CASWStatueProp *pStatue = static_cast<CASWStatueProp *>( CreateEntityByName( "asw_physics_prop_statue" ) );

	if ( pStatue )
	{
		pStatue->m_pInitOBBs = &vecSphereOrigins;

		pStatue->m_hInitBaseAnimating = pAnimating;
		pStatue->SetModelName( pAnimating->GetModelName() );
		pStatue->SetAbsOrigin( pAnimating->GetAbsOrigin() );
		pStatue->SetAbsAngles( pAnimating->GetAbsAngles() );
		DispatchSpawn( pStatue );
		pStatue->Activate();

		pStatue->AddEffects( EF_NODRAW );
		pStatue->CollisionProp()->SetSurroundingBoundsType( USE_GAME_CODE );
		pStatue->AddSolidFlags( ( pAnimating->GetSolidFlags() & FSOLID_CUSTOMBOXTEST ) | ( pAnimating->GetSolidFlags() & FSOLID_CUSTOMRAYTEST ) );

		pAnimating->SetParent( pStatue );

		// You'll need to keep track of the child for collision rules
		pStatue->SetThink( &CASWStatueProp::CollisionPartnerThink );
		pStatue->SetNextThink( gpGlobals->curtime + 1.0f );
	}

	return pStatue;
}

