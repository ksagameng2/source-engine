#include "cbase.h"
#include "asw_boomer_fast.h"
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

ConVar	asw_boomer_fast_explode_damage( "asw_boomer_fast_explode_damage","30");
ConVar	asw_boomer_fast_explode_radius( "asw_boomer_fast_explode_radius","175");

int ACT_BOOMER_EXPLODE;
int AE_BOOMER_EXPLODE;
float CASW_Boomer_Fast::s_fNextPainSoundTime = 0;

IMPLEMENT_SERVERCLASS_ST(CASW_Boomer_Fast, DT_ASW_Boomer_Fast)
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( asw_boomer_fast, CASW_Boomer_Fast );

void CASW_Boomer_Fast::Spawn( void )
{
	Precache();

	SetMoveType( MOVETYPE_STEP );
	SetFlexWeight( "shrunk", 1 );

	BaseClass::Spawn();	

	SetBloodColor( BLOOD_COLOR_GREEN );

	m_nDeathStyle = kDIE_INSTAGIB;
}

void CASW_Boomer_Fast::SetAlienQuality( ENPCQuality_t quality )
{
	BaseClass::SetAlienQuality( quality );

	if ( GetAlienQuality() > NPC_QUALITY_NORMAL )
	{
		SetModelScale( 0.6 );
	}
	else
	{
		SetModelScale( 0.5 );
	}
}

void CASW_Boomer_Fast::Precache( void )
{
	BaseClass::Precache();

	PrecacheModel( "models/aliens/boomer/boomer.mdl" );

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
	PrecacheModel( "models/aliens/boomer/boomer.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_1.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_2.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_3.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_4.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_5.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_6.mdl" );
	PrecacheModel( "models/aliens/meatbugFast_gibs/meatbugFast_gib_7.mdl" );
}

void CASW_Boomer_Fast::AlertSound()
{
	EmitSound("MiniMeatbug.Alert");
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack hit sound
//-----------------------------------------------------------------------------
void CASW_Boomer_Fast::AttackHitSound( void )
{
	EmitSound( "MiniMeatbug.AttackHit" );
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack miss sound
//-----------------------------------------------------------------------------
void CASW_Boomer_Fast::AttackMissSound( void )
{
	// Play a random attack miss sound
	EmitSound( "MiniMeatbug.AttackMiss" );
}

void CASW_Boomer_Fast::PainSound( const CTakeDamageInfo &info )
{
	if (gpGlobals->curtime > m_fNextPainSound && gpGlobals->curtime > s_fNextPainSoundTime)
	{		
		m_fNextPainSound = gpGlobals->curtime + 0.5f;
		s_fNextPainSoundTime = gpGlobals->curtime + 1.0f;
		EmitSound("MiniMeatbug.Pain");
	}
}

void CASW_Boomer_Fast::AttackSound()
{
	EmitSound( "MiniMeatbug.Attack" );
}

void CASW_Boomer_Fast::IdleSound()
{
	if( GetState() == NPC_STATE_IDLE && random->RandomFloat( 0, 1 ) == 0 )
	{
		// Moan infrequently in IDLE state.
		return;
	}

	EmitSound( "MiniMeatbug.Idle" );
}

void CASW_Boomer_Fast::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "MiniMeatbug.Die" );
}

//-----------------------------------------------------------------------------
// Purpose: Sound of a footstep
//-----------------------------------------------------------------------------
void CASW_Boomer_Fast::FootstepSound( bool fRightFoot )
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
void CASW_Boomer_Fast::FootscuffSound( bool fRightFoot )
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

Activity CASW_Boomer_Fast::NPC_TranslateActivity( Activity baseAct )
{
	if ( baseAct == ACT_MELEE_ATTACK1 )
	{
			Speak( CAI_Concept("BoomerInflating") );
			SetRenderColor( 255, 128, 128 );
			return (Activity)ACT_BOOMER_EXPLODE;
	}


	return BaseClass::NPC_TranslateActivity( baseAct );
}

void CASW_Boomer_Fast::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->event == AE_BOOMER_EXPLODE )
	{
		BoomerExplode( vec3_origin );
		return;
	}
}

void CASW_Boomer_Fast::BoomerExplode( Vector vDir )
{

	UTIL_ASW_ScreenShake( GetAbsOrigin(), 12.5, 75.0, .5, 325, SHAKE_START );
	float flBoomerFastExplodeDamage = ModifyDamageByLevel( asw_boomer_fast_explode_damage.GetFloat() * m_flMultDamage );
	ASWGameRules()->RadiusDamage( CTakeDamageInfo( this, this, flBoomerFastExplodeDamage , DMG_BLAST ), GetAbsOrigin(), asw_boomer_fast_explode_radius.GetFloat(), CLASS_NONE, NULL, true );
	CTakeDamageInfo tempInfo = CTakeDamageInfo ( this, this, GetHealth(), DMG_BLAST );

}																																						

// the little meat bugs pop when shot
void CASW_Boomer_Fast::Event_Killed( const CTakeDamageInfo &info )
{
	EmitSound ( "MiniMeatbug.Die" );
	BaseClass::Event_Killed( info );
	BoomerExplode( vec3_origin );	
}


//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( asw_boomer_fast, CASW_Boomer_Fast )


DECLARE_ACTIVITY( ACT_BOOMER_EXPLODE )
DECLARE_ANIMEVENT( AE_BOOMER_EXPLODE )

AI_END_CUSTOM_NPC()