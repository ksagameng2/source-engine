//===== Copyright © Valve Corporation, All rights reserved. ======//
//
// Purpose: Physics cannon
//
//=============================================================================//

#include "cbase.h"
#include "portal/weapon_physcannon.h"

ConVar physcannon_minforce( "physcannon_minforce", "700" );
ConVar physcannon_maxforce( "physcannon_maxforce", "1500" );
ConVar physcannon_tracelength( "physcannon_tracelength", "250" );
ConVar player_throwforce( "player_throwforce", "1000" );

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
