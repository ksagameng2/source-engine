#include "cbase.h"
#include "asw_flock.h"
#include "npcevent.h"
#include "asw_gamerules.h"
#include "asw_shareddefs.h"
#include "asw_fx_shared.h"
#include "asw_grenade_cluster.h"
#include "world.h"
#include "particle_parse.h"
#include "asw_util_shared.h"
#include "ai_squad.h"
#include "asw_marine.h"
#include "gib.h"
#include "te_effect_dispatch.h"
#include "asw_marine.h"
#include "asw_marine_resource.h"
#include "asw_game_resource.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


extern ConVar sv_gravity;
ConVar asw_flock_max_speed( "asw_flock_max_speed", "350.0f", FCVAR_CHEAT, "Max speed of flock members" );
ConVar asw_flock_seperation_weight( "asw_flock_seperation_weight", "10.0", FCVAR_CHEAT );
ConVar asw_flock_cohesion_weight( "asw_flock_cohesion_weight", "1.6", FCVAR_CHEAT );
ConVar asw_flock_leader_cohesion_weight( "asw_flock_leader_cohesion_weight", "1.0", FCVAR_CHEAT );
ConVar asw_flock_alignment_weight( "asw_flock_alignment_weight", "0.0001", FCVAR_CHEAT );
ConVar asw_flock_seek_weight( "asw_flock_seek_weight", "1.0", FCVAR_CHEAT );
ConVar asw_flock_wall_avoidance_weight( "asw_flock_wall_avoidance_weight", "4.0", FCVAR_CHEAT );
ConVar asw_flock_wall_avoidance_decay( "asw_flock_wall_avoidance_decay", "0.5", FCVAR_CHEAT );
ConVar asw_flock_mass( "asw_flock_mass", "0.001f", FCVAR_CHEAT );
ConVar asw_flock_debug_position( "asw_flock_debug_position", "0", FCVAR_CHEAT );
ConVar asw_flock_process( "asw_flock_process", "-1", FCVAR_CHEAT );
ConVar asw_flock_fall( "asw_flock_fall", "0", FCVAR_CHEAT );
ConVar asw_flock_climb_steps( "asw_flock_climb_steps", "0", FCVAR_CHEAT );
ConVar asw_cohesion_change_rate( "asw_cohesion_change_rate", "0.1", FCVAR_CHEAT );
ConVar asw_flock_damage( "asw_flock_damage", "0.005", FCVAR_CHEAT );
ConVar asw_flock_melee_interval( "asw_flock_melee_interval", "2.0", FCVAR_CHEAT );

static float s_flLeaderCohesionWeight[]=
{
	2.5f,		// ASW_FL_CHASING
	4.0f,		// ASW_FL_CHARGING
	2.5f		// ASW_FL_FLEEING
};


void CASW_Flock::SimulateFlock( void )
{
	if ( m_flTouchDamage == -1.0f )
	{
		float flMinDamage = ASWGameRules()->ModifyDamageByLevel( asw_flock_damage.GetFloat(), GetLevel() );
		float flMaxDamage = ASWGameRules()->ModifyDamageByLevel( asw_flock_damage.GetFloat(), GetLevel() );

// 		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( this, flMinDamage, mod_melee_damage );
// 		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( this, flMaxDamage, mod_melee_damage );
// 		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( this, flMinDamage, mod_melee_damage_scale );
// 		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( this, flMaxDamage, mod_melee_damage_scale );

		flMinDamage = ( flMinDamage < 1.0f ? 1.0f : flMinDamage );
		flMaxDamage = ( flMaxDamage < 1.0f ? 1.0f : flMaxDamage );

		m_flTouchDamage = RandomFloat( flMinDamage, flMaxDamage );
	}
	UpdateFlockLeaderState();

	if ( asw_flock_process.GetInt() != 0 )
	{
		if ( asw_flock_process.GetInt() > 0 )
		{
			asw_flock_process.SetValue( 0 );
		}

		// find local marine
		//CASW_Marine *pMarine = ASWGameResource()->GetMarineResource( 0 )->GetMarineEntity();
		//m_vecSeekSpot = pMarine->GetAbsOrigin();

		if ( m_flCurrentFlockLeaderCohesion > m_FlockParams[ m_iFlockLeaderState.Get() ].m_flFlockLeaderCohesion )
		{
			m_flCurrentFlockLeaderCohesion = MAX( m_flCurrentFlockLeaderCohesion - ASW_FLOCK_SIMULATION_TIME * asw_cohesion_change_rate.GetFloat(), m_FlockParams[ m_iFlockLeaderState.Get() ].m_flFlockLeaderCohesion );
		}
		else
		{
			m_flCurrentFlockLeaderCohesion = MIN( m_flCurrentFlockLeaderCohesion + ASW_FLOCK_SIMULATION_TIME * asw_cohesion_change_rate.GetFloat(), m_FlockParams[ m_iFlockLeaderState.Get() ].m_flFlockLeaderCohesion );
		}

		Vector vecAveragePosition = vec3_origin;
		Vector vecMins = Vector( FLT_MAX, FLT_MAX, FLT_MAX );
		Vector vecMaxs = Vector( FLT_MIN, FLT_MIN, FLT_MIN );
		int iNumLiveMembers = 0;
		for ( int i = 0; i < MAX_FLOCK_MEMBERS; i++ )
		{
			if ( m_iMemberHealth[ i ] > 0 )
			{
				SimulateMember( i, ASW_FLOCK_SIMULATION_TIME );

				vecAveragePosition += GetPosition( i );
				iNumLiveMembers++;

				Vector vecPos = GetPosition( i );
				vecMins.x = MIN( vecMins.x, vecPos.x );
				vecMins.y = MIN( vecMins.y, vecPos.y );
				vecMins.z = MIN( vecMins.z, vecPos.z );

				vecMaxs.x = MAX( vecMaxs.x, vecPos.x );
				vecMaxs.y = MAX( vecMaxs.y, vecPos.y );
				vecMaxs.z = MAX( vecMaxs.z, vecPos.z );
			}

			if ( asw_flock_debug_position.GetBool() )
			{
				NDebugOverlay::Box( GetPosition( i ), -Vector(12, 12, 0), Vector(12, 12, 50), 64, 255, 64, 0.5, 0.1 );
			}
		}

		if ( iNumLiveMembers > 0 )
		{
			vecAveragePosition /= iNumLiveMembers;

			// move invisible NPC to center of flock
			vecMins -= Vector( -12, -12, 0 );
			vecMaxs += Vector( 12, 12, 50 );

			vecMins -= GetAbsOrigin();
			vecMaxs -= GetAbsOrigin();
			//UTIL_SetOrigin( this, vecAveragePosition );
			//Msg( "Setting flock size to %.2f %.2f %.2f / %.2f %.2f %.2f\n", VectorExpand( vecMins ), VectorExpand( vecMaxs ) );
			UTIL_SetSize( this, vecMins, vecMaxs );
		}
		else
		{
			if ( GetFlockLeader() )
			{
				GetFlockLeader()->OnAllFlockMembersKilled();
			}
			SetThink( &CASW_Flock::SUB_Remove );
			SetNextThink( gpGlobals->curtime + ASW_FLOCK_SIMULATION_TIME );
			return;
		}
	}

	// find flock member nearest the center
	Vector vecCenterMostMember = vec3_origin;
	float flClosestDist = FLT_MAX;
	int iClosestIndex = 0;
	for ( int i = 0; i < MAX_FLOCK_MEMBERS; i++ )
	{
		if ( m_iMemberHealth[ i ] <= 0 )
			continue;
		float flDist = GetAbsOrigin().DistToSqr( GetPosition( i ) );
		if ( flDist < flClosestDist )
		{
			vecCenterMostMember = GetPosition( i );
			flClosestDist = flDist;
			iClosestIndex = i;
		}
	}

	// now teleport members that are too far away
	for ( int i = 0; i < MAX_FLOCK_MEMBERS; i++ )
	{
		if ( m_iMemberHealth[ i ] <= 0 )
			continue;
		float flDist = GetAbsOrigin().DistToSqr( GetPosition( i ) );
		if ( flDist > ( m_FlockParams[ m_iFlockLeaderState.Get() ].m_flMaxFlockMemberDistance * m_FlockParams[ m_iFlockLeaderState.Get() ].m_flMaxFlockMemberDistance ) )
		{
			SetPosition( i, GetPosition( iClosestIndex ) );
		}
	}

	

	if ( gpGlobals->curtime >= m_flNextNetworkOffsetsTime )
	{
		SetSimulationTime( gpGlobals->curtime );
		UpdateOffsets();
		m_flNextNetworkOffsetsTime += ASW_FLOCK_INTERPOLATION_TIME;
	}
}

void CASW_Flock::InitFlock()
{
	// clear out all flock members
	for ( int i = 0; i < MAX_FLOCK_MEMBERS; i++ )
	{
		m_iMemberHealth.Set( i, 0 );
		m_flLastMeleeTime[ i ] = 0.0f;
	}

	// put in 10 guys randomly
	for ( int i = 0; i < 64; i++ )
	{
		Vector vecOffset = RandomVector( -100.0f, 100.0f );
		vecOffset.z = 0;
		SetPosition( i, GetAbsOrigin() + vecOffset );
		m_iYaw.Set( i, RandomInt( 0, 360 ) );
		m_iMemberHealth.Set( i, 1 );
		m_vecWallAvoidance[ i ] = vec3_origin;
	}
}

void CASW_Flock::SimulateMember( int iMember, float flDeltaTime )
{
	Vector vecAccumulatedForce = vec3_origin;
	Vector vecSeparationForce = vec3_origin;
	Vector vecAverageVelocity = vec3_origin;
	Vector vecAveragePosition = vec3_origin;
	Vector vecPreviousPosition = GetPosition( iMember );
	int iNearbyMembers = 0;	

	for ( int i = 0; i < MAX_FLOCK_MEMBERS; i++ )
	{
		if ( m_iMemberHealth[ i ] <= 0 )
			continue;

		iNearbyMembers++;
		vecAverageVelocity += GetVelocity( i );
		vecAveragePosition += GetPosition( i );

		if ( i == iMember )
			continue;

		Vector dir = GetPosition( iMember ) - GetPosition( i );
		float flDist = dir.NormalizeInPlace();
		flDist = MAX( flDist, 0.1f );
		
		vecSeparationForce += dir / flDist;
	}
	if ( iNearbyMembers > 0 )
	{
		vecAverageVelocity /= iNearbyMembers;		// TODO: subtract our velocity and don't count us in the above loop?
		vecAveragePosition /= iNearbyMembers;
	}
		
	// separation
	vecAccumulatedForce += vecSeparationForce * asw_flock_seperation_weight.GetFloat();

	// cohesion
	Vector vecDesiredCohesionVelocity = ( vecAveragePosition - GetPosition( iMember ) ) * asw_flock_max_speed.GetFloat();
	vecAccumulatedForce += ( vecDesiredCohesionVelocity - GetVelocity( iMember ) ).Normalized() * asw_flock_cohesion_weight.GetFloat();

	// cohesion around flock leader
	Vector vecDesiredLeaderCohesionVelocity = ( GetFlockLeaderPosition() - GetPosition( iMember ) ) * asw_flock_max_speed.GetFloat();
	vecAccumulatedForce += ( vecDesiredLeaderCohesionVelocity - GetVelocity( iMember ) ).Normalized() * asw_flock_leader_cohesion_weight.GetFloat() * m_flCurrentFlockLeaderCohesion;

	// alignment
	vecAccumulatedForce += ( vecAverageVelocity - GetVelocity( iMember ) ) * asw_flock_alignment_weight.GetFloat();

	// seek to marine
	//Vector vecDesiredSeekVelocity = ( m_vecSeekSpot - GetPosition( iMember ) ) * asw_flock_max_speed.GetFloat();
	//vecAccumulatedForce += ( vecDesiredSeekVelocity - GetVelocity( iMember ) ).Normalized() * asw_flock_seek_weight.GetFloat(); 

	// avoid walls we've collided with
	if ( m_vecWallAvoidance[ iMember ] != vec3_origin )
	{
		vecAccumulatedForce += m_vecWallAvoidance[ iMember ] * asw_flock_wall_avoidance_weight.GetFloat();
		m_vecWallAvoidance[ iMember ] *= asw_flock_wall_avoidance_decay.GetFloat();
		if ( m_vecWallAvoidance[ iMember ].LengthSqr() < 0.1f )
		{
			m_vecWallAvoidance[ iMember ] = vec3_origin;
		}
	}

	Vector vecAccleration = vecAccumulatedForce / asw_flock_mass.GetFloat();
	Vector vecVelocity = GetVelocity( iMember ) + vecAccleration * flDeltaTime;
	vecVelocity.z = 0;		// always try to move on a flat plane (falling is handled below)
	float flSpeed = vecVelocity.Length();
	if ( flSpeed > asw_flock_max_speed.GetFloat() )
	{
		vecVelocity /= ( flSpeed / asw_flock_max_speed.GetFloat() );
	}

	SetVelocity( iMember, vecVelocity );
	
	Vector vecStart = GetPosition( iMember );
	Vector vecDest = vecStart + vecVelocity * flDeltaTime;

	trace_t tr;
	UTIL_TraceHull( vecStart, vecDest, NAI_Hull::Mins( HULL_TINY ), NAI_Hull::Maxs( HULL_TINY ), MASK_NPCSOLID, NULL, ASW_COLLISION_GROUP_BUZZER, &tr );
	
	if ( tr.DidHit() )
	{
		if ( asw_flock_climb_steps.GetBool() )
		{
			const float flStepHeight = StepHeight();
			// try moving up step height
			vecStart += flStepHeight;
			vecDest += flStepHeight;
			trace_t step_tr;
			UTIL_TraceHull( vecStart, vecDest, NAI_Hull::Mins( HULL_TINY ), NAI_Hull::Maxs( HULL_TINY ), MASK_NPCSOLID, NULL, ASW_COLLISION_GROUP_BUZZER, &step_tr );

			if ( step_tr.DidHit() )
			{
				// collision response
				float flRelect = -DotProduct( tr.plane.normal, vecVelocity );
				vecVelocity = 2.0f * tr.plane.normal * flRelect + vecVelocity;
				SetVelocity( iMember, vecVelocity );

				m_vecWallAvoidance[ iMember ] = tr.plane.normal;		// steer away from the wall for a while
			}
			else
			{
				tr = step_tr;
			}
		}
		else
		{
			// collision response
// 			float flRelect = -DotProduct( tr.plane.normal, vecVelocity );
// 			vecVelocity = 2.0f * tr.plane.normal * flRelect + vecVelocity;
// 			SetVelocity( iMember, vecVelocity );

			m_vecWallAvoidance[ iMember ] = tr.plane.normal;		// steer away from the wall for a while
		}
	}

	SetPosition( iMember, tr.endpos );

	// now fall to ground
	if ( asw_flock_fall.GetBool() )
	{
		float flFall = ( GetVelocity( iMember ).z - sv_gravity.GetFloat() * flDeltaTime ) * flDeltaTime;
		vecStart = GetPosition( iMember );
		vecDest = vecStart + Vector( 0, 0, flFall );
		
		UTIL_TraceHull( vecStart, vecDest, NAI_Hull::Mins( HULL_TINY ), NAI_Hull::Maxs( HULL_TINY ), MASK_NPCSOLID, NULL, ASW_COLLISION_GROUP_BUZZER, &tr );
		if ( !tr.DidHit() || tr.fraction > 0.0f )
		{
			SetPosition( iMember, tr.endpos );
			Vector vecNewVelocity = GetVelocity( iMember ) + Vector( 0, 0, flFall );
			SetVelocity( iMember, vecNewVelocity );
		}
	}

	if ( m_iFlockLeaderState.Get() == ASW_FL_CHARGING )
	{
		//UTIL_TraceHull( vecStart, vecDest, NAI_Hull::Mins( HULL_TINY ), NAI_Hull::Maxs( HULL_TINY ), MASK_NPCSOLID, NULL, ASW_COLLISION_GROUP_BUZZER, &tr );
		if ( gpGlobals->curtime > m_flLastMeleeTime[ iMember ] + asw_flock_melee_interval.GetFloat() )
		{
			CBaseEntity *pEnt = CheckTraceHullAttack( vecPreviousPosition, GetPosition( iMember ), NAI_Hull::Mins( HULL_TINY ), NAI_Hull::Maxs( HULL_TINY ), m_flTouchDamage, DMG_SLASH, 1.0f );
			// TODO: need to check if we hit a marine...
			if ( pEnt != NULL )
			{
				m_flLastMeleeTime[ iMember ] = gpGlobals->curtime;
			}
		}
	}

	// update yaw
	if ( flSpeed > 0.0f )
	{
		QAngle angFacing;
		VectorAngles( vecVelocity, angFacing );
		m_iYaw.Set( iMember, (int) angFacing[ YAW ] );
	}
}

void CASW_Flock::UpdateOffsets()
{
	UTIL_SetOrigin( this, GetFlockLeaderPosition() );
	
	m_vecFlockCenter = GetAbsOrigin();
	for ( int i = 0; i < MAX_FLOCK_MEMBERS; i++ )
	{
		Vector vecOffset = GetPosition( i ) - m_vecFlockCenter;

		// clamp offset to 1024, so it'll fit into our 9 byte network var
		for ( int k = 0; k < 3; k++ )
		{
			vecOffset[ k ] = clamp( vecOffset[ k ], -1024.0f, 1024.0f );
		}

		m_iOffsetX.Set( i, (int) (vecOffset.x / 4.0f) );
		m_iOffsetY.Set( i, (int) (vecOffset.y / 4.0f) );
		m_iOffsetZ.Set( i, (int) (vecOffset.z / 4.0f) );
	}
	//m_flFlockSimulationTime = gpGlobals->curtime;
	m_iPositionParity++;
}

void CASW_Flock::SetVelocity( int iMember, const Vector &vecVelocity )
{
	m_vecVelocity[ iMember ] = vecVelocity;
}

void CASW_Flock::SetPosition( int iMember, const Vector &vecPosition )
{
	m_vecPosition[ iMember ] = vecPosition;
}

Vector CASW_Flock::GetPosition( int iMember )
{
	return m_vecPosition[ iMember ];
}

// hurts all marines that are touching flock members
void CASW_Flock::HurtMarines()
{
	for ( int i = 0; i < MAX_FLOCK_MEMBERS; i++ )
	{
		if ( m_iMemberHealth[ i ] <= 0 )
			continue;

		
	}
}

void cc_asw_flock_list_offsets( const CCommand &args )
{
	CASW_Flock *pFlock = dynamic_cast<CASW_Flock*>( CBaseEntity::Instance( atoi( args[1] ) ) );
	if ( pFlock )
	{
		for ( int i = 0; i < MAX_FLOCK_MEMBERS; i++ )
		{
			if ( pFlock->m_iMemberHealth[ i ] > 0 )
			{
				Vector vecPos = ( pFlock->GetPosition( i ) - pFlock->GetAbsOrigin() ) / 4.0f;
				Msg( "Server %d offset = %d %d %d calced = %f %f %f\n",
					i, pFlock->m_iOffsetX[ i ], pFlock->m_iOffsetY[ i ], pFlock->m_iOffsetZ[ i ],
					VectorExpand( vecPos )
				);
			}
		}
	}
}

ConCommand asw_flock_list_offsets( "asw_flock_list_offsets", cc_asw_flock_list_offsets, "List flock offsets", FCVAR_CHEAT );
