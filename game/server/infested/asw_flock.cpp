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

LINK_ENTITY_TO_CLASS( asw_flock, CASW_Flock );

// void SendProxy_FlockSimulationTime( const SendProp *pProp, const void *pStruct, const void *pVarData, DVariant *pOut, int iElement, int objectID )
// {
// 	CASW_Flock *pFlock = (CASW_Flock *)pStruct;
// 
// 	int ticknumber = TIME_TO_TICKS( pFlock->m_flFlockSimulationTime );
// 	// tickbase is current tick rounded down to closest 100 ticks
// 	int tickbase = gpGlobals->GetNetworkBase( gpGlobals->tickcount, pFlock->entindex() );
// 	int addt = 0;
// 	if ( ticknumber >= tickbase )
// 	{
// 		addt = ( ticknumber - tickbase ) & 0xff;
// 	}
// 
// 	pOut->m_Int = addt;
// }

IMPLEMENT_SERVERCLASS_ST( CASW_Flock, DT_ASW_Flock )
	//SendPropInt		(SENDINFO(m_flFlockSimulationTime),	SIMULATION_TIME_WINDOW_BITS, SPROP_UNSIGNED|SPROP_CHANGES_OFTEN|SPROP_ENCODED_AGAINST_TICKCOUNT, SendProxy_FlockSimulationTime),
	SendPropArray3 	(SENDINFO_ARRAY3(m_iOffsetX), SendPropInt(SENDINFO_ARRAY(m_iOffsetX), 9, SPROP_CHANGES_OFTEN) ),
	SendPropArray3 	(SENDINFO_ARRAY3(m_iOffsetY), SendPropInt(SENDINFO_ARRAY(m_iOffsetY), 9, SPROP_CHANGES_OFTEN) ),
	SendPropArray3 	(SENDINFO_ARRAY3(m_iOffsetZ), SendPropInt(SENDINFO_ARRAY(m_iOffsetZ), 9, SPROP_CHANGES_OFTEN) ),
	SendPropArray3 	(SENDINFO_ARRAY3(m_iMemberHealth), SendPropInt(SENDINFO_ARRAY(m_iMemberHealth) ) ),
	SendPropVector	(SENDINFO(m_vecFlockCenter), -1, SPROP_COORD | SPROP_CHANGES_OFTEN ),	// _MP_INTEGRAL
	SendPropInt		(SENDINFO(m_iPositionParity), 2, SPROP_CHANGES_OFTEN ),
	SendPropInt		(SENDINFO(m_iFlockLeaderState), 2, SPROP_UNSIGNED ),
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Flock )

END_DATADESC()

ConVar asw_flock_model_scale( "asw_flock_model_scale", "0.8", FCVAR_CHEAT, "Scale of flock members" );

void CASW_Flock::Spawn( void )
{
	InitFlockParams();

	BaseClass::Spawn();

	m_flTouchDamage = -1;
	m_iPositionParity = 0;
	m_flNextNetworkOffsetsTime = 0;
	SetIdealState( NPC_STATE_ALERT );
	
	SetSolid( SOLID_BBOX );
	SetSolidFlags( FSOLID_CUSTOMBOXTEST | FSOLID_CUSTOMRAYTEST );
	SetCollisionGroup( ASW_COLLISION_GROUP_BUZZER );
	SetModelScale( asw_flock_model_scale.GetFloat() );

	// turn off shadows
	AddEffects( EF_NORECEIVESHADOW | EF_NOSHADOW );

	InitFlock();

	SetActivity( ACT_RUN );
}
	   

void CASW_Flock::Precache( void )
{
	BaseClass::Precache();	

	PrecacheScriptSound( "ASW_Runner.Death" );
	PrecacheScriptSound( "ASW_Runner.Pain" );
	PrecacheScriptSound( "ASW_Runner.Attack" );
	PrecacheParticleSystem( "flock_glow" );
}


float CASW_Flock::MaxYawSpeed( void )
{
	return 32.0f * GetMovementSpeedModifier();
}


void CASW_Flock::HandleAnimEvent( animevent_t *pEvent )
{
	BaseClass::HandleAnimEvent( pEvent );
}


bool CASW_Flock::FCanCheckAttacks()
{
	if ( GetNavType() == NAV_CLIMB || GetNavType() == NAV_JUMP )
	{
		return false;
	}

	return true;
}


int CASW_Flock::SelectDeadSchedule()
{
	if ( m_lifeState == LIFE_DEAD )
	{
		 return SCHED_NONE;
	}

	CleanupOnDeath();

	return SCHED_DIE;
}


void CASW_Flock::BuildScheduleTestBits()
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

void CASW_Flock::PainSound( const CTakeDamageInfo &info )
{
	// sounds for pain and death are defined in the npc_tier_tables excel sheet
	// they are called from the asw_alien base class (m_fNextPainSound is handled there)
	BaseClass::PainSound(info);
	//m_fNextPainSound = gpGlobals->curtime + 0.1f;
}

void CASW_Flock::DeathSound( const CTakeDamageInfo &info )
{
	// sounds for pain and death are defined in the npc_tier_tables excel sheet
	// they are called from the asw_alien base class
	BaseClass::DeathSound(info);
}

void CASW_Flock::AttackSound()
{
	EmitSound( "ASW_Runner.Attack" );
}

void CASW_Flock::NPCThink( void )
{
 	SetNextThink( TICK_NEVER_THINK );
 	bool bInPVS = CheckPVSCondition();
 
 	UpdateSleepState( bInPVS );

	//BaseClass::NPCThink();

	SimulateFlock();

	StudioFrameAdvance();

	SetNextThink( gpGlobals->curtime + ASW_FLOCK_SIMULATION_TIME );
}

int CASW_Flock::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

int CASW_Flock::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_ALWAYS );
}

const Vector& CASW_Flock::GetFlockLeaderPosition()
{
	CASW_Flock_Leader *pLeader = GetFlockLeader();
	if ( !pLeader )
		return vec3_origin;

	return pLeader->GetAbsOrigin();
}

void CASW_Flock::UpdateFlockLeaderState()
{
	CASW_Flock_Leader *pLeader = GetFlockLeader();
	if ( !pLeader )
	{
		m_iFlockLeaderState = (int) ASW_FL_CHASING;
	}
	else
	{
		m_iFlockLeaderState = (int) pLeader->GetFlockLeaderState();
	}
}

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( asw_flock, CASW_Flock )

AI_END_CUSTOM_NPC()