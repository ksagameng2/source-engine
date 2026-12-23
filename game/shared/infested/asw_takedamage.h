//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef ASW_TAKEDAMAGE_H
#define ASW_TAKEDAMAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "takedamageinfo.h"

//-----------------------------------------------------------------------------
// Purpose: Utility functions for physics damage force calculation 
//-----------------------------------------------------------------------------
void ASWCalculateMarineMeleeDamageForce( CTakeDamageInfo *info, CASW_Marine *pMarine, const Vector &vecMeleeDir, trace_t *tr );

//-----------------------------------------------------------------------------
// Purpose: Utility functions for damage calculation 
//-----------------------------------------------------------------------------
void ASWCalculateMarineMeleeDamage( CTakeDamageInfo *info, CASW_Marine *pMarine );

#endif // ASW_TAKEDAMAGE_H
