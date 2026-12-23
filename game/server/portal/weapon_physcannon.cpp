//===== Copyright © Valve Corporation, All rights reserved. ======//
//
// Purpose: Physics cannon
//
//=============================================================================//

#include "cbase.h"
#include "player.h"
#include "weapon_portalgun.h"
#include "portal_base2d_shared.h"
#include "portal_util_shared.h"
#include "gamerules.h"
#include "soundenvelope.h"
#include "engine/ienginesound.h"
#include "physics.h"
#include "in_buttons.h"
#include "soundent.h"
#include "ieffects.h"
#include "ndebugoverlay.h"
#include "shake.h"
#include "portal_player.h"
#include "beam_shared.h"
#include "sprite.h"
#include "util.h"
#include "portal/weapon_physcannon.h"
#include "physics_saverestore.h"
#include "ai_basenpc.h"
#include "player_pickup.h"
#include "physics_prop_ragdoll.h"
#include "globalstate.h"
#include "props.h"
#include "movevars_shared.h"
#include "weapon_portalbasecombatweapon.h"
#include "te_effect_dispatch.h"
#include "vphysics/friction.h"
#include "saverestore_utlvector.h"
#include "prop_combine_ball.h"
#include "physobj.h"
#include "hl2_gamerules.h"
#include "citadel_effects_shared.h"
#include "eventqueue.h"
#include "model_types.h"
#include "ai_interactions.h"
#include "rumble_shared.h"
#include "gamestats.h"
#include "collisionutils.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if defined( PORTAL2 ) && defined( USE_SLOWTIME )
extern ConVar slowtime_speed;
#endif // PORTAL2 && USE_SLOWTIME

static const char *s_pWaitForUpgradeContext = "WaitForUpgrade";


ConVar physcannon_minforce( "physcannon_minforce", "700" );
ConVar physcannon_maxforce( "physcannon_maxforce", "1500" );
ConVar physcannon_tracelength( "physcannon_tracelength", "250" );
ConVar player_throwforce( "player_throwforce", "1000" );





//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Physcannon
//-----------------------------------------------------------------------------

#define	NUM_BEAMS	4
#define	NUM_SPRITES	6

struct thrown_objects_t
{
	float				fTimeThrown;
	EHANDLE				hEntity;

	DECLARE_SIMPLE_DATADESC();
};

BEGIN_SIMPLE_DATADESC( thrown_objects_t )
	DEFINE_FIELD( fTimeThrown, FIELD_TIME ),
	DEFINE_FIELD( hEntity,	FIELD_EHANDLE	),
END_DATADESC()

//-----------------------------------------------------------------------------
// Do we have the super-phys gun?
//-----------------------------------------------------------------------------
bool PlayerHasMegaPhysCannon( void )
{
	return false;
}

//-----------------------------------------------------------------------------
// EXTERNAL API
//-----------------------------------------------------------------------------
void PhysCannonForceDrop( CBaseCombatWeapon *pActiveWeapon, CBaseEntity *pOnlyIfHoldingThis )
{
	// Deprecated
	Assert( 0 );
}

void PhysCannonBeginUpgrade( CBaseAnimating *pAnim )
{
	// Deprecated
	Assert( 0 );
}




float PhysCannonGetHeldObjectMass( CBaseCombatWeapon *pActiveWeapon, IPhysicsObject *pHeldObject )
{
	// Deprecated
	Assert( 0 );

	float mass = 0.0f;
	return mass;
}

CBaseEntity *PhysCannonGetHeldEntity( CBaseCombatWeapon *pActiveWeapon )
{
	// Deprecated
	Assert( 0 );
	return NULL;
}

CGrabController *GetGrabControllerForPhysCannon( CBaseCombatWeapon *pActiveWeapon )
{
	// Deprecated
	Assert( 0 );

	return NULL;
}


bool PhysCannonAccountableForObject( CBaseCombatWeapon *pPhysCannon, CBaseEntity *pObject )
{
	// Deprecated
	Assert( 0 );

	return false;
}
