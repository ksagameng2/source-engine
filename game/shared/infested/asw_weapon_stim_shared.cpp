#include "cbase.h"
#include "asw_weapon_stim_shared.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_weapon.h"
#include "c_asw_marine.h"
#else
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_weapon.h"
#include "npcevent.h"
#include "particle_parse.h"
#endif
#include "asw_gamerules.h"
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Stim, DT_ASW_Weapon_Stim )

BEGIN_NETWORK_TABLE( CASW_Weapon_Stim, DT_ASW_Weapon_Stim )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Stim )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_stim, CASW_Weapon_Stim );
PRECACHE_WEAPON_REGISTER(asw_weapon_stim);

#ifndef CLIENT_DLL

ConVar asw_stim_duration("asw_stim_duration", "6.0f", FCVAR_CHEAT, "Default duration of the stimpack slomo (medics with skills will override this number)");

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Stim )
	
END_DATADESC()

#endif /* not client */

CASW_Weapon_Stim::CASW_Weapon_Stim()
{

}


CASW_Weapon_Stim::~CASW_Weapon_Stim()
{

}

Activity CASW_Weapon_Stim::GetPrimaryAttackActivity( void )
{
	return ACT_VM_PRIMARYATTACK;
}

bool CASW_Weapon_Stim::OffhandActivate()
{	
	if (!GetMarine() || GetMarine()->GetFlags() & FL_FROZEN)	// don't allow this if the marine is frozen
		return false;

	if (m_flNextPrimaryAttack < gpGlobals->curtime)
		PrimaryAttack();

	return true;
}

void CASW_Weapon_Stim::PrimaryAttack( void )
{
	if ( !ASWGameRules() )
		return;

	float fStimEndTime = ASWGameRules()->GetStimEndTime();
	if ( fStimEndTime <= gpGlobals->curtime + 1.0f )
	{
		InjectStim();
	}
}

void CASW_Weapon_Stim::InjectStim()
{
	CASW_Marine *pMarine = GetMarine();

	if ( !pMarine )		// firing from a marine
		return;

	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return;

	//make the proper weapon sound
	WeaponSound(SINGLE);

#ifndef CLIENT_DLL
	// make it cause the slow time
	float fDuration = pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() );

	CALL_ATTRIB_HOOK_FLOAT( fDuration, mod_stim_duration );

	ASWGameRules()->StartStim( fDuration, GetCommander() );

	DispatchParticleEffect( "stimFXflash", PATTACH_ABSORIGIN_FOLLOW, pMarine );
#endif
	pMarine->RemoveSuitPower( GetAbilityCost() );
	pMarine->EndCastSelectedSuitAbility();

	if ( pMarine->GetSuitPower() >= GetAbilityCost() )		// only force the fire wait time if we have ammo for another shot
	{
		m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
	}
}

void CASW_Weapon_Stim::Precache()
{
	BaseClass::Precache();

	PrecacheParticleSystem( "stimFXflash" );
}