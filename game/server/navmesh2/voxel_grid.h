//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// A compact, uniform grid representation of a voxelized volume of 
// space (1 bit per voxel).
//
//===============================================================================

#ifndef VOXEL_GRID_H
#define VOXEL_GRID_H

#if defined( COMPILER_MSVC )
#pragma once
#endif

#include "mathlib/intvector3d.h"
#include "voxel_common.h"

struct CompactVoxelNode_t;

static const int INVALID_VOXEL_BIT_INDEX = -1;

//-----------------------------------------------------------------------------
// A simple 3D grid of bits where 1 represents occupied space and 0
// represents unoccupied space.
// Size in bytes is approximately equal to # cells X * Y * Z / 8.
// Given a lower corner component V and a cube length L, a single voxel 
// represents the cubic span of space from [V, V+L) in each dimension.
// Alternately stated, the position for a given bit index refers to its 
// lower corner.
//-----------------------------------------------------------------------------
class CVoxelGrid
{
public:
	CVoxelGrid( const IntVector3D &vStart, const IntVector3D &vLength, int nPrecision );

	int GetGridPrecision() const { return m_nPrecision; }
	uint32 *GetRawData() { return m_pVoxelData; }
	int GetTotalBitCount() { return m_nTotalBitCount; }

	IntVector3D GetLowerCorner() const { return m_vStart; }

	void ReadFromVoxelTree( CompactVoxelNode_t *pVoxelStream, int *pVoxelChildIndices, int nVoxelIndex, const IntVector3D &vStart, int nLength );

	void RenderVoxelGrid() const;

	struct Trace_t
	{
		// X, Y, Z position of the trace destination (out-of-bounds if m_bNoHit == true)
		IntVector3D m_vHit;
		// Bit index of the trace destination (only valid if m_bNoHit == false)
		int m_nBitIndex;
		// True if the ray started in a solid point (if so, m_vHit == vStart),
		// false otherwise
		bool m_bStartSolid;
		// True if the ray did not hit anything before the edge of the world (if so, m_vHit is the out-of-bounds position)
		bool m_bNoHit;
	};

	static const int TRACE_INFINITE = -1;

	// Traces a ray along an axial direction for a given length.
	// If length is TRACE_INFINITE, the function traces to the edge of the world; otherwise, the function stops tracing at the specified length (inclusive)
	void TraceAxialRay( const IntVector3D &vStart, VoxelDirection_t direction, int nLength, Trace_t *pTrace ) const;

	bool IsPointSolid( const IntVector3D &vPosition ) const
	{
		return TestBit( GetBitIndexFromPosition( vPosition ) );
	}

	bool IsPointInBounds( const IntVector3D &vPosition ) const
	{
		return vPosition.StrictlyGreaterOrEqual( m_vStart ) && vPosition.StrictlyLess( m_vStart + m_vLength );
	}

	int GetBitIndexFromPosition( const IntVector3D &vPosition ) const
	{
		IntVector3D vBit = ( vPosition - m_vStart ) / m_nPrecision;
		Assert( vBit.StrictlyGreaterOrEqual( INT_VECTOR3_ORIGIN ) && vBit.StrictlyLess( m_vBitCount ) );
		return vBit.z * ( m_vBitCount.x * m_vBitCount.y ) + vBit.y * ( m_vBitCount.x ) + vBit.x;
	}

	IntVector3D GetPositionFromBitIndex( int nBitIndex ) const
	{
		Assert( nBitIndex >= 0 && nBitIndex < m_nTotalBitCount );
		IntVector3D ret;
		ret.z = nBitIndex / ( m_vBitCount.x * m_vBitCount.y );
		ret.y = ( nBitIndex / m_vBitCount.x ) % m_vBitCount.y;
		ret.x = nBitIndex % m_vBitCount.x;
		return ret * IntVector3D( m_nPrecision ) + m_vStart;
	}

	int GetNeighborBitIndex( int nBitIndex, VoxelDirection_t direction ) const
	{
		Assert( nBitIndex >= 0 && nBitIndex < m_nTotalBitCount );
		
		int nNeighborBitIndex = nBitIndex;
		// Add appropriate offset and check for coordinate wrap-around
		switch ( direction )
		{ 
		case VD_EAST:
			++ nNeighborBitIndex;
			if ( nNeighborBitIndex % m_vBitCount.x == 0 ) return -1;
			break;
		case VD_WEST:
			if ( nNeighborBitIndex % m_vBitCount.x == 0 ) return -1;
			-- nNeighborBitIndex;
			break;
		case VD_NORTH:
			nNeighborBitIndex += m_vBitCount.x;
			if ( ( nNeighborBitIndex / m_vBitCount.x ) % m_vBitCount.y == 0 ) return -1;
			break;
		case VD_SOUTH:
			if ( ( nNeighborBitIndex / m_vBitCount.x ) % m_vBitCount.y == 0 ) return -1;
			nNeighborBitIndex -= m_vBitCount.x;
			break;
		case VD_UP:
			nNeighborBitIndex += m_vBitCount.x * m_vBitCount.y;
			if ( nNeighborBitIndex >= m_nTotalBitCount ) return -1;
			break;
		case VD_DOWN:
			nNeighborBitIndex -= m_vBitCount.x * m_vBitCount.y;
			if ( nNeighborBitIndex < 0 ) return -1;
			break;
		}
		return nNeighborBitIndex;
	}

	bool TestBit( int nBitIndex ) const
	{
		Assert( nBitIndex >= 0 && nBitIndex < m_nTotalBitCount );
		return ( m_pVoxelData[nBitIndex / 32] & ( 1 << ( nBitIndex % 32 ) ) ) != 0;
	}

	// Copies a voxel grid (pOtherGrid) into a strictly larger, super-set voxel grid (this).
	// The lower corner of pOtherGrid is offset by vMin.
	void CopyFrom( const CVoxelGrid *pOtherGrid, const IntVector3D &vLowerCorner );

	void SaveToBuffer( CUtlBuffer *pBuffer ) const;

	static void LoadFromBuffer( CUtlBuffer *pBuffer, CVoxelGrid **ppGrid );
	
private:
	void SetCube( const IntVector3D &vCubeStart, int nLength );
	void SetSpan( int nStartBit, int nBitCount );

	// Encoded as a bitfield of size: m_nBitCountX * m_nBitCountY * m_nBitCountZ / 32
	uint32 *m_pVoxelData;

	// Lower corner of the grid
	IntVector3D m_vStart;
	// Voxel cube length
	int m_nPrecision; 
	// # of bits along each dimension
	IntVector3D m_vBitCount;
	// Length of the grid along each dimension
	IntVector3D m_vLength;
	// Product of m_vBitCount's X, Y, and Z components
	int m_nTotalBitCount;
};

void BitCopy_Fast( uint32 *pDest, int nDestBitIndex, const uint32 *pSrc, int nSrcBitIndex, int nBitCount );
void BitCopy_Slow( uint32 *pDest, int nDestBitIndex, const uint32 *pSrc, int nSrcBitIndex, int nBitCount );

#endif // VOXEL_GRID_H