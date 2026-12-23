//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//

#ifndef TRIGGERTRACTORBEAM_H
#define TRIGGERTRACTORBEAM_H
#if defined ( COMPILER_MSVC )
#pragma once
#endif

#include "particle_system.h"
#include "particle_parse.h"
#include "triggers.h"
#include "prop_tractorbeam.h"


DECLARE_AUTO_LIST( ITriggerTractorBeamAutoList );


class CProjectedTractorBeamEntity;
class CPaintBlob;


//-----------------------------------------------------------------------------
// Purpose: VPhysics trigger that changes the motion of vphysics objects that touch it
//-----------------------------------------------------------------------------
class CTrigger_TractorBeam : public CBaseVPhysicsTrigger, public IMotionEvent, public ITriggerTractorBeamAutoList
{
	DECLARE_CLASS( CTrigger_TractorBeam, CBaseVPhysicsTrigger );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

public:
	// ITriggerTractorBeamAutoList
	IMPLEMENT_AUTO_LIST_GET();

	CTrigger_TractorBeam();
	~CTrigger_TractorBeam();

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual void Activate( void );
	virtual void UpdateOnRemove( void );
	virtual void StopLoopingSounds( void );
	virtual bool CreateVPhysics( void );
	virtual void OnRestore( void );

	// UNDONE: Pass trigger event in or change Start/EndTouch.  Add ITriggerVPhysics perhaps?
	// BUGBUG: If a player touches two of these, his movement will screw up.
	// BUGBUG: If a player uses crouch/uncrouch it will generate touch events and clear the motioncontroller flag
	virtual void StartTouch( CBaseEntity *pOther );
	virtual void EndTouch( CBaseEntity *pOther );

	void InputSetVelocityLimitTime( inputdata_t &inputdata );

	float GetLinearLimit();
	float GetLinearForce() const { return m_linearForce; }

	void SetLinearForce( const Vector &vForward, float flSpeed )
	{
		m_linearForce = flSpeed;
		VectorAngles( vForward, m_linearForceAngles.GetForModify() );
	}

	void SetLinearForce( float flSpeed )
	{
		m_linearForce = flSpeed;
	}

	void SetAsReversed( bool bReversed ) { m_bReversed = bReversed; }

	void SetGravityScale( float flScale ) { m_gravityScale = flScale; }
	void SetAirDensity( float flDensity ) { m_addAirDensity = flDensity; }
	void SetLinearLimit( float flLimit ) { m_linearLimit = flLimit; }
	void SetAngularLimt( float flLimit ) { m_angularLimit = flLimit; }
	void SetProxyEntity( CProjectedTractorBeamEntity *pProxy ) { m_hProxyEntity = pProxy; }
	void DisablePlayerMovement( bool bDisable ) { m_bDisablePlayerMove = bDisable; }

	inline bool HasGravityScale() const { return m_gravityScale != 1.0 ? true : false; }
	inline bool HasAirDensity() const { return m_addAirDensity != 0 ? true : false; }
	inline bool HasLinearLimit() { return GetLinearLimit() != 0.0f; }
	inline bool HasLinearScale() const { return m_linearScale != 1.0 ? true : false; }
	inline bool HasAngularLimit() const { return m_angularLimit != 0 ? true : false; }
	inline bool HasAngularScale() const { return m_angularScale != 1.0 ? true : false; }
	inline bool HasLinearForce() const { return m_linearForce != 0.0 ? true : false; }

	void SetDirection( const Vector &vStart, const Vector &vEnd );

	static CTrigger_TractorBeam *CreateTractorBeam( const Vector &vStart, const Vector &vEnd, CBaseEntity *pOwner );
	void UpdateBeam( const Vector& vStartPoint, const Vector& vEndPoint, float flLinearForce );

	virtual simresult_e	Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular );
	void WakeTouchingObjects( void );
	virtual void CalculateFrameMovement( IPhysicsObject *pObject, CBaseEntity *pEntity, float deltaTime, Vector &linear, AngularImpulse &angular );

	Vector GetForceDirection() const;
	const Vector& GetStartPoint() const { return m_vStart; }
	const Vector& GetEndPoint() const { return m_vEnd; }
	bool IsReversed() const { return m_bReversed; }
	bool IsFromPortal() const { return m_bFromPortal; }
	bool IsToPortal() const { return m_bToPortal; }

	void SetBeamRadius( float flRadius ) { m_flRadius = flRadius; }
	const float& GetBeamRadius() { return m_flRadius; }

	// blobs stuff
	void RemoveDeadBlobs();
	void RemoveChangedBeamBlobs();
	void RemoveAllBlobsFromBeam();
	CUtlVector<CPaintBlob*> m_blobs;

	int GetLastUpdateFrame() const;

	void ForceAttachEntity( CBaseEntity *pEntity );
	void ForceDetachEntity( CBaseEntity *pEntity );

private:
	void TractorThink( void );

	IPhysicsMotionController	*m_pController;

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_bDisabled );

	CNetworkVar( float, m_gravityScale );
	CNetworkVar( float, m_addAirDensity );
	CNetworkVar( float, m_linearLimit );
	CNetworkVar( float, m_linearLimitDelta );
	CNetworkVar( float, m_linearLimitTime );
	CNetworkVar( float, m_linearLimitStart );
	CNetworkVar( float, m_linearLimitStartTime );
	CNetworkVar( float, m_linearScale );
	CNetworkVar( float, m_angularLimit );
	CNetworkVar( float, m_angularScale );
	CNetworkQAngle( m_linearForceAngles );
	
	CNetworkHandle( CProjectedTractorBeamEntity,	m_hProxyEntity );
	
	CNetworkVector( m_vStart );
	CNetworkVector( m_vEnd );
	CNetworkVar( float, m_linearForce );
	CNetworkVar( float, m_flRadius );	// mainly use for blobs
	CNetworkVar( bool, m_bReversed );
	CNetworkVar( bool, m_bFromPortal );
	CNetworkVar( bool, m_bToPortal );
	CNetworkVar( bool, m_bDisablePlayerMove );

	CSoundPatch		*m_sndPlayerInBeam;

	int m_nLastUpdateFrame;
};

//
// =========================================================================================================================
//

//-----------------------------------------------------------------------------
// Purpose: Intermediate entity for re-projection of tractor beams
//-----------------------------------------------------------------------------
class CProjectedTractorBeamEntity : public CBaseProjectedEntity
{
	DECLARE_CLASS( CProjectedTractorBeamEntity, CBaseProjectedEntity );
	DECLARE_SERVERCLASS()
	DECLARE_DATADESC();

public:

	virtual void Spawn( void )
	{
		// Let the base project our bounds out
		BaseClass::Spawn();

		// Setup our trigger
		m_hTractorBeamTrigger = CTrigger_TractorBeam::CreateTractorBeam( m_vecStartPoint, m_vecEndPoint, this );
		SetTransmitState( FL_EDICT_ALWAYS );

	}

	virtual void UpdateOnRemove( void )
	{
		CheckForSettledReflectorCubes();

		if ( m_hTractorBeamTrigger )
		{
			UTIL_Remove( m_hTractorBeamTrigger );
		}

		BaseClass::UpdateOnRemove();
	}

	virtual void GetProjectionExtents( Vector &outMins, Vector &outMaxs )
	{
		const float flBeamWidth = 2.0f;
		outMins.Init( -flBeamWidth, -flBeamWidth, 0 );
		outMaxs.Init( flBeamWidth, flBeamWidth, 0 );
	}

	float GetLinearForce( void )
	{
		if ( GetOwnerEntity() == NULL )
			return -1.0f;

		CPropTractorBeamProjector *pProjector = static_cast<CPropTractorBeamProjector *>(GetOwnerEntity());
		return pProjector->GetLinearForce();
	}

	static CProjectedTractorBeamEntity *CreateNewInstance( void );
	virtual CBaseProjectedEntity *CreateNewProjectedEntity( void );
	virtual void OnProjected( void );
	virtual void OnPreProjected();

private:
	CNetworkHandle(CTrigger_TractorBeam, m_hTractorBeamTrigger );
};

#endif // TRIGGERTRACTORBEAM_H