//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Class to voxelize and store a level in compact tree form.
//
//===============================================================================

#ifndef VOXELIZER_H
#define VOXELIZER_H

#if defined( COMPILER_MSVC )
#pragma once
#endif

#include "mathlib/intvector3d.h"
#include "utlvector.h"
#include "voxel_common.h"

//-----------------------------------------------------------------------------
// A class which utilizes the engine's hull tracing capability to 
// recursively and adaptively sample the world with cubic voxels into a tree.
//-----------------------------------------------------------------------------
class CVoxelizer
{
public:
	CVoxelizer( const Vector &vMin, const Vector &vMax, float flMinVoxelSize );

	//-----------------------------------------------------------------------------
	// Returns true if the voxelizer is still processing and
	// indicates that Update() should still be called.
	//-----------------------------------------------------------------------------
	bool IsGenerating() const { return m_CurrentVoxelStack.Count() > 0; }

	//-----------------------------------------------------------------------------
	// Iteratively updates the voxel sampling of the world.
	// When finished, IsGenerating() will return false.
	//-----------------------------------------------------------------------------
	void Update();

	//-----------------------------------------------------------------------------
	// Optimizes the voxel representation after voxelization is complete.
	//-----------------------------------------------------------------------------
	void PruneTree();

	//-----------------------------------------------------------------------------
	// Renders box overlays for each voxel down to a threshold size.
	// Can be extremely slow and crash in the material system if there are too
	// many voxels.
	//-----------------------------------------------------------------------------
	void DebugRender() const;

	float GetApproximatePercentComplete() const { return m_flApproximatePercentComplete; }

	void GetBounds( Vector *pMin, Vector *pMax ) { *pMin = m_vMinBounds; *pMax = m_vMaxBounds; }
	void GetExpandedBounds( Vector *pMin, Vector *pMax ) { *pMin = m_vExpandedMinBounds; *pMax = m_vExpandedMaxBounds; }

	CompactVoxelNode_t *GetVoxelStream() { return m_Voxels.Base(); }
	int *GetVoxelChildIndices() { return m_VoxelChildIndices.Base(); }

private:
	// Adds entries to the voxel array and returns the logical index of the first child (or -1 if none exist).
	void AddChildVoxels( const CompactVoxelNode_t &voxelNode, int *pChildCount, int *pFirstChildIndex );

	// Computes one step in the voxelization process.
	void ExecuteIteration();
	
	// Updates the voxel stack so that the next iteration starts on the right voxel.
	void AdvanceToNextVoxel();

	byte TestChildrenAgainstWorld( const Vector &vMin, const Vector &vHalfExtent );
	bool TestAABBAgainstWorld( const Vector &vMin, const Vector &vMax );

	void PruneSubTree( int nVoxelIndex, int *pNodesPruned );

	void RenderVoxelNode( int nVoxelIndex, const Vector &vMin, const Vector &vMax ) const;

	// Min/Max bounds of the map to be voxelized.
	Vector m_vMinBounds, m_vMaxBounds;

	// Smallest size to make voxels, should be a power of 2
	float m_flMinVoxelSize;

	// Min/Max bounds, rounded to nearest integer and expanded to be a cube with power-of-2 edge length.
	Vector m_vExpandedMinBounds, m_vExpandedMaxBounds;

	// Edge length of the expanded cube (the difference between each component of m_vExpandedMinBounds and m_vExpandedMaxBounds).
	float m_flEdgeLength;

	// Data used to assist in the voxel tree building process.
	struct VoxelStackEntry_t
	{
		int m_nVoxelIndex;
		// A voxel has up to 8 children, but some may be empty space, so m_nCurrentChild is the logical [0, 7) index while
		// m_nCurrentChildEntry is the physical [0, # of Children) index.
		int m_nCurrentChild;
		int m_nCurrentChildEntry;
		int m_nNumChildren;
		Vector m_vMin;
		Vector m_vHalfExtent;
	};

	// A stack which tracks the parent hierarchy of the current voxel being processed.
	// Size of the voxel is approximately LevelLength / ( 2 ^ m_CurrentVoxelStack.Count() )
	CUtlStack< VoxelStackEntry_t > m_CurrentVoxelStack;

	// A serialized tree of voxel nodes.  The tree is stored in a hybrid breadth-/depth-first manner.
	// Children of a given node are always stored in sequential entries, but descendants are serialized depth-first.
	// Example:
	// [0] - RootNode (3 children: 000, 010, 111)
	// [1] - Child000
	// [2] - Child010 (3 children: 001, 011, 111)
	// [3] - Child111 (2 children: 000, 100)
	// [4] - Child010_Child001 (1 child: 010)
	// [5] - Child010_Child011
	// [6] - Child010_Child111
	// [7] - Child010_Child001_Child010
	// [8] - Child111_Child000
	// [9] - Child111_Child100
	CUtlVector< CompactVoxelNode_t > m_Voxels;

	// Indicates that this voxel has no children, and is therefore a leaf node.
	static const int LEAF_VOXEL_INDEX = -1;
	// Used during voxel tree building to signify that a child index needs to be assigned to this voxel.
	static const int UNASSIGNED_VOXEL_INDEX = -2;

	// An accelerator structure (derivable from m_Voxels, not strictly needed) which stores
	// the index of the first child for a given node, or -1 if no children exist.
	// Example (based on the data above):
	// [0] - 1
	// [1] - -1
	// [2] - 4
	// [3] - 8
	// [4] - 7
	// [5] - -1
	// [6] - -1
	// [7] - -1
	// [8] - -1
	// [9] - -1
	CUtlVector< int > m_VoxelChildIndices;

	float m_flApproximatePercentComplete;
};

#endif // VOXELIZER_H