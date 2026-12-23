// FuelBarrel.cpp
//
// Copyright (c) 2009 Turtle Rock Studios, Inc.

#include "cbase.h"
#include "props.h"
#include "particle_system.h"
#include "particle_parse.h"
#include "terror/effects/inferno.h"
#include "terror/weapons/pipebombprojectile.h"
#include "terror/terrorplayer.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

ConVar fuel_barrel_debug( "fuel_barrel_debug", "0", FCVAR_CHEAT );
ConVar fuel_barrel_health( "fuel_barrel_health", "20", FCVAR_CHEAT );
ConVar fuel_barrel_damage_radius( "fuel_barrel_damage_radius", "400", FCVAR_CHEAT );
ConVar fuel_barrel_damage_amount( "fuel_barrel_damage_amount", "25", FCVAR_CHEAT );
ConVar fuel_barrel_screen_shake_amplitude( "fuel_barrel_screen_shake_amplitude", "20", FCVAR_CHEAT );
ConVar fuel_barrel_screen_shake_radius( "fuel_barrel_screen_shake_radius", "1000", FCVAR_CHEAT );
ConVar fuel_barrel_screen_shake_frequency( "fuel_barrel_screen_shake_frequency", "2.5", FCVAR_CHEAT );
ConVar fuel_barrel_screen_shake_duration( "fuel_barrel_screen_shake_duration", "1.5", FCVAR_CHEAT );
ConVar fuel_barrel_flame_instances( "fuel_barrel_flame_instances", "8", FCVAR_CHEAT );



//--------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------
//
//	CFuelBarrelPiece prop_fuel_barrel_piece
//
//--------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------

class CFuelBarrelPiece : public CPhysicsProp
{
public:
	DECLARE_CLASS( CFuelBarrelPiece, CPhysicsProp );

	virtual void	UpdateOnRemove( void );
	virtual void	Precache( void );
	virtual void	Spawn( void );
	virtual void	Activate( void );
	virtual void	VPhysicsCollision( int index, gamevcollisionevent_t *pEvent );
	virtual void	OnBreak( const Vector &vecVelocity, const AngularImpulse &angVel, CBaseEntity *pBreaker );

	void Detonate( void );

	static CFuelBarrelPiece *Create( const Vector &vecOrigin, const QAngle &vecAngles, string_t iszModelName, string_t iszFlyParticles );

private:

	EHANDLE m_hFlyParticles;
};
LINK_ENTITY_TO_CLASS( prop_fuel_barrel_piece, CFuelBarrelPiece );	


//--------------------------------------------------------------------------------------------------------
void CFuelBarrelPiece::UpdateOnRemove( void )
{
	UTIL_Remove( m_hFlyParticles );

	BaseClass::UpdateOnRemove();
}

//--------------------------------------------------------------------------------------------------------
void CFuelBarrelPiece::Precache( void )
{
	BaseClass::Precache();
}

//--------------------------------------------------------------------------------------------------------
void CFuelBarrelPiece::Spawn( void )
{
	BaseClass::Spawn();
	m_takedamage = DAMAGE_NO;
}

//--------------------------------------------------------------------------------------------------------
void CFuelBarrelPiece::Activate( void )
{
	BaseClass::Activate();
}


//--------------------------------------------------------------------------------------------------------
void CFuelBarrelPiece::VPhysicsCollision( int index, gamevcollisionevent_t *pEvent )
{
	BaseClass::VPhysicsCollision(index, pEvent);

	if ( fuel_barrel_debug.GetInt() >= 2 )
	{
		Msg( "====> prop_fuel_barrel_piece collision <====\n" );
		Msg( "other: %s\n", pEvent->pEntities[!index] ? pEvent->pEntities[!index]->GetClassname() : "NULL" );
		Msg( "preVelocity this  : %f, %f, %f\n", pEvent->preVelocity[index].x, pEvent->preVelocity[index].y, pEvent->preVelocity[index].z );
		Msg( "preVelocity other : %f, %f, %f\n", pEvent->preVelocity[!index].x, pEvent->preVelocity[!index].y, pEvent->preVelocity[!index].z );
		Msg( "postVelocity this : %f, %f, %f\n", pEvent->postVelocity[index].x, pEvent->postVelocity[index].y, pEvent->postVelocity[index].z );
		Msg( "postVelocity other: %f, %f, %f\n", pEvent->postVelocity[!index].x, pEvent->postVelocity[!index].y, pEvent->postVelocity[!index].z );
	}
	

	CBaseEntity *pOther = pEvent->pEntities[!index];

	if ( NULL == pOther ) // not sure what would cause this.. 
		return;

	Vector vecContactPoint;
	pEvent->pInternalData->GetContactPoint(vecContactPoint);

	Vector vecSurfaceNormal;
	pEvent->pInternalData->GetSurfaceNormal(vecSurfaceNormal);

	if ( index == 0 )
		vecSurfaceNormal = -vecSurfaceNormal;

	Vector vecTraceStart = vecContactPoint + vecSurfaceNormal;
	Vector vecTraceEnd = vecContactPoint - vecSurfaceNormal;
	
	trace_t contact_trace;
	UTIL_TraceLine( vecTraceStart, vecTraceEnd, MASK_SOLID, this, COLLISION_GROUP_NONE, &contact_trace );

	if ( contact_trace.surface.flags & SURF_SKY )
	{
		return;
	}

	// ignore triggers
	if ( pOther->IsSolidFlagSet( FSOLID_TRIGGER | FSOLID_VOLUME_CONTENTS ) )
		return;

	if ( fuel_barrel_debug.GetBool() )
	{
		NDebugOverlay::Cross3D( vecContactPoint, 10.0f, 255,0,0, true, 5.0f );
		NDebugOverlay::Line( vecContactPoint, vecContactPoint + (20.0f*vecSurfaceNormal), 255,0,0, true, 5.0f );
	}

	// Break if we were falling, hit something, and bounced up. 
	if ( pEvent->preVelocity[index].z < 0 && pEvent->preVelocity[index].z < pEvent->postVelocity[index].z )
	{
		m_hBreaker = pOther;
		SetThink( &CBreakableProp::BreakThink );
		SetNextThink( gpGlobals->curtime );
	}

}


//--------------------------------------------------------------------------------------------------------
void CFuelBarrelPiece::OnBreak( const Vector &vecVelocity, const AngularImpulse &angVel, CBaseEntity *pBreaker )
{
	Detonate();

	BaseClass::OnBreak( vecVelocity, angVel, pBreaker );
}


//--------------------------------------------------------------------------------------------------------
void CFuelBarrelPiece::Detonate( void )
{
	// Start a fire
	if ( CInferno *inferno = (CInferno *)CBaseEntity::Create( "inferno", GetAbsOrigin(), GetAbsAngles(), NULL ) )
	{
		//inferno->SetMaxFires( fuel_barrel_flame_instances.GetInt() );
		inferno->SetMaxFlames( fuel_barrel_flame_instances.GetInt() );
		inferno->StartBurning( GetAbsOrigin(), Vector(0,0,1), Vector(0,0,1) );
	}
}


//--------------------------------------------------------------------------------------------------------
CFuelBarrelPiece *CFuelBarrelPiece::Create( const Vector &vecOrigin, const QAngle &vecAngles, string_t iszModelName, string_t iszFlyParticles )
{
	CFuelBarrelPiece *pBreakPiece = (CFuelBarrelPiece*)CBaseEntity::CreateNoSpawn( "prop_fuel_barrel_piece", vecOrigin, vecAngles, NULL );

	if ( NULL == pBreakPiece )
		return NULL;

	pBreakPiece->SetModelName( iszModelName );
	DispatchSpawn( pBreakPiece );

	if ( iszFlyParticles != NULL_STRING )
	{
		if ( CParticleSystem *pTrail = (CParticleSystem*)CreateEntityByName("info_particle_system") )
		{
			pTrail->KeyValue( "start_active", "1" );
			pTrail->KeyValue( "effect_name", STRING(iszFlyParticles) );
			pTrail->SetParent( pBreakPiece ); 
			pTrail->SetLocalOrigin( vec3_origin );
			pTrail->SetLocalAngles( vec3_angle );
			DispatchSpawn( pTrail );
			pTrail->Activate();
			pBreakPiece->m_hFlyParticles = pTrail;
			//pBreakPiece->SetEffectEntity(pTrail); // need this? 
		}
	}

	return pBreakPiece;
}


//--------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------
//
//	CFuelBarrelProp prop_fuel_barrel
//
//--------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------


class CFuelBarrelProp : public CPhysicsProp
{
public:

	const static int MAX_FLYING_PIECES = 4;

	DECLARE_CLASS( CFuelBarrelProp, CPhysicsProp );
	DECLARE_DATADESC();

	CFuelBarrelProp( void );
	virtual void	UpdateOnRemove( void );
	virtual void	Precache( void );
	virtual void	Spawn( void );
	virtual void	Activate( void );
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	OnBreak( const Vector &vecVelocity, const AngularImpulse &angVel, CBaseEntity *pBreaker );

	void Detonate( void );

private:
	string_t m_BasePiece;
	string_t m_FlyingPiece[MAX_FLYING_PIECES];

	string_t m_DetonateParticles;
	string_t m_FlyingParticles;
	//string_t m_ImpactParticles;
	string_t m_DetonateSound;

	float m_flBurnDamageScale;


	CHandle<CBaseCombatCharacter> m_hAttacker; // The character which killed us. 
};

LINK_ENTITY_TO_CLASS( prop_fuel_barrel, CFuelBarrelProp );	

BEGIN_DATADESC( CFuelBarrelProp )

DEFINE_KEYFIELD( m_BasePiece, FIELD_MODELNAME, "BasePiece" ),
DEFINE_KEYFIELD( m_FlyingPiece[0], FIELD_MODELNAME, "FlyingPiece01" ),
DEFINE_KEYFIELD( m_FlyingPiece[1], FIELD_MODELNAME, "FlyingPiece02" ),
DEFINE_KEYFIELD( m_FlyingPiece[2], FIELD_MODELNAME, "FlyingPiece03" ),
DEFINE_KEYFIELD( m_FlyingPiece[3], FIELD_MODELNAME, "FlyingPiece04" ),
DEFINE_KEYFIELD( m_DetonateParticles, FIELD_STRING, "DetonateParticles" ),
DEFINE_KEYFIELD( m_FlyingParticles, FIELD_STRING, "FlyingParticles" ),
//DEFINE_KEYFIELD( m_ImpactParticles, FIELD_STRING, "ImpactParticles" ),
DEFINE_KEYFIELD( m_DetonateSound, FIELD_SOUNDNAME, "DetonateSound" ),


// Inputs
//DEFINE_INPUTFUNC( FIELD_VOID, "SurvivorStandingOnCar", InputSurvivorStandingOnCar ),

// Outputs
//DEFINE_OUTPUT( m_OnCarAlarmStart, "OnCarAlarmStart" ),

// Think funcs
//DEFINE_THINKFUNC( AlarmEndThink ),

END_DATADESC()


CFuelBarrelProp::CFuelBarrelProp( void )
{
	m_BasePiece = NULL_STRING;
	for ( int i = 0; i < MAX_FLYING_PIECES; i++ )
	{
		m_FlyingPiece[i] = NULL_STRING;
	}	


	m_DetonateParticles = NULL_STRING;
	m_FlyingParticles = NULL_STRING;
	//m_ImpactParticles = NULL_STRING;
	m_DetonateSound = NULL_STRING;

}


//------------------------------------------------------------------------------
void CFuelBarrelProp::UpdateOnRemove( void )
{
	BaseClass::UpdateOnRemove();
}


//------------------------------------------------------------------------------
void CFuelBarrelProp::Precache( void )
{
	BaseClass::Precache();

	PrecacheModel( STRING( m_BasePiece ) );

	for ( int i = 0; i < MAX_FLYING_PIECES; i++ )
	{
		PrecacheModel( STRING( m_FlyingPiece[i] ) );
	}
	if ( NULL_STRING != m_DetonateParticles )
	{
		PrecacheParticleSystem( STRING(m_DetonateParticles) );
	}
	if ( NULL_STRING != m_FlyingParticles )
	{
		PrecacheParticleSystem( STRING(m_FlyingParticles) );
	}
	if (NULL_STRING != m_DetonateSound)
	{
		PrecacheScriptSound( STRING(m_DetonateSound) );
	}

	//PrecacheParticleSystem( STRING(m_ImpactParticles) );
}

//------------------------------------------------------------------------------
void CFuelBarrelProp::Spawn( void )
{
	BaseClass::Spawn();

	m_iHealth = fuel_barrel_health.GetInt();
	m_takedamage = DAMAGE_YES;

	// have some barrels burn at different speeds, so that barrels in a group that are burning don't all essplode at onces
	m_flBurnDamageScale = (float)RandomInt( 1, 4 ); 

	RemoveFlag( FL_AIMTARGET );
}


//------------------------------------------------------------------------------
void CFuelBarrelProp::Activate( void )
{
	BaseClass::Activate();
}


//------------------------------------------------------------------------------
int CFuelBarrelProp::OnTakeDamage( const CTakeDamageInfo &info )
{
	// For now, only bullets, fire, explosions
	if ( (info.GetDamageType() & (DMG_BULLET|DMG_BUCKSHOT|DMG_BURN|DMG_BLAST)) == 0 )
		return 0;

	// Ignore nearby explosions from other fuel barrels (fire damage is OK tho)
	if ( (info.GetDamageType() & DMG_BLAST) == DMG_BLAST )
	{
		if ( info.GetInflictor() && info.GetInflictor()->ClassMatches("prop_fuel_barrel") )
		{
			return 0;
		}
	}


	// If the player is too far away, scale or ignore damage
	if ( info.GetDamageType() & (DMG_BULLET|DMG_BUCKSHOT) )
	{
		if ( CTerrorPlayer *pPlayer = ToTerrorPlayer(info.GetAttacker() ) )
		{
			if ( pPlayer->GetTeamNumber() == TEAM_SURVIVOR )
			{
				const float flMinRange	= info.GetDamageType() & DMG_BUCKSHOT ? 600.0f  : 1000.0f;
				const float flMaxRange	= info.GetDamageType() & DMG_BUCKSHOT ? 1000.0f : 1800.0f;
				const float flDist		= VectorLength(GetAbsOrigin() - pPlayer->GetAbsOrigin());

				// Don't take damage past this range
				if ( flDist > flMaxRange )
					return 0;

				if ( flDist > flMinRange )
				{
					const float flScale = 1.0f - ((flDist - flMinRange) / (flMaxRange - flMinRange));

					CTakeDamageInfo scaledInfo = info;
					scaledInfo.ScaleDamage( flScale );

					//Msg( "CFuelBarrelProp::OnTakeDamage scaling bullet damage from %f to %f from range %f\n", info.GetDamage(), scaledInfo.GetDamage(), flDist );

					return BaseClass::OnTakeDamage( scaledInfo );
				}
			}
		}
	}

	// If we're taking direct burn damage because we're on fire, vary the time a bit
	if ( (info.GetDamageType() & DMG_BURN) && (info.GetDamageType() & DMG_DIRECT) )
	{
		CTakeDamageInfo scaledInfo = info;
		scaledInfo.ScaleDamage( m_flBurnDamageScale );
		if ( scaledInfo.GetDamage() < 1 )
			scaledInfo.SetDamage( 1 );

		//Msg( "CFuelBarrelProp::OnTakeDamage scaling burn damage from %f to %f from scaler  %f\n", info.GetDamage(), scaledInfo.GetDamage(), m_flBurnDamageScaler );

		// make sure we burn long enough to explode
		Ignite( 60.0f, false );
		
		return BaseClass::OnTakeDamage( scaledInfo );
	}


	return BaseClass::OnTakeDamage( info );
}


//------------------------------------------------------------------------------
void CFuelBarrelProp::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );

	if ( CBaseCombatCharacter *pAttacker = ToBaseCombatCharacter( info.GetAttacker() ) )
	{
		m_hAttacker = pAttacker;
	}
	else if ( CBaseCombatCharacter *pInflictor = ToBaseCombatCharacter( info.GetInflictor() ) )
	{
		m_hAttacker = pInflictor;
	}

}

//------------------------------------------------------------------------------
void CFuelBarrelProp::OnBreak( const Vector &vecVelocity, const AngularImpulse &angVel, CBaseEntity *pBreaker )
{
	BaseClass::OnBreak( vecVelocity, angVel, pBreaker );

	if ( m_hAttacker == NULL )
	{
		m_hAttacker = ToBaseCombatCharacter( pBreaker );
	}

	Detonate();
}


//------------------------------------------------------------------------------
void CFuelBarrelProp::Detonate( void )
{	
	//const Vector vecMins = WorldAlignMins();
	//const Vector vecMaxs = WorldAlignMaxs();
	const QAngle angOrientation = GetAbsAngles();
	Vector vecPosition = WorldSpaceCenter();

	Vector vecTraceStart = vecPosition;// + Vector( 0, 0, vecMaxs.z );
	Vector vecTraceEnd = vecPosition + Vector( 0, 0, -128.0f );
	trace_t ground_trace;
	UTIL_TraceLine( vecTraceStart, vecTraceEnd, MASK_SHOT_HULL, this, COLLISION_GROUP_NONE, &ground_trace );



	if ( fuel_barrel_debug.GetBool() )
	{
		Msg( "prop_fuel_barrel exploding with attacker %s %s \n", m_hAttacker ? m_hAttacker->GetClassname() : "UNKNOWN", m_hAttacker ? STRING(m_hAttacker->GetEntityName()) : "" );
		NDebugOverlay::Cross3D( vecPosition, 10.0f, 0,0,255, true, 5.0f );
	}



	// essplode!



	// tell the bots an HE grenade has exploded
	if ( CTerrorPlayer * pPlayer = ToTerrorPlayer(m_hBreaker) )
	{
		IGameEvent * event = gameeventmanager->CreateEvent( "hegrenade_detonate" );
		if ( event )
		{
			event->SetInt( "userid", pPlayer->GetUserID() );
			event->SetFloat( "x", GetAbsOrigin().x );
			event->SetFloat( "y", GetAbsOrigin().y );
			event->SetFloat( "z", GetAbsOrigin().z );
			gameeventmanager->FireEvent( event );
		}
	}

	// Screen Shake
	{
		const float flAmplitude = fuel_barrel_screen_shake_amplitude.GetFloat();
		const float flFrequency = fuel_barrel_screen_shake_frequency.GetFloat();
		const float flDuration = fuel_barrel_screen_shake_duration.GetFloat();
		const float flRadius = fuel_barrel_screen_shake_radius.GetFloat();
		UTIL_ScreenShake( vecPosition, flAmplitude, flFrequency, flDuration, flRadius, SHAKE_START );
	}


	// Detonation particle
	if ( m_DetonateParticles != NULL_STRING )
	{
		DispatchParticleEffect( STRING(m_DetonateParticles), vecPosition, vec3_angle );
	}


	// Boom Sound
	if ( NULL_STRING != m_DetonateSound )
	{
		EmitSound( STRING(m_DetonateSound) );
	}


	// Scorch Decal
	if ( false )
	{
		// this looks too weak at the moment
		UTIL_DecalTrace( &ground_trace, "MolotovScorch" );
	}


	// Radius Damage
	{
		const float flDamageAmount = fuel_barrel_damage_amount.GetFloat();
		const float flDamageRadius = fuel_barrel_damage_radius.GetFloat();
		const Vector vecBlastForce = vec3_origin;
		CTakeDamageInfo info( this, m_hAttacker, vecBlastForce, vecPosition, flDamageAmount, DMG_BLAST );
		RadiusDamage( info, vecPosition, flDamageRadius, CLASS_NONE, this );
	}


	// Spawn the base
	// Do this after radius damage, so that it doesn't block the damage... 
	if ( m_BasePiece != NULL_STRING )
	{
		if ( CPhysicsProp *pBasePiece = (CPhysicsProp*)CBaseEntity::CreateNoSpawn( "prop_physics", vecPosition, angOrientation, this ) )
		{
			pBasePiece->SetModelName( m_BasePiece );
			DispatchSpawn( pBasePiece );
			//OnSpawnBreakProp(pBasePiece);		
			pBasePiece->SetLocalVelocity( GetLocalVelocity() );
			
			Vector vecForward, vecUp, vecRight;
			AngleVectors( angOrientation, &vecForward, &vecRight, &vecUp );

			Vector vecImpulse = RandomFloat(700,1000) * -vecUp * Vector(1.0f, 1.0f, 1.5f);

			pBasePiece->ApplyLocalAngularVelocityImpulse( RandomAngularImpulse(-20,20) );
			pBasePiece->ApplyAbsVelocityImpulse( vecImpulse );			

			if ( fuel_barrel_debug.GetBool() )
			{
				NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + vecImpulse, 0, 0, 255, true, 5.0f );
			}

		}
	}

	// Spawn the pieces
	for ( int i = 0; i < MAX_FLYING_PIECES; i++ )
	{
		if ( m_FlyingPiece[i] == NULL_STRING )
			continue;

		if ( CFuelBarrelPiece *pBreakPiece = CFuelBarrelPiece::Create( vecPosition, angOrientation, m_FlyingPiece[i], m_FlyingParticles ) )
		{
			//OnSpawnBreakProp(pBreakPiece);

			pBreakPiece->SetLocalVelocity( GetLocalVelocity() );
			pBreakPiece->ApplyLocalAngularVelocityImpulse( RandomAngularImpulse(-20,20) );
			pBreakPiece->ApplyAbsVelocityImpulse( Vector(RandomFloat(-200,200),RandomFloat(-200,200),RandomFloat(700,1000)) );								
		}

	}


	// Start a fire
	if ( CInferno *inferno = (CInferno*)CBaseEntity::Create( "inferno", vecPosition, angOrientation, m_hAttacker ) )
	{
		const int nMaxFires = fuel_barrel_flame_instances.GetInt();
		const Vector vecNormal = ground_trace.DidHit() ? ground_trace.plane.normal : Vector(0,0,1);
		const Vector vecVelocity = vec3_origin;

		inferno->SetMaxFlames( nMaxFires );
		inferno->StartBurning( vecPosition, vecNormal, vecVelocity );
	}

}