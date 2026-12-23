//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//

#include "cbase.h"
#include "prop_exploding_futbol.h"
#include "portal/weapon_physcannon.h"
#include "explode.h"
#include "debugoverlay_shared.h"
#include "indicator_panel.h"
#include "fmtstr.h"
#include "physobj.h"
#include "movevars_shared.h"

#include "CegClientWrapper.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define EXPLODING_FUTBOL_MODEL_NAME	"models/npcs/personality_sphere_angry.mdl"
#define TRAIL_EFFECT_NAME "bomb_trail"

#define EXPLODING_FUTBOL_ANIM_THINK_RATE 0.1f

char *g_szExplodingFutbolAnimThinkContext = "ExplodingFutbolAnimateThinkContext";
char *g_szExplodingFutbolTimerThinkContext = "ExplodingFutbolTimerThinkContext";
char *g_szExplodingFutbolKillThinkContext = "ExplodingFutbolKillThinkContext";

ConVar exploding_futbol_explosion_debug( "exploding_futbol_explosion_debug", "0", FCVAR_CHEAT, "Debug the explosion of the exploding futbol." );
ConVar exploding_futbol_use_cooldown_time( "exploding_futbol_use_cooldown_time", "0.7f", FCVAR_CHEAT, "The cooldown time for the use key after the player picks up the futbol." );
ConVar exploding_futbol_explosion_radius( "exploding_futbol_explosion_radius", "200", FCVAR_CHEAT, "The radius of the explosion for the exploding futbol." );
ConVar exploding_futbol_explosion_magnitude( "exploding_futbol_explosion_magnitude", "0", FCVAR_CHEAT, "The magnitude of the explosion for the exploding futbol." );
ConVar exploding_futbol_explosion_damage( "exploding_futbol_explosion_damage", "25.0f", FCVAR_CHEAT, "The damage of the explosion for the exploding futbol." );
ConVar exploding_futbol_explosion_damage_falloff( "exploding_futbol_explosion_damage_falloff", "0.75f", FCVAR_CHEAT, "The percentage of damage taken at the edge of the explosion." );
ConVar exploding_futbol_start_color( "exploding_futbol_start_color", "255 255 255 255", FCVAR_CHEAT, "The starting color of the exploding futbol." );
ConVar exploding_futbol_end_color( "exploding_futbol_end_color", "255 106 0 255", FCVAR_CHEAT, "The ending color of the exploding futbol, before it starts the final explode sequence." );
ConVar exploding_futbol_flash_start_color( "exploding_futbol_flash_start_color", "255 255 0 255", FCVAR_CHEAT, "The start color for the futbol flashing before it explodes." );
ConVar exploding_futbol_flash_end_color( "exploding_futbol_flash_end_color", "255 0 0 255", FCVAR_CHEAT, "The final color of the exploding futbol, right before it explodes." );
ConVar exploding_futbol_flash_start_time( "exploding_futbol_flash_start_time", "3.0f", FCVAR_CHEAT, "The time before the futbol explodes when it start to flash." );
ConVar exploding_futbol_flash_duration( "exploding_futbol_flash_duration", "1.0f", FCVAR_CHEAT, "The flash duration of the exploding futbol, right before it explodes." );
ConVar exploding_futbol_hit_breakables( "exploding_futbol_hit_breakables", "1", FCVAR_CHEAT, "If the exploding futbol should hit breakable entities." );
ConVar exploding_futbol_explode_on_fizzle( "exploding_futbol_explode_on_fizzle", "0", FCVAR_CHEAT, "If the exploding futbol should explode when it fizzles." );
ConVar exploding_futbol_physics_punt_player( "exploding_futbol_physics_punt_player", "1", FCVAR_CHEAT, "Physically perturb the player when the explosion hits them" );
ConVar exploding_futbol_phys_mag( "exploding_futbol_phys_mag", "100", FCVAR_CHEAT, "Magnitude of physics force for an exploding futbol" );
ConVar exploding_futbol_phys_rad( "exploding_futbol_phys_rad", "45", FCVAR_CHEAT, "Magnitude of physics force for an exploding futbol" );
ConVar sv_futbol_funnel_max_correct("sv_futbol_funnel_max_correct", "128.f", FCVAR_DEVELOPMENTONLY, "Max distance to move our hit-target if there's a portal nearby it");

//The entities that are affected by the exploding futbol's explosion
static char *g_psxExplodableEntities[] = 
{
	"npc_portal_turret_floor",
	"prop_weighted_cube",
	"prop_physics",
	"func_breakable",
	"player",

	NULL,
};

BEGIN_DATADESC( CPropExplodingFutbol )
	DEFINE_KEYFIELD( m_strSpawnerName, FIELD_STRING, "SpawnerName" ),
	DEFINE_KEYFIELD( m_bShouldRespawn, FIELD_BOOLEAN, "ShouldRespawn" ),
	DEFINE_KEYFIELD( m_bExplodeOnTouch, FIELD_BOOLEAN, "ExplodeOnTouch" ),

	DEFINE_FIELD( m_Holder, FIELD_INTEGER ),
	DEFINE_FIELD( m_hLastHeldByPlayer, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bTimerActive, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flExplosionTimer, FIELD_FLOAT ),
	DEFINE_FIELD( m_flTotalTimer, FIELD_FLOAT ),
	DEFINE_FIELD( m_flLastTickTime, FIELD_TIME ),
	DEFINE_FIELD( m_flLastTimerSoundTime, FIELD_TIME ),
	DEFINE_FIELD( m_flLastFlashTime, FIELD_TIME ),

	DEFINE_THINKFUNC( AnimThink ),
	DEFINE_THINKFUNC( TimerThink ),
	DEFINE_THINKFUNC( KillThink ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Explode", InputExplode ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Dissolve", InputDissolve ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_exploding_futbol, CPropExplodingFutbol );

CPropExplodingFutbol::CPropExplodingFutbol( void )
		: m_Holder( EXPLODING_FUTBOL_HELD_BY_NONE ),
		  m_hLastHeldByPlayer( NULL ),
		  m_strSpawnerName( NULL_STRING ),
		  m_bTimerActive( false ),
		  m_flExplosionTimer( 0.0f ),
		  m_flTotalTimer( 0.0f ),
		  m_flLastTickTime( 0.0f ),
		  m_flLastTimerSoundTime( 0.0f ),
		  m_flLastFlashTime( 0.0f ),
		  m_bExplodeOnTouch( true )
{
}


void CPropExplodingFutbol::Precache( void )
{
	BaseClass::Precache();
	PrecacheModel( EXPLODING_FUTBOL_MODEL_NAME );

	PrecacheScriptSound( "NPC_FloorTurret.DeployingKlaxon" );
	PrecacheScriptSound( "Portal.room1_TickTock" );
	PrecacheScriptSound( "EnergyBall.Explosion" );

	PrecacheParticleSystem( TRAIL_EFFECT_NAME );
}


void CPropExplodingFutbol::Spawn( void )
{
	SetModelName( MAKE_STRING(EXPLODING_FUTBOL_MODEL_NAME) );
	KeyValue( "model", EXPLODING_FUTBOL_MODEL_NAME );

	ResetSequence( LookupSequence( "rot" ) );
	SetContextThink( &CPropExplodingFutbol::AnimThink, gpGlobals->curtime + EXPLODING_FUTBOL_ANIM_THINK_RATE, g_szExplodingFutbolAnimThinkContext );

	BaseClass::Spawn();

	//Force these flags to allow pickup of motion disabled futbols
	AddSpawnFlags( SF_PHYSPROP_ENABLE_PICKUP_OUTPUT | SF_PHYSPROP_ENABLE_ON_PHYSCANNON );
	
	DispatchParticleEffect( TRAIL_EFFECT_NAME, PATTACH_ABSORIGIN_FOLLOW, this );
}


void CPropExplodingFutbol::VPhysicsUpdate( IPhysicsObject *pPhysics )
{
	BaseClass::VPhysicsUpdate( pPhysics );

	Vector vVelocity, vPosition;
	pPhysics->GetVelocity( &vVelocity, NULL );
	pPhysics->GetPosition( &vPosition, NULL );
	
	if ( vVelocity[2] < 0.0f )
	{
		Vector vPropOrigin;
		pPhysics->GetPosition( &vPropOrigin, NULL );

		// Figure out which portal we want to funnel into
		int iPortalCount = CPortal_Base2D_Shared::AllPortals.Count();
		if( iPortalCount != 0 )
		{
			CPortal_Base2D *pFunnelInto = NULL;
			Vector vPropToFunnelPortal;
			float fClosestFunnelPortalDistSqr = FLT_MAX;

			CPortal_Base2D **pPortals = CPortal_Base2D_Shared::AllPortals.Base();
			for( int i = 0; i != iPortalCount; ++i )
			{
				CPortal_Base2D *pTempPortal = pPortals[i];
				if( pTempPortal->IsActivedAndLinked() )
				{
					// Make sure it's a floor portal
					if ( !pTempPortal->IsFloorPortal() )
						continue;

					Vector vPropToPortal = pTempPortal->GetAbsOrigin() - vPropOrigin;

					// make sure that the portal isn't too far away and we aren't past it.
					if ( ( vPropToPortal.z < -1024.0f) || (vPropToPortal.z >= 0.0f) )
						continue;

					float fDistSqr = vPropToPortal.Length2DSqr();
					if( fDistSqr < fClosestFunnelPortalDistSqr )
					{
						fClosestFunnelPortalDistSqr = fDistSqr;
						pFunnelInto = pTempPortal;
						vPropToFunnelPortal = vPropToPortal;
					}
				}
			}

			if ( pFunnelInto )
			{
				const float flHeightFromPortal = -vPropToFunnelPortal.z;
	
				// Figure out how long until we hit the portal
				const float flVerticalSpeed = vVelocity.z;
				const float flGravity = sv_gravity.GetFloat();

				// Solve when we hit
				float flRoot1, flRoot2;
				SolveQuadratic( -flGravity, 2.f * flVerticalSpeed, 2.f * flHeightFromPortal, flRoot1, flRoot2 );
				float flTimeToPortal = flRoot1 > 0.f ? flRoot1 : flRoot2;
				if( flRoot2 < flRoot1 && flRoot2 >= 0.f && flRoot1 >= 0.f )
					flTimeToPortal = flRoot2;

				// Solve where we're going to hit
				Vector vPortalPos = pFunnelInto->GetAbsOrigin();
				Vector vPredictedHitPos = vPosition + (vVelocity * flTimeToPortal);
				vPredictedHitPos.z = vPortalPos.z;

				// Figure out if we're within our correction tollerance
				float flMissDist = (vPortalPos - vPredictedHitPos).Length2D();
				if( flMissDist > pFunnelInto->GetHalfWidth() && flMissDist < sv_futbol_funnel_max_correct.GetFloat() && flTimeToPortal > 0 )
				{
					//Change velocity to hit the portal
					Vector vVelocityToHitPortal = vPropToFunnelPortal / flTimeToPortal;
					vVelocityToHitPortal.z = vVelocity.z;

					pPhysics->SetVelocity( &vVelocityToHitPortal, NULL );
				}
			}
		}
	}
}


ExplodingFutbolHolderType_t CPropExplodingFutbol::GetHolder( void )
{
	return m_Holder;
}


void CPropExplodingFutbol::SetHolder( ExplodingFutbolHolderType_t holder )
{
	m_Holder = holder;
}


CPortal_Player* CPropExplodingFutbol::GetLastPlayerToHold( void )
{
	return m_hLastHeldByPlayer.Get();
}

void CPropExplodingFutbol::InputExplode( inputdata_t &in )
{
	KillFutbol();
}

void CPropExplodingFutbol::InputDissolve( inputdata_t &in )
{
	Dissolve( NULL, gpGlobals->curtime, false, ENTITY_DISSOLVE_NORMAL );	
}

void CPropExplodingFutbol::KillFutbol( void )
{
	//Kill the futbol which will cause it explode
	CTakeDamageInfo info( this, this, GetHealth(), DMG_BLAST );

	info.SetDamagePosition( GetAbsOrigin() );
	info.SetDamageForce( Forward() * 500 );

	//TakeDamage( info );
	Event_Killed( info );
}


void CPropExplodingFutbol::DestroyFutbol( bool bExplode )
{
	if( bExplode )
	{
		ExplodeFutbol();
	}
}


void CPropExplodingFutbol::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );

	DestroyFutbol( IsDissolving() == false );
}


void CPropExplodingFutbol::ExplodeFutbol( void )
{
	float flExplosionRadius = exploding_futbol_explosion_radius.GetFloat();

	//Clear the list of exploded entities;
	m_ExplodedEntities.RemoveAll();

	//Create an explosion where the futbol exploded
	ExplosionCreate( GetAbsOrigin(), GetAbsAngles(), GetOwnerEntity(),
					 exploding_futbol_explosion_magnitude.GetInt(),
					 flExplosionRadius,
					 SF_ENVEXPLOSION_NOSPARKS | SF_ENVEXPLOSION_NODLIGHTS | SF_ENVEXPLOSION_NOSMOKE,
					 exploding_futbol_explosion_damage.GetFloat(), this );


	if ( exploding_futbol_physics_punt_player.GetBool() )
	{
		CreatePhysExplosion( GetAbsOrigin(), exploding_futbol_phys_mag.GetFloat(), exploding_futbol_phys_rad.GetFloat(), NULL_STRING, 25, SF_PHYSEXPLOSION_RADIAL | SF_PHYSEXPLOSION_NODAMAGE | SF_PHYSEXPLOSION_PUSH_PLAYER | SF_PHYSEXPLOSION_DISORIENT_PLAYER | SF_PHYSEXPLOSION_TEST_LOS );
	}

	PortalRadiusExtensionVector portalRadiusExtensions;
	ExtendRadiusThroughPortals( GetAbsOrigin(), GetAbsAngles(), flExplosionRadius, portalRadiusExtensions );
	for( int i = 0; i < portalRadiusExtensions.Count(); ++i )
	{
		DoExplosion( portalRadiusExtensions[i].vecOrigin, flExplosionRadius, portalRadiusExtensions[i].pPortalTo );
	}
}


void CPropExplodingFutbol::DamageEntity( CBaseEntity *pEntity, const Vector &vecCenter, const Vector &vecForward )
{
	Vector vecDamagePos = vecCenter - vecForward * 5.0f;

	//Damage the player
	if( pEntity->IsPlayer() )
	{
		float flDist = vecCenter.DistTo( pEntity->GetAbsOrigin() );

		//Calculate the amount of damage the player will take based on the distance from the explosion
		float flBaseDamage = exploding_futbol_explosion_damage.GetFloat();
		float flPercent = flDist / exploding_futbol_explosion_radius.GetFloat();
		float flDamage = Lerp( flPercent, flBaseDamage, flBaseDamage * exploding_futbol_explosion_damage_falloff.GetFloat() );

		if( exploding_futbol_explosion_debug.GetBool() )
		{
			CFmtStr msg;
			msg.sprintf( "Distance: %f, Percent: %f, Damage: %f\n", flDist, flPercent, flDamage );
			NDebugOverlay::Text( pEntity->GetAbsOrigin(), msg, true, 10.0f );
		}

		CTakeDamageInfo info( this, this, flDamage, DMG_BLAST );
		info.SetDamagePosition( vecDamagePos );

		pEntity->TakeDamage( info );
	}
	else
	{
		//Break any func_breakables 
		if( exploding_futbol_hit_breakables.GetBool() && FClassnameIs( pEntity, "func_breakable" ) )
		{
			CTakeDamageInfo info( this, this, pEntity->GetHealth(), DMG_BLAST );
			info.SetDamagePosition( vecCenter );
			info.SetDamageForce( vecForward * exploding_futbol_explosion_damage.GetFloat() );

			pEntity->TakeDamage( info );
		}
		else
		{
			//Apply force to any other objects
			CTakeDamageInfo info( this, this, exploding_futbol_explosion_damage.GetFloat(), DMG_BLAST );
			info.SetDamagePosition( vecDamagePos );
			CalculateExplosiveDamageForce( &info, ( pEntity->GetAbsOrigin() - vecDamagePos ), vecDamagePos );

			pEntity->VPhysicsTakeDamage( info );
		}
	}
}


void CPropExplodingFutbol::DoExplosion( const Vector &vecCenter, float flExplosionRadius, CPortal_Base2D *pPortal /*= NULL*/ )
{
	bool bDebugging = exploding_futbol_explosion_debug.GetBool();
	Color debugColor( 0, 255, 255 );
	if( pPortal )
	{
		debugColor = Color( 255, 0, 255 );
	}

	CBaseEntity *pEnts[128];
	int nNumFound = UTIL_EntitiesInSphere( pEnts, ARRAYSIZE( pEnts ), vecCenter, flExplosionRadius, 0 );
	for( int i = 0; i < nNumFound; ++i )
	{
		if( pEnts[i] == NULL )
		{
			continue;
		}

		//Test if this entity is explodable
		bool bTestEntity = false;
		int x = 0;
		while ( g_psxExplodableEntities[x] )
		{
			if ( FClassnameIs( pEnts[i], g_psxExplodableEntities[x] ) )
			{
				bTestEntity = true;
				break;
			}

			++x;
		}

		if( !bTestEntity )
		{
			continue;
		}

		//Test if this entity has already been affected by this explosion
		//Entities can get exploded more than once since the explosion can go through a portal
		//and hit the same entity again
		int iExplodedEntitiesCount = m_ExplodedEntities.Count();
		for( int j = 0; j < iExplodedEntitiesCount; ++j )
		{
			if( m_ExplodedEntities[j] == pEnts[i] )
			{
				bTestEntity = false;
				break;
			}
		}

		bool bSuccess = false;

		//Test this entity
		if( bTestEntity )
		{
			Vector vecRayStart = vecCenter;
			Vector vecRayEnd = pEnts[i]->GetAbsOrigin();

			//Ignore all the entities that have already been damaged
			CTraceFilterSimpleList traceFilter( COLLISION_GROUP_NONE );
			traceFilter.AddEntityToIgnore( this );
			for( int j = 0; j < iExplodedEntitiesCount; ++j )
			{
				traceFilter.AddEntityToIgnore( m_ExplodedEntities[j] );
			}

			if( !pPortal )
			{
				//Trace from the position of the explosion to the position of the entity
				Ray_t entRay;
				entRay.Init( vecRayStart, vecRayEnd );
				trace_t trace;
				UTIL_TraceRay( entRay, MASK_SHOT, &traceFilter, &trace );

				//If the trace is blocked by the world then don't damage the entity
				if( !trace.m_pEnt->IsWorld() )
				{
					bSuccess = true;
					DamageEntity( pEnts[i], vecCenter, Forward() );
				}

			}
			else //Test if the explosion hit this entity
			{

				//Transform the position of the entity as if it were behind the in portal of the explosion
				CPortal_Base2D *pInPortal = pPortal->GetLinkedPortal();
				Vector vecEndPos = vecRayEnd;
				UTIL_Portal_PointTransform( pPortal->MatrixThisToLinked(), vecEndPos, vecEndPos );

				//Trace from the position of the explosion to the transformed position of the entity through the portal
				Ray_t portalRay;
				portalRay.Init( GetAbsOrigin(), vecEndPos );
				trace_t trace;
				bool bPortalTrace = UTIL_Portal_TraceRay_Bullets( pInPortal, portalRay, MASK_SHOT, &traceFilter, &trace );

				//If the trace hit the entity
				if( bPortalTrace )
				{
					UTIL_Portal_PointTransform( pInPortal->MatrixThisToLinked(), GetAbsOrigin(), vecRayStart );
					Vector vecForward = pEnts[i]->GetAbsOrigin() - vecRayStart;
					VectorNormalize( vecForward );

					bSuccess = true;

					DamageEntity( pEnts[i], vecRayStart, vecForward );
				}

				if( bDebugging )
				{
					NDebugOverlay::Sphere( vecEndPos, 5.0f, 128, 255, 128, false, 10.0f );
					NDebugOverlay::Line( GetAbsOrigin(), vecEndPos, 0, 0, 255, false, 10.0f );
				}
			}

			if( bDebugging )
			{
				Color lineColor( 255, 0, 0 );

				if( bSuccess )
				{
					lineColor = Color( 0, 255, 0 );
				}

				NDebugOverlay::Sphere( vecRayStart, 2.0f, 255, 255, 0, false, 10.0f );
				NDebugOverlay::Line( vecRayStart, vecRayEnd, lineColor.r(), lineColor.g(), lineColor.b(), false, 10.0f );
				NDebugOverlay::Sphere( vecRayEnd, 2.0f, 0, 0, 255, false, 10.0f );
			}

			//Add this entity to the list of exploded entities
			m_ExplodedEntities.AddToTail( pEnts[i] );
		}
	}

	if( bDebugging )
	{
		NDebugOverlay::Sphere( vecCenter, flExplosionRadius, debugColor.r(), debugColor.g(), debugColor.b(), false, 10.0f );
		NDebugOverlay::Sphere( vecCenter, 2.0f, debugColor.r(), debugColor.g(), debugColor.b(), false, 10.0f );
	}
}


void CPropExplodingFutbol::ActivateFutbolTimer( float flTimer )
{
	m_flTotalTimer = flTimer;
	m_flExplosionTimer = flTimer;

	if( m_flExplosionTimer > 0.0f )
	{
		//Start the countdown timer if the futbol is timed
		m_bTimerActive = true;
		m_flLastTickTime = gpGlobals->curtime;
		m_flLastTimerSoundTime = gpGlobals->curtime - 1.0f;
		m_flLastFlashTime = gpGlobals->curtime;

		//Reset the color of the futbol
		Color futbolColor = exploding_futbol_start_color.GetColor();
		SetRenderColor( futbolColor.r(), futbolColor.g(), futbolColor.b() );

		SetContextThink( &CPropExplodingFutbol::TimerThink, gpGlobals->curtime + TICK_INTERVAL, g_szExplodingFutbolTimerThinkContext );
	}
}


void CPropExplodingFutbol::StopFutbolTimer( void )
{
	m_bTimerActive = false;

	//Reset the color of the futbol
	Color futbolColor = exploding_futbol_start_color.GetColor();
	SetRenderColor( futbolColor.r(), futbolColor.g(), futbolColor.b() );
}


void CPropExplodingFutbol::OnPhysGunPickup(CBasePlayer *pPhysGunUser, PhysGunPickup_t reason)
{
	//Keep track of the player holding the futbol
	CPortal_Player *pHoldingPlayer = ToPortalPlayer( pPhysGunUser );
	Assert( pHoldingPlayer );

	IPhysicsObject *pPhysicsObject = VPhysicsGetObject();
	Assert( pPhysicsObject );
	if( pPhysicsObject != NULL )
	{
		pPhysicsObject->EnableMotion( true );
	}

	if( reason == PICKED_UP_BY_PLAYER )
	{
		if( pHoldingPlayer )
		{
			pHoldingPlayer->SetUseKeyCooldownTime( exploding_futbol_use_cooldown_time.GetFloat() );
		}
	}

	//Check if the same player is grabbing the futbol
	bool bSamePlayer = false;

	if( GetLastPlayerToHold() == pHoldingPlayer && m_Holder == EXPLODING_FUTBOL_HELD_BY_NONE )
	{
		bSamePlayer = true;
	}

	m_hLastHeldByPlayer = pHoldingPlayer;

	if( m_Holder == EXPLODING_FUTBOL_HELD_BY_PLAYER )
	{
		CBasePlayer *pOtherPlayer = GetPlayerHoldingEntity( this );
		Assert( pOtherPlayer );
		if( pOtherPlayer )
		{
			pOtherPlayer->ForceDropOfCarriedPhysObjects();
		}
	}

	m_Holder = EXPLODING_FUTBOL_HELD_BY_PLAYER;
}


void CPropExplodingFutbol::OnPhysGunDrop(CBasePlayer *pPhysGunUser, PhysGunDrop_t reason)
{
	if( !pPhysGunUser )
	{
		return;
	}

	BaseClass::OnPhysGunDrop( pPhysGunUser, reason );

	//OnPhysGunDrop is called when the futbol has been accepted in the catcher.
	//So we need to check if the futbol is being held by the player before
	//setting the new holder to none

	//If the futbol is being held by a player then drop it
	if( m_Holder == EXPLODING_FUTBOL_HELD_BY_PLAYER )
	{
		m_Holder = EXPLODING_FUTBOL_HELD_BY_NONE;
	}
}


int CPropExplodingFutbol::OnTakeDamage( const CTakeDamageInfo &info )
{
	if( !m_bExplodeOnTouch ||
		m_Holder == EXPLODING_FUTBOL_HELD_BY_SPAWNER || m_Holder == EXPLODING_FUTBOL_HELD_BY_CATCHER )
	{
		return 0;
	}
	else
	{
		return BaseClass::OnTakeDamage( info );
	}
}


void CPropExplodingFutbol::OnFizzled( void )
{
	BaseClass::OnFizzled();

	DestroyFutbol( exploding_futbol_explode_on_fizzle.GetBool() );
}


void CPropExplodingFutbol::VPhysicsCollision( int index, gamevcollisionevent_t *pEvent )
{
	if( m_bExplodeOnTouch )
	{
		if( m_Holder == EXPLODING_FUTBOL_HELD_BY_NONE )
		{
			//Kill the futbol the next time it thinks
			SetContextThink( &CPropExplodingFutbol::KillThink, gpGlobals->curtime + TICK_INTERVAL, g_szExplodingFutbolKillThinkContext );
		}
	}

	BaseClass::VPhysicsCollision( index, pEvent );
}


void CPropExplodingFutbol::KillThink( void )
{
	KillFutbol();
}

void CPropExplodingFutbol::AnimThink( void )
{
	StudioFrameAdvance();
	SetNextThink( gpGlobals->curtime + TICK_INTERVAL, g_szExplodingFutbolAnimThinkContext );
}

void CPropExplodingFutbol::TimerThink( void )
{
	if( !m_bTimerActive )
	{
		return;
	}

	//Update the timers
	float flDeltaTime = gpGlobals->curtime - m_flLastTickTime;
	m_flLastTickTime = gpGlobals->curtime;
	m_flExplosionTimer -= flDeltaTime;

	//The tick-tock sound on the futbol
	float flSoundDelay = 1.0f;
	string_t strSoundName = MAKE_STRING( "Portal.room1_TickTock" );

	Color startColor, endColor, currentColor;
	float flPercent = 0.0f;

	if( m_flExplosionTimer > exploding_futbol_flash_start_time.GetFloat() )
	{
		startColor = exploding_futbol_start_color.GetColor();
		endColor = exploding_futbol_end_color.GetColor();
		flPercent = ( m_flTotalTimer - m_flExplosionTimer ) / m_flTotalTimer;
	}
	else
	{
		//Change the sound to play depending on how much time is left before the futbol explodes
		strSoundName = MAKE_STRING( "NPC_FloorTurret.DeployingKlaxon" );
		flSoundDelay = exploding_futbol_flash_duration.GetFloat();

		float flCurrentFlashDuration = gpGlobals->curtime - m_flLastFlashTime;

		//Flash the futbol color between it's start color and the final color
		if( flCurrentFlashDuration > exploding_futbol_flash_duration.GetFloat() )
		{
			m_flLastFlashTime = gpGlobals->curtime;

			flCurrentFlashDuration = 0.0f;
		}

		startColor = exploding_futbol_flash_start_color.GetColor();
		endColor = exploding_futbol_flash_end_color.GetColor();
		flPercent = flCurrentFlashDuration / exploding_futbol_flash_duration.GetFloat();
	}

	//Play the sound if it is time to play it
	if( gpGlobals->curtime - m_flLastTimerSoundTime > flSoundDelay )
	{
		EmitSound( strSoundName.ToCStr() );
		m_flLastTimerSoundTime = gpGlobals->curtime;
	}

	//If it is time to explode
	if( m_flExplosionTimer <= 0.0f )
	{
		EmitSound( "EnergyBall.Explosion" );

		KillFutbol();

		StopFutbolTimer();;
	}

	if( m_bTimerActive )
	{
		SetNextThink( gpGlobals->curtime + TICK_INTERVAL, g_szExplodingFutbolTimerThinkContext );
	}
}
