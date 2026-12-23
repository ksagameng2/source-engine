#include "cbase.h"
#include "asw_weapon_ar2_shared.h"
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
#include "shot_manipulator.h"
#endif
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_AR2, DT_ASW_Weapon_AR2 )

BEGIN_NETWORK_TABLE( CASW_Weapon_AR2, DT_ASW_Weapon_AR2 )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_AR2 )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_ar2, CASW_Weapon_AR2 );
PRECACHE_WEAPON_REGISTER(asw_weapon_ar2);

#ifndef CLIENT_DLL
extern ConVar asw_debug_marine_damage;
//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_AR2 )
	
END_DATADESC()

#endif /* not client */

CASW_Weapon_AR2::CASW_Weapon_AR2()
{

}


CASW_Weapon_AR2::~CASW_Weapon_AR2()
{

}

void CASW_Weapon_AR2::Precache()
{
	// precache the weapon model here?	
	PrecacheScriptSound("ASW_AR2.ReloadA");
	PrecacheScriptSound("ASW_AR2.ReloadB");
	PrecacheScriptSound("ASW_AR2.ReloadC");
	BaseClass::Precache();
}

void CASW_Weapon_AR2::SecondaryAttack()
{

}


#ifdef CLIENT_DLL
const char* CASW_Weapon_AR2::GetPartialReloadSound(int iPart)
{
	switch (iPart)
	{
		case 1: return "ASW_AR2.ReloadB"; break;
		case 2: return "ASW_AR2.ReloadC"; break;
		default: break;
	};
	return "ASW_AR2.ReloadA";
}

#endif