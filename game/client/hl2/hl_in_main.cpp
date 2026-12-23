//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: HL2 specific input handling
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "kbutton.h"
#include "input.h"
#if defined( PORTAL2 )
	#include "c_paint_input.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: HL Input interface
//-----------------------------------------------------------------------------
class CHLInput : public CInput
{
public:
};

#if defined( PORTAL2 )
static C_Paint_Input g_Input;
#else
static CHLInput g_Input;
#endif

// Expose this interface
IInput *input = ( IInput * )&g_Input;
