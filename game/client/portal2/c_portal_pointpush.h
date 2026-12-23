//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//
#ifndef C_PORTAL_POINTPUSH_H
#define C_PORTAL_POINTPUSH_H

class C_Portal_PointPush : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_Portal_PointPush, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_Portal_PointPush( void );

	virtual void Spawn( void );
	virtual void OnDataChanged( DataUpdateType_t type );
	virtual void ClientThink( void );

private:

	void PushThink( void );

	inline void PushAtPoint( const Vector &vecOrigin, const QAngle &vecAngles, CPortal_Base2D *pPortalFrom, CPortal_Base2D *pPortalTo );
	void PushPaintBlobsAtPoint( const Vector &vecOrigin, const QAngle &vecAngles, CPortal_Base2D *pPortal );

	bool TestWithinCone( const Vector &vecOrigin, const Vector &vecEndPos, const QAngle &vecAngles, float flMinAngle );

	bool m_bEnabled;
	float m_flMagnitude;
	float m_flRadius;
	float m_flInnerRadius;
	float m_flConeOfInfluence;
};

typedef C_Portal_PointPush CPortal_PointPush;

#endif //C_POPTAL_POINTPUSH_H
