//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: A volume to control crate/alien spawning within it
//
// $NoKeywords: $
//======================================================================================//

#include "cbase.h"
#include "asw_func_no_spawns.h"
#include "collisionutils.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_NOSPAWNS_START_INACTIVE			0x01
#define SF_NOSPAWNS_DYNAMIC      			0x02
#define SF_NOSPAWNS_ALLOW_ALIENS    		0x04
#define SF_NOSPAWNS_ALLOW_CRATES      		0x08
#define SF_NOSPAWNS_ALLOW_BARRELS      		0x10
#define SF_NOSPAWNS_ALLOW_BODY_SNATCHER		0x20

CEntityClassList<CASW_FuncNoSpawns> g_NoSpawnsVolumeList;
template <> CASW_FuncNoSpawns *CEntityClassList<CASW_FuncNoSpawns>::m_pClassList = NULL;

ConVar asw_debug_bodysnatcher_dest( "asw_debug_bodysnatcher_dest", "0", FCVAR_NONE, "Show valid dest nodes" );

CASW_FuncNoSpawns* NoSpawnsVolumeList()
{
	return g_NoSpawnsVolumeList.m_pClassList;
}


LINK_ENTITY_TO_CLASS( func_no_spawns, CASW_FuncNoSpawns );

BEGIN_DATADESC( CASW_FuncNoSpawns )

	DEFINE_FIELD( m_bActive, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bDynamic, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bAllowAliens, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bAllowLootCrates, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bAllowExplosiveBarrels, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bAllowBodySnatcherDestination, FIELD_BOOLEAN ),

	DEFINE_FIELD( m_iListIndex, FIELD_INTEGER ),

	// Inputs
	DEFINE_INPUTFUNC( FIELD_VOID, "Deactivate",  InputDeactivate ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Activate", InputActivate ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Toggle",  InputToggle ),

	DEFINE_FUNCTION( GetIndex ),
	DEFINE_FUNCTION( IsActive ),

END_DATADESC()


CASW_FuncNoSpawns::CASW_FuncNoSpawns()
{
	m_bDynamic = false;
	m_bActive = true;
	m_bAllowAliens = true;
	m_bAllowLootCrates = true;
	m_bAllowExplosiveBarrels = true;
	m_bAllowBodySnatcherDestination = true;
}

CASW_FuncNoSpawns::~CASW_FuncNoSpawns()
{
	g_NoSpawnsVolumeList.Remove( this );
}


void CASW_FuncNoSpawns::Spawn()
{
	BaseClass::Spawn();

	m_bActive = !( m_spawnflags & SF_NOSPAWNS_START_INACTIVE );
	m_bDynamic = !!( m_spawnflags & SF_NOSPAWNS_DYNAMIC );
	m_bAllowAliens = !!( m_spawnflags & SF_NOSPAWNS_ALLOW_ALIENS );
	m_bAllowLootCrates = !!( m_spawnflags & SF_NOSPAWNS_ALLOW_CRATES );
	m_bAllowExplosiveBarrels = !!( m_spawnflags & SF_NOSPAWNS_ALLOW_BARRELS );
	m_bAllowBodySnatcherDestination = !!( m_spawnflags & SF_NOSPAWNS_ALLOW_BODY_SNATCHER );

	// Add me to the global list
	g_NoSpawnsVolumeList.Insert( this );

	// Bind to our model, cause we need the extents for bounds checking
	SetModel( STRING( GetModelName() ) );
	SetRenderMode( kRenderNone );			// Don't draw
	SetSolid( SOLID_VPHYSICS );				// we may want slanted walls, so we'll use OBB
	AddSolidFlags( FSOLID_NOT_SOLID );
}

void CASW_FuncNoSpawns::InputActivate( inputdata_t &inputdata )
{
	m_bActive = true;
}

void CASW_FuncNoSpawns::InputDeactivate( inputdata_t &inputdata )
{
	m_bActive = false;
}

void CASW_FuncNoSpawns::InputToggle( inputdata_t &inputdata )
{
	m_bActive = !m_bActive;
}


// ===================================
//  Static functions
// ===================================

bool CASW_FuncNoSpawns::IsAlienAllowedAt( const Vector &vecPos )
{
	VPROF( "CASW_FuncNoSpawns::IsAlienAllowedAt" );

	for ( CASW_FuncNoSpawns *pVolume = NoSpawnsVolumeList(); pVolume != NULL; pVolume = pVolume->m_pNext )
	{
		if ( !pVolume->IsActive() )
			continue;
		if ( !pVolume->CollisionProp()->IsPointInBounds( vecPos ) )
			continue;
		if ( !pVolume->AreAliensAllowed() )
			return false;
	}
	return true;
}

bool CASW_FuncNoSpawns::IsLootCrateAllowedAt( const Vector &vecPos )
{
	VPROF( "CASW_FuncNoSpawns::IsLootCrateAllowedAt" );

	for ( CASW_FuncNoSpawns *pVolume = NoSpawnsVolumeList(); pVolume != NULL; pVolume = pVolume->m_pNext )
	{
		if ( !pVolume->IsActive() )
			continue;
		if ( !pVolume->CollisionProp()->IsPointInBounds( vecPos ) )
			continue;
		if ( !pVolume->AreLootCratesAllowed() )
			return false;
	}
	return true;
}

bool CASW_FuncNoSpawns::IsExplosiveBarrelAllowedAt( const Vector &vecPos )
{
	VPROF( "CASW_FuncNoSpawns::IsExplosiveBarrelAllowedAt" );

	for ( CASW_FuncNoSpawns *pVolume = NoSpawnsVolumeList(); pVolume != NULL; pVolume = pVolume->m_pNext )
	{
		if ( !pVolume->IsActive() )
			continue;
		if ( !pVolume->CollisionProp()->IsPointInBounds( vecPos ) )
			continue;
		if ( !pVolume->AreExplosiveBarrelsAllowed() )
			return false;
	}
	return true;
}

bool CASW_FuncNoSpawns::IsBodySnatcherDestinationAllowedAt( const Vector &vecPos )
{
	for ( CASW_FuncNoSpawns *pVolume = NoSpawnsVolumeList(); pVolume != NULL; pVolume = pVolume->m_pNext )
	{
		if ( !pVolume->IsActive() )
			continue;
		if ( !pVolume->CollisionProp()->IsPointInBounds( vecPos ) )
			continue;
		if ( !pVolume->IsBodySnatcherDestinationAllowed() )
		{
			if ( asw_debug_bodysnatcher_dest.GetBool() )
			{
				NDebugOverlay::Box( vecPos, Vector( -10, -10, -10 ), Vector( 10, 10, 10 ), 255,0,0,255, 10.0f);
			}
			return false;
		}
	}
	if ( asw_debug_bodysnatcher_dest.GetBool() )
	{
		NDebugOverlay::Box( vecPos, Vector( -10, -10, -10 ), Vector( 10, 10, 10 ), 255,255,0,255, 45.0f);
	}
	return true;
}

void CASW_FuncNoSpawns::RemoveStaticVolumes()
{
	for ( CASW_FuncNoSpawns *pVolume = NoSpawnsVolumeList(); pVolume != NULL; pVolume = pVolume->m_pNext )
	{
		if ( !pVolume->IsDynamic() )
		{
			UTIL_Remove( pVolume );
		}
	}
}