//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//===========================================================================//
#ifndef C_PROJECTEDWALLENTITY_H
#define C_PROJECTEDWALLENTITY_H

#include "paintable_entity.h"
#include "paint_color_manager.h"
#include "c_baseprojectedentity.h"
#include "portal_player_shared.h"


DECLARE_AUTO_LIST( IProjectedWallEntityAutoList );

enum ProjectedWallSegmentType
{
	BASE_SEGMENT,
	BASE_SIDERAIL,
	PAINT_END_1_SEGMENT,
	PAINT_END_2_SEGMENT,
	PAINT_MIDDLE_SEGMENT,
	PAINT_SINGLE_SEGMENT,
	PAINT_BOUNCE_L_SPEED_SEGMENT,
	PAINT_BOUNCE_R_SPEED_SEGMENT,
	PAINT_BOUNCE_L_R_SPEED_SEGMENT,
	PAINT_R_BOUNCE_L_SPEED_SEGMENT,
	PAINT_L_BOUNCE_R_SPEED_SEGMENT
};

class C_ProjectedWallEntity : public CPaintableEntity< C_BaseProjectedEntity >, public IProjectedWallEntityAutoList
{
public:
	DECLARE_CLASS( C_ProjectedWallEntity, CPaintableEntity< C_BaseProjectedEntity > );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	// IProjectedWallEntityAutoList
	IMPLEMENT_AUTO_LIST_GET();

	C_ProjectedWallEntity();

	virtual void UpdateOnRemove( void );
	virtual CollideType_t GetCollideType( void );
	virtual int DrawModel( int flags, const RenderableInstance_t &instance );
	virtual bool ShouldDraw( void ) { return true; }
	virtual void GetRenderBounds( Vector &vecMins, Vector &vecMaxs );
	virtual const QAngle& GetRenderAngles( void );
	virtual RenderableTranslucencyType_t ComputeTranslucencyType();
	virtual void ComputeWorldSpaceSurroundingBox( Vector *pWorldMins, Vector *pWorldMaxs );
	virtual void OnPreDataChanged( DataUpdateType_t type );
	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual void PostDataUpdate( DataUpdateType_t updateType );
	virtual void Spawn( void );
	virtual void ClientThink( void );
	virtual bool TestCollision( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr );
	virtual bool TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr );

	virtual void OnProjected( void );
	virtual void GetProjectionExtents( Vector &outMins, Vector &outMaxs );
	void GetExtents( Vector &outMins, Vector &outMaxs, float flWidthScale = 1.f ); // flWidthScale = 1.f returns actual extents of the wall

	void ProjectWall( void );

	// functions for making projected walls paintable
	virtual void Touch( CBaseEntity* pOther );

	virtual PaintPowerType GetPaintPowerAtPoint( const Vector& worldContactPt ) const;
	virtual void Paint( PaintPowerType type, const Vector& worldContactPt );
	virtual void CleansePaint();

	void SetPaintPower( int nSegment, PaintPowerType power );

	virtual void GetToolRecordingState( KeyValues *msg );
	void RestoreToToolRecordedState( KeyValues *pKV );

	void DisplaceObstructingEntity( CBaseEntity *pEntity, bool bIgnoreStuck );

private:
	void DisplaceObstructingEntities( void );
	void DisplaceObstructingEntity( C_BaseEntity *pEntity, const Vector &vOrigin, const Vector &vWallUp, const Vector &vWallRight, bool bIgnoreStuck );

	template< bool bIsPaint >
	inline void DrawQuadHelper( CMeshBuilder* meshBuilder, const Vector& vOrigin, const Vector& vRight, const Vector& vUp, float flTextureScaleU, float flTextureScaleV );
	
	virtual bool InitMaterials ( void );
	
	void ColorWallByPortal( IMaterial *pBody );

	bool ShouldSpawnParticles( C_Portal_Base2D* pPortal );
	void SetupWallParticles( void );								// Places particles in the correct places on the bridge

	void CheckForPlayersOnBridge();

	template< ProjectedWallSegmentType type >
	void PaintWallWithPaint( IMaterial* pWallMaterial, IMatRenderContext *pRenderContext, PaintPowerType paintType );
	void PaintWallSideRails( CMeshBuilder &meshBuilder, const Vector &vecOrigin, const Vector &vecForward, const Vector &vecRight, const Vector &vUp, float flWidthTextRate, float flLengthTexRate );

	template< ProjectedWallSegmentType type >
	void PaintWallWithPaintSegment( CMeshBuilder &meshBuilder, const Vector &vecOrigin, const Vector &vecUp, const Vector &vecForward, const Vector &vecRight );

	IMaterial		*m_pBodyMaterial;

	IMaterial *m_pPaintMaterialsMid[PAINT_POWER_TYPE_COUNT];
	IMaterial *m_pPaintMaterialsEnd1[PAINT_POWER_TYPE_COUNT];
	IMaterial *m_pPaintMaterialsEnd2[PAINT_POWER_TYPE_COUNT];
	IMaterial *m_pPaintMaterialsSing[PAINT_POWER_TYPE_COUNT];
	IMaterial *m_pPaintMaterialBounceLSpeed;
	IMaterial *m_pPaintMaterialBounceRSpeed;
	IMaterial *m_pPaintMaterialBounceLRSpeed;
	IMaterial *m_pPaintMaterialRBounceLSpeed;
	IMaterial *m_pPaintMaterialLBounceRSpeed;
	IMaterialVar	*m_pPaintColorMid;
	IMaterialVar	*m_pPaintColorEnd1;
	IMaterialVar	*m_pPaintColorEnd2;
	IMaterialVar	*m_pPaintColorSing;
	IMaterial		*m_pSideRailMaterial;
	// IMaterial		*m_pCapMaterial;

	Vector		m_vWorldSpace_WallMins;
	Vector		m_vWorldSpace_WallMaxs;

	//CPhysCollide *m_pWallCollideable;
	struct WallCollideableAtTime_t //prediction dictates we need to be able to test against both a recently placed collideable and what it was immediately before that.
	{
		Vector vStart, vEnd;
		Vector vWorldMins, vWorldMaxs;
		QAngle qAngles;
		float flTime;
		CPhysCollide *pCollideable;
	};
	CUtlVector<WallCollideableAtTime_t> m_WallCollideables;
	CPhysCollide *m_pActiveCollideable; //which of the ones stored in m_WallCollideables are we using right now? Do not destroy, handled by m_WallCollideables cleanup

	float		m_flLength;
	float		m_flWidth;
	float		m_flHeight;
	bool		m_bIsHorizontal;
	EHANDLE		m_hColorPortal;	// if we are redirected through a portal, this is the portal we are 'coming out of'

	float		m_flCurDisplayLength;

	Vector		m_vLastStartpos;

	// paint stuff
	bool SetPaintSurfaceColor( const PaintPowerType &power );

	int	m_nNumSegments;
	float m_flSegmentLength;

	CUtlVector<PaintPowerType> m_PaintPowers;
	// come back to this - mtw
	//CUtlVector<HPARTICLEFFECT>			m_PaintParticles;

	float m_flParticleUpdateTime;
	float m_flPrevParticleUpdateTime;

	int ComputeSegmentIndex( const Vector& vWorldPositionOnWall ) const;
};

typedef C_ProjectedWallEntity CProjectedWallEntity;

#endif
