//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: Weapon Base Gun 
//
//=============================================================================

#ifndef CS_WEAPONBASE_GUN_H
#define CS_WEAPONBASE_GUN_H
#ifdef _WIN32
#pragma once
#endif

#include "cs_shareddefs.h"
#include "cs_weaponbase.h"

#if defined( CLIENT_DLL )
#define CCSWeaponBaseGun C_CSWeaponBaseGun
#endif

#define ZOOM_CONTEXT		"ZoomContext"
#define ZOOM_REZOOM_TIME	1.4f

//=============================================================================
//
// Weapon Base Melee Gun
//
class CCSWeaponBaseGun : public CCSWeaponBase
{
public:

	DECLARE_CLASS( CCSWeaponBaseGun, CCSWeaponBase );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();
#if !defined( CLIENT_DLL ) 
	DECLARE_DATADESC();
#endif

	CCSWeaponBaseGun();

	virtual void PrimaryAttack();
	virtual void SecondaryAttack( void );
	virtual void CheckZoomedFire( void );
	virtual bool Holster( CBaseCombatWeapon *pSwitchingTo );
	virtual void Precache();

	// Reloads.
	virtual bool Reload( void );

	// Activities.
	virtual void ItemPostFrame( void );

	virtual void DoFireEffects();

	void ToggleZoom( void );

	virtual CBaseEntity *FireProjectile( CCSPlayer *pPlayer );
	void				GetProjectileFireSetup( CCSPlayer *pPlayer, Vector vecOffset, Vector *vecSrc, QAngle *angForward, bool bHitTeammates = true );
	virtual void		GetBulletFireAngle( CCSPlayer *pPlayer, QAngle *angForward );

	void FireBullet( CCSPlayer *pPlayer );
	CBaseEntity *FireRocket( CCSPlayer *pPlayer );
	CBaseEntity *FireNail( CCSPlayer *pPlayer, int iSpecificNail );
	CBaseEntity *FirePipeBomb( CCSPlayer *pPlayer, bool bRemoteDetonate );

	virtual float GetWeaponSpread( void );
	virtual float GetProjectileSpeed( void );

	void UpdatePunchAngles( CCSPlayer *pPlayer );
	virtual float GetProjectileDamage( void );

	virtual void ZoomIn( void );
	virtual void ZoomOut( void );
	void ZoomOutIn( void );

	virtual void AddKickBack( float flPunchAngle );

	virtual void PlayWeaponShootSound( void );

private:

	CCSWeaponBaseGun( const CCSWeaponBaseGun & );

	float	m_flSpreadApproach; //the gun spread which is interpolated based on player state every frame
};

#endif // CS_WEAPONBASE_GUN_H