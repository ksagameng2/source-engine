//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// A rocket fired by some game objects in portal
//
//===============================================================================

#ifndef ROCKETPROJECTILE_H 
#define ROCKETPROJECTILE_H 
#ifdef _WIN32
#pragma once
#endif

#include "basecombatcharacter.h"
#include "smoke_trail.h"			// smoke trailers on the rocket

// Projectile class for this weapon, a rocket
class CRocket_Turret_Projectile : public CBaseCombatCharacter
{
	DECLARE_CLASS( CRocket_Turret_Projectile, CBaseCombatCharacter );
	DECLARE_DATADESC();
public:
	virtual void	Precache( void );
	virtual void	Spawn( void );
	virtual void	UpdateOnRemove( void );

	virtual void	NotifySystemEvent( CBaseEntity *pNotify, notify_system_event_t eventType, const notify_system_event_params_t &params );
	virtual void	SetLauncher( EHANDLE hLauncher );
	virtual void	CreateSmokeTrail( void );		// overloaded from base

	virtual void	MissileTouch( CBaseEntity *pOther );
	void			Explode( void );

	virtual void	VPhysicsCollision( int index, gamevcollisionevent_t *pEvent );
	virtual bool	CreateVPhysics();

protected:
	virtual void	DoExplosion( void );
	virtual void	CreateSounds( void );
	virtual void	StopLoopingSounds ( void );

	EHANDLE					m_hLauncher;
	CSoundPatch				*m_pAmbientSound;
	CHandle<RocketTrail>	m_hRocketTrail;
};

#endif //ROCKETPROJECTILE_H