//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Tripwire laser that fires a rocket when crossed 
//
//===============================================================================

#ifndef PROP_ROCKETTRIPWIRE_H 
#define PROP_ROCKETTRIPWIRE_H 
#ifdef _WIN32
#pragma once
#endif

#include "baseanimating.h"
#include "beam_shared.h"
#include "info_placement_helper.h"
#include "rocketprojectile.h"

class CPropRocketTripwire : public CBaseAnimating
{
	enum TripwireState_t { DISABLED, ACTIVE, FIRING };
public:
	DECLARE_CLASS( CPropRocketTripwire, CBaseAnimating );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CPropRocketTripwire();
	virtual ~CPropRocketTripwire();

	virtual void		Precache( void );
	virtual void		Spawn( void );
	virtual void		UpdateOnRemove( void );
	virtual Vector		EyePosition( void );
	virtual Vector		EyeDirection( void );

	void		WaitingThink( void );	
	void		ActiveThink( void );
	void		PrepareToFireRocket( void );
	void		PreFiringThink( void );
	void		FireRocketThink( void );
	void		EnableTripwire( void );
	void		DisableTripwire( void );

	void		InputForceFire( inputdata_t &inputdata );
	void		InputEnable( inputdata_t &inputdata );
	void		InputDisable( inputdata_t &inputdata );

protected:
	void		FireRocket();
	bool		IsAlternativeTripwireTarget( CBaseEntity *pEnt );
	float				m_flRocketSpeed;
	float				m_flRocketLifetime;
	float				m_flTimeLastFired; 
	COutputEvent		m_OnTripped;
	COutputEvent		m_OnRocketExplode;
	CHandle<CInfoPlacementHelper> m_hPlacementHelper;
	CHandle<CRocket_Turret_Projectile> m_hCurRocket;
	bool				m_bHasRocketOut;
	TripwireState_t		m_State;
	float				m_flRocketTimeOfDeath;

	bool	m_bDisabled;		// Initial state

	CNetworkVar( int,	m_iMuzzleAttachment );
	CNetworkVar( int,	m_nBeamEndpointTexture );
	CNetworkVar( bool,	m_bDrawBeams );
	CNetworkVar( EHANDLE, m_hRocket );
};

#endif // PROP_ROCKETTRIPWIRE_H