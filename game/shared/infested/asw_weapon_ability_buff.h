#ifndef _ASW_WEAPON_ABILITY_SELF_BUFF_H
#define _ASW_WEAPON_ABILITY_SELF_BUFF_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
	#define CASW_Weapon_Ability_Buff C_ASW_Weapon_Ability_Buff
#else
	
#endif

class IBuffable;

enum buff_target_mode_t
{
	ASW_BTM_SELF,		// buff self
	ASW_BTM_TARGET,		// buff the selected target
	ASW_BTM_AOE			// buff in an AoE
};

// This is a generic ability for casting a buff on yourself (berzerk, entrench, etc.) or on others (disease, regen, etc.)
class CASW_Weapon_Ability_Buff : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability_Buff, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ability_Buff();

	virtual void PrimaryAttack();
	virtual void Equip( CBaseCombatCharacter *pOwner );
	
	// This override just applys all buffs to the specified target
	virtual void ApplyAllBuffs( IBuffable *pTarget );

	// This applys a buff to the target specified, target selection occurs in PrimaryAttack()
	virtual void ApplyBuff( IBuffable *pTarget, int nBuffIndex );

	virtual void ApplyAOEBuff( int nBuffIndex );

	virtual void OnBuffAnimEvent();

	virtual AbilityDeny_t CanActivateAbility();
	

	virtual void InitAbilityData();

	#ifndef CLIENT_DLL
	DECLARE_DATADESC();
	virtual void HaltPersistentActivity() {};  ///< this important task is actually carried out by CASW_Marine::StartInfestationIncap()
	#else
	virtual void UpdateEffects(); // Give a chance for non-local weapons to update their effects on the client
	CUtlReference<CNewParticleEffect> m_hParticleEffect;
	#endif

private:

	struct ability_buff_data_t
	{
		const char *m_szBuffName;
		buff_target_mode_t m_BuffTargetMode;
		bool m_bPassive;
		bool m_bCancelOnRebuff;
		bool m_bAllowRebuff;
		bool m_bTriggerBuffOnAnimEvent;
	};

	CUtlVector<ability_buff_data_t> m_Buffs;
	const char *m_szSustainedParticleEffect;
	const char *m_szParticleEffect;
};


#endif /* _INCLUDED_ASW_WEAPON_ABILITY_SELF_BUFF_H */
