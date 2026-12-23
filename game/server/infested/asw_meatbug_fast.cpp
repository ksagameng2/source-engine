#include "cbase.h"
#include "asw_meatbug_fast.h"
#include "npcevent.h"
#include "asw_marine.h"
#include "asw_util_shared.h"
#include "asw_gamerules.h"
#include "asw_shareddefs.h"
#include "ai_squad.h"
#include "asw_fx_shared.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"
#include "world.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar	asw_meatbug_fast_damage( "asw_meatbug_fast_damage","3");

IMPLEMENT_SERVERCLASS_ST(CASW_Meatbug_Fast, DT_ASW_Meatbug_Fast)
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( asw_meatbug_fast, CASW_Meatbug_Fast );


void CASW_Meatbug_Fast::Spawn( void )
{
	Precache();

	SetMoveType( MOVETYPE_STEP );
	SetModel( "models/aliens/meatbug/meatbug_melee.mdl" );

	BaseClass::Spawn();	

	SetBloodColor( BLOOD_COLOR_GREEN );

	SetBodygroup ( 1, 3 );

	NPCInit();
	m_flDistTooFar = 9999999.0f;	

	//m_bGibber = false;
}

void CASW_Meatbug_Fast::SetAlienQuality( ENPCQuality_t quality )
{
	BaseClass::SetAlienQuality( quality );

	if ( GetAlienQuality() > NPC_QUALITY_NORMAL )
	{
		SetModelScale( 0.8 );
	}
	else
	{
		SetModelScale( 0.7 );
	}
}

void CASW_Meatbug_Fast::Precache( void )
{
	BaseClass::Precache();

	PrecacheModel( "models/aliens/meatbug/meatbug_melee.mdl" );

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

	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_1.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_2.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_3.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_4.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_5.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_6.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_7.mdl" );
}

void CASW_Meatbug_Fast::AlertSound()
{
	EmitSound("MiniMeatbug.Alert");
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack hit sound
//-----------------------------------------------------------------------------
void CASW_Meatbug_Fast::AttackHitSound( void )
{
	EmitSound( "MiniMeatbug.AttackHit" );
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack miss sound
//-----------------------------------------------------------------------------
void CASW_Meatbug_Fast::AttackMissSound( void )
{
	// Play a random attack miss sound
	EmitSound( "MiniMeatbug.AttackMiss" );
}

void CASW_Meatbug_Fast::PainSound( const CTakeDamageInfo &info )
{
#if 0
	if (gpGlobals->curtime > m_fNextPainSound && gpGlobals->curtime > s_fNextPainSoundTime)
	{		
		m_fNextPainSound = gpGlobals->curtime + 0.5f;
		s_fNextPainSoundTime = gpGlobals->curtime + 1.0f;
		EmitSound("MiniMeatbug.Pain");
	}
#endif
}

void CASW_Meatbug_Fast::AttackSound()
{
	EmitSound( "MiniMeatbug.Attack" );
}

void CASW_Meatbug_Fast::IdleSound()
{
	if( GetState() == NPC_STATE_IDLE && random->RandomFloat( 0, 1 ) == 0 )
	{
		// Moan infrequently in IDLE state.
		return;
	}

	EmitSound( "MiniMeatbug.Idle" );
}

void CASW_Meatbug_Fast::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "MiniMeatbug.Die" );
}

//-----------------------------------------------------------------------------
// Purpose: Sound of a footstep
//-----------------------------------------------------------------------------
void CASW_Meatbug_Fast::FootstepSound( bool fRightFoot )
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
void CASW_Meatbug_Fast::FootscuffSound( bool fRightFoot )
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

float CASW_Meatbug_Fast::GetMeatbugMeleeDamage ( )
{
	float flMeatbugDamage = asw_meatbug_fast_damage.GetFloat() * m_flMultDamage;
	return ASWGameRules()->ModifyDamageByLevel( flMeatbugDamage, GetLevel() );
}

Activity CASW_Meatbug_Fast::NPC_TranslateActivity( Activity baseAct )
{
	return BaseClass::NPC_TranslateActivity( baseAct );
}

AI_BEGIN_CUSTOM_NPC( asw_meatbug_fast, CASW_Meatbug_Fast )
AI_END_CUSTOM_NPC()
