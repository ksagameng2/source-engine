#ifndef _INCLUDED_ASW_WEAPON_MINING_LASER_SHARED_H
#define _INCLUDED_ASW_WEAPON_MINING_LASER_SHARED_H
#ifdef _WIN32
#pragma once
#endif

// Mining Laser
//   "Weapon" that causes heat damage at short range.  Can be used to blast through certain kinds of rocks.

#ifdef CLIENT_DLL
#include "c_asw_weapon.h"
#define CASW_Weapon_Mining_Laser C_ASW_Weapon_Mining_Laser
#else
#include "asw_weapon.h"
#endif

enum ASW_Weapon_MiningLaserFireState_t { 
	ASW_ML_FIRE_OFF, 
	ASW_ML_FIRE_DISCHARGE, 
	ASW_ML_FIRE_ATTACHED,
	ASW_ML_NUM_FIRE_STATES
};

class CASW_Weapon_Mining_Laser : public CASW_Weapon
{
public:
	DECLARE_CLASS( CASW_Weapon_Mining_Laser, CASW_Weapon );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

    CASW_Weapon_Mining_Laser(void);

	void	PrimaryAttack( void );
    virtual void    Precache( void );

	virtual bool DestroyOnButtonRelease() { return true; }  // whether this item should destroy on release of the fire button or not

#ifdef CLIENT_DLL
	virtual const char* GetPartialReloadSound( int iPart );
	virtual void UpdateEffects();							// Give a chance for non-local weapons to update their effects on the client
#else
	int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }
	virtual void GetButtons(bool& bAttack1, bool& bOldAttack1, bool& bAttack2, bool& bOldAttack2, bool& bReload, bool& bOldReload );
	float m_fLastForcedFireTime;
#endif

	virtual const float GetAutoAimAmount() { return AUTOAIM_2DEGREES; };

	void	SecondaryAttack( void )	{ PrimaryAttack(); };

	void	WeaponIdle( void );
	bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL );
	void	Drop( const Vector &vecVelocity );
	virtual bool HasAmmo();
	virtual bool ShouldMarineMoveSlow();

	virtual float GetWeaponRange( void ) { return 240; }

private:
	void	Attack( void );
	void	EndAttack( void );
	void	Fire( const Vector &vecOrigSrc, const Vector &vecDir );

	void	SetFiringState( ASW_Weapon_MiningLaserFireState_t state );
	
	void	ShockEntity();

	bool	ShockAttach( CBaseEntity *pEntity );
	void	ShockDetach();

#ifdef CLIENT_DLL
	CUtlReference<CNewParticleEffect>	m_pDischargeEffect;
#endif

	CNetworkVar(unsigned char, m_FireState);	// one of the ASW_Weapon_MiningLaserFireState_t enums
	CNetworkVar(float, m_fSlowTime);			// marine moves slow until this moment
	CNetworkVar(EHANDLE, m_hShockEntity);		// entity we're attached too and shocking
	CNetworkVar(Vector, m_vecShockPos);			// place we're zapping

	float	m_flLastDischargeTime;
	trace_t m_AttackTrace;
	float	m_flLastShockTime;
};

#endif // _INCLUDED_ASW_WEAPON_MINING_LASER_SHARED_H