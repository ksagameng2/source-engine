//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Handle particles and effects for the tractor beam projector
//
//==========================================================================//

#include "cbase.h"
#include "c_baseprojector.h"
#include "particle_property.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

const int NUM_EMITTER_POINTS = 3;
static Vector g_vTractorBeamColorForward( 32, 70, 255 );
static Vector g_vTractorBeamColorReverse( 255, 60, 10 );

class C_PropTractorBeamProjector : public C_BaseProjector
{
public:
	DECLARE_CLASS( C_PropTractorBeamProjector, C_BaseProjector );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	virtual void	Spawn( void );
	virtual void	ClientThink( void );
	virtual void	UpdateOnRemove( void );

	static void RecvProxy_LinearForce( const CRecvProxyData *pData, void *pStruct, void *pOut );
	static void RecvProxy_Enabled( const CRecvProxyData *pData, void *pStruct, void *pOut );

	float CalculateRotationPose( void );
	float CalculateArmaturePose( void );

	virtual void OnToolStartRecording( void );

protected:
	
	void	CreateEffect( void );
	void	UpdateEffect( void );
	void	StopEffect( void );

	float	m_flLinearForce;
	Vector	m_vEndPos;
	bool	m_bEffectsActive;
	bool	m_bActivated;
	bool	m_bNoEmitterParticles;

	// Armature info
	float	m_flArmatureStart;
	float	m_flArmatureTarget;
	float	m_flArmatureDuration;
	float	m_flArmatureStartTime;

	// Rotation info
	float	m_flRotationStart;
	float	m_flRotationTarget;
	float	m_flRotationDuration;
	float	m_flRotationStartTime;

	CUtlReference<CNewParticleEffect> m_hEmitterEffect[NUM_EMITTER_POINTS];
};

#define BASE_ROT_UNITS	120.0f
void C_PropTractorBeamProjector::RecvProxy_LinearForce( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	C_PropTractorBeamProjector *pBeam = (C_PropTractorBeamProjector *) pStruct;
	Assert( pBeam );

	// See if we've changed
	float flLinearForce = pData->m_Value.m_Float;
	if( pBeam->m_flLinearForce != flLinearForce )
	{
		pBeam->m_flLinearForce = flLinearForce;

		if( pBeam->m_bEnabled )
		{
			// Setup our rotation values
			pBeam->m_flRotationStart = pBeam->CalculateRotationPose();
			pBeam->m_flRotationStartTime = gpGlobals->curtime;
			pBeam->m_flRotationDuration = 0.25f;
			pBeam->m_flRotationTarget = ( pBeam->m_flLinearForce / BASE_ROT_UNITS );

			// Setup our armature values
			pBeam->m_flArmatureStart = pBeam->CalculateArmaturePose();
			pBeam->m_flArmatureTarget = ( pBeam->m_flLinearForce > 0.0f ) ? 1.0f : 0.0f;
			pBeam->m_flArmatureDuration = 0.75f;
			pBeam->m_flArmatureStartTime = gpGlobals->curtime;

			// Update our effect parameters
			pBeam->UpdateEffect();
		}
	}
}

void C_PropTractorBeamProjector::RecvProxy_Enabled( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	C_PropTractorBeamProjector *pBeam = (C_PropTractorBeamProjector *) pStruct;
	Assert( pBeam );

	// See if we've changed
	bool bEnabled = (bool) ( pData->m_Value.m_Int == 1 );
	if( pBeam->m_bEnabled != bEnabled )
	{
		pBeam->m_bEnabled= bEnabled;

		// Handle turning off
		if ( bEnabled )
		{
			// Setup our rotation values
			pBeam->m_flRotationStart = pBeam->CalculateRotationPose();
			pBeam->m_flRotationStartTime = gpGlobals->curtime;
			pBeam->m_flRotationDuration = 0.25f;
			pBeam->m_flRotationTarget = ( pBeam->m_flLinearForce / BASE_ROT_UNITS );

			// Setup our armature values
			pBeam->m_flArmatureStart = pBeam->CalculateArmaturePose();
			pBeam->m_flArmatureTarget = ( pBeam->m_flLinearForce > 0.0f ) ? 1.0f : 0.0f;
			pBeam->m_flArmatureDuration = 0.75f;
			pBeam->m_flArmatureStartTime = gpGlobals->curtime;

			// Start our particles back up
			if ( pBeam->m_bEffectsActive == false && pBeam->m_bActivated )
			{
				pBeam->CreateEffect();
			}
		}
		else
		{
			// Setup our rotation values
			pBeam->m_flRotationStart = pBeam->CalculateRotationPose();
			pBeam->m_flRotationStartTime = gpGlobals->curtime;
			pBeam->m_flRotationDuration = 1.5f;
			pBeam->m_flRotationTarget = 0.0f;

			// Setup our armature values
			pBeam->m_flArmatureStart = pBeam->CalculateArmaturePose();
			pBeam->m_flArmatureTarget = 0.5f;
			pBeam->m_flArmatureDuration = 1.5f;
			pBeam->m_flArmatureStartTime = gpGlobals->curtime;

			// Stop our particles
			pBeam->StopEffect();
		}
	}

	// Starting disabled. Make sure we don't animate
	if( !pBeam->m_bActivated && !pBeam->m_bEnabled )
	{
		// Setup our rotation values
		pBeam->m_flRotationStart = pBeam->CalculateRotationPose();
		pBeam->m_flRotationStartTime = gpGlobals->curtime;
		pBeam->m_flRotationDuration = 0.0f;
		pBeam->m_flRotationTarget = 0.0f;

		// Setup our armature values
		pBeam->m_flArmatureStart = pBeam->CalculateArmaturePose();
		pBeam->m_flArmatureTarget = 0.5f;
		pBeam->m_flArmatureDuration = 0.0f;
		pBeam->m_flArmatureStartTime = gpGlobals->curtime;		
	}
}


IMPLEMENT_CLIENTCLASS_DT( C_PropTractorBeamProjector, DT_PropTractorBeamProjector, CPropTractorBeamProjector )
	RecvPropFloat( RECVINFO( m_flLinearForce ), 0, C_PropTractorBeamProjector::RecvProxy_LinearForce ),
	RecvPropVector(	RECVINFO( m_vEndPos ) ),
	RecvPropInt( RECVINFO( m_bEnabled ), 0, C_PropTractorBeamProjector::RecvProxy_Enabled ),
	RecvPropBool( RECVINFO( m_bNoEmitterParticles ) ),
END_RECV_TABLE()

// We're going to predict all direction changes on the client-side
BEGIN_PREDICTION_DATA( C_PropTractorBeamProjector ) 
	DEFINE_PRED_FIELD( m_flPlaybackRate, FIELD_FLOAT, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_flCycle, FIELD_FLOAT, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
END_PREDICTION_DATA()

//-----------------------------------------------------------------------------
// Purpose: Spawn the entity and setup particles
//-----------------------------------------------------------------------------
void C_PropTractorBeamProjector::Spawn( void )
{
	BaseClass::Spawn();

	SetNextClientThink( CLIENT_THINK_ALWAYS );

	m_bEffectsActive = false;
	m_bActivated = false;
	m_bNoEmitterParticles = true;
}

//-----------------------------------------------------------------------------
// Purpose: Clean up
//-----------------------------------------------------------------------------
void C_PropTractorBeamProjector::UpdateOnRemove( void )
{
	StopEffect();

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
// Purpose: Setup our effect on spawn
//-----------------------------------------------------------------------------
void C_PropTractorBeamProjector::CreateEffect( void )
{
	// Kill any old effects
	StopEffect();

	if( !m_bNoEmitterParticles )
	{
		char *pAttachmentNames[NUM_EMITTER_POINTS] = { "emitter1", "emitter2", "emitter3" };

		for ( int i = 0; i < NUM_EMITTER_POINTS; i++ )
		{
			if ( m_hEmitterEffect[i] )
			{
				ParticleProp()->StopEmission( m_hEmitterEffect[i], false, false, false, true );
				m_hEmitterEffect[i] = NULL;
			}

			// For each attachment point, add a particle system
			m_hEmitterEffect[i] = ParticleProp()->Create( "tractor_beam_arm", PATTACH_POINT_FOLLOW, pAttachmentNames[i] );
			if ( m_hEmitterEffect[i] )
			{
				ParticleProp()->AddControlPoint( m_hEmitterEffect[i], 1, this, PATTACH_ABSORIGIN );
				ParticleProp()->AddControlPoint( m_hEmitterEffect[i], 2, this, PATTACH_ABSORIGIN );
			
				Vector color = ( m_flLinearForce < 0.0f ) ? g_vTractorBeamColorReverse : g_vTractorBeamColorForward;

				// Set the color based on our direction
				m_hEmitterEffect[i]->SetControlPoint( 1, color );
			
				Vector vVelocity = Forward() * m_flLinearForce;
				m_hEmitterEffect[i]->SetControlPoint( 2, vVelocity );
			}
		}
	}

	// Always succeed here
	m_bEffectsActive = true;
}

//-----------------------------------------------------------------------------
// Purpose: Update direction and color of the effect
//-----------------------------------------------------------------------------
void C_PropTractorBeamProjector::UpdateEffect( void )
{
	for ( int i = 0; i < NUM_EMITTER_POINTS; i++ )
	{
		if ( m_hEmitterEffect[i] )
		{
			Vector color = ( m_flLinearForce < 0.0f ) ? g_vTractorBeamColorReverse : g_vTractorBeamColorForward;

			// Set the color based on our direction
			m_hEmitterEffect[i]->SetControlPoint( 1, color );

			Vector vVelocity = Forward() * m_flLinearForce;
			m_hEmitterEffect[i]->SetControlPoint( 2, vVelocity );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Stop our particle effects
//-----------------------------------------------------------------------------
void C_PropTractorBeamProjector::StopEffect( void )
{
	for ( int i = 0; i < NUM_EMITTER_POINTS; i++ )
	{
		if ( m_hEmitterEffect[i] )
		{
			ParticleProp()->StopEmission( m_hEmitterEffect[i], false, false, false, true );
			m_hEmitterEffect[i] = NULL;
		}
	}

	// Mark us as inactive
	m_bEffectsActive = false;
}

//-----------------------------------------------------------------------------
// Purpose: Figure out where the armatures are at any point
//-----------------------------------------------------------------------------
void C_PropTractorBeamProjector::ClientThink( void )
{
	// Start up our effects
	if ( m_bEnabled && m_bEffectsActive == false && m_flLinearForce != 0.0f && gpGlobals->curtime > 0.5f )
	{
		CreateEffect();
		m_bActivated = true;
	}

	// Update the pose params for the armature
	float flArmPose = CalculateArmaturePose();
	int nPoseParam = LookupPoseParameter( "reversal" ); // FIXME: Cache this!
	SetPoseParameter( nPoseParam, flArmPose );

	// Update the rotation direction
	float flAnimSpeed = CalculateRotationPose();
	SetPlaybackRate( flAnimSpeed );

	UpdateClientSideAnimation();
}

//-----------------------------------------------------------------------------
// Purpose: Figure out where the armatures are at any point
//-----------------------------------------------------------------------------
float C_PropTractorBeamProjector::CalculateRotationPose( void )
{
	// Early out if we're already through our transition period
	if ( gpGlobals->curtime > ( m_flRotationStartTime + m_flRotationDuration ) )
		return m_flRotationTarget;

	// Calculate where we are in the rotation
	float flRotationPose = SimpleSplineRemapVal( gpGlobals->curtime, 
		m_flRotationStartTime, m_flRotationStartTime + m_flRotationDuration,
		m_flRotationStart, m_flRotationTarget );

	// Now clamp it after the fact
	float flForcePerc = ( m_flLinearForce / BASE_ROT_UNITS );
	bool bNegativeForce = ( flForcePerc < 0.0f );

	if ( flForcePerc == 0.0f )
		return flRotationPose;

	if ( bNegativeForce )
	{
		if ( flRotationPose < flForcePerc )
			flRotationPose = flForcePerc;
	}
	else
	{
		if ( flRotationPose > flForcePerc )
			flRotationPose = flForcePerc;
	}

	return flRotationPose;
}

//-----------------------------------------------------------------------------
// Purpose: Figure out where the armatures are at any point
//-----------------------------------------------------------------------------
float C_PropTractorBeamProjector::CalculateArmaturePose( void )
{
	// Early out if we're already through our transition period
	if ( gpGlobals->curtime > ( m_flArmatureStartTime + m_flArmatureDuration) )
		return m_flArmatureTarget;

	// Calculate where we are in the rotation
	float flArmPose = SimpleSplineRemapVal( gpGlobals->curtime, 
		m_flArmatureStartTime, m_flArmatureStartTime + m_flArmatureDuration,
		m_flArmatureStart, m_flArmatureTarget);

	return clamp( flArmPose, 0.0f, 1.0f );
}

void C_PropTractorBeamProjector::OnToolStartRecording( void )
{
	BaseClass::OnToolStartRecording();
	if( m_bEffectsActive )
	{
		CreateEffect(); //recreate the effect to catch the particle systems
	}
}
