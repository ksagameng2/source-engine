//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Runtime interface from Server DLL to nav mesh building routines.
//
//===============================================================================

#ifndef INFESTED_SERVER_NAV_MESH_BUILDER_H
#define INFESTED_SERVER_NAV_MESH_BUILDER_H

#if defined( COMPILER_MSVC )
#pragma once
#endif

#include "server_nav_mesh_builder.h"

//-----------------------------------------------------------------------------
// Class which manages and schedules the various steps of the 
// Navigation Mesh building process.
// Infested specific version
//-----------------------------------------------------------------------------
class CInfestedServerNavMeshBuilder : public CServerNavMeshBuilder
{
	typedef CServerNavMeshBuilder BaseClass;
public:
	CInfestedServerNavMeshBuilder( char const *name );

protected:
	virtual void OnFinishedAreaSampling( bool bUsingPrecomputedData );
	virtual bool GetMapBounds( Vector *pMin, Vector *pMax );
	virtual bool GetStartPosition( Vector *pStart );
	virtual bool LoadPrecomputedVoxelData( CVoxelGrid **ppVoxelGrid, CUtlVector< CSurfelArea > *pPrecomputedSurfelAreas );
};

#endif // INFESTED_SERVER_NAV_MESH_BUILDER_H