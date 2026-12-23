#include "cbase.h"
#include "asw_runner.h"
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

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_runner, CASW_Runner );

IMPLEMENT_SERVERCLASS_ST( CASW_Runner, DT_ASW_Runner )
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Runner )
DEFINE_EMBEDDEDBYREF( m_pExpresser ),
END_DATADESC()

void CASW_Runner::Spawn( void )
{
	BaseClass::Spawn();

	SetIdealState( NPC_STATE_ALERT );
}
	   

void CASW_Runner::Precache( void )
{
	BaseClass::Precache();	

	PrecacheScriptSound( "ASW_Runner.Death" );
	PrecacheScriptSound( "ASW_Runner.Pain" );
	PrecacheScriptSound( "ASW_Runner.Attack" );
}


float CASW_Runner::MaxYawSpeed( void )
{
	return 32.0f * GetMovementSpeedModifier();
}

bool CASW_Runner::FCanCheckAttacks()
{
	if ( GetNavType() == NAV_CLIMB || GetNavType() == NAV_JUMP )
	{
		return false;
	}

	return true;
}


int CASW_Runner::SelectDeadSchedule()
{
	if ( m_lifeState == LIFE_DEAD )
	{
		 return SCHED_NONE;
	}

	CleanupOnDeath();

	return SCHED_DIE;
}


void CASW_Runner::BuildScheduleTestBits()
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

void CASW_Runner::PainSound( const CTakeDamageInfo &info )
{
	// sounds for pain and death are defined in the npc_tier_tables excel sheet
	// they are called from the asw_alien base class (m_fNextPainSound is handled there)
	BaseClass::PainSound(info);
	//m_fNextPainSound = gpGlobals->curtime + 0.1f;
}

void CASW_Runner::DeathSound( const CTakeDamageInfo &info )
{
	// sounds for pain and death are defined in the npc_tier_tables excel sheet
	// they are called from the asw_alien base class
	BaseClass::DeathSound(info);
}

void CASW_Runner::AttackSound()
{
	EmitSound( "ASW_Runner.Attack" );
}

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( asw_runner, CASW_Runner )

AI_END_CUSTOM_NPC()

