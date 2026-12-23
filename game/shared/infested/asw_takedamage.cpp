//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"

#ifdef GAME_DLL
#include "asw_marine.h"
#else
#include "c_asw_marine.h"
#endif

#include "asw_weapon_melee_shared.h"
#include "asw_melee_system.h"
#include "asw_takedamage.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar asw_marine_melee_force_lift("asw_marine_melee_force_lift", "0.2", FCVAR_REPLICATED | FCVAR_CHEAT, "Upwards Z-Force given to melee'd objects");

#ifdef GAME_DLL
extern ConVar asw_debug_marine_damage;
#endif

void ASWCalculateMarineMeleeDamageForce( CTakeDamageInfo *info, CASW_Marine *pMarine, const Vector &vecMeleeDir, trace_t *tr )
{
	float flForceScale = 10.0f;

	CASW_Melee_Attack *pAttack = pMarine->GetCurrentMeleeAttack();

	if ( pAttack )
	{
		flForceScale *= pAttack->m_flForceScale;
	}

	// regulate melee damage force for marines, don't base it on the damage (which varies with level)
	flForceScale *= ImpulseScale( 75, 4 );

	Vector vecFacing;
	AngleVectors( pMarine->GetAbsAngles(), &vecFacing );

	Vector vecForce = vecMeleeDir * 0.1f + vecFacing * 0.9f;

	vecForce.z = 0;
	VectorNormalize( vecForce );
	vecForce.z = asw_marine_melee_force_lift.GetFloat();
	VectorNormalize( vecForce );
	vecForce *= flForceScale;

	info->SetDamageForce( vecForce );

	info->SetDamagePosition( tr->endpos );

#ifdef GAME_DLL
	ASW_DMG_MSG_CONVAR( asw_debug_marine_damage, "Melee force vector: <%.3f, %.3f, %.3f>, magnitude: %.3f\n", vecForce.x, vecForce.y, vecForce.z, vecForce.Length() );
#endif
}

void ASWCalculateMarineMeleeDamage( CTakeDamageInfo *info, CASW_Marine *pMarine )
{
	// todo: get rid of GetBaseMeleeDamage() and just do all the computation here
	float flDamage = pMarine->GetBaseMeleeDamage();

	CASW_Weapon_Melee *pMeleeWeapon = dynamic_cast<CASW_Weapon_Melee*>(pMarine->GetActiveASWWeapon());
	if ( pMeleeWeapon )
	{
		// Allow weapons to scale damage amount, damage type, etc
		pMeleeWeapon->ModifyDamage( info );
		info->SetInflictor( pMeleeWeapon );
	}
	info->SetAttacker( pMarine );

	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pMarine, flDamage, mod_damage ); // TODO: stop this applying damage attributes from current weapon
	
	CASW_Melee_Attack *pAttack = pMarine->GetCurrentMeleeAttack();
	if ( pAttack )
	{
		flDamage *= pAttack->m_flDamageScale;
	}

	info->SetDamage( flDamage );
	info->SetDamageType( (info->GetDamageType() | DMG_CLUB) );
}