//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//
#include "cbase.h"
#include "particles_new.h"
#include "portalsimulation.h"
#include "c_portal_beam_helper.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// max number of split beams per portal laser
#define MAX_PORTAL_LASER_SPLIT 10

const char* LASER_SPARK_EFFECT_NAME = "discouragement_beam_sparks";

class C_PortalLaser : public C_BaseAnimating
{
	DECLARE_CLASS( C_PortalLaser, C_BaseAnimating );
	DECLARE_CLIENTCLASS();

public:
	C_PortalLaser();
	
	virtual void Precache( void );
	virtual void Spawn( void );
	virtual void UpdateOnRemove( void );

	virtual void OnDataChanged( DataUpdateType_t updateType );

	virtual void ClientThink();

private:
	void CreateSparkEffect();
	void UpdateSparkEffect( const Vector& vSparkPosition, const Vector& vSparkNormal );

	// laser beam
	C_PortalBeamHelper m_beamHelper;

	EHANDLE m_hReflector;

	CUtlReference<CNewParticleEffect> m_pSparkEffect;

	Vector m_vStartPoint;
	Vector m_vEndPoint;

	bool m_bLaserOn;
	bool m_bIsLethal;
	bool m_bIsAutoAiming;
	bool m_bShouldSpark;
	bool m_bUseParentDir;
	QAngle m_angParentAngles;
};


IMPLEMENT_CLIENTCLASS_DT( C_PortalLaser, DT_PortalLaser, CPortalLaser )
	RecvPropEHandle( RECVINFO( m_hReflector ) ),
	RecvPropVector( RECVINFO( m_vStartPoint ) ),
	RecvPropVector( RECVINFO( m_vEndPoint ) ),
	RecvPropBool( RECVINFO( m_bLaserOn ) ),
	RecvPropBool( RECVINFO( m_bIsLethal ) ),
	RecvPropBool( RECVINFO( m_bIsAutoAiming ) ),
	RecvPropBool( RECVINFO( m_bShouldSpark ) ),
	RecvPropBool( RECVINFO( m_bUseParentDir ) ),
	RecvPropQAngles( RECVINFO( m_angParentAngles ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( env_portal_laser, C_PortalLaser );


C_PortalLaser::C_PortalLaser()
			: m_pSparkEffect( NULL ),
			  m_hReflector( NULL ),
			  m_bLaserOn( false ),
			  m_bShouldSpark( false ),
			  m_vStartPoint( vec3_origin ),
			  m_vEndPoint( vec3_origin )
{
}


void C_PortalLaser::Precache( void )
{
	PrecacheParticleSystem( LASER_SPARK_EFFECT_NAME );

	BaseClass::Precache();
}


void C_PortalLaser::Spawn( void )
{
	Precache();

	// init beam helper
	CBeam* pBeamTemplate = NULL;
	if ( m_bIsLethal )
	{
		pBeamTemplate = CBeam::BeamCreate( "sprites/laserbeam.vmt", 2.f );
		pBeamTemplate->SetColor( 100, 255, 100 );
	}
	else
	{
		pBeamTemplate = CBeam::BeamCreate( "sprites/purplelaser1.vmt", 32.f );
	}
	m_beamHelper.Init( pBeamTemplate );

	BaseClass::Spawn();

}


void C_PortalLaser::UpdateOnRemove( void )
{
	if ( m_pSparkEffect )
	{
		ParticleProp()->StopEmission( m_pSparkEffect );
		m_pSparkEffect = NULL;
	}

	BaseClass::UpdateOnRemove();
}


CEG_NOINLINE void C_PortalLaser::OnDataChanged( DataUpdateType_t updateType )
{
	if( m_bShouldSpark )
	{
		if( !m_pSparkEffect.IsValid() )
			CreateSparkEffect();
	}
	else
	{
		if ( m_pSparkEffect.IsValid() )
		{
			ParticleProp()->StopEmission( m_pSparkEffect );
			m_pSparkEffect = NULL;
		}
	}

	if ( m_bLaserOn )
	{
		m_beamHelper.TurnOn();
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
	else
	{
		// FIXME: This test appears to be dragging down performance when CEG is enabled. For the moment we're removing it
		// CEG_PROTECT_MEMBER_FUNCTION( C_PortalLaser_OnDataChanged );

		m_beamHelper.TurnOff();

		SetNextClientThink( CLIENT_THINK_NEVER );
	}

	BaseClass::OnDataChanged( updateType );
}


void C_PortalLaser::CreateSparkEffect()
{
	m_pSparkEffect = ParticleProp()->Create( LASER_SPARK_EFFECT_NAME, PATTACH_CUSTOMORIGIN );
}


void C_PortalLaser::UpdateSparkEffect( const Vector& vSparkPosition, const Vector& vSparkNormal )
{
	if( m_pSparkEffect.IsValid() )
	{
		//Set the position of the particles
		m_pSparkEffect->SetControlPoint( 0, vSparkPosition );

		//Set the orientation of the particles
		Vector vecRight, vecUp;
		VectorVectors( vSparkNormal, vecRight, vecUp );

		RANDOM_CEG_TEST_SECRET()

		m_pSparkEffect->SetControlPointOrientation( 0, vSparkNormal, vecRight, vecUp );
	}
}


void C_PortalLaser::ClientThink()
{
	CBaseEntity *pReflector = m_hReflector.Get();

	unsigned int fMask = (MASK_SHOT & ~(CONTENTS_WINDOW|CONTENTS_GRATE));

	CTraceFilterSimpleClassnameList traceFilter( pReflector, COLLISION_GROUP_NONE );
	traceFilter.AddClassnameToIgnore( "projected_wall_entity" );
	traceFilter.AddClassnameToIgnore( "player" );
	traceFilter.AddClassnameToIgnore( "point_laser_target" );

	trace_t tr;
	if ( pReflector )
	{
		Vector vDir;

		if ( m_bUseParentDir )
		{
			AngleVectors( m_angParentAngles, &vDir );
		}
		else
		{
			AngleVectors( pReflector->GetAbsAngles(), &vDir );
		}

		Vector vStart = pReflector->WorldSpaceCenter() + ( vDir * 22.0f );

		//Detect and handle the case where our attachment is behind a portal
		{
			CPortalSimulator *pSimulator = CPortalSimulator::GetSimulatorThatOwnsEntity( pReflector );
			if( pSimulator && pSimulator->EntityIsInPortalHole( pReflector ) )
			{
				if( (pSimulator->GetInternalData().Placement.PortalPlane.DistTo( vStart ) < 0.0f) && 
					(pSimulator->GetInternalData().Placement.PortalPlane.DistTo( pReflector->WorldSpaceCenter() ) > 0.0f) )
				{
					vStart = pSimulator->GetInternalData().Placement.matThisToLinked * vStart;
					vDir = pSimulator->GetInternalData().Placement.matThisToLinked.ApplyRotation( vDir );
				}
			}
		}

		if ( m_bIsAutoAiming )
		{
			vDir = ( m_vEndPoint - vStart ).Normalized();
		}
		else
		{
			UTIL_Portal_Laser_Prevent_Tilting( vDir );
		}

		m_beamHelper.UpdatePointDirection( vStart, vDir, fMask, &traceFilter, &tr );
	}
	else
	{
		m_beamHelper.UpdatePoints( m_vStartPoint, m_vEndPoint, fMask, &traceFilter, &tr );
	}

	if ( m_bShouldSpark )
	{
		UpdateSparkEffect( tr.endpos, tr.plane.normal );
	}

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}
