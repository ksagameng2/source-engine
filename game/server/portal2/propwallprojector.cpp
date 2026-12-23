//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=====================================================================================//

#include "cbase.h"					// for pch
#include "propwallprojector.h"	// header for class def
#include "info_placement_helper.h"	// we make a placement helper at the endpoint of the first projected wall
#include "soundenvelope.h"
#include "projected_entity_ambient_sound_proxy.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_DATADESC( CPropWallProjector )
	DEFINE_SOUNDPATCH( m_pAmbientSound ),
	DEFINE_SOUNDPATCH( m_pAmbientMusic ),
	DEFINE_FIELD( m_hAmbientSoundProxy, FIELD_EHANDLE )
END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_wall_projector, CPropWallProjector );

char CPropWallProjector::s_AmbientBridgeMusic[64] = { '\0' };

#define PORTAL_WALL_PROJECTOR_MODEL_NAME "models/props/wall_emitter.mdl"

CPropWallProjector::CPropWallProjector()
	: m_pAmbientSound( NULL ),
	  m_pAmbientMusic( NULL ),
	  m_hAmbientSoundProxy( NULL )
{
}

CPropWallProjector::~CPropWallProjector()
{
	// Destroy the sound
	if( m_pAmbientSound )
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
		controller.Shutdown( m_pAmbientSound );
		controller.SoundDestroy( m_pAmbientSound );
	}

	// Stop the ambient music
	if( m_pAmbientMusic )
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
		controller.Shutdown( m_pAmbientMusic );
		controller.SoundDestroy( m_pAmbientMusic );
	}

	// Remove sound proxy entity
	if( m_hAmbientSoundProxy != NULL )
		UTIL_Remove( m_hAmbientSoundProxy );
}

void CPropWallProjector::Spawn( void )
{
	BaseClass::Spawn();

	Precache();

	SetModel( PORTAL_WALL_PROJECTOR_MODEL_NAME );
	SetSolid( SOLID_VPHYSICS );

	// Use an ambient sound proxy
	if( m_hAmbientSoundProxy == NULL )
		m_hAmbientSoundProxy = ProjectedEntityAmbientSoundProxy::Create( this );

	AddEffects( EF_MARKED_FOR_FAST_REFLECTION );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropWallProjector::Precache( void )
{
	// Precache the  model
	PrecacheModel( PORTAL_WALL_PROJECTOR_MODEL_NAME );

	// Precache the sounds
	PrecacheScriptSound( "VFX.BridgeGlow" );

	if( V_stristr( STRING( gpGlobals->mapname ), "puzzlemaker" ) )
	{
		V_snprintf( s_AmbientBridgeMusic, sizeof( s_AmbientBridgeMusic ), "music.ctc_lbout" );
	}
	else
	{
		V_snprintf( s_AmbientBridgeMusic, sizeof( s_AmbientBridgeMusic ), "music.%s_lbout", STRING( gpGlobals->mapname ) );
	}
	HSOUNDSCRIPTHASH tempMusicHash = PrecacheScriptSound( s_AmbientBridgeMusic );
	if( tempMusicHash == SOUNDEMITTER_INVALID_HASH )
	{
		V_snprintf( s_AmbientBridgeMusic, sizeof( s_AmbientBridgeMusic ), "music.sp_all_maps_lbout" );
		tempMusicHash = PrecacheScriptSound( s_AmbientBridgeMusic );
		Assert( tempMusicHash != SOUNDEMITTER_INVALID_HASH );
	}
}

void CPropWallProjector::Project()
{
	BaseClass::Project();
	
	if( !m_pAmbientSound )
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
		CReliableBroadcastRecipientFilter filter;

		m_pAmbientSound = controller.SoundCreate( filter, m_hAmbientSoundProxy->entindex(), "VFX.BridgeGlow" );
		controller.Play( m_pAmbientSound, VOL_NORM, PITCH_NORM );
	}

	// Start the ambient music
	if( !m_pAmbientMusic )
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
		CReliableBroadcastRecipientFilter filter;
		m_pAmbientMusic = controller.SoundCreate( filter, m_hAmbientSoundProxy->entindex(), s_AmbientBridgeMusic );
		controller.Play( m_pAmbientMusic, VOL_NORM, PITCH_NORM );
	}
}

void CPropWallProjector::Shutdown()
{
	BaseClass::Shutdown();

	// Stop the ambient sound
	if( m_pAmbientSound )
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
		controller.Shutdown( m_pAmbientSound );
		controller.SoundDestroy( m_pAmbientSound );
		m_pAmbientSound = NULL;
	}

	// Stop the ambient music
	if( m_pAmbientMusic )
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
		controller.Shutdown( m_pAmbientMusic );
		controller.SoundDestroy( m_pAmbientMusic );
		m_pAmbientMusic = NULL;
	}
}

CBaseProjectedEntity * CPropWallProjector::CreateNewProjectedEntity( void )
{
	return CProjectedWallEntity::CreateNewInstance();
}