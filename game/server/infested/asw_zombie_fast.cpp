#include "cbase.h"
#include "asw_zombie_fast.h"
#include "npcevent.h"
#include "asw_marine.h"
#include "asw_util_shared.h"
#include "asw_gamerules.h"
#include "asw_shareddefs.h"
#include "ai_squad.h"
#include "asw_fx_shared.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar	asw_zombie_Fast_health( "asw_zombie_Fast_health","20");

int ACT_MEATBUG_FAST_RUN;

LINK_ENTITY_TO_CLASS( asw_zombie_fast, CASW_Zombie_Fast );

void CASW_Zombie_Fast::Spawn( void )
{
	
	Precache();
	BaseClass::Spawn();	
	SetModel( "models/zombie/fast.mdl" );
	// shrink it model scale
	SetModelScale( 0.6 );
	// turn off the shell
	SetBodygroup ( 1, 3 );
	SetHullType( HULL_HUMAN );
	//m_iHealth	= ASWGameRules()->ModifyAlienHealthBySkillLevel(asw_zombie_Fast_health.GetFloat());
	m_iHealth = 30.0f;
	SetMaxHealth( m_iHealth );

}

void CASW_Zombie_Fast::Precache( void )
{
	BaseClass::Precache();

	PrecacheModel( "models/zombie/fast.mdl" );
	PrecacheScriptSound( "MiniMeatbug.FootstepRight" );
	PrecacheScriptSound( "MiniMeatbug.FootstepLeft" );
	PrecacheScriptSound( "MiniMeatbug.FootstepLeft" );
	PrecacheScriptSound( "MiniMeatbug.ScuffRight" );
	PrecacheScriptSound( "MiniMeatbug.ScuffLeft" );
	PrecacheScriptSound( "MiniMeatbug.AttackHit" );
	PrecacheScriptSound( "MiniMeatbug.AttackMiss" );
	PrecacheScriptSound( "MiniMeatbug.Pain" );
	PrecacheScriptSound( "MiniMeatbug.Die" );
	PrecacheScriptSound( "MiniMeatbug.Alert" );
	PrecacheScriptSound( "MiniMeatbug.Idle" );
	PrecacheScriptSound( "MiniMeatbug.Attack" );
	PrecacheParticleSystem( "meatbugFast_death" );
}

void CASW_Zombie_Fast::AlertSound()
{
	EmitSound("MiniMeatbug.Alert");
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack hit sound
//-----------------------------------------------------------------------------
void CASW_Zombie_Fast::AttackHitSound( void )
{
	EmitSound( "MiniMeatbug.AttackHit" );
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack miss sound
//-----------------------------------------------------------------------------
void CASW_Zombie_Fast::AttackMissSound( void )
{
	// Play a random attack miss sound
	EmitSound( "MiniMeatbug.AttackMiss" );
}

void CASW_Zombie_Fast::PainSound( const CTakeDamageInfo &info )
{
	if (gpGlobals->curtime > m_fNextPainSound && gpGlobals->curtime > s_fNextPainSoundTime)
	{		
		m_fNextPainSound = gpGlobals->curtime + 0.5f;
		s_fNextPainSoundTime = gpGlobals->curtime + 1.0f;
		EmitSound("MiniMeatbug.Pain");
	}
}

void CASW_Zombie_Fast::AttackSound()
{
	EmitSound( "MiniMeatbug.Attack" );
}

void CASW_Zombie_Fast::IdleSound()
{
	if( GetState() == NPC_STATE_IDLE && random->RandomFloat( 0, 1 ) == 0 )
	{
		// Moan infrequently in IDLE state.
		return;
	}

	EmitSound( "MiniMeatbug.Idle" );
}

void CASW_Zombie_Fast::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "MiniMeatbug.Die" );
}

//-----------------------------------------------------------------------------
// Purpose: Sound of a footstep
//-----------------------------------------------------------------------------
void CASW_Zombie_Fast::FootstepSound( bool fRightFoot )
{
	if( fRightFoot )
	{
		EmitSound(  "MiniMeatbug.FootstepRight" );
	}
	else
	{
		EmitSound( "MiniMeatbug.FootstepLeft" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Sound of a foot sliding/scraping
//-----------------------------------------------------------------------------
void CASW_Zombie_Fast::FootscuffSound( bool fRightFoot )
{
	if( fRightFoot )
	{
		EmitSound( "MiniMeatbug.ScuffRight" );
	}
	else
	{
		EmitSound( "MiniMeatbug.ScuffLeft" );
	}
}


// the little meat bugs pop when shot
void CASW_Zombie_Fast::Event_Killed( const CTakeDamageInfo &info )
{
	Vector vPos;
	QAngle ang;
	GetAttachment( "attach_explosion", vPos, ang );
	
	DispatchParticleEffect( "meatbugFast_death", vPos, ang );
	EmitSound ( "MiniMeatbug.Die" );
	
	CTakeDamageInfo tempInfo = info;
	tempInfo.AddDamageType( DMG_REMOVENORAGDOLL );

	BaseClass::Event_Killed(tempInfo);
	
}


