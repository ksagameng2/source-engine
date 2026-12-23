#include "cbase.h"
#include "asw_harvester.h"
#include "te_effect_dispatch.h"
#include "npc_bullseye.h"
#include "npcevent.h"
#include "asw_marine.h"
#include "asw_parasite.h"
#include "soundenvelope.h"
#include "ai_memory.h"
#include "asw_gamerules.h"
#include "asw_weapon.h"
#include "asw_shareddefs.h"
#include "asw_weapon_assault_shotgun_shared.h"
#include "asw_body_snatch_state.h"
#include "physics_prop_ragdoll.h"
#include "vphysics/constraints.h"
#include "ai_network.h"
#include "ai_pathfinder.h"
#include "ai_waypoint.h"
#include "asw_director.h"
#include "asw_threat_map.h"
#include "asw_objective_dummy.h"
#include "asw_func_no_spawns.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"
#include "asw_path_utils.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ASW_HARVESTER_MAX_ATTACK_DISTANCE 1500

LINK_ENTITY_TO_CLASS( asw_harvester, CASW_Harvester );

float CASW_Harvester::s_fNextSpawnSoundTime = 0;
float CASW_Harvester::s_fNextPainSoundTime = 0;

IMPLEMENT_SERVERCLASS_ST( CASW_Harvester, DT_ASW_Harvester )
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Harvester )
	DEFINE_FIELD( m_fLastLayTime, FIELD_TIME ),	
	DEFINE_FIELD( m_iCrittersAlive, FIELD_INTEGER ),
	DEFINE_FIELD( m_fLastTouchHurtTime, FIELD_TIME ),
	DEFINE_FIELD( m_fGibTime, FIELD_TIME ),
	DEFINE_FIELD( m_flIdleDelay, FIELD_TIME ),
	DEFINE_FIELD( m_bDevouredVictim, FIELD_BOOLEAN ),

	DEFINE_EMBEDDED( m_BoneFollowerManager ),
END_DATADESC()

ConVar asw_harvester_speedboost( "asw_harvester_speedboost", "1.0",FCVAR_CHEAT , "boost speed for the harvesters" );
ConVar asw_harvester_max_critters( "asw_harvester_max_critters", "5",FCVAR_CHEAT , "maximum critters the harvester can spawn" );
ConVar asw_harvester_touch_damage( "asw_harvester_touch_damage", "5",FCVAR_CHEAT , "Damage caused by harvesters on touch" );
ConVar asw_harvester_suppress_children( "asw_harvester_suppress_children", "0", FCVAR_CHEAT, "If set to 1, harvesters won't spawn harvesites");
ConVar asw_harvester_bodysnatch_speedboost( "asw_harvester_bodysnatch_speedboost", "2", FCVAR_CHEAT, "Harvester speeds up by this much while body snatching." );
ConVar asw_harvester_bodysnatch_fleedistance( "asw_harvester_bodysnatch_fleedistance", "500", FCVAR_CHEAT, "After snatching a body, harvester will try to run this many units towards the exit. Set to zero and it will just run 'away'." );
ConVar asw_bodysnatcher_appear_height( "asw_bodysnatcher_appear_height", "400", FCVAR_CHEAT, "How high above a body to spawn on its death." );
ConVar asw_bodysnatcher_descent_time( "asw_bodysnatcher_descent_time", "2", FCVAR_CHEAT, "How long (in seconds) it takes the snatcher to descend upon and seize the body after spawning" );
ConVar asw_bodysnatcher_abscond_height( "asw_bodysnatcher_abscond_height", "300", FCVAR_CHEAT, "How high above the ground the bsnatcher should levitate" );
ConVar asw_bodysnatcher_abscond_velocity( "asw_bodysnatcher_abscond_velocity", "200", FCVAR_CHEAT, "How fast the bodysnatcher can move laterally" );
ConVar asw_bodysnatcher_devour_time( "asw_bodysnatcher_devour_time", "25.0f", FCVAR_CHEAT, "Bodysnatcher will devour marine after this many seconds" );
ConVar asw_bodysnatcher_blood_interval( "asw_bodysnatcher_blood_interval", "3.0f", FCVAR_CHEAT, "Time between devouring blood spurts." );
ConVar asw_bodysnatcher_ignore_col_descending( " asw_bodysnatcher_ignore_col_descending", "1", FCVAR_CHEAT, "Experimental code: bodysnatcher ignores collision when descending with body" ); //TODO remove

// Anim Events
int AE_HARVESTER_SPAWN_CRITTER;
int AE_HARVESTER_SPAWN_SOUND;

// Activities
int ACT_HARVESTER_LAY_CRITTER;
int ACT_IDLE_GROUND;

namespace
{
// These bones have physics shadows
// It allows a one-way interaction between the strider and
// the physics world
const char *pFollowerBoneNames[] =
{
	// Head
	"playerAttach",
};

// NOTE: These indices must directly correlate with the above list!
enum
{
	HARVESTER_TRUNK_FOLLOWER_INDEX = 0,
};
}

CASW_Harvester::CASW_Harvester()
{
	m_iCrittersAlive = 0;
	m_fLastLayTime = 0;
	m_fLastTouchHurtTime = 0;
	m_bMovementOverrideSignalsComplete = false;
}

CASW_Harvester::~CASW_Harvester()
{
}

void CASW_Harvester::Spawn( void )
{
	Precache();

	BaseClass::Spawn();
	
	UTIL_SetSize(this, Vector(-23,-23,0), Vector(23,23,69));
				
	SetNavType( NAV_GROUND );
	m_NPCState	= NPC_STATE_NONE;

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_STEP );
	if ( m_SquadName != NULL_STRING )
	{
		CapabilitiesAdd( bits_CAP_SQUAD );
	}
	if ( HasSpawnFlags( SF_ANTLION_USE_GROUNDCHECKS ) == false )
	{
		 CapabilitiesAdd( bits_CAP_SKIP_NAV_GROUND_CHECK );
	}
	NPCInit();
	m_flDistTooFar = 9999999.0f;	

	m_takedamage = DAMAGE_NO;	// alien is invulnerable until she finds her first enemy
	m_nDeathStyle = kDIE_INSTAGIB;
}

//---------------------------------------------------------
//---------------------------------------------------------
bool CASW_Harvester::CreateVPhysics()
{
	bool ret = BaseClass::CreateVPhysics();

	InitBoneFollowers();

	return ret;
}



void CASW_Harvester::Precache( void )
{
	PrecacheScriptSound( "ASW_Harvester.Death" );
	PrecacheScriptSound( "ASW_Harvester.Pain" );
	PrecacheScriptSound( "ASW_Harvester.Scared" );
	PrecacheScriptSound( "ASW_Harvester.SpawnCritter" );
	PrecacheScriptSound( "ASW_Harvester.Alert" );
	PrecacheScriptSound( "ASW_Harvester.Sniffing" );
	PrecacheParticleSystem( "blood_advisor_puncture_withdraw" );

	UTIL_PrecacheOther( "asw_parasite_defanged" );

	BaseClass::Precache();
}

float CASW_Harvester::GetIdealSpeed() const
{
	int curSchedule = const_cast<CASW_Harvester *>(this)->GetLocalScheduleId(GetCurSchedule()->GetId());
	return asw_harvester_speedboost.GetFloat() * BaseClass::GetIdealSpeed() *  
		(( curSchedule == SCHED_ASW_HARVESTER_SNATCH_BODY || curSchedule == SCHED_ASW_HARVESTER_SNATCH_BODY_FLEE ) ? asw_harvester_bodysnatch_speedboost.GetFloat() : 1.0f )
		;
}


float CASW_Harvester::GetIdealAccel( ) const
{
	return GetIdealSpeed() * 1.5f;
}

float CASW_Harvester::MaxYawSpeed( void )
{
	return 8.0f * GetMovementSpeedModifier();
}

void CASW_Harvester::AlertSound()
{
	EmitSound("ASW_Harvester.Alert");
}

void CASW_Harvester::PainSound( const CTakeDamageInfo &info )
{
	if (gpGlobals->curtime > m_fNextPainSound && gpGlobals->curtime > s_fNextPainSoundTime)
	{		
		m_fNextPainSound = gpGlobals->curtime + 0.5f;
		s_fNextPainSoundTime = gpGlobals->curtime + 1.0f;
		EmitSound("ASW_Harvester.Pain");
	}
}

void CASW_Harvester::AttackSound()
{
	if (gpGlobals->curtime > s_fNextSpawnSoundTime)
	{
		EmitSound("ASW_Harvester.SpawnCritter");
		s_fNextSpawnSoundTime = gpGlobals->curtime + 2.0f;
	}
}

void CASW_Harvester::IdleSound()
{
	EmitSound("ASW_Harvester.Sniffing");
	m_flIdleDelay = gpGlobals->curtime + 4.0f;
}

void CASW_Harvester::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound("ASW_Harvester.Death");
}

// make the harvester look at his enemy
bool CASW_Harvester::OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval )
{
  	Vector		vecFacePosition = vec3_origin;
	CBaseEntity	*pFaceTarget = NULL;
	bool		bFaceTarget = false;

	if ( GetEnemy() && GetNavigator()->GetMovementActivity() == ACT_RUN )
  	{
		Vector vecEnemyLKP = GetEnemyLKP();
		
		// Only start facing when we're close enough
		if ( ( UTIL_DistApprox( vecEnemyLKP, GetAbsOrigin() ) < 1500 ) )
		{
			vecFacePosition = vecEnemyLKP;
			pFaceTarget = GetEnemy();
			bFaceTarget = true;
		}
	}

	// Face
	if ( bFaceTarget )
	{
		AddFacingTarget( pFaceTarget, vecFacePosition, 1.0, 0.2 );
	}

	return BaseClass::OverrideMoveFacing( move, flInterval );
}

void CASW_Harvester::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->event == AE_HARVESTER_SPAWN_CRITTER )
	{
		// The point in our laying animation where we should actually spawn the critter		
		SpawnAlien();
		float spawn_interval = 2.0f;
		m_flNextAttack = gpGlobals->curtime + spawn_interval;
		return;
	}
	if ( pEvent->event == AE_HARVESTER_SPAWN_SOUND )
	{
		AttackSound();
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

// harvester can attack without LOS so long as they're near enough
bool CASW_Harvester::WeaponLOSCondition(const Vector &ownerPos, const Vector &targetPos, bool bSetConditions)
{
	if (targetPos.DistTo(ownerPos) < ASW_HARVESTER_MAX_ATTACK_DISTANCE)
		return true;

	return false;
}

bool CASW_Harvester::FCanCheckAttacks()
{
	if ( GetNavType() == NAV_CLIMB || GetNavType() == NAV_JUMP )
		return false;

	return true;
}



//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Harvester::InitBoneFollowers( void )
{
	// Don't do this if we're already loaded
	Assert( m_BoneFollowerManager.GetNumBoneFollowers() == 0 ) ;
	if ( m_BoneFollowerManager.GetNumBoneFollowers() != 0 )
		return;

	MDLCACHE_CRITICAL_SECTION();

	// Init our followers
	m_BoneFollowerManager.InitBoneFollowers( this, ARRAYSIZE(pFollowerBoneNames), pFollowerBoneNames );
}

//---------------------------------------------------------
//---------------------------------------------------------
void CASW_Harvester::UpdateOnRemove()
{
	m_BoneFollowerManager.DestroyBoneFollowers();

	BaseClass::UpdateOnRemove();
}


//-----------------------------------------------------------------------------
// Purpose: For innate melee attack
// Input  :
// Output :
//-----------------------------------------------------------------------------
float CASW_Harvester::InnateRange1MinRange( void )
{
	return 0;
}

float CASW_Harvester::InnateRange1MaxRange( void )
{
	return ASW_HARVESTER_MAX_ATTACK_DISTANCE;
}

// make sure the harvester backs away when he's near us (he should sit back and lay critters)
int CASW_Harvester::RangeAttack1Conditions( float flDot, float flDist )
{
	if (GetEnemy() == NULL)
	{
		return( COND_NONE );
	}

	if ( gpGlobals->curtime < m_flNextAttack )
	{
		return( COND_NONE );
	}

	if ( m_iCrittersAlive > asw_harvester_max_critters.GetInt() )
		return( COND_NONE );

	float flTooClose = InnateRange1MinRange();
	if ( flDist > ASW_HARVESTER_MAX_ATTACK_DISTANCE )
	{
		return( COND_TOO_FAR_TO_ATTACK );
	}
	else if ( flDist < flTooClose )
	{
		return( COND_TOO_CLOSE_TO_ATTACK );
	}
	else if ( flDot < 0.65 )
	{
		return( COND_NOT_FACING_ATTACK );
	}

	return( COND_CAN_RANGE_ATTACK1 );
}

int CASW_Harvester::SelectSchedule()
{
	if ( m_bDevouredVictim )
	{
		return SCHED_ASW_HARVESTER_SNATCH_ABORT;
	}

	if ( HasCondition( COND_NEW_ENEMY ) && GetHealth() > 0 )
	{
		m_takedamage = DAMAGE_YES;
	}

	if ( HasCondition( COND_FLOATING_OFF_GROUND ) || !GetGroundEntity() )
	{
		SetGravity( 1.0 );
		SetGroundEntity( NULL );
		return SCHED_FALL_TO_GROUND;
	}

	CASW_Body_Snatch_State * RESTRICT pSnatchState = GetBodySnatchState();
	if ( pSnatchState && pSnatchState->IsValid() )
	{
		if ( !pSnatchState->IsAttached() )
		{
			SetCollisionGroup( ASW_COLLISION_GROUP_BODY_SNATCHER );  
			return SCHED_ASW_HARVESTER_SNATCH_BODY;
		}
		else
		{	
			return SCHED_ASW_HARVESTER_SNATCH_BODY_FLEE;
		}
	}

	if (m_NPCState == NPC_STATE_COMBAT)
		return SelectHarvesterCombatSchedule();

	return BaseClass::SelectSchedule();
}

int CASW_Harvester::SelectHarvesterCombatSchedule()
{
	int nSched = SelectFlinchSchedule_ASW();
	if ( nSched != SCHED_NONE )
	{
		// if we flinch, push forward the next attack
		float spawn_interval = 2.0f;
		m_flNextAttack = gpGlobals->curtime + spawn_interval;
		return nSched;
	}

	if ( HasCondition(COND_NEW_ENEMY) && gpGlobals->curtime - GetEnemies()->FirstTimeSeen(GetEnemy()) < 2.0 )
	{
		return SCHED_WAKE_ANGRY;
	}
	
	if ( HasCondition( COND_ENEMY_DEAD ) )
	{
		// clear the current (dead) enemy and try to find another.
		SetEnemy( NULL );
		 
		if ( ChooseEnemy() )
		{
			ClearCondition( COND_ENEMY_DEAD );
			return SelectSchedule();
		}

		SetState( NPC_STATE_ALERT );
		return SelectSchedule();
	}
#ifdef ASW_FEARFUL_HARVESTERS
	// If I'm scared of this enemy run away
	if ( IRelationType( GetEnemy() ) == D_FR )
	{
		if (HasCondition( COND_SEE_ENEMY )	|| 
			HasCondition( COND_LIGHT_DAMAGE )|| 
			HasCondition( COND_HEAVY_DAMAGE ))
		{
			FearSound();
			//ClearCommandGoal();
			return SCHED_RUN_FROM_ENEMY;
		}

		// If I've seen the enemy recently, cower. Ignore the time for unforgettable enemies.
		AI_EnemyInfo_t *pMemory = GetEnemies()->Find( GetEnemy() );
		if ( (pMemory && pMemory->bUnforgettable) || (GetEnemyLastTimeSeen() > (gpGlobals->curtime - 5.0)) )
		{
			// If we're facing him, just look ready. Otherwise, face him.
			if ( FInAimCone( GetEnemy()->EyePosition() ) )
				return SCHED_COMBAT_STAND;

			return SCHED_FEAR_FACE;
		}
	}
#endif
	// Check if need to reload
	if ( HasCondition( COND_LOW_PRIMARY_AMMO ) || HasCondition( COND_NO_PRIMARY_AMMO ) )
	{
		return SCHED_HIDE_AND_RELOAD;
	}

#ifdef ASW_FEARFUL_HARVESTERS
	if ( HasCondition(COND_TOO_CLOSE_TO_ATTACK) ) 
		return SCHED_RUN_FROM_ENEMY; //SCHED_BACK_AWAY_FROM_ENEMY;
#endif

	if ( GetShotRegulator()->IsInRestInterval() )
	{
		if ( HasCondition(COND_CAN_RANGE_ATTACK1) )
			return SCHED_COMBAT_FACE;
	}

	// we can see the enemy
	if ( HasCondition(COND_CAN_RANGE_ATTACK1) )
	{
		return SCHED_RANGE_ATTACK1;
	}

	if ( HasCondition(COND_CAN_RANGE_ATTACK2) )
		return SCHED_RANGE_ATTACK2;

	if ( HasCondition(COND_CAN_MELEE_ATTACK1) )
		return SCHED_MELEE_ATTACK1;

	if ( HasCondition(COND_CAN_MELEE_ATTACK2) )
		return SCHED_MELEE_ATTACK2;

	if ( HasCondition(COND_NOT_FACING_ATTACK) )
		return SCHED_COMBAT_FACE;

	// if we're not attacking, then back away
	return SCHED_RUN_FROM_ENEMY;
}

int CASW_Harvester::TranslateSchedule( int scheduleType )
{
	if ( scheduleType == SCHED_RANGE_ATTACK1 )
	{
		RemoveAllGestures();
		return SCHED_ASW_HARVESTER_LAY_CRITTER;
	}

	if ( scheduleType == SCHED_COMBAT_FACE && IsUnreachable( GetEnemy() ) )
		return SCHED_TAKE_COVER_FROM_ENEMY;

	return BaseClass::TranslateSchedule( scheduleType );
}

CAI_BaseNPC* CASW_Harvester::SpawnAlien()
{
	if (asw_harvester_suppress_children.GetBool())
		return NULL;

	CBaseEntity	*pEntity = CreateEntityByName( "asw_parasite_defanged" );
	CAI_BaseNPC	*pNPC = dynamic_cast<CAI_BaseNPC*>(pEntity);

	if ( !pNPC )
	{
		Warning("NULL Ent in CASW_Harvester!\n");
		return NULL;
	}

	pNPC->AddSpawnFlags( SF_NPC_FALL_TO_GROUND );
	
	pNPC->SetAbsOrigin( GetAbsOrigin() );

	// Strip pitch and roll from the spawner's angles. Pass only yaw to the spawned NPC.
	QAngle angles = GetAbsAngles();
	angles.x = 0.0;
	angles.z = 0.0;
	pNPC->SetAbsAngles( angles );

	IASW_Spawnable_NPC* pSpawnable = dynamic_cast<IASW_Spawnable_NPC*>(pNPC);
	ASSERT(pSpawnable);	
	if ( !pSpawnable )
	{
		Warning("NULL Spawnable Ent in CASW_Harvester!\n");
		UTIL_Remove(pNPC);
		return NULL;
	}

	DispatchSpawn( pNPC );
	pNPC->SetOwnerEntity( this );
	pNPC->Activate();

	CASW_Parasite *pParasite = dynamic_cast<CASW_Parasite*>(pNPC);
	if (pParasite)
	{
		m_iCrittersAlive++;
		pParasite->SetMother(this);
	}

	return pNPC;
}

void CASW_Harvester::ChildAlienKilled(CASW_Alien* pParasite)
{
	m_iCrittersAlive--;
}


void CASW_Harvester::SetSnatchee(CASW_Marine *pMarine)
{ 
	m_hBodySnatchee.Set(pMarine); 
}

CASW_Marine *CASW_Harvester::GetMarineSnatchee()
{
	return dynamic_cast<CASW_Marine*>( m_hBodySnatchee.Get() );
}


CASW_Body_Snatch_State *CASW_Harvester::GetBodySnatchState() ///< returns NULL if I am not participating in body-snatching
{
	CBaseEntity *pEnt = m_hBodySnatchee.Get();
	if ( pEnt )
	{
		Assert( dynamic_cast<CASW_Marine *>(pEnt) );
		return static_cast<CASW_Marine *>(pEnt)->GetBodySnatchState();
	}
	else
	{
		return NULL;
	}
}

// NULL input means "unglue proboscis"
bool CASW_Harvester::GlueProboscisToMarine( CASW_Marine* RESTRICT pMarine )
{
	CASW_Body_Snatch_State * RESTRICT pSnatchState = GetBodySnatchState();
	if ( pMarine ) // attach
	{
		Assert( pSnatchState->m_hSnatcher.Get() == this );
		// get ragdoll pointer for marine
		CRagdollProp* pBodyRags = pMarine->GetRagdollProp();
		if ( !pBodyRags )
		{
			Warning( "Tried to snatch body that didn't have a ragdoll." );
			return false;
		}


#if ASW_HARVESTER_USES_PHYSICS_CONSTRAINT
		// get phys object for my tongue bone
		CBoneFollower *pTongueFollower = static_cast<CBoneFollower *>(m_BoneFollowerManager.GetBoneFollower( HARVESTER_TRUNK_FOLLOWER_INDEX )->hFollower.Get());
		IPhysicsObject *pTonguePhysics = pTongueFollower ? pTongueFollower->VPhysicsGetObject() : NULL;
		if ( !pTonguePhysics )
		{
			Assert( pTongueFollower ); 
			Assert( pTonguePhysics ); 
			return false;
		}

		MDLCACHE_CRITICAL_SECTION();

		// get marine attachment bone
		int iPhysicsBone = pBodyRags->GetPhysicsBone( pBodyRags->GetAttachmentBone( pBodyRags->LookupAttachment("zipline") ) );

		IPhysicsObject *list[VPHYSICS_MAX_OBJECT_LIST_COUNT];
		int listCount = pBodyRags->VPhysicsGetObjectList( list, ARRAYSIZE(list) );
		if ( iPhysicsBone < listCount )
		{
			{
				Vector tongPos;
				Vector neckPos; QAngle neckAng;
				pTonguePhysics->GetPosition( &tongPos, NULL );
				list[iPhysicsBone]->GetPosition( &neckPos, &neckAng );

				NDebugOverlay::Cross3D( tongPos, 6.0f, 255, 0, 0, false, 5.0f );
				NDebugOverlay::Cross3D( neckPos, 6.0f, 0, 255, 255, false, 5.0f );

				list[iPhysicsBone]->SetPosition( tongPos, neckAng, false );
			}
			// glue them together
			/*
			pBodyRags->SetParent(this);
			pBodyRags->SetOwnerEntity(this);
			*/

			pBodyRags->AddSolidFlags( FSOLID_NOT_SOLID );

			constraint_ballsocketparams_t fixed;
			fixed.Defaults();
			fixed.InitWithCurrentObjectState( pTonguePhysics, list[iPhysicsBone], pTongueFollower->GetAbsOrigin() );
			fixed.constraint.Defaults();

			// m_BodySnatching.m_pAttachConstraint = physenv->CreateFixedConstraint( pTonguePhysics, list[iPhysicsBone], NULL, fixed );
			pSnatchState->SetConstraint( physenv->CreateBallsocketConstraint( pTonguePhysics, list[iPhysicsBone], NULL, fixed ) );
			return true;
		}
		else
		{
			Assert( iPhysicsBone < listCount ); return false;
		}
#else
		pBodyRags->SetParent( this );
		pBodyRags->SetOwnerEntity( this );
		pBodyRags->SetMoveType( MOVETYPE_NOCLIP );
		pBodyRags->AddSolidFlags( FSOLID_NOT_SOLID );
		return true;
#endif

		Assert( false ); return false;
	}
	else // detach
	{
		if ( !pSnatchState->IsValid() )
		{
			Assert(pSnatchState->IsValid());
			return false;
		}
		
		Assert(pSnatchState->IsAttached());
		pSnatchState->ReleaseConstraint();
		return true;
	}
}

void CASW_Harvester::StartTouch( CBaseEntity *pOther )
{
	BaseClass::StartTouch( pOther );

	// hurt marines touching me if I am not a body snatcher
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(pOther);
	if ( GetBodySnatchState() == NULL &&  pMarine )
	{
		// don't hurt him if he was hurt recently
		if (m_fLastTouchHurtTime + 0.6f > gpGlobals->curtime)
		{
			return;
		}
		// hurt the marine
		Vector vecForceDir = (pMarine->GetAbsOrigin() - GetAbsOrigin());
		CTakeDamageInfo info( this, this, asw_harvester_touch_damage.GetInt(), DMG_SLASH );
		CalculateMeleeDamageForce( &info, vecForceDir, pMarine->GetAbsOrigin() );
		pMarine->TakeDamage( info );
		m_fLastTouchHurtTime = gpGlobals->curtime;
	}
}

int CASW_Harvester::SelectDeadSchedule()
{
	// Adrian - Alread dead (by animation event maybe?)
	// Is it safe to set it to SCHED_NONE?
	if ( m_lifeState == LIFE_DEAD )
		 return SCHED_NONE;

	CleanupOnDeath();
	return SCHED_DIE;
}

int CASW_Harvester::SelectFlinchSchedule_ASW()
{
	// only flinch in easy mode
	if (ASWGameRules() && ASWGameRules()->GetSkillLevel() != 1)
		return SCHED_NONE;

	if ( !HasCondition(COND_HEAVY_DAMAGE) && !HasCondition(COND_LIGHT_DAMAGE) )
		return SCHED_NONE;

	if ( IsCurSchedule( SCHED_BIG_FLINCH ) )
		return SCHED_NONE;

	// only flinch if shot during a laying a critter
	if (! (GetTask() && (GetTask()->iTask == TASK_LAY_CRITTER)) )
		return SCHED_NONE;
		
	// Any damage. Break out of my current schedule and flinch.
	Activity iFlinchActivity = GetFlinchActivity( true, false );
	if ( HaveSequenceForActivity( iFlinchActivity ) )
		return SCHED_BIG_FLINCH;

	return SCHED_NONE;
}

void CASW_Harvester::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();

	if ( IsCurSchedule( SCHED_RUN_FROM_ENEMY ) )
	{
		SetCustomInterruptCondition( COND_CAN_RANGE_ATTACK1 );
	}
}

bool CASW_Harvester::OverrideMove( float flInterval )
{
	if ( m_lifeState == LIFE_ALIVE && ( m_NPCState != NPC_STATE_SCRIPT))
	{		
		const Task_t * RESTRICT pTask = GetTask();
		if ( !pTask )
			return false;

		switch ( pTask->iTask )
		{
		case TASK_TELEPORT_ABOVE_BODY:
		case TASK_DESCEND_UPON_BODY:
		case TASK_GLUE_TONGUE_TO_HEAD:
		case TASK_ASCEND_WITH_BODY:
		case TASK_ABSCOND_WITH_BODY:
		case TASK_DESCEND_WITH_BODY:
		case TASK_STOP_BODYSNATCHING:
			return MoveExecute_Alive( flInterval );
			break;
		default:
			return false;
		}
	}

	return false;
}


bool CASW_Harvester::MoveExecute_Alive(float flInterval)
{
	const Task_t * RESTRICT pTask = GetTask();
	if ( !pTask )
		return false;

	// remove any blended layers from pathed movement
	RemoveAllGestures();

	// validate the task
	switch ( pTask->iTask )
	{
	case TASK_TELEPORT_ABOVE_BODY:
	{
		// just done
		return true;
	}
	break;
	case TASK_DESCEND_UPON_BODY:
	{
		float flTimeLeft = GetTimeTaskStarted() + asw_bodysnatcher_descent_time.GetFloat() - gpGlobals->curtime;
		if ( flTimeLeft > 0 )
		{
			// move such that we'll get there at the right time.
			Vector vecNewVelocity = ( m_vMovementOverrideGoal - GetAbsOrigin() ) / flTimeLeft;
			UTIL_SetOrigin( this, GetAbsOrigin() + ( vecNewVelocity * flInterval ) );
			SetAbsVelocity( vecNewVelocity );
			GetMotor()->SetMoveVel( vecNewVelocity );
		}
	}
	break;
	case TASK_GLUE_TONGUE_TO_HEAD:
	{
		// just done
		return true;
	}
	break;
	case TASK_ASCEND_WITH_BODY:
	{
		// move to ascent destination
		Vector vDistToTravel = m_vMovementOverrideGoal - GetAbsOrigin();
		float flDistToTravel = vDistToTravel.Length();
		if ( flDistToTravel <= asw_bodysnatcher_abscond_velocity.GetFloat() * flInterval )
		{
			// we're there 
			UTIL_SetOrigin( this, m_vMovementOverrideGoal );
			SetAbsVelocity( Vector(0,0,0) );
			GetMotor()->SetMoveVel( Vector(0,0,0) );
			m_bMovementOverrideSignalsComplete = true;
		}
		else
		{
			// still moving
			Vector vecNewVelocity = vDistToTravel * (asw_bodysnatcher_abscond_velocity.GetFloat() / flDistToTravel );
			UTIL_SetOrigin( this, GetAbsOrigin() + ( vecNewVelocity * flInterval ) );
			SetAbsVelocity( vecNewVelocity );
			GetMotor()->SetMoveVel( vecNewVelocity );
		}
	}
	break;
	case TASK_ABSCOND_WITH_BODY:
	{
		// move to abscond destination
		Vector vDistToTravel = m_vMovementOverrideGoal - GetAbsOrigin();
		float flDistToTravel = vDistToTravel.Length();
		if ( flDistToTravel <= asw_bodysnatcher_abscond_velocity.GetFloat() * flInterval )
		{
			// we're there 
			UTIL_SetOrigin( this, m_vMovementOverrideGoal );
			SetAbsVelocity( Vector(0,0,0) );
			GetMotor()->SetMoveVel( Vector(0,0,0) );
			m_bMovementOverrideSignalsComplete = true;
		}
		else
		{
			// still moving
			Vector vecNewVelocity = vDistToTravel * (asw_bodysnatcher_abscond_velocity.GetFloat() / flDistToTravel );
			UTIL_SetOrigin( this, GetAbsOrigin() + ( vecNewVelocity * flInterval ) );
			SetAbsVelocity( vecNewVelocity );
			GetMotor()->SetMoveVel( vecNewVelocity );
			// yaw to face it
			Vector vec2DTravelDirection = vDistToTravel;
			vec2DTravelDirection.z = 0;
			vec2DTravelDirection.NormalizeInPlace();
			
			QAngle idealFacing, currentFacing = GetAbsAngles();
			VectorAngles( vec2DTravelDirection , idealFacing );
			float yawError = idealFacing.y - currentFacing.y;
			// max degrees permitted to turn this frame
			float degsThisFrame = MaxYawSpeed() * flInterval;
			if ( fabs(yawError) <= degsThisFrame )
			{
				currentFacing.y = idealFacing.y;
			}
			else
			{
				currentFacing.y = ( yawError >= 0 ) ? currentFacing.y + degsThisFrame : currentFacing.y - degsThisFrame; 
			}
			SetAbsAngles( currentFacing );
			
		}
	}
	break;
	case TASK_DESCEND_WITH_BODY:
	{
		// move to abscond destination
		Vector vDistToTravel = m_vMovementOverrideGoal - GetAbsOrigin();
		float flDistToTravel = vDistToTravel.Length();
		if ( flDistToTravel <= asw_bodysnatcher_abscond_velocity.GetFloat() * flInterval )
		{
			// we're there 
			UTIL_SetOrigin( this, m_vMovementOverrideGoal );
			SetAbsVelocity( Vector(0,0,0) );
			GetMotor()->SetMoveVel( Vector(0,0,0) );
			m_bMovementOverrideSignalsComplete = true;

			// if i'm on fire, douse myself so that I don't just burn to death and release the marine
			// without effort.
			Extinguish();
		}
		else
		{
			// still moving
			Vector vecNewVelocity = vDistToTravel * (asw_bodysnatcher_abscond_velocity.GetFloat() / flDistToTravel );
			UTIL_SetOrigin( this, GetAbsOrigin() + ( vecNewVelocity * flInterval ) );
			SetAbsVelocity( vecNewVelocity );
			GetMotor()->SetMoveVel( vecNewVelocity );
		}
		/*
		// move down
		trace_t trace;
		Vector vecNewVelocity = Vector( 0, 0, -asw_bodysnatcher_abscond_velocity.GetFloat() );
		Vector vecMovementThisFrame = vecNewVelocity * flInterval;
		UTIL_TraceEntity( this, GetAbsOrigin(), GetAbsOrigin()+ vecMovementThisFrame, MASK_NPCSOLID & ~CONTENTS_MONSTER, &trace );
		if ( trace.fraction < 1 )
		{
			// hit ground
			UTIL_SetOrigin( this, trace.endpos );
			SetAbsVelocity( Vector(0,0,0) );
			GetMotor()->SetMoveVel( Vector(0,0,0) );
			m_bMovementOverrideSignalsComplete = true;
		}
		else
		{
			UTIL_SetOrigin( this, GetAbsOrigin() + ( vecMovementThisFrame ) );
			SetAbsVelocity( vecNewVelocity );
			GetMotor()->SetMoveVel( vecNewVelocity );
		}
		*/
	}
	break;
	case TASK_STOP_BODYSNATCHING:
		{
			// move to ascent destination
			Vector vDistToTravel = m_vMovementOverrideGoal - GetAbsOrigin();
			float flDistToTravel = vDistToTravel.Length();
			if ( flDistToTravel <= asw_bodysnatcher_abscond_velocity.GetFloat() * flInterval )
			{
				// we're there 
				UTIL_SetOrigin( this, m_vMovementOverrideGoal );
				SetAbsVelocity( Vector(0,0,0) );
				GetMotor()->SetMoveVel( Vector(0,0,0) );
				m_bMovementOverrideSignalsComplete = true;
			}
			else
			{
				// still moving
				Vector vecNewVelocity = vDistToTravel * (asw_bodysnatcher_abscond_velocity.GetFloat() / flDistToTravel );
				UTIL_SetOrigin( this, GetAbsOrigin() + ( vecNewVelocity * flInterval ) );
				SetAbsVelocity( vecNewVelocity );
				GetMotor()->SetMoveVel( vecNewVelocity );
			}
		}
		break;
	default:
		Warning( "Body snatcher is in move override outside of the correct task!" );
		Assert(false);
		return false;
	}	

	return false;
}

void CASW_Harvester::StartTask( const Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_LAY_CRITTER:
		{
			ResetIdealActivity((Activity) ACT_HARVESTER_LAY_CRITTER);
			break;
		}
	case TASK_STOP_BODYSNATCHING:
		{			
			m_vMovementOverrideGoal = GetAbsOrigin() + Vector( 0, 0, 1000 );
			break;
		}
	case TASK_GLUE_TONGUE_TO_HEAD:
		{
			m_takedamage = DAMAGE_YES;
			break;
		}
	case TASK_BUILD_PATH_TO_BODY:
		{
			break;
		}
	case TASK_BUILD_PATH_AWAY_WITH_BODY_HIDE:
		{
			break;
		}
	case TASK_TELEPORT_ABOVE_BODY:
		{
			// we'll do the work in RunTask()
			// SetMoveType( MOVETYPE_FLY );
			m_takedamage = DAMAGE_NO;
			break; 
		}
	case TASK_DESCEND_UPON_BODY:
		{
			// the real work is done in MoveExecute_Alive
			CBaseEntity *pSnatchee = m_hBodySnatchee.Get();
			if ( pSnatchee )
			{
				m_vMovementOverrideGoal = pSnatchee->GetAbsOrigin();
				// m_vMovementOverrideGoal.z += WorldAlignSize().z/2;
			}
			else
			{
				TaskFail( "Body has gone away."  );
			}

			break;
		}
	case TASK_ASCEND_WITH_BODY:
		{
			// the real work is done in MoveExecute_Alive
			CBaseEntity *pSnatchee = m_hBodySnatchee.Get();
			if ( pSnatchee )
			{
				m_vMovementOverrideGoal = pSnatchee->GetAbsOrigin();
				m_vMovementOverrideGoal.z += asw_bodysnatcher_abscond_height.GetFloat();
			}
			else
			{
				TaskFail( "Body has gone away."  );
			}
			CASW_Marine *pMarineSnatchee = GetMarineSnatchee();
			if ( pMarineSnatchee )
			{
				pMarineSnatchee->SetDevourStartTime( 0 );
				pMarineSnatchee->SetDevourEndTime( 0 );
			}

			break;
		}
	case TASK_ABSCOND_WITH_BODY:
		{
			// the real work is done in MoveExecute_Alive
			CBaseEntity *pSnatchee = m_hBodySnatchee.Get();
			if ( pSnatchee )
			{
				if ( TryToFindAbscondDestination( &m_vMovementOverrideGoal ) )
				{
					m_vMovementOverrideGoal.z += asw_bodysnatcher_abscond_height.GetFloat();
				}
				else
				{
					TaskFail( "Failed to navigate to exit."  );
				}
			}
			else
			{
				TaskFail( "Body has gone away ."  );
			}

			break;
		}
	case TASK_DESCEND_WITH_BODY:
		{
			if ( asw_bodysnatcher_ignore_col_descending.GetBool() )
			{
				// trace to ground
				CBaseEntity *pSnatchee = m_hBodySnatchee.Get();
				if ( pSnatchee )
				{
					// Vector vPointOnGround = GetAbsOrigin() + Vector( 0, 0, -2.0f * asw_bodysnatcher_abscond_height.GetFloat() );

					Vector vPointOnGround = m_vMovementOverrideGoal;
					vPointOnGround.z += -asw_bodysnatcher_abscond_height.GetFloat(); // + 12.f;

					/*
					trace_t trace;
					UTIL_TraceEntity( this, vPointOnGround, vPointOnGround - Vector( 0, 0, -asw_bodysnatcher_abscond_height.GetFloat() ) , MASK_NPCSOLID & ~CONTENTS_MONSTER, &trace );
					AssertMsg( trace.fraction > 0.05, "Bodysnatcher hit something immediately when trying to descend" );
					AssertMsg( trace.fraction < 1, "Bodysnatcher is plummeting into the depths of infinity\n" );
					m_vMovementOverrideGoal = trace.endpos;
					*/

					m_vMovementOverrideGoal = vPointOnGround;
					SetCollisionGroup( COLLISION_GROUP_NONE );
					// 					SetCollisionGroup( ASW_COLLISION_GROUP_BODY_SNATCHER );
				}
				else
				{
					SetCollisionGroup( ASW_COLLISION_GROUP_BODY_SNATCHER );
					TaskFail( "Body has gone away."  );
				}
			}
			else
			{
				// trace to ground
				CBaseEntity *pSnatchee = m_hBodySnatchee.Get();
				if ( pSnatchee )
				{
					Vector vPointOnGround = GetAbsOrigin() + Vector( 0, 0, -2.0f * asw_bodysnatcher_abscond_height.GetFloat() );
					trace_t trace;
					UTIL_TraceEntity( this, GetAbsOrigin(), vPointOnGround, MASK_NPCSOLID & ~CONTENTS_MONSTER, &trace );
					AssertMsg( trace.fraction > 0.05, "Bodysnatcher hit something immediately when trying to descend" );
					AssertMsg( trace.fraction < 1, "Bodysnatcher is plummeting into the depths of infinity\n" );
					m_vMovementOverrideGoal = trace.endpos;
				}
				else
				{
					TaskFail( "Body has gone away."  );
				}
			}

			break;
		}
	case TASK_CHEW_BODY:
		{
			CASW_Marine *pMarine =GetMarineSnatchee();
			if ( pMarine )
			{
				if ( pMarine->GetDevourEndTime() == 0 )
				{
					pMarine->SetDevourStartTime( gpGlobals->curtime );
					pMarine->SetDevourEndTime( gpGlobals->curtime + asw_bodysnatcher_devour_time.GetFloat() );
				}
			}
		}
		break;
	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

extern ConVar asw_horde_max_distance;
void CASW_Harvester::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_LAY_CRITTER:
		{
			if (IsActivityFinished())
			{
				TaskComplete();
			}
			break;
		}
	case TASK_STOP_BODYSNATCHING:
		{
			//GlueProboscisToMarine( false );
			if ( GetBodySnatchState() )
			{
				GetBodySnatchState()->Invalidate();
			}
				//TaskFail( "Lost BodySnatchState" );

			if ( m_bMovementOverrideSignalsComplete )
			{
				// die
				//TakeDamage( CTakeDamageInfo( this, this, 1000000, DMG_GENERIC ) );
				UTIL_Remove( this );

				TaskComplete();
			}
			break;
		}
	case TASK_GLUE_TONGUE_TO_HEAD:
		{
			if ( !GetBodySnatchState() )
				TaskFail( "Lost BodySnatchState" );

			m_BoneFollowerManager.UpdateBoneFollowers(this);
			if ( GetBodySnatchState()->IsValid() )
			{
				if ( GlueProboscisToMarine( static_cast<CASW_Marine *>(GetBodySnatchState()->m_hMarine.Get()) ) )
				{
					TaskComplete();
				}
				else
				{
					TaskFail( "Couldn't glue tongue to body." );
				}
			}
			else
			{
				TaskFail( "Body has gone away." );
			}
			break;
		}
	case TASK_CHEW_BODY:
		{
			CASW_Marine *pMarine = GetMarineSnatchee();
			if ( pMarine )
			{
				if ( pMarine->GetDevourEndTime() > 0 && gpGlobals->curtime >= pMarine->GetDevourEndTime() )
				{
					DevourVictim();
					TaskComplete();
				}

				if ( gpGlobals->curtime > m_flDevourBloodTime )
				{
					CRagdollProp* pBodyRags = pMarine->GetRagdollProp();
					if ( pBodyRags )
					{
						// spawn bloody particle effect
						DispatchParticleEffect( "blood_advisor_puncture_withdraw", pBodyRags->WorldSpaceCenter(), vec3_angle );
					}
					m_flDevourBloodTime = gpGlobals->curtime + asw_bodysnatcher_blood_interval.GetFloat();
				}
			}
			break;
		}
	case TASK_BUILD_PATH_TO_BODY:
		{
			CBaseEntity *pSnatchee = m_hBodySnatchee.Get();
			if ( pSnatchee )
			{
				if ( GetNavigator()->SetGoal( pSnatchee->GetAbsOrigin() ) )
				{
					TaskComplete();
				}
			}
			else
			{
				TaskFail( "Body has gone away."  );
			}
			break;
		}
	case TASK_BUILD_PATH_AWAY_WITH_BODY_HIDE:
		{
			if ( SetEscapeRouteWithBody() )
			{
				TaskComplete();
			}
			else if ( GetNavigator()->SetRandomGoal( asw_horde_max_distance.GetFloat() * random->RandomFloat(4.0f, 8.0f) ) )
			{
				Warning("Bodysnatcher couldn't navigate to flee node; using random node instead.\n");
				TaskComplete();
			}
			else
			{
				Warning("Bodysnatcher couldn't flee.\n");
				// else try again next frame
				/* 
				TaskFail(FAIL_NO_REACHABLE_NODE);
				*/
			}
			break;
		}
	case TASK_TELEPORT_ABOVE_BODY:
		{
			// warp to a point above the body's head
			CBaseEntity *pSnatchee = m_hBodySnatchee.Get();
			if ( pSnatchee )
			{
				Vector vSpawnPoint = pSnatchee->GetAbsOrigin();
				vSpawnPoint.z += WorldAlignSize().z + asw_bodysnatcher_appear_height.GetFloat() ;

				Teleport( &vSpawnPoint, NULL, NULL );
				TaskComplete();
			}
			else
			{
				TaskFail( "Body has gone away."  );
			}
			break;
		}
	case TASK_DESCEND_UPON_BODY:
		{
			// the real work is done in MoveExecute_Alive
			if ( gpGlobals->curtime >= GetTimeTaskStarted() + asw_bodysnatcher_descent_time.GetFloat() )
			{
				m_bMovementOverrideSignalsComplete = false;
				TaskComplete();
			}
			
			break;
		}
	case TASK_ASCEND_WITH_BODY:
		{
			// the real work is done in MoveExecute_Alive
			if ( m_bMovementOverrideSignalsComplete )
			{
				m_bMovementOverrideSignalsComplete = false;
				TaskComplete();
			}

			break;
		}
	case TASK_ABSCOND_WITH_BODY:
		{
			// the real work is done in MoveExecute_Alive
			if ( m_bMovementOverrideSignalsComplete )
			{
				m_bMovementOverrideSignalsComplete = false;
				TaskComplete();
			}

			break;
		}
	case TASK_DESCEND_WITH_BODY:
		{
			// the real work is done in MoveExecute_Alive
			if ( m_bMovementOverrideSignalsComplete )
			{
				m_bMovementOverrideSignalsComplete = false;
				SetCollisionGroup( ASW_COLLISION_GROUP_BODY_SNATCHER ); // asw_bodysnatcher_ignore_col_descending
				TaskComplete();
			}

			break;
		}
	default:
		{
			BaseClass::RunTask(pTask);
			break;
		}
	}
}


bool CASW_Harvester::TryToFindAbscondDestination( Vector * RESTRICT pAbscondTo ) RESTRICT
{
	// try to find someplace far away
	extern ConVar asw_horde_min_distance;
	extern ConVar asw_horde_max_distance;
	// GetNode
	// CAI_Network * RESTRICT pNetwork = GetNavigator()->GetNetwork();

	// define the annulus 
	const float flMinNodeDistance = asw_horde_min_distance.GetFloat();
	const float flMaxNodeDistance = asw_horde_max_distance.GetFloat();
	const float flAnnulusHalfWidth = (flMaxNodeDistance - flMinNodeDistance)/2;
	const float flOptimalDistance = flMinNodeDistance + flAnnulusHalfWidth;

	Vector vAbsOrigin2D = GetAbsOrigin();
	vAbsOrigin2D.z = 0;

	// define the preferred direction
	Vector vOptimalFleeDirection;
	
	if ( const CASW_Objective *pCurrentObjective = CASW_Objective::GetActiveObjective() )
	{
		const CASW_Objective *pDummy = CASW_Objective::GetDummyForObjective( pCurrentObjective );
		vOptimalFleeDirection = (pDummy ? pDummy->GetAbsOrigin() : pCurrentObjective->GetAbsOrigin()) - vAbsOrigin2D;
	}
	else
	{
		vOptimalFleeDirection = ASWDirector()->GetThreatMap()->GetEscapeRoomPos() - vAbsOrigin2D;
	}

	// clamp flee direction to 2d and normalize
	vOptimalFleeDirection.z = 0;
	vOptimalFleeDirection.NormalizeInPlace();

	// walk all nodes trying to find the best one.
	const int iTotalNodes = g_pBigAINet->NumNodes();
	const int iHull = GetHullType();

	float flBestScore = -FLT_MAX;
	const CAI_Node *pBestNode = NULL;
	for ( int iNode = 0 ; iNode < iTotalNodes ; iNode++ )
	{
		CAI_Node *pNode = g_pBigAINet->GetNode( iNode );
		// filters....
		if ( !pNode || pNode->GetType() != NODE_GROUND )
			continue;
		
		Vector vecNodePos = pNode->GetPosition( iHull );
		
		if ( !CASW_FuncNoSpawns::IsBodySnatcherDestinationAllowedAt( vecNodePos ) )
			continue;

		// clamp to 2d
		vecNodePos.z = 0;

		Vector vHereToThere = vecNodePos - vAbsOrigin2D;
		Assert( vHereToThere.z == 0 );

		// compute a heuristic score. "fail" nodes are negative, 
		// but that's fine.
		float flTestScore;
		const float flDistToTest = vHereToThere.Length();
		flTestScore = 1.0f -  Sqr( (flOptimalDistance - flDistToTest) / flAnnulusHalfWidth ) ;

		// ranges from 1 at perfect match to 0 at meh match to -1 at wrong direction entirely
		float flDotProduct = vHereToThere.Dot( vOptimalFleeDirection ) / flDistToTest;
		
		if ( flTestScore >= 0 )
		{
			flTestScore *= flDotProduct;
		}
		else
		{
			flTestScore *= 1 - flDotProduct ;
		}

		if ( flTestScore > flBestScore )
		{
			flBestScore = flTestScore;
			pBestNode = pNode;
		}
	}

	if ( flBestScore < 0 )
	{
		Warning( "Harvester failed to find adequate escape node." );
	}
	if ( pBestNode )
	{
		*pAbscondTo = pBestNode->GetPosition( iHull );
		return true;
	}


	/*
	CAI_Node *pNearestNode = pNetwork->GetNode( pNetwork->NearestNodeToPoint( this, GetAbsOrigin() ) );
	if ( !pNearestNode )
	{
		Warning("Bodysnatcher couldn't find nearest nav-node.\n");
		return false;
	}
	
	CAI_Node *pFleeNode = pNetwork->FindNodeDistanceAwayFromStart( 
		pNearestNode, GetAbsOrigin(), 
		Sqr(asw_horde_min_distance.GetFloat() * 0.75f), Sqr(asw_horde_max_distance.GetFloat()), 
		HULL_LARGE, bits_CAP_MOVE_GROUND );

	if ( pFleeNode )
	{
		*pAbscondTo = pFleeNode->GetPosition( GetHullType() );
		return true;
	}

	// try it the other way
	// create a path to the exit location, then try to walk N units along it. If I can't do that (impossible to pathfind or too close),
	// just run away.
	AI_Waypoint_t * RESTRICT pRoute = GetPathfinder()->BuildRoute( GetAbsOrigin(), ASWDirector()->GetThreatMap()->GetEscapeRoomPos(),
		NULL, 50.f );
	float fleeDistance = asw_harvester_bodysnatch_fleedistance.GetFloat();
	if ( pRoute )
	{
		// walk forward through the waypoints to find where we get to just the right distance
		AI_Waypoint_t * RESTRICT pWaypoint;
		for ( pWaypoint = pRoute ;
			pWaypoint->GetNext() && fleeDistance > 0 ;
			pWaypoint = pWaypoint->GetNext() )
		{
			float distBetweenHereAndNext = pWaypoint->flPathDistGoal - pWaypoint->GetNext()->flPathDistGoal;
			Assert( distBetweenHereAndNext >= 0 );
			fleeDistance -= distBetweenHereAndNext;
		}

		Assert( pWaypoint );

		*pAbscondTo = pWaypoint->GetPos();
		
		ASWPathUtils()->DeleteRoute( pRoute ); // don't leak
		return true;
	}
	else
	{
		return false;
	}
	*/

	return false;
	
}


/// tries to create and set an escape route with a snatched body.
/// if this returns true, a path has successfully been set and you do
/// not need to call to GetNavigator(). If it returns false, no path has 
/// been set.
/// @TODO: straighten out the logic here, it's a little kooky
bool CASW_Harvester::SetEscapeRouteWithBody()
{
	// try to find someplace far away
	extern ConVar asw_horde_min_distance;
	extern ConVar asw_horde_max_distance;
	// GetNode
	CAI_Network *pNetwork = GetNavigator()->GetNetwork();
	CAI_Node *pNearestNode = pNetwork->GetNode( pNetwork->NearestNodeToPoint( this, GetAbsOrigin() ) );
	if ( !pNearestNode )
	{
		Warning("Bodysnatcher couldn't find nearest nav-node.\n");
		return false;
	}

	float fleeDistance = asw_harvester_bodysnatch_fleedistance.GetFloat();
	bool bRunAway = asw_harvester_bodysnatch_fleedistance.GetBool(); // used for flow control as to whether to run the generic "run away" bloc below
	if ( !bRunAway )
	{

		// create a path to the exit location, then try to walk N units along it. If I can't do that (impossible to pathfind or too close),
		// just run away.
		AI_Waypoint_t * RESTRICT pRoute = GetPathfinder()->BuildRoute( GetAbsOrigin(), ASWDirector()->GetThreatMap()->GetEscapeRoomPos(),
			NULL, 50.f );
		if ( pRoute )
		{
			// walk along the route to make sure we can at least cover the flee distance
			// leverage the fact that we've precomputed the path distances between nodes. 
			// They're stored as distance from goal (eg, it'll decline from N to 0 as you
			// go down the route), but the handy minus operator gets us around such annoyances
			if ( pRoute->flPathDistGoal < fleeDistance )
			{
				// fail; it's not far enough away
				bRunAway = true;

				// don't leak
				ASWPathUtils()->DeleteRoute( pRoute );
			}
			else
			{
				// walk forward through the waypoints to find where we get to just the right distance
				AI_Waypoint_t * RESTRICT pWaypoint;
				for ( pWaypoint = pRoute ;
					  pWaypoint->GetNext() && fleeDistance > 0 ;
					  pWaypoint = pWaypoint->GetNext() )
				{
					float distBetweenHereAndNext = pWaypoint->flPathDistGoal - pWaypoint->GetNext()->flPathDistGoal;
					Assert( distBetweenHereAndNext >= 0 );
					fleeDistance -= distBetweenHereAndNext;
				}

				Assert( pWaypoint );
				// we will build the route to this waypoint
				// TODO: write functionality to just hand the route over to the navigator; right now we need to tear it down and rebuild it
				ASWPathUtils()->DeleteRoute( pRoute ); // don't leak
				bRunAway = !GetNavigator()->SetGoal( pWaypoint->GetPos() );

				return true;
			}
		}
		else
		{
			bRunAway = true;
		}
	}

	if ( bRunAway )
	{
		CAI_Node *pFleeNode = pNetwork->FindNodeDistanceAwayFromStart( 
			pNearestNode, GetAbsOrigin(), 
			Sqr(asw_horde_min_distance.GetFloat() * 0.75f), Sqr(asw_horde_max_distance.GetFloat()), 
			HULL_LARGE, bits_CAP_MOVE_GROUND );
		if ( !pFleeNode )
		{
			Warning("Bodysnatcher couldn't find flee node in 'run away' mode.\n");
		}

		return ( pFleeNode && GetNavigator( )->SetGoal( pFleeNode->GetPosition( GetHullType( ) ) ) );
	}

	Assert(false); // shouldn't get here
	return false;
}


// only shock damage counts as heavy (and thus causes a flinch even during normal running)
bool CASW_Harvester::IsHeavyDamage( const CTakeDamageInfo &info )
{
	// shock damage never causes flinching
	if (( info.GetDamageType() & DMG_SHOCK ) != 0 )
		return false;

	// explosions always cause a flinch
	if (( info.GetDamageType() & DMG_BLAST ) != 0 )
		return true;
	
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( info.GetAttacker() );	
	if ( pMarine && pMarine->GetActiveASWWeapon() )
	{		
		return pMarine->GetActiveASWWeapon()->ShouldAlienFlinch(this, info);
	}

	return false;
}

void CASW_Harvester::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed(info);

	CASW_Body_Snatch_State *pSnatch = GetBodySnatchState();
	if (pSnatch) 
		pSnatch->OnSnatcherKilled();
	if ( GetMarineSnatchee() )
	{
		GetMarineSnatchee()->SetDevourStartTime( 0 );
		GetMarineSnatchee()->SetDevourEndTime( 0 );
	}

	m_fGibTime = gpGlobals->curtime + random->RandomFloat(20.0f, 30.0f);

	m_BoneFollowerManager.DestroyBoneFollowers();
}

int CASW_Harvester::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	CTakeDamageInfo newInfo(info);

	float damage = info.GetDamage();
	// reduce damage from shotguns and mining laser
	if (info.GetDamageType() & DMG_ENERGYBEAM)
	{
		damage *= 0.4f;
	}
	if (info.GetDamageType() & DMG_BUCKSHOT)
	{
		// hack to reduce vindicator damage (not reducing normal shotty as much as it's not too strong)
		if (info.GetAttacker() && info.GetAttacker()->Classify() == CLASS_ASW_MARINE)
		{
			CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(info.GetAttacker());
			if (pMarine)
			{
				CASW_Weapon_Assault_Shotgun *pVindicator = dynamic_cast<CASW_Weapon_Assault_Shotgun*>(pMarine->GetActiveASWWeapon());
				if (pVindicator)
					damage *= 0.45f;
				else
					damage *= 0.6f;
			}
		}		
	}
	// ignore crush damage when body-snatching
	if ( (info.GetDamageType() & DMG_CRUSH) &&
		 (GetBodySnatchState() != NULL) )
	{
		damage = 0;
	}

	newInfo.SetDamage(damage);

	return BaseClass::OnTakeDamage_Alive(newInfo);
}

void CASW_Harvester::NPCThink()
{
	BaseClass::NPCThink();

	if (m_fGibTime != 0 && gpGlobals->curtime > m_fGibTime)
	{
		CEffectData	data;

		data.m_vOrigin = WorldSpaceCenter();
		data.m_vNormal = Vector(0,0,1);
		
		data.m_flScale = RemapVal( m_iHealth, 0, -500, 1, 3 );
		data.m_flScale = clamp( data.m_flScale, 1, 3 );
		data.m_nColor = 1;
		data.m_fFlags = IsOnFire() ? ASW_GIBFLAG_ON_FIRE : 0;

		DispatchEffect( "HarvesterGib", data );
		UTIL_Remove( this );
		SetThink( NULL );
	}

	// update follower bones
	m_BoneFollowerManager.UpdateBoneFollowers(this);
}


bool CASW_Harvester::ShouldPlayIdleSound( void )
{
	return false;	// asw temp

	//Only do idles in the right states
	if ( ( m_NPCState != NPC_STATE_IDLE && m_NPCState != NPC_STATE_ALERT ) )
		return false;

	//Gagged monsters don't talk
	if ( m_spawnflags & SF_NPC_GAG )
		return false;

	//Don't cut off another sound or play again too soon
	if ( m_flIdleDelay > gpGlobals->curtime )
		return false;

	//Randomize it a bit
	if ( random->RandomInt( 0, 20 ) )
		return false;

	return true;
}

void CASW_Harvester::DevourVictim()
{
	CASW_Marine *pMarine = GetMarineSnatchee();
	if ( pMarine )
	{
		CTakeDamageInfo info( this, this, Vector(0,0,20), GetAbsOrigin(), 1000, DMG_SLASH );
		pMarine->TakeDamage( info );

		CRagdollProp* pBodyRags = pMarine->GetRagdollProp();
		if ( pBodyRags )
		{
			// spawn bloody particle effect
			DispatchParticleEffect( "blood_advisor_puncture_withdraw", pBodyRags->WorldSpaceCenter(), vec3_angle );
		}

		UTIL_Remove( pMarine->GetRagdollProp() );
		pMarine->m_hKnockedOutRagdoll = NULL;
	}

	if ( GetBodySnatchState() )
	{
		GetBodySnatchState()->ReleaseConstraint();
	}
	m_bDevouredVictim = true;
}

AI_BEGIN_CUSTOM_NPC( asw_harvester, CASW_Harvester )

	// Tasks
	DECLARE_TASK( TASK_LAY_CRITTER )
	DECLARE_TASK( TASK_GLUE_TONGUE_TO_HEAD )
	DECLARE_TASK( TASK_BUILD_PATH_TO_BODY )
	DECLARE_TASK( TASK_BUILD_PATH_AWAY_WITH_BODY_HIDE )
	DECLARE_TASK( TASK_CHEW_BODY )
	DECLARE_TASK( TASK_STOP_BODYSNATCHING )
	  // version 2 (demon) behavior tasks
	DECLARE_TASK( TASK_TELEPORT_ABOVE_BODY )
	DECLARE_TASK( TASK_DESCEND_UPON_BODY )
	DECLARE_TASK( TASK_ASCEND_WITH_BODY )
	DECLARE_TASK( TASK_ABSCOND_WITH_BODY )
	DECLARE_TASK( TASK_DESCEND_WITH_BODY )

	// Activities
	DECLARE_ACTIVITY( ACT_HARVESTER_LAY_CRITTER )
	DECLARE_ACTIVITY( ACT_IDLE_GROUND )
	// Events
	DECLARE_ANIMEVENT( AE_HARVESTER_SPAWN_CRITTER )
	DECLARE_ANIMEVENT( AE_HARVESTER_SPAWN_SOUND )

	DEFINE_SCHEDULE
	(
		SCHED_ASW_HARVESTER_LAY_CRITTER,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_FACE_ENEMY			0"
		"		TASK_ANNOUNCE_ATTACK	1"	// 1 = primary attack
		"		TASK_LAY_CRITTER		0"
		""
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ASW_HARVESTER_SNATCH_BODY,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_ASW_HARVESTER_SNATCH_ABORT"
		"		TASK_TELEPORT_ABOVE_BODY		0"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_FLY"
		"		TASK_DESCEND_UPON_BODY			0"
		"		TASK_GLUE_TONGUE_TO_HEAD		0"
		"		TASK_ASCEND_WITH_BODY			0"
		"		TASK_ABSCOND_WITH_BODY			0"
		"		TASK_DESCEND_WITH_BODY			0"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_IDLE_GROUND"
		"		TASK_CHEW_BODY					0"
		"	"
		"	Interrupts"
	)
	DEFINE_SCHEDULE
	(	// not really used
		SCHED_ASW_HARVESTER_SNATCH_BODY_FLEE,

		"	Tasks"
		"		TASK_ABSCOND_WITH_BODY			0"
		"		TASK_DESCEND_WITH_BODY			0"
		"		TASK_CHEW_BODY					0"
		"	"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ASW_HARVESTER_SNATCH_ABORT,

		"	Tasks"
		"		TASK_STOP_BODYSNATCHING			0"
		"	"
		"	Interrupts"
	)
	
AI_END_CUSTOM_NPC()