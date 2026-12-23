#include "cbase.h"
#include "asw_drone.h"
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

extern ConVar sk_asw_drone_damage;
extern ConVar asw_drone_gib_chance;
extern ConVar asw_drone_yaw_speed_attacking;
extern ConVar asw_drone_yaw_speed;
extern ConVar asw_drone_acceleration;
extern ConVar asw_drone_auto_speed_scale;
extern ConVar asw_alien_hurt_speed;
extern ConVar asw_drone_yaw_speed_attackprep;

LINK_ENTITY_TO_CLASS( asw_drone, CASW_Drone );

IMPLEMENT_SERVERCLASS_ST( CASW_Drone, DT_ASW_Drone )
	
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Drone )
DEFINE_EMBEDDEDBYREF( m_pExpresser ),
END_DATADESC()

void CASW_Drone::Spawn( void )
{
	m_bWeakBehind = true;	// drone is always weak from behind
	m_nDeathStyle = RandomFloat() < asw_drone_gib_chance.GetFloat() ? kDIE_INSTAGIB : kDIE_TUMBLEGIB;

	// tint the model
	color32 c_droneColors[] = 
	{
		{ 243, 233, 213, 255 },		
		{ 241, 240, 214, 255 },    
		{ 235, 244, 210, 255 },		
		{ 255, 255, 215, 255 },		
		{ 255, 247, 200, 255 },
		{ 200, 198, 165, 255 },
	};

	int index = random->RandomInt( 0, ( sizeof ( c_droneColors ) / sizeof ( c_droneColors[0] ) ) - 1  );
	m_clrRender.Set( c_droneColors[ index ] );

	BaseClass::Spawn();

	UTIL_SetSize(this, Vector(-17,-17,0), Vector(17,17,69));

	SetIdealState( NPC_STATE_ALERT );
}
	   

void CASW_Drone::Precache( void )
{
	BaseClass::Precache();	

	PrecacheScriptSound( "ASW_Drone.FootstepSoft" );

	PrecacheScriptSound( "ASW_Drone.Land" );
	PrecacheScriptSound( "ASW_Drone.Pain" );
	PrecacheScriptSound( "ASW_Drone.Alert" );
	PrecacheScriptSound( "ASW_Drone.Death" );
	PrecacheScriptSound( "ASW_Drone.Attack" );
	PrecacheScriptSound( "ASW_Drone.Swipe" );

	PrecacheScriptSound( "ASW_Drone.GibSplat" );
	PrecacheScriptSound( "ASW_Drone.GibSplatLight" );
	PrecacheScriptSound( "ASW_Drone.GibSplatQuiet" );

	PrecacheModel( "models/aliens/drone_gibs/droneGib1.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib2.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib5.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib7.mdl" );
	PrecacheModel( "models/aliens/drone_gibs/droneGib9.mdl" );
}


float CASW_Drone::MaxYawSpeed( void )
{
	// TODO: Move slow movement into a common place (GetMovementSpeedModifier()?)
	float flSlowScale = ShouldMoveSlow() ? 0.5f : 1.0f;

	// get any other speed modifiers we have
	flSlowScale = ASW_CONCAT_SPEED_MUL( flSlowScale );

	if (GetActivity() == ACT_MELEE_ATTACK1)	// slow turning when actually swiping
		return asw_drone_yaw_speed_attacking.GetFloat() * flSlowScale;

	if ( IsCurSchedule( SCHED_ASW_ALIEN_MELEE_ATTACK1 ) || IsCurSchedule( SCHED_ASW_ALIEN_SLOW_MELEE_ATTACK1 ) )	// faster turning while trying to face our enemy
		return asw_drone_yaw_speed_attackprep.GetFloat() * flSlowScale;

	return asw_drone_yaw_speed.GetFloat() * flSlowScale;
}

//-----------------------------------------------------------------------------
// Purpose: A scalar to apply to base (walk/run) speeds.
//-----------------------------------------------------------------------------
float CASW_Drone::GetMovementSpeedModifier()
{
	float flBoost = 1.0f;
	switch (ASWGameRules()->GetSkillLevel())
	{
		case 4: flBoost *= asw_alien_speed_scale_insane.GetFloat(); break;
		case 3: flBoost *= asw_alien_speed_scale_hard.GetFloat(); break;
		case 2: flBoost *= asw_alien_speed_scale_normal.GetFloat(); break;
		default: flBoost *= asw_alien_speed_scale_easy.GetFloat(); break;
	}

	return BaseClass::GetMovementSpeedModifier() * flBoost;
}

float CASW_Drone::GetIdealAccel() const
{
	// our drone goes FASTER
	return GetIdealSpeed() * asw_drone_acceleration.GetFloat();
}

// allow the NPC to modify automovement
bool CASW_Drone::ModifyAutoMovement( Vector &vecNewPos )
{
	// melee auto movement on the drones seems way too fast
	float fFactor = asw_drone_auto_speed_scale.GetFloat();
	CAI_ASW_Behavior *pCurrent = GetPrimaryASWBehavior();
	if ( ShouldMoveSlow() && !( pCurrent && pCurrent->Classify() == BEHAVIOR_CLASS_FLINCH ) )
	{
		fFactor *= asw_alien_hurt_speed.GetFloat() * 0.1f;
	}
	Vector vecRelPos = vecNewPos - GetAbsOrigin();
	vecRelPos *= fFactor;
	vecNewPos = GetAbsOrigin() + vecRelPos;
	return true;
}

bool CASW_Drone::CanBePushedAway()
{
	// if doing stationary, well telegraphed melee attacks then don't get pushed away during them
	bool bMeleeAttack = ( IsCurSchedule( SCHED_ASW_ALIEN_MELEE_ATTACK1, false ) || IsCurSchedule( SCHED_ASW_ALIEN_SLOW_MELEE_ATTACK1, false ) );
		// DRONETODO
		//|| IsCurSchedule( SCHED_DRONE_POUNCE ) );

	if ( bMeleeAttack )
	{
		return false;
	}

	return true;
	// DRONETODO
	//return !( IsCurSchedule( SCHED_DRONE_BURROW_WAIT, false ) || IsCurSchedule( SCHED_DRONE_WAIT_FOR_CLEAR_UNBORROW, false )
		//|| IsCurSchedule( SCHED_DRONE_BURROW_OUT, false ) || IsCurSchedule( SCHED_DRONE_FEEDING, false ) );
}

bool CASW_Drone::ShouldMoveSlow() const
{
	return ( gpGlobals->curtime < m_fHurtSlowMoveTime );
}

void CASW_Drone::HandleAnimEvent( animevent_t *pEvent )
{
	/*
	if ( pEvent->event == AE_ALIEN_MELEE_HIT1 )
	{
		float flDamage = ModifyDamageByLevel( sk_asw_drone_damage.GetFloat() );
		CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_melee_damage );
		CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_melee_damage_scale );
		flDamage = MAX( flDamage, 1.0f );

		MeleeAttack( ASW_DRONE_MELEE1_RANGE, flDamage, QAngle( 20.0f, 0.0f, -12.0f ), Vector( -250.0f, 1.0f, 1.0f ) );
		return;
	}

	if ( pEvent->event == AE_DALIEN_MELEE_HIT2 )
	{
		float flDamage = ModifyDamageByLevel( sk_asw_drone_damage.GetFloat() );
		CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_melee_damage );
		CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_melee_damage_scale );
		flDamage = MAX( flDamage, 1.0f );

		MeleeAttack( ASW_DRONE_MELEE1_RANGE, flDamage, QAngle( 20.0f, 0.0f, 0.0f ), Vector( -350.0f, 1.0f, 1.0f ) );
		return;
	}	

	if ( pEvent->event == AE_DRONE_MELEE1_SOUND )
	{
		EmitSound( "ASW_Drone.Attack" );
		return;
	}

	if ( pEvent->event == AE_DRONE_MELEE2_SOUND )
	{
		EmitSound( "ASW_Drone.Attack" );
		return;
	}

	if ( pEvent->event == AE_DRONE_MOUTH_BLEED )
	{
		Vector vecOrigin, vecDir;
		if (GetAttachment( LookupAttachment("mouth") , vecOrigin, &vecDir ))
			UTIL_ASW_BloodDrips( vecOrigin+vecDir*3, vecDir, BLOOD_COLOR_RED, 6 );
		return;
	}

	if ( pEvent->event == AE_DRONE_ALERT_SOUND )
	{
		EmitSound( "ASW_Drone.Alert" );
		return;
	}

	if ( pEvent->event == AE_DRONE_BURROW_OUT )
	{
		RemoveEffects( EF_NODRAW );
		RemoveFlag( FL_NOTARGET );
		return;
	}

	if (pEvent->event == AE_DRONE_SHADOW_ON)
	{
		RemoveEffects( EF_NOSHADOW );
		return;
	}
	*/

	BaseClass::HandleAnimEvent( pEvent );
}

void CASW_Drone::Event_Killed( const CTakeDamageInfo &info )
{
	CTakeDamageInfo newInfo( info );

	trace_t tr;
	UTIL_TraceLine( GetAbsOrigin() + Vector( 0, 0, 16 ), GetAbsOrigin() - Vector( 0, 0, 64 ), MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
	UTIL_DecalTrace( &tr, "GreenBloodBig" );

	BaseClass::Event_Killed( newInfo );
}

Activity CASW_Drone::NPC_TranslateActivity( Activity eNewActivity )
{
	//if ( eNewActivity == ACT_MELEE_ATTACK1 )
	//{
		//return (Activity) ACT_DRONE_STANDING_MELEE;
	//}

	return BaseClass::NPC_TranslateActivity(eNewActivity);
}

bool CASW_Drone::FCanCheckAttacks()
{
	if ( GetNavType() == NAV_CLIMB || GetNavType() == NAV_JUMP )
	{
		return false;
	}

	return true;
}


int CASW_Drone::SelectDeadSchedule()
{
	if ( m_lifeState == LIFE_DEAD )
	{
		 return SCHED_NONE;
	}

	CleanupOnDeath();

	return SCHED_DIE;
}


void CASW_Drone::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();
}

// =========================================
// Sounds
// =========================================
void CASW_Drone::PainSound( const CTakeDamageInfo &info )
{
	// sounds for pain and death are defined in the npc_tier_tables excel sheet
	// they are called from the asw_alien base class (m_fNextPainSound is handled there)
	BaseClass::PainSound(info);
	//m_fNextPainSound = gpGlobals->curtime + 0.1f;
}

void CASW_Drone::DeathSound( const CTakeDamageInfo &info )
{
	BaseClass::DeathSound(info);
	EmitSound( "ASW_Drone.GibSplat" );
}

void CASW_Drone::AlertSound()
{
	EmitSound( "ASW_Drone.Alert" );
}

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( asw_drone, CASW_Drone )

AI_END_CUSTOM_NPC()

