//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Attaches to a fizzling entity to simulate the physical and graphical
//			effects.
//=============================================================================//

#include "cbase.h"
#include "movevars_shared.h"
#include "c_fizzler_effects.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( C_FizzlerEffects, DT_FizzlerEffects, FizzlerEffects )
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( env_fizzler_effects, C_FizzlerEffects );
