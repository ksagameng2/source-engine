//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//

#include "cbase.h"
#include "dota_fog_of_war.h"
#include "dota_npc_base.h"
#include "world.h"
#include "vphysics/virtualmesh.h"
#include "usermessages.h"


CDOTAFogOfWarSystem g_DOTAFogOfWarSystem;


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
CDOTAFogOfWarSystem::CDOTAFogOfWarSystem( ) :
	CAutoGameSystemPerFrame( "CDOTAFogOfWarSystem" )
{
	Q_memset( m_flHeightLevels, 0, sizeof( m_flHeightLevels ) );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
bool CDOTAFogOfWarSystem::Init( )
{
	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CDOTAFogOfWarSystem::Shutdown( )
{
	m_FoW.ClearState();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CDOTAFogOfWarSystem::LevelInitPreEntity( )
{
	KeyValues *kv = new KeyValues( "heightfile" );
	Assert( kv );

	if ( !kv->LoadFromFile( g_pFullFileSystem, DOTA_HEIGHT_FILENAME, "MOD" ) )
	{
		Warning( "Unable to load height file! '%s'\n", DOTA_HEIGHT_FILENAME );
		return;
	}

	for ( int i = 0; i < DOTA_FOW_MAX_HEIGHT_LEVELS; i++ )
	{
		m_flHeightLevels[i] = kv->GetFloat( UTIL_VarArgs( "%d", i ), 64.0f );
	}

	kv->deleteThis();

	m_FoW.ClearState();

	m_FoW.SetNumberOfTeams( 2 );

	CWorld *world = dynamic_cast< CWorld * >( CBaseEntity::Instance( INDEXENT( 0 ) ) );
	if ( world )
	{
		Vector	Mins, Maxs;
		world->GetWorldBounds( Mins, Maxs );

		m_FoW.SetSize( Mins, Maxs, 128, -1 );
	}
	else
	{
		Assert( 0 );
	}

	m_FoW.SetCustomVerticalLevels( m_flHeightLevels, DOTA_FOW_MAX_HEIGHT_LEVELS );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CDOTAFogOfWarSystem::LevelInitPostEntity( )
{
	int nCount = enginetrace->GetNumDisplacements();
	for( int i = 0; i < nCount; i++ )
	{
		virtualmeshlist_t MeshTriList;

		enginetrace->GetDisplacementMesh( i, &MeshTriList );

		int nIndex = m_FoW.AddTriSoup();

		for ( int j = 0; j < MeshTriList.indexCount; j+=3 )
		{
			unsigned short i0 = MeshTriList.indices[ j + 0 ];
			unsigned short i1 = MeshTriList.indices[ j + 1 ];
			unsigned short i2 = MeshTriList.indices[ j + 2 ];

			Vector vPointA = MeshTriList.pVerts[ i0 ];
			Vector vPointB = MeshTriList.pVerts[ i1 ];
			Vector vPointC = MeshTriList.pVerts[ i2 ];

			m_FoW.AddTri( nIndex, vPointA, vPointB, vPointC );
		}
	}
}


ConVar fow_server_debug( "fow_server_debug", "0", FCVAR_CHEAT, "" );	// FCVAR_DEVELOPMENTONLY
ConVar fow_server_show_viewers( "fow_server_show_viewers", "0", FCVAR_CHEAT, "" );	// FCVAR_DEVELOPMENTONLY
ConVar fow_server_show_occluders( "fow_server_show_occluders", "1", FCVAR_CHEAT, "" );	// FCVAR_DEVELOPMENTONLY
ConVar fow_server_show_grid( "fow_server_show_grid", "1", FCVAR_CHEAT, "" );	// FCVAR_DEVELOPMENTONLY


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CDOTAFogOfWarSystem::SetDebugInfo( )
{
	m_FoW.SetDebugVisibility( fow_server_debug.GetBool() );

	if ( fow_server_show_viewers.GetInt() > 0 )
	{
		m_FoW.EnableDebugFlags( ( fow_server_show_viewers.GetInt() == 1 ? FOW_DEBUG_SHOW_VIEWERS_TEAM_0 : FOW_DEBUG_SHOW_VIEWERS_TEAM_1 ) );
		m_FoW.DisableDebugFlags( ( fow_server_show_viewers.GetInt() == 1 ? FOW_DEBUG_SHOW_VIEWERS_TEAM_1 : FOW_DEBUG_SHOW_VIEWERS_TEAM_0 ) );
	}
	else
	{
		m_FoW.DisableDebugFlags( FOW_DEBUG_SHOW_VIEWERS_TEAM_0 | FOW_DEBUG_SHOW_VIEWERS_TEAM_1 );
	}

	if ( fow_server_show_occluders.GetBool() )
	{
		m_FoW.EnableDebugFlags( FOW_DEBUG_SHOW_OCCLUDERS );
	}
	else
	{
		m_FoW.DisableDebugFlags( FOW_DEBUG_SHOW_OCCLUDERS );
	}

	if ( fow_server_show_grid.GetBool() )
	{
		m_FoW.EnableDebugFlags( FOW_DEBUG_SHOW_GRID );
	}
	else
	{
		m_FoW.DisableDebugFlags( FOW_DEBUG_SHOW_GRID );
	}

	CBasePlayer *pPlayer = UTIL_PlayerByIndex( 1 );
	if ( pPlayer != NULL )
	{
		Vector	vOrigin = pPlayer->GetAbsOrigin();
		m_FoW.DrawDebugInfo( vOrigin, 2000.0f );
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
//After every entity has run its think function check visibility
void CDOTAFogOfWarSystem::FrameUpdatePostEntityThink( void )
{
	if ( m_FoW.IsInitialized() == false )
	{
		return;
	}

	CDOTABaseNPCCollector roster( FIND_ALL | FIND_DEAD, TEAM_ANY );
	TheNextBots().ForEachBot( roster );

	for ( int i = 0; i < roster.m_who.Count(); ++i )
	{
		CDOTA_BaseNPC *pNPC = roster.m_who[i];

		if ( pNPC )
		{
			int	FoWViewerID = pNPC->GetFoWViewerID();

			if ( FoWViewerID == FOW_ID_REMOVE_VIEWER )
			{
				continue;
			}

			if ( FoWViewerID == FOW_ID_NEW_VIEWER )
			{
				FoWViewerID = m_FoW.AddViewer( ( pNPC->GetTeamNumber() == DOTA_TEAM_GOODGUYS ? 0 : 1 ) );
				pNPC->SetFoWViewerID( FoWViewerID );

				Assert( pNPC->GetDayTimeVisionRange() != 0 );

				m_FoW.UpdateViewerSize( FoWViewerID, pNPC->GetDayTimeVisionRange() );
			}

			m_FoW.UpdateViewerLocation( FoWViewerID, pNPC->GetAbsOrigin() );
			m_FoW.UpdateViewerHeightGroup( FoWViewerID, FindHeightLevelForEntity( pNPC ) );
		}
	}

	for( int i = 0; i < m_TempViewers.Count(); i++ )
	{
		if ( m_TempViewers[ i ].flEndTime < gpGlobals->curtime )
		{
			m_FoW.RemoveViewer( m_TempViewers[ i ].nViewerID );
			m_TempViewers.Remove( i );
			i--;
		}
	}

#if 0
	Vector	vLocation = Vector( 734.18402f, 1161.9962f, 310.15405f );
	int nViewerID = m_FoW.AddViewer( 0 );
	m_FoW.UpdateViewerLocation( nViewerID, vLocation );
	m_FoW.UpdateViewerSize( nViewerID, 226.27417 );
	m_FoW.UpdateViewerHeightGroup( nViewerID, DOTA_FOW_MAX_HEIGHT_LEVELS + 1 );
#endif

	m_FoW.SolveVisibility( gpGlobals->frametime );

	SetDebugInfo();

//	int nValue = m_FoW.GetLocationInfo( 0, vLocation );
//	m_FoW.RemoveViewer( nViewerID );

	for ( int i = 0; i < roster.m_who.Count(); ++i )
	{
		CDOTA_BaseNPC *pNPC = roster.m_who[i];

		if ( pNPC )
		{
			unsigned int nViewerTeamNum = ( pNPC->GetTeamNumber() == DOTA_TEAM_GOODGUYS ? 1 : 0 );
			unsigned int nViewerTeamID = ( pNPC->GetTeamNumber() == DOTA_TEAM_GOODGUYS ? DOTA_TEAM_BADGUYS : DOTA_TEAM_GOODGUYS );

			//Always tag me as being visible to my team
			pNPC->TagAsSeenByTeam( pNPC->GetTeamNumber() );

//			if ( ( m_FoW.GetLocationInfo( nViewerTeamNum, pNPC->GetAbsOrigin() ) & FOW_VG_IS_VISIBLE ) == FOW_VG_IS_VISIBLE )
			if ( m_FoW.GetLocationVisibilityDegree( nViewerTeamNum, pNPC->GetAbsOrigin() ) > 0.0f )
			{
				pNPC->TagAsSeenByTeam( nViewerTeamID );
			}
			else
			{
				pNPC->RemoveSeenByTeamTag( nViewerTeamID );
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CDOTAFogOfWarSystem::RemoveNPC( CDOTA_BaseNPC *pNPC )
{
	int		FoWViewerID = pNPC->GetFoWViewerID();

	if ( FoWViewerID >= 0 )
	{
		m_FoW.RemoveViewer( FoWViewerID );
		pNPC->SetFoWViewerID( FOW_ID_REMOVE_VIEWER );
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CDOTAFogOfWarSystem::AddTempViewer( int nTeamID, const Vector &vLocation, float flRadius, float flDuration )
{
	TTempFoWViewer	TempViewer;

	TempViewer.nViewerID = m_FoW.AddViewer( nTeamID == DOTA_TEAM_GOODGUYS ? 0 : 1 );
	m_FoW.UpdateViewerLocation( TempViewer.nViewerID, vLocation );
	m_FoW.UpdateViewerSize( TempViewer.nViewerID, flRadius );
	m_FoW.UpdateViewerHeightGroup( TempViewer.nViewerID, FindHeightLevel( vLocation ) );
	TempViewer.flEndTime = gpGlobals->curtime + flDuration;

	m_TempViewers.AddToTail( TempViewer );


	CTeamRecipientFilter	Filter( nTeamID );

	Filter.MakeReliable();

	UserMessageBegin( Filter, "FOW_ViewArea" );
		WRITE_VEC3COORD( vLocation );
		WRITE_FLOAT( flRadius );
		WRITE_FLOAT( flDuration );
	MessageEnd();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CDOTAFogOfWarSystem::SetDebugVisibility( bool bVisible )
{
	m_FoW.SetDebugVisibility( bVisible );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CDOTAFogOfWarSystem::EnableDebugFlags( unsigned nFlags )
{
	m_FoW.EnableDebugFlags( nFlags );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CDOTAFogOfWarSystem::DisableDebugFlags( unsigned nFlags )
{
	m_FoW.DisableDebugFlags( nFlags );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CDOTAFogOfWarSystem::GenerateMap( )
{
	m_FoW.GenerateVMF( g_pFullFileSystem, "c:\\fow_server.vmf" );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
int CDOTAFogOfWarSystem::FindHeightLevelForEntity( CBaseEntity *pEntity )
{
	return FindHeightLevel( pEntity->GetAbsOrigin() );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
int CDOTAFogOfWarSystem::FindHeightLevel( const Vector &vLocation )
{
	for ( int iLevel = 0; iLevel < DOTA_FOW_MAX_HEIGHT_LEVELS; iLevel++ )
	{
		if ( vLocation.z < m_flHeightLevels[ iLevel ] )
		{
			return iLevel + 1;
		}
	}

	return DOTA_FOW_MAX_HEIGHT_LEVELS + 1;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
bool CDOTAFogOfWarSystem::CanBeSeenByTeam( CDOTA_BaseNPC *pUnit, int iTeam )
{
	return pUnit->CanBeSeenByTeam( iTeam );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
static void CC_FoW_ServerMap( )
{
	g_DOTAFogOfWarSystem.GenerateMap(); 
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CC_FoW_ServerTestTempViewer( )
{
	g_DOTAFogOfWarSystem.AddTempViewer(  DOTA_TEAM_GOODGUYS, Vector( 0.0f, 3000.0f, 200.0f ), 1800.0f, 5.0f );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input:	
// Output:	
//-----------------------------------------------------------------------------
void CC_FoW_ServerStats( void )
{
	g_DOTAFogOfWarSystem.GetFoW()->PrintStats();
}


static ConCommand fow_server_map( "fow_server_map", CC_FoW_ServerMap, "saves out a vmf of the fog of war", FCVAR_CHEAT );
static ConCommand fow_server_stats( "fow_server_stats", CC_FoW_ServerStats, "displays fog of war stats", FCVAR_CHEAT );
static ConCommand fow_server_test_tempviewer( "fow_server_test_tempviewer", CC_FoW_ServerTestTempViewer, "test a temp viewer", FCVAR_CHEAT );

