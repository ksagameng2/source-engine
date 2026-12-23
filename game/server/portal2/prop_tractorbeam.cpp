//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//

#include "cbase.h"					// for pch
#include "soundenvelope.h"
#include "prop_tractorbeam.h"
#include "portal_util_shared.h"
#include "saverestore_utlvector.h"	// save restore vector member
#include "info_placement_helper.h"	// we make a placement helper at the endpoint of the first projected wall
#include "trigger_tractorbeam.h"
#include "projected_entity_ambient_sound_proxy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define TRACTOR_BEAM_PROJECTOR_MODEL_NAME "models/props/tractor_beam_emitter.mdl"
#define TRACTOR_BEAM_PROJECTOR_128_MODEL_NAME "models/props_ingame/tractor_beam_128.mdl"
#define BASE_ROT_UNITS	120.0f

char CPropTractorBeamProjector::s_AmbientBeamMusic[64] = { '\0' };

//------------------------------------------------------------------------------
// Save/load
//------------------------------------------------------------------------------
BEGIN_DATADESC( CPropTractorBeamProjector )

	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetLinearForce", InputSetLinearForce ),
	
	DEFINE_KEYFIELD( m_flLinearForce,	FIELD_FLOAT, "linearForce" ),
	DEFINE_KEYFIELD( m_bNoEmitterParticles, FIELD_BOOLEAN, "noemitterparticles" ),
	DEFINE_KEYFIELD( m_bUse128Model, FIELD_BOOLEAN, "use128model" ),
	DEFINE_SOUNDPATCH( m_sndMechanical ),
	DEFINE_SOUNDPATCH( m_sndAmbientSound ),
	DEFINE_SOUNDPATCH( m_sndAmbientMusic ),
	DEFINE_FIELD( m_hAmbientSoundProxy, FIELD_EHANDLE )

END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_tractor_beam, CPropTractorBeamProjector );

IMPLEMENT_SERVERCLASS_ST( CPropTractorBeamProjector, DT_PropTractorBeamProjector )
	SendPropExclude( "DT_BaseProjector", "m_bEnabled" ),

	SendPropFloat( SENDINFO( m_flLinearForce ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_vEndPos), 0, SPROP_NOSCALE ),
	SendPropBool( SENDINFO( m_bEnabled ) ),
	SendPropBool( SENDINFO( m_bNoEmitterParticles ) ),
END_SEND_TABLE()

CPropTractorBeamProjector::CPropTractorBeamProjector()
	: m_sndMechanical( NULL ),
	  m_sndAmbientMusic( NULL ),
	  m_hAmbientSoundProxy( NULL ),
	  m_bUse128Model( false )
{
}

CPropTractorBeamProjector::~CPropTractorBeamProjector()
{
	CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
	if( m_sndMechanical )
	{
		controller.Shutdown( m_sndMechanical );
		controller.SoundDestroy( m_sndMechanical );
	}

	// Stop the ambient music
	if( m_sndAmbientMusic )
	{
		controller.Shutdown( m_sndAmbientMusic );
		controller.SoundDestroy( m_sndAmbientMusic );
	}

	// Remove sound proxy entity
	if( m_hAmbientSoundProxy != NULL )
		UTIL_Remove( m_hAmbientSoundProxy );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropTractorBeamProjector::Spawn( void )
{
	BaseClass::Spawn();

	Precache();

	AddEffects( EF_MARKED_FOR_FAST_REFLECTION );
	if ( m_bUse128Model )
	{
		SetModel( TRACTOR_BEAM_PROJECTOR_128_MODEL_NAME );
	}
	else
	{
		SetModel( TRACTOR_BEAM_PROJECTOR_MODEL_NAME );
	}
	SetSolid( SOLID_VPHYSICS );

	// FIXME: This is just a raw reference, make this a better system!
	ResetSequence( 2 );

	// Let the client drive our animations
	UseClientSideAnimation();

	// Use an ambient sound proxy
	if( m_hAmbientSoundProxy == NULL )
		m_hAmbientSoundProxy = ProjectedEntityAmbientSoundProxy::Create( this );

	// Never let crucial game components fade out!
	SetFadeDistance( -1.0f, 0.0f );
	SetGlobalFadeScale( 0.0f );

	// Never have a shadow because we're always set into the wall
	AddEffects( EF_NOSHADOW );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropTractorBeamProjector::Precache( void )
{
	// Precache the model
	if ( m_bUse128Model )
	{
		PrecacheModel( TRACTOR_BEAM_PROJECTOR_128_MODEL_NAME );
	}
	else
	{
		PrecacheModel( TRACTOR_BEAM_PROJECTOR_MODEL_NAME );
	}

	PrecacheParticleSystem( "tractor_beam_arm" );
	PrecacheParticleSystem( "tractor_beam_core" );
	PrecacheScriptSound( "VFX.TbeamEmitterSpinLp" );
	PrecacheScriptSound( "VFX.TBeamPosPolarity" );
	PrecacheScriptSound( "VFX.TBeamNegPolarity" );

	V_snprintf( s_AmbientBeamMusic, sizeof( s_AmbientBeamMusic ), "music.%s_tbout", STRING( gpGlobals->mapname ) );
	HSOUNDSCRIPTHASH tempMusicHash = PrecacheScriptSound( s_AmbientBeamMusic );
	if( tempMusicHash == SOUNDEMITTER_INVALID_HASH )
	{
		V_snprintf( s_AmbientBeamMusic, sizeof( s_AmbientBeamMusic ), "music.sp_all_maps_tbout" );
		tempMusicHash = PrecacheScriptSound( s_AmbientBeamMusic );
		Assert( tempMusicHash != SOUNDEMITTER_INVALID_HASH );
	}

	// Precache for triggers
	UTIL_PrecacheOther( "trigger_tractorbeam" );
}

//-----------------------------------------------------------------------------
// Purpose: Create the proper intermediate entity
//-----------------------------------------------------------------------------
CBaseProjectedEntity *CPropTractorBeamProjector::CreateNewProjectedEntity( void )
{
	return CProjectedTractorBeamEntity::CreateNewInstance();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropTractorBeamProjector::InputSetLinearForce( inputdata_t &indata )
{
	// Change the force we'll propagate to our projected entities
	m_flLinearForce = indata.value.Float();

	if ( m_flLinearForce == 0.0f )
	{
		EnableProjection( false );
		m_vEndPos = vec3_origin;
	}
	else if( m_bEnabled )
	{
		// Reproject at this point
		Project();
	}
}

void CPropTractorBeamProjector::Project( void )
{
	BaseClass::Project();
	// Remember the end point
	m_vEndPos = m_hFirstChild->GetEndPoint();

	// Play the mechanical spinning sound
	CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

	if( !m_sndMechanical )
	{
		EmitSound_t ep;
		ep.m_nChannel = CHAN_STATIC;
		ep.m_pSoundName = "VFX.TbeamEmitterSpinLp";
		ep.m_flVolume = 1.0f;
		ep.m_SoundLevel = SNDLVL_NORM;
		ep.m_pOrigin = &GetAbsOrigin();

		CPASFilter filter( GetAbsOrigin() );
		m_sndMechanical = controller.SoundCreate( filter, entindex(), ep );
	}
	controller.Play( m_sndMechanical, 0.1f, PITCH_NORM );
	controller.SoundChangeVolume( m_sndMechanical, VOL_NORM, 0.75f );

	Assert( m_hAmbientSoundProxy != NULL );

	// Start the ambient music
	if( !m_sndAmbientMusic )
	{
		CReliableBroadcastRecipientFilter filter;
		m_sndAmbientMusic = controller.SoundCreate( filter, m_hAmbientSoundProxy->entindex(), s_AmbientBeamMusic );
	}
	controller.Play( m_sndAmbientMusic, VOL_NORM, PITCH_NORM );

	// Start the ambient sound
	{
		char const* soundName = IsReversed() ? "VFX.TBeamNegPolarity" : "VFX.TBeamPosPolarity";
		bool shouldPlaySound = true;

		// See if the sound is already playing
		if( m_sndAmbientSound )
		{
			CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

			// If the wrong sound is playing, stop it
			if( V_strcmp( STRING( controller.SoundGetScriptName( m_sndAmbientSound ) ), soundName ) != 0 )
			{
				controller.Shutdown( m_sndAmbientSound );
				controller.SoundDestroy( m_sndAmbientSound );
				m_sndAmbientSound = NULL;
			}
			// Otherwise, no need to start it again
			else
			{
				shouldPlaySound = false;
			}
		}

		if( shouldPlaySound )
		{
			CReliableBroadcastRecipientFilter filter;

			m_sndAmbientSound = controller.SoundCreate( filter, m_hAmbientSoundProxy->entindex(), soundName );
			controller.Play( m_sndAmbientSound, VOL_NORM, PITCH_NORM );
		}
	}
}

bool CPropTractorBeamProjector::IsReversed() const
{
	return GetLinearForce() < 0.0f;
}

void CPropTractorBeamProjector::Shutdown()
{
	BaseClass::Shutdown();

	CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
	if( m_sndMechanical )
	{
		controller.SoundFadeOut( m_sndMechanical, 1.5f, false );
	}

	// Stop the ambient music
	if( m_sndAmbientMusic )
	{
		controller.Shutdown( m_sndAmbientMusic );
		controller.SoundDestroy( m_sndAmbientMusic );
		m_sndAmbientMusic = NULL;
	}

	// Stop the ambient sound
	if( m_sndAmbientSound )
	{
		controller.Shutdown( m_sndAmbientSound );
		controller.SoundDestroy( m_sndAmbientSound );
		m_sndAmbientSound = NULL;
	}
}
