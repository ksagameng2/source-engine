#include "cbase.h"
#include "npcevent.h"
#include "Sprite.h"
#include "beam_shared.h"
#include "takedamageinfo.h"
#include "gamerules.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_baseplayer.h"
#include "c_asw_player.h"
#include "c_asw_marine.h"
#include "c_te_effect_dispatch.h"
#include "fx.h"
#else
#include "asw_lag_compensation.h"
#include "player.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "soundent.h"
#include "game.h"
#include "te_effect_dispatch.h"
#include "asw_marine_speech.h"
#endif
#include "debugoverlay_shared.h"

#include "vstdlib/random.h"
#include "engine/IEngineSound.h"
#include "IEffects.h"

#include "shake.h"
#include "asw_util_shared.h"
#include "asw_weapon_hammer.h"


IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Hammer, DT_ASW_Weapon_Hammer );

BEGIN_NETWORK_TABLE( CASW_Weapon_Hammer, DT_ASW_Weapon_Hammer )
END_NETWORK_TABLE()    

#if defined( CLIENT_DLL )
BEGIN_PREDICTION_DATA( CASW_Weapon_Hammer )
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( asw_weapon_hammer, CASW_Weapon_Hammer );
PRECACHE_WEAPON_REGISTER( asw_weapon_hammer );

extern ConVar asw_melee_debug;

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CASW_Weapon_Hammer::CASW_Weapon_Hammer( void )
{
#ifdef CLIENT_DLL
	// play charge FX
	m_bCanCharge = true;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Weapon_Hammer::Precache( void )
{
	BaseClass::Precache();
}

bool CASW_Weapon_Hammer::ShouldMarineMoveSlow()
{
	return false;
}

