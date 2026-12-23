//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Class to voxelize and store a level in compact tree form.
//
//===============================================================================

#include "cbase.h"

#include "voxelizer.h"
#include "engine/IEngineTrace.h"
#include "util_shared.h" // for UTIL_Trace* functions
#include "worldsize.h"

ConVar voxelizer_iterations_per_frame( "voxelizer_iterations_per_frame", "20000", FCVAR_CHEAT, "Number of iterations to take per server tick; a higher number means faster generation but a less responsive engine." );
ConVar voxel_render_threshold( "voxel_render_threshold", "0.0", FCVAR_CHEAT, "When visualizing the voxel tree, don't show nodes with edge length less than this value." );
ConVar voxel_scale_factor( "voxel_scale_factor", "1.0", FCVAR_CHEAT, "When voxelizing the world, scale all boxes (relative to their center) by this amount." );

DEFINE_LOGGING_CHANNEL_NO_TAGS( LOG_VOXELIZER, "Voxelizer", 0, LS_MESSAGE, Color( 192, 255, 192, 255 ) );

// Given a voxel child index in the range [0,7) and the half-extent of the parent voxel, 
// returns the offset from the lower corner of the parent voxel to the lower corner of the
// child voxel.
static Vector GetChildOffset( const Vector &vHalfExtent, int nChildIndex );

//////////////////////////////////////////////////////////////////////////
// Public Implementation
//////////////////////////////////////////////////////////////////////////

CVoxelizer::CVoxelizer( const Vector &vMin, const Vector &vMax, float flMinVoxelSize ) :
m_vMinBounds( vMin ),
m_vMaxBounds( vMax ),
m_flMinVoxelSize( flMinVoxelSize ),
m_flApproximatePercentComplete( 0.0f )
{
	Assert( vMin.x <= vMax.x && vMin.y <= vMax.y && vMin.z <= vMax.z );
	
	int nMaxDiff = 0;
	for ( int i = 0; i < 3; ++ i )
	{
		m_vExpandedMinBounds[i] = floorf( vMin[i] + VOXEL_EPSILON );
		m_vExpandedMaxBounds[i] = ceilf( vMax[i] - VOXEL_EPSILON );
		int nDiff = ( int )( m_vExpandedMaxBounds[i] - m_vExpandedMinBounds[i] + VOXEL_EPSILON );
		if ( nDiff > nMaxDiff )
		{
			nMaxDiff = nDiff;
		}
		m_vExpandedMinBounds[i] = MAX( m_vExpandedMinBounds[i], MIN_COORD_FLOAT );
	}

	int nRoundedSize = SmallestPowerOfTwoGreaterOrEqual( nMaxDiff );
	for ( int i = 0; i < 3; ++ i )
	{
		m_vExpandedMaxBounds[i] = m_vExpandedMinBounds[i] + ( float ) nRoundedSize;
	}

	m_flEdgeLength = ( float )nRoundedSize;

	VoxelStackEntry_t stackEntry;
	stackEntry.m_nVoxelIndex = 0;
	stackEntry.m_nCurrentChild = -1;
	stackEntry.m_nCurrentChildEntry = 0;
	stackEntry.m_vMin = m_vExpandedMinBounds;
	stackEntry.m_vHalfExtent = ( m_vExpandedMaxBounds - m_vExpandedMinBounds ) / 2.0f;
	
	CompactVoxelNode_t rootVoxel;
	rootVoxel.m_VoxelData = TestChildrenAgainstWorld( m_vExpandedMinBounds, stackEntry.m_vHalfExtent );
	
	// The root node should have at least one non-empty child, otherwise we have an empty volume
	if ( rootVoxel.m_VoxelData != 0 )
	{
		m_Voxels.AddToTail( rootVoxel );
		m_VoxelChildIndices.AddToTail( m_Voxels.Count() );
		AddChildVoxels( rootVoxel, &stackEntry.m_nNumChildren, &stackEntry.m_nCurrentChild );
		m_CurrentVoxelStack.Push( stackEntry );
	}
}

void CVoxelizer::Update()
{
	int i;
	m_flApproximatePercentComplete = 0.0;
	float flFraction = 1.0f;
	for ( i = 0; i < m_CurrentVoxelStack.Count(); ++ i )
	{
		float flChildFraction = ( float )m_CurrentVoxelStack[i].m_nCurrentChildEntry / ( float )m_CurrentVoxelStack[i].m_nNumChildren;
		m_flApproximatePercentComplete += flChildFraction * flFraction;
		flFraction *= 1.0f / 8.0f;
	}
	
	i = 0;
	int nMaxIterations = voxelizer_iterations_per_frame.GetInt();
	while ( IsGenerating() && i < nMaxIterations )
	{
		ExecuteIteration();
		++ i;
	}
}

void CVoxelizer::PruneTree()
{
	int nNodesPruned = 0;
	PruneSubTree( 0, &nNodesPruned );
	Log_Msg( LOG_VOXELIZER, "Pruned %d nodes from voxel tree.\n", nNodesPruned );
}

void CVoxelizer::DebugRender() const
{
	RenderVoxelNode( 0, m_vExpandedMinBounds, m_vExpandedMaxBounds );
}

//////////////////////////////////////////////////////////////////////////
// Private Implementation
//////////////////////////////////////////////////////////////////////////

void CVoxelizer::AddChildVoxels( const CompactVoxelNode_t &voxelNode, int *pChildCount, int *pFirstChildIndex )
{
	*pChildCount = 0;
	*pFirstChildIndex = -1;
	for ( int i = 0; i < 8; ++ i )
	{
		if ( voxelNode.m_VoxelData & ( 1 << i ) )
		{
			if ( *pFirstChildIndex == -1 )
			{
				*pFirstChildIndex = i;
			}
			++ *pChildCount;
			m_VoxelChildIndices.AddToTail( UNASSIGNED_VOXEL_INDEX );
		}
	}
	m_Voxels.AddMultipleToTail( *pChildCount );
}

void CVoxelizer::ExecuteIteration()
{
	if ( m_CurrentVoxelStack.Count() == 0 )
	{
		// We're done
		return;
	}
	else
	{
		const VoxelStackEntry_t &parentVoxelEntry = m_CurrentVoxelStack.Top();

		Assert( parentVoxelEntry.m_nCurrentChildEntry < parentVoxelEntry.m_nNumChildren && parentVoxelEntry.m_nCurrentChildEntry >= 0 );
		int nChildVoxelIndex = m_VoxelChildIndices[parentVoxelEntry.m_nVoxelIndex] + parentVoxelEntry.m_nCurrentChildEntry;
		
		// The current child voxel we are operating on.
		CompactVoxelNode_t *pChildVoxel = &m_Voxels[nChildVoxelIndex];
		// The index of this child voxel's children (i.e. grand-children).
		int *pChildVoxelChildIndex = &m_VoxelChildIndices[nChildVoxelIndex];
		
		// This data was initialized to UNASSIGNED_VOXEL_INDEX by AddChildVoxels().
		Assert( *pChildVoxelChildIndex == UNASSIGNED_VOXEL_INDEX );

		Vector vChildMin = parentVoxelEntry.m_vMin + GetChildOffset( parentVoxelEntry.m_vHalfExtent, parentVoxelEntry.m_nCurrentChild );
		Vector vChildHalfExtent = parentVoxelEntry.m_vHalfExtent / 2.0f;
		
		if ( vChildHalfExtent.x * 2.0f <= m_flMinVoxelSize + VOXEL_EPSILON )
		{
			// Done subdividing, mark this child solid.
			pChildVoxel->m_VoxelData = 0;
			*pChildVoxelChildIndex = LEAF_VOXEL_INDEX;
			AdvanceToNextVoxel();
		}
		else
		{
			pChildVoxel->m_VoxelData = TestChildrenAgainstWorld( vChildMin, vChildHalfExtent );
			
			// If the box is all empty, we shouldn't have recursed to here in the first place.
			//Assert( pChildVoxel->m_VoxelData != 0 );
			if ( pChildVoxel->m_VoxelData == 0 )
			{
				// @TODO: HACK, most likely due to roundoff? 
				// Make it a solid leaf and give up.
				*pChildVoxelChildIndex = LEAF_VOXEL_INDEX;
				AdvanceToNextVoxel();
				return;
			}
			
			*pChildVoxelChildIndex = m_Voxels.Count();
			
			VoxelStackEntry_t stackEntry;
			stackEntry.m_nVoxelIndex = nChildVoxelIndex;
			stackEntry.m_nCurrentChildEntry = 0;
			stackEntry.m_vMin = vChildMin;
			stackEntry.m_vHalfExtent = vChildHalfExtent;

			// Depth-first recursion; add all of this node's children to the end of the voxel list.
			AddChildVoxels( *pChildVoxel, &stackEntry.m_nNumChildren, &stackEntry.m_nCurrentChild );
			m_CurrentVoxelStack.Push( stackEntry );
		}
	}
}

void CVoxelizer::AdvanceToNextVoxel()
{
	do 
	{
		VoxelStackEntry_t *pParentVoxelEntry = &m_CurrentVoxelStack.Top();
		const CompactVoxelNode_t &parentVoxel = m_Voxels[pParentVoxelEntry->m_nVoxelIndex];

		++ pParentVoxelEntry->m_nCurrentChildEntry;
		do 
		{
			++ pParentVoxelEntry->m_nCurrentChild;
		} while ( pParentVoxelEntry->m_nCurrentChild < 8 && ( parentVoxel.m_VoxelData & ( 1 << pParentVoxelEntry->m_nCurrentChild ) ) == 0 );

		if ( pParentVoxelEntry->m_nCurrentChild < 8 )
		{
			Assert( pParentVoxelEntry->m_nCurrentChildEntry < pParentVoxelEntry->m_nNumChildren && pParentVoxelEntry->m_nCurrentChildEntry >= 0 );
			// Found one
			return;
		}

		m_CurrentVoxelStack.Pop();
	} while ( m_CurrentVoxelStack.Count() > 0 );
}

byte CVoxelizer::TestChildrenAgainstWorld( const Vector &vMin, const Vector &vHalfExtent )
{
	byte childHitTestResults = 0;
	Vector vChildMin;
	
	for ( int i = 0; i < 8; ++ i )
	{
		vChildMin = vMin + GetChildOffset( vHalfExtent, i );
		childHitTestResults |= TestAABBAgainstWorld( vChildMin, vChildMin + vHalfExtent ) ? ( 1 << i ) : 0x0;
	}

	return childHitTestResults;
}

bool CVoxelizer::TestAABBAgainstWorld( const Vector &vMin, const Vector &vMax )
{
	float flScale = voxel_scale_factor.GetFloat();
	CTraceFilterWorldAndPropsOnly traceFilter;
	trace_t traceResult;
	if ( flScale == 1.0f )
	{
		UTIL_TraceHull( vec3_origin, vec3_origin, vMin, vMax, CONTENTS_SOLID | CONTENTS_GRATE, &traceFilter, &traceResult );
	}
	else
	{
		Vector vCenter = ( vMin + vMax ) * 0.5f;
		Vector vHalfExtent = ( vMax - vMin ) * 0.5f * flScale;
		UTIL_TraceHull( vec3_origin, vec3_origin, vCenter - vHalfExtent, vCenter + vHalfExtent, CONTENTS_SOLID | CONTENTS_GRATE, &traceFilter, &traceResult );
	}

	return traceResult.DidHit();
}

void CVoxelizer::PruneSubTree( int nVoxelIndex, int *pNodesPruned )
{
	byte voxelData = m_Voxels[nVoxelIndex].m_VoxelData;
	int nChildStartIndex = m_VoxelChildIndices[nVoxelIndex];
	Assert( nChildStartIndex != UNASSIGNED_VOXEL_INDEX );

	// Prune sub-trees if this is not a leaf node.
	if ( nChildStartIndex >= 0 )
	{
		int nChildIndex = 0;
		for ( int i = 0; i < 8; ++ i )
		{
			if ( voxelData & ( 1 << i ) )
			{
				PruneSubTree( nChildStartIndex + nChildIndex, pNodesPruned );
				++ nChildIndex;
			}
		}
	}

	// All sub-trees are pruned at this point, which means that any all-solid nodes have been reduced to a leaf node with voxelData == 0.
	// Attempt to prune this node too.
	if ( voxelData == 0xFF )
	{
		int i;
		for ( i = 0; i < 8; ++ i )
		{
			if ( m_Voxels[nChildStartIndex + i].m_VoxelData != 0 )
			{
				break;
			}
			else
			{
				Assert( m_VoxelChildIndices[nChildStartIndex + i] == LEAF_VOXEL_INDEX );
			}
		}
		if ( i == 8 )
		{
			// All children are solid; make this solid too.
			m_VoxelChildIndices[nVoxelIndex] = LEAF_VOXEL_INDEX;
			m_Voxels[nVoxelIndex].m_VoxelData = 0;
			*pNodesPruned += 8;
		}
	}
}

void CVoxelizer::RenderVoxelNode( int nVoxelIndex, const Vector &vMin, const Vector &vMax ) const
{
	int nChildStartIndex = m_VoxelChildIndices[nVoxelIndex];
	Assert( nChildStartIndex != UNASSIGNED_VOXEL_INDEX );

	extern ConVar voxel_render_time;

	if ( nChildStartIndex == LEAF_VOXEL_INDEX || ( vMax.x - vMin.x < voxel_render_threshold.GetFloat() ) )
	{
		float flVoxelRenderTime = voxel_render_time.GetFloat();
		debugoverlay->AddBoxOverlay( Vector( 0, 0, 0 ), vMin, vMax, QAngle( 0, 0, 0 ), 128, 128, 192, 16, flVoxelRenderTime );
	}
	else
	{
		Vector vHalfExtent = ( vMax - vMin ) / 2.0f;
		byte voxelData = m_Voxels[nVoxelIndex].m_VoxelData;
		for ( int i = 0; i < 8; ++ i )
		{
			if ( voxelData & ( 1 << i ) )
			{
				Vector vOffset = GetChildOffset( vHalfExtent, i );
				Vector vChildMin = vMin + vOffset;
				RenderVoxelNode( nChildStartIndex, vChildMin, vChildMin + vHalfExtent );
				++ nChildStartIndex;
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////

static Vector GetChildOffset( const Vector &vHalfExtent, int nChildIndex )
{
	float flX = ( nChildIndex & 0x1 ) ? vHalfExtent.x : 0;
	float flY = ( nChildIndex & 0x2 ) ? vHalfExtent.y : 0;
	float flZ = ( nChildIndex & 0x4 ) ? vHalfExtent.z : 0;
	return Vector( flX, flY, flZ );
}