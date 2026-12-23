//===== Copyright (c) Valve Corporation, All rights reserved. =====//
//
//  Purpose: a target that reacts to being touched by an env_portal_laser
//
//==========================================================================//

#include "cbase.h"
#include "point_laser_target.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define DEFAULT_POINT_LASER_CATCHER_MODEL_NAME "models/props/laser_catcher.mdl"
#define DEFAULT_POINT_LASER_RELAY_MODEL_NAME "models/props/laser_receptacle.mdl"

#define LASER_RELAY_PARTICLES "laser_relay_powered"

LINK_ENTITY_TO_CLASS( point_laser_target, CPortalLaserTarget );

BEGIN_DATADESC( CPortalLaserTarget )

DEFINE_FUNCTION( DisableThink ),
DEFINE_FIELD( m_pCatcher,			FIELD_CLASSPTR ),
DEFINE_FIELD( m_bPowered,			FIELD_BOOLEAN ),
DEFINE_KEYFIELD( m_ModelName,		FIELD_MODELNAME, "model" ),

DEFINE_KEYFIELD( m_bTerminalPoint,	FIELD_BOOLEAN, "terminalpoint" ),

DEFINE_OUTPUT( m_OnPowered, "OnPowered" ),
DEFINE_OUTPUT( m_OnUnpowered, "OnUnpowered" ),

END_DATADESC()


#define POINT_LASER_CATCHER_CENTER_MODEL_NAME "models/props/laser_catcher_center.mdl"

#define LASER_CATCHER_CENTER_THICK 15.f
#define LASER_CATCHER_CENTER_WIDTH 20.f

static const Vector vLaserCatcherExtents( 11.f, 11.f, 11.f );
static const Vector vRelayExtents( 10.f, 10.f, 17.f );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaserTarget::Spawn( void )
{
	BaseClass::Spawn();
	AddFlag( FL_OBJECT );
	m_bPowered = false;

	Vector vExtents;
	if ( m_bTerminalPoint )
	{
		CLaserCatcher *pLaserCatcher = assert_cast< CLaserCatcher* >( GetParent() );
		if ( pLaserCatcher && 
			V_strcmp( pLaserCatcher->GetCatcherModelName(), POINT_LASER_CATCHER_CENTER_MODEL_NAME ) == 0 )
		{
			Vector vForward, vRight, vUp;
			pLaserCatcher->GetVectors( &vForward, &vRight, &vUp );
			vExtents = LASER_CATCHER_CENTER_THICK * vForward + LASER_CATCHER_CENTER_WIDTH * ( vRight + vUp );
			vExtents.x = fabs( vExtents.x );
			vExtents.y = fabs( vExtents.y );
			vExtents.z = fabs( vExtents.z );
		}
		else
		{
			vExtents = vLaserCatcherExtents;
		}
	}
	else
	{
		vExtents = vRelayExtents;
	}
	UTIL_SetSize( this, -vExtents, vExtents );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CPortalLaserTarget::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( m_bPowered )
	{
		// Push our turn-off logic into the future
		SetNextThink( gpGlobals->curtime + 0.1f );
		return 0;
	}

	if ( FClassnameIs( info.GetAttacker(), "env_portal_laser" ) )
	{
		m_bPowered = true;
		m_OnPowered.FireOutput( this, this );
		
		// if this target is owned by a catcher then fire the catcher's OnPowered output
		if ( m_pCatcher )
		{
			m_pCatcher->OnPowered();
		}

		SetThink( &CPortalLaserTarget::DisableThink );
		SetNextThink( gpGlobals->curtime + 0.1f );
	}

	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaserTarget::DisableThink( void )
{
	// Send a "disabled" output
	m_bPowered = false;
	m_OnUnpowered.FireOutput( this, this );

	// if this target is owned by a catcher then fire the catcher's OnUnPowered output
	if ( m_pCatcher )
	{
		m_pCatcher->OnUnPowered();
	}

	SetThink( NULL );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortalLaserTarget::IsPowered( void )
{
	if ( m_bPowered )
	{
		return true;
	}

	return false;
}



LINK_ENTITY_TO_CLASS( prop_laser_catcher, CLaserCatcher );

BEGIN_DATADESC( CLaserCatcher )

DEFINE_FIELD( m_pCatcherLaserTarget,	FIELD_CLASSPTR ),
DEFINE_THINKFUNC( AnimateThink ),

DEFINE_FIELD( m_IdleSequence, FIELD_INTEGER ),
DEFINE_FIELD( m_PowerOnSequence, FIELD_INTEGER ),
DEFINE_FIELD( m_iTargetAttachment,	FIELD_INTEGER ),
DEFINE_FIELD( m_iPowerState,	FIELD_INTEGER ),
DEFINE_KEYFIELD( m_bRusted, FIELD_BOOLEAN, "SkinType" ),

DEFINE_OUTPUT( m_OnPowered, "OnPowered" ),
DEFINE_OUTPUT( m_OnUnpowered, "OnUnpowered" ),

END_DATADESC()

//-----------------------------------------------------------------------------
// Purpose: constructor
//-----------------------------------------------------------------------------
CLaserCatcher::CLaserCatcher( void )
			 : m_bRusted( false )
{
	// initialize default powered state
	m_iPowerState = UNPOWERED;
	AddEffects( EF_MARKED_FOR_FAST_REFLECTION );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CLaserCatcher::Precache( void )
{

	PrecacheModel( GetCatcherModelName() );
	PrecacheParticleSystem( LASER_RELAY_PARTICLES );

	PrecacheScriptSound( "prop_laser_catcher.poweron" );
	PrecacheScriptSound( "prop_laser_catcher.poweroff" );
	PrecacheScriptSound( "prop_laser_catcher.powerloop" );

	BaseClass::Precache();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CLaserCatcher::Spawn( void )
{
	Precache();
	BaseClass::Spawn();

	
	SetModel( GetCatcherModelName() );
	
	AddEffects( EF_NORECEIVESHADOW | EF_NOSHADOW );
	SetSolid( SOLID_VPHYSICS );
	SetMoveType( MOVETYPE_VPHYSICS );

	m_IdleSequence = LookupSequence( "idle" );
	m_PowerOnSequence = LookupSequence( "spin");
	m_iTargetAttachment = LookupAttachment( "laser_target" );

	// the catcher must spawn with the playback rate set to zero
	// and the animation set to the PowerOn sequence
	ResetSequence( m_PowerOnSequence );
	SetPlaybackRate( 0 );

	//Set up the skins
	if( m_bRusted )
	{
		m_iOnSkin = 3;
		m_iOffSkin = 2;
	}
	else
	{
		m_iOnSkin = 1;
		m_iOffSkin = 0;
	}

	//Start in the off state
	m_nSkin = m_iOffSkin;

	CreateHelperEntities();
	CreateVPhysics();

	SetFadeDistance( -1.0f, 0.0f );
	SetGlobalFadeScale( 0.0f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CLaserCatcher::CreateVPhysics( void )
{
	VPhysicsInitStatic();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CLaserCatcher::Activate( void )
{
	BaseClass::Activate();

	SetThink( &CLaserCatcher::AnimateThink );
	SetNextThink( gpGlobals->curtime + 0.1f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CLaserCatcher::AnimateThink( void )
{
	if ( PoweringDown() )
	{
		SetPlaybackRate( SpinDown( GetPlaybackRate() ) );
	}
	if ( PoweringUp() )
	{
		SetPlaybackRate( SpinUp( GetPlaybackRate() ) );
	}

	// Update animation
	StudioFrameAdvance();
	DispatchAnimEvents( this );

	SetNextThink( gpGlobals->curtime + 0.1f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CLaserCatcher::UpdateOnRemove( void )
{
	if ( m_pCatcherLaserTarget != NULL )
	{
		UTIL_Remove( m_pCatcherLaserTarget );
	}

	// shut down sounds
	StopSound( "prop_laser_catcher.powerloop");

	StopParticleEffect( this, LASER_RELAY_PARTICLES );

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CLaserCatcher::OnPowered( void )
{
	m_OnPowered.FireOutput( this, this );

	DispatchParticleEffect( LASER_RELAY_PARTICLES, PATTACH_POINT_FOLLOW, this, "particle_emitter" );

	EmitSound( "prop_laser_catcher.poweron" );
	EmitSound( "prop_laser_catcher.powerloop" );
	StopSound( "prop_laser_catcher.poweroff");

	m_iPowerState = POWERING_UP;

	m_nSkin = m_iOnSkin;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CLaserCatcher::OnUnPowered( void )
{
	m_OnUnpowered.FireOutput( this, this );

	StopParticleEffect( this, LASER_RELAY_PARTICLES );

	EmitSound( "prop_laser_catcher.poweroff" );
	StopSound( "prop_laser_catcher.powerloop");
	
	m_iPowerState = POWERING_DOWN;
	
	m_nSkin = m_iOffSkin;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CLaserCatcher::CreateHelperEntities( void )
{
	// create a laser target
	if ( m_pCatcherLaserTarget == NULL )
	{
		Vector vecOrigin;
		GetAttachment( m_iTargetAttachment, vecOrigin, NULL ); // laser target attachment origin

		m_pCatcherLaserTarget = (CPortalLaserTarget *) CreateEntityByName( "point_laser_target" );
		m_pCatcherLaserTarget->SetAbsOrigin( vecOrigin );
		m_pCatcherLaserTarget->SetAbsAngles( GetAbsAngles() );
		m_pCatcherLaserTarget->KeyValue( "terminalpoint", IsTerminalPoint() );
		m_pCatcherLaserTarget->SetParent( this );
		DispatchSpawn( m_pCatcherLaserTarget );

		//tell the newly created target about the catcher that created it
		m_pCatcherLaserTarget->SetCatcher( this );
	}

}

//-----------------------------------------------------------------------------
// Purpose: return catcher model name
//-----------------------------------------------------------------------------
const char *CLaserCatcher::GetCatcherModelName()
{
	return ((m_ModelName.ToCStr() != NULL) && (m_ModelName.ToCStr()[0] != '\0')) ? STRING( m_ModelName ) : DEFAULT_POINT_LASER_CATCHER_MODEL_NAME;
}

//-----------------------------------------------------------------------------
// Purpose: the catcher is a terminal
//-----------------------------------------------------------------------------
bool CLaserCatcher::IsTerminalPoint()
{
	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CLaserCatcher::SpinDown( float flSpinRate )
{
	//
	// Adjust to new speed
	//
	float flNewSpinRate = fabs( flSpinRate ) - 0.1;
	if ( flNewSpinRate <= 0 )
	{
		flNewSpinRate = 0;
		m_iPowerState = UNPOWERED;
	}

	return flNewSpinRate;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CLaserCatcher::SpinUp( float flSpinRate )
{
	//
	// Adjust to new speed
	//
	float flNewSpinRate = fabs( flSpinRate ) + 0.1;
	if ( flNewSpinRate >= 1 )
	{
		flNewSpinRate = 1;
		m_iPowerState = POWERING_UP;
	}

	return flNewSpinRate;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CLaserCatcher::PoweringDown( void )
{
	return ( m_iPowerState == POWERING_DOWN );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CLaserCatcher::PoweringUp( void )
{
	return ( m_iPowerState == POWERING_UP );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CLaserCatcher::OnRestore( void )
{
	BaseClass::OnRestore();

	if( m_pCatcherLaserTarget )
	{
		//relink the target with the catcher that created it
		m_pCatcherLaserTarget->SetCatcher( this );
		
		// if the target is powered play the powered sound
		if ( m_pCatcherLaserTarget->IsPowered() )
		{
			EmitSound( "prop_laser_catcher.powerloop" );
			DispatchParticleEffect( LASER_RELAY_PARTICLES, PATTACH_POINT_FOLLOW, this, "particle_emitter" );
		}
	}

}
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
LINK_ENTITY_TO_CLASS( prop_laser_relay, CLaserRelay );

BEGIN_DATADESC( CLaserRelay )
END_DATADESC()

//-----------------------------------------------------------------------------
// Purpose: return catcher model name
//-----------------------------------------------------------------------------
const char *CLaserRelay::GetCatcherModelName()
{
	return ((m_ModelName.ToCStr() != NULL) && (m_ModelName.ToCStr()[0] != '\0')) ? STRING( m_ModelName ) : DEFAULT_POINT_LASER_RELAY_MODEL_NAME;
}

//-----------------------------------------------------------------------------
// Purpose: the relay is not a terminal
//-----------------------------------------------------------------------------
bool CLaserRelay::IsTerminalPoint()
{
	return false;
}
