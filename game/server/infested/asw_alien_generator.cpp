#include "cbase.h"
#include "baseentity.h"
#include "asw_alien_generator.h"
#include "asw_marine.h"
#include "asw_gamerules.h"
#include "asw_marine_resource.h"
#include "asw_game_resource.h"
#include "entityapi.h"
#include "entityoutput.h"
#include "props.h"
#include "asw_alien.h"
#include "asw_director.h"
#include "asw_entity_dissolve.h"
#include "asw_fx_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_alien_generator, CASW_Alien_Generator );

extern ConVar asw_debug_spawners;
ConVar asw_generator_max_live_aliens( "asw_generator_max_live_aliens", "10", FCVAR_CHEAT, "Max aliens that are kept alive from this generator" );
ConVar asw_generator_interval( "asw_generator_interval", "4.0", FCVAR_CHEAT );
ConVar asw_generator_interval_jitter( "asw_generator_interval_jitter", "25", FCVAR_CHEAT );
ConVar asw_generator_distance( "asw_generator_distance", "1200", FCVAR_CHEAT, "Generator will be active when marines are within this radius" );
ConVar asw_generator_health( "asw_generator_health", "200", FCVAR_CHEAT, "Health of alien generator" );
ConVar asw_generators( "asw_generators", "1", FCVAR_CHEAT, "Enable alien generators" );

#define ALIEN_GENERATOR_MODEL "models/swarm/AlienGoo/tendrilfat3.mdl"

BEGIN_DATADESC( CASW_Alien_Generator )

END_DATADESC()

CASW_Alien_Generator::CASW_Alien_Generator()
{
}

CASW_Alien_Generator::~CASW_Alien_Generator()
{

}

void CASW_Alien_Generator::Spawn()
{
	if ( !asw_generators.GetBool() )
	{
		UTIL_Remove( this );
		return;
	}

	m_SpawnerParams.nMaxLiveAliens = asw_generator_max_live_aliens.GetInt();
	m_SpawnerParams.nNumAliens;		// max number of NPCs that this spawner can create total
	m_SpawnerParams.bInfiniteAliens = true;
	m_SpawnerParams.flSpawnInterval = asw_generator_interval.GetFloat();
	m_SpawnerParams.flSpawnIntervalJitter = asw_generator_interval_jitter.GetInt();

	m_bSpawnIfMarinesAreNear = false;
	m_bStartBurrowed = false;
	m_bCheckSpawnIsClear = false;

	m_SpawnerParams.nAlienClassNum = 0;		// drone
	m_SpawnerParams.nMotive = ASW_MOTIVE_MOVE_TO_NEAREST_MARINE;
	m_nSpawnerState = SST_WaitForMarines;
	m_flWaitForMarinesDistance = asw_generator_distance.GetFloat();

	BaseClass::Spawn();

	SetSolid(SOLID_VPHYSICS);
	SetCollisionGroup( COLLISION_GROUP_NONE ); //COLLISION_GROUP_DEBRIS );
	m_takedamage = DAMAGE_YES;
	m_iHealth = asw_generator_health.GetInt();
	m_iMaxHealth = m_iHealth;	

	AddFlag( FL_STATICPROP );
	VPhysicsInitStatic();
	RemoveEffects( EF_NODRAW );
	SetModel( ALIEN_GENERATOR_MODEL );

	Vector forward;
	AngleVectors( GetAbsAngles(), &forward );
	m_vecSpawnPosition = GetAbsOrigin() + forward * 100.0f;
}

void CASW_Alien_Generator::Precache()
{
	BaseClass::Precache();

	PrecacheModel( ALIEN_GENERATOR_MODEL );
}

void CASW_Alien_Generator::SpawnerThink()
{
	// go back to sleep if marines are too far away
	CASW_Game_Resource* pGameResource = ASWGameResource();
	float distance = 0.0f;
	bool bMarineNear = false;
	for ( int i=0; i<pGameResource->GetMaxMarineResources(); i++ )
	{
		CASW_Marine_Resource* pMR = pGameResource->GetMarineResource(i);
		if ( pMR!=NULL && pMR->GetMarineEntity()!=NULL && pMR->GetMarineEntity()->GetHealth() > 0 )
		{
			distance = pMR->GetMarineEntity()->GetAbsOrigin().DistTo( GetAbsOrigin() );
			if (distance < m_flWaitForMarinesDistance)
			{
				bMarineNear = true;
				break;
			}
		}
	}

	if ( !bMarineNear )
	{
		SetSpawnerState( SST_WaitForMarines );
		return;
	}

	BaseClass::SpawnerThink();
}

const Vector& CASW_Alien_Generator::GetSpawnPosition()
{
	return m_vecSpawnPosition;
}

int CASW_Alien_Generator::OnTakeDamage( const CTakeDamageInfo &info )
{
	// notify the marine that he's hurting this, so his accuracy doesn't drop
	if (info.GetAttacker() && info.GetAttacker()->Classify() == CLASS_ASW_MARINE)
	{
		CASW_Marine* pMarine = dynamic_cast<CASW_Marine*>(info.GetAttacker());
		if (pMarine)
		{
			pMarine->HurtJunkItem(this, info);
		}
	}
/*
	// if this damage would make us close to dying, then make us dissolve instead
	if (m_iHealth - info.GetDamage() < 10.0f)
	{
		if (!IsDissolving())
		{	
			//bool bRagdollCreated = 
			Dissolve( NULL, gpGlobals->curtime, false, ENTITY_DISSOLVE_NORMAL );
			//Msg("Dissolved = %d\n", bRagdollCreated);
			return 0;
		}
		else if (info.GetDamage() != 10000.0)		// when dissolving, only the dissolve damage will kill us
		{
			return 0;
		}
	}
	*/

	int result = BaseClass::OnTakeDamage(info);

	// temp blood
	if ( result > 0 )
	{
		Vector dir = info.GetDamageForce();
		dir.NormalizeInPlace();
		UTIL_ASW_DroneBleed( info.GetDamagePosition(), dir, 1.0f );
	}

	return result;
}

bool CASW_Alien_Generator::Dissolve( const char *pMaterialName, float flStartTime, bool bNPCOnly, int nDissolveType )
{
	// Can't dissolve twice
	if ( IsDissolving() )
		return false;

	bool bRagdollCreated = false;
	CASW_Entity_Dissolve *pDissolve = CASW_Entity_Dissolve::Create( this, pMaterialName, flStartTime, nDissolveType, &bRagdollCreated );
	if (pDissolve)
	{
		SetEffectEntity( pDissolve );

		AddFlag( FL_DISSOLVING );
	}

	return bRagdollCreated;
}