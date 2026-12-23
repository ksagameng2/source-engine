#include "cbase.h"
#include "baseentity.h"
#include "asw_spawner.h"
//#include "asw_simpleai_senses.h"
#include "asw_marine.h"
#include "asw_gamerules.h"
#include "asw_marine_resource.h"
#include "asw_game_resource.h"
#include "entityapi.h"
#include "entityoutput.h"
#include "props.h"
#include "asw_alien.h"
#include "asw_egg.h"
#include "asw_director.h"
#include "asw_func_no_spawns.h"
#include "asw_baseai.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_spawner, CASW_Spawner );

ConVar asw_debug_spawners("asw_debug_spawners", "0", FCVAR_CHEAT, "Displays debug messages for the asw_spawners");
ConVar asw_uber_drone_chance("asw_uber_drone_chance", "0.25f", FCVAR_CHEAT, "Chance of an uber drone spawning when playing in uber mode");
ConVar asw_spawner_spawn_npcs( "asw_spawner_spawn_npcs", "1", FCVAR_CHEAT, "Enable/Disable spawners spawning npcs." );
ConVar asw_spawner_group_population( "asw_spawner_group_population", "1", FCVAR_CHEAT, "Enable/Disable population groups." );
extern ConVar asw_drone_health;
extern ConVar asw_debug_npcs;


IMPLEMENT_AUTO_LIST( ISpawnerAutoList );


BEGIN_DATADESC( CASW_Spawner )
	
	DEFINE_SPAWNER_KEYFIELD( m_SpawnerParams ),

	DEFINE_KEYFIELD( m_nSpawnerState,			FIELD_INTEGER,	"SpawnerState" ),
	DEFINE_KEYFIELD( m_bSpawnIfMarinesAreNear,	FIELD_BOOLEAN,	"SpawnIfMarinesAreNear" ),
	DEFINE_KEYFIELD( m_bStartBurrowed,			FIELD_BOOLEAN,	"StartBurrowed" ),
	DEFINE_KEYFIELD( m_bCheckSpawnIsClear,		FIELD_BOOLEAN,	"ClearCheck" ),
	DEFINE_KEYFIELD( m_iMinSkillLevel,			FIELD_INTEGER,	"MinSkillLevel" ),
	DEFINE_KEYFIELD( m_iMaxSkillLevel,			FIELD_INTEGER,	"MaxSkillLevel" ),	

	DEFINE_INPUTFUNC( FIELD_VOID,	"SpawnOneAlien",	InputSpawnAlien ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"StartSpawning",	InputStartSpawning ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"StopSpawning",	InputStopSpawning ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"ToggleSpawning",	InputToggleSpawning ),

	DEFINE_OUTPUT( m_OnAllSpawned,		"OnAllSpawned" ),
	DEFINE_OUTPUT( m_OnAllSpawnedDead,	"OnAllSpawnedDead" ),
	DEFINE_OUTPUT( m_OnSpawned,			"OnSpawned" ),
	DEFINE_OUTPUT( m_OnDirectorActivate, "OnDirectorActivate" ),

	DEFINE_FIELD( m_hEggSpawner, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hAlienOrderTarget, FIELD_EHANDLE ),
	DEFINE_FIELD( m_AlienClassName, FIELD_STRING ),
	DEFINE_FIELD( m_flWaitForMarinesDistance, FIELD_FLOAT ),

	DEFINE_THINKFUNC( SpawnerThink ),
END_DATADESC()

// some stats tracking for uber spawns
int CASW_Spawner::s_iFailedUberSpawns = 0;
int CASW_Spawner::s_iUberDronesSpawned = 0;
int CASW_Spawner::s_iNormalDronesSpawned = 0;

CASW_Spawner::CASW_Spawner()
{
	m_hAlienOrderTarget = NULL;
	m_flWaitForMarinesDistance = 1024.0f;
	m_pCombatArena = NULL;
}

CASW_Spawner::~CASW_Spawner()
{
}

void CASW_Spawner::InitAlienClassName()
{
	m_AlienClassName = GetAlienClassName( m_SpawnerParams.nAlienClassNum );
}

void CASW_Spawner::Spawn()
{
	InitAlienClassName();
	
	m_SpawnerParams.flSpawnIntervalJitter /= 100.0f;
	m_SpawnerParams.flSpawnIntervalJitter = clamp<float>( m_SpawnerParams.flSpawnIntervalJitter, 0.0f, 100.0f );

	if ( m_SpawnerParams.nGroupSpawnCount < 1 )
	{
		m_SpawnerParams.nGroupSpawnCount = 1;
	}

	SetSolid( SOLID_NONE );
	Precache();

	// trigger any begin state stuff
	SetSpawnerState( m_nSpawnerState );

	if ( asw_debug_npcs.GetBool() )
	{
		m_debugOverlays |= OVERLAY_TEXT_BIT	| OVERLAY_ABSBOX_BIT;
	}

	AddEffects( EF_NODRAW );
}

void CASW_Spawner::Precache()
{
	BaseClass::Precache();

	PrecacheScriptSound( "Spawner.Horde" );
	PrecacheScriptSound( "Spawner.AreaClear" );
	InitAlienClassName();
	const char *pszNPCName = STRING( m_AlienClassName );
	if ( !pszNPCName || !pszNPCName[0] )
	{
		Warning("asw_spawner %s has no specified alien-to-spawn classname.\n", STRING(GetEntityName()) );
	}
	else
	{
		UTIL_PrecacheOther( pszNPCName );
	}
}

void CASW_Spawner::UpdateOnRemove( void )
{
	BaseClass::UpdateOnRemove();

	TransferChildren();
}

void CASW_Spawner::TransferChildren()
{
	if ( m_SpawnerParams.iszPopulationGroup.ToCStr()[ 0 ] == '\0' )
	{
		// Not part of a group
		return;
	}

	if ( !m_LiveAliens.Count() )
	{
		// Nothing to transfer
		return;
	}

	// Transfer all our children to a different egg in the group
	for ( int i = 0; i < ISpawnerAutoList::AutoList().Count(); ++i )
	{
		CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ i ] );

		if ( pSpawner == this || pSpawner->m_SpawnerParams.iszPopulationGroup.ToCStr()[ 0 ] == '\0' )
			continue;

		if ( pSpawner->m_nSpawnerState != SST_Finished && m_SpawnerParams.iszPopulationGroup == pSpawner->m_SpawnerParams.iszPopulationGroup )
		{
			for ( int nAlien = 0; nAlien < m_LiveAliens.Count(); ++nAlien )
			{
				CASW_Alien *pAlien = static_cast< CASW_Alien* >( m_LiveAliens[ nAlien ].Get() );
				if ( pAlien )
				{
					pAlien->SetSpawner( pSpawner );
				}
			}

			pSpawner->m_LiveAliens.AddVectorToTail( m_LiveAliens );
			return;
		}
	}
}

bool CASW_Spawner::CanSpawn()
{
	// is a marine too near?
	if ( !m_bSpawnIfMarinesAreNear )
	{		
		CASW_Game_Resource* pGameResource = ASWGameResource();
		float distance = 0.0f;
		for ( int i = 0; i < pGameResource->GetMaxMarineResources(); i++ )
		{
			CASW_Marine_Resource* pMR = pGameResource->GetMarineResource(i);
			if ( pMR != NULL && pMR->GetMarineEntity() != NULL && pMR->GetMarineEntity()->GetHealth() > 0 )
			{
				distance = pMR->GetMarineEntity()->GetAbsOrigin().DistTo( GetAbsOrigin() );
				if ( distance < m_SpawnerParams.flNearDistance )
				{
					if ( asw_debug_spawners.GetBool() )
						Msg( "asw_spawner(%s): Alien can't spawn because a marine (%d) is %f away\n", GetEntityName(), i, distance );
					return false;
				}
			}
		}
	}

	if ( !CASW_FuncNoSpawns::IsAlienAllowedAt( GetAbsOrigin() ) )
		return false;

	return true;
}

bool CASW_Spawner::CheckForSpawnObstacles() 
{
	Vector mins = GetSpawnPosition() - Vector( 23, 23, 0 );
	Vector maxs = GetSpawnPosition() + Vector( 23, 23, 0 );
	CBaseEntity *pList[128];
	int count = UTIL_EntitiesInBox( pList, 128, mins, maxs, FL_CLIENT|FL_NPC );
	if ( count )
	{
		//Iterate through the list and check the results
		for ( int i = 0; i < count; i++ )
		{
			//Don't build on top of another entity
			if ( pList[i] == NULL )
				continue;

			//If one of the entities is solid, then we may not be able to spawn now
			if ( ( pList[i]->GetSolidFlags() & FSOLID_NOT_SOLID ) == false )
			{
				// Since the outer method doesn't work well around striders on account of their huge bounding box.
				// Find the ground under me and see if a human hull would fit there.
				trace_t tr;
				UTIL_TraceHull( GetSpawnPosition() + Vector( 0, 0, 1 ),
								GetSpawnPosition() - Vector( 0, 0, 1 ),
								NAI_Hull::Mins(HULL_MEDIUMBIG),	// drone's hull (todo: should check the alien class to vary this?)
								NAI_Hull::Maxs(HULL_MEDIUMBIG),
								MASK_NPCSOLID,
								this,
								COLLISION_GROUP_NPC,
								&tr );

				if ( tr.fraction < 1.0f && tr.DidHitNonWorldEntity() )
				{
					// some non-world entity is blocking the spawn point, so don't spawn
					if (tr.m_pEnt)
					{
						if (asw_debug_spawners.GetBool())
							Msg("asw_spawner(%s): Alien can't spawn because a non-world entity is blocking the spawn point: %s\n", GetEntityName(), tr.m_pEnt->GetClassname());
					}
					else
					{
						if (asw_debug_spawners.GetBool())
							Msg("asw_spawner(%s): Alien can't spawn because a non-world entity is blocking the spawn point.\n", GetEntityName());
					}
					
					return true;
				}
			}
		}
	}

	// is there something blocking the spawn point?
	if (m_bCheckSpawnIsClear)
	{
		if (asw_debug_spawners.GetBool())
		{
			Msg("Checking spawn is clear...\n");
		}

		trace_t tr;
		UTIL_TraceHull( GetSpawnPosition(),
					GetSpawnPosition() + Vector( 0, 0, 1 ),
					GetAlienMins(),
					GetAlienMaxs(),
					MASK_NPCSOLID,
					this,
					COLLISION_GROUP_NONE,
					&tr );

		if( tr.fraction != 1.0 )
		{
			if (asw_debug_spawners.GetBool())
					Msg("asw_spawner(%s): Alien can't spawn because he wouldn't fit in the spawn point.\n", GetEntityName());
			// if we're trying to spawn a big drone, and there's no room, switch to spawning a small one instead
			if (m_bCurrentlySpawningUber)
			{
				m_bCurrentlySpawningUber = false;
				s_iFailedUberSpawns++;
				return CheckForSpawnObstacles();
			}
			return true;
		}
	}

	return false;
}

int CASW_Spawner::GetPopulationGroupCount( void )
{
	int nGroupCount = 0;

	for ( int i = 0; i < ISpawnerAutoList::AutoList().Count(); ++i )
	{
		CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ i ] );

		if ( pSpawner->m_SpawnerParams.iszPopulationGroup.ToCStr()[ 0 ] == '\0' )
			continue;

		if ( m_SpawnerParams.iszPopulationGroup == pSpawner->m_SpawnerParams.iszPopulationGroup )
		{
			nGroupCount++;
		}
	}

	return nGroupCount;
}

int CASW_Spawner::GetMaxPopulation( void )
{
	if ( m_SpawnerParams.iszPopulationGroup.ToCStr()[ 0 ] == '\0' || !asw_spawner_group_population.GetBool() )
	{
		// Not part of a group
		return m_SpawnerParams.nMaxLiveAliens;
	}

	// Calculate the max population of the group
	int nMaxPopulation = 0;

	for ( int i = 0; i < ISpawnerAutoList::AutoList().Count(); ++i )
	{
		CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ i ] );

		if ( pSpawner->m_SpawnerParams.iszPopulationGroup.ToCStr()[ 0 ] == '\0' )
			continue;

		if ( m_SpawnerParams.iszPopulationGroup == pSpawner->m_SpawnerParams.iszPopulationGroup )
		{
			nMaxPopulation += pSpawner->m_SpawnerParams.nMaxLiveAliens;
		}
	}

	return nMaxPopulation;
}

int CASW_Spawner::GetCurrentPopulation( void )
{
	if ( m_SpawnerParams.iszPopulationGroup.ToCStr()[ 0 ] == '\0' || !asw_spawner_group_population.GetBool() )
	{
		// Not part of a group
		return m_LiveAliens.Count();
	}

	int nPopulation = 0;

	for ( int i = 0; i < ISpawnerAutoList::AutoList().Count(); ++i )
	{
		CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ i ] );

		if ( pSpawner->m_SpawnerParams.iszPopulationGroup.ToCStr()[ 0 ] == '\0' )
			continue;

		if ( m_SpawnerParams.iszPopulationGroup == pSpawner->m_SpawnerParams.iszPopulationGroup )
		{
			nPopulation += pSpawner->m_LiveAliens.Count();
		}
	}

	return nPopulation;
}

// called when we've spawned all the aliens we can,
//  spawner should go to sleep
void CASW_Spawner::SpawnedAllAliens()
{
	m_OnAllSpawned.FireOutput( this, this );

	SetSpawnerState(SST_Finished); // disables think functions and so on
}

void CASW_Spawner::RemoveObstructingProps( CBaseEntity *pChild )
{
	// If I'm stuck inside any props, remove them
	bool bFound = true;
	while ( bFound )
	{
		trace_t tr;
		UTIL_TraceHull( pChild->GetAbsOrigin(), pChild->GetAbsOrigin(), pChild->WorldAlignMins(), pChild->WorldAlignMaxs(), MASK_NPCSOLID, pChild, COLLISION_GROUP_NONE, &tr );
		if (asw_debug_spawners.GetBool())
		{
			NDebugOverlay::Box( pChild->GetAbsOrigin(), pChild->WorldAlignMins(), pChild->WorldAlignMaxs(), 0, 255, 0, 32, 5.0 );
		}
		if ( tr.fraction != 1.0 && tr.m_pEnt )
		{
			if ( dynamic_cast<CBaseProp*>(tr.m_pEnt) )
			{
				// Set to non-solid so this loop doesn't keep finding it
				tr.m_pEnt->AddSolidFlags( FSOLID_NOT_SOLID );
				UTIL_RemoveImmediate( tr.m_pEnt );
				continue;
			}
		}

		bFound = false;
	}
}

CBaseEntity* CASW_Spawner::GetOrderTarget()
{
	// find entity with name m_AlienOrderTargetName
	if ( GetAlienOrderTarget() == NULL &&
		 ( m_SpawnerParams.nMotive == ASW_MOTIVE_MOVE_TO || m_SpawnerParams.nMotive == ASW_MOTIVE_MOVE_TO_IGNORE_MARINES ) )
	{
		m_hAlienOrderTarget = gEntList.FindEntityByName( NULL, m_SpawnerParams.iszAlienOrderTargetName, NULL );

		if( !GetAlienOrderTarget() )
		{
			DevWarning("%s: asw_spawner can't find order object: %s\n", GetDebugName(), STRING(m_SpawnerParams.iszAlienOrderTargetName) );
			return NULL;
		}
	}
	return GetAlienOrderTarget();
}


void CASW_Spawner::AlienKilled( CBaseEntity *pVictim )
{
	m_LiveAliens.FindAndFastRemove( pVictim );

	// If we're here, we're getting erroneous death messages from children we haven't created
	AssertMsg( m_LiveAliens.Count() >= 0, "asw_spawner receiving child death notice but thinks has no children\n" );

	if ( m_LiveAliens.Count() <= 0 )
	{
		// See if we've exhausted our supply of NPCs
		if ( !m_SpawnerParams.bInfiniteAliens && m_SpawnerParams.nNumAliens <= 0 )
		{
			if ( asw_debug_spawners.GetBool() )
			{
				Msg( "%d OnAllSpawnedDead (%s)\n", entindex(), STRING( GetEntityName() ) );
			}

			// Signal that all our children have been spawned and are now dead
			m_OnAllSpawnedDead.FireOutput( this, this );
		}
	}
}

// mission started
void CASW_Spawner::MissionStart()
{
	if (asw_debug_spawners.GetBool())
		Msg( "Spawner mission start, always inf=%d infinitealiens=%d\n", HasSpawnFlags( ASW_SF_ALWAYS_INFINITE ), m_SpawnerParams.bInfiniteAliens );
	// remove infinite spawns on easy mode
	if ( !HasSpawnFlags( ASW_SF_ALWAYS_INFINITE ) && ASWGameRules() && ASWGameRules()->GetSkillLevel() == 1
			&& m_SpawnerParams.bInfiniteAliens)
	{
		m_SpawnerParams.bInfiniteAliens = false;
		if ( m_SpawnerParams.nNumAliens < 8 )
			 m_SpawnerParams.nNumAliens = 8;

		if (asw_debug_spawners.GetBool())
			Msg("  removed infinite and set num aliens to %d\n", m_SpawnerParams.nNumAliens);
	}

	if ( CheckForSpawnObstacles() )
	{
		UTIL_Remove( this );		
		Warning( "Spawner at %f %f %f has spawn point obstructed\n", VectorExpand( GetAbsOrigin() ) );
		return;
	}

	if ( m_nSpawnerState == SST_StartSpawningWhenMissionStart )
		SetSpawnerState(SST_Spawning);
}

void CASW_Spawner::SetSpawnerState(SpawnerState_t newState)
{
	m_nSpawnerState = newState;

	// begin state stuff
	if ( m_nSpawnerState == SST_Spawning )
	{
		SetThink( &CASW_Spawner::SpawnerThink );
		SetNextThink( gpGlobals->curtime );
	}
	else if ( m_nSpawnerState == SST_Finished )
	{
		// Disable this forever.  Don't kill it because it still gets death notices
		SetThink( NULL );
		SetUse( NULL );
	}
	else if ( m_nSpawnerState == SST_WaitForInputs )
	{
		SetThink( NULL );	// stop thinking
	}
	else if ( m_nSpawnerState == SST_WaitForMarines )
	{
		SetThink ( &CASW_Spawner::WaitForMarinesThink );
		SetNextThink( gpGlobals->curtime );
	}
}

void CASW_Spawner::SpawnerThink()
{	
	// calculate jitter
	float fInterval = random->RandomFloat(1.0f - m_SpawnerParams.flSpawnIntervalJitter, 1.0f + m_SpawnerParams.flSpawnIntervalJitter) * m_SpawnerParams.flSpawnInterval;
	SetNextThink( gpGlobals->curtime + fInterval );

	for ( int i = 0; i < m_SpawnerParams.nGroupSpawnCount; ++i )
	{
		SpawnAlien( false );
	}
}

void CASW_Spawner::WaitForMarinesThink()
{	
	// see if a marine is near enough
	CASW_Game_Resource* pGameResource = ASWGameResource();
	float distance = 0.0f;
	for ( int i=0; i<pGameResource->GetMaxMarineResources(); i++ )
	{
		CASW_Marine_Resource* pMR = pGameResource->GetMarineResource(i);
		if ( pMR!=NULL && pMR->GetMarineEntity()!=NULL && pMR->GetMarineEntity()->GetHealth() > 0 )
		{
			distance = pMR->GetMarineEntity()->GetAbsOrigin().DistTo( GetAbsOrigin() );
			if (distance < m_flWaitForMarinesDistance)
			{
				SetSpawnerState( SST_Spawning );
				return;
			}
		}
	}

	SetNextThink( gpGlobals->curtime + 1.0f );
}

// =====================
// Inputs
// =====================

void CASW_Spawner::InputSpawnAlien( inputdata_t &inputdata )
{
	if ( m_nSpawnerState == SST_WaitForInputs )
	{
		SpawnAlien( false );
	}
}

void CASW_Spawner::InputStartSpawning( inputdata_t &inputdata )
{
	if ( m_nSpawnerState == SST_WaitForInputs )
		SetSpawnerState(SST_Spawning);
}

void CASW_Spawner::InputStopSpawning( inputdata_t &inputdata )
{
	if ( m_nSpawnerState == SST_Spawning )
		SetSpawnerState(SST_WaitForInputs);
}

void CASW_Spawner::InputToggleSpawning( inputdata_t &inputdata )
{
	if ( m_nSpawnerState == SST_Spawning )
		SetSpawnerState(SST_WaitForInputs);
	else if ( m_nSpawnerState == SST_WaitForInputs )
		SetSpawnerState(SST_Spawning);
}


CBaseEntity *CASW_Spawner::SpawnAlien( bool bInfinite )
{
	// Spawners spawn npcs?
	if ( !asw_spawner_spawn_npcs.GetBool() )
		return NULL;

	// Delete ourself if this spawner isn't valid on this difficulty level.
	if ( !IsValidOnThisSkillLevel() )
	{
		UTIL_Remove( this );		
		return NULL;
	}

	if ( !bInfinite )
	{
		bool bHasSpawnGroup = ( m_SpawnerParams.iszPopulationGroup.ToCStr()[ 0 ] != '\0' );

		int nMaxPopulation = GetMaxPopulation();

		if ( nMaxPopulation == 0 && bHasSpawnGroup )
		{
			DevWarning( "Spawn group %s has 0 max population!\n", m_SpawnerParams.iszPopulationGroup.ToCStr() );
		}

		if ( bHasSpawnGroup )
		{
			// too many alive already?
			if ( GetCurrentPopulation() >= nMaxPopulation )
			{
				return NULL;
			}
		}
		else
		{
			// too many (but max population of 0 means there's no limit)
			if ( nMaxPopulation > 0 && GetCurrentPopulation() >= nMaxPopulation )
			{
				return NULL;
			}
		}

		// have we run out?
		if ( !m_SpawnerParams.bInfiniteAliens && m_SpawnerParams.nNumAliens <= 0 )
			return NULL;
	}

	// Can we spawn an NPC?
	if ( !CanSpawn() )
		return NULL;

	// Get type of NPC to spawn.
	const char *szAlienClassName = STRING( m_AlienClassName );

	// Is the NPC a drone?
	bool bDrone = ( !Q_strcmp(szAlienClassName, "asw_drone" ) || !Q_strcmp( szAlienClassName, "asw_drone_jumper" ) );

	// Setup spawn flags.
	int iSpawnFlags = SF_NPC_FALL_TO_GROUND;
	
	if ( m_SpawnerParams.bLongRangeNPC )
	{
		iSpawnFlags |= SF_NPC_LONG_RANGE;
	}

	if ( HasSpawnFlags( ASW_SF_NEVER_SLEEP ) )
	{
		iSpawnFlags |= SF_NPC_ALWAYSTHINK;
	}

	// Boss NPC?
	int iASWFlags = 0;
	bool bBoss = ( m_SpawnerParams.nAlienQuality >= NPC_QUALITY_NORMAL );
	if ( bBoss )
	{
		iASWFlags |= ASW_NPC_FLAGS_BOSS;
	}

	if ( m_bStartBurrowed )
	{
		iASWFlags |= ASW_NPC_FLAGS_BURROWED;
	}

	// Create the NPC.
	CASW_BaseAI *pNPC = dynamic_cast<CASW_BaseAI*>( ASWDirector()->SpawnNPCAt( szAlienClassName, ASW_NPC_SPAWN_TYPE_SPAWNER, GetSpawnPosition(), GetAbsAngles(), iSpawnFlags, NULL, iASWFlags ) );
	if ( !pNPC )
		return NULL;

	// Get the spawnable interface.
	IASW_Spawnable_NPC* pSpawnable = dynamic_cast< IASW_Spawnable_NPC* >( pNPC );
	if ( !pSpawnable )
		return NULL;

	// Increment drone count.
	if ( bDrone )
	{
		s_iNormalDronesSpawned++;
	}

	// Set alien quality.
	// TODO: This should happen in script.
	if ( m_SpawnerParams.nAlienQuality >= NPC_QUALITY_NORMAL )
	{
		pSpawnable->SetAlienQuality( m_SpawnerParams.nAlienQuality );
	}

	// Attach to spawner, set parent.
	pNPC->SetOwnerEntity( this );
	pSpawnable->SetSpawner( this );

	// Save name.
	if ( m_SpawnerParams.iszAlienName != NULL_STRING )
	{
		pNPC->SetName( m_SpawnerParams.iszAlienName );
	}

	// Remove objects in the way of spawning.
	RemoveObstructingProps( pNPC );	

	// give our aliens the orders
	pNPC->SetMotive( m_SpawnerParams.nMotive, vec3_origin, GetOrderTarget() );

	if ( m_hEggSpawner.Get() )
	{
		m_hEggSpawner->OnAlienSpawn();
	}

	m_OnSpawned.FireOutput( pNPC, this );

	m_LiveAliens.AddToTail( pNPC );

	if ( !m_SpawnerParams.bInfiniteAliens && !bInfinite )
	{
		m_SpawnerParams.nNumAliens--;
		if ( m_SpawnerParams.nNumAliens <= 0 )
		{
			SpawnedAllAliens();
		}
	}

	// Delay the next wandering alien
	ASWDirector()->ResetWandererTimer();

	return pNPC;
}

CBaseEntity* CASW_Spawner::FindNearestMarine(CBaseEntity* pFrom, float &marine_distance)
{
	// check through all marines, finding the closest that we're aware of
	//   give better weighting to those we have LOS to
	CASW_Game_Resource* pGameResource = ASWGameResource();
	float distance = 0;
	marine_distance = -1;
	CBaseEntity *pNearest = NULL;
	for (int i=0;i<12;i++)
	{
		CASW_Marine_Resource* pMR = pGameResource->GetMarineResource(i);
		if ( pMR != NULL && pMR->GetMarineEntity()!=NULL && pMR->GetMarineEntity()->GetHealth() > 0 )
		{
			distance = pMR->GetMarineEntity()->GetAbsOrigin().DistTo(pFrom->GetAbsOrigin());
			if ( marine_distance == -1 || distance < marine_distance )
			{
				marine_distance = distance;
				pNearest = pMR->GetMarineEntity();
			}
		}
	}
	return pNearest;
}

Vector CASW_Spawner::GetAlienMins()
{
	if (m_bCurrentlySpawningUber)
	{
		static Vector vecUberHull(-40,-40,0);
		return vecUberHull;
	}

	if ( !ASWDirector() )
		return NAI_Hull::Mins(HULL_HUMAN);

	Vector mins = vec3_origin;
	Vector maxs = vec3_origin;
	if ( ASWDirector()->GetNPCBounds( STRING( m_AlienClassName ), mins, maxs ) )
	{
		return mins;
	}
	return NAI_Hull::Mins(HULL_HUMAN);
}

Vector CASW_Spawner::GetAlienMaxs()
{
	if (m_bCurrentlySpawningUber)
	{
		static Vector vecUberHull(40,40,130);
		return vecUberHull;
	}

	if ( !ASWDirector() )
		return NAI_Hull::Maxs(HULL_HUMAN);

	Vector mins = vec3_origin;
	Vector maxs = vec3_origin;
	if ( ASWDirector()->GetNPCBounds( STRING( m_AlienClassName ), mins, maxs ) )
	{
		return maxs;
	}
	return NAI_Hull::Maxs(HULL_HUMAN);
}

CBaseEntity* CASW_Spawner::GetAlienOrderTarget()
{
	return m_hAlienOrderTarget.Get();
}

bool CASW_Spawner::IsValidOnThisSkillLevel()
{
	if (m_iMinSkillLevel > 0 && ASWGameRules()->GetSkillLevel() < m_iMinSkillLevel)
		return false;
	if (m_iMaxSkillLevel > 0 && m_iMaxSkillLevel < 10
			&& ASWGameRules()->GetSkillLevel() > m_iMaxSkillLevel)
		return false;
	return true;
}

int	CASW_Spawner::DrawDebugTextOverlays()
{
	int text_offset = BaseClass::DrawDebugTextOverlays();

	if ( m_debugOverlays & OVERLAY_TEXT_BIT )
	{
		char buffer[256];
		
		const char *state = "Unknown";
		switch( m_nSpawnerState )
		{
			case SST_StartSpawningWhenMissionStart: state = "SST_StartSpawningWhenMissionStart"; break;
			case SST_WaitForInputs:					state = "SST_WaitForInputs"; break;
			case SST_DirectorControl:				state = "SST_DirectorControl"; break;
			case SST_Spawning:						state = "SST_Spawning"; break;
			case SST_Finished:						state = "SST_Finished"; break;
			case SST_WaitForMarines:				state = "SST_WaitForMarines"; break;
		}		
		NDebugOverlay::EntityText( entindex(), text_offset, state, 0 );
		text_offset++;

		if ( asw_spawner_group_population.GetBool() )
		{
			bool bHasSpawnGroup = ( m_SpawnerParams.iszPopulationGroup.ToCStr()[ 0 ] != '\0' );

			Q_snprintf( buffer, sizeof(buffer), "Population group: %s\n", bHasSpawnGroup ? m_SpawnerParams.iszPopulationGroup.ToCStr() : "NO_GROUP" );
			NDebugOverlay::EntityText(entindex(),text_offset,buffer,0);	
			text_offset++;

			Q_snprintf( buffer, sizeof(buffer), "Spawners in group: %i\n", ( bHasSpawnGroup ? GetPopulationGroupCount() : 1 ) );
			NDebugOverlay::EntityText(entindex(),text_offset,buffer,0);	
			text_offset++;

			Q_snprintf( buffer, sizeof(buffer), "Aliens alive (group): %d / %d\n", GetCurrentPopulation(), GetMaxPopulation() );
			NDebugOverlay::EntityText(entindex(),text_offset,buffer,0);	
			text_offset++;
		}

		Q_snprintf( buffer, sizeof(buffer), "Aliens alive: %d / %d\n", m_LiveAliens.Count(), m_SpawnerParams.nMaxLiveAliens );
		NDebugOverlay::EntityText(entindex(),text_offset,buffer,0);	
		text_offset++;

		Q_snprintf( buffer, sizeof(buffer), "Aliens left: %d %s\n", m_SpawnerParams.nNumAliens, m_SpawnerParams.bInfiniteAliens ? "Infinite" : "" );
		NDebugOverlay::EntityText(entindex(),text_offset,buffer,0);	
		text_offset++;

		Q_snprintf( buffer, sizeof(buffer), "Group spawn count: %i\n", m_SpawnerParams.nGroupSpawnCount );
		NDebugOverlay::EntityText(entindex(),text_offset,buffer,0);	
		text_offset++;

		Q_snprintf( buffer, sizeof(buffer), "Interval: %f (%f)\n", m_SpawnerParams.flSpawnInterval, m_SpawnerParams.flSpawnIntervalJitter );
		NDebugOverlay::EntityText(entindex(),text_offset,buffer,0);	
		text_offset++;
	}
	return text_offset;
}

void CASW_Spawner::PrintDebugInfo()
{
	char buffer[256];

	const char *state = "Unknown";
	switch( m_nSpawnerState )
	{
	case SST_StartSpawningWhenMissionStart: state = "SST_StartSpawningWhenMissionStart"; break;
	case SST_WaitForInputs:					state = "SST_WaitForInputs"; break;
	case SST_DirectorControl:				state = "SST_DirectorControl"; break;
	case SST_Spawning:						state = "SST_Spawning"; break;
	case SST_Finished:						state = "SST_Finished"; break;
	case SST_WaitForMarines:				state = "SST_WaitForMarines"; break;
	}		
	Msg( "%d:%s", entindex(), state );

	if ( asw_spawner_group_population.GetBool() )
	{
		bool bHasSpawnGroup = ( m_SpawnerParams.iszPopulationGroup.ToCStr()[ 0 ] != '\0' );

		Q_snprintf( buffer, sizeof(buffer), "Population group: %s\n", bHasSpawnGroup ? m_SpawnerParams.iszPopulationGroup.ToCStr() : "NO_GROUP" );
		Msg( " %s", buffer );

		Q_snprintf( buffer, sizeof(buffer), "Spawners in group: %i\n", ( bHasSpawnGroup ? GetPopulationGroupCount() : 1 ) );
		Msg( " %s", buffer );

		Q_snprintf( buffer, sizeof(buffer), "Aliens alive (group): %d / %d\n", GetCurrentPopulation(), GetMaxPopulation() );
		Msg( " %s", buffer );
	}

	Q_snprintf( buffer, sizeof(buffer), "Aliens alive: %d / %d\n", m_LiveAliens.Count(), m_SpawnerParams.nMaxLiveAliens );
	Msg( " %s", buffer );

	Q_snprintf( buffer, sizeof(buffer), "Aliens left: %d %s\n", m_SpawnerParams.nNumAliens, m_SpawnerParams.bInfiniteAliens ? "Infinite" : "" );
	Msg( " %s", buffer );

	Q_snprintf( buffer, sizeof(buffer), "Group spawn count: %i\n", m_SpawnerParams.nGroupSpawnCount );
	Msg( " %s", buffer );

	Q_snprintf( buffer, sizeof(buffer), "Interval: %f (%f)\n", m_SpawnerParams.flSpawnInterval, m_SpawnerParams.flSpawnIntervalJitter );
	Msg( " %s", buffer );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Spawner::DirectorActivate()
{
	// Activated - fire output event.
	m_OnDirectorActivate.FireOutput( this, this );
}



void ASW_ApplyCarnage_f(float fScaler)
{
	if ( fScaler <= 0 )
		fScaler = 1.0f;

	//char text[256];
	//Q_snprintf( text,sizeof(text), "Applying Carnage %f\n", fScaler );
	//UTIL_ClientPrintAll( HUD_PRINTTALK, text );

	float fInvScaler = 1.0f / fScaler;

	int iNewHealth = fInvScaler * 80.0f;	// note: boosted health a bit here so this mode is harder than normal
	asw_drone_health.SetValue( iNewHealth );

	CBaseEntity *pEntity = NULL;
	int iSpawnersChanged = 0;
	while ( ( pEntity = gEntList.FindEntityByClassname( pEntity, "asw_spawner" ) ) != NULL )
	{
		CASW_Spawner *pSpawner = dynamic_cast<CASW_Spawner*>(pEntity);			
		if ( pSpawner )
		{
			//Msg("[%d] Found a spawner classnum is %d classname is %s\n", pSpawner->entindex(), pSpawner->m_AlienClassNum,
					//STRING(pSpawner->m_AlienClassName) );
			if ( pSpawner->m_SpawnerParams.nAlienClassNum == 5 || pSpawner->m_SpawnerParams.nAlienClassNum == 0 || pSpawner->m_SpawnerParams.nAlienClassNum == 7 )
			{
				Msg("[%d] Found a spawner set to spawn drones or drone jumpers\n", pSpawner->entindex());
				Msg("  previous numaliens is %d max live is %d interval %f\n", pSpawner->m_SpawnerParams.nNumAliens, pSpawner->GetMaxPopulation(), pSpawner->m_SpawnerParams.flSpawnInterval);
				pSpawner->m_SpawnerParams.nNumAliens *= fScaler;
				pSpawner->m_SpawnerParams.nMaxLiveAliens *= fScaler;
				pSpawner->m_SpawnerParams.flSpawnInterval *= fInvScaler;
				Msg("  Set its numaliens to %d max live to %d interval %f\n", pSpawner->m_SpawnerParams.nNumAliens, pSpawner->GetMaxPopulation(), pSpawner->m_SpawnerParams.flSpawnInterval);
				iSpawnersChanged++;
			}	
			else
			{
				Msg("[%d] Found a spawner but it's not set to spawn drones or drone jumpers\n", pSpawner->entindex());
			}
		}
	}
}

void asw_carnage_f( const CCommand &args )
{
	if ( args.ArgC() < 2 )
	{
		Msg( "Please supply a scale\n" );
	}
	ASW_ApplyCarnage_f( atof( args[1] ) );
}

ConCommand asw_carnage( "asw_carnage", asw_carnage_f, "Scales the number of aliens each spawner will put out", FCVAR_CHEAT );

void asw_spawner_info_f( const CCommand &args )
{
	if ( args.ArgC() < 2 )
	{
		Msg( "Please supply a spawner entindex\n" );
	}
	int nIndex = atoi( args[1] );
	CASW_Spawner *pSpawner = dynamic_cast<CASW_Spawner*>( CBaseEntity::Instance( nIndex ) );
	if ( pSpawner )
	{
		pSpawner->PrintDebugInfo();
	}
}

ConCommand asw_spawner_info( "asw_spawner_info", asw_spawner_info_f, "Shows info on spawner state", FCVAR_CHEAT );
