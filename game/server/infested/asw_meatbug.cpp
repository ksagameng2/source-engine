#include "cbase.h"
#include "asw_meatbug.h"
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
#include "asw_boomer.h"
#include "asw_ai_behavior_chase_enemy.h"
#include "asw_missile_round_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


LINK_ENTITY_TO_CLASS( asw_meatbug, CASW_Meatbug );

IMPLEMENT_SERVERCLASS_ST(CASW_Meatbug, DT_ASW_Meatbug)
END_SEND_TABLE()

#define ASW_MEATBUG_HIT_THRESHHOLD	4
#define ASW_MEATBUG_HIT_ACCUMULATE_TIME	 3.0f
#define ASW_MEATBUG_NEXT_HIT_TIME	3.0f
#define ASW_MEATBUG_NEXT_SHOOT_TIME	8.0f
#define ASW_MEATBUG_SHOOT_TIME_MIN	8.0f
#define ASW_MEATBUG_SHOOT_TIME_MAX	12.0f

BEGIN_DATADESC( CASW_Meatbug )
DEFINE_EMBEDDEDBYREF( m_pExpresser ),
END_DATADESC()
 

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CASW_Meatbug::CASW_Meatbug()
{
	m_flHitTimer = 0.0f;
	m_flNextHitTime = 0.0f;
	m_nHitCount = 0;
	
	m_flFaceEnemyTolerance = 180.0f;

	m_flNextShootTime = 0.0f;
	m_flLastShootTime = 0.0f;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Meatbug::Spawn()
{
	// Base class spawn.
	BaseClass::Spawn();

	// Set the ideal state as alert!
	SetIdealState( NPC_STATE_ALERT );

	// Set the combat conditions will be modified locally.
	GetMotive()->SetFlags( ASW_MOTIVE_FLAGS_MODIFY_COMBAT );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Meatbug::Precache()
{	
	BaseClass::Precache();

	PrecacheParticleSystem( "meatbug_death" );
  	PrecacheParticleSystem( "meatbug_damage" );
	PrecacheScriptSound( "Meatbug.AttackHit" );
	PrecacheScriptSound( "Meatbug.AttackMiss" );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Output : float
//-----------------------------------------------------------------------------
float CASW_Meatbug::GetIdealAccel() const
{
	return GetIdealSpeed() * 1.5f;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Output : float
//-----------------------------------------------------------------------------
float CASW_Meatbug::MaxYawSpeed()
{
	if ( GetActivity() == ACT_STRAFE_LEFT || GetActivity() == ACT_STRAFE_RIGHT )
		return 0.0f;

	return 16.0f * GetMovementSpeedModifier();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Meatbug::OnRangeAttack1( void )
{
	m_flNextShootTime = gpGlobals->curtime + RandomFloat( ASW_MEATBUG_SHOOT_TIME_MIN, ASW_MEATBUG_SHOOT_TIME_MAX );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Meatbug::NPCThink( void )
{
	// Baseclass think!
	BaseClass::NPCThink();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CASW_Meatbug::SelectDeadSchedule()
{
	// Adrian - Alread dead (by animation event maybe?)
	// Is it safe to set it to SCHED_NONE?
	if ( m_lifeState == LIFE_DEAD )
		 return SCHED_NONE;

	CleanupOnDeath();
	return SCHED_DIE;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Meatbug::BuildScheduleTestBits()
{
	// UNDONE: this is interfering with interrupting melee behaviors to trigger combat stun behavior
	// Ignore damage if we were recently damaged or we're attacking.
	if ( GetActivity() == ACT_MELEE_ATTACK1 )
	{
		ClearCustomInterruptCondition( COND_LIGHT_DAMAGE );
		ClearCustomInterruptCondition( COND_HEAVY_DAMAGE );
	}

	BaseClass::BuildScheduleTestBits();
}


// only shock damage counts as heavy (and thus causes a flinch even during normal running)
bool CASW_Meatbug::IsHeavyDamage( const CTakeDamageInfo &info )
{
	// Randomly treat all damage as heavy
	if ( info.GetDamageType() & (DMG_BULLET) )
	{
		// Don't randomly flinch if I'm melee attacking
		if ( !HasCondition(COND_CAN_MELEE_ATTACK1) && (RandomFloat() > 0.5) )
		{
			// Randomly forget I've flinched, so that I'll be forced to play a big flinch
			// If this doesn't happen, it means I may not fully flinch if I recently flinched
			if ( RandomFloat() > 0.75 )
			{
				Forget(bits_MEMORY_FLINCHED);
			}

			return true;
		}
	}

	return BaseClass::IsHeavyDamage(info);
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : flDamage - 
//-----------------------------------------------------------------------------
void CASW_Meatbug::UpdateHitTimer( float flDamage )
{
	// No damage = no hit.
	if ( flDamage <= 0.0f )
		return;

	// Do we accumulate hits yet?
	if ( m_flNextHitTime > gpGlobals->curtime )
		return;

	// Check the timer - to see if we accumulate or start.
	if ( m_flHitTimer < gpGlobals->curtime )
	{
		// Start hit count.
		m_nHitCount = 1;
		m_flHitTimer = gpGlobals->curtime + ASW_MEATBUG_HIT_ACCUMULATE_TIME;
	}
	else
	{
		// Increment the hit count.
		++m_nHitCount;

		// If over the threshhold, set condition.
		if ( m_nHitCount >= ASW_MEATBUG_HIT_THRESHHOLD )
		{
			m_flHitTimer = 0.0f;
			m_nHitCount = 0;
			m_flNextHitTime = gpGlobals->curtime + ASW_MEATBUG_NEXT_HIT_TIME;

			m_flNextShootTime = ( m_flLastShootTime + ASW_MEATBUG_NEXT_SHOOT_TIME );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &info - 
// Output : int
//-----------------------------------------------------------------------------
int CASW_Meatbug::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	// If we get hit - start the timer and collect damage taken over the time interval.
	UpdateHitTimer( info.GetDamage() );

	// check to see if we need to update our damage state
	showDamageState();
	return BaseClass::OnTakeDamage_Alive(info);
}


void CASW_Meatbug::showDamageState()
{
  	//how much health do i have	left
	m_flHealthPercent =  100.0f *( (float)m_iHealth / (float)m_iMaxHealth );

	//toggle bodygroups and effects based on meatbugs health percentage
	int nOldState = m_iDamageState;
	if ( m_flHealthPercent >= 75 )
	{
		m_iDamageState = 0;
	}
	else if ( m_flHealthPercent >= 50)
	{
		m_iDamageState = 1;
	}
	else if ( m_flHealthPercent >= 25)
	{
		m_iDamageState = 2;
	}
	else
		m_iDamageState = 3;

	if ( nOldState != m_iDamageState )
	{
		switch ( m_iDamageState )
		{
		case ( 3 ):
			SetBodygroup( 3, 1 );
			DispatchParticleEffect( "meatbug_damage", PATTACH_POINT_FOLLOW, this, "attach_horn_3" );
			DispatchParticleEffect( "meatbug_damage", PATTACH_POINT_FOLLOW, this, "attach_head" );
			//fallthrough
		case ( 2 ):
			SetBodygroup( 2, 1 );
			DispatchParticleEffect( "meatbug_damage", PATTACH_POINT_FOLLOW, this, "attach_horn_1" );
			DispatchParticleEffect( "meatbug_damage", PATTACH_POINT_FOLLOW, this, "attach_horn_2" );
			DispatchParticleEffect( "meatbug_damage", PATTACH_POINT_FOLLOW, this, "attach_shoulder_r" );
			DispatchParticleEffect( "meatbug_damage", PATTACH_POINT_FOLLOW, this, "attach_back" );
			//fallthrough
		case ( 1 ):
			SetBodygroup( 1, 1);
			DispatchParticleEffect( "meatbug_damage", PATTACH_POINT_FOLLOW, this, "attach_horn_1" );
			DispatchParticleEffect( "meatbug_damage", PATTACH_POINT_FOLLOW, this, "attach_shoulder_l" );
			//fallthrough
		case ( 0 ):
			break;
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Meatbug::OverrideCombatConditions()
{
	// The base behavior things we can range attack - can we?
	if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
	{
		if ( m_flNextShootTime >= gpGlobals->curtime )
		{
			ClearCondition( COND_CAN_RANGE_ATTACK1 );
		}
	}
}


//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( asw_meatbug, CASW_Meatbug )

AI_END_CUSTOM_NPC()

