//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "beam_shared.h"

#define HOVER_TURRET_PORTAL_EYE_ATTACHMENT 1
#define HOVER_TURRET_PORTAL_LASER_ATTACHMENT 2
#define HOVER_TURRET_PORTAL_LASER_RANGE 8192

#define HOVER_TURRET_PORTAL_END_POINT_PULSE_SCALE 4.0f

#define HOVER_TURRET_LASER_OFF 0
#define HOVER_TURRET_LASER_ON 1
#define HOVER_TURRET_LASER_FIRING 2



class C_NPC_Hover_Turret : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_Hover_Turret, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

	virtual ~C_NPC_Hover_Turret( void );

	virtual void	Spawn( void );
	virtual void	ClientThink( void );

	bool	IsLaserOn( void ) { return m_pBeam != NULL; }
	void	LaserOff( void );
	void	LaserOn( void );
	float	LaserEndPointSize( void );

private:
	CBeam	*m_pBeam;

//	bool	m_bOutOfAmmo;
	int		m_iLastLaserState;
	int		m_iLaserState;
	int		m_sLaserHaloSprite;
	float	m_fPulseOffset;
	float	m_flLastUpdateTime;

	float	m_bBeamFlickerOff;
	float	m_fBeamFlickerTime;

};


IMPLEMENT_CLIENTCLASS_DT( C_NPC_Hover_Turret, DT_NPC_HoverTurret, CNPC_HoverTurret )

//	RecvPropBool( RECVINFO( m_bLaserOn ) ),
	RecvPropInt( RECVINFO( m_iLaserState ) ),
	RecvPropInt( RECVINFO( m_sLaserHaloSprite ) ),

END_RECV_TABLE()


C_NPC_Hover_Turret::~C_NPC_Hover_Turret( void )
{
	LaserOff();
	if ( m_pBeam )
	{
		m_pBeam->Remove();
	}
}


void C_NPC_Hover_Turret::Spawn( void )
{
	SetThink( &C_NPC_Hover_Turret::ClientThink );
	SetNextClientThink( CLIENT_THINK_ALWAYS );

	m_pBeam = NULL;

	m_fPulseOffset = RandomFloat( 0.0f, 2.0f * M_PI );

	m_bBeamFlickerOff = false;
	m_fBeamFlickerTime = 0.0f;

	BaseClass::Spawn();
}

void C_NPC_Hover_Turret::ClientThink( void )
{
	//if ( m_fBeamFlickerTime < gpGlobals->curtime )
	//{
	//	m_fBeamFlickerTime = gpGlobals->curtime + RandomFloat( 0.05f, 0.3f );
	//	m_bBeamFlickerOff = !m_bBeamFlickerOff;
	//}

	if ( ( m_iLaserState > HOVER_TURRET_LASER_OFF ) /*&& !m_bBeamFlickerOff*/ )
		LaserOn();
	else
		LaserOff();
}

void C_NPC_Hover_Turret::LaserOff( void )
{
	if( m_pBeam )
	{
		m_pBeam->AddEffects( EF_NODRAW );
	}
}

void C_NPC_Hover_Turret::LaserOn( void )
{
	if ( !IsBoneAccessAllowed() )
	{
		LaserOff();
		return;
	}

	Vector vecMuzzle;
	QAngle angMuzzleDir;
	GetAttachment( HOVER_TURRET_PORTAL_LASER_ATTACHMENT, vecMuzzle, angMuzzleDir );

	Vector vecEye;
	QAngle angEyeDir;
	GetAttachment( HOVER_TURRET_PORTAL_EYE_ATTACHMENT, vecEye, angEyeDir );

	Vector vecMuzzleDir;
	AngleVectors( angEyeDir, &vecMuzzleDir );

	if ( m_iLastLaserState != m_iLaserState && 
		 m_pBeam )
	{
		delete m_pBeam;
		m_pBeam = NULL;
	}

	if (!m_pBeam)
	{
		if ( m_iLaserState == HOVER_TURRET_LASER_ON )
		{
			m_pBeam = CBeam::BeamCreate( "effects/bluelaser1.vmt", 1.0f );
			m_pBeam->SetColor( 90, 255, 255 );
			m_pBeam->SetHaloTexture( m_sLaserHaloSprite );
			m_pBeam->SetHaloScale( 1.5f );
		}
		else if ( m_iLaserState == HOVER_TURRET_LASER_FIRING )
		{
			m_pBeam = CBeam::BeamCreate( "sprites/bluelaser1.vmt", 12.0f );
			m_pBeam->Activate();
			m_pBeam->SetWidth( 16.f );
			m_pBeam->SetEndWidth( 16.f );
		}
	}
	else
	{
		m_pBeam->RemoveEffects( EF_NODRAW );
	}

	m_iLastLaserState = m_iLaserState;

	// Trace to find an endpoint
	Vector vEndPoint;
	float fEndFraction;
	Ray_t rayPath;

	rayPath.Init( vecMuzzle, vecMuzzle + vecMuzzleDir * HOVER_TURRET_PORTAL_LASER_RANGE );

	CTraceFilterSkipClassname traceFilter( this, "prop_energy_ball", COLLISION_GROUP_NONE );

	if ( UTIL_Portal_TraceRay_Beam( rayPath, MASK_SHOT, &traceFilter, &fEndFraction ) )
		vEndPoint = vecMuzzle + vecMuzzleDir * HOVER_TURRET_PORTAL_LASER_RANGE;	// Trace went through portal and endpoint is unknown
	else
		vEndPoint = vecMuzzle + vecMuzzleDir * HOVER_TURRET_PORTAL_LASER_RANGE * fEndFraction;	// Trace hit a wall

	// The beam is backwards, sort of. The endpoint is the sniper. This is
	// so that the beam can be tapered to very thin where it emits from the turret.
	m_pBeam->PointsInit( vEndPoint, vecMuzzle );
	
	m_pBeam->SetHaloScale( LaserEndPointSize() );
}

float C_NPC_Hover_Turret::LaserEndPointSize( void )
{
	return ( ( MAX( 0.0f, sinf( gpGlobals->curtime * M_PI + m_fPulseOffset ) ) ) * HOVER_TURRET_PORTAL_END_POINT_PULSE_SCALE + 3.0f ) * ( IsGameConsole() ? ( 3.0f ) : ( 1.5f ) );
}