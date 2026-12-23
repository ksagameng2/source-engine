//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Object Director
//
//=============================================================================
#include "cbase.h"
#include "asw_director.h"
#include "asw_gamerules.h"
#include "ai_network.h"
#include "ai_node.h"
#include "asw_func_no_spawns.h"
#include "KeyValues.h"
#include "filesystem.h"
#include "asw_player.h"
#include "asw_alien.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar asw_swarmer_debug( "asw_swarmer_debug", "0", FCVAR_CHEAT, "Does random swarming spawns" );


class CASW_Swarm_MovementNode
{
	friend class CASW_Swarm_NPC;

private:
	static const int		m_MaxConnections = 10;

	int						m_ID;
	Vector2D				m_Location;
	int						m_Weight;
	float					m_Delay;
	Activity				m_Activity;
	CASW_Swarm_MovementNode	*m_Connections[ m_MaxConnections ];
	int						m_NumConnections;

public:
	CASW_Swarm_MovementNode( ) { }
	CASW_Swarm_MovementNode( KeyValues *kv );

	int GetID( void ) { return m_ID; }

	void Parse( KeyValues *kv );

	void PostLoad( CASW_Swarm_Group &SwarmGroup );

	CASW_Swarm_MovementNode	*PickNextNode( CASW_Swarm_NPCInstance *pGroupInstance );
};


class CASW_Swarm_NPC
{
private:
	int						m_ID;
	Vector2D				m_Location;
	float					m_SpawnDuration;
	int						m_SpawnMinimum;
	int						m_SpawnMaximum;
	char					m_SpawnName[ 64 ];
	CASW_Swarm_MovementNode m_SpawnInfo;

public:
	CASW_Swarm_NPC( KeyValues *kv );

	float	GetSpawnDuration( ) { return m_SpawnDuration; }
	float	GetSpawnDelay( ) { return m_SpawnInfo.m_Delay; }
	int		GetSpawnMinimum( ) { return m_SpawnMinimum; }
	int		GetSpawnMaximum( ) { return m_SpawnMaximum; }

	void PostLoad( CASW_Swarm_Group &SwarmGroup );

	void Spawn( CASW_Swarm_GroupInstance *pGroupInstance );

	bool GetNextLocation( CASW_Swarm_NPCInstance *pGroupInstance, Vector &vLocation, Activity &WhichActivity );
};


class CASW_Swarm_Group
{
private:
	CUtlVector< CASW_Swarm_MovementNode * >	m_Nodes;
	CUtlVector< CASW_Swarm_NPC * >			m_NPCs;

public:
	CASW_Swarm_Group( KeyValues *kv );

	int						GetNumNPCs( ) { return m_NPCs.Count(); }
	CASW_Swarm_NPC			*GetNPC( int nIndex ) { return m_NPCs[ nIndex ]; }
	CASW_Swarm_MovementNode *FindNodeByID( int ID );

	void StartGroup( CASW_Director_Swarm *pDirector, int nRotation = 0 );

private:
	void ParseNodes( KeyValues *kv );
	void ParseNPCs( KeyValues *kv );
};

class CASW_Swarm_GroupInstance
{
public:
			CASW_Swarm_GroupInstance( CASW_Swarm_Group *pSwarmGroup );
			~CASW_Swarm_GroupInstance( );

	bool	HandleFrameUpdate( );

	void	AddReference( ) { m_ReferenceCount++; }
	void	RemoveReference( ) { m_ReferenceCount--; }
	bool	HasReferences( ) { return ( m_ReferenceCount > 0 ); }

	CASW_Swarm_Group		*m_SwarmGroup;
	int						m_ReferenceCount;
	Vector					m_ReferencePoint;
	VMatrix					m_Rotation;
	float					m_flCreationTime;
	float					*m_flNextSpawnTime;
	float					*m_flSpawnInterval;
	int						*m_nSpawnCount;
	int						m_nTotalToSpawn;
};


static bool UtlStringLessFunc( const CUtlString &lhs, const CUtlString &rhs )
{
	return Q_stricmp( lhs.String(), rhs.String() ) < 0;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CASW_Director_Swarm::CASW_Director_Swarm() :
	m_SwarmGroups( UtlStringLessFunc )
{
	m_pDirector = NULL;
	m_LastSpawnTime = -1;
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
CASW_Director_Swarm::~CASW_Director_Swarm()
{
	Clear();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Swarm::Init( CASW_Director *pDirector )
{
	// Director.
	m_pDirector = pDirector;
	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Swarm::Clear( )
{
	for ( int i = m_SwarmGroups.FirstInorder(); i != m_SwarmGroups.InvalidIndex(); i = m_SwarmGroups.NextInorder( i ) )
	{
		delete m_SwarmGroups.Element( i );
	}

	m_SwarmGroups.Purge();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Swarm::Shutdown()
{
	m_pDirector = NULL;
	Clear();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Swarm::LevelInit()
{
	return true;
};


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Swarm::FirstThink()
{
	VPROF( "CASW_Director_Swarm::FirstThink" );

	InitSwarmFiles();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CASW_Director_Swarm::ReceiveMessage( unsigned int nId, int nParam0, int nParam1 )
{
	switch( nId )
	{
		case ASW_DIRECTOR_MSG_SWARMER_TEST:
			{
				if ( nParam0 != 0 )
				{
					int index = m_SwarmGroups.Find( ( const char * ) nParam0 );
					if ( index != m_SwarmGroups.InvalidIndex() )
					{
						m_SwarmGroups[ index ]->StartGroup( this, nParam1 );
					}
				}
			}
			break;

		case ASW_DIRECTOR_MSG_SWARMER_RELOAD:
			{
				Msg( "Reloading swarm files...\n" );
				InitSwarmFiles();
			}
			break;
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Director_Swarm::DirectorFrameUpdate( )
{
	if ( asw_swarmer_debug.GetInt() == 1 )
	{
		HandleRandomSpawn();
	}

	for( int i = 0; i < m_SwarmInstances.Count(); i++ )
	{
		if ( m_SwarmInstances[ i ]->HandleFrameUpdate() && m_SwarmInstances[ i ]->HasReferences() == false )
		{
			delete m_SwarmInstances[ i ];
			m_SwarmInstances.Remove( i );
			i--;
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Director_Swarm::AddInstance( CASW_Swarm_GroupInstance *pInstance )
{
	m_SwarmInstances.AddToTail( pInstance );
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Director_Swarm::HandleRandomSpawn( )
{
	if ( m_LastSpawnTime == -1 )
	{
		m_LastSpawnTime = gpGlobals->curtime + RandomFloat() * 2.0f + 2.0f;
	}

	if ( m_LastSpawnTime > gpGlobals->curtime )
	{
		return;
	}

	const char *szAvailableSwarms[] =
	{
		"test",
		"test2",
		"test3",
		"test4",
		"test5",
		"test6",
		"test7",
	};

	int nIndex = RandomInt( 0, ARRAYSIZE( szAvailableSwarms ) - 1 );

	Msg( "Random Swarm: %s\n", szAvailableSwarms[ nIndex ] );

	ReceiveMessage( ASW_DIRECTOR_MSG_SWARMER_TEST, ( int )szAvailableSwarms[ nIndex ], RandomInt( 0, 359 ) );
	m_LastSpawnTime = gpGlobals->curtime + RandomFloat() * 4.0f + 16.0f;
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Director_Swarm::ParseKeyValues( KeyValues *pKeyValuesData, CUtlString szName )
{
	for ( KeyValues *pKey = pKeyValuesData->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
	{
		const char *szKeyName = pKey->GetName();
		//		const char *szValue = pKey->GetString();

		if ( V_stricmp( szKeyName, "Players" ) == 0 )
		{

		}
		else if ( V_stricmp( szKeyName, "SwarmGroup" ) == 0 )
		{
			CASW_Swarm_Group	*pSwarmGroup = new CASW_Swarm_Group( pKey );

			const char *str = szName;
			const char *pos = strchr( szName, '.' );
			if ( pos )
			{
				szName = szName.Left( pos - str );
			}
			m_SwarmGroups.Insert( szName, pSwarmGroup );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Director_Swarm::ReadSwarmDirectory( CUtlString sPath, CUtlString sRelativePath )
{
	CUtlString			sSearchPath = sPath + "*";
	FileFindHandle_t	findHandle;

	const char *szFilename = filesystem->FindFirstEx( sSearchPath, "GAME", &findHandle );
	while ( szFilename )
	{
		if ( V_stricmp( szFilename, "." ) == 0 || V_stricmp( szFilename, ".." ) == 0 )
		{
		}
		else if ( filesystem->FindIsDirectory( findHandle ) )
		{
			CUtlString szNewRelative;
			szNewRelative = sRelativePath + szFilename;
			szNewRelative += "/";
			sSearchPath = sPath + szFilename;
			sSearchPath += "/";
			ReadSwarmDirectory( sSearchPath, szNewRelative );
		}
		else
		{
			sSearchPath = sPath + szFilename;
			KeyValues *pKeyValuesData = new KeyValues( sSearchPath );
			if ( filesystem->LoadKeyValues( *pKeyValuesData, IFileSystem::TYPE_SOUNDSCAPE, sSearchPath, "GAME" ) )
			{
				CUtlString szNewRelative;
				szNewRelative = sRelativePath + szFilename;
				ParseKeyValues( pKeyValuesData, szNewRelative );
			}
		}
		szFilename = filesystem->FindNext( findHandle );
	}
	filesystem->FindClose( findHandle );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Director_Swarm::InitSwarmFiles( )
{
	Clear();
	ReadSwarmDirectory( "scripts/swarmer/" );
}




//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
CASW_Swarm_MovementNode::CASW_Swarm_MovementNode( KeyValues *kv )
{
	Parse( kv );
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Swarm_MovementNode::Parse( KeyValues *kv )
{
	m_ID = kv->GetInt( "ID" );
	const char *szValue = kv->GetString( "Location" );
	sscanf( szValue, "%g, %g", &m_Location.x, &m_Location.y );
	m_Weight = kv->GetInt( "Weight" );
	m_Delay = kv->GetFloat( "Delay" );

	m_Activity = ACT_WALK;
	szValue = kv->GetString( "Activity" );
	if ( V_stricmp( szValue, "Run" ) == 0 )
	{
		m_Activity = ACT_RUN;
	}

	m_NumConnections = 0;

	KeyValues *pConnections = kv->FindKey( "Connections" );
	for ( KeyValues *pKey = pConnections->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
	{
		const char *szKeyName = pKey->GetName();

		if ( V_stricmp( szKeyName, "ID" ) == 0 )
		{
			if ( m_NumConnections < m_MaxConnections )
			{	// will be fixed up later
				m_Connections[ m_NumConnections ] = ( CASW_Swarm_MovementNode *)pKey->GetInt();
				m_NumConnections++;
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Swarm_MovementNode::PostLoad( CASW_Swarm_Group &SwarmGroup )
{
	for( int i = 0; i < m_NumConnections; i++ )
	{
		m_Connections[ i ] = SwarmGroup.FindNodeByID( ( int )m_Connections[ i ] );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
CASW_Swarm_MovementNode	*CASW_Swarm_MovementNode::PickNextNode( CASW_Swarm_NPCInstance *pGroupInstance )
{
	int Weight = 0;

	for( int i = 0; i < m_NumConnections; i++ )
	{
		Weight += m_Connections[ i ]->m_Weight;
	}

	if ( Weight == 0 )
	{
		return NULL;
	}

	int Position = RandomInt( 0, Weight - 1 );

	Weight = 0;
	for( int i = 0; i < m_NumConnections; i++ )
	{
		Weight += m_Connections[ i ]->m_Weight;

		if ( Position < Weight )
		{
			return m_Connections[ i ];
		}
	}

	Assert( 0 );
	return NULL;
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
CASW_Swarm_NPC::CASW_Swarm_NPC( KeyValues *kv )
{
	m_ID = kv->GetInt( "ID" );
	const char *szValue = kv->GetString( "Location" );
	sscanf( szValue, "%g, %g", &m_Location.x, &m_Location.y );
	strcpy( m_SpawnName, kv->GetString( "SpawnName" ) );
	m_SpawnDuration = kv->GetFloat( "SpawnDuration" );
	m_SpawnMinimum = kv->GetInt( "SpawnMinimum", 1 );
	m_SpawnMaximum = kv->GetInt( "SpawnMaximum", 1 );
	m_SpawnInfo.Parse( kv->FindKey( "Movement" ) );
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Swarm_NPC::PostLoad( CASW_Swarm_Group &SwarmGroup )
{
	m_SpawnInfo.PostLoad( SwarmGroup );
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Swarm_NPC::Spawn( CASW_Swarm_GroupInstance *pGroupInstance )
{
	MDLCACHE_CRITICAL_SECTION();

	bool allowPrecache = CBaseEntity::IsPrecacheAllowed();
	CBaseEntity::SetAllowPrecache( true );

	// Try to create entity
	CASW_Alien *entity = dynamic_cast< CASW_Alien * >( CreateEntityByName(m_SpawnName) );
	if (entity)
	{
		// Now attempt to drop into the world
//		entity->m_debugOverlays |= OVERLAY_NPC_ROUTE_BIT | OVERLAY_BBOX_BIT | OVERLAY_PIVOT_BIT | OVERLAY_TASK_TEXT_BIT | OVERLAY_TEXT_BIT;

		entity->Precache();		

		entity->m_SwarmNPCInstance = new CASW_Swarm_NPCInstance();
		entity->m_SwarmNPCInstance->m_SwarmGroupInstance = pGroupInstance;
		pGroupInstance->AddReference();
		entity->m_SwarmNPCInstance->m_NPC = this;
		entity->m_SwarmNPCInstance->m_CurrentNode = &m_SpawnInfo;

		Vector StartTrace, EndTrace;

		StartTrace = entity->m_SwarmNPCInstance->m_SwarmGroupInstance->m_ReferencePoint;
		Vector	PreRotLoc( m_Location.x, m_Location.y, 0.0f );
		Vector	PostRotLoc = entity->m_SwarmNPCInstance->m_SwarmGroupInstance->m_Rotation.ApplyRotation( PreRotLoc );

		StartTrace.x += PostRotLoc.x;
		StartTrace.y += PostRotLoc.y;
		StartTrace.z += 100;
		EndTrace = StartTrace;
		EndTrace.z -= 200;

		trace_t tr;
		UTIL_TraceLine( StartTrace, EndTrace, MASK_SOLID, NULL, COLLISION_GROUP_NPC, &tr );

		tr.endpos.z += 12;
		entity->Teleport( &tr.endpos, NULL, NULL );
		DispatchSpawn(entity);

//		Msg( "Spawning %s at (%g,%g,%g)\n", m_SpawnName, tr.endpos.x, tr.endpos.y, tr.endpos.z );

		entity->SetIdealState( NPC_STATE_SCRIPT );
		entity->SetState( NPC_STATE_SCRIPT );
	}
	CBaseEntity::SetAllowPrecache( allowPrecache );
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
bool CASW_Swarm_NPC::GetNextLocation( CASW_Swarm_NPCInstance *pGroupInstance, Vector &vLocation, Activity &WhichActivity )
{
	pGroupInstance->m_CurrentNode = pGroupInstance->m_CurrentNode->PickNextNode( pGroupInstance );

	if ( pGroupInstance->m_CurrentNode == NULL )
	{
		return false;
	}

	Vector	PreRotLoc( pGroupInstance->m_CurrentNode->m_Location.x, pGroupInstance->m_CurrentNode->m_Location.y, 0.0f );
	Vector	PostRotLoc = pGroupInstance->m_SwarmGroupInstance->m_Rotation.ApplyRotation( PreRotLoc );
	vLocation = pGroupInstance->m_SwarmGroupInstance->m_ReferencePoint;
	vLocation.x += PostRotLoc.x;
	vLocation.y += PostRotLoc.y;

	Vector StartTrace, EndTrace;

	StartTrace = pGroupInstance->m_SwarmGroupInstance->m_ReferencePoint;
	StartTrace.x += PostRotLoc.x;
	StartTrace.y += PostRotLoc.y;
	StartTrace.z += 100;
	EndTrace = StartTrace;
	EndTrace.z -= 200;

	trace_t tr;
	UTIL_TraceLine( StartTrace, EndTrace, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );

	vLocation = tr.endpos;
	vLocation.z += 12;

	WhichActivity = pGroupInstance->m_CurrentNode->m_Activity;

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
CASW_Swarm_Group::CASW_Swarm_Group( KeyValues *kv )
{
	for ( KeyValues *pKey = kv->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
	{
		const char *szKeyName = pKey->GetName();
		//		const char *szValue = pKey->GetString();

		if ( V_stricmp( szKeyName, "Nodes" ) == 0 )
		{
			ParseNodes( pKey );
		}
		else if ( V_stricmp( szKeyName, "NPCs" ) == 0 )
		{
			ParseNPCs( pKey );
		}
	}

	for( int i = 0; i < m_Nodes.Count(); i++ )
	{
		m_Nodes[ i ]->PostLoad( *this );
	}
	for( int i = 0; i < m_NPCs.Count(); i++ )
	{
		m_NPCs[ i ]->PostLoad( *this );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
CASW_Swarm_MovementNode *CASW_Swarm_Group::FindNodeByID( int ID )
{
	for( int i = 0; i < m_Nodes.Count(); i++ )
	{
		if ( m_Nodes[ i ]->GetID() == ID )
		{
			return m_Nodes[ i ];
		}
	}

	return NULL;
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Swarm_Group::ParseNodes( KeyValues *kv )
{
	for ( KeyValues *pKey = kv->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
	{
		const char *szKeyName = pKey->GetName();
		//		const char *szValue = pKey->GetString();

		if ( V_stricmp( szKeyName, "Movement" ) == 0 )
		{
			m_Nodes.AddToTail( new CASW_Swarm_MovementNode( pKey ) );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Swarm_Group::ParseNPCs( KeyValues *kv )
{
	for ( KeyValues *pKey = kv->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
	{
		const char *szKeyName = pKey->GetName();
		//		const char *szValue = pKey->GetString();

		if ( V_stricmp( szKeyName, "NPC" ) == 0 )
		{
			m_NPCs.AddToTail( new CASW_Swarm_NPC( pKey ) );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
void CASW_Swarm_Group::StartGroup( CASW_Director_Swarm *pDirector, int nRotation )
{
	CASW_Swarm_GroupInstance	*pGroupInstance = new CASW_Swarm_GroupInstance( this );

	QAngle Angles( 0, nRotation, 0 );
	AngleMatrix( Angles, pGroupInstance->m_Rotation.As3x4() );

	CASW_Player *pBestPlayer = NULL;
	for ( int i = 0; i < ASW_MAX_READY_PLAYERS; i++ )
	{
		// found a connected player?
		CASW_Player *pOtherPlayer = dynamic_cast< CASW_Player * >( UTIL_PlayerByIndex( i + 1 ) );
		// if they're not connected, skip them
		if ( !pOtherPlayer || !pOtherPlayer->IsConnected() )
		{
			continue;
		}

		pBestPlayer = pOtherPlayer;
		break;
	}

	pGroupInstance->m_ReferencePoint = pBestPlayer->GetAbsOrigin();

	pDirector->AddInstance( pGroupInstance );

#if 0
	for( int i = 0; i < m_NPCs.Count(); i++ )
	{
		m_NPCs[ i ]->Spawn( *this, nRotation );
	}
#endif
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
CASW_Swarm_NPCInstance::~CASW_Swarm_NPCInstance( )
{
	m_SwarmGroupInstance->RemoveReference();
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
bool CASW_Swarm_NPCInstance::GetNextLocation( Vector &vLocation, Activity &WhichActivity )
{
	return m_NPC->GetNextLocation( this, vLocation, WhichActivity );
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
CASW_Swarm_GroupInstance::CASW_Swarm_GroupInstance( CASW_Swarm_Group *pSwarmGroup )
{
	m_SwarmGroup = pSwarmGroup;
	m_flCreationTime = gpGlobals->curtime;

	m_flNextSpawnTime = ( float * )malloc( sizeof( float ) * pSwarmGroup->GetNumNPCs() );
	m_flSpawnInterval = ( float * )malloc( sizeof( float ) * pSwarmGroup->GetNumNPCs() );
	m_nSpawnCount = ( int * )malloc( sizeof( int ) * pSwarmGroup->GetNumNPCs() );
	m_nTotalToSpawn = 0;
	m_ReferenceCount = 0;

	for( int i = 0; i < m_SwarmGroup->GetNumNPCs(); i++ )
	{
		CASW_Swarm_NPC *pNPC = m_SwarmGroup->GetNPC( i );

		m_flNextSpawnTime[ i ] = m_flCreationTime + pNPC->GetSpawnDelay();
		m_nSpawnCount[ i ] = RandomInt( pNPC->GetSpawnMinimum(), pNPC->GetSpawnMaximum() );
		m_nTotalToSpawn += m_nSpawnCount[ i ];
		m_flSpawnInterval[ i ] = pNPC->GetSpawnDuration() / ( float )m_nSpawnCount[ i ];
	}
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
CASW_Swarm_GroupInstance::~CASW_Swarm_GroupInstance( )
{
	free( m_flNextSpawnTime );
	free( m_flSpawnInterval );
	free( m_nSpawnCount );
}


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
bool CASW_Swarm_GroupInstance::HandleFrameUpdate( )
{
	if ( m_nTotalToSpawn == 0 )
	{
		return true;
	}

	for( int i = 0; i < m_SwarmGroup->GetNumNPCs(); i++ )
	{
		if ( m_nSpawnCount[ i ] > 0 && m_flNextSpawnTime[ i ] <= gpGlobals->curtime )
		{
			CASW_Swarm_NPC *pNPC = m_SwarmGroup->GetNPC( i );

			m_nSpawnCount[ i ]--;
			m_nTotalToSpawn--;
			pNPC->Spawn( this );

			float	m_MinTime = m_flSpawnInterval[ i ] / 2.0f;
			float	m_MaxTime = m_MinTime * 2.0f;

			m_flNextSpawnTime[ i ] = gpGlobals->curtime + RandomFloat( m_MinTime, m_MaxTime ); // pNPC->GetSpawnDelay() + 
		}
	}

	return ( m_nTotalToSpawn == 0 );
}
