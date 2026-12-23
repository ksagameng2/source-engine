//===== Copyright © Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//================================================================//
#ifndef C_TRIGGERTRACTORBEAM_H
#define C_TRIGGERTRACTORBEAM_H


#include "c_baseprojectedentity.h"
#include "vphysics_interface.h"
#include "c_triggers.h"
#include "particle_parse.h"


DECLARE_AUTO_LIST( ITriggerTractorBeamAutoList );


class C_ProjectedTractorBeamEntity;
class C_PaintBlob;

class C_Trigger_TractorBeam : public C_BaseVPhysicsTrigger, public IMotionEvent, public ITriggerTractorBeamAutoList
{
	DECLARE_CLASS( C_Trigger_TractorBeam, C_BaseVPhysicsTrigger );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

public:
	// ITriggerTractorBeamAutoList
	IMPLEMENT_AUTO_LIST_GET();

	C_Trigger_TractorBeam();
	~C_Trigger_TractorBeam();

	virtual void	Spawn( void );
	virtual void	OnNewParticleEffect( const char *pszParticleName, CNewParticleEffect *pNewParticleEffect );
	virtual int		DrawModel( int flags, const RenderableInstance_t &instance );
	virtual bool	ShouldDraw( void );
	virtual void	UpdateOnRemove( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );

	virtual C_BasePlayer *GetPredictionOwner( void );
	virtual bool ShouldPredict( void ) { C_BasePlayer *pPredOwner = GetPredictionOwner(); return (pPredOwner && pPredOwner->IsLocalPlayer()) ? true : BaseClass::ShouldPredict(); };

	virtual void UpdatePartitionListEntry();

	void StartTouch( CBaseEntity *pOther );
	void EndTouch( CBaseEntity *pOther );

	virtual void PhysicsSimulate( void );

	virtual simresult_e	Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular );
	virtual void CalculateFrameMovement( IPhysicsObject *pObject, CBaseEntity *pEntity, float deltaTime, Vector &linear, AngularImpulse &angular );

	void UpdateBeam( const Vector& vStartPoint, const Vector& vEndPoint, float flLinearForce );
	void SetDirection( const Vector &vStart, const Vector &vEnd );

	RenderableTranslucencyType_t ComputeTranslucencyType( void ) { return RENDERABLE_IS_TRANSLUCENT; }

	float GetSpeed( void ) 
	{
		float flForce = m_linearForce;
		return flForce;
	}

	static void RecvProxy_Start( const CRecvProxyData *pData, void *pStruct, void *pOut );
	static void RecvProxy_End( const CRecvProxyData *pData, void *pStruct, void *pOut );

	float GetLinearLimit();
	inline bool HasGravityScale() const { return m_gravityScale != 1.0 ? true : false; }
	inline bool HasAirDensity() const { return m_addAirDensity != 0 ? true : false; }
	inline bool HasLinearLimit() { return GetLinearLimit() != 0.0f; }
	inline bool HasLinearScale() const { return m_linearScale != 1.0 ? true : false; }
	inline bool HasAngularLimit() const { return m_angularLimit != 0 ? true : false; }
	inline bool HasAngularScale() const { return m_angularScale != 1.0 ? true : false; }
	inline bool HasLinearForce() const { return m_linearForce != 0.0 ? true : false; }

	void SetProxyEntity( C_ProjectedTractorBeamEntity *pProxy ) { m_hProxyEntity = pProxy; }

	Vector GetForceDirection() const;
	const Vector& GetStartPoint() const { return m_vStart; }
	const Vector& GetEndPoint() const { return m_vEnd; }
	bool IsReversed() const { return m_bReversed; }
	bool IsFromPortal() const { return m_bFromPortal; }
	bool IsToPortal() const { return m_bToPortal; }
	float GetLinearForce() const { return m_linearForce; }

	virtual void GetToolRecordingState( KeyValues *msg );
	void RestoreToToolRecordedState( KeyValues *pKV );
	virtual bool GetSoundSpatialization( SpatializationInfo_t& info );

	const float& GetBeamRadius() { return m_flRadius; }

	// blobs stuff
	void RemoveDeadBlobs();
	void RemoveChangedBeamBlobs();
	void RemoveAllBlobsFromBeam();
	CUtlVector<C_PaintBlob*> m_blobs;

	int GetLastUpdateFrame() const;

protected:
	
	void CreateParticles( void );

	void DrawColumn( IMaterial *pMaterial, const Vector &vecStart, const Vector &vDir, float flLength, const Vector &vecXAxis, const Vector &vecYAxis, float flRadius, float flAlpha, bool bPinchIn, bool bPinchOut, float flTextureOffset );
	void DrawColumnSegment( CMeshBuilder &meshBuilder, Vector &vecStart, const Vector &vDir, float flLength, const Vector &vecXAxis, const Vector &vecYAxis, float flRadius, float flAlpha, float flTextureOffset, int vertexFormat );

	Vector		m_vStart;
	Vector		m_vEnd;
	float		m_linearForce;
	float		m_flRadius;
	bool		m_bReversed;
	bool		m_bFromPortal;
	bool		m_bToPortal;
	bool		m_bDisablePlayerMove;

	IMaterial	*m_pMaterial1;
	IMaterial	*m_pMaterial2;
	IMaterial	*m_pMaterial3;
	bool		m_bRecreateParticles;

	CHandle<C_ProjectedTractorBeamEntity>	m_hProxyEntity;
	CUtlReference<CNewParticleEffect>		m_hCoreEffect;

	IPhysicsMotionController	*m_pController;


	float						m_gravityScale;
	float						m_addAirDensity;
	float						m_linearLimit;
	float						m_linearLimitDelta;
	float						m_linearLimitTime;
	float						m_linearLimitStart;
	float						m_linearLimitStartTime;
	float						m_linearScale;
	float						m_angularLimit;
	float						m_angularScale;
	QAngle						m_linearForceAngles;

private:
	float		m_flStartTime;

	int m_nLastUpdateFrame;
};

typedef C_Trigger_TractorBeam CTrigger_TractorBeam;



//-----------------------------------------------------------------------------
// Purpose: Intermediate entity for re-projection of tractor beams
//-----------------------------------------------------------------------------
class C_ProjectedTractorBeamEntity : public C_BaseProjectedEntity
{
	DECLARE_CLASS( C_ProjectedTractorBeamEntity, C_BaseProjectedEntity );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

public:

	virtual void GetProjectionExtents( Vector &outMins, Vector &outMaxs )
	{
		const int nBeamWidth = 2;
		outMins.Init( -nBeamWidth, -nBeamWidth, 0 );
		outMaxs.Init(  nBeamWidth,  nBeamWidth, 0 );
	}

	virtual void OnProjected( void )
	{
		BaseClass::OnProjected();

		C_Trigger_TractorBeam *pBeam = m_hTractorBeamTrigger.Get();
		if( pBeam )
		{
			pBeam->SetPredictionEligible( GetPredictionEligible() );
			if( IsPlayerSimulated() )
			{
				pBeam->SetPlayerSimulated( GetSimulatingPlayer() );
			}
			else
			{
				pBeam->UnsetPlayerSimulated();
			}

			float flLinearForce = pBeam->IsReversed() ? -pBeam->GetLinearForce() : pBeam->GetLinearForce(); //just use the value we received from the server last
			pBeam->UpdateBeam( GetStartPoint(), GetEndPoint(), flLinearForce );
			pBeam->SetProxyEntity( this );
		}
	}

private:
	CHandle<C_Trigger_TractorBeam>	m_hTractorBeamTrigger;
};

typedef C_ProjectedTractorBeamEntity CProjectedTractorBeamEntity;

#endif //C_TRIGGERTRACTORBEAM_H
