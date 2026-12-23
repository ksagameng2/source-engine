//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Stubs for HL2-only symbols referenced by shared/hl2 files in Portal 2.
//
//=============================================================================//

#include "cbase.h"
#include "hl2_player.h"
#include "weapon_rpg.h"
#include "ai_interactions.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

int g_interactionCombineBash = 0;

//-----------------------------------------------------------------------------
// Laser dot stubs (hl2/weapon_rpg.h)
//-----------------------------------------------------------------------------
CBaseEntity *CreateLaserDot( const Vector &origin, CBaseEntity *pOwner, bool bVisibleDot )
{
	Warning( "%s: PORTAL2STUB\n", __func__ );
	return NULL;
}

void SetLaserDotTarget( CBaseEntity *pLaserDot, CBaseEntity *pTarget )
{
	Warning( "%s: PORTAL2STUB\n", __func__ );
}

void EnableLaserDot( CBaseEntity *pLaserDot, bool bEnable )
{
	Warning( "%s: PORTAL2STUB\n", __func__ );
}

//-----------------------------------------------------------------------------
// CMissile / CAPCMissile stubs (hl2/weapon_rpg.h)
//-----------------------------------------------------------------------------
void CMissile::DumbFire( void )
{
	Warning( "%s: PORTAL2STUB\n", __func__ );
}

CAPCMissile *CAPCMissile::Create( const Vector &vecOrigin, const QAngle &vecAngles, const Vector &vecVelocity, CBaseEntity *pOwner )
{
	Warning( "%s: PORTAL2STUB\n", __func__ );
	return NULL;
}

void CAPCMissile::IgniteDelay( void )
{
	Warning( "%s: PORTAL2STUB\n", __func__ );
}

void CAPCMissile::AugerDelay( float flDelayTime )
{
	Warning( "%s: PORTAL2STUB\n", __func__ );
}

void CAPCMissile::ExplodeDelay( float flDelayTime )
{
	Warning( "%s: PORTAL2STUB\n", __func__ );
}