#include "cbase.h"
#include "engine/IEngineSound.h"
#include "asw_shareddefs.h"
#include "basegrenade_shared.h"
#include "Sprite.h"
#include "asw_airstrike.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#include "idebugoverlaypanel.h"
#include "engine/IVDebugOverlay.h"
#include "baseparticleentity.h"
#else
#include "asw_marine.h"
#include "iasw_spawnable_npc.h"
#include "IEffects.h"
#include "te_effect_dispatch.h"
#include "world.h"
#include "asw_util_shared.h"
#include "asw_grenade_cluster.h"
#endif
#include "asw_gamerules.h"
#include "util_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Airstrike, DT_ASW_Airstrike );

BEGIN_NETWORK_TABLE( CASW_Airstrike, DT_ASW_Airstrike )
#ifdef GAME_DLL
	SendPropFloat	( SENDINFO( m_flBombardmentRadius ) ),
#else
	RecvPropFloat	( RECVINFO( m_flBombardmentRadius ) ),
#endif
END_NETWORK_TABLE()

#ifdef GAME_DLL

LINK_ENTITY_TO_CLASS( asw_airstrike, CASW_Airstrike );
PRECACHE_REGISTER( asw_airstrike );

BEGIN_DATADESC( CASW_Airstrike )
	DEFINE_THINKFUNC( FuseThink ),
	DEFINE_FIELD( m_fDetonateTime, FIELD_TIME ),
	DEFINE_FIELD( m_fNextShellTime, FIELD_TIME ),
	DEFINE_FIELD( m_iShellsLeft, FIELD_INTEGER )
END_DATADESC()

CASW_Airstrike::CASW_Airstrike()
{
	m_iShellDamage		= 50;
}

void CASW_Airstrike::Precache( void )
{
	BaseClass::Precache( );

	PrecacheParticleSystem( "airstrike_ground_marker" );
}

int CASW_Airstrike::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

int CASW_Airstrike::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_ALWAYS );
}

void CASW_Airstrike::Spawn( void )
{
	Precache( );

	SetMoveType( MOVETYPE_NONE );
	AddEffects( EF_NODRAW );
	SetSolid( SOLID_NONE );
	
	m_DmgRadius		= 220.0f;

	m_takedamage	= DAMAGE_NO;

	EmitSound( "ASW_Airstrike.Start" );

	SetFuseLength( m_flDelay );
}

void CASW_Airstrike::StopLoopingSounds( void )
{
	StopSound( "ASW_Airstrike.Start" );
}

void CASW_Airstrike::SetFuseLength( float fSeconds )
{
	SetThink( &CASW_Airstrike::FuseThink );
	SetNextThink( gpGlobals->curtime + 0.1f );
	m_fDetonateTime = gpGlobals->curtime + fSeconds;
}

CASW_Airstrike* CASW_Airstrike::CreateAirstrike( const Vector &vecOrigin, const Vector &vecForward, CBaseEntity *pOwner, int iShells, float flDelay, float flBombardmentRadius, float flShellInterval, int iShellDamage )
{
	CASW_Airstrike *pEnt = (CASW_Airstrike *) CreateEntityByName( "asw_airstrike" );
	QAngle angles;
	VectorAngles( vecForward, angles );
	pEnt->m_iShellsLeft = iShells;
	pEnt->m_flDelay = flDelay;
	pEnt->m_flBombardmentRadius = flBombardmentRadius;
	pEnt->m_flShellInterval = flShellInterval;
	pEnt->SetShellDamage( iShellDamage );
	pEnt->SetAbsAngles( angles );
	UTIL_SetOrigin( pEnt, vecOrigin );
	pEnt->Spawn();
	pEnt->SetOwnerEntity( pOwner );	

	return pEnt;
}

void CASW_Airstrike::FuseThink()
{
	if ( gpGlobals->curtime > m_fDetonateTime )
	{
		if ( gpGlobals->curtime > m_fNextShellTime )
		{
			SpawnShell();
			m_iShellsLeft--;
			if ( m_iShellsLeft <= 0 )
			{
				UTIL_Remove( this );
				return;
			}
			else
			{
				m_fNextShellTime = gpGlobals->curtime + m_flShellInterval;
			}
		}
	}

	SetNextThink( gpGlobals->curtime + 0.1f );
}

void CASW_Airstrike::SpawnShell()
{
	QAngle facing;
	facing[ PITCH ] = 0;
	facing[ YAW ] = RandomFloat( 0, 360 );
	facing[ ROLL ] = 0;

	Vector vecPos;
	AngleVectors( facing, &vecPos );
	vecPos *= RandomFloat( 0, m_flBombardmentRadius.Get() );
	
	vecPos.z += 400.0f;
	vecPos += GetAbsOrigin();

	CASW_Grenade_Cluster *pGrenade = CASW_Grenade_Cluster::Cluster_Grenade_Create( 
		m_iShellDamage,
		m_DmgRadius,
		0,
		vecPos, vec3_angle, Vector( 0, 0, -100 ), AngularImpulse(0,0,0), GetOwnerEntity() );
	pGrenade->SetExplodeOnWorldContact( true );
}

#endif		// GAME_DLL



#ifdef CLIENT_DLL

CASW_Airstrike::CASW_Airstrike()
{
	m_pGroundMarkEffect = NULL;
}

void CASW_Airstrike::PostDataUpdate( DataUpdateType_t updateType )
{	
	BaseClass::PostDataUpdate(updateType);

	// If this entity was new, then latch in various values no matter what.
	if ( updateType == DATA_UPDATE_CREATED )
	{
		m_pGroundMarkEffect = ParticleProp()->Create( "airstrike_ground_marker", PATTACH_ABSORIGIN_FOLLOW );
		if ( m_pGroundMarkEffect )
		{
			m_pGroundMarkEffect->SetControlPoint( 1, Vector( 1, 0, 0 ) * m_flBombardmentRadius.Get() );
		}
	}
}

void CASW_Airstrike::UpdateOnRemove()
{
	BaseClass::UpdateOnRemove();

	if ( m_pGroundMarkEffect )
	{
		ParticleProp()->StopEmission( m_pGroundMarkEffect );
		m_pGroundMarkEffect = NULL;
	}
}

#endif      // CLIENT_DLL