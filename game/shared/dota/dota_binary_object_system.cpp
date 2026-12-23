//========= Copyright © 1996-2009, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#include "cbase.h"
#include "vcollide_parse.h"
#include "mapentities_shared.h"
#include "igamesystem.h"
#include "dota_gamerules.h"
#include "dota_shareddefs.h"
#include "usermessages.h"

#ifdef DOTA_SERVER_DLL
#include "ai_basenpc.h"
#include "ai_localnavigator.h"
#include "ai_network.h"
#include "ai_node.h"
#include "ai_link.h"

#else

#include "dota\c_dota_tree.h"

#endif

#include "dota_binary_object_system.h"


CDOTA_BinaryObjectSystem g_CDOTA_BinaryObjectSystem;


#ifdef DOTA_SERVER_DLL


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
CDOTA_BinaryObject::CDOTA_BinaryObject( ) :
	CBaseEntity( true )
{
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObject::Spawn( void )
{
	g_CDOTA_BinaryObjectSystem.RegisterServerObject( this );

	m_bDirty = true;
	m_bActive = true;
	m_bLastActive = m_bActive;

	BaseClass::Spawn();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObject::SetActive( bool bActive, bool bCheckDirty )
{
	m_bActive = bActive;

	g_CDOTA_BinaryObjectSystem.SetServerObjectDirty( this );
}


#else


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void C_DOTA_BinaryObject::Spawn( void )
{
	g_CDOTA_BinaryObjectSystem.RegisterClientObject( this );

	m_bActive = true;

	DontRecordInTools();
	CreateShadow();
	SetCycle( 0.0 );

	SetPlaybackRate( 1.0 );
	ForceClientSideAnimationOn();
	SetPredictable( false );

	BaseClass::Spawn();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
static void MsgFunc_BOS_InitalUpdate( bf_read &msg )
{
	g_CDOTA_BinaryObjectSystem.InitialUpdate( msg );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
static void MsgFunc_BOS_DirtyUpdate( bf_read &msg )
{
	g_CDOTA_BinaryObjectSystem.DirtyUpdate( msg );
}


#endif // #ifdef DOTA_SERVER_DLL


#ifdef DOTA_SERVER_DLL

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
CDOTA_BinaryObjectSystem::CDOTA_BinaryObjectSystem() : 
	CAutoGameSystemPerFrame( "DOTA_BinaryObjectSystem" )
{
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
bool CDOTA_BinaryObjectSystem::Init( )
{
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::LevelInitPreEntity() 
{
	m_nNextID = 0;
	
	m_BinaryObjects.RemoveAll();
	m_DirtyServerObjects.RemoveAll();
	m_AOE.RemoveAll();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::FrameUpdatePostEntityThink()
{
	DirtyUpdate();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
int	CDOTA_BinaryObjectSystem::RegisterServerObject( CDOTA_BinaryObject *pEntity )
{
	Assert( m_nNextID <= MAX_BINARY_OBJECT_ID );

	m_BinaryObjects.AddToTail( pEntity );
	pEntity->SetBinaryID( m_nNextID );

	return m_nNextID++;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::SetServerObjectDirty( CDOTA_BinaryObject *pEntity )
{
	if ( pEntity->IsDirty() )
	{	// we are already dirty, so we are on the dirty list, so ignore
		return;
	}

	pEntity->SetDirty();

	m_DirtyServerObjects.AddToTail( pEntity );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::InitialUpdate( CBasePlayer *pPlayer )
{
	CSingleUserRecipientFilter	Filter( pPlayer );

	Filter.MakeReliable();

	UserMessageBegin( Filter, "BOS_InitalUpdate" );
	WRITE_WORD( m_BinaryObjects.Count() );
	for( int i = 0; i < m_BinaryObjects.Count(); i++ )
	{
		WRITE_BOOL( m_BinaryObjects[ i ]->IsActive() );
		m_BinaryObjects[ i ]->ClearDirty();
	}
	MessageEnd();

}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::DirtyUpdate( )
{
	int nUpdateCount = 0;

	for( int i = 0; i < m_DirtyServerObjects.Count(); i++ )
	{
		if ( m_DirtyServerObjects[ i ]->WasActive() != m_DirtyServerObjects[ i ]->IsActive() )
		{
			nUpdateCount++;
		}
	}

	if ( nUpdateCount == 0 && m_AOE.Count() == 0 )
	{
		m_DirtyServerObjects.RemoveAll();
		return;
	}

	CBroadcastRecipientFilter	Filter;

	Filter.MakeReliable();

	UserMessageBegin( Filter, "BOS_DirtyUpdate" );

	// write the AOE's
	Assert( m_AOE.Count() <= 255 );	// more then 255 won't fit in the byte below
	WRITE_BYTE( m_AOE.Count() );
	for( int i = 0; i < m_AOE.Count(); i++ )
	{
		WRITE_BOOL( m_AOE[ i ]->m_bActive );
		WRITE_BYTE( m_AOE[ i ]->m_nCount );
		for( int j = 0; j < m_AOE[ i ]->m_nCount; j++ )
		{
			WRITE_VEC3COORD( m_AOE[ i ]->m_vPositions[ j ] );
		}
	}

	// write individual updates
	WRITE_WORD( nUpdateCount );
	for( int i = 0; i < m_DirtyServerObjects.Count(); i++ )
	{
		if ( m_DirtyServerObjects[ i ]->WasActive() != m_DirtyServerObjects[ i ]->IsActive() )
		{	
			WRITE_UBITLONG( m_DirtyServerObjects[ i ]->GetBinaryID(), MAX_BINARY_OBJECT_ID_BITS );
			WRITE_BOOL( m_DirtyServerObjects[ i ]->IsActive() );	// is this necessary?  can the client derive this state change reliably?
		}
		m_DirtyServerObjects[ i ]->ClearDirty();
	}
	MessageEnd();

	m_AOE.RemoveAll();
	m_DirtyServerObjects.RemoveAll();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::FrameUpdatePreEntityThink()
{
	for ( int i = 0; i < m_PendingActivates.Count(); i++ )
	{
		if ( m_PendingActivates[i].fTime < gpGlobals->curtime )
		{
			CBaseEntity *pEntity = m_PendingActivates[i].hEntity;
			CDOTA_BinaryObject *pBinaryEntity = dynamic_cast< CDOTA_BinaryObject * >( pEntity );

			if ( pBinaryEntity )
			{
				pBinaryEntity->SetActive( true );
			}

			m_PendingActivates.Remove( i );
			i--;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::ActivateIn( CDOTA_BinaryObject *pEntity, float fTime )
{
	TDOTA_PendingActivate newPendingActivate;

	newPendingActivate.hEntity = pEntity;
	newPendingActivate.fTime = gpGlobals->curtime + fTime;

	m_PendingActivates.AddToTail( newPendingActivate );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CC_BOS_ServerTest( void )
{
	Vector	vData[ 4 ];

	vData[ 0 ].Init( 0.0f, 0.0f, 0.0f );
	vData[ 1 ].Init( 0.0f, 1000.0f, 0.0f );
	vData[ 2 ].Init( 2000.0f, 1000.0f, 0.0f );
	vData[ 3 ].Init( 2000.0f, 0.0f, 0.0f );
	g_CDOTA_BinaryObjectSystem.AreaOfEffect( 0, 4, vData );
}

static ConCommand fow_client_debug( "bos_server_test", CC_BOS_ServerTest, "binary object system test", FCVAR_CHEAT );


#else

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
CDOTA_BinaryObjectSystem::CDOTA_BinaryObjectSystem() : 
	CAutoGameSystem( "DOTA_BinaryObjectSystem" )
{
	m_GotInitalUpdate = false;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
bool CDOTA_BinaryObjectSystem::Init( )
{
	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::LevelInitPreEntity() 
{
	usermessages->HookMessage( "BOS_InitalUpdate", MsgFunc_BOS_InitalUpdate );
	usermessages->HookMessage( "BOS_DirtyUpdate", MsgFunc_BOS_DirtyUpdate );

	m_nNextID = 0;

	m_BinaryObjects.RemoveAll();
	m_GotInitalUpdate = false;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
int	CDOTA_BinaryObjectSystem::RegisterClientObject( C_DOTA_BinaryObject *pEntity )
{
	m_BinaryObjects.AddToTail( pEntity );
	pEntity->SetBinaryID( m_nNextID );

	return m_nNextID++;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::InitialUpdate( bf_read &msg )
{
	int nCount = msg.ReadWord();

	if ( nCount != m_BinaryObjects.Count() )
	{
		Error( "BOS_InitalUpdate: Server %d != Client %d\n", nCount, m_BinaryObjects.Count() );
	}

	for( int i = 0; i < nCount; i++ )
	{
		m_BinaryObjects[ i ]->SetActive( ( msg.ReadOneBit() != 0 ) );
	}

	m_GotInitalUpdate = true;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::DirtyUpdate( bf_read &msg )
{
	if ( m_GotInitalUpdate == false )
	{
		return;
	}

	// read the AOE's
	int nCount = msg.ReadByte();
	for( int i = 0; i < nCount; i++ )
	{
		bool	bActive = msg.ReadOneBit() != 0;
		int		nVecCount = msg.ReadByte();
		Vector	*vPositions = ( Vector * )stackalloc( sizeof( Vector ) * nVecCount );
		for( int j = 0; j < nVecCount; j++ )
		{
			msg.ReadBitVec3Coord( vPositions[ j ] );
		}
		AreaOfEffect( bActive, nVecCount, vPositions );
	}

	// read individual updates
	nCount = msg.ReadWord();
	for( int i = 0; i < nCount; i++ )
	{
		int nIndex = msg.ReadUBitLong( MAX_BINARY_OBJECT_ID_BITS );
		m_BinaryObjects[ nIndex ]->SetActive( ( msg.ReadOneBit() != 0 ) );
	}
}

#endif // #ifdef DOTA_SERVER_DLL


// common routines to both server and client


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::LevelInitPostEntity()
{
	ParseAllEntities( engine->GetMapEntitiesString() );
}


#if 0
//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::LevelShutdownPostEntity()
{
}
#endif


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
const char *CDOTA_BinaryObjectSystem::ParseEntity( const char *pEntData )
{
	CEntityMapData entData( (char*)pEntData );
	char className[MAPKEY_MAXLENGTH];

	if (!entData.ExtractValue("classname", className))
	{
		Error( "classname missing from entity!\n" );
	}

	if ( !Q_strcmp( className, "ent_dota_tree" ) )
	{
#ifdef DOTA_SERVER_DLL

#else

		C_DOTA_Tree *pTemp = new C_DOTA_Tree;
		pTemp->ParseMapData( &entData );
		pTemp->Spawn();

#endif

		return entData.CurrentBufferPosition();
	}

	// Just skip past all the keys.
	char keyName[MAPKEY_MAXLENGTH];
	char value[MAPKEY_MAXLENGTH];
	if ( entData.GetFirstKey(keyName, value) )
	{
		do 
		{
		} 
		while ( entData.GetNextKey(keyName, value) );
	}

	//
	// Return the current parser position in the data block
	//
	return entData.CurrentBufferPosition();
}


//-----------------------------------------------------------------------------
// Purpose: Only called on BSP load. Parses and spawns all the entities in the BSP.
// Input  : pMapData - Pointer to the entity data block to parse.
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::ParseAllEntities(const char *pMapData)
{
	int nEntities = 0;

	char szTokenBuffer[MAPKEY_MAXLENGTH];

	//
	//  Loop through all entities in the map data, creating each.
	//
	for ( ; true; pMapData = MapEntity_SkipToNextEntity(pMapData, szTokenBuffer) )
	{
		//
		// Parse the opening brace.
		//
		char token[MAPKEY_MAXLENGTH];
		pMapData = MapEntity_ParseToken( pMapData, token );

		//
		// Check to see if we've finished or not.
		//
		if (!pMapData)
			break;

		if (token[0] != '{')
		{
			Error( "MapEntity_ParseAllEntities: found %s when expecting {", token);
			continue;
		}

		//
		// Parse the entity and add it to the spawn list.
		//

		pMapData = ParseEntity( pMapData );

		nEntities++;
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output :	
//-----------------------------------------------------------------------------
void CDOTA_BinaryObjectSystem::AreaOfEffect( bool bActive, int nCount, Vector *vPositions )
{
	int		nFound = 0;

	Assert( nCount >= 3 );		// 2 points or less are not supported ( doubt you'll want a 2 point line to cut the world in half here )

	Vector	*Planes = ( Vector * )stackalloc( nCount * sizeof( Vector ) );
	for( int i = 0; i < nCount; i++ )
	{	// turn these points into 2d planes.  z axis is ignored!
		Vector2D	vStart( vPositions[ i ].x, vPositions[ i ].y );
		Vector2D	vEnd( vPositions[ ( i + 1 ) % nCount ].x, vPositions[ ( i + 1 ) % nCount ].y );
		Vector2D	vDiff = vEnd - vStart;
		float		flLen = vDiff.Length();
		
		vDiff /= flLen;

		Planes[ i ].x = vDiff.y;
		Planes[ i ].y = -vDiff.x;
		Planes[ i ].z = DotProduct2D( ( const Vector2D & )Planes[ i ], vStart );
	}

	for( int i = 0; i < m_BinaryObjects.Count(); i++ )
	{
		Vector	vLoc = m_BinaryObjects[ i ]->GetAbsOrigin();

		int j;

		for( j = 0; j < nCount; j++ )
		{
			float	flDist = DotProduct2D( ( const Vector2D & )Planes[ j ], ( const Vector2D & )vLoc );

			if ( flDist < Planes[ j ].z )
			{
				break;
			}
		}

		if ( j >= nCount )
		{
			m_BinaryObjects[ i ]->SetActive( bActive, false );
			nFound++;
		}
	}

#ifdef DOTA_SERVER_DLL
	if ( nFound > 0 )
	{	// if on the server we didn't find any objects within the area, then don't bother telling the client about it
		int					nVectorSize = ( sizeof( Vector ) * nCount );
		TDOTA_AreaOfEffect *pAOE = ( TDOTA_AreaOfEffect * )malloc( sizeof( TDOTA_AreaOfEffect ) + nVectorSize - sizeof ( Vector ) );

		pAOE->m_bActive = bActive;
		pAOE->m_nCount = nCount;
		memcpy( pAOE->m_vPositions, vPositions, nVectorSize );

		m_AOE.AddToTail( pAOE );
	}
#endif // #ifdef DOTA_SERVER_DLL
}
