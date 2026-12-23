#include "cbase.h"
#include "asw_zombie_grenade.h"
#include "npcevent.h"
#include "asw_marine.h"
#include "asw_util_shared.h"
#include "asw_grenade_cluster.h"
#include "asw_gamerules.h"
#include "asw_shareddefs.h"
#include "ai_squad.h"
#include "asw_fx_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define MIN_SPRINT_TIME 2.5f
#define MAX_SPRINT_TIME 5.5f

#define MIN_SPRINT_DISTANCE 64.0f
#define MAX_SPRINT_DISTANCE 512.0f

#define SPRINT_CHANCE_VALUE 10

#define GRENADE_PULL_MAX_DISTANCE 340.0f

#define ZOMBIE_GRENADE_MAX_GRENADES 1

//=========================================================
// squad slots
//=========================================================
enum
{	
	SQUAD_SLOT_ZOMBIE_GRENADE_SPRINT1 = LAST_SHARED_SQUADSLOT,
	SQUAD_SLOT_ZOMBIE_GRENADE_SPRINT2,
};

int ACT_ZOMBINE_GRENADE_PULL;
int ACT_ZOMBINE_GRENADE_WALK;
int ACT_ZOMBINE_GRENADE_RUN;
int ACT_ZOMBINE_GRENADE_IDLE;
int ACT_ZOMBINE_ATTACK_FAST;
int ACT_ZOMBINE_GRENADE_FLINCH_BACK;
int ACT_ZOMBINE_GRENADE_FLINCH_FRONT;
int ACT_ZOMBINE_GRENADE_FLINCH_WEST;
int ACT_ZOMBINE_GRENADE_FLINCH_EAST;
int ACT_MELEE_KICK;

int AE_ZOMBINE_PULLPIN;

LINK_ENTITY_TO_CLASS( asw_zombie_grenade, CASW_ZombieGrenade );

BEGIN_DATADESC( CASW_ZombieGrenade )
	DEFINE_FIELD( m_flSprintTime, FIELD_TIME ),
	DEFINE_FIELD( m_flSprintRestTime, FIELD_TIME ),
	DEFINE_FIELD( m_flSuperFastAttackTime, FIELD_TIME ),
	DEFINE_FIELD( m_hGrenade, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flGrenadePullTime, FIELD_TIME ),
	DEFINE_FIELD( m_iGrenadeCount, FIELD_INTEGER ),
END_DATADESC()

ConVar	asw_zombiegrenade_health( "asw_zombiegrenade_health","200");
ConVar	asw_zombiegrenade_grenade_damage( "asw_zombiegrenade_grenade_damage","150");
ConVar	asw_zombiegrenade_grenade_radius( "asw_zombiegrenade_grenade_radius","128");

float g_flZombieGrenadeTimes = 0;

void CASW_ZombieGrenade::Spawn( void )
{
	Precache();

	BaseClass::Spawn();
	
	SetModel( "models/zombie/Zombie_Soldier.mdl" );
	//SetModelScale( 1.5 );
	SetPoseParameter( "body_pose", 100 );
	SetHullType( HULL_HUMAN );

	//m_iHealth	= ASWGameRules()->ModifyAlienHealthBySkillLevel(asw_zombiegrenade_health.GetFloat());
	m_iHealth = 100.0f;
	SetMaxHealth( m_iHealth );

	m_flFieldOfView		= 0.2;

	m_flSprintTime = 0.0f;
	m_flSprintRestTime = 0.0f;

	if ( m_SquadName != NULL_STRING )
	{
		CapabilitiesAdd( bits_CAP_SQUAD );
	}

	g_flZombieGrenadeTimes = gpGlobals->curtime;
	m_flGrenadePullTime = gpGlobals->curtime;

	m_iGrenadeCount = ZOMBIE_GRENADE_MAX_GRENADES;
}

void CASW_ZombieGrenade::Precache( void )
{
	BaseClass::Precache();

	PrecacheModel( "models/zombie/Zombie_Soldier.mdl" );
	
	PrecacheScriptSound( "Meatbug.FootstepRight" );
	PrecacheScriptSound( "Meatbug.FootstepLeft" );
	PrecacheScriptSound( "Meatbug.FootstepLeft" );
	PrecacheScriptSound( "Meatbug.ScuffRight" );
	PrecacheScriptSound( "Meatbug.ScuffLeft" );
	PrecacheScriptSound( "Meatbug.AttackHit" );
	PrecacheScriptSound( "Meatbug.AttackMiss" );
	PrecacheScriptSound( "Meatbug.Pain" );
	PrecacheScriptSound( "Meatbug.Die" );
	PrecacheScriptSound( "Meatbug.Alert" );
	PrecacheScriptSound( "Meatbug.Idle" );
	PrecacheScriptSound( "Meatbug.Attack" );

	PrecacheScriptSound( "Zombie.FootstepRight" );
	PrecacheScriptSound( "Zombie.FootstepLeft" );
	PrecacheScriptSound( "Zombine.ScuffRight" );
	PrecacheScriptSound( "Zombine.ScuffLeft" );
	PrecacheScriptSound( "Zombie.AttackHit" );
	PrecacheScriptSound( "Zombie.AttackMiss" );
	PrecacheScriptSound( "Zombine.Pain" );
	PrecacheScriptSound( "Zombine.Die" );
	PrecacheScriptSound( "Zombine.Alert" );
	PrecacheScriptSound( "Zombine.Idle" );
	PrecacheScriptSound( "Zombine.ReadyGrenade" );

	PrecacheScriptSound( "ATV_engine_null" );
	PrecacheScriptSound( "Zombine.Charge" );
	PrecacheScriptSound( "Zombie.Attack" );


	PrecacheScriptSound( "Zombine.ReadyGrenade" );

	PrecacheScriptSound( "ATV_engine_null" );


}

void CASW_ZombieGrenade::AlertSound()
{
	EmitSound( "Zombine.Alert" );
}

void CASW_ZombieGrenade::PainSound( const CTakeDamageInfo &info )
{
	EmitSound( "Zombine.Pain" );
}

void CASW_ZombieGrenade::AttackSound()
{
	//EmitSound( "Zombie.Attack" );
}

void CASW_ZombieGrenade::IdleSound()
{
	if( GetState() == NPC_STATE_IDLE && random->RandomFloat( 0, 1 ) == 0 )
	{
		// Moan infrequently in IDLE state.
		return;
	}

	EmitSound( "Zombine.Idle" );
}

void CASW_ZombieGrenade::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "Zombine.Die" );
}

//-----------------------------------------------------------------------------
// Purpose: Sound of a foot sliding/scraping
//-----------------------------------------------------------------------------
void CASW_ZombieGrenade::FootscuffSound( bool fRightFoot )
{
	if( fRightFoot )
	{
		EmitSound( "Zombine.ScuffRight" );
	}
	else
	{
		EmitSound( "Zombine.ScuffLeft" );
	}
}

void CASW_ZombieGrenade::HandleAnimEvent( animevent_t *pEvent )
{

	
	if ( pEvent->event == AE_ZOMBINE_PULLPIN )
	{
		//inflate
		SetFlexWeight( "inflate", 1.0 );
		Vector vecStart;
		QAngle angles;
		GetAttachment( "grenade_attachment", vecStart, angles );


		float fYaw = random->RandomFloat(0, 360);
		QAngle ang(0, fYaw, 0);
		Vector newVel;
		AngleVectors(ang, &newVel);
		newVel *= random->RandomFloat(2, 8);
		newVel.z = random->RandomFloat(20, 40);

		//CASW_Grenade_Vindicator* CASW_Grenade_Vindicator::Vindicator_Grenade_Create( int iDamage, float fRadius, const Vector &position, const QAngle &angles, const Vector &velocity, const AngularImpulse &angVelocity, CBaseEntity *pOwner )
/*
		CASW_Grenade_Cluster *pGrenade = CASW_Grenade_Cluster::Cluster_Grenade_Create( 
			m_iDamage,
			m_DmgRadius,
			0,
			GetAbsOrigin(), ang, newVel, AngularImpulse(0,0,0), m_hFirer.Get() );
*/
		CASW_Grenade_Cluster *pGrenade = CASW_Grenade_Cluster::Cluster_Grenade_Create( 
				asw_zombiegrenade_grenade_damage.GetInt() /*damage*/,
				asw_zombiegrenade_grenade_radius.GetFloat() /*radius*/,
				0, /*clusers*/
				vec3_origin, vec3_angle, newVel, AngularImpulse(0,0,0), this );

		if ( pGrenade )
		{
			int iAttachment = LookupAttachment( "grenade_attachment");

			pGrenade->SetMoveType( MOVETYPE_NONE );
			pGrenade->SetSolid( SOLID_NONE );
			pGrenade->SetCollisionGroup( COLLISION_GROUP_DEBRIS );

			pGrenade->SetAbsOrigin( vecStart );
			pGrenade->SetAbsAngles( angles );

			pGrenade->SetParent( this, iAttachment );

			pGrenade->m_fEarliestAOEDetonationTime = gpGlobals->curtime + 15.0;
			pGrenade->SetFuseLength( 5.0 );
			m_hGrenade = pGrenade;
			
			EmitSound( "Zombine.ReadyGrenade" );

			// Tell player allies nearby to regard me!
			CAI_BaseNPC **ppAIs = g_AI_Manager.AccessAIs();
			CAI_BaseNPC *pNPC;
			for ( int i = 0; i < g_AI_Manager.NumAIs(); i++ )
			{
				pNPC = ppAIs[i];

				if( pNPC->Classify() == CLASS_PLAYER_ALLY || pNPC->Classify() == CLASS_PLAYER_ALLY_VITAL && pNPC->FVisible(this) )
				{
					int priority;
					Disposition_t disposition;

					priority = pNPC->IRelationPriority(this);
					disposition = pNPC->IRelationType(this);

					pNPC->AddEntityRelationship( this, disposition, priority + 1 );
				}
			}

			m_iGrenadeCount--;
		}

		return;
	}

	if ( pEvent->event == AE_NPC_ATTACK_BROADCAST )
	{
		if ( HasGrenade() )
			return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

void CASW_ZombieGrenade::PrescheduleThink( void )
{
	GatherGrenadeConditions();

	if ( HasGrenade () )
	{
		// skip the danger sound for now
		//CSoundEnt::InsertSound ( SOUND_DANGER, GetAbsOrigin() + GetSmoothedVelocity() * 0.5f , 256, 0.1, this, SOUNDENT_CHANNEL_ZOMBINE_GRENADE );

		if( IsSprinting() && GetEnemy() && GetEnemy()->Classify() == CLASS_PLAYER_ALLY_VITAL && HasCondition( COND_SEE_ENEMY ) )
		{
			if( GetAbsOrigin().DistToSqr(GetEnemy()->GetAbsOrigin()) < Square( 144 ) )
			{
				StopSprint();
			}
		}
	}

	BaseClass::PrescheduleThink();
}

void CASW_ZombieGrenade::OnScheduleChange( void )
{
	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) && IsSprinting() == true )
	{
		m_flSuperFastAttackTime = gpGlobals->curtime + 1.0f;
	}

	BaseClass::OnScheduleChange();
}


int CASW_ZombieGrenade::SelectSchedule( void )
{
	if ( GetHealth() <= 0 )
		return BaseClass::SelectSchedule();

	if ( HasCondition( COND_ZOMBIE_GRENADE ) )
	{
		ClearCondition( COND_ZOMBIE_GRENADE );
		
		return SCHED_ZOMBIE_PULL_GRENADE;
	}

	return BaseClass::SelectSchedule();
}

void CASW_ZombieGrenade::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();

	SetCustomInterruptCondition( COND_ZOMBIE_GRENADE );
}

int CASW_ZombieGrenade::TranslateSchedule( int scheduleType )
{
	return BaseClass::TranslateSchedule( scheduleType );
}

void CASW_ZombieGrenade::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
		case TASK_WAIT_FOR_MOVEMENT_STEP:
		case TASK_WAIT_FOR_MOVEMENT:
		{
			BaseClass::RunTask( pTask );

			if ( IsOnFire() && IsSprinting() )
			{
				StopSprint();
			}

			//Only do this if I have an enemy
			if ( GetEnemy() )
			{
				if ( AllowedToSprint() == true )
				{
					Sprint( ( GetHealth() <= GetMaxHealth() * 0.5f ) );
					return;
				}

				if ( HasGrenade() )
				{
					if ( IsSprinting() )
					{
						GetNavigator()->SetMovementActivity( (Activity)ACT_ZOMBINE_GRENADE_RUN );
					}
					else
					{
						GetNavigator()->SetMovementActivity( (Activity)ACT_ZOMBINE_GRENADE_WALK );
					}

					return;
				}

				if ( GetNavigator()->GetMovementActivity() != ACT_WALK )
				{
					if ( IsSprinting() == false )
					{
						GetNavigator()->SetMovementActivity( ACT_WALK );
					}
				}
			}
			else
			{
				GetNavigator()->SetMovementActivity( ACT_WALK );
			}
		
			break;
		}
		default:
		{
			BaseClass::RunTask( pTask );
			break;
		}
	}
}


void CASW_ZombieGrenade::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );

	if ( HasGrenade() )
	{
		DropGrenade( vec3_origin );
	}
}

void CASW_ZombieGrenade::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr )
{
	BaseClass::TraceAttack( info, vecDir, ptr );

	//Only knock grenades off their hands if it's a marine doing the damage.
	CASW_Marine* pMarine = dynamic_cast<CASW_Marine*>(info.GetAttacker());
	if ( pMarine && ( info.GetDamageType() & ( DMG_BULLET | DMG_CLUB ) ) )
	{
		if ( ptr->hitgroup == HITGROUP_LEFTARM )
		{
			if ( HasGrenade() )
			{
				DropGrenade( info.GetDamageForce() );
				StopSprint();
			}
		}
	}
}

int CASW_ZombieGrenade::MeleeAttack1Conditions ( float flDot, float flDist )
{
	int iBase = BaseClass::MeleeAttack1Conditions( flDot, flDist );

	if( HasGrenade() )
	{
		//Adrian: stop spriting if we get close enough to melee and we have a grenade
		//this gives NPCs time to move away from you (before it was almost impossible cause of the high sprint speed)
		if ( iBase == COND_CAN_MELEE_ATTACK1 )
		{
			StopSprint();
		}
	}

	return iBase;
}

void CASW_ZombieGrenade::GatherGrenadeConditions( void )
{
	if ( m_iGrenadeCount <= 0 )
		return;

	if ( g_flZombieGrenadeTimes > gpGlobals->curtime )
		return;

	if ( m_flGrenadePullTime > gpGlobals->curtime )
		return;

	if ( m_flSuperFastAttackTime >= gpGlobals->curtime )
		return;
	
	if ( HasGrenade() )
		return;

	if ( GetEnemy() == NULL )
		return;

	if ( FVisible( GetEnemy() ) == false )
		return;

	if ( IsSprinting() )
		return;

	float flNearestMarine;
	CBaseEntity *pMarine = UTIL_ASW_NearestMarine(GetAbsOrigin(), flNearestMarine);
	if ( pMarine && pMarine->FVisible( this ) )
	{
		float flLengthToEnemy = flNearestMarine;

		if ( pMarine != GetEnemy() )
		{
			flLengthToEnemy = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin()).Length();
		}

		if ( flNearestMarine <= GRENADE_PULL_MAX_DISTANCE && flLengthToEnemy <= GRENADE_PULL_MAX_DISTANCE )
		{
			float flPullChance = 1.0f - ( flLengthToEnemy / GRENADE_PULL_MAX_DISTANCE );
			m_flGrenadePullTime = gpGlobals->curtime + 0.5f;

			if ( flPullChance >= random->RandomFloat( 0.0f, 1.0f ) )
			{
				g_flZombieGrenadeTimes = gpGlobals->curtime + 10.0f;
				SetCondition( COND_ZOMBIE_GRENADE );
			}
		}
	}
}

Activity CASW_ZombieGrenade::NPC_TranslateActivity( Activity baseAct )
{
	if ( baseAct == ACT_MELEE_ATTACK1 )
	{
		if ( m_flSuperFastAttackTime > gpGlobals->curtime || HasGrenade() )
		{
			return (Activity)ACT_MELEE_KICK;
		}
	}

	
	if ( baseAct == ACT_IDLE )
	{
		if ( HasGrenade() )
		{
			return (Activity)ACT_ZOMBINE_GRENADE_IDLE;
		}
	}


	return BaseClass::NPC_TranslateActivity( baseAct );
}

bool CASW_ZombieGrenade::AllowedToSprint( void )
{
	//If you're sprinting then there's no reason to sprint again.
	if ( IsSprinting() )
		return false;

	int iChance = SPRINT_CHANCE_VALUE;

	if ( HasGrenade() ) 
	{
		iChance *= 4;
	}

	//Below 25% health they'll always sprint
	if ( ( GetHealth() > GetMaxHealth() * 0.5f ) )
	{
		if ( IsStrategySlotRangeOccupied( SQUAD_SLOT_ZOMBIE_GRENADE_SPRINT1, SQUAD_SLOT_ZOMBIE_GRENADE_SPRINT2 ) == true )
			return false;
		
		if ( random->RandomInt( 0, 100 ) > iChance )
			return false;
		
		if ( m_flSprintRestTime > gpGlobals->curtime )
			return false;
	}

	float flLength = ( GetEnemy()->WorldSpaceCenter() - WorldSpaceCenter() ).Length();

	if ( flLength > MAX_SPRINT_DISTANCE )
		return false;

	return true;
}

void CASW_ZombieGrenade::StopSprint( void )
{
	GetNavigator()->SetMovementActivity( ACT_WALK );

	m_flSprintTime = gpGlobals->curtime;
	m_flSprintRestTime = m_flSprintTime + random->RandomFloat( 2.5f, 5.0f );
}

void CASW_ZombieGrenade::Sprint( bool bMadSprint )
{
	if ( IsSprinting() )
		return;

	OccupyStrategySlotRange( SQUAD_SLOT_ZOMBIE_GRENADE_SPRINT1, SQUAD_SLOT_ZOMBIE_GRENADE_SPRINT2 );
	GetNavigator()->SetMovementActivity( (Activity)ACT_ZOMBINE_GRENADE_RUN );

	float flSprintTime = random->RandomFloat( MIN_SPRINT_TIME, MAX_SPRINT_TIME );

	//If holding a grenade then sprint until it blows up.
	if ( HasGrenade() || bMadSprint == true )
	{
		flSprintTime = 9999;
	}

	m_flSprintTime = gpGlobals->curtime + flSprintTime;

	//Don't sprint for this long after I'm done with this sprint run.
	m_flSprintRestTime = m_flSprintTime + random->RandomFloat( 3.5f, 6.0f );

	EmitSound( "Zombine.Alert" );
}

void CASW_ZombieGrenade::DropGrenade( Vector vDir )
{
	CASW_Grenade_Cluster *pGrenage = dynamic_cast<CASW_Grenade_Cluster*>( m_hGrenade.Get() );

	if ( !pGrenage )
		 return;

	pGrenage->SetParent( NULL );
	pGrenage->SetOwnerEntity( NULL );
	pGrenage->Detonate();

	/*
	Vector vGunPos;
	QAngle angles;
	GetAttachment( "grenade_attachment", vGunPos, angles );

	IPhysicsObject *pPhysObj = m_hGrenade->VPhysicsGetObject();

	if ( pPhysObj == NULL )
	{
		pGrenage->SetMoveType( MOVETYPE_VPHYSICS );
		pGrenage->SetSolid( SOLID_VPHYSICS );
		pGrenage->SetCollisionGroup( COLLISION_GROUP_WEAPON );

		pGrenage->CreateVPhysics();
	}

	if ( pPhysObj )
	{
		pPhysObj->Wake();
		pPhysObj->SetPosition( vGunPos, angles, true );
		pPhysObj->ApplyForceCenter( vDir * 0.2f );

		pPhysObj->RecheckCollisionFilter();
	}
	*/

	m_hGrenade = NULL;
}

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( asw_zombie_grenade, CASW_ZombieGrenade )

	//Squad slots
	DECLARE_SQUADSLOT( SQUAD_SLOT_ZOMBIE_GRENADE_SPRINT1 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_ZOMBIE_GRENADE_SPRINT2 )

	DECLARE_CONDITION( COND_ZOMBIE_GRENADE )

	DECLARE_ACTIVITY( ACT_ZOMBINE_GRENADE_PULL )
	DECLARE_ACTIVITY( ACT_ZOMBINE_GRENADE_WALK )
	DECLARE_ACTIVITY( ACT_ZOMBINE_GRENADE_RUN )
	DECLARE_ACTIVITY( ACT_ZOMBINE_GRENADE_IDLE )
	DECLARE_ACTIVITY( ACT_ZOMBINE_ATTACK_FAST )
	DECLARE_ACTIVITY( ACT_ZOMBINE_GRENADE_FLINCH_BACK )
	DECLARE_ACTIVITY( ACT_ZOMBINE_GRENADE_FLINCH_FRONT )
	DECLARE_ACTIVITY( ACT_ZOMBINE_GRENADE_FLINCH_WEST)
	DECLARE_ACTIVITY( ACT_ZOMBINE_GRENADE_FLINCH_EAST )
	DECLARE_ACTIVITY ( ACT_MELEE_KICK )

	DECLARE_ANIMEVENT( AE_ZOMBINE_PULLPIN )


	DEFINE_SCHEDULE
	(
	SCHED_ZOMBIE_PULL_GRENADE,

	"	Tasks"
	"		TASK_PLAY_SEQUENCE					ACTIVITY:ACT_ZOMBINE_GRENADE_PULL"


	"	Interrupts"

	)

AI_END_CUSTOM_NPC()