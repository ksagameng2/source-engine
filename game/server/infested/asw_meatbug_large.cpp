#include "cbase.h"
#include "asw_meatbug_Large.h"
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

ConVar	asw_meatbug_large_damage( "asw_meatbug_large_damage","30");

IMPLEMENT_SERVERCLASS_ST(CASW_Meatbug_Large, DT_ASW_Meatbug_Large)
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( asw_meatbug_large, CASW_Meatbug_Large );

void CASW_Meatbug_Large::Spawn( void )
{
	Precache();
	BaseClass::Spawn();	
	SetModel( "models/aliens/meatbug/meatbug_melee.mdl" );

	// turn on the shell
	SetBodygroup ( 1, 0 );
	SetHullType( HULL_HUMAN );
	//m_bGibber = false;
}

void CASW_Meatbug_Large::SetAlienQuality( ENPCQuality_t quality )
{
	BaseClass::SetAlienQuality( quality );

	if ( GetAlienQuality() > NPC_QUALITY_NORMAL )
	{
		SetModelScale( 1.6 );
	}
	else
	{
		SetModelScale( 1.5 );
	}
}

void CASW_Meatbug_Large::Precache( void )
{
	BaseClass::Precache();

	BaseClass::Precache();
	PrecacheParticleSystem( "meatbug_death" );
	PrecacheModel( "models/aliens/meatbug/meatbug_melee.mdl" );
	PrecacheScriptSound( "Meatbug.FootstepRight" );
	PrecacheScriptSound( "Meatbug.FootstepLeft" );
	PrecacheScriptSound( "Meatbug.FootstepLeft" );
	PrecacheScriptSound( "Meatbug.ScuffRight" );
	PrecacheScriptSound( "Meatbug.ScuffLeft" );
	PrecacheScriptSound( "Meatbug.AttackHit" );
	PrecacheScriptSound( "Meatbug.AttackMiss" );
	PrecacheScriptSound( "Meatbug.Pain" );
	PrecacheScriptSound( "Meatbug.Die" );
	PrecacheScriptSound( "Meatbug.Alert" );
	PrecacheScriptSound( "Meatbug.Idle" );
	PrecacheScriptSound( "Meatbug.Attack" );
}

float CASW_Meatbug_Large::GetMeatbugMeleeDamage ( )
{
	float flMeatbugDamage = asw_meatbug_large_damage.GetFloat() * m_flMultDamage;

	return ASWGameRules()->ModifyDamageByLevel( flMeatbugDamage, GetLevel() );
}

Activity CASW_Meatbug_Large::NPC_TranslateActivity( Activity baseAct )
{
	//never run
	if ( baseAct == ACT_RUN )
	{
		return ACT_WALK;
	}

	//make them only kick, never swipe
	if ( baseAct == ACT_MELEE_ATTACK1  )
	{
		return ACT_MELEE_ATTACK2;
	}
	return BaseClass::NPC_TranslateActivity( baseAct);
}

AI_BEGIN_CUSTOM_NPC( asw_meatbug_large, CASW_Meatbug_Large )
AI_END_CUSTOM_NPC()
