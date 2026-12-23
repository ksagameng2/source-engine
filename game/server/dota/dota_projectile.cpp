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
#include "props.h"
#include "eventqueue.h"

LINK_ENTITY_TO_CLASS( ent_dota_projectile, CDOTA_Projectile );
LINK_ENTITY_TO_CLASS( ent_dota_projectile_model, CDOTA_ProjectileModel );


HSCRIPT Projectile_Create( const char *pScriptName )
{
	CDOTA_Projectile *pProjectile = static_cast< CDOTA_Projectile * >( CreateEntityByName( "ent_dota_projectile" ) );

	if ( pProjectile )
	{
		pProjectile->m_iszVScripts = AllocPooledString( pScriptName );
		DispatchSpawn( pProjectile );
	}

	return ToHScript( pProjectile );
}

BEGIN_ENT_SCRIPTDESC( CDOTA_Projectile, CBaseEntity, "Root class of all dota projectiles" )
	DEFINE_SCRIPTFUNC( SetTargetLocation, "" )
	DEFINE_SCRIPTFUNC( SetTargetEntity, "" )
	DEFINE_SCRIPTFUNC( SetEffectName, "" )
	DEFINE_SCRIPTFUNC( SetMoveSpeed, "" )
	DEFINE_SCRIPTFUNC( SetCallback, "" )
	DEFINE_SCRIPTFUNC( SetBounds, "" )
	DEFINE_SCRIPTFUNC( SetWidth, "" )
	DEFINE_SCRIPTFUNC( SetLength, "" )
	DEFINE_SCRIPTFUNC( EnableDebug, "" )
	DEFINE_SCRIPTFUNC( SetLifeTime, "" )
	DEFINE_SCRIPTFUNC( GetCaster, "" )
	DEFINE_SCRIPTFUNC( SetAbility, "" )
	DEFINE_SCRIPTFUNC( GetAbility, "" )
	DEFINE_SCRIPTFUNC( GetLifeTime, "" )
	DEFINE_SCRIPTFUNC( SetProjectileModel, "" )
	DEFINE_SCRIPTFUNC( SetTouchFilter, "" )
END_SCRIPTDESC();

CDOTA_Projectile::CDOTA_Projectile()
{
	m_flLifeTime = 0.0f;
}

CDOTA_Projectile::~CDOTA_Projectile()
{
	if ( m_hOnContact )
	{
		m_ScriptScope.ReleaseFunction( m_hOnContact );
	}

	if ( m_hOnThink )
	{
		m_ScriptScope.ReleaseFunction( m_hOnThink );
	}

	if ( m_hOnLifetimeExpired )
	{
		m_ScriptScope.ReleaseFunction( m_hOnLifetimeExpired );
	}

	if ( m_hOnDestroy )
	{
		m_ScriptScope.ReleaseFunction( m_hOnDestroy );
	}
}

HSCRIPT CDOTA_Projectile::GetCaster( void )
{
	return ToHScript( GetOwnerEntity() );
}

HSCRIPT CDOTA_Projectile::GetAbility( void )
{
	return ToHScript( m_hAbility.Get() );
}

void CDOTA_Projectile::SetAbility( HSCRIPT hsAbility )
{
	m_hAbility = ToEnt( hsAbility );
}

void CDOTA_Projectile::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

	SetMoveType( MOVETYPE_CUSTOM );

	m_bDebugSize = false;

	SetThinkFunction();

	ScriptVariant_t varThinkRetVal;
	CallScriptFunction( "OnSpawn", &varThinkRetVal );

	m_hOnContact = m_ScriptScope.LookupFunction( "OnContact" );
	m_hOnThink = m_ScriptScope.LookupFunction( "OnThink" );
	m_hOnLifetimeExpired = m_ScriptScope.LookupFunction( "OnLifetimeExpired" );
	m_hOnDestroy = m_ScriptScope.LookupFunction( "OnDestroy" );
	m_iTouchFilter = 0;

	SetBounds( Vector( 0, 0, -64 ), Vector( 0, 0, 64 ) );
}

void CDOTA_Projectile::SetWidth( float iWide )
{
	Vector vMins = WorldAlignMins();
	Vector vMaxs = WorldAlignMaxs();
	
	vMins.y = -iWide/2;
	vMaxs.y = iWide/2;

	SetBounds( vMins, vMaxs );
}

void CDOTA_Projectile::SetLength( float iLength )
{
	Vector vMins = WorldAlignMins();
	Vector vMaxs = WorldAlignMaxs();

	vMins.x = -iLength/2;
	vMaxs.x = iLength/2;

	SetBounds( vMins, vMaxs );
}

void CDOTA_Projectile::Precache( void )
{
	BaseClass::Precache();
}

void CDOTA_Projectile::SetProjectileModel( const char *pszModel )
{
	CDynamicProp *pProjectileModel = ( CDynamicProp * )CreateEntityByName( "prop_dynamic" );

	if ( pProjectileModel )
	{
		pProjectileModel->SetAbsOrigin( GetAbsOrigin() );

		Vector vVel = GetAbsVelocity();
		VectorNormalize( vVel );

		QAngle angles;
		VectorAngles( vVel, angles );

		pProjectileModel->SetAbsAngles( angles );
		
		pProjectileModel->SetParent( this );
		pProjectileModel->SetLocalOrigin( vec3_origin );
		pProjectileModel->SetModel( pszModel );
		pProjectileModel->m_iszDefaultAnim = AllocPooledString( "ACT_IDLE" );
		
		DispatchSpawn( pProjectileModel );

		m_hModel = pProjectileModel;
	}
}

void CDOTA_Projectile::SetBounds( Vector vMins, Vector vMaxs )
{
	VPhysicsInitShadow( false, false );

	SetSolid( SOLID_NONE );
	SetSolidFlags( FSOLID_NOT_SOLID );
//	AddSolidFlags( FSOLID_FORCE_WORLD_ALIGNED );
//	AddSpawnFlags( SF_TRIGGER_ALLOW_CLIENTS|SF_TRIGGER_ALLOW_NPCS );

	UTIL_SetSize( this, vMins, vMaxs );
}

class CProjectileCollideList : public IEntityEnumerator
{
public:
	CProjectileCollideList( Ray_t *pRay, CBaseEntity* pIgnoreEntity, int nContentsMask ) : 
	  m_Entities( 0, 64 ), m_pIgnoreEntity( pIgnoreEntity ),
		  m_nContentsMask( nContentsMask ), m_pRay(pRay) {}

	  virtual bool EnumEntity( IHandleEntity *pHandleEntity )
	  {
		  // Don't bother with the ignore entity.
		  if ( pHandleEntity == m_pIgnoreEntity )
			  return true;

		  Assert( pHandleEntity );
		  if ( !pHandleEntity )
			  return true;

		  CBaseEntity *pEntity = gEntList.GetBaseEntity( pHandleEntity->GetRefEHandle() );

		  Assert( pEntity );
		  if ( !pEntity )
			  return true;

		  m_Entities.AddToTail( pEntity );

		  return true;
	  }

	  CUtlVector<CBaseEntity*>	m_Entities;

private:
	CBaseEntity	*m_pIgnoreEntity;
	int						m_nContentsMask;
	Ray_t					*m_pRay;
};

void CDOTA_Projectile::PerformCustomPhysics( Vector *pNewPosition, Vector *pNewVelocity, QAngle *pNewAngles, QAngle *pNewAngVelocity )
{
	Vector vNorm = GetAbsVelocity();
	VectorNormalize( vNorm );
	QAngle angles;
	VectorAngles( vNorm, angles );
	SetAbsAngles( angles );

	Vector vNewPosition = GetAbsOrigin() + GetAbsVelocity() * gpGlobals->frametime;

	Vector vMax = WorldAlignMaxs();
	Vector vMins = WorldAlignMins();

	Ray_t ray;
	ray.Init( GetAbsOrigin(), vNewPosition, vMins , vMax );

	CProjectileCollideList enumerator( &ray, this, MASK_SHOT );
	enginetrace->EnumerateEntities( ray, false, &enumerator );

	for( int iEntity = enumerator.m_Entities.Count(); --iEntity >= 0; )
	{
		StartTouch( enumerator.m_Entities[iEntity] );
	}

	if ( m_bDebugSize )
	{
		NDebugOverlay::BoxAngles( vNewPosition, vMins, vMax, GetAbsAngles(), 255, 0, 0, 255, 0.1 );
	}
		
	trace_t tr;
	UTIL_TraceHull( WorldSpaceCenter() + Vector( 0, 0, WorldAlignMaxs().z * 2 ), WorldSpaceCenter() + Vector( 0, 0, -5000 ), WorldAlignMins(), WorldAlignMaxs(), MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );
	//UTIL_TraceLine( WorldSpaceCenter() + Vector( 0, 0, WorldAlignMaxs().z ), WorldSpaceCenter() + Vector( 0, 0, -5000 ), MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );

	vNewPosition.z = tr.endpos.z - WorldAlignMaxs().z;

	SetAbsOrigin( vNewPosition );

	UpdatePhysicsShadowToCurrentPosition(gpGlobals->frametime);
	PhysicsTouchTriggers();

	*pNewPosition = GetAbsOrigin();
	*pNewVelocity = GetAbsVelocity();
}

void CDOTA_Projectile::StartTouch( CBaseEntity *pOther )
{
	if ( pOther->IsWorld() == false )
	{
		if ( pOther->MyNextBotPointer() )
		{
			if ( DoesEntityPassFilter( pOther, m_iTouchFilter, GetTeamNumber() ) == false )
				return;
		}

		if( m_hOnContact )
		{
			ScriptVariant_t varThinkRetVal;
			m_ScriptScope.Call( m_hOnContact, &varThinkRetVal, ToHScript( pOther ) );
		}
	}

	BaseClass::StartTouch( pOther );
}

int CDOTA_Projectile::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_ALWAYS );
}

void CDOTA_Projectile::SetThinkFunction( void )
{
	SetNextThink( gpGlobals->curtime );
	SetThink( &CDOTA_Projectile::Think );
}

void CDOTA_Projectile::Think( void )
{
	Assert( m_iTouchFilter !=0 );
	if ( m_iTouchFilter==0 )
		Warning("PROJECTILE: Touch filter undefined\n");

	if ( IsMarkedForDeletion() )
		return;

	if( m_hOnThink )
	{
		ScriptVariant_t varThinkRetVal;
		m_ScriptScope.Call( m_hOnThink, &varThinkRetVal );
	}

	if ( GetLifeTime() > 0.0f && gpGlobals->curtime >= GetLifeTime() )
	{
		ScriptVariant_t varThinkRetVal;
		m_ScriptScope.Call( m_hOnLifetimeExpired, &varThinkRetVal );

		UTIL_Remove( this );
		return;
	}

	SetNextThink( gpGlobals->curtime );
}

void CDOTA_Projectile::UpdateOnRemove( void )
{
	if( m_hModel )
	{
		CDynamicProp *pProp = dynamic_cast<CDynamicProp*>(m_hModel.Get());

		if( pProp )
		{
			pProp->SetParent( NULL );

			variant_t variant;
			pProp->PropSetSequence( pProp->SelectWeightedSequence( ACT_DIESIMPLE ) );
			
			g_EventQueue.AddEvent( pProp, "Kill", variant, pProp->SequenceDuration() + 0.1, pProp, pProp );
		}
	}

	if( m_hOnDestroy )
	{
		ScriptVariant_t varThinkRetVal;
		m_ScriptScope.Call( m_hOnDestroy, &varThinkRetVal );

		SetNextThink( gpGlobals->curtime );
	}

	BaseClass::UpdateOnRemove();
}

void CDOTA_Projectile::SetEffectName( const char *pszName )
{
	m_iszEffectName = MAKE_STRING( pszName );

	if ( m_iszEffectName != NULL_STRING )
	{
		DispatchParticleEffect( STRING( m_iszEffectName ), PATTACH_ABSORIGIN_FOLLOW, this );
	}
}