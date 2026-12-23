//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Routines used for various prodcedural bones but meant to be called from
// datamodel or maya as well
//
// In a separate source file so linking bonesetup.lib doesn't get more than
// needed
//
//===============================================================================


// Valve includes
#include "mathlib/mathlib.h"
#include "mathlib/vector.h"
#include "tier1/strtools.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
//
// Twist bones are bones which take a portion of the rotation around a specified
// axis.
//
// The axis is defined as the vector between a parent and child bone
// The twist bones must also be children of the parent
//
// + parent
// | 
// +--+ twist 0.25
// |
// +--+ twist 0.5
// |
// +--+ twist 0.75
// |
// +--+ child
//
// If inverse is false each twist takes a portion of the child rotation around
// the specified axis
//
// If inverse is true each twist takes a portion of the parent rotation around
// the specified axis from a specified reference orientation
//
// All specified matrices & Quaternions are local to the bone, they are not
// worldToBone transformations
//
// pqTwists, pflWeights, pqTwistBinds are all pointers to arrays which must be
// at least nCount in size
// 
// This code is called directly from:
//   maya, datamodel & CalcProceduralBone/DoTwistBones
//-----------------------------------------------------------------------------
void ComputeTwistBones(
	Quaternion *pqTwists,
	int nCount,
	bool bInverse,
	const Vector &vUp,
	const Quaternion &qParent,
	const matrix3x4_t &mChild,
	const Quaternion &qBaseInv,
	const float *pflWeights,
	const Quaternion *pqTwistBinds )
{
	const float flEps = FLT_EPSILON * 10.0f;
	const float flEpsSq = flEps * flEps;

	Vector vUpRotate;
	Vector vLocalTranslation;
	Vector vRotatedTranslation;
	Quaternion qTmp0;
	Quaternion qTmp1;

	{
		Quaternion qChild;
		MatrixAngles( mChild, qChild, vLocalTranslation );

		// Check for 0 length translation - perhaps use Vector::IsZero?
		if ( vLocalTranslation.LengthSqr() < flEpsSq )
		{
			// No translation, can't compute rotation axis, do nothing
			V_memcpy( pqTwists, pqTwistBinds, nCount * sizeof( Quaternion ) );
			return;
		}

		VectorNormalize( vLocalTranslation );

		if ( bInverse )
		{
			QuaternionMult( qBaseInv, qParent, qTmp0 );
			VectorRotate( vUp, qTmp0, vUpRotate );
			VectorCopy( vLocalTranslation, vRotatedTranslation );
		}
		else
		{
			QuaternionMult( qBaseInv, qChild, qTmp0 );
			VectorRotate( vUp, qTmp0, vUpRotate );
			VectorRotate( vLocalTranslation, qBaseInv, vRotatedTranslation );
		}
	}

	// If the specified up axis and the rotated translation vector are parallel then quit
	if ( 1.0f - FloatMakePositive( DotProduct( vRotatedTranslation, vUp ) ) < flEps )
	{
		V_memcpy( pqTwists, pqTwistBinds, nCount * sizeof( Quaternion ) );
		return;
	}

	// If the rotated up axis and the rotated translation vector are parallel then quit
	if ( 1.0f - FloatMakePositive( DotProduct( vRotatedTranslation, vUpRotate ) ) < flEps )
	{
		V_memcpy( pqTwists, pqTwistBinds, nCount * sizeof( Quaternion ) );
		return;
	}

	// Project Up (V) & Rotated Up (V) into the plane defined by the
	// rotated up vector (N)
	//
	// U = V - ( V dot N ) N;
	//
	// U is V projected into plane with normal N

	Vector vTmp0;
	
	vTmp0 = vRotatedTranslation;
	Vector vUpProject;
	vTmp0 *= DotProduct( vUp, vRotatedTranslation );
	VectorSubtract( vUp, vTmp0, vUpProject );
	VectorNormalize( vUpProject );

	vTmp0 = vRotatedTranslation;
	Vector vUpRotateProject;
	vTmp0 *= DotProduct( vUpRotate, vRotatedTranslation );
	VectorSubtract( vUpRotate, vTmp0, vUpRotateProject );
	VectorNormalize( vUpRotateProject );

	if ( VectorsAreEqual( vUpProject, vUpRotateProject, 0.001 ) )
	{
		V_memcpy( pqTwists, pqTwistBinds, nCount * sizeof( Quaternion ) );
	}
	else
	{
		CrossProduct( vUpProject, vUpRotateProject, vTmp0 );
		VectorNormalize( vTmp0 );
		const float flDot = DotProduct( vUpProject, vUpRotateProject );
		const float flAngle = DotProduct( vTmp0, vRotatedTranslation ) < 0.0f ? -acos( flDot ) : acos( flDot );

		AxisAngleQuaternion( vLocalTranslation, RAD2DEG( flAngle ), qTmp0 );

		if ( bInverse )
		{
			for ( int i = 0; i < nCount; ++i )
			{
				QuaternionScale( qTmp0, pflWeights[i] - 1.0f, qTmp1 );
				QuaternionMult( qTmp1, pqTwistBinds[i], pqTwists[i] );
			}
		}
		else
		{
			for ( int i = 0; i < nCount; ++i )
			{
				QuaternionScale( qTmp0, pflWeights[i], qTmp1 );
				QuaternionMult( qTmp1, pqTwistBinds[i], pqTwists[i] );
			}
		}
	}
}