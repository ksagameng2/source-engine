#ifndef _ASW_WEAPON_ABILITY_LASER_BEAM_H
#define _ASW_WEAPON_ABILITY_LASER_BEAM_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
#define CASW_Weapon_Ability_Laser_Beam C_ASW_Weapon_Ability_Laser_Beam
#else

#endif

// This fires a continuous beam for X seconds

class CASW_Weapon_Ability_Laser_Beam : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability_Laser_Beam, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ability_Laser_Beam();

	virtual void PrimaryAttack();
	virtual void ItemPostFrame();
	virtual void ItemBusyFrame();
	virtual void Precache();

	// prevent various things while the beam is firing
	virtual bool CanDoForcedAction( int iForcedAction ) { return ( m_LaserState == ASW_LASER_OFF ); }
	virtual bool CanSwitchToWeapons( CBaseCombatWeapon *pOldWeapon, CBaseCombatWeapon *pNewWeapon ) { return ( m_LaserState == ASW_LASER_OFF ); }
	virtual bool AllowedToReload( CASW_Weapon *pWeapon ) { return ( m_LaserState == ASW_LASER_OFF ); }
	virtual void AdjustMovementScale( float &flMovementScale );
	virtual bool IsMeleeInhibited() { return ( m_LaserState != ASW_LASER_OFF ); }
	virtual bool IsFiringInhibited() { return ( m_LaserState != ASW_LASER_OFF ); }

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	virtual void HaltPersistentActivity() {};

#else
	virtual void PostDataUpdate( DataUpdateType_t updateType );
	virtual void ClientThink();
	virtual float GetTurnRateModifier();
	void UpdateLaserBeamEffect();

	CUtlReference<CNewParticleEffect>	m_pChargeEffect;
	CUtlReference<CNewParticleEffect>	m_pFiringEffect;
	CUtlReference<CNewParticleEffect>	m_pDischargeEffect;

	EHANDLE m_hEffectOwner;
#endif

	void UpdateLaser();
	void UpdateLaserState();
	void DoLaserBeamDamage();
	void SetLaserState( int iNewState );

	enum ASW_Laser_Beam_State_t
	{
		ASW_LASER_OFF,
		ASW_LASER_CHARGING,
		ASW_LASER_FIRING,
		ASW_LASER_DISCHARGE,
	};
	CNetworkVar( int, m_LaserState );

	CNetworkVar( float, m_flLaserStateChangeTime );
	CNetworkVar( float, m_flNextLaserDamageTime );
};


#endif /* _ASW_WEAPON_ABILITY_LASER_BEAM_H */
