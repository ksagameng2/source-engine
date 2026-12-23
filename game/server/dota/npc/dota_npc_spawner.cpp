#include "cbase.h"
#include "dota_npc_base.h"
#include "dota_utils.h"
#include "ai_network.h"
#include "ai_networkmanager.h"
#include "ai_initutils.h"
#include "nav_mesh.h"

ConVar dota_spawn_creeps( "dota_spawn_creeps", "1", FCVAR_CHEAT );

#include "dota_npc_spawner.h"
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------

BEGIN_DATADESC( CDOTA_NPCSpawner )
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SpawnNPCFromScript", InputSpawnNPCFromScript ),
	DEFINE_KEYFIELD( m_szNPCScriptName, FIELD_STRING, "NPCScriptName" ),
	DEFINE_KEYFIELD( m_szNPCName, FIELD_STRING, "NPCUniqueName" ),
	DEFINE_KEYFIELD( m_szNPCFirstWaypoint, FIELD_STRING, "NPCFirstWaypoint" ),
	DEFINE_KEYFIELD( m_iSpawnerLane, FIELD_INTEGER,	"spawner_lane" ),
END_DATADESC()

BEGIN_ENT_SCRIPTDESC( CDOTA_NPCSpawner, CBaseEntity, "npc_dota_spawner" )
//DEFINE_SCRIPTFUNC( SpawnUnitFromScript, "" )
DEFINE_SCRIPTFUNC( GetSpawnerLane, "" )
END_SCRIPTDESC()

LINK_ENTITY_TO_CLASS( npc_dota_spawner, CDOTA_NPCSpawner );
LINK_ENTITY_TO_CLASS( npc_dota_spawner_good_top, CDOTA_NPCSpawner );
LINK_ENTITY_TO_CLASS( npc_dota_spawner_good_mid, CDOTA_NPCSpawner );
LINK_ENTITY_TO_CLASS( npc_dota_spawner_good_bot, CDOTA_NPCSpawner );
LINK_ENTITY_TO_CLASS( npc_dota_spawner_bad_top, CDOTA_NPCSpawner );
LINK_ENTITY_TO_CLASS( npc_dota_spawner_bad_mid, CDOTA_NPCSpawner );
LINK_ENTITY_TO_CLASS( npc_dota_spawner_bad_bot, CDOTA_NPCSpawner );

void CDOTA_NPCSpawner::Spawn( void )
{
	BaseClass::Spawn();
}

int CDOTA_NPCSpawner::GetSpawnerLane( void )
{
	return m_iSpawnerLane;
}

void CDOTA_NPCSpawner::Precache( void )
{
	BaseClass::Precache();
}

CDOTA_BaseNPC *CDOTA_NPCSpawner::SpawnUnitFromScript( const char *pszScriptName )
{
	if ( !dota_spawn_creeps.GetBool() )
		return NULL;

	CDOTA_BaseNPC *pNPC = DOTA_Character_ScriptSpawn( pszScriptName, GetAbsOrigin() );

	if ( pNPC )
	{
		Vector vReturnPosition;

		if ( FindClearSpaceForUnit( pNPC, GetAbsOrigin() + Vector( 0, 0, 512 ), vReturnPosition ) )
		{
			pNPC->SetAbsOrigin( vReturnPosition );
			pNPC->SetInitialGoalEntity( gEntList.FindEntityByName( NULL, m_szNPCFirstWaypoint ) );
		}

		return pNPC ;
	}

	return NULL;
}

void CDOTA_NPCSpawner::InputSpawnNPCFromScript( inputdata_t &inputdata )
{
	if ( !dota_spawn_creeps.GetBool() )
		return;

	for( int i = 0; i < inputdata.value.Int(); i++ )
	{
		Vector vReturnPosition;

		CDOTA_BaseNPC *pNPC = DOTA_Character_ScriptSpawn( STRING( m_szNPCScriptName ), GetAbsOrigin() );

		if ( pNPC )
		{
			if ( FindClearSpaceForUnit( pNPC, GetAbsOrigin() + Vector( 0, 0, 512 ), vReturnPosition ) )
			{
				pNPC->SetAbsOrigin( vReturnPosition );
				pNPC->SetInitialGoalEntity( gEntList.FindEntityByName( NULL, m_szNPCFirstWaypoint ) );
			}
		}
	}
}


CON_COMMAND_F( dota_move_to, "Give a unit a goal path_corner name.", FCVAR_CHEAT )
{
	if ( args.ArgC() < 2 )
	{
		Msg( "%s <path_corner name>\n", args.Arg(0) );
		return;
	}

	CBaseEntity *entity = UTIL_GetCommandClient() ? UTIL_GetCommandClient()->FindPickerEntity() : NULL;

	if ( entity )
	{
		CDOTA_BaseNPC *unit = ToDOTABaseNPC( entity );
		if ( unit )
		{
			unit->OnCommandApproach( gEntList.FindEntityByName( NULL, args.Arg(1) ) );
			Msg( "Unit approaching %s\n", args.Arg(1) );
		}
	}
}
