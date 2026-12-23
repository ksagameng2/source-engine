#ifndef _INCLUDED_ASW_WEAPON_SENTRY_H
#define _INCLUDED_ASW_WEAPON_SENTRY_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
	#define CASW_Weapon_Sentry C_ASW_Weapon_Sentry
#endif

#include "basegrenade_shared.h"

class CASW_Weapon_Sentry : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Sentry, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Sentry();
	virtual ~CASW_Weapon_Sentry();
	void Precache();

	virtual bool	Deploy( void );
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL );

#ifdef CLIENT_DLL
	virtual void OnDataChanged( DataUpdateType_t type );
	//virtual void ClientPostFrame();
#else
	virtual void HaltPersistentActivity() {}; ///< though the tech may die, his sentry lives on.
#endif

	virtual void InitAbilityData( void );

	virtual void	PrimaryAttack();
	bool			FindValidSentrySpot( void );
	void	DeploySentry( void );

	CNetworkVar(bool, m_bIsActiveAbility);
	CNetworkVar(bool, m_bDisplayValid);

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	void	ItemPostFrame();

	virtual const char* GetPickupClass() { return "asw_pickup_sentry"; }
	
	float m_flNextDeployCheckThink;
#else
	bool m_bDisplayActive;
	bool m_bDisplayValidClient;
#endif

protected:
	int m_iSentryMunitionType;
	Vector m_vecValidSentrySpot;
	QAngle m_angValidSentryFacing;
	EHANDLE m_hValidSentryParent;

	EHANDLE m_hCurrentActiveSentry;
};


#endif /* _INCLUDED_ASW_WEAPON_SENTRY_H */
