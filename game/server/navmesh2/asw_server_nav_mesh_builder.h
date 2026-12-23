//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Runtime interface from Server DLL to nav mesh building routines.
//
//===============================================================================

#ifndef ASW_SERVER_NAV_MESH_BUILDER_H
#define ASW_SERVER_NAV_MESH_BUILDER_H

#if defined( COMPILER_MSVC )
#pragma once
#endif

#include "server_nav_mesh_builder.h"

class CASW_Marine;

//-----------------------------------------------------------------------------
// Class which manages and schedules the various steps of the 
// Navigation Mesh building process.
// Alien Swarm specific version
//-----------------------------------------------------------------------------
class CASW_ServerNavMeshBuilder : public CServerNavMeshBuilder
{
	typedef CServerNavMeshBuilder BaseClass;
public:
	CASW_ServerNavMeshBuilder( char const *name );
	virtual ~CASW_ServerNavMeshBuilder();

	// finding follow spots
	float MeasureFollowSpotScore( const Vector &vecSrc, const QAngle &angFacing, bool bDrawOverlays = false );
	bool CanSeeSurfel( const Vector &vecSrc, const Vector &vecSurfelPos );
	void RateNearbySurfels( const Vector &vecSrc, float flRadius, int nAreaIndex );
	void UpdateRateNearbySurfels();
	void StartRatingNearbySurfels( const Vector &vecSrc );

	virtual void FrameUpdatePostEntityThink();

protected:

	virtual void StartPrecomputingVoxelData();
	virtual void OnFinishedAreaSampling( bool bUsingPrecomputedData );
	virtual void OnFailedToSeedAreaSampler();
	virtual bool GetMapBounds( Vector *pMin, Vector *pMax );
	virtual bool GetStartPosition( Vector *pStart );
	virtual bool LoadPrecomputedVoxelData( CVoxelGrid **ppVoxelGrid, CUtlVector< CSurfelArea > *pPrecomputedSurfelAreas );

	void ProcessVoxelizerQueue();

	// finds an AI node
	bool GetNodeWithinBounds( const Vector &vMin, const Vector &vMax, Vector *pResult );	

	// current block number (for building nav for a map in a chunks)
	int m_nCurrentBlock;
	CUtlVector<CVoxelizer*> m_VoxelizerQueue;

	// finding follow spots
	Vector m_vecFollowSpotsSrc;
	int m_nAreaIndex;
	bool m_bFindingFollowSpots;

	struct FollowSpotResult_t
	{
		Vector m_vecPos;
		float m_flScore;
	};
	CUtlVector<FollowSpotResult_t> m_FollowSpotResults;

	Color *m_pHeatMapColors;
	int m_iHeatMapGrades;
	float m_flGradesMinusOne;
};

#endif // ASW_SERVER_NAV_MESH_BUILDER_H