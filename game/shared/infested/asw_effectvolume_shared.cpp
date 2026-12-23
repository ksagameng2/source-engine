//======= Copyright (c) 1996-2009, Valve Corporation, All rights reserved. ======
//
// asw_effectvolume_shared.h
//
// Purpose: This entity is spawned by code to leave behind some sort of weapon
//          effect (electricity, radiation, etc). It's derived from the 
//			weapon_effectvolume, but does not retain a pointer to the marine or 
//			weapon; instead, all of its attributes are set at creation time.
//
//
//===============================================================================

#include "cbase.h"
#include "asw_effectvolume_shared.h"
#include "asw_shareddefs.h"
#include "asw_marine_skills.h"
#include "asw_marine_profile.h"
#include "asw_persistent_items.h"
#include "asw_gamerules.h"

#ifdef GAME_DLL
#include "asw_alien.h"
#include "asw_weapon.h"
#include "asw_marine.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SQRT2 (1.4142135623730950488016887242097f)

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_EffectVolume, DT_ASW_EffectVolume )
BEGIN_NETWORK_TABLE( CASW_EffectVolume, DT_ASW_EffectVolume )
#ifdef CLIENT_DLL
RecvPropInt		( RECVINFO( m_nEffectType ) ),
#else
SendPropInt		( SENDINFO( m_nEffectType ) ),
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_EffectVolume )
END_PREDICTION_DATA()

// EFF_DAMAGE_INTERVAL - how frequently we apply effects to entities inside our volume
static const float EFF_DAMAGE_INTERVAL = 1.0f;

// ASW_RAD_DAMAGE - radiation damage
static const float RAD_DAMAGE = 10.0f;

// ASW_SCORCH_DAMAGE - radiation damage
static const float ASW_SCORCH_DAMAGE = 40.0f;	// dps

// ASW_ELECTRICITY_DAMAGE - electrical damage
static const float ELECTRICITY_DAMAGE = 5.0f;

// ASW_WEV_FF_SCALE - friendly fire scale on effect volume damege
static const float FF_SCALE = 0.5;

LINK_ENTITY_TO_CLASS( asw_effect_volume, CASW_EffectVolume );
PRECACHE_REGISTER( asw_effect_volume );
