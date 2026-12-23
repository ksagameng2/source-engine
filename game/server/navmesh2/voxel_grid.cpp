//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// A compact, uniform grid representation of a voxelized volume of 
// space (1 bit per voxel).
//
//===============================================================================

#include "cbase.h"

#include "voxel_grid.h"

//////////////////////////////////////////////////////////////////////////
// Public Implementation
//////////////////////////////////////////////////////////////////////////

CVoxelGrid::CVoxelGrid( const IntVector3D &vStart, const IntVector3D &vLength, int nPrecision ) :
m_vStart( vStart ),
m_nPrecision( nPrecision ),
m_vBitCount( ( vLength + IntVector3D( nPrecision - 1 ) ) / nPrecision ),
m_vLength( m_vBitCount * nPrecision ),
m_nTotalBitCount( m_vBitCount.x * m_vBitCount.y * m_vBitCount.z )
{
	Assert( IsPowerOfTwo( nPrecision ) && nPrecision > 0 );
	Assert( vLength.StrictlyGreater( INT_VECTOR3_ORIGIN ) );

	Msg( "Created voxel grid. start = %d %d %d length = %d %d %d\n", vStart.x, vStart.y, vStart.z, vLength.x, vLength.y, vLength.z );

	m_pVoxelData = new uint32[m_nTotalBitCount / 32];
	Q_memset( m_pVoxelData, 0, m_nTotalBitCount / 8 );
}

void CVoxelGrid::ReadFromVoxelTree( CompactVoxelNode_t *pVoxelStream, int *pVoxelChildIndices, int nVoxelIndex, const IntVector3D &vStart, int nLength )
{
	Assert( IsPowerOfTwo( nLength ) && nLength > 0 );

	// Check if this node in the voxel stream is outside the bounds of the current CVoxelGrid
	if ( vStart.AnyGreaterOrEqual( m_vStart + m_vLength ) || m_vStart.AnyGreaterOrEqual( vStart + IntVector3D( nLength ) ) )
	{
		// no overlap, we're done!
		return;
	}

	if ( pVoxelStream[nVoxelIndex].m_VoxelData == 0 || nLength <= m_nPrecision )
	{
		// Found a solid leaf node or a node with resolution finer than the voxel grid,
		// set all of the corresponding bits to 1
		SetCube( vStart, nLength );
	}
	else
	{
		Assert( pVoxelChildIndices[nVoxelIndex] >= 0 );
		byte voxelData = pVoxelStream[nVoxelIndex].m_VoxelData;
		int nChildIndex = 0;
		for ( int i = 0; i < 8; ++ i )
		{
			if ( voxelData & ( 1 << i ) )
			{
				int nChildLength = nLength / 2;
				IntVector3D vOffset( ( i & 0x1 ) ? nChildLength : 0, ( i & 0x2 ) ? nChildLength : 0, ( i & 0x4 ) ? nChildLength : 0 );
				ReadFromVoxelTree( pVoxelStream, pVoxelChildIndices, pVoxelChildIndices[nVoxelIndex] + nChildIndex, vStart + vOffset, nChildLength );
				++ nChildIndex;
			}
		}
	}
}

void CVoxelGrid::RenderVoxelGrid() const
{
	extern ConVar voxel_render_time;
	float flVoxelRenderTime = voxel_render_time.GetFloat();

	IntVector3D vPosition;
	for ( vPosition.z = m_vStart.z; vPosition.z < m_vStart.z + m_vLength.z; vPosition.z += m_nPrecision )
	{
		for ( vPosition.y = m_vStart.y; vPosition.y < m_vStart.y + m_vLength.y; vPosition.y += m_nPrecision )
		{
			for ( vPosition.x = m_vStart.x; vPosition.x < m_vStart.x + m_vLength.x; vPosition.x += m_nPrecision )
			{
				if ( IsPointSolid( vPosition ) )
				{
					Vector vMin( vPosition.x, vPosition.y, vPosition.z );
					Vector vMax( vPosition.x + m_nPrecision, vPosition.y + m_nPrecision, vPosition.z + m_nPrecision );
					debugoverlay->AddBoxOverlay( Vector( 0, 0, 0 ), vMin, vMax, QAngle( 0, 0, 0 ), 128, 128, 192, 16, flVoxelRenderTime );
				}
			}
		}
	}	
}

void CVoxelGrid::TraceAxialRay( const IntVector3D &vStart, VoxelDirection_t direction, int nLength, Trace_t *pTrace ) const
{
	Assert( nLength == TRACE_INFINITE || nLength >= 0 );

	pTrace->m_vHit = vStart;
	pTrace->m_bStartSolid = false;
	pTrace->m_bNoHit = false;
	pTrace->m_nBitIndex = GetBitIndexFromPosition( vStart );
	if ( pTrace->m_nBitIndex < 0 || pTrace->m_nBitIndex >= m_nTotalBitCount )
	{
		// Started out of bounds
		pTrace->m_bNoHit = true;
		return;
	}

	if ( TestBit( pTrace->m_nBitIndex ) )
	{
		pTrace->m_bStartSolid = true;
		return;
	}

	// Offset of the trace axis, in # of integers, from the start of a vector
	// (x = 0, y = 1, z = 2)
	int nOffset = 0;
	// Step to take along the trace axis (-1 or 1)
	int nStep;
	// Stride in bits to advance one unit in the appropriate direction
	int nBitStride;

	switch ( direction )
	{
	case VD_WEST:
		nBitStride = -1;
		nStep = -m_nPrecision;
		nOffset = 0;
		break;

	case VD_EAST:
		nBitStride = 1;
		nStep = m_nPrecision;
		nOffset = 0;
		break;

	case VD_SOUTH:
		nBitStride = -m_vBitCount.x;
		nStep = -m_nPrecision;
		nOffset = 1;
		break;

	case VD_NORTH:
		nBitStride = m_vBitCount.x;
		nStep = m_nPrecision;
		nOffset = 1;
		break;

	case VD_DOWN:
		nBitStride = -m_vBitCount.x * m_vBitCount.y;
		nStep = -m_nPrecision;
		nOffset = 2;
		break;

	case VD_UP:
		nBitStride = m_vBitCount.x * m_vBitCount.y;
		nStep = m_nPrecision;
		nOffset = 2;
		break;

	default:
		AssertMsg( 0, "Invalid trace direction specified in CVoxelGrid::TraceAxialRay." );
		return;
	}

	IntVector3D vMax = m_vStart + m_vLength;

	int *pVectorIterator = &pTrace->m_vHit.x + nOffset;
	int nMin, nMax;
	if ( nLength < 0 )
	{
		nMin = *( &m_vStart.x + nOffset );
		nMax = *( &vMax.x + nOffset );
	}
	else
	{
		nMin = MAX( *( &m_vStart.x + nOffset ), *pVectorIterator - nLength );
		nMax = MIN( *( &vMax.x + nOffset ), *pVectorIterator + nLength );
	}

	*pVectorIterator += nStep;
	pTrace->m_nBitIndex += nBitStride;

	while ( *pVectorIterator >= nMin && *pVectorIterator < nMax )
	{
		if ( TestBit( pTrace->m_nBitIndex ) )
		{
			// Hit a solid
			return;
		}

		*pVectorIterator += nStep;
		pTrace->m_nBitIndex += nBitStride;
	} 

	pTrace->m_bNoHit = true;
}

void CVoxelGrid::CopyFrom( const CVoxelGrid *pOtherGrid, const IntVector3D &vLowerCorner )
{
	Assert( vLowerCorner.StrictlyGreaterOrEqual( m_vStart ) );
	Assert( ( vLowerCorner + pOtherGrid->m_vLength ).StrictlyLessOrEqual( m_vStart + m_vLength ) );
	Assert( pOtherGrid->m_nPrecision == m_nPrecision );
	
	// Offset, in bits, of pOtherGrid in this grid
	IntVector3D vBitOffset = ( vLowerCorner - m_vStart ) / m_nPrecision;
	Assert( vBitOffset.StrictlyGreaterOrEqual( IntVector3D( 0, 0, 0 ) ) && ( vBitOffset + pOtherGrid->m_vBitCount ).StrictlyLessOrEqual( m_vBitCount ) );

	int nSrcBit = 0;
	for ( int nZBit = 0; nZBit < pOtherGrid->m_vBitCount.z; ++ nZBit )
	{
		int nDestBit = ( vBitOffset.z + nZBit ) * m_vBitCount.x * m_vBitCount.y + vBitOffset.y * m_vBitCount.x + vBitOffset.x;

		for ( int nYBit = 0; nYBit < pOtherGrid->m_vBitCount.y; ++ nYBit )
		{
			BitCopy_Fast( m_pVoxelData, nDestBit, pOtherGrid->m_pVoxelData, nSrcBit, pOtherGrid->m_vBitCount.x );
			nSrcBit += pOtherGrid->m_vBitCount.x;
			nDestBit += m_vBitCount.x;
		}
	}
}

void CVoxelGrid::SaveToBuffer( CUtlBuffer *pBuffer ) const
{
	pBuffer->PutInt( m_vStart.x );
	pBuffer->PutInt( m_vStart.y );
	pBuffer->PutInt( m_vStart.z );
	pBuffer->PutInt( m_vLength.x );
	pBuffer->PutInt( m_vLength.y );
	pBuffer->PutInt( m_vLength.z );
	pBuffer->PutInt( m_nPrecision );

	pBuffer->Put( m_pVoxelData, m_nTotalBitCount / 8 );
}

// static load function
void CVoxelGrid::LoadFromBuffer( CUtlBuffer *pBuffer, CVoxelGrid **ppGrid )
{
	IntVector3D vStart, vLength;
	vStart.x = pBuffer->GetInt();
	vStart.y = pBuffer->GetInt();
	vStart.z = pBuffer->GetInt();
	vLength.x = pBuffer->GetInt();
	vLength.y = pBuffer->GetInt();
	vLength.z = pBuffer->GetInt();
	int nPrecision = pBuffer->GetInt();
	*ppGrid = new CVoxelGrid( vStart, vLength, nPrecision );
	pBuffer->Get( ( *ppGrid )->GetRawData(), ( *ppGrid )->GetTotalBitCount() / 8 );
}

void BitCopy_Fast( uint32 *pDest, int nDestBitIndex, const uint32 *pSrc, int nSrcBitIndex, int nBitCount )
{
	uint32 *pCurrentDest = pDest + nDestBitIndex / 32;
	int nCurrentDestBit = nDestBitIndex % 32;
	const uint32 *pCurrentSrc = pSrc + nSrcBitIndex / 32;
	int nCurrentSrcBit = nSrcBitIndex % 32;

	int nBitsLeft = nBitCount;
	while ( nBitsLeft > 0 )
	{
		int nBitsToCopy;

		// Copy as many bits as possible in a single operation

		Assert( nCurrentDestBit >= 0 && nCurrentDestBit < 32 && nCurrentSrcBit >= 0 && nCurrentSrcBit < 32 );

		if ( nCurrentDestBit > nCurrentSrcBit )
		{
			// Copy as many bits to the dest UINT32 as possible
			nBitsToCopy = MIN( 32 - nCurrentDestBit, nBitsLeft );
			uint32 nDestBitMask = ( ( 1 << nBitsToCopy ) - 1 ) << nCurrentDestBit;
			uint32 nSrcBitMask = ( ( 1 << nBitsToCopy ) - 1 ) << nCurrentSrcBit;
			int nSrcLeftShift = nCurrentDestBit - nCurrentSrcBit; // must be positive
			
			if ( *pCurrentSrc != 0 )
			{
				int i=0;
				++ i;
			}

			*pCurrentDest = ( *pCurrentDest & ( ~nDestBitMask ) ) | ( ( *pCurrentSrc & nSrcBitMask ) << nSrcLeftShift );
			++ pCurrentDest;
			nCurrentDestBit = 0;
			nCurrentSrcBit = nCurrentSrcBit + nBitsToCopy;
		}
		else
		{
			// Copy as many bits from src UINT32 as possible
			nBitsToCopy = MIN( 32 - nCurrentSrcBit, nBitsLeft );
			if ( nBitsToCopy == 32 )
			{
				*pCurrentDest = *pCurrentSrc;
				++ pCurrentDest;
				++ pCurrentSrc;
			}
			else
			{
				uint32 nDestBitMask = ( ( 1 << nBitsToCopy ) - 1 ) << nCurrentDestBit;
				uint32 nSrcBitMask = ( ( 1 << nBitsToCopy ) - 1 ) << nCurrentSrcBit;
				int nSrcRightShift = nCurrentSrcBit - nCurrentDestBit; // must be positive or 0

				if ( *pCurrentSrc != 0 )
				{
					int i=0;
					++ i;
				}

				*pCurrentDest = ( *pCurrentDest & ( ~nDestBitMask ) ) | ( ( *pCurrentSrc & nSrcBitMask ) >> nSrcRightShift );
				++ pCurrentSrc;
				nCurrentSrcBit = 0;
				nCurrentDestBit = nCurrentDestBit + nBitsToCopy;
				if ( nCurrentDestBit == 32 )
				{
					++ pCurrentDest;
					nCurrentDestBit = 0;
				}
			}
		}

		nBitsLeft -= nBitsToCopy;
	}
}

void BitCopy_Slow( uint32 *pDest, int nDestBitIndex, const uint32 *pSrc, int nSrcBitIndex, int nBitCount )
{
	for ( int i = 0; i < nBitCount; ++ i )
	{
		int nCurrentDestBit = i + nDestBitIndex;
		int nCurrentSrcBit = i + nSrcBitIndex;
		
		int nDestBitMask = 1 << ( nCurrentDestBit % 32 );
		int nSrcBitMask = 1 << ( nCurrentSrcBit % 32 );
		
		if ( pSrc[nCurrentSrcBit / 32] & nSrcBitMask )
		{
			pDest[nCurrentDestBit / 32] = pDest[nCurrentDestBit / 32] | nDestBitMask;
		}
		else
		{
			pDest[nCurrentDestBit / 32] = pDest[nCurrentDestBit / 32] & ( ~nDestBitMask );
		}
	}
}

//////////////////////////////////////////////////////////////////////////
// Private Implementation
//////////////////////////////////////////////////////////////////////////

void CVoxelGrid::SetCube( const IntVector3D &vCubeStart, int nLength )
{
	Assert( ( vCubeStart - m_vStart ) % m_nPrecision == INT_VECTOR3_ORIGIN );

	IntVector3D vBitStart = Max( INT_VECTOR3_ORIGIN, ( vCubeStart - m_vStart ) / m_nPrecision );
	IntVector3D vBitEnd = Min( m_vBitCount, ( vCubeStart + IntVector3D( nLength ) - m_vStart ) / m_nPrecision );

	for ( int z = vBitStart.z; z < vBitEnd.z; ++ z )
	{
		for ( int y = vBitStart.y; y < vBitEnd.y; ++ y )
		{
			SetSpan( z * ( m_vBitCount.x * m_vBitCount.y ) + y * ( m_vBitCount.x ) + vBitStart.x, vBitEnd.x - vBitStart.x );
		}
	}
}

void CVoxelGrid::SetSpan( int nStartBit, int nBitCount )
{
	Assert( nStartBit < m_nTotalBitCount && ( nStartBit + nBitCount ) <= m_nTotalBitCount );
	int nFirstUint32 = nStartBit / 32;
	int nLastUint32 = ( nStartBit + nBitCount ) / 32;

	// First uint32 mask: 1's complement of the mask computed by setting the first N bits
	int nFirstMask = ~( ( 1 << ( nStartBit % 32 ) ) - 1 );
	// Last uint32 mask: set the first N bits of the last mask
	int nEndBit = ( nStartBit + nBitCount ) % 32;
	int nLastMask = ( 1 << nEndBit ) - 1;

	if ( nFirstUint32 == nLastUint32 )
	{
		m_pVoxelData[nFirstUint32] |= ( nFirstMask & nLastMask );
	}
	else
	{
		m_pVoxelData[nFirstUint32] |= nFirstMask;
		m_pVoxelData[nLastUint32] |= nLastMask;

		// Fill everything but the first and last bits
		int nFillCount = MAX( 0, nLastUint32 - nFirstUint32 - 1 );
		Q_memset( m_pVoxelData + nFirstUint32 + 1, 0xFFFFFFFF, nFillCount );
	}	
}
