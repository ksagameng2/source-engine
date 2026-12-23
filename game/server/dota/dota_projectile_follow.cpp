//========= Copyright © 1996-2001, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#include "cbase.h"
#include "dota_projectile_follow.h"
#include "particle_parse.h"
#include "dota_npc_base.h"
#include "dota_attack_records.h"

LINK_ENTITY_TO_CLASS( ent_dota_projectile_homing, CDOTA_Projectile_Follow );

HSCRIPT Projectile_Homing_Create( const char *pScriptName )
{
	CDOTA_Projectile_Follow *pProjectile = static_cast< CDOTA_Projectile_Follow * >( CreateEntityByName( "ent_dota_projectile_homing" ) );

	if ( pProjectile )
	{
		pProjectile->m_iszVScripts = AllocPooledString( pScriptName );
		DispatchSpawn( pProjectile );
	}

	return ToHScript( pProjectile );
}

BEGIN_ENT_SCRIPTDESC( CDOTA_Projectile_Follow, CDOTA_Projectile, "" )
	DEFINE_SCRIPTFUNC( CreateEffectPosition, "" )
	DEFINE_SCRIPTFUNC( CreateEffectEntity, "" )
END_SCRIPTDESC();

void CDOTA_Projectile_Follow::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

	SetThink( NULL );

	SetSolid( SOLID_NONE );
	SetSolidFlags( FSOLID_NOT_SOLID );

	UTIL_SetSize( this, Vector( -1, -1, -1 ), Vector( 1, 1, 1 ) );

	if ( m_iszEffectName != NULL_STRING )
	{
		DispatchParticleEffect( STRING( m_iszEffectName ), PATTACH_ABSORIGIN_FOLLOW, this );
	}
}

void CDOTA_Projectile_Follow::PerformCustomPhysics( Vector *pNewPosition, Vector *pNewVelocity, QAngle *pNewAngles, QAngle *pNewAngVelocity )
{
	if ( m_hTargetEntity == NULL || m_hTargetEntity->IsAlive() == false )
	{
		UTIL_Remove( this );
		return;
	}

	Vector vPreviousPos = GetAbsOrigin();

	Vector vVelocity = m_hTargetEntity->WorldSpaceCenter() - WorldSpaceCenter();
	VectorNormalize( vVelocity );
	Vector vDirPrev = vVelocity;

	vVelocity = vVelocity * m_flMoveSpeed;

	Vector vNewPosition = vPreviousPos + vVelocity * gpGlobals->frametime;

	SetAbsOrigin( vNewPosition );
	
	*pNewPosition = vNewPosition;
	*pNewVelocity = vVelocity;
	
	Vector vDirPost = m_hTargetEntity->WorldSpaceCenter() - vNewPosition;
	VectorNormalize( vDirPost );

	float flLength = (vNewPosition - m_hTargetEntity->WorldSpaceCenter()).Length2DSqr();

	//Check to see if we've gone past the target, velocity might be too high.
	float flDot = DotProduct( vDirPrev, vDirPost );

	if ( flLength <= m_hTargetEntity->WorldAlignMaxs().x * m_hTargetEntity->WorldAlignMaxs().x  || flDot < 0.0f )
	{
		bool bRemove = true;

		if( m_hOnContact )
		{
			ScriptVariant_t varThinkRetVal;
			m_ScriptScope.Call( m_hOnContact, &varThinkRetVal, ToHScript( m_hTargetEntity.Get() ) );

			bRemove = varThinkRetVal;
		}

		if ( bRemove )
		{
			UTIL_Remove( this );
		}
	}
}

void CDOTA_Projectile_Follow::CreateEffectPosition( const char *pEffect, Vector vOrigin )
{
	m_pRecord = GetAttackRecordsManager()->AddNewAttackRecord();

	if ( m_pRecord )
	{
		m_pRecord->m_hSource = GetOwnerEntity();
		m_pRecord->m_hTarget = m_hTargetEntity;
		m_pRecord->m_iFailType = DOTA_ATTACK_RECORD_FAIL_NO;
		m_pRecord->CreateRangedProjectile( MAKE_STRING( pEffect ), m_flMoveSpeed, vOrigin );
	}
}


void CDOTA_Projectile_Follow::CreateEffectEntity( const char *pEffect, HSCRIPT hEnt )
{
	m_pRecord = GetAttackRecordsManager()->AddNewAttackRecord();

	if ( m_pRecord )
	{
		m_pRecord->m_hSource = ToEnt( hEnt );
		m_pRecord->m_hTarget = m_hTargetEntity;
		m_pRecord->m_iFailType = DOTA_ATTACK_RECORD_FAIL_NO;
		m_pRecord->CreateRangedProjectile( MAKE_STRING( pEffect ), m_flMoveSpeed );
	}
}

CDOTA_Projectile_Follow::~CDOTA_Projectile_Follow()
{
	if ( m_pRecord )
	{
		GetAttackRecordsManager()->RemoveRecord( m_pRecord );
	}
}