//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Attaches to a fizzling entity to simulate the physical and graphical
//			effects.
//=============================================================================//

#ifndef C_FIZZLER_EFFECTS_H
#define C_FIZZLER_EFFECTS_H

#include "cbase.h"

class C_FizzlerEffects : public C_BaseEntity//, public IMotionEvent
{
public:
	DECLARE_CLASS( C_FizzlerEffects, C_BaseEntity );
	DECLARE_CLIENTCLASS();
};

#endif // ifndef C_FIZZLER_EFFECTS_H
