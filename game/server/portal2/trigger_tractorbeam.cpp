//===== Copyright © Valve Corporation, All rights reserved. ======//
//
// Purpose: Tractor beam that can be redirected through portals
//
//================================================================//

#include "cbase.h"
#include "vphysics_interface.h"
#include "physics_saverestore.h"
#include "movevars_shared.h"
#include "trigger_tractorbeam_shared.h"
#include "soundenvelope.h"
#include "npc_portal_turret_floor.h"
#include "prop_weightedcube.h"

#ifdef GAME_DLL
	#include "portal_player.h"
#else
	#include "c_portal_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// default tb radius for blobs
// Note: Must change this when tb bbox size is changed
#define TB_BLOB_CYLINDER_RADIUS	55.f

extern bool UTIL_IsReflectiveCube( CBaseEntity *pEntity );


IMPLEMENT_AUTO_LIST( ITriggerTractorBeamAutoList );


//------------------------------------------------------------------------------
// Save/load
//------------------------------------------------------------------------------
BEGIN_DATADESC( CProjectedTractorBeamEntity )
		DEFINE_FIELD( m_hTractorBeamTrigger, FIELD_EHANDLE ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CProjectedTractorBeamEntity, DT_ProjectedTractorBeamEntity )
	SendPropEHandle	( SENDINFO( m_hTractorBeamTrigger ) ),	
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( projected_tractor_beam_entity, CProjectedTractorBeamEntity );

//------------------------------------------------------------------------------
// Save/load
//------------------------------------------------------------------------------
BEGIN_DATADESC( CTrigger_TractorBeam )

	DEFINE_PHYSPTR( m_pController ),
	DEFINE_INPUT( m_gravityScale, FIELD_FLOAT, "SetGravityScale" ),
	DEFINE_INPUT( m_addAirDensity, FIELD_FLOAT, "SetAdditionalAirDensity" ),
	DEFINE_INPUT( m_linearLimit, FIELD_FLOAT, "SetVelocityLimit" ),
	DEFINE_INPUT( m_linearLimitDelta, FIELD_FLOAT, "SetVelocityLimitDelta" ),
	DEFINE_INPUT( m_linearScale, FIELD_FLOAT, "SetVelocityScale" ),
	DEFINE_INPUT( m_angularLimit, FIELD_FLOAT, "SetAngVelocityLimit" ),
	DEFINE_INPUT( m_angularScale, FIELD_FLOAT, "SetAngVelocityScale" ),
	DEFINE_INPUT( m_linearForce, FIELD_FLOAT, "SetLinearForce" ),
	DEFINE_INPUT( m_linearForceAngles, FIELD_VECTOR, "SetLinearForceAngles" ),

	DEFINE_INPUTFUNC( FIELD_STRING, "SetVelocityLimitTime", InputSetVelocityLimitTime ),

	DEFINE_SOUNDPATCH( m_sndPlayerInBeam ),

	DEFINE_FIELD( m_gravityScale,			FIELD_FLOAT ),
	DEFINE_FIELD( m_addAirDensity,			FIELD_FLOAT ),
	DEFINE_FIELD( m_linearLimit,			FIELD_FLOAT ),
	DEFINE_FIELD( m_linearLimitDelta,		FIELD_FLOAT ),
	DEFINE_FIELD( m_linearLimitTime,		FIELD_FLOAT ),
	DEFINE_FIELD( m_linearLimitStart,		FIELD_TIME ),
	DEFINE_FIELD( m_linearLimitStartTime,	FIELD_TIME ),
	DEFINE_FIELD( m_linearScale,			FIELD_FLOAT ),
	DEFINE_FIELD( m_angularLimit,			FIELD_FLOAT ),
	DEFINE_FIELD( m_angularScale,			FIELD_FLOAT ),
	DEFINE_FIELD( m_linearForceAngles,		FIELD_VECTOR ),
	
	DEFINE_FIELD( m_vStart,					FIELD_VECTOR ),
	DEFINE_FIELD( m_vEnd,					FIELD_VECTOR ),
	DEFINE_FIELD( m_bReversed,				FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bFromPortal,			FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bToPortal,				FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bDisablePlayerMove,		FIELD_BOOLEAN ),

	DEFINE_FIELD( m_flRadius,				FIELD_FLOAT ),

	DEFINE_FIELD( m_hProxyEntity,			FIELD_EHANDLE ),

	DEFINE_THINKFUNC( TractorThink ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( trigger_tractorbeam, CTrigger_TractorBeam );

IMPLEMENT_SERVERCLASS_ST( CTrigger_TractorBeam, DT_Trigger_TractorBeam )
	SendPropBool	( SENDINFO( m_bDisabled ) ),
	SendPropFloat	( SENDINFO( m_gravityScale ),0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_addAirDensity ),0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_linearLimit ),0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_linearLimitDelta ),0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_linearLimitTime ),0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_linearLimitStart ),0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_linearLimitStartTime ),0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_linearScale ),0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_angularLimit ),0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_angularScale ),0, SPROP_NOSCALE ),
	SendPropQAngles	( SENDINFO( m_linearForceAngles ),0, SPROP_NOSCALE ),

	SendPropEHandle ( SENDINFO( m_hProxyEntity ) ),

	SendPropVector	( SENDINFO( m_vStart ),		0, SPROP_NOSCALE ),	
	SendPropVector	( SENDINFO( m_vEnd ),		0, SPROP_NOSCALE ),	
	SendPropFloat	( SENDINFO( m_linearForce ),0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO( m_flRadius ), 0, SPROP_NOSCALE ),
	SendPropBool	( SENDINFO( m_bReversed ) ), 
	SendPropBool	( SENDINFO( m_bFromPortal ) ),
	SendPropBool	( SENDINFO( m_bToPortal ) ),
	SendPropBool	( SENDINFO( m_bDisablePlayerMove ) ),
END_SEND_TABLE()


CTrigger_TractorBeam::CTrigger_TractorBeam()
	: m_sndPlayerInBeam( NULL )
{
	SetBeamRadius( TB_BLOB_CYLINDER_RADIUS );
	m_hProxyEntity = NULL;
}

CTrigger_TractorBeam::~CTrigger_TractorBeam()
{
	RemoveAllBlobsFromBeam();
}


//------------------------------------------------------------------------------
// Spawn
//------------------------------------------------------------------------------
void CTrigger_TractorBeam::Spawn()
{
	Precache();

	SetSolid( SOLID_VPHYSICS );	
	AddSolidFlags( FSOLID_NOT_SOLID );
	SetMoveType( MOVETYPE_NONE );

	CreateVPhysics();

	// We need to check our rendering on the client, regardless of having a real model
	SetTransmitState( FL_EDICT_PVSCHECK );

	SetThink( &CTrigger_TractorBeam::TractorThink );
	SetNextThink( gpGlobals->curtime );

	m_bDisablePlayerMove = false;
}

//------------------------------------------------------------------------------
// Precache
//------------------------------------------------------------------------------
void CTrigger_TractorBeam::Precache()
{
	PrecacheMaterial( "effects/tractor_beam" );
	PrecacheMaterial( "effects/tractor_beam2" );
	PrecacheMaterial( "effects/tractor_beam3" );

	PrecacheScriptSound( "VFX.PlayerEnterTbeam" );
	PrecacheScriptSound( "VFX.PlayerEnterTbeam_SS" );
}

//------------------------------------------------------------------------------
// Purpose:
//------------------------------------------------------------------------------
void CTrigger_TractorBeam::Activate( void )
{
	BaseClass::Activate();
}


//------------------------------------------------------------------------------
// Purpose:
//------------------------------------------------------------------------------
void CTrigger_TractorBeam::TractorThink( void )
{
	if ( m_hProxyEntity.Get() != NULL )
	{
		// update portal bools
		m_bFromPortal = m_hProxyEntity->GetSourcePortal() != NULL;
		m_bToPortal = m_hProxyEntity->GetHitPortal() != NULL;
	}
	/*else
	{
		NDebugOverlay::Sphere( GetStartPoint(), 10, 255, 0, 0, true, 0.1f );
		NDebugOverlay::Sphere( GetEndPoint(), 5, 255, 255, 0, true, 0.1f );
		NDebugOverlay::BoxAngles( GetAbsOrigin(), CollisionProp()->OBBMins(), CollisionProp()->OBBMaxs(), GetAbsAngles(), 0, 255, 0, 0, 0.05f );
	}*/

	SetNextThink( gpGlobals->curtime );
}


//------------------------------------------------------------------------------
// Create VPhysics
//------------------------------------------------------------------------------
bool CTrigger_TractorBeam::CreateVPhysics( void )
{
	m_pController = physenv->CreateMotionController( this );

	return true;
}

//------------------------------------------------------------------------------
// Purpose: Wake entities in our path
//------------------------------------------------------------------------------
void CTrigger_TractorBeam::WakeTouchingObjects( void )
{
	CBaseEntity	*list[256];
	CBaseEntity *pEntity = NULL;

	Ray_t ray;
	Vector vExtents( m_flRadius, m_flRadius, m_flRadius );
	ray.Init( GetStartPoint(), GetEndPoint(), -vExtents, vExtents );
	int nNumFound = UTIL_EntitiesAlongRay( list, ARRAYSIZE(list), ray, 0 );
	for ( int i = 0; i < nNumFound; i++ )
	{
		// Entity that we've hit
		pEntity = list[i];
		if ( pEntity == NULL )
			continue;

		if ( UTIL_IsReflectiveCube( pEntity ) || UTIL_IsSchrodinger( pEntity ) )
		{
			CPropWeightedCube* pReflectiveCube = assert_cast<CPropWeightedCube*>( pEntity );
			pReflectiveCube->ExitDisabledState();
		}

		IPhysicsObject *pPhysObj = pEntity->VPhysicsGetObject();
		if ( pPhysObj )
		{
			pPhysObj->Wake();
		}		
	}	
}

//------------------------------------------------------------------------------
// Cleanup
//------------------------------------------------------------------------------
void CTrigger_TractorBeam::UpdateOnRemove()
{
	if ( m_pController )
	{
		// Find our touching entities and wake them back up
		const int nNumObjects = m_pController->CountObjects();
		IPhysicsObject **pObjects = new IPhysicsObject *[nNumObjects];
		m_pController->GetObjects( pObjects );

		for ( int i = 0; i < nNumObjects; i++ )
		{
			if ( pObjects[i] == NULL )
				continue;

			pObjects[i]->Wake();
		}

		physenv->DestroyMotionController( m_pController );
		m_pController = NULL;

		delete[] pObjects;
	}

	// Stop all our particles now
	StopParticleEffects( this );
	StopLoopingSounds();

	BaseClass::UpdateOnRemove();
}


//------------------------------------------------------------------------------
// Restore
//------------------------------------------------------------------------------
void CTrigger_TractorBeam::OnRestore( void )
{
	BaseClass::OnRestore();
	if ( m_pController )
	{
		m_pController->SetEventHandler( this );
	}

	SetTransmitState( FL_EDICT_PVSCHECK );
}

//------------------------------------------------------------------------------
// Stop looping sounds
//------------------------------------------------------------------------------
void CTrigger_TractorBeam::StopLoopingSounds( void )
{
	// Stop the sound if the player is in it
	if ( m_sndPlayerInBeam )
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
		controller.Shutdown( m_sndPlayerInBeam );
		controller.SoundDestroy( m_sndPlayerInBeam );
		m_sndPlayerInBeam = NULL;
	}
}

//------------------------------------------------------------------------------
// Start/End Touch
//------------------------------------------------------------------------------
// UNDONE: Pass trigger event in or change Start/EndTouch.  Add ITriggerVPhysics perhaps?
// BUGBUG: If a player touches two of these, his movement will screw up.
// BUGBUG: If a player uses crouch/uncrouch it will generate touch events and clear the motioncontroller flag
void CTrigger_TractorBeam::StartTouch( CBaseEntity *pOther )
{
	BaseClass::StartTouch( pOther );

	if ( !PassesTriggerFilters(pOther) )
		return;
	
	if ( FClassnameIs( pOther, "npc_portal_turret_floor" ) )
	{
		CNPC_Portal_FloorTurret *pTurret = assert_cast< CNPC_Portal_FloorTurret* >( pOther );
		if ( pTurret )
		{
			pTurret->OnEnteredTractorBeam();
		}
	}
	else if ( UTIL_IsReflectiveCube( pOther ) )
	{
		CPropWeightedCube *pCube = assert_cast< CPropWeightedCube* >( pOther );
		if ( pCube )
		{
			pCube->OnEnteredTractorBeam();
		}
	}

	if ( pOther->IsPlayer() )
	{
		CPortal_Player *pPlayer = static_cast< CPortal_Player* >( pOther );
		if ( pPlayer )
		{
			pPlayer->SetInTractorBeam( this );
			
			// Play the sound of the player moving in the tractor beam
			CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
			if ( m_sndPlayerInBeam )
			{
				controller.Shutdown( m_sndPlayerInBeam );
				controller.SoundDestroy( m_sndPlayerInBeam );
				m_sndPlayerInBeam = NULL;
			}

			EmitSound_t ep;
			ep.m_nChannel = CHAN_STATIC;

			if( gpGlobals->maxClients > 1 && ( pPlayer->HasAttachedSplitScreenPlayers() || pPlayer->IsSplitScreenPlayer() ) )
			{
				ep.m_pSoundName = "VFX.PlayerEnterTbeam_SS";
			}
			else
			{
				ep.m_pSoundName = "VFX.PlayerEnterTbeam";
			}
			ep.m_flVolume = 1.0f;
			ep.m_SoundLevel = SNDLVL_NORM;

			CPASAttenuationFilter filter( GetAbsOrigin(), ATTN_NORM );
			filter.MakeReliable();
			filter.RemoveAllRecipients();
			filter.AddRecipient( pPlayer );

			m_sndPlayerInBeam = controller.SoundCreate( filter, entindex(), ep );
			controller.Play( m_sndPlayerInBeam, VOL_NORM, PITCH_NORM );

		}
	}
	else
	{
		EntityBeamHistory_t& beamHistory = g_TractorBeamManager.GetHistoryFromEnt( pOther );
		if ( beamHistory.IsDifferentBeam( this ) )
		{
			triggerevent_t event;
			if ( m_pController && PhysGetTriggerEvent( &event, this ) && event.pObject )
			{
				// these all get done again on save/load, so check
				event.pObject->Wake();
				m_pController->AttachObject( event.pObject, true );
			}

			// force detach the object from the previous beam move on to the new beam
			if ( beamHistory.m_beams.Count() )
			{
				assert_cast< CTrigger_TractorBeam* >( beamHistory.m_beams[0].m_hBeamHandle.Get() )->ForceDetachEntity( pOther );
			}
			beamHistory.UpdateBeam( this );
		}
	}
}


void CTrigger_TractorBeam::ForceAttachEntity( CBaseEntity *pEntity )
{
	IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
	if ( pPhysics && m_pController )
	{
		pPhysics->Wake();
		m_pController->AttachObject( pPhysics, true );
	}
}


void CTrigger_TractorBeam::ForceDetachEntity( CBaseEntity *pEntity )
{
	IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
	if ( pPhysics && m_pController )
	{
		pPhysics->Wake();
		m_pController->DetachObject( pPhysics );
	}
}


//------------------------------------------------------------------------------
// Inputs
//------------------------------------------------------------------------------
void CTrigger_TractorBeam::InputSetVelocityLimitTime( inputdata_t &inputdata )
{
	m_linearLimitStart = GetLinearLimit();
	m_linearLimitStartTime = gpGlobals->curtime;

	float args[2];
	UTIL_StringToFloatArray( args, 2, inputdata.value.String() );
	m_linearLimit = args[0];
	m_linearLimitTime = args[1];
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTrigger_TractorBeam *CTrigger_TractorBeam::CreateTractorBeam( const Vector &vStart, const Vector &vEnd, CBaseEntity *pOwner )
{
	// Create the base beam
	CTrigger_TractorBeam *pBeam = (CTrigger_TractorBeam *) CreateEntityByName( "trigger_tractorbeam" );
	if ( pBeam == NULL )
		return NULL;

	// Take ownership of this entity
	pBeam->SetOwnerEntity( pOwner );

	pBeam->Precache();

	CProjectedTractorBeamEntity *pProjEnt = assert_cast< CProjectedTractorBeamEntity* >( pOwner );
	float flLinearForce = pProjEnt->GetLinearForce();
	pBeam->UpdateBeam( pProjEnt->GetStartPoint(), pProjEnt->GetEndPoint(), flLinearForce );
	pBeam->SetProxyEntity( pProjEnt );

	DispatchSpawn( pBeam );	

	return pBeam;
}

CProjectedTractorBeamEntity *CProjectedTractorBeamEntity::CreateNewInstance( void )
{
	return (CProjectedTractorBeamEntity*)CreateEntityByName( "projected_tractor_beam_entity" );
}

CBaseProjectedEntity *CProjectedTractorBeamEntity::CreateNewProjectedEntity( void )
{
	return CreateNewInstance();
}

void CProjectedTractorBeamEntity::OnProjected( void )
{
	BaseClass::OnProjected();

	CTrigger_TractorBeam *pBeam = m_hTractorBeamTrigger.Get();
	if( pBeam )
	{
		if( IsPlayerSimulated() )
		{
			pBeam->SetPlayerSimulated( GetSimulatingPlayer() );
		}
		else
		{
			pBeam->UnsetPlayerSimulated();
		}

		pBeam->UpdateBeam( GetStartPoint(), GetEndPoint(), GetLinearForce() );
	}
}

void CProjectedTractorBeamEntity::OnPreProjected()
{
	BaseClass::OnPreProjected();

	CTrigger_TractorBeam *pBeam = m_hTractorBeamTrigger.Get();
	if( pBeam )
	{
		CheckForSettledReflectorCubes();
	}
}
