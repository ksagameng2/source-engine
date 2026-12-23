//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
//
//=============================================================================
#include "cbase.h"
#include "cs_weapon_smg.h"

//=============================================================================
//
// Weapon SMG tables.
//
IMPLEMENT_NETWORKCLASS_ALIASED( CSSMG, DT_WeaponSMG )

BEGIN_NETWORK_TABLE( CCSSMG, DT_WeaponSMG )
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CCSSMG )
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( cs_weapon_smg, CCSSMG );
PRECACHE_WEAPON_REGISTER( cs_weapon_smg );

// Server specific.
#ifndef CLIENT_DLL
BEGIN_DATADESC( CCSSMG )
END_DATADESC()
#endif

//=============================================================================
//
// Weapon SMG functions.
//