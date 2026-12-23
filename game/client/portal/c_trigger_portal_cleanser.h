//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#ifndef C_TRIGGER_PORTAL_CLEANSER_H
#define C_TRIGGER_PORTAL_CLEANSER_H
#ifdef _WIN32
#pragma once
#endif

#include "c_triggers.h"

DECLARE_AUTO_LIST( ITriggerPortalCleanserAutoList );

class C_TriggerPortalCleanser : public C_BaseTrigger, public ITriggerPortalCleanserAutoList
{
	DECLARE_CLASS( C_TriggerPortalCleanser, C_BaseTrigger );
	DECLARE_CLIENTCLASS();

public:
	C_TriggerPortalCleanser();

	// ITriggerPortalCleanserAutoList
	IMPLEMENT_AUTO_LIST_GET();

	virtual void OnDataChanged( DataUpdateType_t type );

	bool IsEnabled() const { return !m_bDisabled; }

	bool UsesScanline() const { return m_bUseScanline; }

	void GetCurrentState( float &flIntensity, float &flPower );

	virtual bool GetSoundSpatialization( SpatializationInfo_t& info );

	void UpdateParticles();
	void DestroyParticles();

	bool m_bObject1InRange;
	bool m_bObject2InRange;
	CNetworkHandle( C_BaseEntity, m_hObject1 );
	CNetworkHandle( C_BaseEntity, m_hObject2 );

private:
	bool m_bDisabled;
	float m_flPowerUpTimer;

	bool m_bVisible;

	bool m_bUseScanline;
	bool m_bPlayersPassTriggerFilters;

	float m_flPortalShotTime;
	float m_flLastShotTime;
	float m_flShotPulseTimer;
	float m_flLastUpdateTime;

	CUtlReference<CNewParticleEffect>	m_hCleanserFX;

public:
	virtual void Touch( C_BaseEntity *pOther );
	virtual void UpdatePartitionListEntry(); //make this trigger touchable on the client
};

typedef C_TriggerPortalCleanser CTriggerPortalCleanser;

#endif //#ifndef C_TRIGGER_PORTAL_CLEANSER_H
