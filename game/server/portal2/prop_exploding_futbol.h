//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//

#include "props.h"
#include "portal_player.h"

enum ExplodingFutbolHolderType_t
{
	EXPLODING_FUTBOL_HELD_BY_NONE = 0,

	EXPLODING_FUTBOL_HELD_BY_PLAYER,
	EXPLODING_FUTBOL_HELD_BY_SPAWNER,
	EXPLODING_FUTBOL_HELD_BY_CATCHER,

	EXPLODING_FUTBOL_HELD_BY_COUNT
};

class CPropExplodingFutbol : public CPhysicsProp
{
public:
	DECLARE_CLASS( CPropExplodingFutbol, CPhysicsProp );
	DECLARE_DATADESC();

	CPropExplodingFutbol( void );

	virtual void Precache( void );
	virtual void Spawn( void );

	virtual void Event_Killed( const CTakeDamageInfo &info );

	//Held state of the futbol
	ExplodingFutbolHolderType_t GetHolder( void );
	void SetHolder( ExplodingFutbolHolderType_t holder );
	CPortal_Player* GetLastPlayerToHold( void );

	void KillThink( void );
	void AnimThink( void );
	void TimerThink( void );

	void ActivateFutbolTimer( float flTimer );
	void StopFutbolTimer( void );

	//Phys-Gun interactions of the futbol
	virtual void OnPhysGunPickup( CBasePlayer *pPhysGunUser, PhysGunPickup_t reason );
	virtual void OnPhysGunDrop( CBasePlayer *pPhysGunUser, PhysGunDrop_t reason );

	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual void OnFizzled( void );
	virtual void VPhysicsCollision( int index, gamevcollisionevent_t *pEvent );
	virtual void VPhysicsUpdate( IPhysicsObject *pPhysics );

private:
	void KillFutbol( void );
	void DestroyFutbol( bool bExplode );
	void ExplodeFutbol( void );
	void DoExplosion( const Vector &vecCenter, float flExplosionRadius, CPortal_Base2D *pPortal = NULL );
	void DamageEntity( CBaseEntity *pEntity, const Vector &vecCenter, const Vector &vecForward );

	void InputExplode( inputdata_t &in );
	void InputDissolve( inputdata_t &in );

	ExplodingFutbolHolderType_t m_Holder;
	CHandle<CPortal_Player> m_hLastHeldByPlayer;
	CUtlVector<CBaseEntity*> m_ExplodedEntities;

	string_t m_strSpawnerName;
	bool m_bShouldRespawn;
	bool m_bExplodeOnTouch;

	bool m_bTimerActive;
	float m_flExplosionTimer;
	float m_flTotalTimer;
	float m_flLastTickTime;
	float m_flLastTimerSoundTime;
	float m_flLastFlashTime;
};