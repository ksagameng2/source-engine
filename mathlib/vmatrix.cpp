//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//

#if !defined(_STATIC_LINKED) || defined(_SHARED_LIB)

#include "basetypes.h"
#include "mathlib/vmatrix.h"
#include "mathlib/mathlib.h"
#include <string.h>
#include "mathlib/vector4d.h"
#include "tier0/dbg.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#pragma warning (disable : 4700) // local variable 'x' used without having been initialized

// ------------------------------------------------------------------------------------------- //
// Helper functions.
// ------------------------------------------------------------------------------------------- //


#endif // !_STATIC_LINKED || _SHARED_LIB


VMatrix	SetupMatrixAxisToAxisRot(const Vector &vFromAxis, const Vector &vToAxis)
{
	Assert( vFromAxis.LengthSqr() == 1 ); // these axes
	Assert( vToAxis.LengthSqr() == 1 ); // must be normal.

	vec_t s, c, t; // sin(theta), cos(theta), 1-cos
	vec_t tx, ty, tz;
	vec_t sx, sy, sz;

	Vector vAxis = vFromAxis.Cross(vToAxis);

	s = vAxis.Length();
	c = vFromAxis.Dot(vToAxis);
	t = 1.0f - c;

	if ( s > 0 )
	{
		vAxis *= 1.0/s;

		tx = t * vAxis.x;	ty = t * vAxis.y;	tz = t * vAxis.z;
		sx = s * vAxis.x;	sy = s * vAxis.y;	sz = s * vAxis.z;

		return VMatrix(
			tx*vAxis.x + c,  tx*vAxis.y - sz, tx*vAxis.z + sy, 0.0f,
			tx*vAxis.y + sz, ty*vAxis.y + c,  ty*vAxis.z - sx, 0.0f,
			tx*vAxis.z - sy, ty*vAxis.z + sx, tz*vAxis.z + c,  0.0f,
			0.0f, 0.0f, 0.0f, 1.0f);
	}
	else
	{
		return SetupMatrixIdentity();
	}	
}
