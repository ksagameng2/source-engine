//===== Copyright © Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//================================================================//

#include "cbase.h"
#include "debugoverlay_shared.h"
#include "materialsystem/imaterial.h"			
#include "functionproxy.h"
#include "imaterialproxydict.h"
#include "prediction.h"
#include "trigger_tractorbeam_shared.h"
#include "toolframework_client.h"
#include "soundinfo.h"
#include "clientleafsystem.h"
#include "c_portal_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


IMPLEMENT_AUTO_LIST( ITriggerTractorBeamAutoList );

BEGIN_PREDICTION_DATA( C_ProjectedTractorBeamEntity )
END_PREDICTION_DATA()

IMPLEMENT_CLIENTCLASS_DT( C_ProjectedTractorBeamEntity, DT_ProjectedTractorBeamEntity, CProjectedTractorBeamEntity )
	RecvPropEHandle	( RECVINFO( m_hTractorBeamTrigger ) ),	
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( projected_tractor_beam_entity, C_ProjectedTractorBeamEntity );


#define TRACTOR_BEAM_MATERIAL_SIZE	256
#define TRACTOR_BEAM_PROJECTION_DRAW_TIME	0.5f

void C_Trigger_TractorBeam::RecvProxy_Start( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	C_Trigger_TractorBeam *pBeam = (C_Trigger_TractorBeam *) pStruct;
	Assert( pBeam );

	Vector vStart( pData->m_Value.m_Vector[0], pData->m_Value.m_Vector[1], pData->m_Value.m_Vector[2] );

	if( pBeam->m_vStart != vStart )	// Should this use an epsilon check?
	{
		pBeam->m_vStart = vStart;
		pBeam->m_flStartTime = gpGlobals->curtime;
		pBeam->m_bRecreateParticles = true;
	}
}

void C_Trigger_TractorBeam::RecvProxy_End( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	C_Trigger_TractorBeam *pBeam = (C_Trigger_TractorBeam *) pStruct;
	Assert( pBeam );

	Vector vEnd( pData->m_Value.m_Vector[0], pData->m_Value.m_Vector[1], pData->m_Value.m_Vector[2] );

	if( pBeam->m_vEnd != vEnd )
	{
		Vector vOldDiff = pBeam->m_vEnd - pBeam->m_vStart;
		float fOldLength = VectorNormalize( vOldDiff );

		Vector vNewDiff = vEnd - pBeam->m_vStart;
		float fNewLength = VectorNormalize( vNewDiff );

		if ( VectorsAreEqual( vOldDiff, vNewDiff, 0.1f ) )
		{
			// Set the timing properly if it extended along the same direction	
			if ( fNewLength > 0.0f )
			{
				float fOldInterp = RemapVal( gpGlobals->curtime - pBeam->m_flStartTime, 0.0f, TRACTOR_BEAM_PROJECTION_DRAW_TIME, 0.0f, 1.0f );
				float fOldDrawnDistance = fOldLength * fOldInterp;
				float fNewInterp = fOldDrawnDistance / fNewLength;
				pBeam->m_flStartTime = gpGlobals->curtime - ( fNewInterp * TRACTOR_BEAM_PROJECTION_DRAW_TIME );
			}
		}
		else
		{
			pBeam->m_flStartTime = gpGlobals->curtime;
		}

		pBeam->m_vEnd = vEnd;
		pBeam->m_bRecreateParticles = true;
	}
}

IMPLEMENT_CLIENTCLASS_DT( C_Trigger_TractorBeam, DT_Trigger_TractorBeam, CTrigger_TractorBeam )
	RecvPropBool	( RECVINFO( m_bDisabled ) ),
	RecvPropFloat	( RECVINFO( m_gravityScale ) ),
	RecvPropFloat	( RECVINFO( m_addAirDensity ) ),
	RecvPropFloat	( RECVINFO( m_linearLimit ) ),
	RecvPropFloat	( RECVINFO( m_linearLimitDelta ) ),
	RecvPropFloat	( RECVINFO( m_linearLimitTime ) ),
	RecvPropFloat	( RECVINFO( m_linearLimitStart ) ),
	RecvPropFloat	( RECVINFO( m_linearLimitStartTime ) ),
	RecvPropFloat	( RECVINFO( m_linearScale ) ),
	RecvPropFloat	( RECVINFO( m_angularLimit ) ),
	RecvPropFloat	( RECVINFO( m_angularScale ) ),
	RecvPropQAngles	( RECVINFO( m_linearForceAngles ) ),

	RecvPropEHandle ( RECVINFO( m_hProxyEntity ) ),

	RecvPropVector( RECVINFO( m_vStart), 0, C_Trigger_TractorBeam::RecvProxy_Start ),
	RecvPropVector( RECVINFO( m_vEnd ), 0, C_Trigger_TractorBeam::RecvProxy_End ),
	RecvPropFloat( RECVINFO( m_linearForce ) ),
	RecvPropFloat( RECVINFO( m_flRadius ) ),
	RecvPropBool( RECVINFO( m_bReversed ) ),
	RecvPropBool( RECVINFO( m_bFromPortal ) ),
	RecvPropBool( RECVINFO( m_bToPortal ) ),
	RecvPropBool( RECVINFO( m_bDisablePlayerMove ) ),
END_RECV_TABLE()

BEGIN_PREDICTION_DATA( C_Trigger_TractorBeam )
	DEFINE_PRED_FIELD( m_vStart, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_vEnd, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( trigger_tractorbeam, C_Trigger_TractorBeam );

C_Trigger_TractorBeam::C_Trigger_TractorBeam()
{
	m_bDisabled = false;
}

C_Trigger_TractorBeam::~C_Trigger_TractorBeam()
{
	RemoveAllBlobsFromBeam();
}

void C_Trigger_TractorBeam::Spawn( void )
{
	BaseClass::Spawn();
	
	if ( m_pMaterial1 == NULL )
	{
		m_pMaterial1 = materials->FindMaterial( "effects/tractor_beam", NULL, false );
	}

	if ( m_pMaterial2 == NULL )
	{
		m_pMaterial2 = materials->FindMaterial( "effects/tractor_beam2", NULL, false );
	}

	if ( m_pMaterial3 == NULL )
	{
		m_pMaterial3 = materials->FindMaterial( "effects/tractor_beam3", NULL, false );
	}

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

void C_Trigger_TractorBeam::CreateParticles( void )
{
	// Now do the core
	if ( m_hCoreEffect )
	{
		ParticleProp()->StopEmission( m_hCoreEffect, false, false, false, true );
		m_hCoreEffect = NULL;
	}

	// For each attachment point, add a particle system
	m_hCoreEffect = ParticleProp()->Create( "tractor_beam_core", PATTACH_CUSTOMORIGIN );
	if ( m_hCoreEffect )
	{
		ParticleProp()->AddControlPoint( m_hCoreEffect, 1, this, PATTACH_CUSTOMORIGIN );	// End point
		ParticleProp()->AddControlPoint( m_hCoreEffect, 2, this, PATTACH_CUSTOMORIGIN );	// Velocity
		ParticleProp()->AddControlPoint( m_hCoreEffect, 3, this, PATTACH_CUSTOMORIGIN );	// Color

		Vector vDir = ( m_vEnd - m_vStart );
		vDir.NormalizeInPlace();

		Vector vRight, vUp;
		VectorVectors( vDir, vRight, vUp );

		// Setup the positions and orientation
		m_hCoreEffect->SetControlPoint( 0, m_vStart );
		m_hCoreEffect->SetControlPointOrientation( 0, vDir, vRight, vUp );

		m_hCoreEffect->SetControlPoint( 1, m_vEnd );	
		m_hCoreEffect->SetControlPointOrientation( 1, -vDir, vRight, vUp );

		// Set the velocity
		Vector vVelocity = Forward() * m_linearForce;
		m_hCoreEffect->SetControlPoint( 2, vVelocity );

		Vector color;
		if ( m_bReversed )
		{
			color[0] = 255;
			color[1] = 56;
			color[2] = 8;
		}
		else
		{
			color[0] = 0;
			color[1] = 49;
			color[2] = 189;
		}

		// TODO: Determine polarity
		m_hCoreEffect->SetControlPoint( 3, color );
	}
}

void C_Trigger_TractorBeam::UpdateOnRemove( void )
{
	if ( m_pController )
	{
		// Find our touching entities and wake them back up
		const int nNumObjects = m_pController->CountObjects();
		IPhysicsObject **pObjects = (IPhysicsObject **)stackalloc( sizeof( IPhysicsObject * ) * nNumObjects );
		m_pController->GetObjects( pObjects );

		for ( int i = 0; i < nNumObjects; i++ )
		{
			if ( pObjects[i] == NULL )
				continue;

			pObjects[i]->Wake();
		}

		physenv->DestroyMotionController( m_pController );
		m_pController = NULL;
	}

	if ( m_hCoreEffect )
	{
		ParticleProp()->StopEmission( m_hCoreEffect, false, false, false, true );
		m_hCoreEffect = NULL;
	}

	for ( int i = 1; i <= MAX_PLAYERS; i++ )
	{
		CPortal_Player *pPlayer = static_cast< CPortal_Player* >( UTIL_PlayerByIndex( i ) );

		if ( !pPlayer )
			continue;

		if ( pPlayer->GetPortalPlayerLocalData().m_hTractorBeam.Get() == this )
		{
			pPlayer->SetLeaveTractorBeam( this, false );
		}
	}

	BaseClass::UpdateOnRemove();
}

void C_Trigger_TractorBeam::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if( updateType == DATA_UPDATE_CREATED )
	{
		// Force tractor beams to render in water reflection when using 'fast' water reflection
		AddEffects( EF_MARKED_FOR_FAST_REFLECTION );

		if( physenv && !m_pController )
		{
			m_pController = physenv->CreateMotionController( this );

			// this will create VPhysics for the beam
			C_ProjectedTractorBeamEntity *pProjEnt = assert_cast< C_ProjectedTractorBeamEntity* >( GetOwnerEntity() );
			UpdateBeam( pProjEnt->GetStartPoint(), pProjEnt->GetEndPoint(), m_bReversed ? -m_linearForce : m_linearForce );
			SetProxyEntity( pProjEnt );
		}

		CreateParticles();
	}
	else if ( m_bRecreateParticles )
	{
		m_bRecreateParticles = false;
		CreateParticles();
	}
}


C_BasePlayer *C_Trigger_TractorBeam::GetPredictionOwner( void )
{
	return GetSimulatingPlayer();
}

void C_Trigger_TractorBeam::UpdatePartitionListEntry() //make this trigger touchable on the client
{
	::partition->RemoveAndInsert( 
		PARTITION_CLIENT_SOLID_EDICTS | PARTITION_CLIENT_RESPONSIVE_EDICTS | PARTITION_CLIENT_NON_STATIC_EDICTS,  // remove
		PARTITION_CLIENT_TRIGGER_ENTITIES,  // add
		CollisionProp()->GetPartitionHandle() );
}


//-----------------------------------------------------------------------------
// Sound spatialization
//-----------------------------------------------------------------------------
bool C_Trigger_TractorBeam::GetSoundSpatialization( SpatializationInfo_t& info )
{
	// Out of PVS
	if ( IsDormant() )
		return false;

	if ( info.pOrigin )
	{
		float t;
		CalcClosestPointOnLine( info.info.vListenerOrigin, m_vStart, m_vEnd, *info.pOrigin, &t ); 
		if ( t < 0.0f )
		{
			*info.pOrigin = m_vStart;
		}
		else if ( t > 1.0f )
		{
			*info.pOrigin = m_vEnd;
		}

		// NDebugOverlay::Cross( *info.pOrigin, 32.0f, 255, 0, 0, true, 0.05f );
	}

	if ( info.pAngles )
	{
		VectorCopy( CollisionProp()->GetCollisionAngles(), *info.pAngles );
	}

	return true;
}

void C_Trigger_TractorBeam::StartTouch( CBaseEntity *pOther )
{
	if ( pOther->IsPlayer() )
	{
		C_Portal_Player *pPlayer = static_cast< C_Portal_Player* >( pOther );
		if ( pPlayer )
		{
			pPlayer->SetInTractorBeam( this );
		}
	}
	else
	{
		if ( m_pController )
		{
			IPhysicsObject *pPhysObject = pOther->VPhysicsGetObject();
			if ( pPhysObject )
			{
				m_pController->AttachObject( pPhysObject, true );
			}
		}
	}

	BaseClass::StartTouch( pOther );
}

void C_Trigger_TractorBeam::PhysicsSimulate( void )
{
	BaseClass::PhysicsSimulate();
}

const int nSegments = 64;
const int nSubdivisions = 8;

void C_Trigger_TractorBeam::DrawColumnSegment( CMeshBuilder &meshBuilder,
											  Vector &vecStart, const Vector &vDir, 
											  float flLength, 
											  const Vector &vecXAxis, const Vector &vecYAxis,
											  float flRadius, float flAlpha, float flTextureOffset,
											  const int vertexFormat )
{
	// Find our first position (retained for triangle fanning)
	Vector vStart = vecStart + vecXAxis * flRadius;
	Vector vecPosition = vStart;
	Vector vecLastPosition;
	bool bSetNormals = ( vertexFormat & VERTEX_NORMAL ) > 0;
	bool bSetTangentS = ( vertexFormat & VERTEX_TANGENT_S ) > 0;
	bool bSetTangentT = ( vertexFormat & VERTEX_TANGENT_T ) > 0;

	const float flRadStep = (M_PI*2.0f) / (float) nSegments;

	float flSin, flCos = 0.0f;
	float flV = 0.0f;

	int r, g, b;
	if ( m_bReversed )
	{
		r = 255;
		g = 160;
		b = 32;
	}
	else
	{
		r = 10;
		g = 160;
		b = 255;
	}

	float flLastV = flV;

	// Draw out each segment (fanning triangles if we have an alpha amount)
	for ( int i = 1; i <= nSegments; i++ )
	{
		// Store off our last position
		vecLastPosition = vecPosition;
		flLastV = flV;

		// Calculate our new starting point
		SinCos( flRadStep*i, &flSin, &flCos );
		vecPosition = vecStart + (vecXAxis * flCos * flRadius) + (vecYAxis * flSin * flRadius);

		flV = ( (float) i / (float) nSegments );

		Vector vert = vecPosition;
		Vector normal = vecStart - vert;
		Vector tangents = vDir.Normalized();
		Vector tangentt = tangents.Cross( normal );
		tangentt.NormalizeInPlace();
		normal.NormalizeInPlace();

		const float flU = ( flLength / TRACTOR_BEAM_MATERIAL_SIZE );
		
		// up left
		float pColors[4];
		pColors[0] = ( r / 255.0f ) * flAlpha;
		pColors[1] = ( g / 255.0f ) * flAlpha;
		pColors[2] = ( b / 255.0f ) * flAlpha;
		pColors[3] = 1.0f;

		meshBuilder.Color4fv( pColors );
		meshBuilder.TexCoord2f( 0, 0.0f, flV );
		meshBuilder.Position3fv( vert.Base() );
		if( bSetNormals )
		{
			meshBuilder.Normal3fv( normal.Base() );
		}
		if( bSetTangentS )
		{
			meshBuilder.TangentS3fv( tangents.Base() );
		}
		if( bSetTangentT )
		{
			meshBuilder.TangentT3fv( tangentt.Base() );
		}
		meshBuilder.AdvanceVertex();

		// up right
		vert = vecPosition + ( vDir * flLength );

		meshBuilder.Color4fv( pColors );
		meshBuilder.TexCoord2f( 0, flU, flV );
		meshBuilder.Position3fv( vert.Base() );
		if( bSetNormals )
		{
			meshBuilder.Normal3fv( normal.Base() );
		}
		if( bSetTangentS )
		{
			meshBuilder.TangentS3fv( tangents.Base() );
		}
		if( bSetTangentT )
		{
			meshBuilder.TangentT3fv( tangentt.Base() );
		}
		meshBuilder.AdvanceVertex();

		// down right
		vert = vecLastPosition + ( vDir * flLength );
		normal = vecStart - vecLastPosition;
		normal.NormalizeInPlace();
		tangentt = tangents.Cross( normal );
		tangentt.NormalizeInPlace();

		meshBuilder.Color4fv( pColors );
		meshBuilder.TexCoord2f( 0, flU, flLastV );
		meshBuilder.Position3fv( vert.Base() );
		if( bSetNormals )
		{
			meshBuilder.Normal3fv( normal.Base() );
		}
		if( bSetTangentS )
		{
			meshBuilder.TangentS3fv( tangents.Base() );
		}
		if( bSetTangentT )
		{
			meshBuilder.TangentT3fv( tangentt.Base() );
		}
		meshBuilder.AdvanceVertex();

		// down left
		vert = vecLastPosition;

		meshBuilder.Color4fv( pColors );
		meshBuilder.TexCoord2f( 0, 0.0f, flLastV );
		meshBuilder.Position3fv( vert.Base() );
		if( bSetNormals )
		{
			meshBuilder.Normal3fv( normal.Base() );
		}
		if( bSetTangentS )
		{
			meshBuilder.TangentS3fv( tangents.Base() );
		}
		if( bSetTangentT )
		{
			meshBuilder.TangentT3fv( tangentt.Base() );
		}
		meshBuilder.AdvanceVertex();
	}

	// Send these back
	vecStart = vecStart + ( vDir * flLength );
}


void C_Trigger_TractorBeam::DrawColumn( IMaterial *pMaterial,
									    const Vector &vecStart, const Vector &vDir, 
										float flLength, 
										const Vector &vecXAxis, const Vector &vecYAxis,
										float flRadius, float flAlpha, bool bPinchIn, bool bPinchOut, float flTextureOffset )
{
	CMatRenderContextPtr pRenderContext( materials );
	pRenderContext->Bind( pMaterial, GetClientRenderable() );
	int vertexFormat = pMaterial->GetVertexFormat();

	IMesh* pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, pMaterial );
	CMeshBuilder meshBuilder;
	
	int nTotalSegments = nSegments;

	/*
	 * No need to allocate for pinch in and pinch out as we don't fill them anyway.
	 * This also removes an assert because the allocation is too big with the L4D2 VB code.
	if ( bPinchOut )
		nTotalSegments += ( nSegments * nSubdivisions );

	if ( bPinchIn )
		nTotalSegments += ( nSegments * nSubdivisions );
	*/

	meshBuilder.Begin( pMesh, MATERIAL_QUADS, (nTotalSegments*4) );

	float flMainLength = flLength;
	/*
	float flSegmentLength = flLength;
	float flSegmentRadius = flRadius;
	float flSegmentAlpha = flAlpha;
	float flLastV = 0.0f;
	*/

	Vector vStart = vecStart;

	/*
	if ( bPinchIn )
	{
		flMainLength -= 64;
		for ( int i = 0; i < nSubdivisions; i++ )
		{
			flSegmentLength = ( 64 / nSubdivisions );
			flSegmentRadius = RemapValClamped( i, 1, nSubdivisions, flRadius/2.0f, flRadius );
			flSegmentAlpha = RemapValClamped( i, 1, nSubdivisions, 0.0f, flAlpha );
			DrawColumnSegment( meshBuilder, vStart, vDir, flSegmentLength, vecXAxis, vecYAxis, flSegmentRadius, flSegmentAlpha, flLastV );
		}
	}

	if ( bPinchOut )
	{
		flMainLength -= 64;
	}
	*/

	DrawColumnSegment( meshBuilder, vStart, vDir, flMainLength, vecXAxis, vecYAxis, flRadius, flAlpha, flTextureOffset, vertexFormat );

	/*
	DrawColumnSegment( meshBuilder, vStart, vDir, flMainLength/2, vecXAxis, vecYAxis, flRadius, flAlpha, flLastV );

	if ( bPinchOut )
	{
		for ( int i = 0; i < nSubdivisions; i++ )
		{
			flSegmentLength = ( 64 / nSubdivisions );
			flSegmentRadius = RemapValClamped( i, 1, nSubdivisions, flRadius, flRadius/2.0f );
			flSegmentAlpha = RemapValClamped( i, 1, nSubdivisions, flAlpha, 0.0f );
			DrawColumnSegment( meshBuilder, vStart, vDir, flSegmentLength, vecXAxis, vecYAxis, flSegmentRadius, flSegmentAlpha, flLastV );
		}
	}
	*/

	// Finish
	meshBuilder.End();
	pMesh->Draw();
};


bool C_Trigger_TractorBeam::ShouldDraw( void )
{
	return true;
}


int C_Trigger_TractorBeam::DrawModel( int flags, const RenderableInstance_t &instance )
{
	// We only draw the outer column on higher-end hardware
	static ConVarRef gpu_level( "gpu_level" );
	bool bDrawOuterColumn = gpu_level.GetInt() > 1;

	// Get the direction we're traveling
	Vector vDir = ( m_vEnd - m_vStart );
	float flLength = VectorNormalize( vDir );

	// Modify the draw length by our "projection" percentage
	float flStartDelta = gpGlobals->curtime - m_flStartTime;
	if ( flStartDelta < TRACTOR_BEAM_PROJECTION_DRAW_TIME )
	{
		flLength *= SimpleSplineRemapValClamped( gpGlobals->curtime, m_flStartTime, m_flStartTime + TRACTOR_BEAM_PROJECTION_DRAW_TIME, 0.0f, 1.0f );
	}

	// Angles for the circle
	QAngle angles;
	VectorAngles( vDir, angles );

	float flRadius = 58.0f;// + sin( gpGlobals->curtime * 8.0f ) * 2.0f;

	// Now, draw an encompassing cylinder
	matrix3x4_t xform;
	AngleMatrix( angles, m_vStart, xform );
	Vector xAxis, yAxis;
	// default draws circle in the y/z plane
	MatrixGetColumn( xform, 2, xAxis );
	MatrixGetColumn( xform, 1, yAxis );

	// Draw the main column
	DrawColumn( m_pMaterial1, m_vStart, vDir, flLength, xAxis, yAxis, flRadius, 1.0f, m_bFromPortal, m_bToPortal, 0.0f );

	if ( bDrawOuterColumn )
	{
		// Draw the outer column
		DrawColumn( m_pMaterial2, m_vStart, vDir, flLength, xAxis, yAxis, flRadius + 2.0f, 1.0f, m_bFromPortal, m_bToPortal, 0.0f );

		// Draw the inner column
		//DrawColumn( m_pMaterial3, m_vStart, vDir, flLength, xAxis, yAxis, flRadius, 1.0f, m_bFromPortal, m_bToPortal, 0.0f );
	}

	return 1;
}

void C_Trigger_TractorBeam::GetToolRecordingState( KeyValues *msg )
{
	BaseClass::GetToolRecordingState( msg );

	KeyValues *pKV = CIFM_EntityKeyValuesHandler_AutoRegister::FindOrCreateNonConformantKeyValues( msg );
	pKV->SetString( CIFM_EntityKeyValuesHandler_AutoRegister::GetHandlerIDKeyString(), "C_Trigger_TractorBeam" );

	pKV->SetInt( "entIndex", index );

	pKV->SetFloat( "starttime", m_flStartTime );
	pKV->SetInt( "reversed", m_bReversed ? 1 : 0 );	
	pKV->SetFloat( "force", m_linearForce );

	Vector vStart = GetStartPoint();
	pKV->SetFloat( "sp_x", vStart.x );
	pKV->SetFloat( "sp_y", vStart.y );
	pKV->SetFloat( "sp_z", vStart.z );
	

	Vector vEnd = GetEndPoint();
	pKV->SetFloat( "ep_x", vEnd.x );
	pKV->SetFloat( "ep_y", vEnd.y );
	pKV->SetFloat( "ep_z", vEnd.z );
}

void C_Trigger_TractorBeam::RestoreToToolRecordedState( KeyValues *pKV )
{
	m_flStartTime = pKV->GetFloat( "starttime" );
	m_bReversed  = pKV->GetInt( "reversed" ) == 1;
	m_linearForce = pKV->GetFloat( "force" );

	m_vStart.x = pKV->GetFloat( "sp_x" );
	m_vStart.y = pKV->GetFloat( "sp_y" );
	m_vStart.z = pKV->GetFloat( "sp_z" );

	m_vEnd.x = pKV->GetFloat( "ep_x" );
	m_vEnd.y = pKV->GetFloat( "ep_y" );
	m_vEnd.z = pKV->GetFloat( "ep_z" );

	SetSize( -Vector( 16384.0f, 16384.0f, 16384.0f ), Vector( 16384.0f, 16384.0f, 16384.0f ) );

	m_pMaterial1 = materials->FindMaterial( "effects/tractor_beam", NULL, false );
	m_pMaterial2 = materials->FindMaterial( "effects/tractor_beam2", NULL, false );
	m_pMaterial3 = materials->FindMaterial( "effects/tractor_beam3", NULL, false );
}

class C_Trigger_TractorBeam_NonConformantDataHandler : public CIFM_EntityKeyValuesHandler_RecreateEntities
{
public:
	C_Trigger_TractorBeam_NonConformantDataHandler( void ) 
		: CIFM_EntityKeyValuesHandler_RecreateEntities( "C_Trigger_TractorBeam" )
	{ }

	virtual void *CreateInstance( void )
	{
		C_Trigger_TractorBeam *pEntity = new C_Trigger_TractorBeam;
		clienttools->AddClientRenderable( pEntity, false, RENDERABLE_IS_TRANSLUCENT );
		return pEntity;
	}

	virtual void DestroyInstance( void *pEntity )
	{
		C_Trigger_TractorBeam *pCastEntity = (C_Trigger_TractorBeam *)pEntity;
		clienttools->RemoveClientRenderable( pCastEntity );
		delete pCastEntity;
	}

	virtual void HandleInstance( void *pEntity, KeyValues *pKeyValues )
	{
		C_Trigger_TractorBeam *pCastEntity = (C_Trigger_TractorBeam *)pEntity;
		pCastEntity->RestoreToToolRecordedState( pKeyValues );
		clienttools->MarkClientRenderableDirty( pCastEntity );
	}
};

static C_Trigger_TractorBeam_NonConformantDataHandler s_TractorBeamEntityIFMHandler;

void C_Trigger_TractorBeam::OnNewParticleEffect( const char *pszParticleName, CNewParticleEffect *pNewParticleEffect )
{
	if ( Q_stricmp( pszParticleName, "tractor_beam_src" ) == 0 )
	{
		pNewParticleEffect->SetControlPoint( 2, m_vEnd );
	}
}

//--------------------------------------------------------------------------------------------------------
class CTractorBeamProxy : public CResultProxy
{
public:
	bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	void OnBind( void *pC_BaseEntity );
};

//--------------------------------------------------------------------------------------------------------
bool CTractorBeamProxy::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	if (!CResultProxy::Init( pMaterial, pKeyValues ))
		return false;

	return true;
}

//--------------------------------------------------------------------------------------------------------
void CTractorBeamProxy::OnBind( void *pC_BaseEntity )
{
	if (!pC_BaseEntity)
		return;

	Assert( m_pResult );

	C_BaseEntity *pEntity = BindArgToEntity( pC_BaseEntity );

	C_Trigger_TractorBeam *pBeam = dynamic_cast< C_Trigger_TractorBeam * >( pEntity );
	if ( pBeam )
	{
		float flSpeed = pBeam->GetSpeed() / ( TRACTOR_BEAM_MATERIAL_SIZE * 2.0 );
		SetFloatResult( flSpeed );
	}
}

//--------------------------------------------------------------------------------------------------------
EXPOSE_MATERIAL_PROXY( CTractorBeamProxy, TractorBeam );
