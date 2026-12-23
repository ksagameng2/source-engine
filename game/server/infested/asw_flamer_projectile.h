#ifndef _DEFINED_ASW_FLAMER_PROJECTILE_H
#define _DEFINED_ASW_FLAMER_PROJECTILE_H
#pragma once

#ifdef CLIENT_DLL
#define CBaseEntity C_BaseEntity
#endif

class CSprite;
class CSpriteTrail;

class CASW_Flamer_Projectile : public CBaseCombatCharacter
{
	DECLARE_CLASS( CASW_Flamer_Projectile, CBaseCombatCharacter );

#if !defined( CLIENT_DLL )
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();
#endif
					
	CASW_Flamer_Projectile();
	virtual ~CASW_Flamer_Projectile( void );

public:
	void	Spawn( void );
	virtual void UpdateOnRemove();
	void	OnRestore( void );
	void	Precache( void );
	bool	CreateVPhysics( void );
	void	CreateEffects( void );
	void	KillEffects();
	void	CollideThink();
	void FlameHit( CBaseEntity *pOther, const Vector &vecHitPos, bool bOnlyHurtUnignited );
	//void	SetVelocity( const Vector &velocity, const AngularImpulse &angVelocity );
	//void	VPhysicsUpdate( IPhysicsObject *pPhysics );
	unsigned int PhysicsSolidMaskForEntity() const;
	void	ProjectileTouch( CBaseEntity *pOther );
	virtual void PhysicsSimulate( void );
	virtual int ShouldTransmit( const CCheckTransmitInfo *pInfo );

	static CASW_Flamer_Projectile *Flamer_Projectile_Create( float flDamage, const Vector &position, const QAngle &angles, const Vector &velocity, 
		const AngularImpulse &angVelocity, CBaseEntity *pOwner, float flBurnDamage, float flBurnDuration, CBaseEntity *pEntityToCreditForTheDamage = NULL );

protected:
	CHandle<CSprite>		m_pMainGlow;
	CHandle<CSpriteTrail>	m_pGlowTrail;
	EHANDLE					m_pGetsCreditedForDamage; /// if the owner is (eg) a turret, set this to the marine so the damage is credited to him.
	CBaseEntity* m_pLastHitEnt;

	float		m_flDamage;
	float	m_flBurnDamage;
	float	m_flBurnDuration;
	bool	m_inSolid;
	float m_fDieTime;
	Vector m_vecOldPos;
};

#endif // _DEFINED_ASW_FLAMER_PROJECTILE_H
