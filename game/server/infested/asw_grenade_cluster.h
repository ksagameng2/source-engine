#ifndef _DEFINED_ASW_GRENADE_CLUSTER_H
#define _DEFINED_ASW_GRENADE_CLUSTER_H
#pragma once

#include "asw_grenade_vindicator.h"

enum ASW_Grenade_t
{
	ASW_GRENADE_EXPLOSIVE,
	ASW_GRENADE_FREEZE,
};

class CASW_Grenade_Cluster : public CASW_Grenade_Vindicator
{
public:
	DECLARE_CLASS( CASW_Grenade_Cluster, CASW_Grenade_Vindicator );

#if !defined( CLIENT_DLL )
	DECLARE_DATADESC();
#endif
				
	virtual void Spawn();
	virtual void Detonate();
	virtual void DoExplosion();
	virtual void DoFreezeExplosion();
	virtual void Precache();
	virtual void CheckNearbyDrones();
	virtual void SetFuseLength(float fSeconds);
	static CASW_Grenade_Cluster *Cluster_Grenade_Create( float flDamage, float fRadius, int iClusters, const Vector &position, const QAngle &angles, const Vector &velocity, const AngularImpulse &angVelocity, CBaseEntity *pOwner, ASW_Grenade_t nExplosionType = ASW_GRENADE_EXPLOSIVE );	
	virtual float GetEarliestAOEDetonationTime();
	virtual void SetClusters(int iClusters, bool bMaster = false);

	void SetExplosionType( ASW_Grenade_t type ) { m_nGrenadeExplosionType = type; }
	ASW_Grenade_t GetExplosionType() { return m_nGrenadeExplosionType; }
	virtual void CreateEffects();

	float m_fDetonateTime;
	float m_fEarliestAOEDetonationTime;
	ASW_Grenade_t m_nGrenadeExplosionType;
};


#endif // _DEFINED_ASW_GRENADE_VINDICATOR_H
