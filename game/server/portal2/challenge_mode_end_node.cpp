//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
//===============================================================================

#include "cbase.h"

#include "portal_ui_controller.h"
#include "portal_mp_gamerules.h"
#include "particle_parse.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define CHALLENGE_MODE_END_NODE_MODEL_NAME "models/props/stopwatch_finish_line.mdl"

//Finish Line skins
enum FinishLineSkins_t
{
	FINISH_LINE_NO_COLOR_SKIN = 0,
	FINISH_LINE_BLUE_COLOR_SKIN = 1,
	FINISH_LINE_ORANGE_COLOR_SKIN = 2,
	FINISH_LINE_BOTH_COLORS_SKIN = 3,
};


extern ConVar sv_bonus_challenge;

class CChallengeModeEndNode : public CBaseAnimating
{
	DECLARE_CLASS( CChallengeModeEndNode, CBaseAnimating );
	DECLARE_DATADESC();
public:
	CChallengeModeEndNode( void );
	virtual void Spawn( void );
	virtual void Precache( void );

	virtual void StartTouch( CBaseEntity *pOther );
	void SetFake( bool bFake ) { m_bFake = bFake; }

private:
	void SetNodeSkin( void );
	bool m_bBluePlayerTouched;
	bool m_bOrangePlayerTouched;
	bool m_bFake;
};


//-----------------------------------------------------------------------------
// The positions of the challenge mode end node for each map
//-----------------------------------------------------------------------------
class CChallengeModeEndNodeKeys : public CAutoGameSystem
{
public:
	CChallengeModeEndNodeKeys( char const *name );
	virtual bool Init( void );

	virtual void LevelInitPostEntity( void );
	virtual bool LoadNodePositions();

private:
	KeyValues *m_pPreloadedNodePositionKeys;
};


BEGIN_DATADESC( CChallengeModeEndNode )
END_DATADESC()

LINK_ENTITY_TO_CLASS( challenge_mode_end_node, CChallengeModeEndNode );


CChallengeModeEndNode::CChallengeModeEndNode( void )
				: m_bBluePlayerTouched( false ),
				  m_bOrangePlayerTouched( false ),
				  m_bFake( false )
{
}


void CChallengeModeEndNode::Spawn( void )
{
	Precache();
	SetModelName( MAKE_STRING(CHALLENGE_MODE_END_NODE_MODEL_NAME) );
	KeyValue( "model", CHALLENGE_MODE_END_NODE_MODEL_NAME );
	SetModel( CHALLENGE_MODE_END_NODE_MODEL_NAME );

	SetNodeSkin();

	SetSolid( SOLID_VPHYSICS );
	SetSolidFlags( FSOLID_NOT_SOLID | FSOLID_TRIGGER );
	SetCollisionGroup( COLLISION_GROUP_PLAYER );

	//HACKHACK: Increase the size of the finish line for the finale map as the player might not always hit it
	if( !V_strcmp( STRING( gpGlobals->mapname ), "sp_a4_finale4" ) )
	{
		SetSolid( SOLID_BBOX );
		SetSize( Vector( -100.0f, -100.0f, -100.0f ), Vector( 100.0f, 100.0f, 100.0f ) );
	}
	//HACKHACK: Also increase the size of the finish line for the final coop map so players can't trigger the ending sequence
	else if( !V_strcmp( STRING( gpGlobals->mapname ), "mp_coop_paint_longjump_intro" ) )
	{
		SetSolid( SOLID_BBOX );
		SetSize( Vector( -300.0f, -175.0f, -300.0f ), Vector( 300.0f, 200.0f, 300.0f ) );
	}
	//HACKHACK: Also increase the size of the finish line for the final DLC coop map so players can't trigger the ending sequence
	else if( !V_strcmp( STRING( gpGlobals->mapname ), "mp_coop_paint_crazy_box" ) )
	{
		SetSolid( SOLID_BBOX );
		SetSize( Vector( -200.0f, -200.0f, -200.0f ), Vector( 200.0f, 200.0f, 200.0f ) );
	}

	BaseClass::Spawn();
}


void CChallengeModeEndNode::Precache( void )
{
	BaseClass::Precache();
	PrecacheModel( CHALLENGE_MODE_END_NODE_MODEL_NAME );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard01" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard02" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard03" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard04" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard06" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard08" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard09" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard10" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard11" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard14" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard15" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard17" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard18" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard19" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard21" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard22" );
	CBaseEntity::PrecacheScriptSound( "glados.dlc1_leaderboard23" );
	CBaseEntity::PrecacheScriptSound( "ScriptedSequence.SadHorn" );
	PrecacheParticleSystem( "confetti" );
}


void CChallengeModeEndNode::SetNodeSkin( void )
{
	if( m_bOrangePlayerTouched && m_bBluePlayerTouched )
	{
		m_nSkin = FINISH_LINE_NO_COLOR_SKIN;
	}
	else if( m_bOrangePlayerTouched )
	{
		m_nSkin = FINISH_LINE_BLUE_COLOR_SKIN;
	}
	else if( m_bBluePlayerTouched )
	{
		m_nSkin = FINISH_LINE_ORANGE_COLOR_SKIN;
	}
	else
	{
		m_nSkin = FINISH_LINE_BOTH_COLORS_SKIN;
	}
}

void CChallengeModeEndNode::StartTouch( CBaseEntity *pOther )
{
	if( pOther->IsPlayer() )
	{
		if ( m_bFake )
		{
			EmitSound( "ScriptedSequence.SadHorn" );
			EmitSound( "ScriptedSequence.SadHorn" );
			EmitSound( "ScriptedSequence.SadHorn" );
			DispatchParticleEffect( "confetti", GetAbsOrigin() + Vector( 0.0f, 0.0f, 128.0f), GetAbsAngles() );
			DispatchParticleEffect( "confetti", GetAbsOrigin() + Vector( 64.0f, 64.0f, 64.0f), GetAbsAngles() );
			DispatchParticleEffect( "confetti", GetAbsOrigin() + Vector( 64.0f, -64.0f, 64.0f), GetAbsAngles() );
			DispatchParticleEffect( "confetti", GetAbsOrigin() + Vector( -64.0f, -64.0f, 64.0f), GetAbsAngles() );
			DispatchParticleEffect( "confetti", GetAbsOrigin() + Vector( -64.0f, 64.0f, 64.0f), GetAbsAngles() );
			UTIL_Remove( this );
			return;
		}

		bool bLevelComplete = false;
		//Coop
		if( GameRules()->IsMultiplayer() )
		{
			if( pOther->GetTeamNumber() == TEAM_RED )
			{
				m_bOrangePlayerTouched = true;
			}
			else if( pOther->GetTeamNumber() == TEAM_BLUE )
			{
				m_bBluePlayerTouched = true;
			}

			SetNodeSkin();

			if( m_bBluePlayerTouched && m_bOrangePlayerTouched )
			{
				bLevelComplete = true;
			}
		}
		//Single player
		else
		{
			bLevelComplete = true;
		}
		
		if( bLevelComplete )
		{
			// Make the glados entity shut up
			CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, "@glados" );
			if ( pEntity )
			{
				pEntity->Remove();
			}

			g_portal_ui_controller.OnLevelEnd();
			UTIL_Remove( this );
		}
	}
}


//-----------------------------------------------------------------------------
// Singleton instance
//-----------------------------------------------------------------------------
CChallengeModeEndNodeKeys g_ChallengeModeEndNodeKeys( "CChallengeModeEndNodeKeys" );


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CChallengeModeEndNodeKeys::CChallengeModeEndNodeKeys( char const *name )
			: CAutoGameSystem( name ),
			  m_pPreloadedNodePositionKeys( NULL )
{
}


//-----------------------------------------------------------------------------
// Purpose: Initialization
//-----------------------------------------------------------------------------
bool CChallengeModeEndNodeKeys::Init( void )
{
	LoadNodePositions();
	return true;
}

bool CChallengeModeEndNodeKeys::LoadNodePositions()
{
	/*if ( m_pPreloadedNodePositionKeys )
	{
		m_pPreloadedNodePositionKeys->deleteThis();
		m_pPreloadedNodePositionKeys = NULL;
	}*/

	bool bLoadSuccessful = true;

	if ( m_pPreloadedNodePositionKeys == NULL )
	{
		const char *pszKeyFileName = "scripts/challenge_mode_end_node_positions.txt";
		m_pPreloadedNodePositionKeys = new KeyValues( "challenge_mode_end_node_positions" );
		bLoadSuccessful = m_pPreloadedNodePositionKeys->LoadFromFile( filesystem, pszKeyFileName, "MOD" );
	}

	if ( !bLoadSuccessful )
	{
		m_pPreloadedNodePositionKeys->deleteThis();
		m_pPreloadedNodePositionKeys = NULL;
	}
	
	return bLoadSuccessful;
}


Vector GetVectorFromString( const char *pszString )
{
	Vector vecPos = vec3_origin;
	CUtlStringList posString;
	V_SplitString( pszString, " ", posString );

	//There should only be 3 elements
	if( posString.Count() == 3 )
	{
		for( int i = 0; i < 3; ++i )
		{
			vecPos[i] = V_atof( posString[i] );
		}
	}

	posString.PurgeAndDeleteElements();

	return vecPos;
}


struct ChallengeNodeData_t
{
	const char* m_pMapName;
	Vector m_vPosition;
	QAngle m_qAngles;
};

ChallengeNodeData_t g_ChallengeNodeData[] = 
{
#define CFG( mapname, posX, posY, posZ, angX, angY, angZ ) { #mapname, Vector( posX, posY, posZ ), QAngle( angX, angY, angZ ) },
#include "xlast_portal2/inc_challenge_mode_end_node_positions.inc"
#undef CFG
};


static bool GetChallengeNodeData( const char* szMapName, ChallengeNodeData_t& data )
{
	int count = ARRAYSIZE( g_ChallengeNodeData );
	for ( int i=0; i<count; ++i )
	{
		if ( !V_stricmp( szMapName, g_ChallengeNodeData[i].m_pMapName ) )
		{
			data = g_ChallengeNodeData[i];
			return true;
		}
	}

	AssertMsg1( 0, "GetChallengeNodeData: Can't find %s", szMapName );
	return false;
}


//-----------------------------------------------------------------------------
// Purpose: Creates the challenge mode end node at the pre-defined position
//-----------------------------------------------------------------------------
void CChallengeModeEndNodeKeys::LevelInitPostEntity( void )
{
	//Do nothing if not in challenge mode
	if( !sv_bonus_challenge.GetBool() )
	{
		return;
	}

	const char* szMapName = STRING( gpGlobals->mapname );
	
	

	ChallengeNodeData_t data;
	if ( GetChallengeNodeData( szMapName, data ) )
	{
		//Try to create the end node
		CBaseEntity *pEndNode = CreateEntityByName( "challenge_mode_end_node" );
		if( !pEndNode )
		{
			DevMsg( "Failed to create the challenge mode end node!\n" );
			return;
		}

		//Move in to position and spawn
		pEndNode->SetAbsOrigin( data.m_vPosition );
		pEndNode->SetAbsAngles( data.m_qAngles );
		DispatchSpawn( pEndNode );

		if ( !V_strcmp( szMapName, "sp_a2_bts1" ) )
		{
			// Lead them in to glados's trap again with a fake finish line!
			CChallengeModeEndNode *pFakeNode = static_cast< CChallengeModeEndNode* >( CreateEntityByName( "challenge_mode_end_node" ) );
			if( !pFakeNode )
			{
				DevMsg( "Failed to create the challenge mode end node!\n" );
				return;
			}

			//Move in to position and spawn
			pFakeNode->SetAbsOrigin( Vector( 400.0f, 150.0f, 0.0f ) );
			pFakeNode->SetAbsAngles( QAngle( 0.0f, 90.0f, 0.0f ) );
			pFakeNode->SetFake( true );
			DispatchSpawn( pFakeNode );
			pFakeNode->SetSolid( SOLID_BBOX );
			pFakeNode->SetSize( Vector( -150.0f, -150.0f, -150.0f ), Vector( 150.0f, 150.0f, 150.0f ) );
		}
	}
}

CON_COMMAND( sv_reload_node_position_keys, "Reloads node positions for challenge mode finish lines." )
{
	// Reload server side captions
	g_ChallengeModeEndNodeKeys.LoadNodePositions();
}
