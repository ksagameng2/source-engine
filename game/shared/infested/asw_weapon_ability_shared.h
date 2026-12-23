#ifndef _ASW_WEAPON_SUITABITILY_H
#define _ASW_WEAPON_SUITABITILY_H
#pragma once

#ifdef CLIENT_DLL
	#include "c_asw_weapon.h"
	#define CASW_Weapon_Ability C_ASW_Weapon_Ability
	#define CASW_Pet C_ASW_Pet
#else
	#include "asw_weapon.h"
#endif

class CASW_Melee_Attack;
class CASW_Skill_Details;

enum AbilityDeny_t
{
	ABILITY_ALLOWED = 0,
	ABILITY_DENY_NOT_ENOUGH_POWER,
	ABILITY_DENY_OUT_OF_RANGE,
	ABILITY_DENY_IN_AIR,
	ABILITY_DENY_DESTINATION_BLOCKED,
	ABILITY_DENY_KNOCKED_OUT,
	ABILITY_DENY_ALREADY_ACTIVE,
	ABILITY_DENY_COOLDOWN,
	ABILITY_DENY_INVALID_TARGET,
	ABILITY_DENY_UNDEFINED,
};

class CASW_Weapon_Ability : public CASW_Weapon
{
public:
	DECLARE_CLASS( CASW_Weapon_Ability, CASW_Weapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Ability();

	int		GetMinBurst( void ) { return 1; }
	int		GetMaxBurst( void ) { return 1; }	

	virtual bool ShouldMarineMoveSlow() { return false; }	// firing suitability doesn't slow the marine down
	
	virtual void		ItemPostFrame( void );
	virtual void		PrimaryAttack();
	//virtual Activity	GetPrimaryAttackActivity( void ) { return ACT_VM_PRIMARYATTACK; }
	virtual float		GetFireRate( void );

	virtual bool OffhandActivate() { return false; }

#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		int CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }
		void SetSkill( ASW_Marine_Class marineClass, int iSkillIndex );
#else
		virtual void OnDataChanged( DataUpdateType_t type );
		virtual void MouseOverEntity( C_BaseEntity *pEnt, Vector vecCrosshairAimingPos );
#endif

	virtual void GetButtons(bool& bAttack1, bool& bOldAttack1, bool& bAttack2, bool& bOldAttack2, bool& bReload, bool& bOldReload );

	// TODO: this is not correct.  We want to create another method of defining whether this item is selectable in the main slot so the UI can reflect it.
	virtual bool IsOffensiveWeapon() { return true; }

	virtual AbilityDeny_t CanActivateAbility();
	virtual AbilityDeny_t CanCastAbility();
	virtual bool CanSwitchToWeapons( CBaseCombatWeapon *pOldWeapon, CBaseCombatWeapon *pNewWeapon ) { return true; }
	virtual bool AllowedToReload( CASW_Weapon *pWeapon ) { return true; }

#ifdef GAME_DLL
	// if this is an activity that has some kind of ongoing effect (eg, entrench, electrified armor, etc), make it stop.
	// child classes must define.
	virtual void HaltPersistentActivity() { AssertMsg1( false, "weapon ability %s did not define HaltPersistentActivity()!\n", GetClassname() ); }
#endif

	bool IsInstantUse();
	virtual void OnAbilityCast();
	int GetAbilityLevel();			// returns how many skill points the marine has spent in this ability
	virtual void InitAbilityData();
	CASW_Skill_Details* GetSkillDetails();
	int	GetAbilityCost( void );
	int GetSkillIndex() { return m_iSkillIndex.Get(); }	
	int GetSkillPoints();		// how many skill points our marine has in this skill
	virtual void ActivateAbilitySound();
	virtual void DenyAbilitySound( AbilityDeny_t denyType );

	virtual void CheckMeleeAttack( bool bConsumeSuitPower, bool bPlaySound = false );
	CASW_Melee_Attack *m_pMeleeAttack;		// if set, this will be triggered when the ability is used
	bool m_bMeleeRequiresGround;

	bool m_bHighlightEnemies;
	bool m_bHighlightAllies;
	int m_iTargetingDistance;
	
	// Hints for targeting when using a gamepad
	bool m_bRadialTargetingMode; // Indicates that we only ever target right in front of the character and that we don't show the crosshair (e.g. turret skills)
	float m_flForwardTargetingBias; // A value in the range [0,1] that indicates how far in front of the character to start the crosshair

	Vector m_vecAbilityDestination;

private:
	CNetworkVar( int, m_iSkillIndex );
	CNetworkVar( int, m_iMarineClass );

	bool m_bInstantUse;
	bool m_bInstantUseOnGamepad;
};


#endif /* _ASW_WEAPON_SUITABITILY_H */
