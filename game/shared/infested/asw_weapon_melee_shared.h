//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: ASW melee weapons
//
// $NoKeywords: $
//=====================================================================================//

#ifndef ASW_WEAPON_MELEE_SHARED_H
#define ASW_WEAPON_MELEE_SHARED_H

#ifdef GAME_DLL
#include "asw_weapon.h"
#else
#include "c_asw_weapon.h"
#endif

#include "takedamageinfo.h"
#include "asw_melee_system.h"
#include "asw_weapon_shared.h"

#ifdef CLIENT_DLL
#define CASW_Weapon_Melee C_ASW_Weapon_Melee
#endif

class CASW_Weapon_Melee : public CASW_Weapon
{
	DECLARE_CLASS( CASW_Weapon_Melee, CASW_Weapon );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	// ====================================
	// ============== Shared ==============
	// ====================================
public:
	CASW_Weapon_Melee();
	virtual ~CASW_Weapon_Melee();

	virtual void Spawn();
	virtual void Precache();
	virtual void OnMeleeAttackBegin( CASW_Melee_Attack *pAttack, CASW_Melee_Attack *pPrevAttack );
	virtual void OnMeleeAttackEnd( CASW_Melee_Attack *pAttack );
	virtual void OnMeleeAttackAvailable( CUtlSortVector< CASW_Melee_Attack *, CASW_Melee_Attack_LessFunc >	&AvailableAttacks );
	virtual void OnMeleeDamageTraceHit( CTakeDamageInfo &info, Vector &vecDir, trace_t *tr ) {};

	virtual void PrimaryAttack() { return; };
	virtual void SecondaryAttack() { return; };

	// Allow weapons to modify melee damage
	virtual void ModifyDamage( CTakeDamageInfo *pInfo );

protected:
	bool m_bPartialCharge;

	// =============================================
	// ============== Server-specific ==============
	// =============================================
#ifdef GAME_DLL
public:
	virtual bool ShouldAlienFlinch( CBaseEntity *pAlien, const CTakeDamageInfo &info ) { return true; };
#endif

	// =============================================
	// ============== Client-specific ==============
	// =============================================
#ifdef CLIENT_DLL
public:
	virtual void UpdateEffects(); // Give a chance for non-local weapons to update their effects on the client

protected:
	bool	m_bCanCharge; // should we detect/play charging effects for this melee weapon
	bool	m_bChargeReleaseAvailable;
	bool	m_bFullyCharged;
	float	m_flShakeTime;
	float	m_flChargeShakeTime;

	CUtlReference<CNewParticleEffect> m_hChargeEffect;
#endif
};

#endif