#include "cbase.h"
#include "asw_flock_leader.h"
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
#include "asw_flock.h"
#include "asw_ai_behavior_fear.h"
#include "asw_ai_behavior_charge.h"
#include "asw_ai_behavior_chase_enemy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_flock_leader, CASW_Flock_Leader );

//IMPLEMENT_SERVERCLASS_ST( CASW_Flock_Leader, DT_ASW_Flock_Leader )
//END_SEND_TABLE()

BEGIN_DATADESC( CASW_Flock_Leader )
DEFINE_EMBEDDEDBYREF( m_pExpresser ),
END_DATADESC()

ConVar asw_flock_leader_spawn_flock( "asw_flock_leader_spawn_flock", "1", FCVAR_CHEAT, "Should flock leader automatically spawn the flock" );
ConVar asw_flock_leader_visible( "asw_flock_leader_visible", "0", FCVAR_CHEAT, "Draw flock leader" );

void CASW_Flock_Leader::Spawn( void )
{
	BaseClass::Spawn();

	SetIdealState( NPC_STATE_ALERT );
	SetCollisionGroup( ASW_COLLISION_GROUP_BUZZER );
	m_takedamage = DAMAGE_NO;

	if ( !asw_flock_leader_visible.GetBool() )
	{
		AddEffects( EF_NODRAW );
	}

	if ( asw_flock_leader_spawn_flock.GetBool() )
	{
		CASW_Flock *pFlock = (CASW_Flock *)CreateEntityByName( "asw_flock" );
		if ( pFlock )
		{
			pFlock->SetAbsOrigin( GetAbsOrigin() );
			pFlock->SetFlockLeader( this );
			DispatchSpawn( pFlock );
		}
	}
}
	   

void CASW_Flock_Leader::Precache( void )
{
	BaseClass::Precache();	

	PrecacheScriptSound( "ASW_Runner.Death" );
	PrecacheScriptSound( "ASW_Runner.Pain" );
	PrecacheScriptSound( "ASW_Runner.Attack" );
}


float CASW_Flock_Leader::MaxYawSpeed( void )
{
	CAI_ASW_Behavior *pBehavior = GetPrimaryASWBehavior();
	if ( pBehavior && pBehavior->Classify() == BEHAVIOR_CLASS_CHARGE )
	{
		return 8.0f;
	}
	return 32.0f * GetMovementSpeedModifier();
}


void CASW_Flock_Leader::HandleAnimEvent( animevent_t *pEvent )
{
	BaseClass::HandleAnimEvent( pEvent );
}


bool CASW_Flock_Leader::FCanCheckAttacks()
{
	if ( GetNavType() == NAV_CLIMB || GetNavType() == NAV_JUMP )
	{
		return false;
	}

	return true;
}


int CASW_Flock_Leader::SelectDeadSchedule()
{
	if ( m_lifeState == LIFE_DEAD )
	{
		 return SCHED_NONE;
	}

	CleanupOnDeath();

	return SCHED_DIE;
}


void CASW_Flock_Leader::BuildScheduleTestBits()
{
	// Ignore damage if we were recently damaged or we're attacking.
	if ( GetActivity() == ACT_MELEE_ATTACK1 )
	{
		ClearCustomInterruptCondition( COND_LIGHT_DAMAGE );
		ClearCustomInterruptCondition( COND_HEAVY_DAMAGE );
	}

	BaseClass::BuildScheduleTestBits();
}

// =========================================
// Sounds
// =========================================

void CASW_Flock_Leader::PainSound( const CTakeDamageInfo &info )
{
	// sounds for pain and death are defined in the npc_tier_tables excel sheet
	// they are called from the asw_alien base class (m_fNextPainSound is handled there)
	BaseClass::PainSound(info);
	//m_fNextPainSound = gpGlobals->curtime + 0.1f;
}

void CASW_Flock_Leader::DeathSound( const CTakeDamageInfo &info )
{
	// sounds for pain and death are defined in the npc_tier_tables excel sheet
	// they are called from the asw_alien base class
	BaseClass::DeathSound(info);
}

void CASW_Flock_Leader::AttackSound()
{
	EmitSound( "ASW_Runner.Attack" );
}

void CASW_Flock_Leader::PrescheduleThink()
{
	BaseClass::PrescheduleThink();

	CAI_ASW_Behavior *pBehavior = GetPrimaryASWBehavior();
	if ( pBehavior && pBehavior->Classify() == BEHAVIOR_CLASS_FEAR )
	{
		if ( !GetEnemy() || GetAbsOrigin().DistTo( GetEnemy()->GetAbsOrigin() ) > 600.0f )
		{
			SetBehaviorParam( CAI_ASW_Behavior::GetSymbol( "RUN_AWAY" ), 0.0f );
		}
	}
}

// TODO: Behavior IDs so we can avoid dynamic casts

CASW_Flock_Leader_State CASW_Flock_Leader::GetFlockLeaderState()
{
	CAI_ASW_Behavior *pBehavior = GetPrimaryASWBehavior();
	if ( pBehavior && pBehavior->Classify() == BEHAVIOR_CLASS_CHASE_ENEMY )
	{
		return ASW_FL_CHASING;
	}
	if ( pBehavior && pBehavior->Classify() == BEHAVIOR_CLASS_CHARGE )
	{
		return ASW_FL_CHARGING;
	}
	return ASW_FL_FLEEING;
}

void CASW_Flock_Leader::OnAllFlockMembersKilled()
{
	SetThink( &CASW_Flock::SUB_Remove );
	SetNextThink( gpGlobals->curtime + 0.1f );
}

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( asw_flock_leader, CASW_Flock_Leader )

AI_END_CUSTOM_NPC()

