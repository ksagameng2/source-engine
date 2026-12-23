//===== Copyright © Valve Corporation, All rights reserved. =================//
//
// Purpose: 
//
//===========================================================================//

#include "cbase.h"
#include "movevars_shared.h"
#include "prop_exploding_futbol.h"
#include "particle_parse.h"

#define TARGET_EFFECT_NAME "command_target_ping"
#define FUTBOL_SOUND_NAME "World.Wheatley.fire"

ConVar futbol_shooter_distance_from_target ( "futbol_shooter_distance_from_target", "64", FCVAR_CHEAT );
ConVar futbol_shooter_target_height_offset ( "futbol_shooter_target_height_offset", "0", FCVAR_CHEAT );
ConVar futbol_shooter_target_reticule_enabled ( "futbol_shooter_target_reticule_enabled", "0", FCVAR_CHEAT );

class CPointFutbolShooter : public CPointEntity 
{
public:
	DECLARE_CLASS( CPointFutbolShooter, CPointEntity );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();

protected:

	void InputShootFutbol( inputdata_t &data );
	void InputSetTarget( inputdata_t &data );

	COutputEvent m_OutputShootSuccess;
	COutputEvent m_OutputShootFail;

	float		m_flPhysicsSpeed;
	Vector		m_vTarget;
};

BEGIN_DATADESC( CPointFutbolShooter )

	DEFINE_KEYFIELD( m_flPhysicsSpeed, FIELD_FLOAT, "LaunchSpeed" ),

	DEFINE_INPUTFUNC( FIELD_STRING, "SetTarget", InputSetTarget ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ShootFutbol", InputShootFutbol ),

	DEFINE_OUTPUT( m_OutputShootSuccess, "OnShootSuccess" ),
	DEFINE_OUTPUT( m_OutputShootFail, "OnShootFail" ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( point_futbol_shooter, CPointFutbolShooter );

void CPointFutbolShooter::Spawn()
{
	BaseClass::Spawn();

	Precache();
}

void CPointFutbolShooter::Precache()
{
	UTIL_PrecacheOther( "prop_exploding_futbol" );
	PrecacheParticleSystem( TARGET_EFFECT_NAME );
	PrecacheScriptSound( FUTBOL_SOUND_NAME ); 
}

void CPointFutbolShooter::InputShootFutbol( inputdata_t& data )
{
	// Find where we're going
	Vector vecSourcePos = GetAbsOrigin();
	Vector vecTargetPos = m_vTarget;
	Vector vecVelocity = (vecTargetPos - vecSourcePos);

	// Move back towards the shooter from the target.
	// This is intended to make the player spot the targeting reticule more easily
	if ( futbol_shooter_distance_from_target.GetFloat() > 0 )
	{
		Vector vecToTarget = vecVelocity;
		vecToTarget.z = 0;
		vecToTarget.NormalizeInPlace();
		vecTargetPos -= vecToTarget * futbol_shooter_distance_from_target.GetFloat();
	}

	Vector vecForward;
	AngleVectors( GetAbsAngles(), &vecForward, NULL, NULL );

	// Check if our target is in front of us in the XY plane
	if( DotProduct2D( vecVelocity.AsVector2D(), vecForward.AsVector2D() ) < 0.f )
	{
		// Let others know we failed
		m_OutputShootFail.FireOutput( data.pActivator, data.pCaller );
		return;
	}

	// Try to make an exploding futbol
	CBaseEntity* pFutbol = CreateEntityByName("prop_exploding_futbol");
	if( pFutbol == NULL )
	{
		DevMsg( "Failed to create exploding futbol\n!" );
		return;
	}

	// Move into position and spawn
	pFutbol->SetAbsOrigin( vecSourcePos );
	pFutbol->Spawn();

	float flSpeed = m_flPhysicsSpeed;	// u/sec
	float flGravity = sv_gravity.GetFloat();

	// throw at a constant time
	float time = vecVelocity.Length( ) / flSpeed;
	vecVelocity = vecVelocity * (1.0 / time);

	// adjust upward toss to compensate for gravity loss
	vecVelocity.z += flGravity * time * 0.5;

	// Launch!
	IPhysicsObject *pPhysObject = pFutbol->VPhysicsGetObject();
	if ( pPhysObject )
	{
		AngularImpulse angImpulse = RandomAngularImpulse( -150.0f, 150.0f );
		pPhysObject->SetVelocityInstantaneous( &vecVelocity, &angImpulse );

		// Force this!
		float flNull = 0.0f;
		pPhysObject->SetDragCoefficient( &flNull, &flNull );
		pPhysObject->SetDamping( &flNull, &flNull );

		CPhysicsProp *pProp = dynamic_cast<CPhysicsProp *>(pFutbol);
		if ( pProp != NULL )
		{
			//HACK!
			pProp->OnPhysGunDrop( UTIL_GetLocalPlayer(), LAUNCHED_BY_CANNON );
		}
	}

	// Let others know we fired
	m_OutputShootSuccess.FireOutput( data.pActivator, data.pCaller );
	
	EmitSound( FUTBOL_SOUND_NAME );

	if( futbol_shooter_target_reticule_enabled.GetBool() )
	{
		// Place a target reticule where we're firing
		Vector color ( 255, 0, 0 );
		Vector vecReticulePos = vecTargetPos;
		vecReticulePos.z -= futbol_shooter_target_height_offset.GetFloat();
		DispatchParticleEffect( TARGET_EFFECT_NAME, vecReticulePos, color, vec3_angle );
	}
}

void CPointFutbolShooter::InputSetTarget( inputdata_t& data )
{
	EHANDLE hTarget = gEntList.FindEntityByName( NULL, data.value.StringID() );
	CBaseEntity* pTargetEnt = hTarget.Get();
	if( pTargetEnt == NULL )
	{
		DevMsg( "Invalid target entity!\n" );
		return;
	}

	m_vTarget = pTargetEnt->GetAbsOrigin();
}
