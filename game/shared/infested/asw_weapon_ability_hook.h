#ifndef _ASW_WEAPON_ABILITY_HOOK_H
#define _ASW_WEAPON_ABILITY_HOOK_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
#define CASW_Weapon_Ability_Hook C_ASW_Weapon_Ability_Hook
#else

#endif


// Ability that pulls the marine around on a hook

class CASW_Weapon_Ability_Hook : public CASW_Weapon_Ability
{
public:
	enum HookState_t {
		ASW_HOOK_IDLE,
		ASW_HOOK_GROWING,
		ASW_HOOK_ATTACHED,
		ASW_HOOK_CANCELING,
	};

	DECLARE_CLASS( CASW_Weapon_Ability_Hook, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();	

	CASW_Weapon_Ability_Hook();

	virtual void PrimaryAttack();
	virtual void ItemBusyFrame();
	virtual void ItemPostFrame();
	void UpdateHook();

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	virtual void Precache();
	virtual void HaltPersistentActivity();
#else
	DECLARE_PREDICTABLE();

	virtual void PostDataUpdate( DataUpdateType_t updateType );
	virtual void ClientThink();

	CUtlReference<CNewParticleEffect> m_pHookEffect;
#endif

	HookState_t GetHookState() { return (HookState_t) m_iHookState.Get(); }
	void SetHookState( HookState_t state ) { m_iHookState = state; }
	const Vector& GetHookStart();
	const Vector& GetHookEnd();
	const Vector& GetHookDirection() { return m_vecHookDirection.Get(); }
	float GetHookLength() { return m_flHookLength.Get(); }

protected:
	CNetworkVar( Vector, m_vecHookAttachPoint );
	CNetworkVar( Vector, m_vecHookDirection );
	CNetworkVar( float, m_flHookLength );
	CNetworkVar( int, m_iHookState );
};


#endif /* _INCLUDED_ASW_WEAPON_ABILITY_HOOK_H */
