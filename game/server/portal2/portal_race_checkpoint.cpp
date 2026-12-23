//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//
#include "cbase.h"
#include "debugoverlay_shared.h"
#include "fmtstr.h"
#include "props.h"

#include "CegClientWrapper.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//#define CHECKPOINT_MODEL_NAME		"models/props/autoportal_frame/autoportal_frame.mdl"
#define CHECKPOINT_MODEL_NAME		"models/effects/cappoint_hologram.mdl"
#define CHECKPOINT_BBOX_SIZE		50.0f

Color checkpointActiveColor( 255, 106, 0, 255 );
Color checkpointInactiveColor( 0, 165, 255, 255 );

ConVar sv_debug_portal_race_checkpoint( "sv_debug_portal_race_checkpoint", "0" );
ConVar sv_portal_race_checkpoint_model_scale( "sv_portal_race_checkpoint_model_scale", "2.0f", FCVAR_CHEAT );


char *g_szCheckpointStartSpinningThinkContext = "PortalRaceCheckpointStartSpinningThinkContext";

class CPortalRaceCheckpoint : public CBaseAnimating
{
public:
	DECLARE_CLASS( CPortalRaceCheckpoint, CBaseAnimating );
	DECLARE_DATADESC();
	//DECLARE_SERVERCLASS();

	CPortalRaceCheckpoint();
	~CPortalRaceCheckpoint();

	virtual void Precache( void );
	virtual void Spawn( void );

	virtual void StartTouch( CBaseEntity *pOther );

	void ActivatedThink( void );
	void StartSpinningThink( void );

	void Lock( void );
	void Unlock( void );
private:
	void ActivateCheckpoint( void );

	void OnCheckpointActivated( void );
	void OnCheckpointReset( bool bFireOutput );

	COutputEvent m_OnCheckpointActivated;
	COutputEvent m_OnCheckpointReset;

	void InputActivate( inputdata_t &inputData );
	void InputCancelActivate( inputdata_t &inputData );

	void InputLock( inputdata_t &inputData );
	void InputUnlock( inputdata_t &inputData );

	float m_fResetTime;
	float m_fActivatedTime;
	float m_fLastTimerSound;

	CNetworkVar( bool, m_bCheckpointActive );
	bool m_bLocked;
};

BEGIN_DATADESC( CPortalRaceCheckpoint )
	DEFINE_FIELD( m_bCheckpointActive, FIELD_BOOLEAN ),

	DEFINE_KEYFIELD( m_fResetTime, FIELD_FLOAT, "ResetTime" ),

	DEFINE_OUTPUT( m_OnCheckpointActivated, "OnCheckpointActivated" ),
	DEFINE_OUTPUT( m_OnCheckpointReset, "OnCheckpointReset" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Activate", InputActivate ),
	DEFINE_INPUTFUNC( FIELD_VOID, "CancelActivate", InputCancelActivate ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Lock", InputLock ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Unlock", InputUnlock ),

	DEFINE_THINKFUNC( ActivatedThink ),
	DEFINE_THINKFUNC( StartSpinningThink ),
END_DATADESC()

//IMPLEMENT_SERVERCLASS_ST( CPortalRaceCheckpoint, DT_PortalRaceCheckpoint )
//	SendPropBool	( SENDINFO( m_bCheckpointActive ) ),
//END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( portal_race_checkpoint, CPortalRaceCheckpoint );


CPortalRaceCheckpoint::CPortalRaceCheckpoint( void )
			: m_bCheckpointActive( false ),
			  m_bLocked( false )
{
}


CPortalRaceCheckpoint::~CPortalRaceCheckpoint( void )
{
}

void CPortalRaceCheckpoint::Precache( void )
{
	BaseClass::Precache();
	PrecacheModel( CHECKPOINT_MODEL_NAME );

	PrecacheScriptSound( "Portal.button_down" );
	PrecacheScriptSound( "Portal.button_up" );
	PrecacheScriptSound( "Portal.button_locked" );
	PrecacheScriptSound( "Portal.room1_TickTock" );
}


void CPortalRaceCheckpoint::Spawn( void )
{
	Precache();

	SetModel( CHECKPOINT_MODEL_NAME );

	SetMoveType( MOVETYPE_NOCLIP );
	SetSolid( SOLID_BBOX );
	SetSolidFlags( FSOLID_NOT_SOLID | FSOLID_TRIGGER );
	SetCollisionGroup( COLLISION_GROUP_PLAYER );

	SetRenderColor( checkpointInactiveColor.r(), checkpointInactiveColor.g(), checkpointInactiveColor.b() );

	//HACKHACK: Need to do this now until we get a proper checkpoint model
	//The model is centered weirdly so we need to move it down
	float flModelScale = sv_portal_race_checkpoint_model_scale.GetFloat();
	SetModelScale( 2.0f );
	float fScaledExtent = 24.0f * flModelScale;
	const Vector vModelOffset( 0.0f, 0.0f, -fScaledExtent ); 
	SetAbsOrigin( GetAbsOrigin() + vModelOffset );
	//Make the checkpoints larger because of the placeholder model
	SetSize( Vector( -CHECKPOINT_BBOX_SIZE, -CHECKPOINT_BBOX_SIZE, 0.0f ), Vector( CHECKPOINT_BBOX_SIZE, CHECKPOINT_BBOX_SIZE, CHECKPOINT_BBOX_SIZE * 2.0f ) );

	//Set the checkpoint to rotate after a random delay
	SetContextThink( &CPortalRaceCheckpoint::StartSpinningThink, gpGlobals->curtime + RandomFloat( 0.0f, 0.5f ), g_szCheckpointStartSpinningThinkContext );

	BaseClass::Spawn();
}


void CPortalRaceCheckpoint::StartSpinningThink( void )
{
	//Make the checkpoint rotate
	ApplyLocalAngularVelocityImpulse( AngularImpulse( 0.0f, 0.0f, 180.0f ) );
}


CEG_NOINLINE void CPortalRaceCheckpoint::OnCheckpointActivated( void )
{
	m_bCheckpointActive = true;

	EmitSound( "Portal.button_down" );

	m_fLastTimerSound = gpGlobals->curtime - 1.0f;

	SetRenderColor( checkpointActiveColor.r(), checkpointActiveColor.g(), checkpointActiveColor.b() );

	CEG_PROTECT_MEMBER_FUNCTION( CPortalRaceCheckpoint_OnCheckpointActivated );

	//Fire the OnCheckpointActivated output
	m_OnCheckpointActivated.FireOutput( this, this );
}


void CPortalRaceCheckpoint::OnCheckpointReset( bool bFireOutput )
{
	m_bCheckpointActive = false;

	SetThink( NULL );

	if( bFireOutput )
	{
		EmitSound( "Portal.button_up" );
		//Fire the OnCheckpointReset output
		m_OnCheckpointReset.FireOutput( this, this );
		SetRenderColor( checkpointInactiveColor.r(), checkpointInactiveColor.g(), checkpointInactiveColor.b() );
	}
}


void CPortalRaceCheckpoint::StartTouch( CBaseEntity *pOther )
{
	if( pOther->IsPlayer() )
	{
		if( m_bLocked )
		{
			EmitSound( "Portal.button_locked" );
			return;
		}

		//if( m_bUniDirectional )
		//{
		//	//Get the forward direction of the checkpoint
		//	Vector vecCheckpointForward = Forward();
		//	Vector vecCheckpointPos = GetAbsOrigin();

		//	//Get the direction that the player touched the checkpoint from
		//	Vector vecPlayerPos = pOther->GetAbsOrigin();

		//	Vector vecPlayerDir = vecPlayerPos - vecCheckpointPos;
		//	VectorNormalize( vecPlayerDir );

		//	//Check if the player touched the checkpoint from the front or the back
		//	float fDot = DotProduct( vecPlayerDir, vecCheckpointForward );

		//	if( fDot > 0.25f )
		//	{
		//		//Activate the checkpoint if the player touched it from the forward
		//		ActivateCheckpoint();
		//	}
		//	else
		//	{
		//		//Play the Error sound if the checkpoint isn't active
		//		if( !m_bCheckpointActive )
		//		{
		//			EmitSound( "Portal.button_up" );
		//		}
		//	}

		//	if( sv_debug_portal_race_checkpoint.GetBool() )
		//	{
		//		NDebugOverlay::Cross3D( vecPlayerPos, 5, 0, 0, 255, false, 10.0f );
		//		NDebugOverlay::Cross3D( vecCheckpointPos, 5, 0, 255, 255, false, 10.0f );

		//		NDebugOverlay::VertArrow( vecCheckpointPos, vecCheckpointPos + ( vecCheckpointForward * 100.0f ), 2, 255, 0, 0, 255, false, 10.0f );
		//		NDebugOverlay::VertArrow( vecCheckpointPos, vecCheckpointPos + ( vecPlayerDir * 100.0f ), 2, 0, 255, 0, 255, false, 10.0f );

		//		CFmtStr msg;
		//		msg.sprintf( "Dot Product: %f\n", fDot );
		//		NDebugOverlay::Text( vecCheckpointPos, msg, true, 10.0f );
		//	}
		//}
		//else
		//{
			ActivateCheckpoint();
		//}
	}
}


void CPortalRaceCheckpoint::ActivateCheckpoint( void )
{
	SetThink( &CPortalRaceCheckpoint::ActivatedThink );
	SetNextThink( gpGlobals->curtime + 0.1f );

	m_fActivatedTime = gpGlobals->curtime;

	OnCheckpointActivated();
}


void CPortalRaceCheckpoint::ActivatedThink( void )
{
	if( gpGlobals->curtime - m_fActivatedTime > m_fResetTime ) //The checkpoint needs to reset
	{
		OnCheckpointReset( true );
	}
	else //The checkpoint is still active
	{
		if( gpGlobals->curtime - m_fLastTimerSound > 1.0f )
		{
			EmitSound( "Portal.room1_TickTock" );

			m_fLastTimerSound = gpGlobals->curtime;
		}

		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}


void CPortalRaceCheckpoint::Lock( void )
{
	QAngle angImpulse;
	AngularImpulseToQAngle( AngularImpulse( 0.0f, 0.0f, 0.0f ), angImpulse );
	//angImpulse = GetLocalAngularVelocity();
	SetLocalAngularVelocity( angImpulse );

	//EmitSound( "Portal.button_locked" );
	m_bLocked = true;
}


void CPortalRaceCheckpoint::Unlock( void )
{
	m_bLocked = false;
}


void CPortalRaceCheckpoint::InputLock( inputdata_t &inputData )
{
	Lock();
}


void CPortalRaceCheckpoint::InputUnlock( inputdata_t &inputData )
{
	Unlock();
}


void CPortalRaceCheckpoint::InputActivate( inputdata_t &inputData )
{
	ActivateCheckpoint();
}


void CPortalRaceCheckpoint::InputCancelActivate( inputdata_t &inputData )
{
	OnCheckpointReset( false );
}
