//========= Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "beam_shared.h"
#include "c_npc_portal_turret_floor.h"
#include "portal_grabcontroller_shared.h"
#include "c_portal_player.h"

#define FLOOR_TURRET_PORTAL_EYE_ATTACHMENT 1
#define FLOOR_TURRET_PORTAL_LASER_ATTACHMENT 2
#define FLOOR_TURRET_PORTAL_LASER_RANGE 8192

#define FLOOR_TURRET_PORTAL_END_POINT_PULSE_SCALE 4.0f


IMPLEMENT_CLIENTCLASS_DT( C_NPC_Portal_FloorTurret, DT_NPC_Portal_FloorTurret, CNPC_Portal_FloorTurret )

	RecvPropBool( RECVINFO( m_bOutOfAmmo ) ),
	RecvPropBool( RECVINFO( m_bLaserOn ) ),
	RecvPropBool( RECVINFO( m_bIsFiring ) ),
	RecvPropInt( RECVINFO( m_sLaserHaloSprite ) ),

END_RECV_TABLE()

C_NPC_Portal_FloorTurret::C_NPC_Portal_FloorTurret()
#ifdef PORTAL2
	: BaseClass( DAMAGED_TURRET )
#endif
{
}

C_NPC_Portal_FloorTurret::~C_NPC_Portal_FloorTurret( void )
{
}


void C_NPC_Portal_FloorTurret::Spawn( void )
{
	SetThink( &C_NPC_Portal_FloorTurret::ClientThink );
	SetNextClientThink( CLIENT_THINK_ALWAYS );

	CBeam* pBeamTemplate = CBeam::BeamCreate( "effects/redlaser1.vmt", 0.2 );
	pBeamTemplate->SetColor( 255, 32, 32 );
	pBeamTemplate->SetBrightness( 255 );
	pBeamTemplate->SetNoise( 0 );
	pBeamTemplate->SetWidth( 0.f );	// On low end TVs these lasers are very hard to see at a distance
	pBeamTemplate->SetEndWidth( IsGameConsole() ? ( 1.5f ) : ( 0.75f ) );
	pBeamTemplate->SetScrollRate( 0 );
	pBeamTemplate->SetFadeLength( 0 );
	pBeamTemplate->SetHaloScale( 4.0f );
	pBeamTemplate->SetBeamFlag( FBEAM_REVERSED );

	m_beamHelper.Init( pBeamTemplate );

	m_fPulseOffset = RandomFloat( 0.0f, 2.0f * M_PI );

	m_bBeamFlickerOff = false;
	m_fBeamFlickerTime = 0.0f;

	BaseClass::Spawn();
}

void C_NPC_Portal_FloorTurret::ClientThink( void )
{
	if ( m_bOutOfAmmo && m_fBeamFlickerTime < gpGlobals->curtime )
	{
		m_fBeamFlickerTime = gpGlobals->curtime + RandomFloat( 0.05f, 0.3f );
		m_bBeamFlickerOff = !m_bBeamFlickerOff;
	}

	if ( m_bLaserOn && !m_bBeamFlickerOff )
		LaserOn();
	else
		LaserOff();
}

void C_NPC_Portal_FloorTurret::LaserOff( void )
{
	RANDOM_CEG_TEST_SECRET();

	m_beamHelper.TurnOff();
}

void C_NPC_Portal_FloorTurret::LaserOn( void )
{
	if ( !IsBoneAccessAllowed() )
	{
		m_beamHelper.TurnOff();
		return;
	}

	Vector vecMuzzle;
	QAngle angMuzzleDir;
	GetAttachment( FLOOR_TURRET_PORTAL_LASER_ATTACHMENT, vecMuzzle, angMuzzleDir );

	Vector vecEye;
	QAngle angEyeDir;
	GetAttachment( FLOOR_TURRET_PORTAL_EYE_ATTACHMENT, vecEye, angEyeDir );

	Vector vecMuzzleDir;
	AngleVectors( angEyeDir, &vecMuzzleDir );

	// PERF: Updating the beams per-frame is costly when we have lots of turrets.
	// Only update the beams once in a while-- unless the muzzle pos/dir move
	if ( ( VectorsAreEqual( vecMuzzleDir, m_vLastMuzzleDir, 1e-3) == false || VectorsAreEqual( vecMuzzle, m_vLastMuzzle, 1e-3) == false ) || 
		   gpGlobals->curtime > m_flNextBeamUpdate )
	{
		UpdateBeam( vecMuzzle, vecMuzzleDir );
		RANDOM_CEG_TEST_SECRET();
		m_flNextBeamUpdate = gpGlobals->curtime + 0.2f;
	}

	// The beam is backwards, sort of. The endpoint is the sniper. This is
	// so that the beam can be tapered to very thin where it emits from the turret.
	if ( m_beamHelper.GetLastBeam() )
	{
		m_beamHelper.GetLastBeam()->SetHaloScale( LaserEndPointSize() );
		m_beamHelper.GetLastBeam()->SetHaloTexture( m_sLaserHaloSprite );
	}
}

void C_NPC_Portal_FloorTurret::UpdateBeam( const Vector &vecMuzzle, const Vector &vecMuzzleDir )
{
	CTraceFilterSkipClassname traceFilter( this, "prop_energy_ball", COLLISION_GROUP_NONE );

	m_beamHelper.UpdatePoints( vecMuzzle, vecMuzzle + FLOOR_TURRET_PORTAL_LASER_RANGE * vecMuzzleDir, MASK_SHOT, &traceFilter );

	m_vLastMuzzle = vecMuzzle;
	m_vLastMuzzleDir = vecMuzzleDir;
}

float C_NPC_Portal_FloorTurret::LaserEndPointSize( void )
{
	return ( ( MAX( 0.0f, sinf( gpGlobals->curtime * M_PI + m_fPulseOffset ) ) ) * FLOOR_TURRET_PORTAL_END_POINT_PULSE_SCALE + 3.0f ) * ( IsGameConsole() ? ( 3.0f ) : ( 1.5f ) );
}


bool C_NPC_Portal_FloorTurret::ShouldPredict( void )
{
	C_BasePlayer *pPredOwner = GetPlayerHoldingEntity( this );
	return (pPredOwner && pPredOwner->IsLocalPlayer()) ? true : BaseClass::ShouldPredict();
}

C_BasePlayer *C_NPC_Portal_FloorTurret::GetPredictionOwner( void )
{
	return GetPlayerHoldingEntity( this );
}

const Vector& C_NPC_Portal_FloorTurret::GetRenderOrigin( void )
{
	if( GetPredictable() )
	{
		C_Portal_Player *pPlayer = (C_Portal_Player *)GetPlayerHoldingEntity( this );
		if( pPlayer && pPlayer->GetGrabController().GetAttached() == this )
		{
			//predicted grab controllers will almost never get the prediction correct. Which nukes our interpolation histories, resulting in jittery movement
			//workaround this by using the nuke-safe interpolation history directly in the grab controller
			return pPlayer->GetGrabController().GetHeldObjectRenderOrigin();
		}
	}

	return BaseClass::GetRenderOrigin();
}
