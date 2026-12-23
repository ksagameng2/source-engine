//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Tripwire laser that fires a rocket when crossed 
//
//===============================================================================

#include "cbase.h"
#include "c_baseanimating.h"
#include "beam_shared.h"
#include "c_portal_beam_helper.h"

#define TRIPWIRE_LASER_RANGE 8192
#define TRIPWIRE_END_POINT_PULSE_SIZE 25.0f

// these should technically be in a shared file.. make
// sure they stay in sync with the server
#define TRIPWIRE_BEAM_TEXTURE "effects/bluelaser1.vmt"
#define TRIPWIRE_ENDPOINT_TEXTURE "sprites/light_glow03.vmt" 


class C_PropRocketTripwire : public C_BaseAnimating 
{
public:
	DECLARE_CLASS( C_PropRocketTripwire, C_BaseAnimating );
	DECLARE_CLIENTCLASS();

	C_PropRocketTripwire( void );
	virtual ~C_PropRocketTripwire( void );

	virtual void	Spawn( void );
	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );

	virtual ITraceFilter*	GetBeamTraceFilter( void );


private:
	C_PortalBeamHelper m_beamHelper;
	int		m_nBeamEndpointTexture;
	int		m_iMuzzleAttachment;
	bool	m_bDrawBeams;

	EHANDLE	m_hRocket;  // tracks the rocket fired by the turret
	

	CTraceFilterSimpleClassnameList m_filterBeams;
};


IMPLEMENT_CLIENTCLASS_DT( C_PropRocketTripwire, DT_PropRocketTripwire, CPropRocketTripwire )

RecvPropInt( RECVINFO( m_iMuzzleAttachment ) ),
RecvPropInt( RECVINFO( m_nBeamEndpointTexture ) ),
RecvPropBool( RECVINFO( m_bDrawBeams ) ),
RecvPropEHandle( RECVINFO( m_hRocket ) ),

END_RECV_TABLE()


C_PropRocketTripwire::C_PropRocketTripwire( void )
: m_filterBeams( this, COLLISION_GROUP_DEBRIS )
{
	m_filterBeams.AddClassnameToIgnore( "projected_wall_entity" );
	m_filterBeams.AddClassnameToIgnore( "point_laser_target" );
	m_filterBeams.AddClassnameToIgnore( "player" );
	m_filterBeams.SetCollisionGroup( COLLISION_GROUP_NONE );
}

C_PropRocketTripwire::~C_PropRocketTripwire( void )
{
}

void C_PropRocketTripwire::Spawn( void )
{
	SetThink( &C_PropRocketTripwire::ClientThink );
	SetNextClientThink( CLIENT_THINK_ALWAYS );

	CBeam* pBeamTemplate = CBeam::BeamCreate( TRIPWIRE_BEAM_TEXTURE, 0.1f );
	pBeamTemplate->SetHaloTexture( m_nBeamEndpointTexture );
	pBeamTemplate->SetColor( 100, 100, 255 );
	pBeamTemplate->SetBrightness( 100 );
	pBeamTemplate->SetNoise( 0 );
	pBeamTemplate->SetWidth( 2.f );
	pBeamTemplate->SetEndWidth( 2.f );
	pBeamTemplate->SetScrollRate( 0 );
	pBeamTemplate->SetFadeLength( 0 );
	pBeamTemplate->SetHaloScale( 16.0f );
	pBeamTemplate->SetCollisionGroup( COLLISION_GROUP_NONE );
	pBeamTemplate->SetBeamFlag( FBEAM_REVERSED );
	//pBeamTemplate->SetStartEntity( this );
	pBeamTemplate->SetScrollRate( 0 );
	pBeamTemplate->SetHaloScale( TRIPWIRE_END_POINT_PULSE_SIZE );
	m_beamHelper.Init( pBeamTemplate );

	BaseClass::Spawn();
}

void C_PropRocketTripwire::ClientThink( void )
{
	if ( !IsBoneAccessAllowed() )
	{
		return;
	}

	Vector vecMuzzle;
	QAngle angMuzzleDir;
	GetAttachment( m_iMuzzleAttachment, vecMuzzle, angMuzzleDir );

	Vector vecAimDir;
	AngleVectors ( angMuzzleDir, &vecAimDir );

	// Trace to find an endpoint (so the beam draws through portals)
	if ( m_hRocket )
	{
		m_filterBeams.SetPassEntity( m_hRocket );
	}
	else
	{
		m_filterBeams.SetPassEntity( NULL );
	}

	unsigned int fMask = (MASK_SHOT & ~(CONTENTS_WINDOW|CONTENTS_GRATE));
	m_beamHelper.UpdatePoints( vecMuzzle, vecMuzzle + vecAimDir * TRIPWIRE_LASER_RANGE, fMask, &m_filterBeams );

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

void C_PropRocketTripwire::OnDataChanged( DataUpdateType_t updateType )
{
	// Draw the beam if the server says they should be drawn
	if ( m_bDrawBeams )
	{
		m_beamHelper.TurnOn();
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
	else
	{
		m_beamHelper.TurnOff();
		SetNextClientThink( CLIENT_THINK_NEVER );
	}

	BaseClass::OnDataChanged( updateType );
}

ITraceFilter* C_PropRocketTripwire::GetBeamTraceFilter( void )
{
	return &m_filterBeams;
}