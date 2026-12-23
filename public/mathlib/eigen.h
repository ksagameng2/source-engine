//========= Copyright c 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: anything remotely related to eigen-[problem,solver,value,vector, whatever] goes here
//
// $NoKeywords: $
//=============================================================================//

#ifndef EIGEN_H
#define EIGEN_H

#include "tier0/dbg.h"
#include "mathlib/mathlib.h"
extern Quaternion Diagonalizer( const matrix3x4_t &A, Vector &d );


#endif