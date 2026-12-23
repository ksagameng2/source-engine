//========= Copyright © 2009, 800 North LLC, All rights reserved. ============//
//
// Purpose: Pterosaurs.  Able to fly and walk (or run) while engaging an enemy.
//			When holding a grenade they will also attempt to dive on their enemy
//			in a suicide attack.
//
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "game.h"
#include "ai_basenpc.h"
#include "ai_schedule.h"
#include "ai_hull.h"
#include "ai_hint.h"
#include "ai_motor.h"
#include "ai_navigator.h"
#include "hl2_shareddefs.h"
#include "ai_route.h"
#include "npcevent.h"
#include "gib.h"
#include "ai_interactions.h"
#include "ndebugoverlay.h"
#include "soundent.h"
#include "vstdlib/random.h"
#include "engine/IEngineSound.h"
#include "movevars_shared.h"
#include "npc_crow.h"
#include "ai_moveprobe.h"
#include "explode.h"
#include "vehicle_base.h"
//#include "mortar_round.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define PTEROSAUR_TAKEOFF_SPEED		170
#define PTEROSAUR_AIRSPEED			440 // FIXME: should be about 440, but I need to add acceleration 
#define KAMIKAZE_RADIUS				200 //When the pterosaur is within this radius overhead it will kamikaze
#define PTEROSAUR_MAX_MELEE			70
#define PTEROSAUR_MIN_MELEE			30
#define PTEROSAUR_MELEE2_RANGE		50

#define PTEROSAUR_BLOOD_LEFT_HAND		0
#define PTEROSAUR_BLOOD_RIGHT_HAND		1
#define PTEROSAUR_BLOOD_CENTER			2
#define PTEROSAUR_BLOOD_BITE			3

#define GOAL_NONE		0
#define GOAL_ENEMY		1
#define GOAL_KAMIKAZE	2
#define GOAL_LANDING	3
#define GOAL_WANDER		4
#define GOAL_BOMB		5

#define TURN_LEFT		0
#define TURN_RIGHT		1

class CNPC_Pterosaur : public CNPC_Crow
{
	DECLARE_CLASS( CNPC_Pterosaur, CNPC_Crow );
	DECLARE_DATADESC();

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual void GatherEnemyConditions( CBaseEntity *pEnemy );
	virtual int SelectSchedule( void );
	virtual void StartTask( const Task_t *pTask );
	virtual void RunTask( const Task_t *pTask );
	virtual Vector GetEnemyOverheadVector( Vector vecRefPoint );
	virtual bool OverrideMove( float flInterval );
	virtual void KamikazeTouch( CBaseEntity *pOther );
	virtual bool FValidateHintType( CAI_Hint *pHint );
	virtual int MeleeAttack1Conditions( float flDot, float flDist );
	virtual int MeleeAttack2Conditions( float flDot, float flDist );
	virtual CBaseEntity *ClawAttack( float flDist, int iDamage, QAngle &qaViewPunch, Vector &vecVelocityPunch, int BloodOrigin  );
	virtual void HandleAnimEvent( animevent_t *pEvent );
	virtual void MovePterosaurHover( float flInterval );

	virtual void CNPC_Pterosaur::EquipBomb( void );
	virtual void CNPC_Pterosaur::DropBomb( void );

	virtual Class_T Classify( void );

	//virtual Vector GetValidLandingPoint( Vector vecEnemy );

protected:
	virtual void MoveCrowFly( float flInterval );
	virtual void DoExplosion( void );
	virtual void Explode( void );
	float		m_flEnteredCoverTime;
	bool		m_bEnteredCover;
	bool		m_bHasBomb;
	bool		m_bShouldGetBomb;

	bool HasBomb() { return m_bHasBomb; }
	bool ShouldGetBomb() { return m_bShouldGetBomb; }

private:
	float		m_flEnemyZDist;
	float		m_flStartKamikazeStall;
	float		m_flStartKamikazeDive;
	bool		m_bGoalIsBadGuy;
	float		m_flStartCircling;
	Vector		m_vecArrivalVector;
	int			m_nTurnDirection;
	float		m_flSoarDuration;

	int			m_nGoalType;

	CMortarRound* m_pBomb;

	Vector		m_vecLandingPoint;

	DEFINE_CUSTOM_AI;
};

enum
{
	SCHED_PTEROSAUR_CHASE_ENEMY_FLY_START = LAST_CROW_SCHEDULE,
	SCHED_PTEROSAUR_CHASE_ENEMY_FLY_IDLE,
	SCHED_PTEROSAUR_KAMIKAZE,
	SCHED_PTEROSAUR_FLY_WANDER,
	SCHED_PTEROSAUR_CIRCLE,
	SCHED_PTEROSAUR_CHASE_ENEMY_GROUND,
	SCHED_PTEROSAUR_LAND_NEAR_ENEMY,
	SCHED_PTEROSAUR_CHASE_ENEMY_FLY_DIRECT,
	SCHED_PTEROSAUR_MELEE_ATTACK1,
	SCHED_PTEROSAUR_RETRIEVE_BOMB,
	SCHED_PTEROSAUR_FALLING,
};

enum 
{
	TASK_PTEROSAUR_GET_FLYTO_PATH_ENEMY = LAST_CROW_TASK,
	TASK_PTEROSAUR_CHASE_ENEMY_FLY,
	TASK_PTEROSAUR_KAMIKAZE_STALL,
	TASK_PTEROSAUR_FIND_HINTNODE,
	TASK_PTEROSAUR_SETPATH_HINTNODE,
	TASK_PTEROSAUR_CIRCLE_HINTNODE,
	TASK_PTEROSAUR_FALL_TO_GROUND,
};

enum
{
	COND_PTEROSAUR_ENEMY_CHANGED_POSITION = LAST_CROW_CONDITION,
	COND_PTEROSAUR_ENEMY_IN_COVER,
	COND_PTEROSAUR_ENEMY_DEEP_IN_COVER,
	COND_PTEROSAUR_ENEMY_IN_THE_OPEN,
	COND_PTEROSAUR_ENEMY_UNDERNEATH,
	COND_PTEROSAUR_REACHED_FLY_TARGET,
	COND_PTEROSAUR_SHOULD_FLY,
};

//Custom activities
static int ACT_PTEROSAUR_DIVE;
static int ACT_PTEROSAUR_BOMB_GRAB;

//Custom Animation Events
static int AE_PTEROSAUR_ATTACK_LEFT;
static int AE_PTEROSAUR_ATTACK_RIGHT;
static int AE_PTEROSAUR_ATTACK_CENTER;
static int AE_PTEROSAUR_GRAB_BOMB;


LINK_ENTITY_TO_CLASS( npc_pterosaur, CNPC_Pterosaur );

BEGIN_DATADESC( CNPC_Pterosaur )

	DEFINE_FIELD( m_flGroundIdleMoveTime, FIELD_TIME ),
	DEFINE_FIELD( m_bOnJeep, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flEnemyDist, FIELD_FLOAT ),
	DEFINE_FIELD( m_nMorale, FIELD_INTEGER ),
	DEFINE_FIELD( m_bReachedMoveGoal, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flHopStartZ, FIELD_FLOAT ),
	DEFINE_FIELD( m_vDesiredTarget, FIELD_VECTOR ),
	DEFINE_FIELD( m_vCurrentTarget, FIELD_VECTOR ),
	DEFINE_FIELD( m_flSoarTime, FIELD_TIME ),
	DEFINE_FIELD( m_bSoar, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bPlayedLoopingSound, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iBirdType, FIELD_INTEGER ),
	DEFINE_FIELD( m_vLastStoredOrigin, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_flLastStuckCheck, FIELD_TIME ),
	DEFINE_FIELD( m_flDangerSoundTime, FIELD_TIME ),
	DEFINE_FIELD( m_flEnemyZDist, FIELD_FLOAT ),
	DEFINE_FIELD( m_flStartKamikazeStall, FIELD_FLOAT ),
	DEFINE_FIELD( m_bGoalIsBadGuy, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flStartCircling, FIELD_FLOAT ),
	DEFINE_FIELD( m_nTurnDirection, FIELD_INTEGER ),
	DEFINE_FIELD( m_bEnteredCover, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_vecLandingPoint, FIELD_VECTOR ),
	DEFINE_KEYFIELD( m_bHasBomb, FIELD_BOOLEAN, "bomb" ),
	DEFINE_KEYFIELD( m_bShouldGetBomb, FIELD_BOOLEAN, "shouldgetbomb" ),

	// Inputs
	DEFINE_INPUTFUNC( FIELD_STRING, "FlyAway", InputFlyAway ),

END_DATADESC()

void CNPC_Pterosaur::Spawn( void )
{
	SetModelName( AllocPooledString("models/Dinosaurs/eudimorphodon.mdl") );
	BaseClass::Spawn();

	SetHullType( HULL_MEDIUM );
	//SetCollisionGroup( COLLISION_GROUP_NPC );

	m_iBirdType = BIRDTYPE_PTEROSAUR;

	m_nAirSpeed = PTEROSAUR_AIRSPEED;
	m_nTakeoffSpeed = PTEROSAUR_TAKEOFF_SPEED;

	m_iHealth = 20;  //TODO:  Add a skill ConVar for this
	m_flEnemyZDist = 0.0f;
	m_bEnteredCover = false;
	m_flEnteredCoverTime = 0.0f;
	m_bGoalIsBadGuy = false;

	CapabilitiesAdd( bits_CAP_INNATE_MELEE_ATTACK1 | 
					bits_CAP_INNATE_MELEE_ATTACK2 |
					bits_CAP_SQUAD | 
					bits_CAP_TURN_HEAD );
	m_nGoalType = GOAL_NONE;

	//if ( m_bHasBomb == true ) EquipBomb();
	//m_bHasBomb = true;
}

void CNPC_Pterosaur::Precache( void )
{
	PrecacheModel( "models/Dinosaurs/eudimorphodon.mdl");
	//PrecacheModel( "models/props_german/mortarround.mdl" );

	//Crow
	PrecacheScriptSound( "NPC_Crow.Hop" );
	PrecacheScriptSound( "NPC_Crow.Squawk" );
	PrecacheScriptSound( "NPC_Crow.Gib" );
	PrecacheScriptSound( "NPC_Crow.Idle" );
	PrecacheScriptSound( "NPC_Crow.Alert" );
	PrecacheScriptSound( "NPC_Crow.Die" );
	PrecacheScriptSound( "NPC_Crow.Pain" );
	PrecacheScriptSound( "NPC_Crow.Flap" );

	//Seagull
	PrecacheScriptSound( "NPC_Seagull.Pain" );
	PrecacheScriptSound( "NPC_Seagull.Idle" );

	//Pigeon
	PrecacheScriptSound( "NPC_Pigeon.Idle");

	//TODO:  Precache model sounds, gib models, etc.
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CNPC_Pterosaur::FValidateHintType( CAI_Hint *pHint )
{
	if ( (pHint->HintType() == HINT_PTEROSAUR_WANDER_POINT) ||
			(pHint->HintType() == HINT_CROW_FLYTO_POINT) ||
			(pHint->HintType() == HINT_PTEROSAUR_BOMB_PICKUP) ) return true;
	else return false;
}

//-----------------------------------------------------------------------------
// Purpose: Gathers relevant information about the enemy needed later on.
//-----------------------------------------------------------------------------
void CNPC_Pterosaur::GatherEnemyConditions( CBaseEntity *pEnemy )
{
	BaseClass::GatherEnemyConditions( pEnemy );

	//Never do these for the Pterosaur
	ClearCondition( COND_CROW_ENEMY_TOO_CLOSE );
	ClearCondition( COND_CROW_ENEMY_WAY_TOO_CLOSE );
	m_flEnemyDist = (GetLocalOrigin() - pEnemy->GetLocalOrigin()).Length();

	//Z dist is negative when the enemy is above us, positive when the enemy is below us
	m_flEnemyZDist = GetLocalOrigin().z - pEnemy->GetLocalOrigin().z;
	if ( m_flEnemyZDist > 200 )
	{
		Vector vecMeToEnemy = GetAbsOrigin() - pEnemy->GetLocalOrigin();
		VectorNormalize( vecMeToEnemy );
		Vector vecMeRight, vecMeDown, vecMeForward;
		AngleVectors( GetAbsAngles(), &vecMeForward, &vecMeRight, &vecMeDown );
		//vecMeDown.z *= -1; //Reverse the direction so this vector points down, since we're above our target.

		float flDot = DotProduct(vecMeToEnemy, vecMeDown);
		if ( flDot > 0.7 ) //If enemy is off my Down vector by less than 45 degrees
		{
			SetCondition( COND_PTEROSAUR_ENEMY_UNDERNEATH );
		}
	}

	if ( GetSchedule( SCHED_PTEROSAUR_CHASE_ENEMY_GROUND ) )
	{
		float distance = ( GetAbsOrigin() - GetEnemy()->GetAbsOrigin() ).Length();
		if ( distance > 512 ) SetCondition( COND_PTEROSAUR_SHOULD_FLY );
	}

	trace_t tr;
	Vector vecStart, vecEnd;

	vecStart = pEnemy->GetAbsOrigin();
	vecEnd = pEnemy->GetAbsOrigin();
	vecEnd.z += 200; //End of the trace will be 200 units above enemy.

	UTIL_TraceHull( vecStart, vecEnd, (-13, -13, 0), (13, 13, 72), MASK_SOLID, pEnemy, COLLISION_GROUP_NONE, &tr );
	//NDebugOverlay::Box( m_vecLandingPoint, (-13, -13, 0), (13, 13, 72), 0, 255, 0, 100, 1.0 );
	
	if ( tr.fraction == 1.0 )
	{
		m_bEnteredCover = false;
		m_flEnteredCoverTime = 0.0f;
		m_vecLandingPoint = GetEnemy()->GetAbsOrigin();
		SetCondition( COND_PTEROSAUR_ENEMY_IN_THE_OPEN );
	}
	else
	{
		//if ( m_bEnteredCover == false )
		//{
			//if ( m_flEnteredCoverTime == 0.0f ) m_flEnteredCoverTime += (gpGlobals->curtime + 1.0f);
			//else if ( m_flEnteredCoverTime <= gpGlobals->curtime )
			//{
				SetCondition( COND_PTEROSAUR_ENEMY_IN_COVER );
				m_flEnteredCoverTime = gpGlobals->curtime;
				m_bEnteredCover = true;
			//}
		//}
		//else
		//{
			//Msg("Enemy in cover.\n");
			//SetCondition( COND_PTEROSAUR_ENEMY_IN_COVER );
		//}
	}
}

//-------------------------------------------------------------------------
//  Purpose:  Tests to see if we can claw an enemy on the ground.
//-------------------------------------------------------------------------
int CNPC_Pterosaur::MeleeAttack1Conditions( float flDot, float flDist )
{
	if ( GetEnemy() == NULL )
	{
		return( COND_NONE ); //Don't melee attack if I don't have an enemy
	}

	if ( IsFlying() )
	{
		return( COND_NONE );
	}

	if ( gpGlobals->curtime < m_flNextAttack )
	{
		return( COND_NONE );  //Don't melee attack if it's too soon to do so
	}

	float flZDist;
	flZDist = fabs( GetEnemy()->GetLocalOrigin().z - GetLocalOrigin().z );
	if( flZDist > 40 )
	{
		return COND_TOO_FAR_TO_ATTACK;
	}

	if( flDist > PTEROSAUR_MAX_MELEE )
	{
		return COND_TOO_FAR_TO_ATTACK;
	}

	//if( flDist < PTEROSAUR_MIN_MELEE )
	//{
		//return COND_NONE;
	//}

	return COND_CAN_MELEE_ATTACK1;
}

//-------------------------------------------------------------------------
//  Purpose:  Tests to see if we can hover and attack the enemy.
//-------------------------------------------------------------------------
int CNPC_Pterosaur::MeleeAttack2Conditions( float flDot, float flDist )
{
	if ( GetEnemy() == NULL )
	{
		return( COND_NONE ); //Don't melee attack if I don't have an enemy
	}

	if ( !IsFlying() )
	{
		return( COND_NONE );  //We only do our Melee_Attack2 when we're flying
	}

	if ( gpGlobals->curtime < m_flNextAttack )
	{
		return( COND_NONE );  //Don't melee attack if it's too soon to do so
	}

	float flZDist;
	flZDist = fabs( GetEnemy()->GetLocalOrigin().z - GetLocalOrigin().z );
	if( flZDist > 72 )
	{
		return COND_TOO_FAR_TO_ATTACK;
	}

	if( flDist > PTEROSAUR_MAX_MELEE )
	{
		return COND_TOO_FAR_TO_ATTACK;
	}

	//if( flDist < PTEROSAUR_MIN_MELEE )
	//{
		//return COND_NONE;
	//}

	return COND_CAN_MELEE_ATTACK2;
}

//---------------------------------------------------------
//---------------------------------------------------------
void CNPC_Pterosaur::KamikazeTouch( CBaseEntity *pOther )
{
	if ( !pOther->IsSolid() )
	{
		// Touching a trigger or something.
		return;
	}
	
	Explode();

	SetTouch( NULL );
}

//-----------------------------------------------------------------------------
// The actual explosion 
//-----------------------------------------------------------------------------
void CNPC_Pterosaur::DoExplosion( void )
{
	// Explode
	ExplosionCreate( GetAbsOrigin(), GetAbsAngles(), GetOwnerEntity(), 200, 200, 
		SF_ENVEXPLOSION_NOSPARKS | SF_ENVEXPLOSION_NODLIGHTS | SF_ENVEXPLOSION_NOSMOKE, 0.0f, this);
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_Pterosaur::Explode( void )
{
	// Don't explode against the skybox. Just pretend that 
	// the missile flies off into the distance.
	Vector forward;

	GetVectors( &forward, NULL, NULL );

	trace_t tr;
	UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + forward * 16, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

	//m_takedamage = DAMAGE_NO;
	//SetSolid( SOLID_NONE );
	if( tr.fraction == 1.0 || !(tr.surface.flags & SURF_SKY) )
	{
		DoExplosion();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Gives a bomb to the pterosaur
//-----------------------------------------------------------------------------
void CNPC_Pterosaur::EquipBomb( void )
{
	Vector bomb;
	GetAttachment( "bomb_attach", bomb );
	Msg("Equipping bomb!\n");

	m_pBomb = (CMortarRound *)CreateEntityByName("mortar_round");
	//m_pBomb->FollowEntity( this );
}

//-----------------------------------------------------------------------------
// Purpose: Drop the bomb.
//-----------------------------------------------------------------------------
void CNPC_Pterosaur::DropBomb( void )
{
	m_pBomb->FollowEntity( NULL );
}

//-----------------------------------------------------------------------------
// Purpose: Calls appropriate methods after an animation event is triggered.
//
//
// Output : Integer that refers to the selected schedule
//-----------------------------------------------------------------------------
void CNPC_Pterosaur::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->event == AE_PTEROSAUR_GRAB_BOMB )
	{
		Msg("Triggered bomb grab.\n");
		EquipBomb();
		return;
	}

	if ( pEvent->event == AE_PTEROSAUR_ATTACK_RIGHT )
	{
		Vector right;
		AngleVectors( GetLocalAngles(), NULL, &right, NULL );
		right = right * -50;

		ClawAttack( PTEROSAUR_MAX_MELEE, 5, QAngle( -3, -5, -3 ), right, PTEROSAUR_BLOOD_RIGHT_HAND );
		return;
	}

	if ( pEvent->event == AE_PTEROSAUR_ATTACK_LEFT )
	{
		Vector right;
		AngleVectors( GetLocalAngles(), NULL, &right, NULL );
		right = right * 50;
		ClawAttack( PTEROSAUR_MAX_MELEE, 5, QAngle( -3, 5, -3 ), right, PTEROSAUR_BLOOD_LEFT_HAND );
		return;
	}

	if ( pEvent->event == AE_PTEROSAUR_ATTACK_CENTER )
	{
		Vector right;
		AngleVectors( GetLocalAngles(), NULL, &right, NULL );
		right = right * 50;
		ClawAttack( PTEROSAUR_MAX_MELEE, 5, QAngle( -3, 5, -3 ), right, PTEROSAUR_BLOOD_CENTER );
		return;
	}

	/*if ( pEvent->event == AE_RAPTOR_STEP_LEFT )
	{
		FootstepSound( false );
		return;
	}

	if ( pEvent->event == AE_RAPTOR_STEP_RIGHT )
	{
		FootstepSound( true );
		return;
	}*/

	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
// Purpose: Look in front and see if the claw hit anything.
//
// Input  :	flDist				distance to trace		
//			iDamage				damage to do if attack hits
//			vecViewPunch		camera punch (if attack hits player)
//			vecVelocityPunch	velocity punch (if attack hits player)
//
// Output : The entity hit by claws. NULL if nothing.
//-----------------------------------------------------------------------------
CBaseEntity *CNPC_Pterosaur::ClawAttack( float flDist, int iDamage, QAngle &qaViewPunch, Vector &vecVelocityPunch, int BloodOrigin  )
{
	// Added test because claw attack anim sometimes used when for cases other than melee
	int iDriverInitialHealth = -1;
	CBaseEntity *pDriver = NULL;
	if ( GetEnemy() )
	{
		trace_t	tr;
		AI_TraceHull( WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), -Vector(8,8,8), Vector(8,8,8), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );

		if ( tr.fraction < 1.0f )
			return NULL;

		// CheckTraceHullAttack() can damage player in vehicle as side effect of melee attack damaging physics objects, which the car forwards to the player
		// need to detect this to get correct damage effects
		CBaseCombatCharacter *pCCEnemy = ( GetEnemy() != NULL ) ? GetEnemy()->MyCombatCharacterPointer() : NULL;
		CBaseEntity *pVehicleEntity;
		if ( pCCEnemy != NULL && ( pVehicleEntity = pCCEnemy->GetVehicleEntity() ) != NULL )
		{
			if ( pVehicleEntity->GetServerVehicle() && dynamic_cast<CPropVehicleDriveable *>(pVehicleEntity) )
			{
				pDriver = static_cast<CPropVehicleDriveable *>(pVehicleEntity)->GetDriver();
				if ( pDriver && pDriver->IsPlayer() )
				{
					iDriverInitialHealth = pDriver->GetHealth();
				}
				else
				{
					pDriver = NULL;
				}
			}
		}
	}

	//
	// Trace out a cubic section of our hull and see what we hit.
	//
	Vector vecMins = GetHullMins();
	Vector vecMaxs = GetHullMaxs();
	vecMins.z = vecMins.x;
	vecMaxs.z = vecMaxs.x;

	CBaseEntity *pHurt = NULL;
	if ( GetEnemy() && GetEnemy()->Classify() == CLASS_BULLSEYE )
	{ 
		// We always hit bullseyes we're targeting
		pHurt = GetEnemy();
		CTakeDamageInfo info( this, this, vec3_origin, GetAbsOrigin(), iDamage, DMG_SLASH );
		pHurt->TakeDamage( info );
	}
	else 
	{
		// Try to hit them with a trace
		pHurt = CheckTraceHullAttack( flDist, vecMins, vecMaxs, iDamage, DMG_SLASH );
	}

	if ( pDriver && iDriverInitialHealth != pDriver->GetHealth() )
	{
		pHurt = pDriver;
	}

	if ( pHurt )
	{
		//AttackHitSound();

		CBasePlayer *pPlayer = ToBasePlayer( pHurt );

		if ( pPlayer != NULL && !(pPlayer->GetFlags() & FL_GODMODE ) )
		{
			pPlayer->ViewPunch( qaViewPunch );
			
			pPlayer->VelocityPunch( vecVelocityPunch );
		}
		else if( !pPlayer && UTIL_ShouldShowBlood(pHurt->BloodColor()) )
		{
			// Hit an NPC. Bleed them!
			Vector vecBloodPos;

			switch( BloodOrigin )
			{
			case PTEROSAUR_BLOOD_LEFT_HAND:
				if( GetAttachment( "blood_left", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), min( iDamage, 30 ) );
				break;

			case PTEROSAUR_BLOOD_RIGHT_HAND:
				if( GetAttachment( "blood_right", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), min( iDamage, 30 ) );
				break;

			case PTEROSAUR_BLOOD_CENTER:
				if( GetAttachment( "blood_left", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), min( iDamage, 30 ) );

				if( GetAttachment( "blood_right", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), min( iDamage, 30 ) );
				break;
			}
		}
	}
	else 
	{
		//AttackMissSound();
	}

	/*if ( pHurt == m_hPhysicsEnt && IsCurSchedule(SCHED_ZOMBIE_ATTACKITEM) )
	{
		m_hPhysicsEnt = NULL;
		m_flNextSwat = gpGlobals->curtime + random->RandomFloat( 2, 4 );
	}*/

	return pHurt;
}

//-----------------------------------------------------------------------------
// Purpose: Handles all flight movement because we don't ever build paths when
//			when we are flying.
// Input  : flInterval - Seconds to simulate.
//-----------------------------------------------------------------------------
bool CNPC_Pterosaur::OverrideMove( float flInterval )
{
	if ( GetNavigator()->GetPath()->CurWaypointNavType() == NAV_FLY && GetNavigator()->GetNavType() != NAV_FLY )
	{
		SetNavType( NAV_FLY );
	}

	if ( IsFlying() )
	{
		//Msg("///////\nStarting a new iteration through OverrideMove.\n");
		if ( GetNavigator()->GetPath()->GetCurWaypoint() )
		{
			if ( m_flLastStuckCheck <= gpGlobals->curtime )
			{
				if ( m_vLastStoredOrigin == GetAbsOrigin() )
				{
					if ( GetAbsVelocity() == vec3_origin )
					{
						float flDamage = m_iHealth;
						
						CTakeDamageInfo	dmgInfo( this, this, flDamage, DMG_GENERIC );
						GuessDamageForce( &dmgInfo, vec3_origin - Vector( 0, 0, 0.1 ), GetAbsOrigin() );
						TakeDamage( dmgInfo );

						return false;
					}
					else
					{
						m_vLastStoredOrigin = GetAbsOrigin();
					}
				}
				else
				{
					m_vLastStoredOrigin = GetAbsOrigin();
				}
				
				m_flLastStuckCheck = gpGlobals->curtime + 1.0f;
			}

			if ( m_bReachedMoveGoal )
			{
				//Msg("I've reached my move goal and am about to SetIdealActivity to LAND in OverrideMove.\n");
				if ( m_nGoalType != GOAL_BOMB )
				{
					SetIdealActivity( (Activity)ACT_CROW_LAND );
					SetFlyingState( FlyState_Landing );
				}
				TaskMovementComplete();
			}
			else
			{
				//if ( HasCondition( COND_CAN_MELEE_ATTACK2 ) ) 
				//{
					//SetIdealActivity( (Activity) ACT_MELEE_ATTACK2 );
					//MovePterosaurHover( flInterval );
				//}
				//else 
				//{
					//SetIdealActivity( ACT_FLY );
					MoveCrowFly( flInterval );
				//}
			}

		}
		else if ( !GetTask() || GetTask()->iTask == TASK_WAIT_FOR_MOVEMENT )
		{
			//Msg("Defaulting in Override move.\n");
			SetSchedule( SCHED_CROW_IDLE_FLY );
			SetFlyingState( FlyState_Flying );
			SetIdealActivity ( ACT_FLY );
		}
		//Msg("Finished iteration through OverrideMove.\n////////\n");
		return true;
	}
	
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Handles all flight movement when Pterosaur is hovering.
// Input  : flInterval - Seconds to simulate.
//-----------------------------------------------------------------------------
void CNPC_Pterosaur::MovePterosaurHover( float flInterval )
{
	if ( GetEnemy() )
	{
		Msg("Pterosaur should be hovering.\n");
		Vector	vEyePos = GetEnemy()->EyePosition();

		QAngle vAngles = GetEnemy()->GetAbsAngles();
		Vector vecEnemyDir, vecMoveGoal;
		AngleVectors( vAngles, &vecEnemyDir );

		vecEnemyDir.z = 0;
		vecEnemyDir *= PTEROSAUR_MELEE2_RANGE;

		vecMoveGoal = GetAbsOrigin() - (vEyePos + vecEnemyDir);
		
		NDebugOverlay::Cross3D( vecMoveGoal, -Vector(8,8,8), Vector(8,8,8), 255, 255, 255, true, 0.1f );
		NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + (vecMoveGoal * (m_nAirSpeed * 0.25)), 255, 255, 0, true, 0.1f );
		
		VectorNormalize( vecMoveGoal );
		SetAbsVelocity( vecMoveGoal * (m_nAirSpeed * 0.25) ); 

		//Face the enemy
		Vector vecEnemy, vecMe, vecFacingDir;
		vecEnemy = GetEnemy()->GetAbsOrigin();
		vecMe = GetAbsOrigin();
		vecMe.z = 0;
		vecEnemy.z = 0;
		vecFacingDir = vecMe - vecEnemy;
		VectorNormalize( vecFacingDir );
		GetMotor()->SetIdealYawToTarget( vecEnemyDir );
	}
	else
	{
		SetFlyingState( FlyState_Falling );
	}
}
	


//-----------------------------------------------------------------------------
// Purpose: Handles all flight movement.
// Input  : flInterval - Seconds to simulate.
//-----------------------------------------------------------------------------
void CNPC_Pterosaur::MoveCrowFly( float flInterval )
{
	//
	// Bound interval so we don't get ludicrous motion when debugging
	// or when framerate drops catastrophically.  
	//
	bool bGoalIsLandingPoint = false;
	if (flInterval > 1.0)
	{
		flInterval = 1.0;
	}

	m_flDangerSoundTime = gpGlobals->curtime + 5.0f;

	//
	// Determine the goal of our movement.
	//
	Vector vecMoveGoal = GetAbsOrigin();
	if ( GetEnemy() != NULL )
	{
		if ( m_bGoalIsBadGuy )
		{
			//Msg("I'm in the GoalIsBadGuy section of MoveCrowFly.\n");
			//If we're chasing a bad guy we should regularly update the goal
			//Also, we should have some awareness of where the enemy is, so we can
			//adjust our tack accordingly.

			if ( !m_bEnteredCover )
			{
				if ( HasBomb() )
				{
					m_nGoalType = GOAL_KAMIKAZE;
					//Msg("Setting movement goal for Enemy Overhead.\n");
					GetNavigator()->SetGoal( GetEnemyOverheadVector( GetEnemy()->GetAbsOrigin() ) );
				}
				else
				{
					if ( GetActivity() != ACT_MELEE_ATTACK2 )//Don't update the goal if we're already melee attacking
					{
						m_nGoalType = GOAL_ENEMY;
						//Msg("Heading directly for the player so I can Melee attack2 him.\n");
						Vector eyes = GetEnemy()->GetAbsOrigin();
						eyes.z += 35;
						//GetNavigator()->SetGoal( m_vecLandingPoint );
						GetNavigator()->SetGoal( eyes );
					}
				}	
			}
			else
			{
				//How "in-cover" is our enemy, really?
				//We'll adjust our movement goals according to this
				trace_t tr;
				Vector vecStart, vecEnd;

				vecStart = GetEnemy()->GetAbsOrigin();
				vecEnd = GetEnemy()->GetAbsOrigin();
				vecEnd.z += 200; //End of the trace will be 200 units above enemy.

				UTIL_TraceLine( vecStart, vecEnd, MASK_SOLID, GetEnemy(), COLLISION_GROUP_NONE, &tr );

				if ( tr.fraction == 1.0 )
				{
					if ( HasBomb() )
					{
						m_nGoalType = GOAL_KAMIKAZE;
						//Msg("Heading DIRECTLY for enemy to kamikaze.\n");
						Vector eyes = GetEnemy()->GetAbsOrigin();
						eyes.z += 45;
						GetNavigator()->SetGoal( eyes );
					}
					else
					{
						m_nGoalType = GOAL_ENEMY;
						//Msg("Heading DIRECTLY for enemy.\n");
						if ( GetActivity() != ACT_MELEE_ATTACK2 )//Don't update the goal if we're already melee attacking
						{
							Vector eyes = GetEnemy()->GetAbsOrigin();
							eyes.z += 35;
							GetNavigator()->SetGoal( eyes );
						}
					}
				}
				else
				{
					if ( HasBomb() )
					{
						m_nGoalType = GOAL_KAMIKAZE;
						//Msg("Heading for a Kamikaze over the landing spot.\n");
						GetNavigator()->SetGoal( GetEnemyOverheadVector( m_vecLandingPoint ) );
						//bGoalIsLandingPoint = true;
					}
					else
					{
						if ( GetActivity() != ACT_CROW_LAND ) //Don't update the goal if we're already landing.
						{
							m_nGoalType = GOAL_LANDING;
							//Msg("Heading for a spot to land.\n");
							GetNavigator()->SetGoal( m_vecLandingPoint );
							bGoalIsLandingPoint = true;
						}
					}
				}
			}
		}
	}

	if ( GetNavigator()->IsGoalActive() )
	{
		vecMoveGoal = GetNavigator()->GetCurWaypointPos();
		//Msg("Set my intermediate goal (vecMoveGoal) to the CurrentWayPointPos.\n");
		//Msg("vecMoveGoal is %f\n%f\n%f\n", vecMoveGoal.x, vecMoveGoal.y, vecMoveGoal.z);
		//Msg("Enemy is at %f\n%f\n%f\n", GetEnemy()->GetAbsOrigin().x, GetEnemy()->GetAbsOrigin().y, GetEnemy()->GetAbsOrigin().z); 
		if ( GetNavigator()->CurWaypointIsGoal() == false  )
		{
			//Msg("My current waypoint isn't the Goal so I'm building a path.\n");
  			AI_ProgressFlyPathParams_t params( MASK_NPCSOLID );
			params.bTrySimplify = false;

			GetNavigator()->ProgressFlyPath( params ); // ignore result, crow handles completion directly

			// Fly towards the hint.
			if ( GetNavigator()->GetPath()->GetCurWaypoint() )
			{
				vecMoveGoal = GetNavigator()->GetCurWaypointPos(); 
			}
		}
	}
	else
	{
		// No movement goal.
		//Msg("I don't have a movement goal.\n");
		vecMoveGoal = GetAbsOrigin();
		SetAbsVelocity( vec3_origin );
		return;
	}

	Vector vecMoveDir = ( vecMoveGoal - GetAbsOrigin() );
	Vector vForward, vecDesiredMoveDir;
	AngleVectors( GetAbsAngles(), &vForward );
	vecDesiredMoveDir = vecMoveDir;
	VectorNormalize( vecDesiredMoveDir );
	
	//
	// Fly towards the movement goal.
	//
	float flDistance = ( vecMoveGoal - GetAbsOrigin() ).Length();

	/*if ( vecMoveGoal != m_vDesiredTarget )
	{
		m_vDesiredTarget = vecMoveGoal;
	}
	else
	{
		m_vCurrentTarget = ( m_vDesiredTarget - GetAbsOrigin() );
		VectorNormalize( m_vCurrentTarget );
	}*/

	//vForward = vecMoveDir;
	float flLerpMod = 0.25f;

	if ( flDistance <= 440.0f )
	{
		flLerpMod = 1.0f - ( flDistance / 440.0f );
	}


	VectorLerp( vForward, vecDesiredMoveDir, flLerpMod, vForward );

	

	float LookAhead = 0.0f; //Value used to calculate how far to lookahead when determining if I reached a goal
	int nAirSpeed = m_nAirSpeed;
	
	//This is where we'll determine what animation activity we should be using.
	//In most cases it will be ACT_FLY but we might change it based on our proximity
	//to certain goals in order to simulate an "approach."

	//Based on the activity we might make adjustments to our air speed.  For this we'll,
	//we'll use a variable derived from our normal air speed most of the time and altered
	//in case we're using a different Activity.

	//Also, based on the GoalType we should use different LookAhead values to trigger when we've "reached" our goal
	switch ( m_nGoalType )
	{
	case GOAL_KAMIKAZE:
		{
			LookAhead = 300.0f;
			SetIdealActivity( ACT_FLY );
			break;
		}
	case GOAL_ENEMY:
		{
			if ( GetNavigator()->CurWaypointIsGoal() )
			{
				if ( flDistance < PTEROSAUR_MELEE2_RANGE * 2 ) //When we're less than 300 units away from the bomb point, do GRAB animation
				{
					nAirSpeed = m_nAirSpeed * 0.2; //Drastically cut our speed
					SetIdealActivity( (Activity)ACT_MELEE_ATTACK2 );
				}
				else SetIdealActivity( (Activity)ACT_FLY );
			}
			else SetIdealActivity( (Activity)ACT_FLY );

			//We want to do just a bit more logic when we're melee attacking to see if we should
			//resume flying toward our enemy or if we should just complete the move, drop to the ground
			//and pursue the enemy on foot.
			LookAhead = 20.0f; //Default, only changed if we're going to resume fly-chasing enemy
			if ( GetActivity() == ACT_MELEE_ATTACK2 )
			{
				if ( IsActivityFinished() )
				{
					//Make our decision when the activity is finished
					if ( GetEnemy() ) //Make sure we have an enemy
					{
						float dist = ( GetAbsOrigin() - GetEnemy()->GetAbsOrigin() ).Length();
						if ( dist > 300 )
						{
							//Msg("Setting activity back to fly.\n");
							SetIdealActivity( ACT_FLY );
							nAirSpeed = m_nAirSpeed;
							LookAhead = -1; //Set this to negative so we definitely don't trip the end of movement logic, no matter what
						}
						else
						{
							LookAhead = 20.0f;
						}
					}
				}
			}
			break;
		}
	case GOAL_LANDING:
		{
			if ( GetNavigator()->CurWaypointIsGoal() )
			{
				if ( flDistance < 250 ) //When we're less than 300 units away from the bomb point, do GRAB animation
				{
					nAirSpeed = m_nAirSpeed / 2; //Cut our airspeed in half when we're doing this animation
					SetIdealActivity( (Activity)ACT_CROW_LAND );
				}
				else SetIdealActivity( (Activity)ACT_FLY );
			}
			else SetIdealActivity( (Activity)ACT_FLY );
			LookAhead = 50.0f;
			break;
		}
	case GOAL_BOMB:
		{
			if ( GetNavigator()->CurWaypointIsGoal() )
			{
				if ( flDistance < 300 ) //When we're less than 300 units away from the bomb point, do GRAB animation
				{
					nAirSpeed = m_nAirSpeed / 2; //Cut our airspeed in half when we're doing this animation
					SetIdealActivity( (Activity)ACT_PTEROSAUR_BOMB_GRAB );
				}
				else SetIdealActivity( (Activity)ACT_FLY );
			}
			else SetIdealActivity( (Activity)ACT_FLY );
			LookAhead = 130.0f;
			break;
		}
	default:
		{
			SetIdealActivity( ACT_FLY );
			LookAhead = 100.0f;
		}
	}

	if ( flDistance < LookAhead )  //was m_nAirSpeed * flInterval
	{
		if ( GetNavigator()->IsGoalActive() )
		{
			if ( GetNavigator()->CurWaypointIsGoal() )
			{
				switch ( m_nGoalType )
				{
				case GOAL_ENEMY:
					{
						if ( HasBomb() )
						{
							m_bReachedMoveGoal = true;
							SetCondition( COND_PTEROSAUR_REACHED_FLY_TARGET );
						}
						else
						{
							m_bReachedMoveGoal = true;
							SetIdealActivity( (Activity)ACT_CROW_LAND );
							//SetCondition( COND_CAN_MELEE_ATTACK2 );
						}
						break;
					}
				case GOAL_KAMIKAZE:
					{
						m_bReachedMoveGoal = true;
						SetCondition( COND_PTEROSAUR_REACHED_FLY_TARGET );
						break;
					}
				case GOAL_LANDING:
					{
						m_bReachedMoveGoal = true;
						SetIdealActivity( (Activity)ACT_CROW_LAND );
						break;
					}
				case GOAL_BOMB:
					{
						//Msg("I'm going to pick up a bomb!\n");
						ClearHintNode();
						m_bReachedMoveGoal = true;
						m_bHasBomb = true;
						break;
					}
				default:
					m_bReachedMoveGoal = true;
				}

			}
			else
			{
				//Msg("I've reached a waypoint and will now advance my path to the next waypoint or goal.\n");
				GetNavigator()->AdvancePath();
			}
		}
		else
		{
			//Msg("I don't have a goal for some reason so I'm now setting m_bReachedMoveGoal to true.\n");
			m_bReachedMoveGoal = true; 
		}
	}

	/*if ( GetHintNode() )
	{
		Msg("I've found a hint node.\n");
		AIMoveTrace_t moveTrace;
		GetMoveProbe()->MoveLimit( NAV_FLY, GetAbsOrigin(), GetNavigator()->GetCurWaypointPos(), MASK_NPCSOLID, GetNavTargetEntity(), &moveTrace );

		//See if it succeeded
		if ( IsMoveBlocked( moveTrace.fStatus ) )
		{
			Vector vNodePos = vecMoveGoal;
			GetHintNode()->GetPosition(this, &vNodePos);
			Msg("My path is not blocked to the hint node so I'm going to create a path.\n");
			GetNavigator()->SetGoal( vNodePos );
		}
	}*/

	//
	// Look to see if we are going to hit anything.
	//
	VectorNormalize( vForward );
	Vector vecDeflect;
	if ( Probe( vForward, nAirSpeed * flInterval, vecDeflect ) )
	{
		//Msg("Something's in my way, I'm going to deflect parallel to it.\n");
		vForward = vecDeflect;
		VectorNormalize( vForward );
	}

	SetAbsVelocity( vForward * nAirSpeed );

	if ( GetAbsVelocity().Length() > 0 && GetNavigator()->CurWaypointIsGoal() && flDistance < nAirSpeed )
	{
		if ( bGoalIsLandingPoint ) 
		{
			//Msg("Goal is a landing point, setting activity to Land.\n");
			SetIdealActivity( (Activity)ACT_CROW_LAND ); 
		}
	}

	//Bank and set angles.
	Vector vRight;
	QAngle vRollAngle;
	
	VectorAngles( vForward, vRollAngle );
	vRollAngle.z = 0;

	AngleVectors( vRollAngle, NULL, &vRight, NULL );

	float flRoll = DotProduct( vRight, vecDesiredMoveDir ) * 45;
	flRoll = clamp( flRoll, -45, 45 );
	//Msg("flRoll is %f\n", flRoll);

	vRollAngle[ROLL] = flRoll;
	SetAbsAngles( vRollAngle );
}

//-----------------------------------------------------------------------------
// Purpose: Quickly grabs the overhead Vector for our enemy. 
//			Used to chase enemy while flying.
//-----------------------------------------------------------------------------
Vector CNPC_Pterosaur::GetEnemyOverheadVector( Vector vecRefPoint )
{
	vecRefPoint.z += RandomInt(300, 400);
	return vecRefPoint;
}

//-----------------------------------------------------------------------------
// Purpose: Returns the best new schedule for this NPC based on current conditions.
//-----------------------------------------------------------------------------
int CNPC_Pterosaur::SelectSchedule( void )
{
	switch ( m_NPCState )
	{
	
	//When we're idling, with no enemies or anything to do
	case NPC_STATE_IDLE:
		{
			if ( IsFlying() ) return SCHED_PTEROSAUR_FLY_WANDER;
			//else return SCHED_IDLE_STAND;
		}

	//When we've been alerted to an enemy but we don't know where he is yet
	case NPC_STATE_ALERT:
	//When we're in combat -- we have an enemy, we know where he his
	case NPC_STATE_COMBAT:
		{
			//If we lose the enemy we were chasing, find a place to wander to
			if ( HasCondition( COND_LOST_ENEMY ) ||
				 HasCondition( COND_ENEMY_DEAD ) ||
				 HasCondition( COND_ENEMY_WENT_NULL ) ) 
			{
				m_bGoalIsBadGuy = false;
				if ( IsFlying() ) return SCHED_PTEROSAUR_FLY_WANDER;
				else return SCHED_IDLE_STAND;
			}

			//If I can melee attack, I should.
			if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
			{
				m_bGoalIsBadGuy = false;
				return SCHED_PTEROSAUR_MELEE_ATTACK1;
			}

			//If I've just acquired an enemy or still see him
			if ( GetEnemy() )
			{
				//First get the distance between myself and my enemy.
				float distance = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() ).Length();

				//Before we get too far, we should check if we're supposed to find a bomb or not (map input).

				
				//First check if I have a bomb, if not, then go get one.
				if ( HasBomb() ) 
				{
					//If I'm flying already check if I can kamikaze, if not, keep flying toward my goal
					if ( IsFlying() )
					{
						if ( HasCondition( COND_PTEROSAUR_REACHED_FLY_TARGET ) )
							return SCHED_PTEROSAUR_KAMIKAZE;
						else
							return SCHED_PTEROSAUR_CHASE_ENEMY_FLY_IDLE;
					}
					else
					{
						//If I'm not flying, check how far away I am, decide if I should chase on the ground or fly.
						if ( distance < 800 )
						{
							return SCHED_PTEROSAUR_CHASE_ENEMY_GROUND;
						}
						else
						{
							return SCHED_PTEROSAUR_CHASE_ENEMY_FLY_START;
						}
					}
				}
				else
				{
					//If I don't have a bomb, check to see how close I am to the enemy.
					//If I'm less than 500 units, chase him on the ground, if not, go get a bomb.

					if ( !IsFlying() &&
							!( GetFlags() & FL_ONGROUND ) ) //I'm not flying, and I'm not on the ground so I'm falling.
					{
						return SCHED_PTEROSAUR_FALLING;
					}

					if ( distance < 500 )
					{
						return SCHED_PTEROSAUR_CHASE_ENEMY_GROUND;
					}
					else
					{
						if ( ShouldGetBomb() ) return SCHED_PTEROSAUR_RETRIEVE_BOMB;
						else return SCHED_PTEROSAUR_CHASE_ENEMY_FLY_START;
					}
				}
			}
		}
	}

	if ( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE  ) )
	{
		//Don't need to do anything in SelectSchedule based on these, but we
		//don't want the BaseClass to do anything either.
		ClearCondition( COND_LIGHT_DAMAGE );
		ClearCondition( COND_HEAVY_DAMAGE );
	}

	return BaseClass::SelectSchedule();

	/*if ( HasCondition( COND_HEAR_DANGER ) || HasCondition( COND_HEAR_COMBAT ) )
	{
		ClearCondition( COND_HEAR_DANGER );
		ClearCondition( COND_HEAR_COMBAT );
	}

	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
	{
		return SCHED_PTEROSAUR_MELEE_ATTACK1;
	}

	if ( HasCondition( COND_NEW_ENEMY ) ||
			HasCondition( COND_SEE_ENEMY ) )
	{
		float distance = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() ).Length();
		
		if ( IsFlying() )
		{
			if ( HasCondition( COND_PTEROSAUR_REACHED_FLY_TARGET ) )
				return SCHED_PTEROSAUR_KAMIKAZE;
			else
				return SCHED_PTEROSAUR_CHASE_ENEMY_FLY_IDLE;
		}
		else
		{
			if ( distance < 800 )
			{
				return SCHED_PTEROSAUR_CHASE_ENEMY_GROUND;
			}
			else
			{
				return SCHED_PTEROSAUR_CHASE_ENEMY_FLY_START;
			}
		}
	}

	if ( HasCondition( COND_LOST_ENEMY ) )
	{
		return SCHED_PTEROSAUR_FLY_WANDER;
	}

	if ( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE  ) )
	{
		//Don't need to do anything in SelectSchedule based on these, but we
		//don't want the BaseClass to do anything either.
		ClearCondition( COND_LIGHT_DAMAGE );
		ClearCondition( COND_HEAVY_DAMAGE );
	}

	return BaseClass::SelectSchedule();*/
}

//-----------------------------------------------------------------------------
// Purpose: Executed when a new Task is started.
//-----------------------------------------------------------------------------
void CNPC_Pterosaur::StartTask( const Task_t *pTask )
{
	//Msg("Running StartTask.  Task is:  %i\n", pTask->iTask);
	switch ( pTask->iTask )
	{
		 //This task enables us to build a path that requires flight.
		case TASK_PTEROSAUR_GET_FLYTO_PATH_ENEMY:
		{
			m_bReachedMoveGoal = false;
			SetFlyingState( FlyState_Flying );
			if ( HasCondition( COND_PTEROSAUR_ENEMY_IN_THE_OPEN ) )
			{
				GetNavigator()->SetGoal( GetEnemyOverheadVector( GetEnemy()->GetAbsOrigin() ) );
			}
			else
			{
				GetNavigator()->SetGoal( GetEnemy()->GetAbsOrigin() );
			}
			m_bGoalIsBadGuy = true;
			TaskComplete();
			break;
		}

		//Start chasing the enemy.
		case TASK_PTEROSAUR_CHASE_ENEMY_FLY:
		{
			m_bGoalIsBadGuy = true;
			break;
		}

		case TASK_PTEROSAUR_KAMIKAZE_STALL:
		{
			SetFlyingState( FlyState_Landing );
			m_flStartKamikazeStall = gpGlobals->curtime;
			SetIdealActivity( (Activity)ACT_PTEROSAUR_DIVE );
			SetTouch( &CNPC_Pterosaur::KamikazeTouch );
			break;
		}

		case TASK_PTEROSAUR_FIND_HINTNODE:
		{
			m_bReachedMoveGoal = false;
			m_bGoalIsBadGuy = false;
			if ( GetGoalEnt() )
			{
				TaskComplete();
				return;
			}
			// Overloaded because we search over a greater distance.
			if ( !GetHintNode() )
			{
				Msg("Task data = %f\n", pTask->flTaskData );
				if ( pTask->flTaskData == 0.0f )
				{
					SetHintNode(CAI_HintManager::FindHint( this, HINT_PTEROSAUR_WANDER_POINT, bits_HINT_NODE_NEAREST | bits_HINT_NODE_USE_GROUP, 10000 ));
				}
				else
				{
					m_nGoalType = GOAL_BOMB;
					SetHintNode(CAI_HintManager::FindHint( this, HINT_PTEROSAUR_BOMB_PICKUP, bits_HINT_NODE_NEAREST | bits_HINT_NODE_USE_GROUP, 10000 ));
				}
			} 

			if ( GetHintNode() )
			{
				TaskComplete();
			}
			else
			{
				TaskFail( FAIL_NO_HINT_NODE );
			}
			break;
		}

		case TASK_PTEROSAUR_SETPATH_HINTNODE:
		{
			//How did this happen?!
			if ( GetGoalEnt() == this )
			{
				SetGoalEnt( NULL );
			}

			if ( GetGoalEnt() )
			{
				SetFlyingState( FlyState_Flying );
				StartTargetHandling( GetGoalEnt() );
			
				m_bReachedMoveGoal = false;
				TaskComplete();
				SetHintNode( NULL );
				return;
			}

			if ( GetHintNode() )
			{
				Vector vHintPos;
				GetHintNode()->GetPosition(this, &vHintPos);
		
				SetNavType( NAV_FLY );
				CapabilitiesAdd( bits_CAP_MOVE_FLY );
				// @HACKHACK: Force allow triangulation. Too many HL2 maps were relying on this feature WRT fly nodes (toml 8/1/2007)
				NPC_STATE state = GetState();
				m_NPCState = NPC_STATE_SCRIPT;
				bool bFoundPath = GetNavigator()->SetGoal( vHintPos );
				m_NPCState = state;
				if ( !bFoundPath )
				{
					GetHintNode()->DisableForSeconds( .3 );
					SetHintNode(NULL);
				}
				CapabilitiesRemove( bits_CAP_MOVE_FLY );
			}

			if ( GetHintNode() )
			{
				m_bReachedMoveGoal = false;
				TaskComplete();
			}
			else
			{
				TaskFail( FAIL_NO_ROUTE );
			}
			break;
		}

		case TASK_PTEROSAUR_CIRCLE_HINTNODE:
		{
			QAngle vAngles = GetAbsAngles();
			m_nTurnDirection = random->RandomInt(0, 1);
			vAngles[PITCH] = 0;
			if ( m_nTurnDirection == TURN_LEFT ) 
			{
				vAngles[YAW] += 7;
				vAngles[ROLL] -= 25;
			}
			else 
			{
				vAngles[YAW] -= 7;
				vAngles[ROLL] += 25;
			}
			SetAbsAngles( vAngles );
			SetFlyingState( FlyState_Flying );
			SetIdealActivity( ACT_FLY );
			m_flSoarDuration = 0.0f;
			//GetNavigator()->SetDirectGoal( GetEnemyOverheadVector(), NAV_FLY );
			//Msg("Going to circle hint node.\n");
		}
		break;

		case TASK_PTEROSAUR_FALL_TO_GROUND:
		{
			if ( ( GetFlags() & FL_ONGROUND ) ||
					( IsFlying() ) )
			{
				TaskComplete();
			}
			else
				SetIdealActivity( (Activity)ACT_CROW_LAND );
		}
		break;

		default:
		{
			BaseClass::StartTask( pTask );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Executed while a task is running.  Finished when TaskComplete() is called.
//-----------------------------------------------------------------------------
void CNPC_Pterosaur::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
		 //This task enables us to build a path that requires flight.
		case TASK_PTEROSAUR_CHASE_ENEMY_FLY:
		{
			if ( HasCondition( COND_PTEROSAUR_REACHED_FLY_TARGET ) )
			{
				//Msg("Reached the fly target, I'm ending the chase enemy fly task.\n");
				//SetFlyingState( FlyState_Landing );
				TaskComplete();
			}
			else
			{
				//if ( GetNavigator()->SetGoal( GetEnemyOverheadVector() ) ) Msg("Successfully set a goal.\n");
			}
			break;
		}

		case TASK_PTEROSAUR_FALL_TO_GROUND:
		{
			if ( ( GetFlags() & FL_ONGROUND ) ||
					( IsFlying() ) )
			{
				TaskComplete();
			}
			else
				SetIdealActivity( (Activity)ACT_CROW_LAND );
		}
		break;

		case TASK_PTEROSAUR_KAMIKAZE_STALL:
		{
			//Lerp through the stall
			float flLerpMod = 0.0f;
			Vector vecNewVelocity( 0, 0, GetAbsVelocity().z );
			QAngle vAngles = GetAbsAngles();

			if ( gpGlobals->curtime <= (m_flStartKamikazeStall+1.0f) ) //Lerp for 1 second after the dive starts
			{
				flLerpMod = (gpGlobals->curtime - m_flStartKamikazeStall) / 1.0f;
				flLerpMod *= flLerpMod; //Square the lerp so it the limit of 1.0f exponentially
				//Msg("Setting the lerp in Stall as %f\n", flLerpMod );
				Vector vecCurVelocity = GetAbsVelocity();
				VectorLerp( vecCurVelocity, vecNewVelocity, flLerpMod, vecCurVelocity );
				SetAbsVelocity( vecCurVelocity );

				//Now adjust angles during the stall.
				vAngles = GetAbsAngles();
				vAngles[ROLL] += 20;
				vAngles[PITCH] += 10;
			}
			SetAbsAngles( vAngles );
			break;
		}

		case TASK_PTEROSAUR_CIRCLE_HINTNODE:
		{
			QAngle vAngles = GetAbsAngles();
			if ( m_nTurnDirection == TURN_LEFT ) vAngles[YAW] += 7;
			else vAngles[YAW] -= 7;
			SetAbsAngles( vAngles );
			Vector vForward;
			AngleVectors( vAngles, &vForward );
			SetAbsVelocity( vForward * m_nAirSpeed );
			int i = random->RandomInt( 1, 100 );
			if ( m_flSoarDuration <= gpGlobals->curtime )
			{
				if ( i <= 10 ) 
				{
					SetIdealActivity( (Activity)ACT_CROW_SOAR );
					m_flSoarDuration = gpGlobals->curtime + random->RandomFloat(7.0f, 13.0f);
				}
			}
			else SetIdealActivity( ACT_FLY );

			//GetNavigator()->SetDirectGoal( GetEnemyOverheadVector(), NAV_FLY );
			//Msg("Circling hint node (sort of).\n");
		}
		break;

		default:
		{
			BaseClass::RunTask( pTask );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Returns this monster's classification in the relationship table.
//-----------------------------------------------------------------------------
Class_T	CNPC_Pterosaur::Classify( void )
{
	return( CLASS_ZOMBIE );
	//return( CLASS_EARTH_FAUNA ); 

}

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------

AI_BEGIN_CUSTOM_NPC( npc_pterosaur, CNPC_Pterosaur )

	DECLARE_TASK( TASK_PTEROSAUR_GET_FLYTO_PATH_ENEMY )
	DECLARE_TASK( TASK_PTEROSAUR_CHASE_ENEMY_FLY )
	DECLARE_TASK( TASK_PTEROSAUR_KAMIKAZE_STALL )
	DECLARE_TASK( TASK_PTEROSAUR_FIND_HINTNODE )
	DECLARE_TASK( TASK_PTEROSAUR_SETPATH_HINTNODE )
	DECLARE_TASK( TASK_PTEROSAUR_CIRCLE_HINTNODE )
	DECLARE_TASK( TASK_PTEROSAUR_FALL_TO_GROUND )

	DECLARE_ACTIVITY( ACT_CROW_TAKEOFF )
	DECLARE_ACTIVITY( ACT_CROW_SOAR )
	DECLARE_ACTIVITY( ACT_CROW_LAND )
	DECLARE_ACTIVITY( ACT_PTEROSAUR_DIVE )
	DECLARE_ACTIVITY( ACT_PTEROSAUR_BOMB_GRAB )

	DECLARE_ANIMEVENT( AE_CROW_HOP )
	DECLARE_ANIMEVENT( AE_CROW_FLY )
	DECLARE_ANIMEVENT( AE_CROW_TAKEOFF )
	DECLARE_ANIMEVENT( AE_PTEROSAUR_ATTACK_LEFT );
	DECLARE_ANIMEVENT( AE_PTEROSAUR_ATTACK_RIGHT );
	DECLARE_ANIMEVENT( AE_PTEROSAUR_ATTACK_CENTER );
	DECLARE_ANIMEVENT( AE_PTEROSAUR_GRAB_BOMB );

	DECLARE_CONDITION( COND_PTEROSAUR_ENEMY_CHANGED_POSITION )
	DECLARE_CONDITION( COND_PTEROSAUR_ENEMY_IN_COVER )
	DECLARE_CONDITION( COND_PTEROSAUR_ENEMY_DEEP_IN_COVER )
	DECLARE_CONDITION( COND_PTEROSAUR_ENEMY_IN_THE_OPEN )
	DECLARE_CONDITION( COND_PTEROSAUR_ENEMY_UNDERNEATH )
	DECLARE_CONDITION( COND_PTEROSAUR_REACHED_FLY_TARGET )
	DECLARE_CONDITION( COND_PTEROSAUR_SHOULD_FLY )


	//=========================================================
	DEFINE_SCHEDULE
	(
		SCHED_PTEROSAUR_CHASE_ENEMY_FLY_START,
		
		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE							SCHEDULE:SCHED_PTEROSAUR_CHASE_ENEMY_FLY_IDLE"
		"		TASK_STOP_MOVING								0"
		"		TASK_PTEROSAUR_GET_FLYTO_PATH_ENEMY				0"
		"		TASK_CROW_TAKEOFF								0"
		"		TASK_WAIT_FOR_MOVEMENT							0"
		"		"
		"	Interrupts"
		"		COND_PTEROSAUR_REACHED_FLY_TARGET"
		"		COND_NEW_ENEMY"
		"		COND_LOST_ENEMY"
		"		COND_ENEMY_DEAD"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PTEROSAUR_CHASE_ENEMY_FLY_IDLE,
		
		"	Tasks"
		//"		TASK_SET_FAIL_SCHEDULE							SCHEDULE:SCHED_PTEROSAUR_FLY_WANDER"
		"		TASK_PTEROSAUR_GET_FLYTO_PATH_ENEMY				0"
		"		TASK_WAIT_FOR_MOVEMENT							0"
		"		"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_LOST_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_PTEROSAUR_REACHED_FLY_TARGET"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PTEROSAUR_KAMIKAZE,
		
		"	Tasks"
		"		TASK_PTEROSAUR_KAMIKAZE_STALL					0"
		"		TASK_WAIT_FOR_MOVEMENT							0"
		"		"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PTEROSAUR_FLY_WANDER,

		"  Tasks"
		"		TASK_SET_FAIL_SCHEDULE					SCHEDULE:SCHED_CROW_FLY_FAIL"
		"		TASK_PTEROSAUR_FIND_HINTNODE			0" //Zero means we're looking for a wander node
		"		TASK_PTEROSAUR_SETPATH_HINTNODE			0"
		"		TASK_WAIT_FOR_MOVEMENT					0"
		"		TASK_SET_SCHEDULE						SCHEDULE:SCHED_PTEROSAUR_CIRCLE"
		"		"
		"	Interrupts"
		"		COND_PTEROSAUR_ENEMY_IN_THE_OPEN"
		"		COND_PTEROSAUR_ENEMY_UNDERNEATH"
		"		COND_NEW_ENEMY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PTEROSAUR_CIRCLE,

		"  Tasks"
		"		TASK_SET_FAIL_SCHEDULE							SCHEDULE:SCHED_CROW_FLY_FAIL"
		"		TASK_PTEROSAUR_CIRCLE_HINTNODE					0"
		"		"
		"	Interrupts"
		"		COND_PTEROSAUR_ENEMY_IN_THE_OPEN"
		"		COND_PTEROSAUR_ENEMY_UNDERNEATH"
		"		COND_NEW_ENEMY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PTEROSAUR_LAND_NEAR_ENEMY,

		"  Tasks"
		"		TASK_SET_FAIL_SCHEDULE									SCHEDULE:SCHED_CROW_FLY_FAIL"
		"		TASK_GET_PATH_TO_ENEMY									0"
		"		TASK_WAIT_FOR_MOVEMENT									0"
		"		TASK_SET_SCHEDULE										SCHEDULE:SCHED_PTEROSAUR_CHASE_ENEMY_GROUND"
		"  Interrupts"
		"		COND_PTEROSAUR_ENEMY_IN_THE_OPEN"
		"		COND_PTEROSAUR_ENEMY_UNDERNEATH"
		"		COND_NEW_ENEMY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PTEROSAUR_CHASE_ENEMY_GROUND,

		"	Tasks"
		//"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_RAPTOR_ANGRY"
		"		TASK_SET_TOLERANCE_DISTANCE		200"
		"		TASK_GET_PATH_TO_ENEMY			0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_FACE_ENEMY					0"
		""
		"	Interrupts"
		//"		COND_LIGHT_DAMAGE"
		//"		COND_HEAVY_DAMAGE"
		"		COND_CAN_MELEE_ATTACK1"
		//"		COND_CAN_RANGE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_PTEROSAUR_SHOULD_FLY"
		//"		COND_TOO_CLOSE_TO_ATTACK"
		//"		COND_CLUBBED_ONGROUND"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PTEROSAUR_MELEE_ATTACK1,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_ANNOUNCE_ATTACK		1"  //1 = primary attack
		"		TASK_MELEE_ATTACK1			0"
		""
		"	Interrupts"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PTEROSAUR_RETRIEVE_BOMB,

		"  Tasks"
		"		TASK_SET_FAIL_SCHEDULE					SCHEDULE:SCHED_PTEROSAUR_FLY_WANDER"
		"		TASK_PTEROSAUR_FIND_HINTNODE			1" //One means we're looking for a bomb point, not a wander node
		"		TASK_PTEROSAUR_SETPATH_HINTNODE			0"
		"		TASK_WAIT_FOR_MOVEMENT					0"
		"		TASK_SET_SCHEDULE						SCHEDULE:SCHED_PTEROSAUR_CHASE_ENEMY_FLY_IDLE"
		"		"
		"	Interrupts"
		"		COND_LOST_ENEMY"
		"		COND_ENEMY_DEAD"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PTEROSAUR_FALLING,

		"  Tasks"
		"		TASK_PTEROSAUR_FALL_TO_GROUND		0"
		"		"
		"	Interrupts"
	)


AI_END_CUSTOM_NPC()