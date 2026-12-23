//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Common definitions for voxel code.
//
//===============================================================================

#ifndef VOXEL_COMMON_H
#define VOXEL_COMMON_H

#if defined( COMPILER_MSVC )
#pragma once
#endif

#include "mathlib/intvector3d.h"

DECLARE_LOGGING_CHANNEL( LOG_VOXELIZER );

// A note on precision: given our current world sizes, floating point values can exactly hold and perform binary arithmetic (multiply/divide by 2) on integers,
// so we don't need this epsilon yet.  But in case world sizes increase, this value may need to be tuned.
const float VOXEL_EPSILON = 0.0f;

//-----------------------------------------------------------------------------
// The 6 cardinal directions in 3D space.
//-----------------------------------------------------------------------------
enum VoxelDirection_t
{
	// Keep directions paired such that ( direction ^ 1 ) is always the opposite of ( direction )
	// Ensure that the directions are always in the range [0,6)
	VD_EAST = 0, // +x
	VD_WEST = 1, // -x
	VD_NORTH = 2, // +y
	VD_SOUTH = 3, // -y
	VD_UP = 4, // +z
	VD_DOWN = 5, // -z

	VD_FIRST = 0,
	VD_LAST = 6,
	VD_INVALID = -1,
};

//-----------------------------------------------------------------------------
// A clockwise ordering of directions that lie along the plane perpendicular 
// to a given direction, when looking *from* that direction.
// i.e. when looking from above (VD_UP), a valid clockwise ordering of 
// directions would be North, East, South, West
//-----------------------------------------------------------------------------
static const VoxelDirection_t PLANAR_NEIGHBOR_DIRECTIONS[6][4] = 
{
	{ VD_UP, VD_NORTH, VD_DOWN, VD_SOUTH }, // VD_EAST
	{ VD_UP, VD_SOUTH, VD_DOWN, VD_NORTH }, // VD_WEST
	{ VD_UP, VD_WEST, VD_DOWN, VD_EAST }, // VD_NORTH
	{ VD_UP, VD_EAST, VD_DOWN, VD_WEST }, // VD_SOUTH
	{ VD_NORTH, VD_EAST, VD_SOUTH, VD_WEST }, // VD_UP
	{ VD_NORTH, VD_WEST, VD_SOUTH, VD_EAST }, // VD_DOWN
};

//-----------------------------------------------------------------------------
// Right-hand coordinate system cross products.  
// Parallel vectors produce VD_INVALID for their cross product.
//-----------------------------------------------------------------------------
static const VoxelDirection_t CROSS_PRODUCT_DIRECTIONS[6][6] =
{
	{ VD_INVALID, VD_INVALID, VD_UP, VD_DOWN, VD_SOUTH, VD_NORTH }, // VD_EAST
	{ VD_INVALID, VD_INVALID, VD_DOWN, VD_UP, VD_NORTH, VD_SOUTH }, // VD_WEST
	{ VD_DOWN, VD_UP, VD_INVALID, VD_INVALID, VD_EAST, VD_WEST }, // VD_NORTH
	{ VD_UP, VD_DOWN, VD_INVALID, VD_INVALID, VD_WEST, VD_EAST }, // VD_SOUTH
	{ VD_NORTH, VD_SOUTH, VD_WEST, VD_EAST, VD_INVALID, VD_INVALID }, // VD_UP
	{ VD_SOUTH, VD_NORTH, VD_EAST, VD_WEST, VD_INVALID, VD_INVALID }, // VD_DOWN
};

//-----------------------------------------------------------------------------
// Normal vectors for each direction.
//-----------------------------------------------------------------------------
static const IntVector3D DIRECTION_VECTORS[6] = 
{
	IntVector3D( 1, 0, 0 ), // VD_EAST
	IntVector3D( -1, 0, 0 ), // VD_WEST
	IntVector3D( 0, 1, 0 ), // VD_NORTH
	IntVector3D( 0, -1, 0 ), // VD_SOUTH
	IntVector3D( 0, 0, 1 ), // VD_UP
	IntVector3D( 0, 0, -1 ), // VD_DOWN
};

//-----------------------------------------------------------------------------
// Returns the index of the axis (x = 0, y = 1, z = 2) for a given direction
//-----------------------------------------------------------------------------
inline int GetAxisIndex( VoxelDirection_t direction )
{
	return direction / 2;	
}

//-----------------------------------------------------------------------------
inline int GetAxisScale( VoxelDirection_t direction )
{
	// returns 1 or -1 depending on the low bit
	return ( direction & 1 ) * -2 + 1;
}

//-----------------------------------------------------------------------------
// Returns the opposite direction.
// Assumes that directions are listed sequentially in pairs.
//-----------------------------------------------------------------------------
inline VoxelDirection_t GetOppositeDirection( VoxelDirection_t direction )
{
	return ( VoxelDirection_t )( direction ^ 1 );
}

//-----------------------------------------------------------------------------
// Returns the postiive-facing direction along the given axis.
// Assumes that directions are listed sequentially in pairs, positive first.
//-----------------------------------------------------------------------------
inline VoxelDirection_t GetPositiveDirection( VoxelDirection_t direction )
{
	return ( VoxelDirection_t )( direction & ~1 );
}

//-----------------------------------------------------------------------------
// Returns the negative-facing direction along the given axis.
// Assumes that directions are listed sequentially in pairs, positive first.
//-----------------------------------------------------------------------------
inline VoxelDirection_t GetNegativeDirection( VoxelDirection_t direction )
{
	return ( VoxelDirection_t )( direction | 1 );
}

//-----------------------------------------------------------------------------
// Gets a normal vector pointing in the specified direction.
//-----------------------------------------------------------------------------
inline IntVector3D GetDirectionVector( VoxelDirection_t direction )
{
	Assert( ( int )direction >= VD_FIRST && ( int )direction < VD_LAST );
	return DIRECTION_VECTORS[direction];
}

//-----------------------------------------------------------------------------
// Gets one of the 4 directions orthogonal to the specified direction.
// The directions are in clockwise order when iterating from i = 0 to 3.
//-----------------------------------------------------------------------------
inline VoxelDirection_t GetPlanarNeighborDirection( VoxelDirection_t facingFromDirection, int i )
{
	Assert( i >= 0 && i < 4 && ( int )facingFromDirection >= VD_FIRST && ( int )facingFromDirection < VD_LAST );
	return PLANAR_NEIGHBOR_DIRECTIONS[facingFromDirection][i];
}

//-----------------------------------------------------------------------------
// Gets one of the 4 normal vectors orthogonal to the specified direction.
// The directions are in clockwise order when iterating from i = 0 to 3.
//-----------------------------------------------------------------------------
inline IntVector3D GetPlanarNeighborDirectionVector( VoxelDirection_t direction, int i )
{
	return GetDirectionVector( GetPlanarNeighborDirection( direction, i ) );
}

//-----------------------------------------------------------------------------
// Gets a direction which is equivalent to the right-hand coordinate cross
// product of dirA x dirB
//-----------------------------------------------------------------------------
inline VoxelDirection_t GetCrossProductDirection( VoxelDirection_t dirA, VoxelDirection_t dirB )
{
	Assert( ( int )dirA >= VD_FIRST && ( int )dirA < VD_LAST );
	Assert( ( int )dirB >= VD_FIRST && ( int )dirB < VD_LAST );
	return CROSS_PRODUCT_DIRECTIONS[dirA][dirB];
}

//-----------------------------------------------------------------------------
// A compact, 1 byte representation of a voxel node's connectivity.
//-----------------------------------------------------------------------------
struct CompactVoxelNode_t
{
	bool IsSolid() { return m_VoxelData == 0; }
	bool HasChild( int x, int y, int z ) { return ( m_VoxelData & ( 1 << GetChildMask( x, y, z ) ) ) != 0; }
	int GetChildMask( int x, int y, int z ) { return ( x & 0x1 ) | ( ( y & 0x1 ) << 1 ) | ( ( z & 0x1 ) << 2 ); }

	// 8 bits, where each bit indicates the presence of a child in the corresponding octant.
	// The specific octant referenced by the Nth bit is given by decomposing N into a 3-bit binary value (ZYX), where 
	// X, Y, and Z are either 0 or 1 indicating low or high.
	// Thus, the min X/Y/Z octant is bit 0 (000b), the max XYZ octant is bit 7 (111b), the max X, min Y, max Z octant is bit 5 (101b), etc.
	//
	// If all bits are 0, then this node is completely solid and has no children.
	// If any bits are non-zero, then 0s indicate empty space and 1s indicate at least partially filled space.
	// Note: if this whole node is empty space, then it has no reason to exist (its parent should have a 0 in its place and no child entry).
	//
	// Storage for child nodes is not implied by this structure; a voxel tree can be stored either compacted (where each node is followed by N
	// child nodes, where N is the number of non-zero bits in m_VoxelData) or expanded (where each non-zero node is followed by 8 children, and
	// all children corresponding to zero'ed bits are ignored).  Furthermore, a parallel list of indices can be maintained so that, for the Nth 
	// voxel node in a linear array, the Nth index corresponds to the start of its child array.
	//
	// @TODO: do we need the expanded form at all, or should we just use the compacted form?
	byte m_VoxelData;
};


typedef int SurfelAreaHandle_t;

static const SurfelAreaHandle_t INVALID_SURFEL_AREA_HANDLE = -1;

//-----------------------------------------------------------------------------
// A surface element (the face of a voxel).
// References a voxel from a voxel grid by bit index and one of 6 faces.
// Position of the voxel is the lower corner (min X, min Y, min Z) of the 
// voxel, not the center.
//-----------------------------------------------------------------------------
struct Surfel_t
{
	Surfel_t() { *( int *)this = -1; }
	Surfel_t( int nCombinedValue ) { *( int *)this = nCombinedValue; }
	Surfel_t( int nVoxelBitIndex, VoxelDirection_t faceDirection ) : m_nVoxelBitIndex( nVoxelBitIndex ), m_FaceDirection( faceDirection ) { }

	VoxelDirection_t GetDirection() const { return ( VoxelDirection_t )m_FaceDirection; }
	int AsInteger() const { return *( const int * )this; }
	bool IsValid() const { return AsInteger() != -1; }
	bool operator==( const Surfel_t &other ) { return AsInteger() == other.AsInteger(); }

	int m_nVoxelBitIndex : 29;
	unsigned int m_FaceDirection : 3; // VoxelDirection_t
};

//-----------------------------------------------------------------------------
// A specific edge of a surfel (surface element).  On a given voxel,
// there are two distinct SurfelEdge_t which refer to the same physical edge.
// In space, there are 8 distinct SurfelEdge_t which refer to the same
// physical edge.
//-----------------------------------------------------------------------------
struct SurfelEdge_t
{
	SurfelEdge_t() : m_EdgeDirection( VD_INVALID ) { }
	SurfelEdge_t( Surfel_t surfel, VoxelDirection_t edgeDirection ) : 
		m_Surfel( surfel ), 
		m_EdgeDirection( edgeDirection )
	{
	}

	Surfel_t m_Surfel;
	VoxelDirection_t m_EdgeDirection; // must be one of the 4 directions perpendicular to m_Surfel.GetDirection()

	bool operator==( const SurfelEdge_t &other ) { return m_Surfel.AsInteger() == other.m_Surfel.AsInteger() && m_EdgeDirection == other.m_EdgeDirection; }
};

#endif // VOXEL_COMMON_H