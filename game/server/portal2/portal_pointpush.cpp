//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//

#include "cbase.h"
#include "portal_pointpush.h"
#include "particle_system.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


// =============================================================
//  portal vortex
// =============================================================

struct PortalVortexEffect_t
{
	PortalVortexEffect_t( CParticleSystem *pSystem, CPortal_Base2D *pOwner ) : hParticleSystem( pSystem ), hPortalOwner( pOwner ) {}

	CHandle<CParticleSystem>	hParticleSystem;
	CHandle<CPortal_Base2D>		hPortalOwner;
};

class CPortalVortexEffectManager : public CAutoGameSystem
{
public:
	void AddVortexEffect( CPortal_Base2D *pTargetPortal, bool bBlower )
	{
		FOR_EACH_VEC( m_Effects, itr )
		{
			if ( m_Effects[itr].hPortalOwner == pTargetPortal )
				return;
		}

		// Create the effect
		CParticleSystem *pSystem = (CParticleSystem *) CreateEntityByName( "info_particle_system" );
		if ( pSystem != NULL )
		{
			// Setup our basic parameters
			pSystem->KeyValue( "start_active", "1" );
			pSystem->KeyValue( "effect_name", "broken_tube_suck" );
			pSystem->SetParent( pTargetPortal );

			Vector vecForward = pTargetPortal->Forward();
			Vector vecParticlePos = pTargetPortal->WorldSpaceCenter();
			QAngle particleAngles = pTargetPortal->GetAbsAngles();

			if( bBlower )
			{
				//Make the particles go the other way
				VectorAngles( -vecForward, particleAngles );
				vecParticlePos += vecForward * 64.0f;
			}
			else
			{
				vecParticlePos += vecForward * -32.0f;
			}

			pSystem->SetAbsOrigin( vecParticlePos );
			pSystem->SetAbsAngles( particleAngles );
			pSystem->DisableSaveRestore( true );
			DispatchSpawn( pSystem );
			pSystem->Activate();
		}

		// Now link it all up
		m_Effects.AddToTail( PortalVortexEffect_t(pSystem,pTargetPortal) );
	}

	void RemoveVortexEffect( CPortal_Base2D *pTargetPortal )
	{
		FOR_EACH_VEC( m_Effects, itr )
		{
			if ( m_Effects[itr].hPortalOwner == pTargetPortal || m_Effects[itr].hPortalOwner == pTargetPortal->GetLinkedPortal() )
			{
				// Kill the particle system
				UTIL_Remove( m_Effects[itr].hParticleSystem );

				// Remove it from our list
				m_Effects.Remove( itr );

				return;
			}
		}
	}

	void Purge( void )
	{
		// Kill all of our effects
		FOR_EACH_VEC_BACK( m_Effects, itr )
		{
			UTIL_Remove( m_Effects[itr].hParticleSystem );
			m_Effects.FastRemove( itr );
		}
	}

	virtual void LevelShutdownPostEntity( void )
	{
		Purge();
	}

private:
	CUtlVector<PortalVortexEffect_t>	m_Effects;
};

CPortalVortexEffectManager	g_PortalVortexManager;


// =============================================================
//  portal point push
// =============================================================

BEGIN_DATADESC( CPortal_PointPush )
	DEFINE_THINKFUNC( PushThink ),

	DEFINE_KEYFIELD( m_bEnabled, FIELD_BOOLEAN, "enabled" ),
	DEFINE_KEYFIELD( m_flMagnitude, FIELD_FLOAT, "magnitude" ),
	DEFINE_KEYFIELD( m_flRadius, FIELD_FLOAT, "radius" ),
	DEFINE_KEYFIELD( m_flInnerRadius, FIELD_FLOAT, "inner_radius" ),
	DEFINE_KEYFIELD( m_flConeOfInfluence, FIELD_FLOAT, "influence_cone" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
END_DATADESC();


IMPLEMENT_SERVERCLASS_ST( CPortal_PointPush, DT_PortalPointPush )
	SendPropBool( SENDINFO( m_bEnabled ) ),
	SendPropFloat( SENDINFO( m_flMagnitude ) ),
	SendPropFloat( SENDINFO( m_flRadius ) ),
	SendPropFloat( SENDINFO( m_flInnerRadius ) ),
	SendPropFloat( SENDINFO( m_flConeOfInfluence ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( point_push, CPortal_PointPush );

void CPortal_PointPush::DrawDebugGeometryOverlays( void )
{
	// Draw our center
	NDebugOverlay::Box( GetAbsOrigin(), -Vector(2,2,2), Vector(2,2,2), 0, 255, 0, 16, 0.05f );

	// Draw our radius
	NDebugOverlay::Sphere( GetAbsOrigin(), vec3_angle, m_flRadius, 0, 255, 0, 0, false, 0.05f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal_PointPush::Activate( void )
{
	if ( m_bEnabled )
	{
		SetThink( &CPortal_PointPush::PushThink );
		SetNextThink( gpGlobals->curtime + 0.05f );
	}

	BaseClass::Activate();
}

int CPortal_PointPush::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_CHANGED );
}


void CPortal_PointPush::CreatePortalVortexEffect( const Vector &vecOrigin, CPortal_Base2D *pPortal )
{
	CPortal_Base2D *pPartnerPortal = pPortal->GetLinkedPortal();

	// Broadcast the effect through the portal if we're pretty close to the source
	float flDistFromOriginSqr = ( pPortal->WorldSpaceCenter() - vecOrigin ).Length2DSqr();
	float flMinRadiusSqr = Square(m_flRadius*0.5f);
	if (  flDistFromOriginSqr < flMinRadiusSqr )
	{
		// Make sure this has a proper effect
		g_PortalVortexManager.AddVortexEffect( pPortal, m_flMagnitude > 0.0f );

		// Listen to the portal events for this entity
		pPortal->AddPortalEventListener( this );
		pPartnerPortal->AddPortalEventListener( this );
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pTarget - 
//-----------------------------------------------------------------------------
void CPortal_PointPush::PushEntity( CBaseEntity *pTarget, const Vector &vecPushPoint )
{
	Vector vecPushDir;

	if ( HasSpawnFlags( SF_PUSH_DIRECTIONAL ) )
	{
		GetVectors( &vecPushDir, NULL, NULL );
	}
	else
	{
		vecPushDir = ( pTarget->BodyTarget( vecPushPoint, false ) - vecPushPoint );
	}

	float dist = VectorNormalize( vecPushDir );

	float flFalloff = ( HasSpawnFlags( SF_PUSH_NO_FALLOFF ) ) ? 1.0f : RemapValClamped( dist, m_flRadius, m_flRadius*0.25f, 0.0f, 1.0f );

	switch( pTarget->GetMoveType() )
	{
	case MOVETYPE_NONE:
	case MOVETYPE_PUSH:
	case MOVETYPE_NOCLIP:
		break;

	case MOVETYPE_VPHYSICS:
		{
			IPhysicsObject *pPhys = pTarget->VPhysicsGetObject();
			if ( pPhys )
			{
				// UNDONE: Assume the velocity is for a 100kg object, scale with mass
				pPhys->ApplyForceCenter( m_flMagnitude * flFalloff * 100.0f * vecPushDir * pPhys->GetMass() * gpGlobals->frametime );
				return;
			}
		}
		break;

	case MOVETYPE_STEP:
		{
			// NPCs cannot be lifted up properly, they need to move in 2D
			vecPushDir.z = 0.0f;

			// NOTE: Falls through!
		}

	default:
		{
			Vector vecPush = (m_flMagnitude * vecPushDir * flFalloff);
			if ( pTarget->GetFlags() & FL_BASEVELOCITY )
			{
				vecPush = vecPush + pTarget->GetBaseVelocity();
			}
			if ( vecPush.z > 0 && (pTarget->GetFlags() & FL_ONGROUND) )
			{
				pTarget->SetGroundEntity( NULL );
				Vector origin = pTarget->GetAbsOrigin();
				origin.z += 1.0f;
				pTarget->SetAbsOrigin( origin );
			}

			pTarget->SetBaseVelocity( vecPush );
			pTarget->AddFlag( FL_BASEVELOCITY );
		}
		break;
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal_PointPush::InputEnable( inputdata_t &inputdata )
{
	m_bEnabled = true;
	SetThink( &CPortal_PointPush::PushThink );
	SetNextThink( gpGlobals->curtime + 0.05f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal_PointPush::InputDisable( inputdata_t &inputdata )
{
	m_bEnabled = false;
	SetThink( NULL );
	SetNextThink( gpGlobals->curtime );
}


void CPortal_PointPush::NotifyPortalEvent(  PortalEvent_t nEventType, CPortal_Base2D *pNotifier )
{
	// If the portal has moved or fizzled, we need to clean up the effect on it
	switch ( nEventType )
	{
	case PORTALEVENT_FIZZLE:
	case PORTALEVENT_MOVED:
		g_PortalVortexManager.RemoveVortexEffect( pNotifier );
		pNotifier->RemovePortalEventListener( this );
		if ( pNotifier->GetLinkedPortal() )
		{
			pNotifier->GetLinkedPortal()->RemovePortalEventListener( this );
		}
		break;
	}
}


void CPortal_PointPush::PushEntitiesAtPoint( const Vector &vecOrigin, const QAngle &vecAngles, CPortal_Base2D *pPortal )
{
	// Get a collection of entities in a radius around us
	CBaseEntity *pEnts[256];
	int fFlags = ( HasSpawnFlags( SF_PUSH_PLAYER ) && !HasSpawnFlags( SF_PUSH_PHYSICS ) ) ? FL_CLIENT : 0;
	int numEnts = UTIL_EntitiesInSphere( pEnts, 256, vecOrigin, m_flRadius, fFlags );
	for ( int i = 0; i < numEnts; ++i )
	{
		// NDebugOverlay::Box( pEnts[i]->GetAbsOrigin(), -Vector(2,2,2), Vector(2,2,2), 0, 255, 0, 16, 0.1f );

		// Must be solid
		if ( pEnts[i]->IsSolid() == false )
			continue;

		// Cannot be parented (only push parents)
		if ( pEnts[i]->GetMoveParent() != NULL )
			continue;

		// Must be moveable
		if ( pEnts[i]->GetMoveType() != MOVETYPE_VPHYSICS && 
			pEnts[i]->GetMoveType() != MOVETYPE_WALK && 
			pEnts[i]->GetMoveType() != MOVETYPE_STEP )
			continue; 

		// If we don't want to push players, don't
		if ( pEnts[i]->IsPlayer() && HasSpawnFlags( SF_PUSH_PLAYER ) == false )
			continue;

		// If we don't want to push physics, don't
		if ( pEnts[i]->GetMoveType() == MOVETYPE_VPHYSICS && HasSpawnFlags( SF_PUSH_PHYSICS ) == false )
			continue;

		// See if they're within our cone of influence
		if( m_flConeOfInfluence != 0.0f )
		{
			float flMinAngle = cos( DEG2RAD( m_flConeOfInfluence ) );
			if( !TestWithinCone( vecOrigin, pEnts[i]->BodyTarget( vecOrigin, false ), vecAngles, flMinAngle ) )
				continue;
		}

		// Clip to our portal bounds if we're moving through one
		if( pPortal )
		{
			if( !TestWithinCone( pPortal->GetAbsOrigin(), pEnts[i]->BodyTarget( pPortal->GetAbsOrigin(), false ), pPortal->GetAbsAngles(), 0.0f ) )
				continue;
		}

		// Test for LOS if asked to
		if ( HasSpawnFlags( SF_PUSH_TEST_LOS ) )
		{
			Vector vecStartPos = vecOrigin;
			Vector vecEndPos = pEnts[i]->BodyTarget( vecStartPos, false );

			if ( m_flInnerRadius != 0.0f )
			{
				// Find a point on our inner radius sphere to begin from
				Vector vecDirToTarget = ( vecEndPos - vecStartPos );
				VectorNormalize( vecDirToTarget );
				vecStartPos = vecOrigin + ( vecDirToTarget * m_flInnerRadius );
			}

			trace_t tr;
			UTIL_TraceLine( vecStartPos, 
				pEnts[i]->BodyTarget( vecStartPos, false ), 
				MASK_SOLID_BRUSHONLY, 
				this, 
				COLLISION_GROUP_NONE, 
				&tr );

			// Shielded
			if ( tr.fraction < 1.0f && tr.m_pEnt != pEnts[i] )
				continue;
		}

		// Push it along
		PushEntity( pEnts[i], vecOrigin );
	}
}
