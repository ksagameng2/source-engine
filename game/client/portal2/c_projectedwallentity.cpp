//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//===========================================================================//

#include "cbase.h"
#include "materialsystem/imaterial.h"			
#include "materialsystem/imaterialvar.h"		
#include "mathlib/polyhedron.h"
#include "c_prop_portal.h"						// portal interactions
#include "c_portal_player.h"
#include "gamerules.h"
#include "portal_mp_gamerules.h"
#include "c_projectedwallentity.h"
#include "view.h"
#include "debugoverlay_shared.h"
#include "prediction.h"
#include "toolframework_client.h"

#include "c_basetempentity.h"
#include "paint_color_manager.h"

#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//#define DEBUG_WALLPROJECTION
#define PROJECTED_WALL_TEXTURE_WRAP_RATE 128

// comment this to draw a quad for all bounds
#define DRAW_WALL_AS_SINGLE_QUAD 

ConVar cl_projected_wall_projection_speed ( "cl_projected_wall_projection_speed", "150" );
ConVar cl_paintable_projected_wall_texture_wrap_rate( "cl_paintable_projected_wall_texture_wrap_rate", "64.0f" );
ConVar cl_draw_projected_wall_with_paint("cl_draw_projected_wall_with_paint", "1");

ConVar debug_projected_wall_drawing( "debug_projected_wall_drawing", "0" );
extern ConVar sv_thinnerprojectedwalls;


// Precache our effects
PRECACHE_REGISTER_BEGIN( GLOBAL, PrecacheEffectProjectedWallEntity )
PRECACHE( MATERIAL, "effects/projected_wall" )
PRECACHE( MATERIAL, "effects/projected_wall_rail" )
PRECACHE( MATERIAL, "paint/bridge_paint_end_right" )
PRECACHE( MATERIAL, "paint/bridge_paint_end_left" )
PRECACHE( MATERIAL, "paint/bridge_paint_tile" )
PRECACHE( MATERIAL, "paint/bridge_paint_single" )
//PRECACHE( MATERIAL, "paint/bridge_paint_end_right_reflect" )
//PRECACHE( MATERIAL, "paint/bridge_paint_end_left_reflect" )
//PRECACHE( MATERIAL, "paint/bridge_paint_tile_reflect" )
//PRECACHE( MATERIAL, "paint/bridge_paint_single_reflect" )
PRECACHE( MATERIAL, "paint/bridge_paint_end_right_speed" )
PRECACHE( MATERIAL, "paint/bridge_paint_end_left_speed" )
PRECACHE( MATERIAL, "paint/bridge_paint_tile_speed" )
PRECACHE( MATERIAL, "paint/bridge_paint_single_speed" )
PRECACHE( MATERIAL, "paint/bridge_paint_end_right_portal" )
PRECACHE( MATERIAL, "paint/bridge_paint_end_left_portal" )
PRECACHE( MATERIAL, "paint/bridge_paint_tile_portal" )
PRECACHE( MATERIAL, "paint/bridge_paint_single_portal" )
PRECACHE( MATERIAL, "paint/bridge_paint_end_right_bounce_l_speed" )
PRECACHE( MATERIAL, "paint/bridge_paint_end_left_bounce_r_speed" )
PRECACHE( MATERIAL, "paint/bridge_paint_bounce_r_speed" )
PRECACHE( MATERIAL, "paint/bridge_paint_bounce_l_speed" )
PRECACHE( MATERIAL, "paint/bridge_paint_bounce_l_r_speed" )

// PRECACHE( MATERIAL, "effects/projected_wall_cap" )
PRECACHE_REGISTER_END()


IMPLEMENT_AUTO_LIST( IProjectedWallEntityAutoList );


IMPLEMENT_CLIENTCLASS_DT( C_ProjectedWallEntity, DT_ProjectedWallEntity, CProjectedWallEntity )
	RecvPropVector( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ) ),
	RecvPropVector( RECVINFO_NAME( m_angNetworkAngles, m_angRotation ) ),

	RecvPropVector( RECVINFO( m_vWorldSpace_WallMins ) ),
	RecvPropVector( RECVINFO( m_vWorldSpace_WallMaxs ) ),

	RecvPropEHandle( RECVINFO(m_hColorPortal) ),

	RecvPropFloat( RECVINFO(m_flLength) ),
	RecvPropFloat( RECVINFO(m_flWidth) ),
	RecvPropFloat( RECVINFO(m_flHeight) ),
	RecvPropFloat( RECVINFO( m_flSegmentLength ) ),
	RecvPropFloat( RECVINFO( m_flParticleUpdateTime ) ),

	RecvPropInt( RECVINFO( m_nNumSegments ) ),

	RecvPropBool( RECVINFO( m_bIsHorizontal ) ),

END_RECV_TABLE()

BEGIN_PREDICTION_DATA( C_ProjectedWallEntity )
	DEFINE_PRED_FIELD( m_flLength, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flWidth, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flHeight, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_vWorldSpace_WallMins, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_vWorldSpace_WallMaxs, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),

#ifdef PLATFORM_64BITS
	DEFINE_FIELD( m_pActiveCollideable, FIELD_INTEGER64 ),
#else
	DEFINE_FIELD( m_pActiveCollideable, FIELD_INTEGER ), //there is no generic pointer field type. Use integer based on the assumption that it's the same size (compile time asserted below) and a memcpy
#endif
	DEFINE_FIELD( m_flParticleUpdateTime, FIELD_FLOAT ),
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( projected_wall_entity, C_ProjectedWallEntity );


static byte g_nWhite[4] = {255,255,255,255};

C_ProjectedWallEntity::C_ProjectedWallEntity()
{
	m_pBodyMaterial = NULL;
	m_pSideRailMaterial = NULL;

	for( int i = 0; i < PAINT_POWER_TYPE_COUNT; ++i )
	{
		m_pPaintMaterialsMid[i] = NULL;
		m_pPaintMaterialsEnd1[i] = NULL;
		m_pPaintMaterialsEnd2[i] = NULL;
		m_pPaintMaterialsSing[i] = NULL;
	}

	m_pPaintMaterialRBounceLSpeed = NULL;
	m_pPaintMaterialLBounceRSpeed = NULL;
	m_pPaintMaterialBounceRSpeed = NULL;
	m_pPaintMaterialBounceLSpeed = NULL;
	m_pPaintMaterialBounceLRSpeed = NULL;

	// m_pCapMaterial = NULL;
	m_flCurDisplayLength = 0;

	m_nNumSegments = 0;
	m_flSegmentLength = 0.0f;

	m_flParticleUpdateTime = 0.0f;
	m_flPrevParticleUpdateTime = 0.0f;
}

void C_ProjectedWallEntity::UpdateOnRemove( void )
{
	if( prediction->InPrediction() )
	{
		CheckForPlayersOnBridge();
	}

	StopParticleEffects( this );

	for( int i = 0; i != m_WallCollideables.Count(); ++i )
	{
		physcollision->DestroyCollide( m_WallCollideables[i].pCollideable );
	}

	m_WallCollideables.RemoveAll();

	BaseClass::UpdateOnRemove();
}

CollideType_t C_ProjectedWallEntity::GetCollideType( void )
{
	return ENTITY_SHOULD_COLLIDE;
}

template< bool bIsPaint >
void C_ProjectedWallEntity::DrawQuadHelper( CMeshBuilder* meshBuilder, const Vector& vOrigin, const Vector& vRight, const Vector& vUp, float flTextureScaleU, float flTextureScaleV )
{
	Vector vert;

	// up left
	vert = vOrigin;
	vert += vUp;
	vert -= vRight;

	float vTangent[4] = { vUp[0], vUp[1], vUp[2], 1.0f };
	Vector vNormal = vUp.Cross( vRight );
	vNormal.NormalizeInPlace();

	// up left
	meshBuilder->Color4ubv( g_nWhite );
	meshBuilder->TexCoord2f( 0, 0.0, flTextureScaleV );
	if ( bIsPaint )
	{
		meshBuilder->UserData( vTangent );
		meshBuilder->Normal3fv( vNormal.Base() );
	}
	meshBuilder->Position3fv( vert.Base() );
	meshBuilder->AdvanceVertex();


	// up right
	vert = vOrigin;
	vert += vUp;
	vert += vRight;

	meshBuilder->Color4ubv( g_nWhite );
	meshBuilder->TexCoord2f( 0, 0.0, 0.0 );
	if ( bIsPaint )
	{
		meshBuilder->UserData( vTangent );
		meshBuilder->Normal3fv( vNormal.Base() );
	}
	meshBuilder->Position3fv( vert.Base() );
	meshBuilder->AdvanceVertex();


	// down right
	vert = vOrigin;
	vert -= vUp;
	vert += vRight;

	meshBuilder->Color4ubv( g_nWhite );
	meshBuilder->TexCoord2f( 0, flTextureScaleU, 0.0 );
	if ( bIsPaint )
	{
		meshBuilder->UserData( vTangent );
		meshBuilder->Normal3fv( vNormal.Base() );
	}
	meshBuilder->Position3fv( vert.Base() );
	meshBuilder->AdvanceVertex();


	// down left
	vert = vOrigin;
	vert -= vUp;
	vert -= vRight;

	meshBuilder->Color4ubv( g_nWhite );
	meshBuilder->TexCoord2f( 0, flTextureScaleU, flTextureScaleV );
	if ( bIsPaint )
	{
		meshBuilder->UserData( vTangent );
		meshBuilder->Normal3fv( vNormal.Base() );
	}
	meshBuilder->Position3fv( vert.Base() );
	meshBuilder->AdvanceVertex();
}

int C_ProjectedWallEntity::DrawModel( int flags, const RenderableInstance_t &instance )
{
	if ( !InitMaterials() )
	{
		AssertOnce( 0 );
		return 0;
	}

	bool bInPaintMap = engine->HasPaintmap();

	if ( bInPaintMap && cl_draw_projected_wall_with_paint.GetBool() && (m_PaintPowers.Count() == m_nNumSegments) )
	{
		CMatRenderContextPtr pRenderContext( materials );

		PaintWallWithPaint<BASE_SEGMENT>( m_pBodyMaterial, pRenderContext, NO_POWER );
		PaintWallWithPaint<BASE_SIDERAIL>( m_pSideRailMaterial, pRenderContext, NO_POWER );

		//Check what paint powers the bridge has on it
		bool bHasPaintPower[PAINT_POWER_TYPE_COUNT_PLUS_NO_POWER] = { false };
		for( int j = 0; j < m_nNumSegments; ++j )
		{
			bHasPaintPower[ (int)m_PaintPowers[j] ] = true;
		}

		//Now do any painting that needs to be done
		for( int i = 0; i < PAINT_POWER_TYPE_COUNT; ++i )
		{
			PaintPowerType paintType = (PaintPowerType)(i);
			if( bHasPaintPower[i] )
			{
				PaintWallWithPaint<PAINT_MIDDLE_SEGMENT>( m_pPaintMaterialsMid[i], pRenderContext, paintType );
				PaintWallWithPaint<PAINT_END_1_SEGMENT>( m_pPaintMaterialsEnd1[i], pRenderContext, paintType );
				PaintWallWithPaint<PAINT_END_2_SEGMENT>( m_pPaintMaterialsEnd2[i], pRenderContext, paintType );
				PaintWallWithPaint<PAINT_SINGLE_SEGMENT>( m_pPaintMaterialsSing[i], pRenderContext, paintType );
			}
		}

		//Do more painting if the bridge has bounce and speed paint on it
		if( bHasPaintPower[BOUNCE_POWER] && bHasPaintPower[SPEED_POWER] )
		{
			PaintWallWithPaint<PAINT_BOUNCE_L_SPEED_SEGMENT>( m_pPaintMaterialBounceLSpeed, pRenderContext, SPEED_POWER );
			PaintWallWithPaint<PAINT_BOUNCE_R_SPEED_SEGMENT>( m_pPaintMaterialBounceRSpeed, pRenderContext, SPEED_POWER );
			PaintWallWithPaint<PAINT_BOUNCE_L_R_SPEED_SEGMENT>( m_pPaintMaterialBounceLRSpeed, pRenderContext, SPEED_POWER );
			PaintWallWithPaint<PAINT_R_BOUNCE_L_SPEED_SEGMENT>( m_pPaintMaterialRBounceLSpeed, pRenderContext, SPEED_POWER );
			PaintWallWithPaint<PAINT_L_BOUNCE_R_SPEED_SEGMENT>( m_pPaintMaterialLBounceRSpeed, pRenderContext, SPEED_POWER );
		}
	}
	else
	{
		Vector vForward, vRight, vUp;
		AngleVectors( GetNetworkAngles(), &vForward, &vRight, &vUp );
		Vector vOrigin = GetStartPoint() + vForward*m_flCurDisplayLength/2;

		CMatRenderContextPtr pRenderContext( materials );

		IMesh* pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, m_pBodyMaterial );
		CMeshBuilder meshBuilder;

		if ( GameRules()->IsMultiplayer() )
		{
			// this is too confusing and looks bad so let's not do it for now
			//ColorWallByPortal( m_pBodyMaterial );
		}

		Vector vHalfLength = vForward * ( m_flCurDisplayLength/2 + 0.1f );	// Add .1 to fix small gap in bridge going through portal
		Vector vHalfWidth = vRight * m_flWidth/2;
		Vector vHalfHeight = vUp * m_flHeight/2;

#if !defined DRAW_WALL_AS_SINGLE_QUAD
		float flWidthTexRate	= m_flWidth/PROJECTED_WALL_TEXTURE_WRAP_RATE;
#endif // DRAW_WALL_AS_SINGLE_QUAD

		float flLengthTexRate	= m_flCurDisplayLength/PROJECTED_WALL_TEXTURE_WRAP_RATE;
		float flWidthTextRate	= 1.0f;
		meshBuilder.Begin( pMesh, MATERIAL_QUADS, 5 );

#if !defined DRAW_WALL_AS_SINGLE_QUAD
		// front face quad
		DrawQuadHelper<false>( &meshBuilder, vOrigin + vHalfLength, vHalfHeight, vHalfWidth, flWidthTextRate, flLengthTexRate );

		// back face quad
		DrawQuadHelper<false>( &meshBuilder, vOrigin - vHalfLength, vHalfWidth, vHalfHeight, flWidthTextRate, flLengthTexRate );

		// top quad
		DrawQuadHelper<false>( &meshBuilder, vOrigin + vHalfHeight, vHalfWidth, vHalfLength, flWidthTextRate, flLengthTexRate );

		// bottom quad
		DrawQuadHelper<false>( &meshBuilder, vOrigin - vHalfHeight, vHalfLength, vHalfWidth, flWidthTextRate, flLengthTexRate );

		// left quad
		DrawQuadHelper<false>( &meshBuilder, vOrigin - vHalfWidth, vHalfHeight, vHalfLength, flWidthTextRate, flLengthTexRate );
#endif // DRAW_WALL_AS_SINGLE_QUAD

		// right quad
		DrawQuadHelper<false>( &meshBuilder, vOrigin + vHalfHeight, vHalfLength, vHalfWidth, flWidthTextRate, flLengthTexRate );

		meshBuilder.End();
		pMesh->Draw();

		//
		// Draw our "I-beam" caps on the bridge
		//
		pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, m_pSideRailMaterial );
		meshBuilder.Begin( pMesh, MATERIAL_QUADS, 2 );

		PaintWallSideRails( meshBuilder, vOrigin, vHalfLength, vHalfWidth, vUp, flWidthTextRate, flLengthTexRate );

		meshBuilder.End();
		pMesh->Draw();

		/*
		//
		// Draw our end-point unless it's moving through a portal
		//

		if ( m_bMovingThroughPortal == false )
		{
		pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, m_pCapMaterial );
		CMeshBuilder meshBuilderCap;

		meshBuilderCap.Begin( pMesh, MATERIAL_QUADS, 5 );

		GetVectors( &vHalfLength, &vHalfWidth, &vHalfHeight );
		DrawQuadHelper( &meshBuilderCap, vOrigin + ( vHalfLength * (m_flCurDisplayLength/2) ), vHalfWidth * ( m_flWidth + 10.0f ), vHalfHeight * 8.0f, 1.0f, 1.0f );

		meshBuilderCap.End();
		pMesh->Draw();
		}
		*/
	}

	return 1;
}

template< ProjectedWallSegmentType type >
void C_ProjectedWallEntity::PaintWallWithPaint( IMaterial* pWallMaterial, IMatRenderContext *pRenderContext, PaintPowerType paintType )
{
	Vector vecForward, vecRight, vecUp, vecForwardDir, vecRightDir, vecUpDir;
	AngleVectors( GetNetworkAngles(), &vecForwardDir, &vecRightDir, &vecUpDir );
	vecRight = vecRightDir * m_flWidth/2.0f;
	vecUp	= vecUpDir * m_flHeight/2.0f;
	Vector vecOrigin = GetStartPoint();

	bool bDebugging = debug_projected_wall_drawing.GetBool();
	if( bDebugging )
	{
		//Draw the current end point of the wall
		Vector vecWallEnd = vecOrigin + ( vecForwardDir * m_flCurDisplayLength );
		NDebugOverlay::Sphere( vecWallEnd, 5.0f, 0, 255, 0, true, 0.1f );
	}

	float flDrawnLength = 0.0f;
	float flPrevSegmentLength = m_flSegmentLength;
	float flCurrentSegmentLength = m_flSegmentLength;

	//Check to see if 1 complete segment can be drawn yet
	if( m_flCurDisplayLength > m_flSegmentLength )
	{
		vecForward = vecForwardDir * ( m_flSegmentLength/2.0f );
		vecOrigin += vecForwardDir * ( m_flSegmentLength/2.0f );
	}
	else
	{
		vecForward = vecForwardDir * ( m_flCurDisplayLength/2.0f );
		vecOrigin += vecForwardDir * ( m_flCurDisplayLength/2.0f );
		flCurrentSegmentLength = m_flCurDisplayLength;
	}

	Vector vecOriginalOrigin = vecOrigin;
	Vector vecOriginalForward = vecForward;

	// Get the maximum number of vertices we can render in a batch with this material
	const int nMaxQuadsPerSegment = 3;
	const int nVertsPerSegment = nMaxQuadsPerSegment * 4;
	int nMaxSegmentsPerBatch = pRenderContext->GetMaxVerticesToRender( pWallMaterial ) / nVertsPerSegment;
	int nSegmentsLeftInBuffer = MIN( m_PaintPowers.Count(), nMaxSegmentsPerBatch );

	CMeshBuilder meshBuilder;
	IMesh* pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, pWallMaterial );
	meshBuilder.Begin( pMesh, MATERIAL_QUADS, nSegmentsLeftInBuffer * nVertsPerSegment ); // This may be an over-estimation on size, but allows us to batch better

	PaintPowerType nCurrentPaintPowerType = INVALID_PAINT_POWER;
	float flLengthTexRate	= m_flCurDisplayLength/PROJECTED_WALL_TEXTURE_WRAP_RATE;
	float flWidthTextRate	= 1.0f;
	bool bRenderPaint = true;

	for( int i = 0; i < m_PaintPowers.Count(); ++i )
	{
		if ( nSegmentsLeftInBuffer == 0 )
		{
			// We've hit the limit of our dynamic VB, we need to flush
			meshBuilder.End();
			pMesh->Draw();

			// Figure out how much we have left
			nSegmentsLeftInBuffer = MIN( m_nNumSegments - i, nMaxSegmentsPerBatch );

			// Get a new mesh and start over
			IMesh* pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, pWallMaterial );
			meshBuilder.Begin( pMesh, MATERIAL_QUADS, nSegmentsLeftInBuffer * nVertsPerSegment ); 
		}

		// Decrement the number of segments left in the buffer
		nSegmentsLeftInBuffer--;

		if ( type == BASE_SEGMENT )
		{
			PaintWallWithPaintSegment<BASE_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
		}
		else if ( type == BASE_SIDERAIL )
		{
			PaintWallSideRails( meshBuilder, vecOrigin, vecForward, vecRight, vecUpDir, flWidthTextRate, flLengthTexRate );
		}
		else 
		{
			if ( nCurrentPaintPowerType != m_PaintPowers[i] )
			{
				nCurrentPaintPowerType = m_PaintPowers[i];
				if ( SetPaintSurfaceColor( m_PaintPowers[i] ) && nCurrentPaintPowerType == paintType )
				{
					bRenderPaint = true;
				}
				else
				{
					bRenderPaint = false;
				}
			}
		
			if ( bRenderPaint )
			{
				int nPrevSeg = i-1;
				int nNextSeg = i+1;

				//cur == bounce
				if( paintType == BOUNCE_POWER )
				{
					/*
					cur == bounce
					prev == none, next == none --> BounceSingle
					prev == none, next == anything --> BounceEnd1
					prev == anything, next == none --> BounceEnd2
					prev == anything, next == anything --> BounceMid
					*/

					//prev == none
					if( nPrevSeg < 0 || m_PaintPowers[nPrevSeg] == NO_POWER )
					{
						//next == none
						if( ( type == PAINT_SINGLE_SEGMENT ) && ( nNextSeg >= m_nNumSegments || m_PaintPowers[nNextSeg] == NO_POWER ) )
						{
							//BounceSingle
							PaintWallWithPaintSegment<PAINT_SINGLE_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
						//next == anything
						else if( ( type == PAINT_END_1_SEGMENT ) && ( nNextSeg < m_nNumSegments && m_PaintPowers[nNextSeg] != NO_POWER ))
						{
							//BounceEnd1
							PaintWallWithPaintSegment<PAINT_END_1_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
					}
					//prev == anything
					else if( nPrevSeg >= 0 && m_PaintPowers[nPrevSeg] != NO_POWER )
					{
						//next == none
						if( ( type == PAINT_END_2_SEGMENT ) && (  nNextSeg >= m_nNumSegments || m_PaintPowers[nNextSeg] == NO_POWER ) )
						{
							//BounceEnd2
							PaintWallWithPaintSegment<PAINT_END_2_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
						//next == anything
						else if( ( type == PAINT_MIDDLE_SEGMENT ) && ( nNextSeg < m_nNumSegments && m_PaintPowers[nNextSeg] != NO_POWER ) )
						{
							//BounceMid
							PaintWallWithPaintSegment<PAINT_MIDDLE_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
					}
				}
				//cur == speed
				else if( paintType == SPEED_POWER )
				{
					/*
					cur == speed
					prev == none, next == none --> SpeedSingle
					prev == none, next == bounce --> BounceRSpeed
					prev == none, next == anything but bounce --> SpeedEnd1
					prev == bounce, next == none --> BounceLSpeed
					prev == bounce, next == bounce --> BounceLRSpeed
					prev == bounce, next == anything but bounce --> LBounceRSpeed
					prev == anything but bounce, next == none --> SpeedEnd2
					prev == anything but bounce, next == bounce --> RBounceLSpeed
					prev == anything but bounce, next == anything but bounce --> SpeedMid
					*/

					//prev == none
					if( nPrevSeg < 0 || m_PaintPowers[nPrevSeg] == NO_POWER )
					{
						//next == none
						if( ( type == PAINT_SINGLE_SEGMENT ) && ( nNextSeg >= m_nNumSegments || m_PaintPowers[nNextSeg] == NO_POWER ) )
						{
							//SpeedSingle
							PaintWallWithPaintSegment<PAINT_SINGLE_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
						//next == bounce
						else if( ( type == PAINT_BOUNCE_R_SPEED_SEGMENT ) && (  nNextSeg < m_nNumSegments && m_PaintPowers[nNextSeg] == BOUNCE_POWER ) )
						{
							//BounceRSpeed
							PaintWallWithPaintSegment<PAINT_BOUNCE_R_SPEED_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
						//next == anything but bounce
						else if( ( type == PAINT_END_1_SEGMENT ) && (  nNextSeg < m_nNumSegments && ( m_PaintPowers[nNextSeg] != NO_POWER && m_PaintPowers[nNextSeg] != BOUNCE_POWER ) ) )
						{
							//SpeedEnd1
							PaintWallWithPaintSegment<PAINT_END_1_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
					}
					//prev == bounce
					else if( nPrevSeg >= 0 && m_PaintPowers[nPrevSeg] == BOUNCE_POWER )
					{
						//next == none
						if( ( type == PAINT_BOUNCE_L_SPEED_SEGMENT ) && (  nNextSeg >= m_nNumSegments || m_PaintPowers[nNextSeg] == NO_POWER ) )
						{
							//BounceLSpeed
							PaintWallWithPaintSegment<PAINT_BOUNCE_L_SPEED_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
						//next == bounce
						else if( ( type == PAINT_BOUNCE_L_R_SPEED_SEGMENT ) && (  nNextSeg < m_nNumSegments && m_PaintPowers[nNextSeg] == BOUNCE_POWER ) )
						{
							//BounceLRSpeed
							PaintWallWithPaintSegment<PAINT_BOUNCE_L_R_SPEED_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
						//next == anything but bounce
						else if( ( type == PAINT_L_BOUNCE_R_SPEED_SEGMENT ) && ( nNextSeg < m_nNumSegments && ( m_PaintPowers[nNextSeg] != NO_POWER && m_PaintPowers[nNextSeg] != BOUNCE_POWER ) ) )
						{
							//LBounceRSpeed
							PaintWallWithPaintSegment<PAINT_L_BOUNCE_R_SPEED_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
					}
					//prev == anything but bounce
					else if( nPrevSeg >= 0 && m_PaintPowers[nPrevSeg] != NO_POWER && m_PaintPowers[nPrevSeg] != BOUNCE_POWER )
					{
						//next == none
						if( ( type == PAINT_END_2_SEGMENT ) && (  nNextSeg >= m_nNumSegments || m_PaintPowers[nNextSeg] == NO_POWER ) )
						{
							//SpeedEnd2
							PaintWallWithPaintSegment<PAINT_END_2_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
						//next == bounce
						else if( ( type == PAINT_R_BOUNCE_L_SPEED_SEGMENT ) && (  nNextSeg < m_nNumSegments && m_PaintPowers[nNextSeg] == BOUNCE_POWER ) )
						{
							//RBounceLSpeed
							PaintWallWithPaintSegment<PAINT_R_BOUNCE_L_SPEED_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
						//next == anything but bounce
						else if( ( type == PAINT_MIDDLE_SEGMENT ) && ( nNextSeg < m_nNumSegments && ( m_PaintPowers[nNextSeg] != NO_POWER && m_PaintPowers[nNextSeg] != BOUNCE_POWER ) ) )
						{
							//SpeedMid
							PaintWallWithPaintSegment<PAINT_MIDDLE_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
						}
					}
				}
				//Fallback for other paint colors
				else
				{
					if ( type == PAINT_SINGLE_SEGMENT && (nPrevSeg < 0 || m_PaintPowers[nPrevSeg] == NO_POWER) && (nNextSeg >= m_nNumSegments || m_PaintPowers[nNextSeg] == NO_POWER ) )
					{
						PaintWallWithPaintSegment<PAINT_SINGLE_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
					}
					else if ( type == PAINT_END_1_SEGMENT && (nPrevSeg < 0 || m_PaintPowers[nPrevSeg] == NO_POWER) )
					{
						if ( nNextSeg < m_nNumSegments && m_PaintPowers[nNextSeg] != NO_POWER )
							PaintWallWithPaintSegment<PAINT_END_1_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
					}
					else if ( type == PAINT_END_2_SEGMENT && (nNextSeg >= m_nNumSegments || m_PaintPowers[nNextSeg] == NO_POWER) )
					{
						if ( nPrevSeg >= 0 && m_PaintPowers[nPrevSeg] != NO_POWER )
							PaintWallWithPaintSegment<PAINT_END_2_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
					}
					else if ( type == PAINT_MIDDLE_SEGMENT && nPrevSeg >= 0 && nNextSeg < m_nNumSegments )
					{
						if ( m_PaintPowers[nPrevSeg] != NO_POWER && m_PaintPowers[nNextSeg] != NO_POWER )
							PaintWallWithPaintSegment<PAINT_MIDDLE_SEGMENT>( meshBuilder, vecOrigin, vecUp, vecForward, vecRight );
					}
				}

				// come back to this - MTW
				//if ( !m_PaintParticles[i] || !m_PaintParticles[i]->IsValid() )
				//{
				//	m_PaintParticles[i] = ParticleProp()->Create( "burning_gib_01", PATTACH_ABSORIGIN, -1, vecOrigin - GetAbsOrigin() );
				//}
			}
		}

		/*
		// This just crashes on the 360... Disabling for now
		if( bDebugging )
		{
			Color color( 255, 0, 255 );
			if( i%2 == 0)
			{
				color = Color( 0, 255, 255 );
			}

			Vector vecMins, vecMaxs;

			vecMins = ( -vecForwardDir * flCurrentSegmentLength/2.0f );
			vecMins -= ( vecRightDir * m_flWidth/2.0f ); 
			vecMins -= ( vecUpDir * 5.0f );
			vecMaxs = ( vecForwardDir * flCurrentSegmentLength/2.0f );
			vecMaxs += ( vecRightDir * m_flWidth/2.0f ); 
			vecMaxs += ( vecUpDir * 5.0f );

			NDebugOverlay::Box( vecOrigin, vecMins, vecMaxs, color.r(), color.g(), color.b(), 64, 0.1f );
			NDebugOverlay::Sphere( vecOrigin, 4.0f, 255, 0, 0, true, 0.1f );
		}
		*/

		flDrawnLength += flCurrentSegmentLength;
		flPrevSegmentLength = flCurrentSegmentLength;

		//Check to see if the next segment fits within the bounds of the projected wall
		float flOverDraw = ( flDrawnLength + m_flSegmentLength ) - m_flCurDisplayLength;
		flCurrentSegmentLength = ( m_flSegmentLength - MAX( 0.0f, flOverDraw ) );

		//Update the vectors for the next segment to be drawn
		vecForward = vecForwardDir * flCurrentSegmentLength / 2.0f;
		vecOrigin += vecForwardDir * ( flPrevSegmentLength / 2.0f + flCurrentSegmentLength / 2.0f );
	}

	// Make sure we get the last bit
	meshBuilder.End();
	pMesh->Draw();
}

//
// Draw our "I-beam" caps on the bridge
//
void C_ProjectedWallEntity::PaintWallSideRails( CMeshBuilder &meshBuilder, const Vector &vecOrigin, const Vector &vecForward, const Vector &vecRight, const Vector &vUp, float flWidthTextRate, float flLengthTexRate )
{
	Vector vecUp = vUp * 6;
	DrawQuadHelper<false>( &meshBuilder, vecOrigin + vecRight, vecForward, vecUp, flWidthTextRate, flLengthTexRate );
	DrawQuadHelper<false>( &meshBuilder, vecOrigin - vecRight, vecForward, vecUp, flWidthTextRate, flLengthTexRate );
}

template< ProjectedWallSegmentType type >
void C_ProjectedWallEntity::PaintWallWithPaintSegment( CMeshBuilder &meshBuilder, const Vector &vecOrigin, const Vector &vecUp, const Vector &vecForward, const Vector &vecRight )
{
	float flLengthTexRate	= m_flSegmentLength/cl_paintable_projected_wall_texture_wrap_rate.GetFloat();
	float flWidthTextRate	= 1.0f;//m_flWidth/cl_paintable_projected_wall_texture_wrap_rate.GetFloat();

	Vector vecNewOrigin;
	vecNewOrigin = vecOrigin;
	if ( type != BASE_SEGMENT )
		vecNewOrigin.z += 0.75f;

	//bool bDrawColor = (type == BASE_SEGMENT) ? false : true;

	// right quad
	DrawQuadHelper<true>( &meshBuilder, vecNewOrigin + vecUp, vecForward, vecRight, flWidthTextRate, flLengthTexRate );

	DrawQuadHelper<true>( &meshBuilder, vecNewOrigin + vecRight, vecForward, vecUp, flWidthTextRate, flLengthTexRate );
	DrawQuadHelper<true>( &meshBuilder, vecNewOrigin - vecRight, vecForward, vecUp, flWidthTextRate, flLengthTexRate );
}

void C_ProjectedWallEntity::ColorWallByPortal( IMaterial *pBody )
{
	float flColors[3] =
	{
		1.0,
		1.0,
		1.0
	};

	if ( m_hColorPortal.Get() )
	{
		C_Prop_Portal *pPortal = ( C_Prop_Portal* )m_hColorPortal.Get();

		Assert( pPortal );
		if ( pPortal && pPortal->m_hFiredByPlayer.Get() )
		{
			Color clrPortal = UTIL_Portal_Color( (pPortal->m_bIsPortal2)?(2):(1), pPortal->GetTeamNumber() );
			flColors[0] = (float)(clrPortal.r()) / 255.0f;
			flColors[1] = (float)(clrPortal.g()) / 255.0f;
			flColors[2] = (float)(clrPortal.b()) / 255.0f;
		}
	}
	m_pPaintColorMid->SetVecValue( flColors, 3 );
	m_pPaintColorEnd1->SetVecValue( flColors, 3 );
	m_pPaintColorEnd2->SetVecValue( flColors, 3 );
	m_pPaintColorSing->SetVecValue( flColors, 3 );
}

bool C_ProjectedWallEntity::InitMaterials( void )
{
	if ( m_pBodyMaterial == NULL )
	{
		m_pBodyMaterial = materials->FindMaterial( "effects/projected_wall", NULL, false );

		if ( m_pBodyMaterial == NULL )
			return false;
	}

	if ( m_pSideRailMaterial == NULL )
	{
		m_pSideRailMaterial = materials->FindMaterial( "effects/projected_wall_rail", NULL, false );

		if ( m_pSideRailMaterial == NULL )
			return false;
	}

	//All the paint materials
	static char * paintMaterialNameStrings[] =
	{
		"",
		"_speed", // FIXME: Bring this back for DLC2 "_reflect",
		"_speed",
		"_portal"
	};

	for( int i = 0; i < PAINT_POWER_TYPE_COUNT; ++i )
	{
		char materialName[128] = "";

		if( m_pPaintMaterialsMid[i] == NULL )
		{
			V_strcpy( materialName, "paint/bridge_paint_tile" );
			V_strcat( materialName, paintMaterialNameStrings[i], 128 );

			m_pPaintMaterialsMid[i] = materials->FindMaterial( materialName, NULL, false );

			if( m_pPaintMaterialsMid[i] == NULL )
			{
				return false;
			}
		}

		if( m_pPaintMaterialsEnd1[i] == NULL )
		{
			V_memset( materialName, 0, 128 );
			V_strcpy( materialName, "paint/bridge_paint_end_right" );
			V_strcat( materialName, paintMaterialNameStrings[i], 128 );

			m_pPaintMaterialsEnd1[i] = materials->FindMaterial( materialName, NULL, false );

			if( m_pPaintMaterialsEnd1[i] == NULL )
			{
				return false;
			}
		}

		if( m_pPaintMaterialsEnd2[i] == NULL )
		{
			V_memset( materialName, 0, 128 );
			V_strcpy( materialName, "paint/bridge_paint_end_left" );
			V_strcat( materialName, paintMaterialNameStrings[i], 128 );

			m_pPaintMaterialsEnd2[i] = materials->FindMaterial( materialName, NULL, false );

			if( m_pPaintMaterialsEnd2[i] == NULL )
			{
				return false;
			}
		}

		if( m_pPaintMaterialsSing[i] == NULL )
		{
			V_memset( materialName, 0, 128 );
			V_strcpy( materialName, "paint/bridge_paint_single" );
			V_strcat( materialName, paintMaterialNameStrings[i], 128 );

			m_pPaintMaterialsSing[i] = materials->FindMaterial( materialName, NULL, false );

			if( m_pPaintMaterialsSing[i] == NULL )
			{
				return false;
			}
		}
	}


	//The 2 paint materials
	if( m_pPaintMaterialRBounceLSpeed == NULL )
	{
		m_pPaintMaterialRBounceLSpeed = materials->FindMaterial( "paint/bridge_paint_bounce_l_speed", NULL, false );

		if( m_pPaintMaterialRBounceLSpeed == NULL )
		{
			return false;
		}
	}

	if( m_pPaintMaterialLBounceRSpeed == NULL )
	{
		m_pPaintMaterialLBounceRSpeed = materials->FindMaterial( "paint/bridge_paint_bounce_r_speed", NULL, false );

		if( m_pPaintMaterialLBounceRSpeed == NULL )
		{
			return false;
		}
	}

	if( m_pPaintMaterialBounceRSpeed == NULL )
	{
		m_pPaintMaterialBounceRSpeed = materials->FindMaterial( "paint/bridge_paint_end_right_bounce_l_speed", NULL, false );

		if( m_pPaintMaterialBounceRSpeed == NULL )
		{
			return false;
		}
	}

	if( m_pPaintMaterialBounceLSpeed == NULL )
	{
		m_pPaintMaterialBounceLSpeed = materials->FindMaterial( "paint/bridge_paint_end_left_bounce_r_speed", NULL, false );

		if( m_pPaintMaterialBounceLSpeed == NULL )
		{
			return false;
		}
	}

	if( m_pPaintMaterialBounceLRSpeed == NULL )
	{
		m_pPaintMaterialBounceLRSpeed = materials->FindMaterial( "paint/bridge_paint_bounce_l_r_speed", NULL, false );

		if( m_pPaintMaterialBounceLRSpeed == NULL )
		{
			return false;
		}
	}

	/*
	if ( m_pCapMaterial == NULL )
	{
		m_pCapMaterial = materials->FindMaterial( "effects/projected_wall_cap", NULL, false );

		if ( m_pCapMaterial == NULL )
			return false;
	}
	*/

	bool bFound = false;
	if ( m_pPaintColorMid == NULL )
	{
		m_pPaintColorMid = m_pPaintMaterialsMid[0]->FindVar( "$color", &bFound );

		if ( bFound == false )
			return false;
	}

	bFound = false;
	if ( m_pPaintColorEnd1 == NULL )
	{
		m_pPaintColorEnd1 = m_pPaintMaterialsEnd1[0]->FindVar( "$color", &bFound );

		if ( bFound == false )
			return false;
	}

	bFound = false;
	if ( m_pPaintColorEnd2 == NULL )
	{
		m_pPaintColorEnd2 = m_pPaintMaterialsEnd2[0]->FindVar( "$color", &bFound );

		if ( bFound == false )
			return false;
	}

	bFound = false;
	if ( m_pPaintColorSing == NULL )
	{
		m_pPaintColorSing = m_pPaintMaterialsSing[0]->FindVar( "$color", &bFound );

		if ( bFound == false )
			return false;
	}

	return true;
}


void C_ProjectedWallEntity::GetRenderBounds( Vector &vecMins, Vector &vecMaxs )
{
	vecMins = m_vWorldSpace_WallMins - GetRenderOrigin();
	vecMaxs = m_vWorldSpace_WallMaxs - GetRenderOrigin();

	//debugoverlay->AddBoxOverlay( GetRenderOrigin(), vecMins, vecMaxs, GetRenderAngles(), 255, 0, 0, 127, 0.1f );
}

const QAngle& C_ProjectedWallEntity::GetRenderAngles( void )
{
	return vec3_angle;
}

RenderableTranslucencyType_t C_ProjectedWallEntity::ComputeTranslucencyType()
{
	return RENDERABLE_IS_TRANSLUCENT;
}

void C_ProjectedWallEntity::OnPreDataChanged( DataUpdateType_t type )
{
	BaseClass::OnPreDataChanged( type );

	m_flPrevParticleUpdateTime = m_flParticleUpdateTime;
}

void C_ProjectedWallEntity::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		InitMaterials();

		SetupWallParticles();
	}

	if ( m_flPrevParticleUpdateTime != m_flParticleUpdateTime )
	{
		m_flPrevParticleUpdateTime = m_flParticleUpdateTime;
		SetupWallParticles();
	}

	// If we've moved where we start (due to reprojection, or portals moving) 
	// then reproject outward again.
	if ( VectorsAreEqual( m_vLastStartpos, m_vecStartPoint, 0.1f ) == false )
	{
		m_flCurDisplayLength = 0;
		m_vLastStartpos = m_vecStartPoint;
	}

	CollisionProp()->MarkSurroundingBoundsDirty();
	CollisionProp()->MarkPartitionHandleDirty();
}

void C_ProjectedWallEntity::PostDataUpdate( DataUpdateType_t updateType )
{
	BaseClass::PostDataUpdate( updateType );
		
	if( (m_WallCollideables.Count() > 1) && (m_WallCollideables[0].pCollideable != m_pActiveCollideable ) )
	{
		int iReferencedCollideableCount = 0;
		CPhysCollide *pReferencedCollideables[MULTIPLAYER_BACKUP];

		if( GetPredictable() && IsIntermediateDataAllocated() )
		{
			static int s_iActiveCollideableFlatFieldOffset = -1;
			if( s_iActiveCollideableFlatFieldOffset == -1 )
			{
				const typedescription_t *tdPredictedCollideable = CPredictionCopy::FindFlatFieldByName( "m_pActiveCollideable", GetPredDescMap() );
				Assert( (tdPredictedCollideable != NULL) && (tdPredictedCollideable->fieldType == FIELD_INTEGER) );

				if( tdPredictedCollideable )
				{
					s_iActiveCollideableFlatFieldOffset = tdPredictedCollideable->flatOffset[ TD_OFFSET_PACKED ];
				}
			}

			if( s_iActiveCollideableFlatFieldOffset != -1 )
			{
				int iPredictedFramesStart, iPredictedFramesEnd;
				GetUnacknowledgedPredictedFrameRange( iPredictedFramesStart, iPredictedFramesEnd );
				for( int i = iPredictedFramesStart; i <= iPredictedFramesEnd; ++i )
				{
					const byte *predictedFrame = (const byte *)GetPredictedFrame( i );
				
					//grab the pointer from the predicted frame
					CPhysCollide *pPredictedCollide;
					Q_memcpy( &pPredictedCollide, predictedFrame + s_iActiveCollideableFlatFieldOffset, sizeof( int ) );

					if( pPredictedCollide )
					{
						int j;
						for( j = 0; j != iReferencedCollideableCount; ++j )
						{
							if( pReferencedCollideables[j] == pPredictedCollide ) //already in the list
								break;
						}

						if( j == iReferencedCollideableCount )
						{
							//not already in the list, add it
							pReferencedCollideables[iReferencedCollideableCount] = pPredictedCollide;
							++iReferencedCollideableCount;
						}
					}
				}
			}
		}

		do 
		{
			CPhysCollide *pCheckDelete = m_WallCollideables[0].pCollideable;

			int iCheckNotReferenced;
			for( iCheckNotReferenced = 0; iCheckNotReferenced != iReferencedCollideableCount; ++iCheckNotReferenced )
			{
				if( pCheckDelete == pReferencedCollideables[iCheckNotReferenced] )
					break; //crap, still referencing it
			}

			if( iCheckNotReferenced != iReferencedCollideableCount )
			{
				//This really shouldn't happen, we have exactly one bug report of a CPhysCollide being used after we think it was destroyed. Need to better understand *why* we were still referencing it
				AssertMsgOnce( false, "Theoretical deletion case detected, please give Dave Kircher details on what you were doing." );
				Warning( "C_ProjectedWallEntity::PostDataUpdate() Theoretical predicted deletion case detected, please give Dave K details on what you were doing.\n" );
				break;
			}

#if defined( DEBUG_WALLPROJECTION )
			Warning_SpewCallStack( 10, "pruning wall at %f %f\n", m_WallCollideables[0].flTime, gpGlobals->curtime );
#else
			//Warning( "pruning wall at %f %f\n", m_WallCollideables[0].flTime, gpGlobals->curtime );
#endif
			physcollision->DestroyCollide( m_WallCollideables[0].pCollideable );
			m_WallCollideables.Remove(0);
		} while ( (m_WallCollideables.Count() > 1) && (m_WallCollideables[0].pCollideable != m_pActiveCollideable ) );		
	}
}


void C_ProjectedWallEntity::OnProjected( void )
{
	BaseClass::OnProjected();
	ProjectWall();
	SetupWallParticles();
}

void C_ProjectedWallEntity::Spawn( void )
{
	SetThink( &C_ProjectedWallEntity::ClientThink );
	BaseClass::Spawn();
}

void C_ProjectedWallEntity::ClientThink( void )
{
	BaseClass::ClientThink();

	float flDisplaySpeed = cl_projected_wall_projection_speed.GetFloat();

	flDisplaySpeed = clamp( flDisplaySpeed, 0, m_flLength );

	m_flCurDisplayLength += flDisplaySpeed;

	m_flCurDisplayLength = clamp( m_flCurDisplayLength, 0, m_flLength );

	TestForProjectionChanges();

	if ( m_flPrevParticleUpdateTime != m_flParticleUpdateTime )
	{
		m_flPrevParticleUpdateTime = m_flParticleUpdateTime;
		SetupWallParticles();
	}


	SetNextClientThink( gpGlobals->curtime + 0.016f );
}


//--------------------------------------------------------------------------------------------------
// Finds the appropriate bounds and creates the physics collideable for this wall.
// NOTE: Does *not* go through portals. The recursive reorientation through portals is handled by 'CPropWallProjector'.
//--------------------------------------------------------------------------------------------------
void C_ProjectedWallEntity::ProjectWall( void )
{
	Assert( !prediction->InPrediction() || GetPredictable() );

	AddEffects( EF_NOINTERP );
	// Points on each of the collideable's faces
	Vector vWallStartPoint	= GetStartPoint();
	Vector vWallEndPoint	= GetEndPoint();

	const float fCurTime = prediction->InPrediction() ? prediction->GetSavedTime() : gpGlobals->curtime;
	const float fServerTime = engine->GetLastTimeStamp(); //assume we'll never repredict before this time
	float fMaximumTime = MAX( fCurTime, fServerTime );

	Assert( (m_WallCollideables.Count() == 0) || (m_WallCollideables[0].flTime <= fServerTime) );

	//add the collideable to our timeline of collideables
	bool bCreate = true;
	int iValidIndex = -1;
	{
		{
			for( int i = m_WallCollideables.Count(); --i >= 0; )
			{
				if( (m_WallCollideables[i].qAngles == GetNetworkAngles()) &&
					(m_WallCollideables[i].vStart == GetStartPoint()) &&
					(m_WallCollideables[i].vEnd == GetEndPoint() ) )
				{
					//already have a collideable for this exact location
					bCreate = false;
					iValidIndex = i;

					break;
				}

				if( m_WallCollideables[i].pCollideable == m_pActiveCollideable )
				{
					//To maintain a clear progression of which collideable are deletable, NEVER reference one prior to our current collideable
					//This might seem like keeping an array and searching it would be pointless.
					//But prediction is funny in that m_pActiveCollideable can roll backwards without our code assigning it a value.
					//It can jump backward instantly, but must always march forward linearly.
					//So if we append 6 walls to the array, we could possibly repredict starting at #2, at which point 3-6 are reusable.
					// but if we roll back to 2, then project and decide 5 is best, only 5-6 are reusable from there on unless we roll back again.

					//This aids in deletion because we delete right after we're restored to our last pristine state, so anything appearing before the pristine state will never be referenced again
					break;
				}
			}			
		}
	}

	// Get current orientation
	Vector vecForward, vecRight, vecUp;
	AngleVectors( GetNetworkAngles(), &vecForward, &vecRight, &vecUp );

	if( bCreate )
	{
		CPhysCollide *pWallCollideable = NULL;
		if( sv_thinnerprojectedwalls.GetBool() )
		{
			Vector vScaledRight = vecRight * (m_flWidth * 0.5f);
			Vector vStart = vWallStartPoint;// + (vecForward * 0.1f);
			Vector vEnd = vWallEndPoint;// - (vecForward * 0.1f);

			Vector vVerts[4];
			vVerts[0] = vStart + vScaledRight;
			vVerts[1] = vStart - vScaledRight;
			vVerts[2] = vEnd - vScaledRight;
			vVerts[3] = vEnd + vScaledRight;
			
			Vector *pVerts[4] = { &vVerts[0], &vVerts[1], &vVerts[2], &vVerts[3]  }; //hmm, an odd conversion
			CPhysConvex *pTempConvex = physcollision->ConvexFromVerts( pVerts, 4 );
			pWallCollideable = physcollision->ConvertConvexToCollide( &pTempConvex, 1 );
		}
		else
		{
			// six planes of the collideable for this wall
			float flWallPlanes[6 * 4];
			(-vecForward).CopyToArray( &flWallPlanes[0 * 4] );
			flWallPlanes[0 * 4 + 3]				= vWallStartPoint.Dot( -vecForward );

			vecForward.CopyToArray( &flWallPlanes[1 * 4] );
			flWallPlanes[1 * 4 + 3]				= vWallEndPoint.Dot( vecForward );

			Vector vWallPointRight				= vWallStartPoint + vecRight * (m_flWidth/2.0f);
			vecRight.CopyToArray( &flWallPlanes[2 * 4] );
			flWallPlanes[2 * 4 + 3]				= vWallPointRight.Dot( vecRight );

			Vector vWallPointLeft				= vWallStartPoint - vecRight * (m_flWidth/2.0f);
			(-vecRight).CopyToArray( &flWallPlanes[3 * 4] );
			flWallPlanes[3 * 4 + 3]				= vWallPointLeft.Dot( -vecRight );

			Vector vWallPointUp					= vWallStartPoint + vecUp * (m_flHeight/2.0f);
			vecUp.CopyToArray( &flWallPlanes[4 * 4] );
			flWallPlanes[4 * 4 + 3]				= vWallPointUp.Dot( vecUp );

			Vector vWallPointDown				= vWallStartPoint - vecUp * (m_flHeight/2.0f);
			(-vecUp).CopyToArray( &flWallPlanes[5 * 4] );
			flWallPlanes[5 * 4 + 3]				= vWallPointDown.Dot( -vecUp );

			// create a convex physcollide from the planes
			CPolyhedron *pTempPolyhedron = GeneratePolyhedronFromPlanes( flWallPlanes, 6, FLT_EPSILON );
			if ( !pTempPolyhedron )
			{
				Warning( "CProjectedWallEntity: GeneratePolyhedronFromPlanes failed! Get a save game for me!.\n" );
				Assert( 0 );
				return;
			}
			CPhysConvex *pTempConvex = physcollision->ConvexFromConvexPolyhedron( *pTempPolyhedron );
			pTempPolyhedron->Release();
			if ( !pTempConvex )
			{
				Assert( 0 );
				return;
			}	

			pWallCollideable = physcollision->ConvertConvexToCollide( &pTempConvex, 1 );
		}

		if ( !pWallCollideable )
		{
			Assert( 0 );
			return;
		}

		Vector vWorldMins, vWorldMaxs;
		physcollision->CollideGetAABB( &vWorldMins, &vWorldMaxs, 
			pWallCollideable, vec3_origin, vec3_angle );

		//add it to the end
		WallCollideableAtTime_t temp;
		temp.vStart = GetStartPoint();
		temp.vEnd = GetEndPoint();
		temp.vWorldMins = vWorldMins;
		temp.vWorldMaxs = vWorldMaxs;
		temp.qAngles = GetNetworkAngles();
		temp.flTime = fMaximumTime;
		temp.pCollideable = pWallCollideable;		
		
#if defined( DEBUG_WALLPROJECTION )
		Warning_SpewCallStack( 10, "Appending wall at %f %f\n%f %f %f  %f %f %f\n", fCurTime, fServerTime, XYZ( GetNetworkOrigin() ), XYZ( GetNetworkAngles() ) );
#endif
		iValidIndex = m_WallCollideables.Count();
		m_WallCollideables.AddToTail( temp );
	}

	// find the bounding aabb of this collide
	{
		m_vWorldSpace_WallMins = m_WallCollideables[iValidIndex].vWorldMins;
		m_vWorldSpace_WallMaxs = m_WallCollideables[iValidIndex].vWorldMaxs;

		Vector vSetMins = m_vWorldSpace_WallMins - vWallStartPoint;
		Vector vSetMaxs = m_vWorldSpace_WallMaxs - vWallStartPoint;

		// use that bounding area as localspace size
		SetSize( vSetMins, vSetMaxs );

#ifdef PLATFORM_64BITS
		COMPILE_TIME_ASSERT( FIELD_SIZE( FIELD_INTEGER64 ) == sizeof( CPhysCollide * ) );
#else
		COMPILE_TIME_ASSERT( FIELD_SIZE( FIELD_INTEGER ) == sizeof( CPhysCollide * ) );
#endif
		m_pActiveCollideable = m_WallCollideables[iValidIndex].pCollideable;
	}

	
	if( bCreate )
	{
		m_flCurDisplayLength = 0.0f;
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}

	m_flLength = (vWallStartPoint - vWallEndPoint).Length();

	CollisionProp()->MarkSurroundingBoundsDirty();
	CollisionProp()->MarkPartitionHandleDirty();

	if( prediction->InPrediction() )
	{
		CheckForPlayersOnBridge();

		DisplaceObstructingEntities();
	}

	m_nNumSegments = ceil( m_flLength/m_flSegmentLength );

	//if( !prediction->InPrediction() )
	//{
		m_PaintPowers.SetCount( m_nNumSegments );
		// come back to this - MTW
		//m_PaintParticles.SetCount( m_nNumSegments );
		CleansePaint();
	//}
}


void C_ProjectedWallEntity::CheckForPlayersOnBridge()
{
	FOR_EACH_VALID_SPLITSCREEN_PLAYER( hPlayer )
	{
		C_Portal_Player *pPlayer = static_cast< C_Portal_Player* >( C_BasePlayer::GetLocalPlayer( hPlayer ) );
		if( pPlayer && (pPlayer->GetGroundEntity() == this) )
		{
			pPlayer->SetGroundEntity( NULL );
			pPlayer->BridgeRemovedFromUnder();
		}
	}
}


void C_ProjectedWallEntity::GetProjectionExtents( Vector &outMins, Vector &outMaxs )
{
	// currently only use 50% width of the box to trace if we are able to project the wall
	GetExtents( outMins, outMaxs, 0.5f );
}


ConVar cl_projectedbridge_aabbhack( "cl_projectedbridge_aabbhack", "0", 0, "When predicting projected bridges, the spatial partition AABB encompasses all AABB's for outstanding collideables" );

void C_ProjectedWallEntity::ComputeWorldSpaceSurroundingBox( Vector *pWorldMins, Vector *pWorldMaxs )
{
	*pWorldMins = m_vWorldSpace_WallMins;
	*pWorldMaxs = m_vWorldSpace_WallMaxs;
}

// Custom collision handler
bool C_ProjectedWallEntity::TestCollision( const Ray_t& ray, unsigned int mask, trace_t& trace )
{
	if( m_pActiveCollideable == NULL )
	{
		return false;
	}

	physcollision->TraceBox( ray, mask, NULL, m_pActiveCollideable, vec3_origin, vec3_angle, &trace );
	return trace.DidHit();
}

bool C_ProjectedWallEntity::TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr )
{
	return TestCollision( ray, fContentsMask, tr );
}


bool C_ProjectedWallEntity::SetPaintSurfaceColor( const PaintPowerType &power)
{
	float flColors[3] =
	{
		1.0,
		1.0,
		1.0
	};

	bool bIsPainted = false;
	if( power != NO_POWER )
	{
		Color color = MapPowerToVisualColor( power );

		flColors[0] = (float)(color.r()) / 255.0f;
		flColors[1] = (float)(color.g()) / 255.0f;
		flColors[2] = (float)(color.b()) / 255.0f;

		bIsPainted = true;

		RANDOM_CEG_TEST_SECRET();
	}

	m_pPaintColorMid->SetVecValue( flColors, 3 );
	m_pPaintColorEnd1->SetVecValue( flColors, 3 );
	m_pPaintColorEnd2->SetVecValue( flColors, 3 );
	m_pPaintColorSing->SetVecValue( flColors, 3 );

	return bIsPainted;
}

void C_ProjectedWallEntity::SetPaintPower( int nSegment, PaintPowerType power)
{
	if( nSegment < m_PaintPowers.Count() )
	{
		m_PaintPowers[nSegment] = power;
	}
}


void C_ProjectedWallEntity::GetToolRecordingState( KeyValues *msg )
{
	BaseClass::GetToolRecordingState( msg );

	KeyValues *pKV = CIFM_EntityKeyValuesHandler_AutoRegister::FindOrCreateNonConformantKeyValues( msg );
	pKV->SetString( CIFM_EntityKeyValuesHandler_AutoRegister::GetHandlerIDKeyString(), "C_ProjectedWallEntity" );

	pKV->SetInt( "entIndex", index );

	pKV->SetFloat( "width", m_flWidth );
	pKV->SetFloat( "height", m_flHeight );
	pKV->SetInt( "numSegments", m_nNumSegments );
	pKV->SetFloat( "segLength", m_flSegmentLength );
	pKV->SetFloat( "dispLength", m_flCurDisplayLength );

	Vector vStart = GetStartPoint();
	pKV->SetFloat( "sp_x", vStart.x );
	pKV->SetFloat( "sp_y", vStart.y );
	pKV->SetFloat( "sp_z", vStart.z );

	QAngle qAngles;
	qAngles = GetNetworkAngles();
	pKV->SetFloat( "na_y", qAngles[YAW] );
	pKV->SetFloat( "na_p", qAngles[PITCH] );
	pKV->SetFloat( "na_r", qAngles[ROLL] );
}

void C_ProjectedWallEntity::RestoreToToolRecordedState( KeyValues *pKV )
{
	m_vecStartPoint.x = pKV->GetFloat( "sp_x" );
	m_vecStartPoint.y = pKV->GetFloat( "sp_y" );
	m_vecStartPoint.z = pKV->GetFloat( "sp_z" );
	m_flWidth = pKV->GetFloat( "width" );
	m_flHeight = pKV->GetFloat( "height" );
	m_nNumSegments = pKV->GetInt( "numSegments" );
	m_flSegmentLength = pKV->GetFloat( "segLength" );
	m_flCurDisplayLength = pKV->GetFloat( "dispLength" );
	//m_PaintPowers.SetCountNonDestructively( m_nNumSegments );
	m_vWorldSpace_WallMins = Vector( -16384.0f, -16384.0f, -16384.0f );
	m_vWorldSpace_WallMaxs = Vector( 16384.0f, 16384.0f, 16384.0f );
	SetSize( m_vWorldSpace_WallMins, m_vWorldSpace_WallMaxs );

	QAngle qKVAngles;
	qKVAngles[YAW] = pKV->GetFloat( "na_y" );
	qKVAngles[PITCH] = pKV->GetFloat( "na_p" );
	qKVAngles[ROLL] = pKV->GetFloat( "na_r" );

	matrix3x4_t *pMatrix = (matrix3x4_t *)pKV->GetPtr( "worldTransform", NULL );
	if( pMatrix )
	{
		Vector vPos;
		QAngle qAngles;
		MatrixAngles( *pMatrix, qAngles, vPos );
		qAngles = qKVAngles;
		SetNetworkOrigin( vPos );
		SetAbsOrigin( vPos );
		SetLocalOrigin( vPos );

		SetNetworkAngles( qAngles );
		SetAbsAngles( qAngles );
		SetLocalAngles( qAngles );
	}

	m_VisibilityBits.SetAll();
}


//--------------------------------------------------------------------------------------------------
// Purpose: Check if the bridge should spawn particles
// Spawn particles if the bridge either hit a wall or go through a portal
//--------------------------------------------------------------------------------------------------
bool C_ProjectedWallEntity::ShouldSpawnParticles( C_Portal_Base2D* pPortal )
{
	// if a portal is not active, it's the same as hitting a wall
	if ( !pPortal->IsActivedAndLinked() )
		return true;

	C_Prop_Portal* pPropPortal = dynamic_cast<CProp_Portal*>( pPortal );
	if ( !pPropPortal )
		return false;

	Vector vPortalUp, vWallUp;
	AngleVectors( pPortal->GetAbsAngles(), NULL, NULL, &vPortalUp );
	AngleVectors( GetAbsAngles(), NULL, NULL, &vWallUp );

	float flDot = clamp( DotProduct( vPortalUp, vWallUp ), -1.f, 1.f );

	return fabs( flDot ) > 0.7;
}


//--------------------------------------------------------------------------------------------------
// Purpose: Place particles at the proper places in the wall
//--------------------------------------------------------------------------------------------------
void CProjectedWallEntity::SetupWallParticles( void )
{
	const float flImpactPointOffset = 3.125f;
	// Kill all current
	StopParticleEffects( this );

	C_Portal_Base2D* pSourcePortal = m_hSourcePortal.Get();
	C_Portal_Base2D* pHitPortal = m_hHitPortal.Get();

	Vector vecPortalPos;

	Vector vWallEndPoint = GetEndPoint();
	Vector vWallStartPoint = GetStartPoint();

	// Get current orientation
	QAngle qAngles = GetNetworkAngles();
	Vector vecForward, vecRight, vecUp;
	AngleVectors( qAngles, &vecForward, &vecRight, &vecUp );

	// Don't cause particles on walls that are tilted with respect to hit portals (they pass right through portals!)
	if ( pSourcePortal != NULL && ShouldSpawnParticles( pSourcePortal ) )
	{
		C_Prop_Portal *pPortal = dynamic_cast< C_Prop_Portal* >( pSourcePortal );
		if ( pPortal != NULL )
		{
			vecPortalPos = pPortal->GetAbsOrigin();
		}
		else
		{
			// If we don't have a portal, set our control point to something suitably far away so it's ignored by the effect
			vecPortalPos = vWallStartPoint + Vector( 0.0f, 0.0f, 512.0f );
		}

		DispatchParticleEffect( "projected_wall_impact", vWallStartPoint + ( vecForward * flImpactPointOffset ), vecPortalPos, qAngles, this );
	}

	if ( pHitPortal == NULL || ( pHitPortal && ShouldSpawnParticles( pHitPortal ) ) )
	{

		C_Prop_Portal *pPortal = dynamic_cast< C_Prop_Portal* >( pHitPortal );
		if ( pPortal != NULL )
		{
			vecPortalPos = pPortal->GetAbsOrigin();
		}
		else
		{
			// If we don't have a portal, set our control point to something suitably far away so it's ignored by the effect
			vecPortalPos = vWallEndPoint + Vector( 0.0f, 0.0f, 512.0f );
		}
		DispatchParticleEffect( "projected_wall_impact", vWallEndPoint - ( vecForward * flImpactPointOffset ), vecPortalPos, qAngles, this );
	}

}


class CProjectedWallEntity_NonConformantDataHandler : public CIFM_EntityKeyValuesHandler_RecreateEntities
{
public:
	CProjectedWallEntity_NonConformantDataHandler( void ) 
		: CIFM_EntityKeyValuesHandler_RecreateEntities( "C_ProjectedWallEntity" )
	{ }

	virtual void *CreateInstance( void )
	{
		C_ProjectedWallEntity *pEntity = new C_ProjectedWallEntity;
		clienttools->AddClientRenderable( pEntity, false, RENDERABLE_IS_TRANSLUCENT );
		return pEntity;
	}

	virtual void DestroyInstance( void *pEntity )
	{
		C_ProjectedWallEntity *pCastEntity = (C_ProjectedWallEntity *)pEntity;
		clienttools->RemoveClientRenderable( pCastEntity );
		delete pCastEntity;
	}

	virtual void HandleInstance( void *pEntity, KeyValues *pKeyValues )
	{
		C_ProjectedWallEntity *pCastEntity = (C_ProjectedWallEntity *)pEntity;
		pCastEntity->RestoreToToolRecordedState( pKeyValues );
		clienttools->MarkClientRenderableDirty( pCastEntity );
	}
};

static CProjectedWallEntity_NonConformantDataHandler s_ProjectedWallEntityIFMHandler;

//-----------------------------------------------------------------------------
// Purpose: Recieving wall painted event
//-----------------------------------------------------------------------------
class C_TEWallPaintedEvent : public C_BaseTempEntity
{
public:
	DECLARE_CLASS( C_TEWallPaintedEvent, C_BaseTempEntity );
	DECLARE_CLIENTCLASS();

	virtual void PostDataUpdate( DataUpdateType_t updateType )
	{
		C_ProjectedWallEntity *pWall = dynamic_cast< C_ProjectedWallEntity* >( m_hEntity.Get() );

		if( pWall )
		{
			pWall->SetPaintPower( m_nSegment, (PaintPowerType)m_colorIndex );
		}
	}

public:
	CBaseHandle m_hEntity;
	int m_colorIndex;
	int m_nSegment;
};

IMPLEMENT_CLIENTCLASS_EVENT( C_TEWallPaintedEvent, DT_TEWallPaintedEvent, CTEWallPaintedEvent );

BEGIN_RECV_TABLE_NOBASE( C_TEWallPaintedEvent, DT_TEWallPaintedEvent )
RecvPropEHandle( RECVINFO( m_hEntity ) ),
RecvPropInt( RECVINFO( m_colorIndex ) ),
RecvPropInt( RECVINFO( m_nSegment ) ),
END_RECV_TABLE()
