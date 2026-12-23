#ifndef _DEFINED_ASW_RIFLE_GRENADE_H
#define _DEFINED_ASW_RIFLE_GRENADE_H
#pragma once

#ifdef CLIENT_DLL
#define CBaseEntity C_BaseEntity
#endif

class CSprite;
class CSpriteTrail;

class CASW_Rifle_Grenade : public CBaseCombatCharacter
{
public:
	DECLARE_CLASS( CASW_Rifle_Grenade, CBaseCombatCharacter );
	DECLARE_DATADESC();
					
	virtual ~CASW_Rifle_Grenade( void );

	void	Spawn( void );
	void	OnRestore( void );
	void	Precache( void );
	bool	CreateVPhysics( void );
	virtual void	CreateEffects( void );
	virtual void	KillEffects();

	virtual void Detonate();
	
	unsigned int PhysicsSolidMaskForEntity() const;
	void	GrenadeTouch( CBaseEntity *pOther );

	static CASW_Rifle_Grenade *Rifle_Grenade_Create( float flDamage, float fRadius, const Vector &position, const QAngle &angles, const Vector &velocity, const AngularImpulse &angVelocity, CBaseEntity *pOwner );	

	float		m_flDamage;
	float	m_DmgRadius;
	bool	m_inSolid;	
	int		m_iAttributeEffects;
	CHandle<CSprite>		m_pMainGlow;
	CHandle<CSpriteTrail>	m_pGlowTrail;

protected:
	static CASW_Rifle_Grenade *Rifle_Grenade_Create( float flDamage, float fRadius, const Vector &position, const QAngle &angles, const Vector &velocity, const AngularImpulse &angVelocity, CBaseEntity *pOwner, const char *const classname );	
};


#endif // _DEFINED_ASW_RIFLE_GRENADE_H
