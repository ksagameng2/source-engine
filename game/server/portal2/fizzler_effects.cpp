//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Attaches to a fizzling entity to simulate the physical and graphical
//			effects.
//=============================================================================//

#include "cbase.h"
#include "fizzler_effects.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar fizzler_fx_model_end_scale("fizzler_fx_model_end_scale", "0.001f", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY);
ConVar fizzler_fx_model_scale_end_time_offset("fizzler_fx_model_scale_end_time_offset", "0.5f", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY);
ConVar fizzler_fx_model_scale_start_delay_time("fizzler_fx_model_scale_start_delay_time", "1.0f", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY);
const int DISSOLVE_ANIMATION_SEQUENCE = 1;

LINK_ENTITY_TO_CLASS( env_fizzler_effects, FizzlerEffects );

BEGIN_DATADESC( FizzlerEffects )
	DEFINE_THINKFUNC( FizzleThink )
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( FizzlerEffects, DT_FizzlerEffects )
END_SEND_TABLE()

FizzlerEffects::FizzlerEffects()
	: m_ElapsedAnimationTime(0.0f),
	  m_ScaleStarted( false )
{
}

FizzlerEffects* FizzlerEffects::Create( CBaseEntity* pAttachTo )
{
	FizzlerEffects* pFizzlerEffects = assert_cast<FizzlerEffects*>( CreateEntityByName("env_fizzler_effects") );

	if( pFizzlerEffects )
	{
		// Attach to the entity and spawn
		pFizzlerEffects->AttachToEntity( pAttachTo );
		pFizzlerEffects->Spawn();

		// Play the dissolve sound
		pAttachTo->DispatchResponse( "TLK_DISSOLVESCREAM" );

		CBaseAnimating* pDissolvingAnimating = pAttachTo->GetBaseAnimating();
		if( pDissolvingAnimating )
		{
			pDissolvingAnimating->AddFlag( FL_DISSOLVING );
			pDissolvingAnimating->SetEffectEntity( pFizzlerEffects );

			// Play the dissolve fizzler effects animation
			pDissolvingAnimating->ResetSequence( DISSOLVE_ANIMATION_SEQUENCE );
		}
	}

	return pFizzlerEffects;
}

void FizzlerEffects::Spawn()
{
	BaseClass::Spawn();

	SetThink( &FizzlerEffects::FizzleThink );
	SetNextThink( gpGlobals->curtime );
}

void FizzlerEffects::AttachToEntity( CBaseEntity* pAttachTo )
{
	// The fizzler effects entity follows the entity around on the server.
	SetParent( pAttachTo );
	SetLocalOrigin( vec3_origin );
	SetLocalAngles( vec3_angle );
}

void FizzlerEffects::FizzleThink()
{
	CBaseAnimating* pDissolving = GetMoveParent() ? GetMoveParent()->GetBaseAnimating() : NULL;
	if( pDissolving == NULL )
	{
		UTIL_Remove( this );
	}
	else
	{
		m_ElapsedAnimationTime += pDissolving->GetAnimTimeInterval();

		const float scaleDelayTime = fizzler_fx_model_scale_start_delay_time.GetFloat();
		if( !m_ScaleStarted && m_ElapsedAnimationTime >= scaleDelayTime )
		{
			// Make the bones of entity scale down nonhierarchically over the duration of its fizzler effects sequence
			pDissolving->SetModelScale( fizzler_fx_model_end_scale.GetFloat(), pDissolving->SequenceDuration() - fizzler_fx_model_scale_end_time_offset.GetFloat() - scaleDelayTime, NONHIERARCHICAL_MODEL_SCALE );
			m_ScaleStarted = true;
		}

		pDissolving->SetCollisionGroup( COLLISION_GROUP_DISSOLVING );
		pDissolving->StudioFrameAdvance();
		if( pDissolving->IsSequenceFinished() )
		{
			UTIL_Remove( pDissolving );
			UTIL_Remove( this );
		}
		else
		{
			SetNextThink( gpGlobals->curtime );
		}
	}
}
