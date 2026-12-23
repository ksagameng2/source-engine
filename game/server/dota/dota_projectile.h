//========= Copyright © 1996-2001, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef DOTA_PROJECTILE_H
#define DOTA_PROJECTILE_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "triggers.h"
#include "dota_projectile.h"

class CDOTA_ProjectileModel : public CBaseAnimating
{
public:
	DECLARE_CLASS( CDOTA_ProjectileModel, CBaseAnimating );

};

class CDOTA_Projectile : public CBaseEntity
{
public:
	CDOTA_Projectile();
	~CDOTA_Projectile();
	DECLARE_CLASS( CDOTA_Projectile, CBaseEntity );
	DECLARE_ENT_SCRIPTDESC();

	void Spawn( void );
	void Precache( void );

	float GetLifeTime( void ) { return m_flLifeTime; }
	void SetLifeTime( float flLifeTime ) { m_flLifeTime = flLifeTime; }
	void SetTargetLocation ( Vector vPos ) { m_vTargetLocation = vPos; }
	void SetTargetEntity( HSCRIPT hEntity ) { m_hTargetEntity = ToEnt( hEntity ); }
	void SetTargetHandle( CBaseEntity *pEntity ) { m_hTargetEntity = pEntity; }
	void SetEffectName( const char *pszName );
	void SetMoveSpeed( float flMoveSpeed ) { m_flMoveSpeed = flMoveSpeed; }
	void SetCallback( const char *pszName ) { m_iszCallBack = MAKE_STRING( pszName ); }
	void SetBounds( Vector vMins, Vector vMaxs );
	void SetTouchFilter (int iFilter) {m_iTouchFilter=iFilter;}
	int UpdateTransmitState( void );
	void PerformCustomPhysics( Vector *pNewPosition, Vector *pNewVelocity, QAngle *pNewAngles, QAngle *pNewAngVelocity );
	void EnableDebug( void ) { m_bDebugSize = true; }
	HSCRIPT GetCaster( void );
	HSCRIPT GetAbility( void );
	void SetAbility( HSCRIPT hsAbility );
	void SetProjectileModel( const char *pszModel );

	void SetWidth( float iWide );
	void SetLength( float iLength );
	
	virtual void	StartTouch( CBaseEntity *pOther );

	virtual void UpdateOnRemove( void );

	virtual	void SetThinkFunction( void );
	void Think( void );

	
protected:

	EHANDLE m_hModel;
	EHANDLE m_hAbility;
	EHANDLE m_hTargetEntity;
	Vector m_vTargetLocation;
	string_t m_iszEffectName;
	string_t m_iszCallBack;
	float	m_flMoveSpeed;
	float	m_flLifeTime;
	bool m_bDebugSize;

	HSCRIPT m_hOnContact;
	HSCRIPT m_hOnThink;
	HSCRIPT m_hOnLifetimeExpired;
	HSCRIPT m_hOnDestroy;

	int m_iTouchFilter;
};

HSCRIPT Projectile_Create( const char *pScriptName );
HSCRIPT Projectile_Homing_Create( const char *pScriptName );


#endif //DOTA_PROJECTILE_H
