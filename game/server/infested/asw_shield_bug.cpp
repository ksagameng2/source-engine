#include "cbase.h"
#include "asw_shield_bug.h"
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
#include "asw_ai_behavior.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_shield_bug, CASW_Shield_Bug );

IMPLEMENT_SERVERCLASS_ST( CASW_Shield_Bug, DT_ASW_Shield_Bug )
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Shield_Bug )
DEFINE_EMBEDDEDBYREF( m_pExpresser ),
END_DATADESC()

//-----------------------------------------------------------------------------
// Purpose:	
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CASW_Shield_Bug::Spawn( void )
{
	BaseClass::Spawn();

	m_ShieldParam = CAI_ASW_Behavior::GetSymbol( "SHIELD_UP" );
	SetIdealState( NPC_STATE_ALERT );
}
	   

//-----------------------------------------------------------------------------
// Purpose:	
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CASW_Shield_Bug::Precache( void )
{
	BaseClass::Precache();	

	PrecacheModel( "models/aliens/drone_gibs/droneGib1.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib2.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib5.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib7.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib9.mdl" );
}


//-----------------------------------------------------------------------------
// Purpose:	
// Input:	
// Output:	
//-----------------------------------------------------------------------------
float CASW_Shield_Bug::MaxYawSpeed( void )
{
	if ( GetActivity() == ACT_STRAFE_LEFT || GetActivity() == ACT_STRAFE_RIGHT )
	{
		return 0.0f;
	}

	if ( GetActivity() == ACT_SPINAROUND )
	{
		return 12.0f * GetMovementSpeedModifier() * 2.0f;
	}

	return 12.0f * GetMovementSpeedModifier();
}


//-----------------------------------------------------------------------------
// Purpose:	
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CASW_Shield_Bug::HandleAnimEvent( animevent_t *pEvent )
{
	BaseClass::HandleAnimEvent( pEvent );
}


//-----------------------------------------------------------------------------
// Purpose:	
// Input:	
// Output:	
//-----------------------------------------------------------------------------
int CASW_Shield_Bug::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	if ( GetBehaviorParam( m_ShieldParam ) == 1 )
	{
		Vector		vRightNPC, vForwardNPC;
		AngleVectors( GetAbsAngles(), &vForwardNPC, &vRightNPC, NULL );

		Vector vForwardEnemy = GetAbsOrigin() - info.GetDamagePosition();
		vForwardEnemy.z = 0.0f;
		vForwardEnemy.NormalizeInPlace();

//		UTIL_AddDebugLine( GetAbsOrigin(), GetAbsOrigin() + vForwardNPC * 300.0f, true, false );
//		UTIL_AddDebugLine( info.GetDamagePosition(), info.GetDamagePosition() + vForwardEnemy * 300.0f, true, false );

		float		flResult = vForwardNPC.Dot( vForwardEnemy );
		if ( flResult < 0.0f )
		{	// we are in front
			flResult = vRightNPC.Dot( vForwardEnemy );
			if ( flResult >= -0.8f && flResult <= 0.8f )
			{	// we are within an arm
				SendBehaviorEvent( info.GetAttacker(), BEHAVIOR_EVENT_DEFLECTED_DAMAGE, ( int )info.GetDamage(), true );
				return 0;
			}
		}
	}

	SendBehaviorEvent( info.GetAttacker(), BEHAVIOR_EVENT_TOOK_DAMAGE, ( int )info.GetDamage(), true );

	return BaseClass::OnTakeDamage_Alive( info );
}

//-----------------------------------------------------------------------------
// Purpose:	
// Input:	
// Output:	
//-----------------------------------------------------------------------------
int CASW_Shield_Bug::SelectDeadSchedule()
{
	if ( m_lifeState == LIFE_DEAD )
	{
		 return SCHED_NONE;
	}

	CleanupOnDeath();

	return SCHED_DIE;
}


//-----------------------------------------------------------------------------
// Purpose:	
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CASW_Shield_Bug::BuildScheduleTestBits()
{
	// Ignore damage if we were recently damaged or we're attacking.
	if ( GetActivity() == ACT_MELEE_ATTACK1 )
	{
		ClearCustomInterruptCondition( COND_LIGHT_DAMAGE );
		ClearCustomInterruptCondition( COND_HEAVY_DAMAGE );
	}

	BaseClass::BuildScheduleTestBits();
}


//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( asw_shield_bug, CASW_Shield_Bug )

AI_END_CUSTOM_NPC()

