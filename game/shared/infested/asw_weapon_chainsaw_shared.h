#ifndef _INCLUDED_ASW_WEAPON_CHAINSAW_SHARED_H
#define _INCLUDED_ASW_WEAPON_CHAINSAW_SHARED_H
#ifdef _WIN32
#pragma once
#endif



// Chainsaw
//   Close range melee weapon that damages anything in front when it is up and running

#ifdef CLIENT_DLL
#include "c_asw_weapon.h"
#define CASW_Weapon_Chainsaw C_ASW_Weapon_Chainsaw
#else
#include "asw_weapon.h"
#endif

#include "asw_weapon_melee_shared.h"

enum CHAINSAW_FIRE_STATE { FIRE_OFF, FIRE_STARTUP, FIRE_CHARGE };

class CASW_Weapon_Chainsaw : public CASW_Weapon_Melee
{
public:
	DECLARE_CLASS( CASW_Weapon_Chainsaw, CASW_Weapon_Melee );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

    CASW_Weapon_Chainsaw(void);
	virtual ~CASW_Weapon_Chainsaw(void);

	virtual bool	Deploy( void );
	
	virtual void	OnMeleeAttackBegin( CASW_Melee_Attack *pAttack, CASW_Melee_Attack *pPrevAttack );
	virtual void	OnMeleeAttackEnd( CASW_Melee_Attack *pAttack );

	virtual void	OnMeleeDamageTraceHit( CTakeDamageInfo &info, Vector &vecDir, trace_t* tr, CASW_Melee_Attack *pAttack );	

    virtual void    Precache( void );

	void			WeaponIdle( void );
	bool			Holster( CBaseCombatWeapon *pSwitchingTo = NULL );

	virtual void	Drop( const Vector &vecVelocity );
	virtual bool	ShouldMarineMoveSlow();

	virtual bool	DestroyOnButtonRelease() { return true; }  // whether this item should destroy on release of the fire button or not

	virtual void	GetButtons( bool& bAttack1, bool& bOldAttack1, bool& bAttack2, bool& bOldAttack2, bool& bReload, bool& bOldReload );

	virtual void	ItemPostFrame();

#ifndef CLIENT_DLL
	int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }
	virtual bool ShouldAlienFlinch( CBaseEntity *pAlien, const CTakeDamageInfo &info );
	float m_fLastForcedFireTime;
#endif

private:
	void				ImpactEffect( const Vector &startPoint, const Vector &endPoint ); 

	void				EndAttack( void );
	void				ChargeReleaseAttack();

	float				m_flStartFireTime;
	float				m_flDmgTime;
	float				m_flFireAnimTime;
	bool				m_bPlayedIdleSound;

	float				m_flAttackEndAnimDuration;
	float				m_flAttackStartAnimDuration;
	float				m_flAttackLoopAnimDuration;

	float				m_flLastHitTime;
#ifdef CLIENT_DLL
	void				StartChainsawSound(); 
	void				StopChainsawSound();
	void				AdjustChainsawPitch();

	CSoundPatch			*m_pChainsawAttackSound;

	float				m_flTargetChainsawPitch; // we'll pitch down to this value
#endif
};

#endif // _INCLUDED_ASW_WEAPON_CHAINSAW_SHARED_H