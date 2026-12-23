#include "cbase.h"
#include "asw_arena.h"
#include "asw_gamerules.h"
#include "asw_game_resource.h"
#include "asw_marine_resource.h"
#include "asw_marine.h"
#include "asw_meatbug.h"
#include "asw_weapon.h"
#include "ai_network.h"
#include "ai_networkmanager.h"
#include "ai_node.h"
#include "asw_item_crate.h"
#include "asw_director.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar asw_arena( "asw_arena", "0", FCVAR_CHEAT, "Will spawn waves of enemies (requires appropriate test map)" );
ConVar asw_arena_quantity_scale( "asw_arena_quantity_scale", "1.0", FCVAR_CHEAT, "Scales number of aliens spawned in arena mode" );
ConVar asw_arena_shuffle_walls( "asw_arena_shuffle_walls", "3", FCVAR_CHEAT, "Shuffle walls after how many waves?" );
ConVar asw_arena_wall_density_min( "asw_arena_wall_density_min", "0.0", FCVAR_CHEAT, "Max density of random wall brushes in arena mode" );
ConVar asw_arena_wall_density_max( "asw_arena_wall_density_max", "0.7", FCVAR_CHEAT, "Max density of random wall brushes in arena mode" );
ConVar asw_arena_waves_per_difficulty( "asw_arena_waves_per_difficulty", "3", FCVAR_CHEAT, "How many waves before difficulty ramps up" );
ConVar asw_arena_refill_ammo( "asw_arena_refill_ammo", "0", FCVAR_CHEAT, "Arena mode refills marine's ammo each wave" );
ConVar asw_arena_random_crates( "asw_arena_random_crates", "12", FCVAR_CHEAT, "Arena mode will spawn this many random crates every 3 waves" );

CASW_Arena g_ASWArena;
CASW_Arena* ASWArena() { return &g_ASWArena; }

CASW_Arena::CASW_Arena( void ) : CAutoGameSystemPerFrame( "CASW_Arena" )
{
	InitArenaAlienTypes();
}

CASW_Arena::~CASW_Arena()
{
	m_ArenaAliens.PurgeAndDeleteElements();
}

bool CASW_Arena::Init()
{
	m_ArenaRestTimer.Invalidate();
	m_ArenaCheckTimer.Invalidate();
	m_ArenaShuffleWallsTimer.Invalidate();
	m_bStartedArenaMode = false;
	m_iArenaWave = 0;

	return true;
}

void CASW_Arena::Shutdown()
{

}

void CASW_Arena::LevelInitPreEntity()
{
	asw_arena.SetValue( Q_strnicmp( STRING(gpGlobals->mapname), "aiarena", 7 ) ? "0" : "1" );
	Init();
}

void CASW_Arena::LevelInitPostEntity()
{
	if ( asw_arena.GetBool() )
	{
		SpawnRandomItemCrates();		// start with some crates
	}
}

void CASW_Arena::FrameUpdatePostEntityThink()
{
	// only think when we're in-game
	if ( !ASWGameRules() || ASWGameRules()->GetGameState() != ASW_GS_INGAME )
		return;

	if ( asw_arena.GetBool() )
	{
		UpdateArena();
	}
}

void CASW_Arena::InitArenaAlienTypes()
{
	m_ArenaAliens.PurgeAndDeleteElements();
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_drone",			5, 10 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_drone_jumper",	5, 10 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_shield_bug",		1, 3 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_mortar_bug",		1, 5 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_parasite",		1, 5 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_harvester",		1, 6 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_meatbug",		3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_meatbug_fast",	3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_meatbug_large",	3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_boomer",			3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_boomer_fast",	3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_blob_tiny",		3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_ranger",			3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_antlion",		3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_headcrab",		3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_headcrab_fast",	3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_headcrab_poison",3, 8 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_antlion_guard",	1, 1 ) );
	m_ArenaAliens.AddToTail( new CASW_ArenaAlien( "asw_combine",1, 1 ) );
}

void CASW_Arena::UpdateArena()
{
	// has arena mode just been turned on?
	if ( !m_bStartedArenaMode )
	{
		for ( int i=0; i< m_ArenaAliens.Count(); i++ )
		{
			UTIL_PrecacheOther( m_ArenaAliens[i]->m_szAlienClass );
		}
		m_bStartedArenaMode = true;
		m_ArenaRestTimer.Start( 3.0f );
	}

	if ( m_ArenaShuffleWallsTimer.HasStarted() && m_ArenaShuffleWallsTimer.IsElapsed() )
	{
		TeleportPlayersToSpawn();
		ShuffleArenaWalls();
		m_ArenaShuffleWallsTimer.Invalidate();
		m_ArenaRestTimer.Start( 2.5f );

		// make the aliens get stronger every 3 waves
		ASWGameRules()->m_iMissionDifficulty += 1;

		if ( asw_arena_random_crates.GetInt() > 0 )
		{
			SpawnRandomItemCrates();
		}
	}

	if ( m_ArenaRestTimer.HasStarted() && m_ArenaRestTimer.IsElapsed() )
	{
		SpawnArenaWave();
		m_ArenaRestTimer.Invalidate();
	}

	if ( m_ArenaCheckTimer.HasStarted() && m_ArenaCheckTimer.IsElapsed() )
	{
		// count live aliens
		CBaseEntity* pEntity = NULL;
		int iAliens = 0;
		while ((pEntity = gEntList.NextEnt( pEntity )) != NULL)
		{
			if ( pEntity && pEntity->IsNPC() && pEntity->Classify() != CLASS_ASW_MARINE && pEntity->GetHealth() > 0 )
				iAliens++;
		}

		if ( iAliens <= 0 && !m_ArenaRestTimer.HasStarted() && !m_ArenaShuffleWallsTimer.HasStarted() )
		{
			if ( asw_arena_refill_ammo.GetBool() )
			{
				RefillMarineAmmo();	
			}

			if ( asw_arena_shuffle_walls.GetInt() > 0 && ( m_iArenaWave % asw_arena_shuffle_walls.GetInt() ) == 0 && ( m_iArenaWave != 0 ) )
			{
				UTIL_CenterPrintAll( UTIL_VarArgs("Wave %d clear!\nThe arena is changing...", m_iArenaWave ) );
				m_ArenaShuffleWallsTimer.Start( 5.0f );
			}
			else
			{
				UTIL_CenterPrintAll( UTIL_VarArgs("Wave %d clear!", m_iArenaWave ) );
				m_ArenaRestTimer.Start( RandomFloat( 8, 12 ) );
			}

			m_ArenaCheckTimer.Invalidate();
		}	
	}
}

void CASW_Arena::RefillMarineAmmo()
{
	CASW_Game_Resource *pGameResource = ASWGameResource();
	for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
	{
		if (pGameResource->GetMarineResource(i) != NULL && pGameResource->GetMarineResource(i)->GetMarineEntity())
		{
			CASW_Marine *pMarine = pGameResource->GetMarineResource(i)->GetMarineEntity();
			for (int k=0;k<CASW_Marine::MAX_MARINE_CARRIED_WEAPONS;k++)
			{
				CASW_Weapon *pWeapon = pMarine->GetASWWeapon(k);
				if (!pWeapon)
					continue;

				// refill bullets in the gun
				pWeapon->m_iClip1 = pWeapon->GetMaxClip1();
				pWeapon->m_iClip2 = pWeapon->GetMaxClip2();

				// give the marine a load of ammo of that type
				pMarine->GiveAmmo(10000, pWeapon->GetPrimaryAmmoType());
				pMarine->GiveAmmo(10000, pWeapon->GetSecondaryAmmoType());
			}
		}
	}
}

void CASW_Arena::SpawnArenaWave()
{
	if ( !ASWDirector() )
		return;

	if ( ASWGameRules() )
	{
		ASWGameRules()->BroadcastSound( "Spawner.Horde" );
	}

	// find the 4 corridor spawn points
	CUtlVector<CBaseEntity*> arenaSpawns[4];
	int arenaSpawnsUsed[4];
	memset( arenaSpawnsUsed, 0, sizeof( arenaSpawnsUsed ) );

	CBaseEntity* pEntity = NULL;
	while ((pEntity = gEntList.FindEntityByClassname( pEntity, "info_target" )) != NULL)
	{
		if ( !stricmp( STRING( pEntity->GetEntityName() ), "Spawn_Front" ) )
		{
			arenaSpawns[0].AddToTail( pEntity );
		}
		else if ( !stricmp( STRING( pEntity->GetEntityName() ), "Spawn_Right" ) )
		{
			arenaSpawns[1].AddToTail( pEntity );
		}
		else if ( !stricmp( STRING( pEntity->GetEntityName() ), "Spawn_Below" ) )
		{
			arenaSpawns[2].AddToTail( pEntity );
		}
		else if ( !stricmp( STRING( pEntity->GetEntityName() ), "Spawn_Left" ) )
		{
			arenaSpawns[3].AddToTail( pEntity );
		}
	}
	Msg( "Found arena spawns: N:%d E:%d S:%d W:%d\n", arenaSpawns[0].Count(), arenaSpawns[1].Count(), arenaSpawns[2].Count(), arenaSpawns[3].Count() );

	// decide how many alien types we're going to spawn
	int iAlienTypes = 2;
	float fRandom = RandomFloat();
	if ( fRandom < 0.1f )
	{
		iAlienTypes = 4;
	}
	else if ( fRandom < 0.30f )
	{
		iAlienTypes = 3;
	}

	for ( int i=0 ; i<iAlienTypes; i++ )
	{
		// decide on a direction
		int iDirection = RandomInt( 0, 3 );
		// decide on an alien type
		int iAlienType = RandomInt( 0, m_ArenaAliens.Count() - 1 );
		int iQuantity = asw_arena_quantity_scale.GetFloat() * RandomInt( m_ArenaAliens[iAlienType]->m_iQuantityMin, m_ArenaAliens[iAlienType]->m_iQuantityMax );
		int iArenaLevel = m_iArenaWave / asw_arena_waves_per_difficulty.GetInt();
		iQuantity += iArenaLevel;

		for ( int k=0 ; k < iQuantity ; k++ )
		{
			if ( arenaSpawnsUsed[iDirection] < arenaSpawns[iDirection].Count() )
			{
				CBaseEntity *pSpawnPoint = arenaSpawns[iDirection][arenaSpawnsUsed[iDirection]];
				if ( !pSpawnPoint )
					continue;

				if ( ASWDirector()->SpawnNPCAt( m_ArenaAliens[iAlienType]->m_szAlienClass, ASW_NPC_SPAWN_TYPE_ARENAWAVE, pSpawnPoint->GetAbsOrigin(), pSpawnPoint->GetAbsAngles() ) )
				{
					arenaSpawnsUsed[iDirection]++;
				}
			}
		}
	}

	m_iArenaWave++;
}

void CASW_Arena::TeleportPlayersToSpawn()
{
	if ( !ASWGameRules() )
		return;

	CBaseEntity *pSpot = NULL;
	CASW_Game_Resource *pGameResource = ASWGameResource();
	for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
	{
		if (pGameResource->GetMarineResource(i) != NULL && pGameResource->GetMarineResource(i)->GetMarineEntity())
		{
			CASW_Marine *pMarine = pGameResource->GetMarineResource(i)->GetMarineEntity();
			if ( pMarine->GetHealth() > 0 )
			{
				pSpot = ASWGameRules()->GetMarineSpawnPoint( pSpot );
				if ( pSpot )
				{
					pMarine->Teleport( &pSpot->GetAbsOrigin(), &pSpot->GetAbsAngles(), &vec3_origin );
				}
			}
		}
	}
}

void CASW_Arena::ShuffleArenaWalls()
{
	CUtlVector<CBaseEntity*> walls;
	CBaseEntity* pEntity = NULL;
	while ((pEntity = gEntList.FindEntityByClassname( pEntity, "func_brush" )) != NULL)
	{
		walls.AddToTail(pEntity);
	}

	// decide on level density
	float flDensity = RandomFloat( asw_arena_wall_density_min.GetFloat(), asw_arena_wall_density_max.GetFloat() );

	// turn on and off blocks
	variant_t emptyVariant;
	for (int i=0;i<walls.Count();i++)
	{
		if ( RandomFloat() < flDensity )
		{
			walls[i]->AcceptInput( "Enable", NULL, NULL, emptyVariant, 0 );
		}
		else
		{
			walls[i]->AcceptInput( "Disable", NULL, NULL, emptyVariant, 0 );
		}
		walls[i]->AddFlag( FL_WORLDBRUSH );
		walls[i]->SetMoveType( MOVETYPE_NONE );
	}

	g_pAINetworkManager->BuildNetworkGraph();
}

void CASW_Arena::Event_AlienKilled( CBaseEntity *pAlien, const CTakeDamageInfo &info )
{
	if ( asw_arena.GetBool() )
	{
		m_ArenaCheckTimer.Start( 2.0f );
	}
}


// places item crates randomly over the map
void CASW_Arena::SpawnRandomItemCrates()
{
	int iNumNodes = g_pBigAINet->NumNodes();
	const int MaxTries = 8;
	Vector vecMins = Vector( -30, -30, 0 );
	Vector vecMaxs = Vector( 30, 30, 0 );
	for (int i=0;i<asw_arena_random_crates.GetInt();i++)
	{
		for (int k=0;k<MaxTries;k++)
		{
			int iChosen = RandomInt( 0, iNumNodes - 1 );

			CAI_Node *pNode = g_pBigAINet->GetNode( iChosen );
			if ( !pNode || pNode->GetType() != NODE_GROUND )
				continue;

			Vector vecPos = pNode->GetPosition( 11 ) + Vector( 0, 0, 5 );
			// check if there's room to spawn a crate here
			trace_t tr;
			UTIL_TraceHull( vecPos + Vector(0, 0, 1), vecPos, vecMins, vecMaxs, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );

			if ( tr.DidHit() )
				continue;

			// now trace in a random direction to try and push the crate up against a wall
			Vector vecDir = RandomVector( -1.0f, 1.0f );
			vecDir.z = 0;
			vecDir.NormalizeInPlace();

			UTIL_TraceHull( vecPos, vecPos + vecDir * 300.0f, vecMins, vecMaxs, MASK_SOLID, NULL, COLLISION_GROUP_NONE, &tr );
			if ( tr.DidHit() )
			{
				vecPos = tr.endpos;
			}

			CASW_Item_Crate *pCrate = (CASW_Item_Crate*) CreateEntityByName("asw_item_crate");	
			UTIL_SetOrigin( pCrate, vecPos + Vector(0, 0, 50) );
			pCrate->Spawn();
			pCrate->m_bAmmoCrate = ( RandomFloat() > 0.5f );

			NDebugOverlay::Line( vecPos + Vector(0, 0, 50), vecPos, 255, 255, 0, false, 30 );
			break;
		}
	}
}

void asw_arena_wave_f( const CCommand& args )
{
	ASWArena()->SpawnArenaWave();
}
static ConCommand asw_arena_wave("asw_arena_wave", asw_arena_wave_f, "Creates a wave of aliens on the arena test map", FCVAR_GAMEDLL | FCVAR_CHEAT);
