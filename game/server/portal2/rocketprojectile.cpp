//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Tripwire laser that fires a rocket when crossed 
//
//===============================================================================

#include "cbase.h"
#include "rocketprojectile.h"
#include "soundenvelope.h"			// for looping sound effects
#include "prop_rockettripwire.h"
#include "explode.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


#define ROCKET_PROJECTILE_FIRE_SOUND "NPC_FloorTurret.RocketFire"
#define ROCKET_PROJECTILE_LOOPING_SOUND "NPC_FloorTurret.RocketFlyLoop"

#define ROCKET_TURRET_PROJECTILE_NAME "models/props_bts/rocket.mdl"
//#define ROCKET_TURRET_PROJECTILE_NAME "models/weapons/w_missile_launch.mdl"

BEGIN_DATADESC( CRocket_Turret_Projectile )

	DEFINE_FIELD( m_hLauncher,		FIELD_EHANDLE ),
	DEFINE_FUNCTION( MissileTouch ),
	DEFINE_SOUNDPATCH( m_pAmbientSound ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( rocket_turret_projectile, CRocket_Turret_Projectile );

//-----------------------------------------------------------------------------
// Projectile methods
//-----------------------------------------------------------------------------
void CRocket_Turret_Projectile::Spawn( void )
{
	Precache();
	BaseClass::Spawn();

	SetSolid( SOLID_BBOX );
	SetModel( ROCKET_TURRET_PROJECTILE_NAME );
	UTIL_SetSize( this, -Vector(8,8,8), Vector(8,8,8) );

	SetThink( NULL );
	SetMoveType( MOVETYPE_VPHYSICS );
	CreateVPhysics();

	m_takedamage = DAMAGE_YES;
	m_iHealth = m_iMaxHealth = 100;
	m_bloodColor = DONT_BLEED;

	SetTouch ( &CRocket_Turret_Projectile::MissileTouch );

	CreateSounds();
	CreateSmokeTrail();

	EmitSound ( ROCKET_PROJECTILE_FIRE_SOUND );
}

bool CRocket_Turret_Projectile::CreateVPhysics()
{
	SetSolid( SOLID_OBB );

	float flSize = 2.f;

	SetCollisionBounds( Vector(-flSize, -flSize, -flSize), Vector(flSize, flSize, flSize) );
	objectparams_t params = g_PhysDefaultObjectParams;
	params.pGameData = static_cast<void *>(this);
	int nMaterialIndex = physprops->GetSurfaceIndex("metal_bouncy");
	IPhysicsObject *pPhysicsObject = physenv->CreateSphereObject( flSize, nMaterialIndex, GetAbsOrigin(), GetAbsAngles(), &params, false );
	if ( !pPhysicsObject )
		return false;

	VPhysicsSetObject( pPhysicsObject );
	SetMoveType( MOVETYPE_VPHYSICS );
	pPhysicsObject->Wake();

	pPhysicsObject->SetMass( 10.f );
	pPhysicsObject->EnableGravity( false );
	pPhysicsObject->EnableDrag( false );

	float flDamping = 0.0f;
	float flAngDamping = 0.5f;
	pPhysicsObject->SetDamping( &flDamping, &flAngDamping );
	pPhysicsObject->SetInertia( Vector( 1e30, 1e30, 1e30 ) );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pOther - 
//-----------------------------------------------------------------------------
void CRocket_Turret_Projectile::MissileTouch( CBaseEntity *pOther )
{
	Assert( pOther );
	Vector vVel = GetAbsVelocity();

	// Touched my launcher, and is heading towards that launcher
	if ( pOther == m_hLauncher.Get() )
	{
		Dissolve( NULL, gpGlobals->curtime + 0.1f, false, ENTITY_DISSOLVE_NORMAL );
		Vector vBounceVel = Vector( -vVel.x, -vVel.y, 200 );
		SetAbsVelocity (  vBounceVel * 0.1f );
		QAngle vBounceAngles;
		VectorAngles( vBounceVel, vBounceAngles );
		SetAbsAngles ( vBounceAngles );
		SetLocalAngularVelocity ( QAngle ( 180, 90, 45 ) );
		UTIL_Remove ( m_hRocketTrail );

		SetSolid ( SOLID_NONE );

		if( m_hRocketTrail )
		{
			m_hRocketTrail->SetLifetime(0.1f);
			m_hRocketTrail = NULL;
		}
		return;
	}

	// Don't touch triggers (but DO hit weapons)
	if ( pOther->IsSolidFlagSet(FSOLID_TRIGGER|FSOLID_VOLUME_CONTENTS) && pOther->GetCollisionGroup() != COLLISION_GROUP_WEAPON )
		return;

	Explode();
}

void CRocket_Turret_Projectile::VPhysicsCollision( int index, gamevcollisionevent_t *pEvent )
{
	BaseClass::VPhysicsCollision( index, pEvent );

	trace_t tr;
	Vector vPreVelocity = pEvent->preVelocity[index];
	
	// Trace out for the surface we hit
	CBaseEntity *pTraceEntity = pEvent->pEntities[index];
	UTIL_TraceLine( GetAbsOrigin() - vPreVelocity * gpGlobals->frametime, GetAbsOrigin() + vPreVelocity * 2.0f * gpGlobals->frametime, MASK_SOLID, pTraceEntity, COLLISION_GROUP_NONE, &tr );

	// Check if we should reflect off the surface we hit
	Vector vStart, vDir;
	if( UTIL_Paint_Reflect( tr, vStart, vDir ) )
	{
		QAngle vAngles;
		VectorAngles( vDir, vAngles ); 

		IPhysicsObject* pPhys = VPhysicsGetObject();
		if( pPhys )
		{
			Vector vNewVel = vDir * vPreVelocity.Length();
			Vector vPos;
			pPhys->GetPosition( &vPos, NULL );
			pPhys->SetPosition( vPos, vAngles, true );
			pPhys->SetVelocityInstantaneous( &vNewVel, NULL );
		}
		SetAbsAngles( vAngles );
	}
	else
	{
		Explode();
	}

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CRocket_Turret_Projectile::Explode( void )
{
	// Don't explode against the skybox. Just pretend that 
	// the missile flies off into the distance.
	Vector forward;

	GetVectors( &forward, NULL, NULL );

	trace_t tr;
	UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + forward * 16, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

	m_takedamage = DAMAGE_NO;
	if( tr.fraction == 1.0 || !(tr.surface.flags & SURF_SKY) )
	{
		DoExplosion();
	}
	
	// Always kill the func_breakable that we hit
	if( tr.m_pEnt && FClassnameIs( tr.m_pEnt, "func_breakable" ) )
	{
		CTakeDamageInfo info( this, this, tr.m_pEnt->GetHealth(), DMG_BLAST );

		info.SetDamagePosition( GetAbsOrigin() );
		info.SetDamageForce( Forward() * 500 );

		tr.m_pEnt->TakeDamage( info );
	}

	if( m_hRocketTrail )
	{
		m_hRocketTrail->SetLifetime(0.1f);
		m_hRocketTrail = NULL;
	}

	PhysCallbackRemove( this->NetworkProp() );
}

void CRocket_Turret_Projectile::Precache( void )
{
	BaseClass::Precache();

	// Missile model
	//PrecacheModel( "models/weapons/w_missile_launch.mdl" );

	PrecacheScriptSound( ROCKET_PROJECTILE_LOOPING_SOUND );
	PrecacheScriptSound ( ROCKET_PROJECTILE_FIRE_SOUND );
	PrecacheModel ( ROCKET_TURRET_PROJECTILE_NAME );
}

// When teleported (usually by portal)
void CRocket_Turret_Projectile::NotifySystemEvent(CBaseEntity *pNotify, notify_system_event_t eventType, const notify_system_event_params_t &params )
{
	// On teleport, we record a pointer to the portal we are arriving at
	if ( eventType == NOTIFY_EVENT_TELEPORT )
	{
		// HACK: Clearing the owner allows collisions with launcher.
		// Players have had trouble realizing a launcher's own rockets don't kill it
		// because they didn't ever collide. We do this after a portal teleport so it avoids self-collisions on launch.
		SetOwnerEntity( NULL );

		// Restart smoke trail
		UTIL_Remove( m_hRocketTrail );
		m_hRocketTrail = NULL; // This shouldn't leak cause the pointer has been handed to the delete list
		CreateSmokeTrail();
	}
}

void CRocket_Turret_Projectile::SetLauncher ( EHANDLE hLauncher )
{
	m_hLauncher = hLauncher;
}

void CRocket_Turret_Projectile::DoExplosion( void )
{
	
	ExplosionCreate( GetAbsOrigin(), GetAbsAngles(), GetOwnerEntity(), 200, 100, 
		SF_ENVEXPLOSION_NOSPARKS | SF_ENVEXPLOSION_NODLIGHTS | SF_ENVEXPLOSION_NOSMOKE, 100.0f, this);

	string_t strTurretName = AllocPooledString( "npc_portal_turret_floor" );
	string_t strPropName = AllocPooledString( "prop_physics" );
	string_t strCubeName = AllocPooledString( "prop_weighted_cube" );

	Vector vecRadius(128,128,128);
	CBaseEntity *pEnts[128];
	int nNumFound = UTIL_EntitiesInBox( pEnts, ARRAYSIZE(pEnts), GetAbsOrigin()-vecRadius, GetAbsOrigin()+vecRadius, 0 );
	for ( int i = 0; i < nNumFound; i++ )
	{
		if ( pEnts[i] == NULL )
			continue;

		// Must be of a limited class of objects we care about
		if ( pEnts[i]->m_iClassname != strTurretName && 
			pEnts[i]->m_iClassname != strPropName && 
			pEnts[i]->m_iClassname != strCubeName )
			continue;

		trace_t tr;
		UTIL_TraceLine( GetAbsOrigin(), pEnts[i]->WorldSpaceCenter(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );
		if ( tr.fraction < 1.0f )
			continue;

		// Explode a bit behind our center to make sure we knock forward
		// We were seeing bugs with turrets not knocking over after a direct hit
		Vector vForward;
		GetVectors( &vForward, NULL, NULL );
		Vector vDamagePos = GetAbsOrigin() - vForward * 5.0f;

		CTakeDamageInfo info( this, this, 200, DMG_BLAST );
		info.SetDamagePosition( vDamagePos );
		CalculateExplosiveDamageForce( &info, (pEnts[i]->GetAbsOrigin() - vDamagePos), vDamagePos );

		pEnts[i]->VPhysicsTakeDamage( info );
	}
}

void CRocket_Turret_Projectile::CreateSounds()
{
	if (!m_pAmbientSound)
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

		CPASAttenuationFilter filter( this );

		m_pAmbientSound = controller.SoundCreate( filter, entindex(), ROCKET_PROJECTILE_LOOPING_SOUND );
		controller.Play( m_pAmbientSound, 1.0, 100 );
	}
}


void CRocket_Turret_Projectile::StopLoopingSounds()
{
	CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

	controller.SoundDestroy( m_pAmbientSound );
	m_pAmbientSound = NULL;

	BaseClass::StopLoopingSounds();
}


void CRocket_Turret_Projectile::CreateSmokeTrail( void )
{
	if ( m_hRocketTrail )
		return;

	// Smoke trail.
	if ( (m_hRocketTrail = RocketTrail::CreateRocketTrail()) != NULL )
	{
		m_hRocketTrail->m_Opacity = 0.2f;
		m_hRocketTrail->m_SpawnRate = 100;
		m_hRocketTrail->m_ParticleLifetime = 0.8f;
		m_hRocketTrail->m_StartColor.Init( 0.65f, 0.65f , 0.65f );
		m_hRocketTrail->m_EndColor.Init( 0.0, 0.0, 0.0 );
		m_hRocketTrail->m_StartSize = 8;
		m_hRocketTrail->m_EndSize = 32;
		m_hRocketTrail->m_SpawnRadius = 4;
		m_hRocketTrail->m_MinSpeed = 2;
		m_hRocketTrail->m_MaxSpeed = 16;

		m_hRocketTrail->SetLifetime( 999 );
		m_hRocketTrail->FollowEntity( this, NULL );
	}
}

void CRocket_Turret_Projectile::UpdateOnRemove( void )
{
	StopLoopingSounds();
	if ( m_hRocketTrail )
	{
		UTIL_Remove ( m_hRocketTrail );
	}
	BaseClass::UpdateOnRemove();
}





static void fire_rocket_projectile_f( void )
{
	CBasePlayer *pPlayer = (CBasePlayer *)UTIL_GetCommandClient();

	Vector ptEyes, vForward;
	QAngle vLookAng;
	ptEyes = pPlayer->EyePosition();
	pPlayer->EyeVectors( &vForward );
	vLookAng = pPlayer->EyeAngles();

	CRocket_Turret_Projectile *pRocket = (CRocket_Turret_Projectile *) CBaseEntity::Create( "rocket_turret_projectile", ptEyes, vLookAng, pPlayer );

	if ( !pRocket )
		return;

	pRocket->SetThink( NULL );
	pRocket->SetMoveType( MOVETYPE_FLY );

	pRocket->SetModel( ROCKET_TURRET_PROJECTILE_NAME );
	UTIL_SetSize( pRocket, vec3_origin, vec3_origin );

	pRocket->CreateSmokeTrail();

	pRocket->SetAbsVelocity( vForward * 550 );
	pRocket->SetLauncher ( NULL );
}

ConCommand fire_rocket_projectile( "fire_rocket_projectile", fire_rocket_projectile_f, "Fires a rocket turret projectile from the player's eyes for testing.", FCVAR_CHEAT );