//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
//#include "smoke_trail.h"
#include "basecombatweapon_shared.h"
#if !defined( CLIENT_DLL )
#include "asw_marine.h"
#include "asw_player.h"
#else
#include "c_te_effect_dispatch.h"
#include "c_asw_marine.h"
#include "c_asw_player.h"
#include "c_tracer.h"
#include "hud.h"
#include "view.h"
#include "c_te_effect_dispatch.h"
#include "engine/IVDebugOverlay.h"
#endif
#include "particle_parse.h"
#include "asw_plasmaprojectile.h"
#include "IEffects.h"
#include "engine/IEngineSound.h"
#include "worldsize.h"
#include "asw_gamerules.h"
#include "ammodef.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define PLASMA_LIFETIME				2.0

// Time intervals at which we should simulate plasma projectiles
#define PLASMA_SIM_DELTA			0.01
#define PLASMA_VELOCITY_SQR			(PLASMA_VELOCITY*PLASMA_VELOCITY)

#if defined( CLIENT_DLL )
	ConVar	shot_width( "shot_width","8", 0, "Shot" );
	ConVar	shot_length( "shot_length","140", 0, "Shot" );
	ConVar	shot_head_size( "shot_head_size","6", 0, "Shot" );
#endif

#if !defined( CLIENT_DLL )
//-----------------------------------------------------------------------------
// Purpose: PLASMA PROJECTILE
//-----------------------------------------------------------------------------
BEGIN_DATADESC( CBasePlasmaProjectile )

	DEFINE_FIELD( m_flDamage, FIELD_FLOAT ),

	// Function Pointers
	DEFINE_ENTITYFUNC( MissileTouch ),

END_DATADESC()
#endif

BEGIN_NETWORK_TABLE_NOBASE( CPlasmaProjectileShared, DT_PlasmaProjectileShared )
#if !defined( CLIENT_DLL )
	// These are parameters that are used to generate the entire motion
	SendPropVector(SENDINFO(m_vecSpawnPosition), 0, SPROP_NOSCALE), //SPROP_COORD),
	SendPropVector(SENDINFO(m_vTracerDir), 0, SPROP_NOSCALE), //SPROP_NORMAL),
	SendPropTime(SENDINFO(m_flSpawnTime)),
	SendPropTime(SENDINFO(m_flDeathTime)),
	SendPropFloat(SENDINFO(m_flSpawnSpeed), 0, SPROP_NOSCALE),
#else
	RecvPropVector(RECVINFO(m_vecSpawnPosition)),
	RecvPropVector(RECVINFO(m_vTracerDir)),
	RecvPropTime(RECVINFO(m_flSpawnTime)),
	RecvPropTime(RECVINFO(m_flDeathTime)),
	RecvPropFloat(RECVINFO(m_flSpawnSpeed)),
#endif
END_NETWORK_TABLE()

#if defined( CLIENT_DLL )
BEGIN_PREDICTION_DATA_NO_BASE( CPlasmaProjectileShared )

	DEFINE_PRED_FIELD_TOL( m_vecSpawnPosition, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 0.125f ),
	DEFINE_PRED_FIELD_TOL( m_vTracerDir, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 0.01f ),
	DEFINE_PRED_FIELD( m_flSpawnTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flDeathTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flSpawnSpeed, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),

END_PREDICTION_DATA()


BEGIN_PREDICTION_DATA_NO_BASE( PositionHistory_t )

	DEFINE_FIELD( m_Position, FIELD_VECTOR ),
	DEFINE_FIELD( m_Time, FIELD_FLOAT ),

END_PREDICTION_DATA()
#endif

IMPLEMENT_NETWORKCLASS_ALIASED( BasePlasmaProjectile, DT_BasePlasmaProjectile)

BEGIN_NETWORK_TABLE( CBasePlasmaProjectile, DT_BasePlasmaProjectile )
#if !defined( CLIENT_DLL )
	SendPropDataTable(SENDINFO_DT(m_Shared), &REFERENCE_SEND_TABLE(DT_PlasmaProjectileShared)),

	SendPropExclude( "DT_BaseEntity", "m_vecVelocity" ),
	SendPropExclude( "DT_BaseEntity", "m_vecAbsOrigin" ),

	//SendPropVector(SENDINFO(m_vecGunOriginOffset), 0, SPROP_COORD),
	SendPropBool( SENDINFO( m_bDetonated ) ), 

#else
	RecvPropDataTable(RECVINFO_DT(m_Shared), 0, &REFERENCE_RECV_TABLE(DT_PlasmaProjectileShared)),

	//RecvPropVector(RECVINFO(m_vecGunOriginOffset)),
	RecvPropBool( RECVINFO( m_bDetonated ) ), 
#endif
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( base_plasmaprojectile, CBasePlasmaProjectile );
PRECACHE_REGISTER(base_plasmaprojectile);

#if defined( CLIENT_DLL )
BEGIN_PREDICTION_DATA( CBasePlasmaProjectile )

	DEFINE_PRED_TYPEDESCRIPTION( m_Shared, CPlasmaProjectileShared ),

	DEFINE_PRED_FIELD( m_vecAbsOrigin, FIELD_VECTOR, FTYPEDESC_PRIVATE | FTYPEDESC_OVERRIDE ),
	DEFINE_PRED_FIELD( m_vecVelocity, FIELD_VECTOR, FTYPEDESC_PRIVATE | FTYPEDESC_OVERRIDE ),

	DEFINE_FIELD( m_flMaxRange, FIELD_FLOAT ),

	// Predicted, but not in networking stream
	DEFINE_PRED_TYPEDESCRIPTION( m_pPreviousPositions[0], PositionHistory_t ), 
	DEFINE_PRED_TYPEDESCRIPTION( m_pPreviousPositions[1], PositionHistory_t ), 
	DEFINE_PRED_TYPEDESCRIPTION( m_pPreviousPositions[2], PositionHistory_t ), 
	DEFINE_PRED_TYPEDESCRIPTION( m_pPreviousPositions[3], PositionHistory_t ), 
	DEFINE_PRED_TYPEDESCRIPTION( m_pPreviousPositions[4], PositionHistory_t ),
	DEFINE_PRED_FIELD( m_bDetonated, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),

END_PREDICTION_DATA()
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBasePlasmaProjectile::CBasePlasmaProjectile()
{
	Msg( "%s:%f Projectile created\n", IsServerDll() ? "S" : "C", gpGlobals->curtime );
#if defined( CLIENT_DLL )
	m_pHeadParticle = NULL;
	m_pTrailParticle = NULL;
	m_pParticleMgr = NULL;
#endif

	SetPredictionEligible( true );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBasePlasmaProjectile::~CBasePlasmaProjectile()
{	
#if defined( CLIENT_DLL )
	if( m_pParticleMgr )
	{
		m_pParticleMgr->RemoveEffect( &m_ParticleEffect );
	}
	Msg( "%s:%f %d Projectile destroyed GetPredictable()=%d IsClientCreated()=%d m_bDetonated=%d\n", IsServerDll() ? "S" : "C", gpGlobals->curtime, this, GetPredictable(), IsClientCreated(), m_bDetonated.Get() );
#else
	Msg( "%s:%f %d Projectile destroyed\n", IsServerDll() ? "S" : "C", gpGlobals->curtime, this );
#endif
}

void CBasePlasmaProjectile::UpdateOnRemove()
{
#if defined( CLIENT_DLL )
	if ( IsPlayerSimulated() )
	{
		UnsetPlayerSimulated();
	}
#endif
	// jms: temp
	//Msg( "%s:%f CBasePlasmaProjectile::UpdateOnRemove %d:%s addr=%d\n", IsServerDll() ? "S" : "C", gpGlobals->curtime, entindex(), GetClassname(), this );
	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::Precache( void )
{
	SetCollisionGroup( ASW_COLLISION_GROUP_GRENADES );

	PrecacheScriptSound( "BasePlasmaProjectile.ShieldBlock" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::Spawn( void )
{
	Precache();

	SetSolid( SOLID_BBOX );
	SetSize( vec3_origin, vec3_origin );
	SetCollisionGroup( ASW_COLLISION_GROUP_GRENADES );
	SetTouch( &CBasePlasmaProjectile::MissileTouch );
	m_DamageType = DMG_ENERGYBEAM;
	SetMoveType( MOVETYPE_CUSTOM );
	m_flDamage = 0;
	// SetMaxRange( 0 );
	SetExplosive( 0 );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::Activate( void )
{
	BaseClass::Activate();

#if defined( CLIENT_DLL )
	if ( IsClientCreated() && !m_pParticleMgr )
	{
		Start(ParticleMgr(), NULL);
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::SetDamage( float flDamage )
{
	m_flDamage = flDamage;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CBasePlasmaProjectile::GetDamage( void )
{
	return m_flDamage;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::SetMaxRange( float flRange )
{
	m_flMaxRange = flRange;

	// If we have a max range, calculate death time based upon velocity
	if ( m_flMaxRange )
	{
		float flSpeed = GetAbsVelocity().Length();
		Assert( flSpeed );
		m_Shared.SetDeathTime( m_Shared.GetSpawnTime() + (flRange / flSpeed) );
	}
	else
	{
		m_Shared.SetDeathTime( m_Shared.GetSpawnTime() + PLASMA_LIFETIME );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set the radius of the explosion created when this shot impacts
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::SetExplosive( float flRadius )
{
	m_flExplosiveRadius = flRadius;
}

ConVar asw_plasma_debug_server( "asw_plasma_debug_server", "0", FCVAR_REPLICATED, "Debug plasma projectile position" );
ConVar asw_plasma_debug_client( "asw_plasma_debug_client", "0", FCVAR_REPLICATED, "Debug plasma projectile position" );

#if PREDICTION_ERROR_CHECK_LEVEL > 0
extern void DiffPrint( bool bServer, int nCommandNumber, char const *fmt, ... );
void CBasePlasmaProjectile::DiffPrint(  char const *fmt, ... )
{
	if ( entindex() == -1 )
		return;

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( GetOwnerEntity() );
	if ( !pMarine )
		return;

	CASW_Player *pPlayer = pMarine->GetCommander();
	if ( !pPlayer )
		return;

	va_list		argptr;
	char		string[1024];
	va_start (argptr,fmt);
	Q_vsnprintf(string, sizeof( string ), fmt,argptr);
	va_end (argptr);

	::DiffPrint( CBaseEntity::IsServer(), pPlayer->CurrentCommandNumber(), "%s", string );
}
#else
void CBasePlasmaProjectile::DiffPrint(char const *fmt, ...)
{
	// nothing
}
#endif

//-----------------------------------------------------------------------------
// Perform custom physics on this dude (when we're in ballistic mode)
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::PerformCustomPhysics( Vector *pNewPosition, Vector *pNewVelocity, QAngle *pNewAngles, QAngle *pNewAngVelocity )
{
	if ( m_bDetonated )
		return;

	DiffPrint( "PerformCustomPhysics ");
#ifdef CLIENT_DLL
	RecalculatePositions( pNewPosition, pNewVelocity, pNewAngles, pNewAngVelocity );	
	if ( asw_plasma_debug_client.GetBool() && entindex() != -1 )
	{
		debugoverlay->AddLineOverlay( *pNewPosition, *pNewPosition + Vector( 0, 0, 30 ), 255, 0, 0, true, 1.0f );
		Msg( "C: Pos=%f %f %f  Vel =%f %f %f\n", VectorExpand( *pNewPosition ), VectorExpand( *pNewVelocity ) );
	}
#else
	RecalculatePositions( pNewPosition, pNewVelocity, pNewAngles, pNewAngVelocity );		

	if ( asw_plasma_debug_server.GetBool() && entindex() != -1 )
	{
		NDebugOverlay::Line( *pNewPosition, *pNewPosition + Vector( 0, 0, 30 ), 0, 0, 255, true, 1.0f );
		Msg( "S: Pos=%f %f %f  Vel =%f %f %f\n", VectorExpand( *pNewPosition ), VectorExpand( *pNewVelocity ) );
	}
#endif
	DiffPrint( "PerformCustomPhysics end Pos=%.2f %.2f %.2f  Vel =%.2f %.2f %.2f\n", VectorExpand( *pNewPosition ), VectorExpand( *pNewVelocity ) );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pOther - 
//			tr - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CBasePlasmaProjectile::ProjectileHitShield( CBaseEntity *pOther, trace_t& tr )
{
	if ( !pOther )
		return false;

	if ( !pOther->IsPlayer() )
		return false;
#if !defined( CLIENT_DLL )
	//CASW_Marine* pPlayer = static_cast<CASW_Marine*>(pOther);
	//float flDamage = GetDamage();
	//if ( !pPlayer->IsHittingShield( GetAbsVelocity(), &flDamage ) )
		//return false;
#else
	return false;
#endif

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pOther - 
//			tr - 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::HandleShieldImpact( CBaseEntity *pOther, trace_t& tr )
{
	// Block
	EmitSound( "BasePlasmaProjectile.ShieldBlock" );

	// Remove the particle, and make a particle shower
	//g_pEffects->EnergySplash( tr.endpos, tr.plane.normal, ( m_flExplosiveRadius != 0 ) );

	UTIL_Remove( this );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::MissileTouch( CBaseEntity *pOther )
{
	Assert( pOther );
	if ( !pOther->IsSolid() )
		return;

	// Create a plasma effect
	trace_t	tr;
	Vector velDir = GetAbsVelocity();
	VectorNormalize( velDir );
	Vector vecSpot = GetLocalOrigin() - velDir * 32;

	// First, just clip to the box
	Ray_t ray;
	ray.Init( vecSpot, vecSpot + velDir * 64 );
	enginetrace->ClipRayToEntity( ray, MASK_SHOT, pOther, &tr );

	// Create the appropriate impact
	//bool bHurtTarget = ( pOther->m_takedamage != DAMAGE_NO );
	UTIL_ImpactTrace( &tr, DMG_ENERGYBEAM );
	QAngle angFacing;
	VectorAngles( tr.plane.normal, angFacing );
	//DispatchParticleEffect( "muzzleflash_grenadelauncher_main", tr.endpos, tr.endpos, angFacing );
	//WeaponImpact( &tr, velDir, bHurtTarget, pOther, GetDamageType() );

	//Msg( "%s:%f tick count %d MissileTouch\n", IsServerDll() ? "S" : "C", gpGlobals->curtime, gpGlobals->tickcount );
	DiffPrint( "MissileTouch diff" );

#if !defined( CLIENT_DLL )
	CBaseEntity *pOwner = m_hOwner;

	// Do damage (unless I'm explosive, in which case I'll do damage later)
	if ( m_flDamage && !m_flExplosiveRadius )
	{
		ClearMultiDamage();
		// Assume it's a projectile, so use its velocity instead
		Vector vecDamageOrigin = GetAbsVelocity();
		VectorNormalize( vecDamageOrigin );
		vecDamageOrigin = GetAbsOrigin() - (vecDamageOrigin * 32);
		CTakeDamageInfo info( this, pOwner, m_flDamage, m_DamageType );
		CalculateBulletDamageForce( &info, GetAmmoDef()->Index("ASW_RG"), GetAbsVelocity(), vecDamageOrigin );
		pOther->DispatchTraceAttack( info, velDir, &tr );
		ApplyMultiDamage();
	}

	if ( asw_plasma_debug_server.GetBool() )
		NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + Vector( 0, 0, 30), 255, 255, 0, true, 5.0 );
#endif

	Detonate();
}

//-----------------------------------------------------------------------------
// Purpose: Plasma projectiles return their owner as their scorer
//-----------------------------------------------------------------------------
CBasePlayer *CBasePlasmaProjectile::GetScorer( void )
{
	return ToBasePlayer( m_hOwner );
}

//-----------------------------------------------------------------------------
// Purpose: Explode and die
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::Detonate( void )
{
	m_bDetonated = true;

#if !defined( CLIENT_DLL )
	// Should I explode?
	if ( m_flExplosiveRadius )
	{
		RadiusDamage( CTakeDamageInfo( this, GetOwnerEntity(), m_flDamage, m_DamageType | DMG_BLAST ), GetAbsOrigin(), m_flExplosiveRadius, CLASS_NONE, NULL );
	}
	UTIL_Remove( this );
#else
	if ( entindex() == -1 )
	{
		AddEFlags( EFL_KILLME );
		AddSolidFlags( FSOLID_NOT_SOLID );
		SetMoveType( MOVETYPE_NONE );
		AddToEntityList( ENTITY_LIST_DELETE );
	}
	else
	{
		Msg( "Setting projectile dormant\n" );
		SetDormant( true );
		AddEFlags( EFL_KILLME );
		AddEffects( EF_NODRAW );
		AddSolidFlags( FSOLID_NOT_SOLID );
		SetMoveType( MOVETYPE_NONE );\
		CheckInitPredictable( "StopPredicting" );
	}
#endif	
}

void CBasePlasmaProjectile::PhysicsSimulate( void )
{
	//DiffPrint( "PhysicsSimulate MoveType=%d already simulated this frame=%d GetFlags()=%d", GetMoveType(), (m_nSimulationTick == gpGlobals->tickcount), GetFlags() );
	DiffPrint( "PhysicsSimulate MoveType=%d GetFlags()=%d entindex=%d", GetMoveType(), GetFlags(), entindex() );
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( GetOwnerEntity() );
	CASW_Player *pPlayer = pMarine ? pMarine->GetCommander() : NULL;
	DiffPrint( "Player command number = %d curtime=%.4f", pPlayer ? pPlayer->CurrentCommandNumber() : 0, gpGlobals->curtime );
	BaseClass::PhysicsSimulate();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::RecalculatePositions( Vector *pNewPosition, Vector *pNewVelocity, QAngle *pNewAngles, QAngle *pNewAngVelocity )
{
	float flSimTime;

#ifdef CLIENT_DLL
	// Recalculate all points?	
	//if ( !m_pPreviousPositions[0].m_Time )
	//{
		//flSimTime = m_Shared.GetSpawnTime();
	//}
	//else
	//{
		flSimTime = gpGlobals->curtime;
	//}

	if ( flSimTime < m_Shared.GetSpawnTime() )
	{
		flSimTime = m_Shared.GetSpawnTime();
	}
#else#
	flSimTime = gpGlobals->curtime;
#endif
	DiffPrint( "RecalculatePositions flSimTime = %.4f", flSimTime );
	DiffPrint( "	GetSpawnTime=%.4f GetDeathTime=%.4f TracerDir=%.2f %.2f %.2f",
		m_Shared.GetSpawnTime(), m_Shared.GetDeathTime(), VectorExpand( m_Shared.TracerDir() ) );
	DiffPrint( "SpawnSpeed=%.4f SpawnPos=%.2f %.2f %.2f",
		m_Shared.GetSpawnSpeed(),
		VectorExpand( m_Shared.GetSpawnPosition() ) );
	

#ifdef CLIENT_DLL
	// Simulate the points
	for ( int i = 0; i < MAX_HISTORY; i++ )
	{
		if ( flSimTime < m_Shared.GetSpawnTime() )
		{
			flSimTime = m_Shared.GetSpawnTime();
		}

		Vector vecVelocity, vNewOrigin;
		QAngle vecAngles, vecAngularVelocity;
		// Only fill out the data with the most recent sim
		if ( i == 0 )
		{
			m_Shared.ComputePosition( flSimTime, &vNewOrigin, &vecVelocity, pNewAngles, pNewAngVelocity );
			*pNewPosition = vNewOrigin;
			*pNewVelocity =vecVelocity;
		}
		else
		{
			m_Shared.ComputePosition( flSimTime, &vNewOrigin, &vecVelocity, &vecAngles, &vecAngularVelocity );
		}
		AddPositionToHistory( vNewOrigin, flSimTime );

		// As we slow down, simulate slower
		float flSpeed = vecVelocity.LengthSqr();
		if ( flSpeed )
		{
			//flSimTime -= PLASMA_SIM_DELTA * (PLASMA_VELOCITY_SQR / flSpeed);
			flSimTime -= PLASMA_SIM_DELTA;
		}
		else
		{
			flSimTime -= PLASMA_SIM_DELTA;
		}
	}
#else
	// Simulate next position
	m_Shared.ComputePosition( flSimTime, pNewPosition, pNewVelocity, pNewAngles, pNewAngVelocity );
#endif
}

#if defined( CLIENT_DLL )

C_BasePlayer *CBasePlasmaProjectile::GetPredictionOwner()
{
	C_ASW_Marine *pMarine = dynamic_cast<C_ASW_Marine*>( GetOwnerEntity() );
	return pMarine ? pMarine->GetCommander() : NULL;
}

//-----------------------------------------------------------------------------
// Add the position to the history 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::AddPositionToHistory( const Vector& org, float flSimTime )
{
	// Store the particle position history
	// Push the others down the stack
	for ( int i = MAX_HISTORY-1; i >= 1; i-- )
	{
		m_pPreviousPositions[i].m_Position = m_pPreviousPositions[i-1].m_Position;
		m_pPreviousPositions[i].m_Time = m_pPreviousPositions[i-1].m_Time;
	}

	m_pPreviousPositions[0].m_Position = org;
	m_pPreviousPositions[0].m_Time = flSimTime;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : org - 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::ResetPositionHistories( const Vector& org )
{
	for ( int i = 0; i < MAX_HISTORY; i++ )
	{
		m_pPreviousPositions[ i ].m_Position = org; //; - (m_Shared.TracerDir() * 48 * i);;
		m_pPreviousPositions[ i ].m_Time = gpGlobals->curtime;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::OnDataChanged(DataUpdateType_t updateType)
{
	BaseClass::OnDataChanged(updateType);

	if ( updateType != DATA_UPDATE_CREATED )
		return;

	if ( !m_pParticleMgr )
	{
		Start(ParticleMgr(), NULL);
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::ClientThink( void )
{
	BaseClass::ClientThink();

  	// Don't mess with origin if it's being forward simulated on the client
  	if ( GetPredictable() || IsClientCreated() || m_bDetonated )
  		return;

  	Assert( !GetMoveParent() );

	Vector pNewPosition, pNewVelocity;
	QAngle pNewAngles, pNewAngVelocity;
	RecalculatePositions( &pNewPosition, &pNewVelocity, &pNewAngles, &pNewAngVelocity );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : isbeingremoved - 
//			*predicted - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CBasePlasmaProjectile::OnPredictedEntityRemove( bool isbeingremoved, C_BaseEntity *predicted )
{
	BaseClass::OnPredictedEntityRemove( isbeingremoved, predicted );

	CBasePlasmaProjectile *bpp = dynamic_cast< CBasePlasmaProjectile * >( predicted );
	if ( !bpp )
	{
		// Hrm, we didn't link up to correct type!!!
		Assert( 0 );
		// Delete right away since it's fucked up
		return true;
	}

	memcpy( m_pPreviousPositions, bpp->m_pPreviousPositions, sizeof( m_pPreviousPositions ) );

	m_vecGunOriginOffset = bpp->m_vecGunOriginOffset;

	// Don't delete right away
	return isbeingremoved;//true; // isbeingremoved;
}

#define REMAP_BLEND_TIME		0.5f

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : slot - 
//			curtime - 
//			outpos - 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::RemapPosition( Vector &vecStart, float curtime, Vector& outpos )
{
	outpos = vecStart;
	if ( curtime > m_Shared.GetSpawnTime() + REMAP_BLEND_TIME )
		return;

	float frac = ( curtime - m_Shared.GetSpawnTime() ) / REMAP_BLEND_TIME;
	frac = 1.0f - clamp( frac, 0.0f, 1.0f );

	Vector scaledOffset;
	VectorScale( m_vecGunOriginOffset, frac, scaledOffset );

	outpos += scaledOffset;
}

#define TIME_TILL_MAX_LENGTH	1.0

//-----------------------------------------------------------------------------
// Purpose: Update state + render
//-----------------------------------------------------------------------------
bool CBasePlasmaProjectile::SimulateAndRender(Particle *pInParticle, ParticleDraw *pDraw, float &sortKey)
{
	return true;
}

void CBasePlasmaProjectile::SimulateParticles( CParticleSimulateIterator *pIterator )
{
	if ( IsDormantPredictable() )
		return;

	if ( GetMoveType() == MOVETYPE_NONE )
		return;

	for ( Particle *pInParticle = pIterator->GetFirst(); pInParticle; pInParticle = pIterator->GetNext() )
	{
		// Update the particle position
		pInParticle->m_Pos = GetAbsOrigin();

		// Add our blended offset
		if ( gpGlobals->curtime < m_Shared.GetSpawnTime() + REMAP_BLEND_TIME )
		{
			float frac = ( gpGlobals->curtime - m_Shared.GetSpawnTime() ) / REMAP_BLEND_TIME;
			frac = 1.0f - clamp( frac, 0.0f, 1.0f );
			Vector scaledOffset;
			VectorScale( m_vecGunOriginOffset, frac, scaledOffset );
			pInParticle->m_Pos += scaledOffset;
		}

		float timeDelta = gpGlobals->frametime; //pDraw->GetTimeDelta();

		// Render the head particle
		if ( pInParticle == m_pHeadParticle )
		{
			SimpleParticle *pParticle = (SimpleParticle *) pInParticle;
			pParticle->m_flLifetime += timeDelta;
			continue;
		}

	}
}

void CBasePlasmaProjectile::RenderParticles( CParticleRenderIterator *pIterator )
{
	if ( IsDormantPredictable() )
		return;

	float sortKey = 0;
	for ( const Particle *pInParticle = pIterator->GetFirst(); pInParticle; pInParticle = pIterator->GetNext( sortKey ) )
	{
		ParticleDraw *pDraw = pIterator->GetParticleDraw();

		float timeDelta = gpGlobals->frametime; //pDraw->GetTimeDelta();

		// Render the head particle
		if ( pInParticle == m_pHeadParticle )
		{
			// Render
			Vector tPos, vecOrigin;
			RemapPosition( m_pPreviousPositions[MAX_HISTORY-1].m_Position, m_pPreviousPositions[MAX_HISTORY-1].m_Time, vecOrigin );

			TransformParticle( ParticleMgr()->GetModelView(), vecOrigin, tPos );
			sortKey = (int) tPos.z;

			SimpleParticle *pParticle = (SimpleParticle*) pInParticle;

			//Render it
			RenderParticle_ColorSizeAngle(
				pDraw,
				tPos,
				UpdateColor( pParticle, timeDelta ),
				UpdateAlpha( pParticle, timeDelta ) * GetAlphaDistanceFade( tPos, 16, 64 ),
				UpdateScale( pParticle, timeDelta ),
				UpdateRoll( pParticle, timeDelta ) );

			continue;
		}

		// Render the trail
		TrailParticle *pParticle = (TrailParticle *) pInParticle;
		pParticle->m_flLifetime += timeDelta;
		Vector vecScreenStart, vecScreenDelta;
		sortKey = pParticle->m_Pos.z;

		// NOTE: We need to do everything in screen space
		float flFragmentLength = (MAX_HISTORY > 1) ? 1.0 / (float)(MAX_HISTORY-1) : 1.0;

		for ( int i = 0; i < (MAX_HISTORY-1); i++ )
		{
			Vector vecWorldStart, vecWorldEnd, vecScreenEnd;
			float flStartV, flEndV;

			// Did we just appear?
			if ( m_pPreviousPositions[i].m_Time == 0 )
				continue;

			RemapPosition( m_pPreviousPositions[i+1].m_Position, m_pPreviousPositions[i+1].m_Time, vecWorldStart );
			RemapPosition( m_pPreviousPositions[i].m_Position, m_pPreviousPositions[i].m_Time, vecWorldEnd );

			// Texture wrapping
			flStartV = (flFragmentLength * (i+1));
			flEndV = (flFragmentLength * i);

			TransformParticle( ParticleMgr()->GetModelView(), vecWorldStart, vecScreenStart );
			TransformParticle( ParticleMgr()->GetModelView(), vecWorldEnd, vecScreenEnd );
			Vector vecScreenDelta = (vecScreenEnd - vecScreenStart);
			if ( vecScreenDelta == vec3_origin )
				continue;

			// See if we should fade
			float color[4];
			Color32ToFloat4( color, pParticle->m_color );
			Tracer_Draw( pDraw, vecScreenStart, vecScreenDelta, pParticle->m_flWidth, color, flStartV, flEndV );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::Start(CParticleMgr *pParticleMgr, IPrototypeArgAccess *pArgs)
{
	m_pParticleMgr = pParticleMgr;
	m_pParticleMgr->AddEffect( &m_ParticleEffect, this );

	PMaterialHandle	HeadMaterial, TrailMaterial;

	// Load the projectile material
	HeadMaterial = m_ParticleEffect.FindOrAddMaterial( "effects/bluespark" );
	TrailMaterial = m_ParticleEffect.FindOrAddMaterial( "effects/gunshiptracer" );
// 	HeadMaterial = m_ParticleEffect.FindOrAddMaterial( "effects/human_tracers/human_sparksprite_A1" );
// 	TrailMaterial = m_ParticleEffect.FindOrAddMaterial( "effects/human_tracers/human_sparktracer_A_" );

	// Create the head & trail
	m_pHeadParticle = (SimpleParticle *)m_ParticleEffect.AddParticle(sizeof(SimpleParticle), HeadMaterial );
	m_pTrailParticle = (TrailParticle *)m_ParticleEffect.AddParticle(sizeof(TrailParticle), TrailMaterial );
	if ( !m_pHeadParticle || !m_pTrailParticle )
		return;

	// 3rd person particles are larger
	bool bFirst = (GetSimulatingPlayer() == C_BasePlayer::GetLocalPlayer());

	m_pHeadParticle->m_Pos = GetRenderOrigin();
	m_pHeadParticle->m_uchColor[0] = 255;
	m_pHeadParticle->m_uchColor[1] = 255;
	m_pHeadParticle->m_uchColor[2] = 255;
	if ( bFirst )
	{
		m_pHeadParticle->m_uchStartSize = 6;
	}
	else
	{
		m_pHeadParticle->m_uchStartSize = shot_head_size.GetInt();
	}
	m_pHeadParticle->m_uchEndSize	= m_pHeadParticle->m_uchStartSize;
	m_pHeadParticle->m_uchStartAlpha = 255;
	m_pHeadParticle->m_uchEndAlpha = 255;
	m_pHeadParticle->m_flRoll = 0;
	m_pHeadParticle->m_flRollDelta = 10;
	m_pHeadParticle->m_iFlags = 0;

	m_pTrailParticle->m_flLifetime = 0;
	m_pTrailParticle->m_Pos = GetRenderOrigin();
	if ( bFirst )
	{
		m_pTrailParticle->m_flWidth = 25;
		m_pTrailParticle->m_flLength = 140;
	}
	else
	{
		m_pTrailParticle->m_flWidth = shot_width.GetFloat();
		m_pTrailParticle->m_flLength = shot_length.GetFloat();
	}
	Color32Init( m_pTrailParticle->m_color, 255, 255, 255, 255 );

	m_flNextSparkEffect = gpGlobals->curtime + RandomFloat( 0.05, 0.4 );
}

bool CBasePlasmaProjectile::ShouldPredict( void )
{
	if ( m_bDetonated )
		return false;

	if ( GetOwnerEntity() )
	{
		C_ASW_Marine *pMarine = dynamic_cast<C_ASW_Marine*>( GetOwnerEntity() );
		if ( pMarine && pMarine->GetCommander() == C_BasePlayer::GetLocalPlayer() )
			return true;
	}

	return BaseClass::ShouldPredict();
}
#endif

//-----------------------------------------------------------------------------
// Purpose: Setup this projectile's starting values
//-----------------------------------------------------------------------------
void CBasePlasmaProjectile::SetupProjectile( const Vector &vecOrigin, const Vector &vecForward, int damageType, CBaseEntity *pOwner )
{
	UTIL_SetOrigin( this, vecOrigin );

	QAngle angles;
	VectorAngles( vecForward, angles );
	SetLocalAngles( angles );

	SetOwnerEntity( pOwner );
	Spawn();

	float flMySpeed = PLASMA_VELOCITY;// + RandomFloat( -500, 500 );
	SetAbsVelocity( vecForward * flMySpeed );
	m_DamageType = damageType;
	m_Shared.Init( vecOrigin, vecForward, flMySpeed );
#ifdef CLIENT_DLL
	ResetPositionHistories( GetAbsOrigin() );
#endif
	m_Shared.SetSpawnTime( gpGlobals->curtime );
}

//-----------------------------------------------------------------------------
// Purpose: Create a missile
//-----------------------------------------------------------------------------
CBasePlasmaProjectile *CBasePlasmaProjectile::Create( const Vector &vecOrigin, const Vector &vecForward, int damageType, CBaseEntity *pOwner = NULL )
{
	CBasePlasmaProjectile *pMissile = (CBasePlasmaProjectile*)CreateEntityByName("base_plasmaprojectile");
	pMissile->SetupProjectile( vecOrigin, vecForward, damageType, pOwner );

	return pMissile;
}

CBasePlasmaProjectile *CBasePlasmaProjectile::CreatePredicted( const Vector &vecOrigin, const Vector &vecForward, const Vector& gunOffset, int damageType, CASW_Player *pCommander, CASW_Marine *pMarine )
{
	CBasePlasmaProjectile *pMissile = (CBasePlasmaProjectile*)CREATE_PREDICTED_ENTITY("base_plasmaprojectile");
	if ( pMissile )
	{
		pMissile->SetOwnerEntity( pMarine );
		pMissile->SetPlayerSimulated( pCommander );
		pMissile->SetupProjectile( vecOrigin, vecForward, damageType, pMarine );
		pMissile->m_vecGunOriginOffset = gunOffset;
	}

	return pMissile;
}

//===============================================================================================================
// Power Projectile
//===============================================================================================================
//-----------------------------------------------------------------------------
// Purpose: Create a power projectile
//-----------------------------------------------------------------------------
CPowerPlasmaProjectile *CPowerPlasmaProjectile::Create( const Vector &vecOrigin, const Vector &vecForward, int damageType, CBaseEntity *pOwner = NULL )
{
	CPowerPlasmaProjectile *pMissile = (CPowerPlasmaProjectile*)CreateEntityByName("powerplasmaprojectile");
	pMissile->SetupProjectile( vecOrigin, vecForward, damageType, pOwner );
	pMissile->SetPower( 1.0 );

	return pMissile;
}

CPowerPlasmaProjectile *CPowerPlasmaProjectile::CreatePredicted( const Vector &vecOrigin, const Vector &vecForward, const Vector& gunOffset, int damageType, CASW_Player *pCommander, CASW_Marine *pMarine )
{
	CPowerPlasmaProjectile *pMissile = (CPowerPlasmaProjectile*)CREATE_PREDICTED_ENTITY("powerplasmaprojectile");
	if ( pMissile )
	{
		pMissile->SetOwnerEntity( pMarine );
		pMissile->SetPlayerSimulated( pCommander );
		pMissile->SetupProjectile( vecOrigin, vecForward, damageType, pMarine );
		pMissile->SetPower( 1.0 );
		pMissile->m_vecGunOriginOffset = gunOffset;
	}

	return pMissile;
}

CPowerPlasmaProjectile::CPowerPlasmaProjectile( void )
{
	m_flPower = 0;
	m_bDetonated = false;
	SetPredictionEligible( true );
}

//-----------------------------------------------------------------------------
// Purpose: Factor power into size
//-----------------------------------------------------------------------------
float CPowerPlasmaProjectile::GetSize( void )
{
	return ( 2 * (m_flPower * 2));
}

IMPLEMENT_NETWORKCLASS_ALIASED( PowerPlasmaProjectile, DT_PowerPlasmaProjectile);

BEGIN_NETWORK_TABLE( CPowerPlasmaProjectile, DT_PowerPlasmaProjectile)
#if !defined( CLIENT_DLL )
	SendPropFloat( SENDINFO( m_flPower ), 7, SPROP_ROUNDDOWN, 1.0f, 10.0 ),	
#else
	RecvPropFloat( RECVINFO( m_flPower ) ),
#endif
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( powerplasmaprojectile, CPowerPlasmaProjectile );
PRECACHE_REGISTER(powerplasmaprojectile);

#if defined( CLIENT_DLL )
BEGIN_PREDICTION_DATA( CPowerPlasmaProjectile )

	DEFINE_PRED_FIELD_TOL( m_flPower, FIELD_FLOAT, FTYPEDESC_INSENDTABLE, 0.05f ),

END_PREDICTION_DATA()
#endif