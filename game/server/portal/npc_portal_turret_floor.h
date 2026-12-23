//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef NPC_PORTAL_TURRET_FLOOR_H
#define NPC_PORTAL_TURRET_FLOOR_H

#include "npc_turret_floor.h"
#include "rope.h"
#include "rope_shared.h"

#ifdef PORTAL2
#include "player_pickup_paint_power_user.h"
#include "hitbox_damaged_entity.h"
#endif

const int PORTAL_FLOOR_TURRET_NUM_ROPES = 4;
#define TURRET_FLOOR_DAMAGE_MULTIPLIER 6.0f // doubled since we shoot half the number of bullets
#define TURRET_FLOOR_BULLET_FORCE_MULTIPLIER 0.85f // increased since we shoot half the number of bullets

#ifdef PORTAL2
class CNPC_Portal_FloorTurret : public HitBoxDamagedEntity< PlayerPickupPaintPowerUser< CNPC_FloorTurret > >
#else
class CNPC_Portal_FloorTurret : public CNPC_FloorTurret
#endif
{
	DECLARE_CLASS( CNPC_Portal_FloorTurret, HitBoxDamagedEntity< PlayerPickupPaintPowerUser< CNPC_FloorTurret > > );

	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:

	CNPC_Portal_FloorTurret( void );

	virtual void	Precache( void );
	virtual void	Spawn( void );
	virtual void	Activate( void );
	virtual void	OnRestore( void );
	virtual void	UpdateOnRemove( void );
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );

	virtual bool	ShouldAttractAutoAim( CBaseEntity *pAimingEnt );
	virtual float	GetAutoAimRadius();
	virtual Vector	GetAutoAimCenter();

	virtual void	OnPhysGunPickup( CBasePlayer *pPhysGunUser, PhysGunPickup_t reason );

	virtual void	NotifySystemEvent( CBaseEntity *pNotify, notify_system_event_t eventType, const notify_system_event_params_t &params );

	virtual bool	PreThink( turretState_e state );
	virtual void	Shoot( const Vector &vecSrc, const Vector &vecDirToEnemy, bool bStrict = false );
	virtual void	SetEyeState( eyeState_t state );
	void			TryEmitSound( const char *soundname );
	void			SetTurretType( int nType );

	virtual bool	OnSide( void );
	void			EnableTipController( bool bEnabled );

	virtual float	GetAttackDamageScale( CBaseEntity *pVictim );
	virtual Vector	GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget );

	virtual bool	HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer ) { return true; }
	virtual QAngle	PreferredCarryAngles( void ) { return QAngle( -45, 0, 0 ); }

	bool IsProjectedWallBlockingTurretFromPlayer( CBasePlayer *pQueryPlayer );

	// Think functions
	virtual void	Retire( void );
	virtual void	Deploy( void );
	virtual void	ActiveThink( void );
	virtual void	SearchThink( void );
	virtual void	AutoSearchThink( void );
	virtual void	TippedThink( void );
	virtual void	HeldThink( void );
	virtual void	InactiveThink( void );
	virtual void	DieThink( void );
	virtual void	SuppressThink( void );
	virtual void	DisabledThink( void );
	virtual void	HackFindEnemy( void );
	virtual void	BurnThink( void );
	virtual void	BreakThink( void );

	void			OnEnteredTractorBeam( void );
	void			OnExitedTractorBeam( void );
	void			TractorBeamThink( void );

	virtual void	StartTouch( CBaseEntity *pOther );

	bool	IsLaserOn( void ) { return m_bLaserOn; }
	void	LaserOff( void );
	void	LaserOn( void );
	void	RopesOn();
	void	RopesOff();

	void	FireBullet( const char *pTargetName );

	// Inputs
	void	InputFireBullet( inputdata_t &inputdata );
	void	InputEnableGagging( inputdata_t &inputdata );
	void	InputDisableGagging( inputdata_t &inputdata );
	void	InputEnablePickup( inputdata_t &inputdata );
	void	InputDisablePickup( inputdata_t &inputdata );
	void	InputSelfDestructImmediately( inputdata_t &inputdata );
	void	InputSetAsBouncePainted( inputdata_t &inputdata );
	void	InputSetModel( inputdata_t &inputdata );

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	virtual void Paint( PaintPowerType paintType, const Vector &vecWorldContactPt );

	CBasePlayer *GetPreviousHeldOwner() const;

protected:
	virtual float GetFireConeZTolerance( void );
private:

	bool	IsMovingSuddenly( void );
	bool	IsEnemyBehindGlass( CPortal_Base2D *pPortal, CBaseEntity *pEnemy, const Vector &vecMuzzle, const Vector &vecDirToEnemy, float flDistToEnemy );

	void MakeSolid( void );
#ifdef PORTAL2
	virtual bool	AllowedToIgnite( void ) { return true; }
#endif // PORTAL2

	CNetworkVar( bool, m_bOutOfAmmo );
	CNetworkVar( bool, m_bLaserOn );
	CNetworkVar( bool, m_bIsFiring );
	CNetworkVar( int, m_sLaserHaloSprite );

	bool	m_bIsDead;

	int		m_iBarrelAttachments[ 4 ];
	int		m_iNextShootingBarrel;
	bool	m_bDamageForce;
	bool	m_bPickupEnabled;
	bool	m_bDisableMotion;
	bool	m_bAllowShootThroughPortals;
	int		m_nCollisionType;
	float	m_flTurretRange;
	bool	m_bLoadAlternativeModels;

	float	m_fSearchSpeed;
	float	m_flDistToEnemy;
	float	m_flPreviousVelocity;
	float	m_flBurnExplodeTime;

	turretState_e	m_iLastState;
	float			m_fNextTalk;
	bool			m_bDelayTippedTalk;
	bool			m_bUsedAsActor;
	bool			m_bGagged;
	bool			m_bSeeEnemyThroughPortal;
	int				m_nModelIndex;
	int				m_nCurrentPaintedType;
	bool			m_bUseSuperDamageScale;

	COutputEvent	m_OnPainted;

	CHandle< CBasePlayer > m_hPreviousHeldOwner;
};

bool IsPlayerNearTargetPortal( const CPortal_Base2D *pPortal );

#endif // ifndef NPC_PORTAL_TURRET_FLOOR_H
