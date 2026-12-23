#include "cbase.h"
#ifdef CLIENT_DLL
#include "c_asw_flock.h"
#include "c_asw_player.h"
#include "asw_fx_shared.h"
#else
#include "asw_flock.h"
#include "asw_player.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"
#endif
#include "collisionutils.h"
#include "coordsize.h"
#include "takedamageinfo.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef GAME_DLL
ConVar asw_flock_debug_collision( "asw_flock_debug_collision", "0", FCVAR_CHEAT );
#endif

bool CASW_Flock::TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr )
{
	float flNearest = FLT_MAX;
	trace_t nearest_trace;
	int iHit = 0;
	for ( int i = 0; i < MAX_FLOCK_MEMBERS; i++ )
	{
		if ( m_iMemberHealth[ i ] > 0 )
		{
			Vector vecPos = GetPosition( i );
			Vector vecMins = vecPos + Vector( -12, -12, 0 );
			Vector vecMaxs = vecPos + Vector( 12, 12, 70 );

#ifdef GAME_DLL
			if ( asw_flock_debug_collision.GetInt() == 1 )
			{
				NDebugOverlay::Box( vecPos, vecMins - vecPos, vecMaxs - vecPos, 255, 0, 255, 64, 10.0f );
			}
#endif
		
			trace_t new_trace;
			new_trace = tr;
			if ( IntersectRayWithBox( ray, vecMins, vecMaxs, DIST_EPSILON, &new_trace ) )
			{
				//tr.hitbox = i + 1;
				//tr.hitgroup = HITGROUP_HEAD;
				//return true;
				// TODO: correctly handle directionality (so you don't shoot guys behind you)
				float flDistSqr = vecPos.DistToSqr( tr.startpos );
				if ( flDistSqr < flNearest )
				{
					flNearest = flDistSqr;
					iHit = i + 1;
					nearest_trace = new_trace;
				}
			}
		}
	}

	if ( iHit > 0 )
	{
		tr = nearest_trace;
		tr.hitgroup = HITGROUP_HEAD;
		tr.hitbox = iHit;
		return true;
	}

	return false;
}

void CASW_Flock::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr )
{
#ifdef GAME_DLL
	m_fNoDamageDecal = false;
	if ( m_takedamage == DAMAGE_NO )
		return;
#endif	

	CTakeDamageInfo subInfo = info;

#ifdef GAME_DLL
	SetLastHitGroup( ptr->hitgroup );
	m_nForceBone = ptr->physicsbone;		// save this bone for physics forces
#endif

	Assert( m_nForceBone > -255 && m_nForceBone < 256 );	
	
	if( !info.GetInflictor() )
	{
		subInfo.SetInflictor( info.GetAttacker() );
	}

#ifdef GAME_DLL
	if ( ptr->hitbox > 0 && ptr->hitbox <= MAX_FLOCK_MEMBERS )
	{
		int iMember = ptr->hitbox - 1;
		m_iMemberHealth.Set( iMember, m_iMemberHealth[ iMember ] - info.GetDamage() );
		if ( m_iMemberHealth[ iMember ] <= 0 )
		{
			if ( asw_flock_debug_collision.GetInt() == 2 )
			{
				NDebugOverlay::Box( GetPosition( iMember ), Vector( -12, -12, 0 ), Vector( 12, 12, 70 ), 255, 0, 255, 64, 10.0f );
			}

			m_iMemberHealth.Set( iMember, 0 );
		}
	}

	m_hLastDamageInflictor.Set( info.GetInflictor() );
#else
	if ( ptr->hitbox > 0 && ptr->hitbox <= MAX_FLOCK_MEMBERS )
	{
		UTIL_ASW_DroneBleed( ptr->endpos, vecDir, 4 );
	}
	/*
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( subInfo.GetAttacker() );
	CASW_Player *pPlayerAttacer = NULL;

	if ( pMarine )
	{
		pPlayerAttacer = pMarine->GetCommander();
	}

	IGameEvent * event = gameeventmanager->CreateEvent( "alien_hurt" );
	if ( event )
	{
		event->SetInt( "attacker", ( pPlayerAttacer ? pPlayerAttacer->GetUserID() : 0 ) );
		event->SetInt( "entindex", entindex() );
		event->SetInt( "amount", subInfo.GetDamage() );
		gameeventmanager->FireEventClientSide( event );
	}
	*/
#endif
}

void CASW_Flock::InitFlockParams()
{
	m_FlockParams[ ASW_FL_CHASING ].m_flFlockLeaderCohesion = 3.0f;
	m_FlockParams[ ASW_FL_CHASING ].m_flMaxFlockMemberDistance = 512.0f;

	m_FlockParams[ ASW_FL_CHARGING ].m_flFlockLeaderCohesion = 6.0f;
	m_FlockParams[ ASW_FL_CHARGING ].m_flMaxFlockMemberDistance = 384.0f;

	m_FlockParams[ ASW_FL_FLEEING ].m_flFlockLeaderCohesion = 2.5f;
	m_FlockParams[ ASW_FL_FLEEING ].m_flMaxFlockMemberDistance = 512.0f;

#ifdef GAME_DLL
	m_flCurrentFlockLeaderCohesion = m_FlockParams[ ASW_FL_CHASING ].m_flFlockLeaderCohesion;
#endif
}