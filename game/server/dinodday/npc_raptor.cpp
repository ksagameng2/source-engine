//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
// 
// Code for the raptor in Dino D-Day.
//
//=============================================================================//
#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_hull.h"
#include "ai_squadslot.h"
#include "ai_squad.h"
#include "ai_tacticalservices.h"
#include "soundent.h"
#include "game.h"
#include "npcevent.h"
#include "entitylist.h"
#include "activitylist.h"
#include "ai_basenpc.h"
#include "movevars_shared.h"
#include "engine/IEngineSound.h"
#include "vehicle_base.h"
#include "in_buttons.h"
#include "npc_raptor.h"
#include "physics_prop_ragdoll.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar	sk_raptor_health( "sk_raptor_health","0");
ConVar  sk_raptor_dmg( "sk_raptor_dmg", "0");

//=========================================================
// Private activities
//=========================================================
Activity ACT_RAPTOR_LEAP_SOAR;
Activity ACT_RAPTOR_LEAP_STRIKE;
Activity ACT_RAPTOR_LAND_RIGHT;
Activity ACT_RAPTOR_LAND_LEFT;
Activity ACT_RAPTOR_STRIKETUMBLE;
Activity ACT_RAPTOR_DISTRACT;
Activity ACT_RAPTOR_CHARGE;
Activity ACT_RAPTOR_INAIR_TWIST;
Activity ACT_RAPTOR_JUMPBACK;
Activity ACT_RAPTOR_GRAB;
Activity ACT_RAPTOR_WRIGGLE;

// -----------------------------------------------
//	> Squad slots
// -----------------------------------------------
/*enum SquadSlot_T
{	
	SQUAD_SLOT_FLANK_LEFT = LAST_SHARED_SQUADSLOT,
	SQUAD_SLOT_FLANK_RIGHT,
	SQUAD_SLOT_LEADER,
};*/

//=========================================================
// Custom schedules
//=========================================================
enum
{
	SCHED_RAPTOR_CHASE_ENEMY = LAST_SHARED_SCHEDULE,
	SCHED_RAPTOR_MELEE_ATTACK1,
	SCHED_RAPTOR_WANDER,
	//SCHED_RAPTOR_RETREAT,
	//SCHED_RAPTOR_REASSESS,
	SCHED_RAPTOR_RUN_PAST_ENEMY,
	SCHED_RAPTOR_RETREAT,
	SCHED_RAPTOR_RANGE_ATTACK1,
	SCHED_RAPTOR_LEADER_DISTRACT,
	SCHED_RAPTOR_MOVE_TO_FRONT,
	SCHED_RAPTOR_MOVE_TO_LEFT,
	SCHED_RAPTOR_MOVE_TO_RIGHT,
	SCHED_RAPTOR_ANGRY,
	SCHED_RAPTOR_CHARGE,
	SCHED_RAPTOR_TUMBLE,
	SCHED_RAPTOR_CLUBBED_INAIR,
	SCHED_RAPTOR_CLUBBED_ONGROUND,
	SCHED_RAPTOR_ATTACHED,
	SCHED_RAPTOR_DETACH,
	SCHED_RAPTOR_REPORT_TO_UTAHRAPTOR,
};

//=========================================================
// Custom tasks
//=========================================================
enum 
{
	TASK_RAPTOR_LAND_RECOVER = LAST_SHARED_TASK,
	TASK_RAPTOR_CHARGE,
	TASK_RAPTOR_DETACH,
	TASK_RAPTOR_SET_PATH_TO_UTAHRAPTOR,
	TASK_RAPTOR_FACE_UTAHRAPTOR,
	TASK_WAIT_FOR_UTAHRAPTOR,

};


//=========================================================
// Custom Conditions
//=========================================================
enum 
{
	COND_GOT_FRIENDS = LAST_SHARED_CONDITION,
	COND_GOT_SQUAD,
	COND_RAPTOR_IN_FRONT_OF_ENEMY,
	COND_RAPTOR_TO_THE_SIDE_OF_ENEMY,
	COND_RAPTOR_BEHIND_ENEMY,
	COND_HIT_SOMETHING,
	COND_CLUBBED_INAIR,
	COND_CLUBBED_ONGROUND,
	COND_RAPTOR_ATTACHED,
	COND_PLAYER_PUSHED,
	COND_RAPTOR_REPORT_TO_UTAHRAPTOR,
};

#define		RAPTOR_MELEE_REACH		65;
#define		RAPTOR_MAXLEAP_Z		128;

// Pass these to claw attack so we know where to draw the blood.
#define RAPTOR_BLOOD_LEFT_HAND		0
#define RAPTOR_BLOOD_RIGHT_HAND		1
#define RAPTOR_BLOOD_BOTH_HANDS		2
#define RAPTOR_BLOOD_BITE			3

//Look this far to find friends
#define FRIENDS_RADIUS				600.0f

//How fast raptor yaws when standing in front of a Utahraptor
#define RAPTOR_YAW 5.0f

int AE_RAPTOR_ATTACK_RIGHT;
int AE_RAPTOR_ATTACK_LEFT;
int AE_RAPTOR_LEAP;
int AE_RAPTOR_GALLOP_LEFT;
int AE_RAPTOR_GALLOP_RIGHT;
int AE_RAPTOR_STEP_LEFT;
int AE_RAPTOR_STEP_RIGHT;


//=========================================================
//=========================================================
/*class CRaptorNPC : public CAI_BaseNPC
{
	DECLARE_CLASS( CRaptorNPC, CAI_BaseNPC );
	DECLARE_DATADESC();

private:
	float m_fJustJumped;
	float m_flJumpStartAltitude;
	float	m_flNextMeleeAttack;
	bool  m_bLoseHead;
	bool  m_bAttached;
	//bool	m_bGotSquad;

	//bool	m_bIsLeader;
	//bool	m_bIsFlankRight;
	//bool	m_bIsFlankLeft;

	//CAI_BaseNPC *m_pMyFriend1;
	//CAI_BaseNPC *m_pMyFriend2;

public:
	void	Precache( void );
	void	Spawn( void );
	CBaseEntity *ClawAttack( float flDist, int iDamage, QAngle &qaViewPunch, Vector &vecVelocityPunch, int BloodOrigin  );
	float	GetClawAttackRange() const { return RAPTOR_MELEE_REACH; }
	Class_T Classify( void );
	int		SelectSchedule();
	int		TranslateSchedule( int scheduleType );
	void	GatherConditions( void );
	void	GatherEnemyConditions( CBaseEntity *pEnemy );
	void	StartTask( const Task_t *pTask );
	void	RunTask( const Task_t *pTask );
	void	HandleAnimEvent( animevent_t *pEvent );
	float	InnateRange1MaxRange( void );
	int		RangeAttack1Conditions( float flDot, float flDist );
	void	BeginAttackJump( void );
	void	LeapAttack( void );
	void 	LeapAttackTouch( CBaseEntity *pOther );
	void	BuildScheduleTestBits( void );
	//bool	DoSquadChecks( void );
	//bool	FormSquad( void );
	void    Think();
	int		OnTakeDamage_Alive( const CTakeDamageInfo &info );
	void	AttachToPlayer( CBaseEntity *pOther );
	float	GetHitgroupDamageMultiplier( int iHitGroup, const CTakeDamageInfo &info );

	void	LeapAttackSound( void );
	void	AttackHitSound( void );
	void	AttackMissSound( void );
	void	FootstepSound( bool fRightFoot );
	float	GetJumpGravity() const		{ return 3.0f; }

protected:
	bool			m_fIsNavJumping;
	bool			m_fIsAttackJumping;

	// This is a dummy field. In order to provide save/restore
	// code in this file, we must have at least one field
	// for the code to operate on. Delete this field when
	// you are ready to do your own save/restore for this
	// character.
	int		m_iDeleteThisField;

	DEFINE_CUSTOM_AI;
};*/

LINK_ENTITY_TO_CLASS( npc_raptor, CRaptorNPC );
//IMPLEMENT_CUSTOM_AI( npc_raptor,CRaptorNPC );

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CRaptorNPC )

	DEFINE_FIELD( m_iDeleteThisField, FIELD_INTEGER ),

END_DATADESC()

//-----------------------------------------------------------------------------
// Purpose: 
//
//
//-----------------------------------------------------------------------------
void CRaptorNPC::Precache( void )
{
	PrecacheModel( "models/Dinosaurs/dromaeo.mdl" );
	PrecacheModel( "models/Gibs/dromaeochunkgib01.mdl" );
	PrecacheModel( "models/Gibs/dromaeochunkgib02.mdl" );
	PrecacheModel( "models/Gibs/dromaeochunkgib03.mdl" );
	PrecacheModel( "models/Gibs/dromaeoeyeballgib.mdl" );
	PrecacheModel( "models/Gibs/dromaeoscullcapgib.mdl" );
	PrecacheModel( "models/Gibs/dromaeosnoutgib.mdl" );

	PrecacheScriptSound( "Raptor.Attack" );
	PrecacheScriptSound( "Raptor.FootstepRight" );
	PrecacheScriptSound( "Raptor.FootstepLeft" );
	PrecacheScriptSound( "Raptor.AttackHit" );
	PrecacheScriptSound( "Raptor.AttackMiss" );
	PrecacheScriptSound( "Raptor.Pain" );

	BaseClass::Precache();
}


//-----------------------------------------------------------------------------
// Purpose: 
//
//
//-----------------------------------------------------------------------------
void CRaptorNPC::Spawn( void )
{
	m_fJustJumped = false;
	//m_bGotSquad = false;
	//m_bIsLeader = false;
	//m_bIsFlankRight = false;
	//m_bIsFlankLeft = false;

	Precache();

	SetModel( "models/Dinosaurs/dromaeo.mdl" );

	SetSolid( SOLID_BBOX );
	SetHullType( HULL_HUMAN );
	SetHullSizeNormal( true );
	//CollisionProp()->SetSurroundingBoundsType( USE_OBB_COLLISION_BOUNDS );

	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_STEP );
	SetBloodColor( BLOOD_COLOR_RED );
	SetHealth( sk_raptor_health.GetFloat() );
	m_flFieldOfView		= 0.2;
	m_NPCState			= NPC_STATE_NONE;

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_CLIMB 
		| bits_CAP_MOVE_JUMP 
		| bits_CAP_MOVE_GROUND 
		| bits_CAP_INNATE_RANGE_ATTACK1 
		| bits_CAP_INNATE_MELEE_ATTACK1
		| bits_CAP_SQUAD
		| bits_CAP_TURN_HEAD);

	SetBodygroup( 1, 1 );   //Make sure body group 1 (the head) has a head to start off with
	m_bLoseHead = false;  //Don't want to lose our head just yet
	m_bAttached = false;

	NPCInit();

	m_flNextAttack = gpGlobals->curtime;
}

void CRaptorNPC::Think( void )
{
	//NDebugOverlay::Axis( GetAbsOrigin(), GetAbsAngles(), 10, true, 0.1 );
	//NDebugOverlay::Axis( WorldSpaceCenter(), GetAbsAngles(), 10, true, 0.1 );
	BaseClass::Think();
}

//-----------------------------------------------------------------------------
// Purpose: Sound of a footstep
//-----------------------------------------------------------------------------
void CRaptorNPC::FootstepSound( bool fRightFoot )
{
	if( fRightFoot )
	{
		EmitSound( "Raptor.FootstepRight" );
	}
	else
	{
		EmitSound( "Raptor.FootstepLeft" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack hit sound
//-----------------------------------------------------------------------------
void CRaptorNPC::AttackHitSound( void )
{
	EmitSound( "Raptor.AttackHit" );
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack miss sound
//-----------------------------------------------------------------------------
void CRaptorNPC::AttackMissSound( void )
{
	// Play a random attack miss sound
	EmitSound( "Raptor.AttackMiss" );
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack sound.
//-----------------------------------------------------------------------------
void CRaptorNPC::LeapAttackSound( void )
{
	EmitSound( "Raptor.Attack" );
}
//-----------------------------------------------------------------------------
// Purpose: Selects custom schedules before calling the base class
//
//
// Output : Integer that refers to the selected schedule
//-----------------------------------------------------------------------------
void CRaptorNPC::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->event == AE_RAPTOR_ATTACK_RIGHT )
	{
		Vector right;
		AngleVectors( GetLocalAngles(), NULL, &right, NULL );
		right = right * -50;

		ClawAttack( GetClawAttackRange(), sk_raptor_dmg.GetFloat(), QAngle( -3, -5, -3 ), right, RAPTOR_BLOOD_RIGHT_HAND );
		return;
	}

	if ( pEvent->event == AE_RAPTOR_ATTACK_LEFT )
	{
		Vector right;
		AngleVectors( GetLocalAngles(), NULL, &right, NULL );
		right = right * 50;
		ClawAttack( GetClawAttackRange(), sk_raptor_dmg.GetFloat(), QAngle( -3, 5, -3 ), right, RAPTOR_BLOOD_LEFT_HAND );
		return;
	}

	if ( pEvent->event == AE_RAPTOR_STEP_LEFT )
	{
		FootstepSound( false );
		return;
	}

	if ( pEvent->event == AE_RAPTOR_STEP_RIGHT )
	{
		FootstepSound( true );
		return;
	}

	if ( pEvent->event == AE_RAPTOR_LEAP )
	{
		LeapAttack();
		return;
	}
	BaseClass::HandleAnimEvent( pEvent );
}

//=========================================================
// 
//=========================================================
void CRaptorNPC::BeginAttackJump( void )
{
	// Set this to true. A little bit later if we fail to pathfind, we check
	// this value to see if we just jumped. If so, we assume we've jumped 
	// to someplace that's not pathing friendly, and so must jump again to get out.
	m_fJustJumped = true;

	m_flJumpStartAltitude = GetLocalOrigin().z;
}

//-----------------------------------------------------------------------------
// Purpose: Jump at the enemy!! (stole this from the headcrab)
//
//
//-----------------------------------------------------------------------------
void CRaptorNPC::LeapAttack( void )
{
	SetGroundEntity( NULL );

	BeginAttackJump();

	LeapAttackSound();

	//
	// Take him off ground so engine doesn't instantly reset FL_ONGROUND.
	//
	UTIL_SetOrigin( this, GetLocalOrigin() + Vector( 0 , 0 , 1 ));

	Vector vecJumpDir;
	CBaseEntity *pEnemy = GetEnemy();

	if ( pEnemy )
	{
		Vector vecEnemyPos = pEnemy->WorldSpaceCenter();

		float gravity = sv_gravity.GetFloat();
		if ( gravity <= 1 )
		{
			gravity = 1;
		}

		//
		// How fast does the zombie need to travel to reach my enemy's eyes given gravity?
		//
		float height = ( vecEnemyPos.z - GetAbsOrigin().z );

		if ( height < 16 )
		{
			height = 16;
		}
		else if ( height > 120 )
		{
			height = 120;
		}
		float speed = sqrt( 2 * gravity * height );
		float time = speed / gravity;

		//
		// Scale the sideways velocity to get there at the right time
		//
		vecJumpDir = vecEnemyPos - GetAbsOrigin();
		vecJumpDir = vecJumpDir / time;

		//
		// Speed to offset gravity at the desired height.
		//
		vecJumpDir.z = speed;

		//
		// Don't jump too far/fast.
		//
#define CLAMP 1000.0
		float distance = vecJumpDir.Length();
		if ( distance > CLAMP )
		{
			vecJumpDir = vecJumpDir * ( CLAMP / distance );
		}

		// try speeding up a bit.
		SetAbsVelocity( vecJumpDir );
		m_flNextAttack = gpGlobals->curtime + 4;
	}
}

//---------------------------------------------------------
//---------------------------------------------------------
void CRaptorNPC::LeapAttackTouch( CBaseEntity *pOther )
{
	if ( !pOther->IsSolid() )
	{
		// Touching a trigger or something.
		return;
	}

	if ( !(GetFlags() & FL_ONGROUND) ) 
	{
		SetCondition( COND_HIT_SOMETHING ); //only counts as hitting something if we're in the air (not on the ground)
	}
	// Stop the raptor and knock the player back
	//Vector vecNewVelocity( 0, 0, GetAbsVelocity().z );
	//SetAbsVelocity( vecNewVelocity );

	Vector forward;
	AngleVectors( GetLocalAngles(), &forward );
	QAngle qaPunch( 15, random->RandomInt(-5,5), random->RandomInt(-5,5) );
	
	ClawAttack( GetClawAttackRange(), (sk_raptor_dmg.GetFloat() * 2), qaPunch, forward * 500, RAPTOR_BLOOD_BOTH_HANDS );

	SetTouch( NULL );
	
	if ( pOther->IsPlayer() ) AttachToPlayer( pOther );
}

//---------------------------------------------------------
//---------------------------------------------------------
void CRaptorNPC::AttachToPlayer( CBaseEntity *pOther )
{
	if (pOther)
	{
		//SetMoveType( MOVETYPE_NONE );
		//SetParent( pOther );
		//m_bAttached = true;
		//SetCondition( COND_RAPTOR_ATTACHED );
	}
}

void CRaptorNPC::ReportToUtahraptor( CAI_BaseNPC *pUtahraptor, Vector vecGoal )
{
	
	m_pMyMaster = pUtahraptor;
	m_bReachedUtahraptor = false;
	m_vecGoalFromMaster = vecGoal;
	if ( m_pMyMaster ) Msg("%s is MyMaster now.\n", m_pMyMaster->GetClassname() );

	m_bShouldReport = true; //This will be tested in GatherConditions()
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &force - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
void CRaptorNPC::DoUtahraptorRagdoll( Vector force )
{
	CTakeDamageInfo	info;

	// Fake the info
	info.SetDamageType( DMG_GENERIC );
	//info.SetDamageForce( force );
	info.SetDamagePosition( WorldSpaceCenter() );

	CBaseEntity *pRagdollEnt = CreateServerRagdoll( this, 0, info, COLLISION_GROUP_NONE );

	CRagdollProp *pRagdoll = dynamic_cast<CRagdollProp*>( pRagdollEnt );
	ragdoll_t *pRagdollPhys = pRagdoll->GetRagdoll( );;
	int j;
	for ( j = 0; j < pRagdollPhys->listCount; ++j )
	{
		pRagdollPhys->list[j].pObject->AddVelocity( &force, NULL ); 
	}
	// Transfer our name to the new ragdoll
	//pRagdoll->SetName( GetEntityName() );
	//pRagdoll->SetCollisionGroup( COLLISION_GROUP_NPC );

	// Get rid of our old body
	UTIL_Remove(this);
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
CBaseEntity *CRaptorNPC::ClawAttack( float flDist, int iDamage, QAngle &qaViewPunch, Vector &vecVelocityPunch, int BloodOrigin  )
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
		AttackHitSound();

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
			case RAPTOR_BLOOD_LEFT_HAND:
				if( GetAttachment( "blood_left", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), 15 );
				break;

			case RAPTOR_BLOOD_RIGHT_HAND:
				if( GetAttachment( "blood_right", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), 15 );
				break;

			case RAPTOR_BLOOD_BOTH_HANDS:
				if( GetAttachment( "blood_left", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), 15 );

				if( GetAttachment( "blood_right", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), 15 );
				break;

			case RAPTOR_BLOOD_BITE:
				// No blood for these.
				break;
			}
		}
	}
	else 
	{
		AttackMissSound();
	}

	/*if ( pHurt == m_hPhysicsEnt && IsCurSchedule(SCHED_ZOMBIE_ATTACKITEM) )
	{
		m_hPhysicsEnt = NULL;
		m_flNextSwat = gpGlobals->curtime + random->RandomFloat( 2, 4 );
	}*/

	return pHurt;
}

int	CRaptorNPC::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	if ( !m_bAttached ) //Don't take damage while I'm attached, player is supposed to push me off
	{
		CTakeDamageInfo dInfo = info;
		EmitSound( "Raptor.Pain" );
		if ( dInfo.GetDamageType() & DMG_CLUB ) 
		{
			//HACKHACK - This is a really hacky way to find out if the player has fists out.
			//           Need to make fists it's own damage type or something.
			CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
			if ( pPlayer )
			{
				CBaseCombatWeapon *pWeapon = pPlayer->GetActiveWeapon();
				if ( pWeapon )
				{
					if ( pWeapon->GetSlot() != 4 ) dInfo.SetDamage( 2 );
				}
			}
			if ( !(GetFlags() & FL_ONGROUND) )
			{
				//I'm not on the ground so knock me back a little bit
				Vector toss = dInfo.GetDamageForce();
				VectorNormalize( toss );
				float scale = dInfo.GetBaseDamage() * ImpulseScale( 1, 3 );
				toss *= scale;
				SetAbsVelocity( toss );
				SetCondition( COND_CLUBBED_INAIR );
			}
			else
			{
				//I'm on the ground, just do the stagger back animation
				SetCondition( COND_CLUBBED_ONGROUND );
			}	
		}

		if ( m_bLoseHead == true )
		{
			SetBodygroup( 1, random->RandomInt(2, 3) );
			Vector vecBloodPos;
			GetAttachment( "Head_Blood", vecBloodPos );
			SpawnBlood( vecBloodPos, dInfo.GetDamagePosition(), BloodColor(), 30 );

			Vector chunk;
			QAngle angle;
			Vector damage = dInfo.GetDamageForce();

			VectorNormalize( damage );
			float scale = dInfo.GetBaseDamage() * ImpulseScale( 1, 2 );
			damage *= scale;

			VectorAngles( dInfo.GetDamagePosition(), angle );
			CPhysicsProp *pChunk = NULL;
			for ( int i = 0; i < 4; i++ )
			{
				//Iterate through the chunks we're supposed to be generating.
				switch ( i )
				{
				case 0:
					{
					pChunk = (CPhysicsProp *)CreateEntityByName("prop_physics");
					pChunk->SetModel( "models/Gibs/dromaeochunkgib01.mdl" );
					break;
					}
				case 1:
					{
					pChunk = (CPhysicsProp *)CreateEntityByName("prop_physics");
					pChunk->SetModel( "models/Gibs/dromaeochunkgib02.mdl" );
					break;
					}
				case 2:
					{
					pChunk = (CPhysicsProp *)CreateEntityByName("prop_physics");
					pChunk->SetModel( "models/Gibs/dromaeochunkgib03.mdl" );
					break;
					}
				case 3:
					{
					int n = random->RandomInt(1, 3);
					switch ( n )
					{
					case 1:
						{
						pChunk = (CPhysicsProp *)CreateEntityByName("prop_physics");
						pChunk->SetModel( "models/Gibs/dromaeoeyeballgib.mdl" );
						break;
						}
					case 2:
						{
						pChunk = (CPhysicsProp *)CreateEntityByName("prop_physics");
						pChunk->SetModel( "models/Gibs/dromaeoscullcapgib.mdl" );
						break;
						}
					case 3:
						{
						pChunk = (CPhysicsProp *)CreateEntityByName("prop_physics");
						pChunk->SetModel( "models/Gibs/dromaeosnoutgib.mdl" );
						break;
						}
					}
					break;
					}
				}
			//Actually do something with the chunk we're iterating on.
			pChunk->SetAbsOrigin( vecBloodPos );
			pChunk->SetAbsAngles( angle );
			pChunk->Spawn();
			pChunk->CreateVPhysics();
			pChunk->ApplyAbsVelocityImpulse( damage ); //Direction to toss the chunk
			AngularImpulse	angVelocity = RandomAngularImpulse( -150, 150 ); //Random angle to spin chunk
			pChunk->ApplyLocalAngularVelocityImpulse( angVelocity ); //Apply the random angular spin
			pChunk->SetCollisionGroup( COLLISION_GROUP_DEBRIS );
			}
		}
	return BaseClass::OnTakeDamage_Alive( dInfo );
	}
	else
		return 0;
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
float CRaptorNPC::GetHitgroupDamageMultiplier( int iHitGroup, const CTakeDamageInfo &info )
{
	switch( iHitGroup )
	{
	case HITGROUP_HEAD:
		{
			/* Raptors take double headshot damage
			DANGERDANGER - Need to test if we've been shot by the Garand but I can't find
			               the right #define that corresponds.  It appears the '7' just derives
			               from the Garand's position in the Ammotype array definition in hl2_gamerules.cpp.
			               It's a hacky way to do this but it works.*/
			if ( info.GetAmmoType() == 7 ) m_bLoseHead = true;
			return 2.0f;
		}
	}

	return BaseClass::GetHitgroupDamageMultiplier( iHitGroup, info );
}

//-----------------------------------------------------------------------------
// Purpose: Selects custom schedules before calling the base class
//
//
// Output : Integer that refers to the selected schedule
//-----------------------------------------------------------------------------
int	CRaptorNPC::SelectSchedule( void )
{

	/*CAI_Schedule *pSchedule;
	pSchedule = GetCurSchedule();
	if ( pSchedule ) Msg("ScheduleName: %s\n", pSchedule->GetName() );*/
			
		switch( m_NPCState )
		{
		case NPC_STATE_NONE:
		case NPC_STATE_IDLE:
		case NPC_STATE_ALERT:

			if( HasCondition( COND_RAPTOR_REPORT_TO_UTAHRAPTOR ) )
				return SCHED_RAPTOR_REPORT_TO_UTAHRAPTOR;
			else
				return SCHED_IDLE_STAND;

		//case NPC_STATE_IDLE:
			
			/*int i = random->RandomInt( 1, 4 );
			switch( i )
			{
			case 1:
				//return SCHED_RAPTOR_SIT_IDLE;
			case 2:
			case 3:
			case 4:*/
				//return SCHED_RAPTOR_WANDER;
			//}

		case NPC_STATE_COMBAT:

				if( HasCondition( COND_CLUBBED_INAIR ) ) 
				{
					return SCHED_RAPTOR_CLUBBED_INAIR;
				}
				if( HasCondition( COND_CLUBBED_ONGROUND ) )
				{
					return SCHED_RAPTOR_CLUBBED_ONGROUND;
				}

				if ( HasCondition( COND_PLAYER_PUSHED ) )
				{
					Msg("Detaching from player.\n");
					return SCHED_RAPTOR_DETACH;
				}

				if ( HasCondition( COND_RAPTOR_ATTACHED ) )
				{
					//Msg("Going into the raptor attached schedule.\n");
					return SCHED_RAPTOR_ATTACHED;
				}

				if( HasCondition( COND_CAN_MELEE_ATTACK1 ) ) return SCHED_RAPTOR_MELEE_ATTACK1;

				if( HasCondition( COND_RAPTOR_REPORT_TO_UTAHRAPTOR ) )
					return SCHED_RAPTOR_REPORT_TO_UTAHRAPTOR;

				if( HasCondition( COND_CAN_RANGE_ATTACK1 ) ) 
				{
					int i = random->RandomInt(1, 4);
					if ( i == 1 ) return SCHED_RAPTOR_CHARGE;
					else return SCHED_RAPTOR_RANGE_ATTACK1;
				}
				if( HasCondition( COND_LOST_ENEMY ) ) return SCHED_RAPTOR_WANDER;
				if( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) ) 
				{
					int i = random->RandomInt( 1, 5 );
					if ( i == 1 ) return SCHED_RAPTOR_RETREAT; //1 in 5 chance of retreating when shot
				}
				if( HasCondition( COND_NEW_ENEMY ) && GetEnemy() ) return SCHED_RAPTOR_CHASE_ENEMY;
				if( HasCondition( COND_SEE_ENEMY ) && GetEnemy() ) return SCHED_RAPTOR_CHASE_ENEMY;
		}

	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
// Purpose: Translates schedules...obviously.
//
//
// Output :
//-----------------------------------------------------------------------------
int	CRaptorNPC::TranslateSchedule( int scheduleType )
{

	switch( scheduleType )
	{
		case SCHED_CHASE_ENEMY:
			return SCHED_RAPTOR_CHASE_ENEMY;

		case SCHED_MELEE_ATTACK1:
			return SCHED_RAPTOR_MELEE_ATTACK1;

		case SCHED_IDLE_WANDER:
			return SCHED_RAPTOR_WANDER;

		case SCHED_RANGE_ATTACK1:
			{
				// Scream right now, cause in half a second, we're gonna jump!!
	
				/*if( !m_fHasScreamed )
				{
					// Only play that over-the-top attack scream once per combat state.
					EmitSound( "NPC_FastZombie.Scream" );
					m_fHasScreamed = true;
				}
				else
				{
					EmitSound( "NPC_FastZombie.RangeAttack" );
				}*/
				return SCHED_RAPTOR_RANGE_ATTACK1;
			}
	}

	return BaseClass::TranslateSchedule( scheduleType );
}

//-----------------------------------------------------------------------------
// Purpose: Gathers enemy conditions.
//
//
// Output :
//-----------------------------------------------------------------------------
void CRaptorNPC::GatherEnemyConditions( CBaseEntity *pEnemy )
{
	if ( pEnemy->IsPlayer() )
	{
		if ( m_bAttached == true )
		{
			CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
			if ( pPlayer->m_nButtons & IN_ATTACK2 )
			{
				SetCondition( COND_PLAYER_PUSHED );
			}
		}
	}
	BaseClass::GatherEnemyConditions( pEnemy );
}
//-----------------------------------------------------------------------------
// Purpose: Gathers conditions.
//
//
// Output :
//-----------------------------------------------------------------------------
void CRaptorNPC::GatherConditions()
{
	if ( m_bAttached == true ) 
	{
		//Msg("I'm setting the Attached condition in GatherConditions.\n");
		SetCondition( COND_RAPTOR_ATTACHED );
	}

	if ( m_bShouldReport == true )
	{
		SetCondition( COND_RAPTOR_REPORT_TO_UTAHRAPTOR );
		m_bShouldReport = false;
	}

	BaseClass::GatherConditions();  

	// Do a quick test to make sure I'm still in a squad.  If not, reset the bools
	// so normal determination of whether or not I can form another squad will happen

	/*if ( m_bGotSquad ) //Make sure I have friends to avoid NULL pointers
	{
		if ( !m_pMyFriend1->IsAlive() || !m_pMyFriend2->IsAlive() )
		{
			m_bGotSquad = false;
			m_bIsLeader = false;
			m_bIsFlankLeft = false;
			m_bIsFlankRight = false;
		}
		if ( !GetEnemy() )
		{
			m_bGotSquad = false;
			m_bIsLeader = false;
			m_bIsFlankLeft = false;
			m_bIsFlankRight = false;
		}
	}

	if ( !m_bGotSquad )
	{
		float nearestDist = FRIENDS_RADIUS;
		float nextNearest = FRIENDS_RADIUS;
		CAI_BaseNPC **ppAIs = g_AI_Manager.AccessAIs();

		int nAIs = g_AI_Manager.NumAIs();
		int iFriends = 0;

		for ( int i =0; i < nAIs; i++ ) //look through all the AIs and check each
		{
			CAI_BaseNPC *pNPC = ppAIs[i]; 
			if ( !pNPC )
				continue;
		
			//I don't count as a friend.
			if ( pNPC->GetAbsOrigin() == this->GetAbsOrigin() ) continue;
		
			//Certainly no friend of the player is a friend of the raptor.
			if ( pNPC->IsPlayerAlly() )
				continue;

			//Msg("Class names:%s\n", pNPC->GetClassname() );
			if ( pNPC->GetClassname() == this->GetClassname() )
			{
				float dist = UTIL_DistApprox( this->GetAbsOrigin(), pNPC->GetAbsOrigin() );

				if ( dist < nearestDist )
				{
					//Msg("I just added a %s as a friend!\n", pNPC->GetClassname() );
					nextNearest = nearestDist;
					nearestDist = dist;
					m_pMyFriend2 = m_pMyFriend1;
					m_pMyFriend1 = pNPC;
					iFriends++;
				}
			}
		}

		if ( iFriends >=2 )
		{
			if ( GetState() == NPC_STATE_COMBAT )
			{
				if ( DoSquadChecks() )
				{
					if ( FormSquad() )
					{
						m_bGotSquad = true;
						//Msg("Successfully formed squad!\n");
					}
					else
					{
						//Msg("Failed to create squad at the last minute!!\n");
					}
				}
			}
			else
			{
				SetCondition( COND_GOT_FRIENDS );
			}
		}
		else
		{
			//I'm all alone  :(
		}
	}
	else
	{

		//We're in a squad so gather conditions that are squad related
		//Get all the angles and vectors established in relation to my enemy
		QAngle MyAngle = GetAbsAngles();
		QAngle EnemyAngle = GetEnemy()->GetAbsAngles();
		Vector MyVector, EnemyVector;
		AngleVectors( MyAngle, &MyVector );
		AngleVectors( EnemyAngle, &EnemyVector );

		float dot = DotProduct( MyVector, EnemyVector );
		if ( (dot <= 1) && (dot >= 0.7) ) 
		{
			ClearCondition( COND_RAPTOR_TO_THE_SIDE_OF_ENEMY );
			ClearCondition( COND_RAPTOR_BEHIND_ENEMY );
			SetCondition( COND_RAPTOR_IN_FRONT_OF_ENEMY );
		}
		if ( (dot < 0.7) &&	(dot >= -0.7) ) 
		{
			SetCondition( COND_RAPTOR_TO_THE_SIDE_OF_ENEMY );
			ClearCondition( COND_RAPTOR_BEHIND_ENEMY );
			ClearCondition( COND_RAPTOR_IN_FRONT_OF_ENEMY );
			}
		if ( dot < -0.7 ) 
		{
			ClearCondition( COND_RAPTOR_BEHIND_ENEMY );
			ClearCondition( COND_RAPTOR_TO_THE_SIDE_OF_ENEMY );
			SetCondition( COND_RAPTOR_IN_FRONT_OF_ENEMY );
		}

	}*/
}

//-----------------------------------------------------------------------------
// Purpose: See if we meet the criteria for forming a squad with my two friends
//
//
//-----------------------------------------------------------------------------
/*bool CRaptorNPC::DoSquadChecks( void )
{
	
	//Prevent NULL pointer exceptions
	if ( ( m_pMyFriend1 == NULL ) || ( m_pMyFriend2 == NULL ) ) return false;

	//First make sure we're all in combat
	if (	(this->GetState() == NPC_STATE_COMBAT) &&
			(m_pMyFriend1->GetState() == NPC_STATE_COMBAT) &&
			(m_pMyFriend2->GetState() == NPC_STATE_COMBAT) )
	{
		CBaseEntity *pMyEnemy = GetEnemy();
		CBaseEntity *pFriend1Enemy = m_pMyFriend1->GetEnemy();
		CBaseEntity *pFriend2Enemy = m_pMyFriend2->GetEnemy();

		if ( pMyEnemy && pFriend1Enemy && pFriend2Enemy  )
		{
			if ( pMyEnemy->GetAbsOrigin() == pFriend1Enemy->GetAbsOrigin() )
			{
				if ( pMyEnemy->GetAbsOrigin() == pFriend2Enemy->GetAbsOrigin() )
				{
					return true;
				}
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Form a raptor squad!
//
//
//-----------------------------------------------------------------------------
bool CRaptorNPC::FormSquad( void )
{
	CBaseEntity *pEnemy1 = GetEnemy();

	//Already tested and confirmed that we have a common enemy
	if ( pEnemy1 )
	{

		QAngle angle1 = this->GetAbsAngles();
		QAngle angle2 = m_pMyFriend1->GetAbsAngles();
		QAngle angle3 = m_pMyFriend2->GetAbsAngles();
		QAngle angleEnemy = pEnemy1->GetAbsAngles();

		Vector dir1, dir2, dir3, dirEnemy;
		AngleVectors( angle1, &dir1 );
		AngleVectors( angle2, &dir2 );
		AngleVectors( angle3, &dir3 );
		AngleVectors( angleEnemy, &dirEnemy );

		float dot1 = DotProduct( dir1, dirEnemy );
		float dot2 = DotProduct( dir2, dirEnemy );
		float dot3 = DotProduct( dir3, dirEnemy );

		if ( (dot1 < dot2) && (dot1 < dot3) )
		{
			m_bIsLeader = true;
			return true;
		}
		else
		{
			if ( dot1 < dot2 ) 
			{
				m_bIsFlankLeft = true;
				return true;
			}
			else
			{
				m_bIsFlankRight = true;
				return true;
			}
		}
	}
	return false;
}
*/

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
#define RAPTOR_MINLEAP			200
#define RAPTOR_MAXLEAP			300
float CRaptorNPC::InnateRange1MaxRange( void ) 
{ 
	return RAPTOR_MAXLEAP; 
}
//-----------------------------------------------------------------------------
// Purpose: See if I can make my leaping attack!!
//
//
//-----------------------------------------------------------------------------
int CRaptorNPC::RangeAttack1Conditions( float flDot, float flDist )
{
	if (GetEnemy() == NULL)
	{
		return( COND_NONE );
	}

	if( !(GetFlags() & FL_ONGROUND) )
	{
		return COND_NONE;
	}

	if( gpGlobals->curtime < m_flNextAttack )
	{
		return( COND_NONE );
	}

	// make sure the enemy isn't too high
	float flZDist;
	flZDist = fabs( GetEnemy()->GetLocalOrigin().z - GetLocalOrigin().z );
	if( flZDist > 200 )
	{
		return COND_TOO_FAR_TO_ATTACK;
	}

	if( flDist > InnateRange1MaxRange() )
	{
		return COND_TOO_FAR_TO_ATTACK;
	}

	if( flDist < RAPTOR_MINLEAP )
	{
		return COND_NONE;
	}

	if (flDot < 0.8) 
	{
		return COND_NONE;
	}

	if ( !IsMoving() )
	{
		// I Have to be running!!!
		return COND_NONE;
	}

	// Don't jump at the player unless he's facing me.
	// This allows the player to get away if he turns and sprints
	CBasePlayer *pPlayer = static_cast<CBasePlayer*>( GetEnemy() );

	if( pPlayer )
	{
		// If the enemy is a player, don't attack from behind!
		if( !pPlayer->FInViewCone( this ) )
		{
			return COND_NONE;
		}
	}

	// Drumroll please!
	// The final check! Is the path from my position to halfway between me
	// and the player clear?
	trace_t tr;
	Vector vecDirToEnemy;

	vecDirToEnemy = GetEnemy()->WorldSpaceCenter() - WorldSpaceCenter();
	Vector vecHullMin( -16, -16, -16 );
	Vector vecHullMax( 16, 16, 16 );

	// only check half the distance. (the first part of the jump)
	vecDirToEnemy = vecDirToEnemy * 0.5;

	AI_TraceHull( WorldSpaceCenter(), WorldSpaceCenter() + vecDirToEnemy, vecHullMin, vecHullMax, MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );

	if( tr.fraction != 1.0 )
	{
		// There's some sort of obstacle pretty much right in front of me.
		return COND_NONE;
	}
	return COND_CAN_RANGE_ATTACK1;
}

//-----------------------------------------------------------------------------
// Purpose: Called just before tasks are run.
//
//
// Output :
//-----------------------------------------------------------------------------
void CRaptorNPC::StartTask( const Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_RANGE_ATTACK1:
		{
		// Make melee attacks impossible until we land!
		m_flNextMeleeAttack = gpGlobals->curtime + 60;
		SetTouch( &CRaptorNPC::LeapAttackTouch );
		}
		break;
	case TASK_FACE_ENEMY:
		{
			// We don't use the base class implementation of this, because GetTurnActivity
			// stomps our landing scrabble animations (sjb)
			Vector flEnemyLKP = GetEnemyLKP();
			GetMotor()->SetIdealYawToTarget( flEnemyLKP );
		}
		break;
	case TASK_RAPTOR_LAND_RECOVER:
		{
			SetIdealActivity( (Activity)ACT_RAPTOR_STRIKETUMBLE );
			TaskComplete();
		}
		break;
	case TASK_RAPTOR_CHARGE:
		{
			SetIdealActivity( (Activity)ACT_RAPTOR_CHARGE );
			TaskComplete();
		}
		break;
	case TASK_RAPTOR_DETACH:
		{
			Msg("I'm trying to detach now.\n");
			SetParent( NULL );
			//RemoveEffects( EF_BONEMERGE );
			RemoveSolidFlags( FSOLID_NOT_SOLID );

			QAngle angles = GetAbsAngles();
			angles[PITCH] = 0.0f;
			angles[ROLL] = 0.0f;
			SetAbsAngles( angles );

			Vector toss;
			AngleVectors( GetEnemy()->GetAbsAngles(), &toss );
			VectorNormalize( toss );
			//float scale = dInfo.GetBaseDamage() * ImpulseScale( 1, 3 );
			toss *= random->RandomFloat( 1.0, 3.0 );
			SetAbsVelocity( toss );

			SetMoveType( MOVETYPE_STEP );

			m_bAttached = false; 
			TaskComplete();
		}
		break;

	case TASK_RAPTOR_SET_PATH_TO_UTAHRAPTOR:
		{
			//Msg("I'm trying to set a path to the Utahraptor.\n");
			bool foundPath = GetNavigator()->SetGoal( m_vecGoalFromMaster );
			if ( !foundPath )
			{
				//Msg("Couldn't find a path to Utahraptor!\n");
			}
			TaskComplete();
		}
		break;

	case TASK_RAPTOR_FACE_UTAHRAPTOR:
		{
			//Okay, so we want, nay, need the raptor to face perpendicular to the Utahraptor
			//prior to the Utahraptor grabbing him for the toss.  So we'll do some fancy vector
			//work to achieve that end.  Namely, we'll test the raptor's forward facing vector
			//against the Utahraptor's forward facing vector AND, if necessary, his RIGHT facing
			//vector to we can adjust the raptor's facing direction in a logical way.

			Vector vecUtahraptorRight, vecUtahraptorUp, vecUtahraptorForward, vecMyForward;
			AngleVectors( m_pMyMaster->GetAbsAngles(), 
				&vecUtahraptorForward, &vecUtahraptorRight, &vecUtahraptorUp );
			AngleVectors( GetAbsAngles(), &vecMyForward );

			//Dot product between Utahraptor's FORWARD vector and my forward vector
			float dotForward = DotProduct( vecUtahraptorForward, vecMyForward );
			//Dot product between Utahraptor's RIGHT and my forward vector
			float dotRight = DotProduct( vecUtahraptorRight, vecMyForward );
			Msg( "dotForward is %f\ndotRight is %f\n", dotForward, dotRight );
			if ( (dotForward < 0.7) && (dotForward>-0.7) )
			{
				//The dot product is already perpendicular so further adjustments are not
				//necessary.
				m_bReachedUtahraptor = true;
				TaskComplete();
			}
			else
			{
				Vector vecIdealFacing;
				QAngle angles = GetAbsAngles();
				//We're not quite in position yet, do some further testing
				if (dotRight<0)
				{
					vecIdealFacing = GetAbsOrigin() - ( vecUtahraptorRight * 5.0f );
					GetMotor()->SetIdealYawToTarget( vecIdealFacing );
				}
				else
				{
					vecIdealFacing = GetAbsOrigin() + ( vecUtahraptorRight * 5.0f );
					GetMotor()->SetIdealYawToTarget( vecIdealFacing );
				}
				Msg("Setting yaw.\n");
			}
		}
		break;

	case TASK_WAIT_FOR_UTAHRAPTOR:
		{
			//do nothing
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}
//-----------------------------------------------------------------------------
// Purpose: Custom interrupt tests for conditions.  Need to do this if any of
//			my custom conditions need to interrupt a schedule.
//
//-----------------------------------------------------------------------------
void CRaptorNPC::BuildScheduleTestBits( void )
{
	//Test if we're doing the schedules related to squad based combat
	//If so, set the squad based custom conditions to be able to interrupt those schedules
}

//-----------------------------------------------------------------------------
// Purpose: Executes tasks.
//
//
// Output :
//-----------------------------------------------------------------------------
void CRaptorNPC::RunTask( const Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_RANGE_ATTACK1:

		if( ( GetFlags() & FL_ONGROUND ) || ( m_pfnTouch == NULL ) )
		{
			// All done when you touch the ground, or if our touch function has somehow cleared.
			TaskComplete();

			// Allow melee attacks again.
			m_flNextMeleeAttack = gpGlobals->curtime + 0.5;
			return;
		}
		break;

	case TASK_WAIT_FOR_UTAHRAPTOR:
		{
			//do nothing
		}
		break;

	case TASK_RAPTOR_FACE_UTAHRAPTOR:
		{
			//Okay, so we want, nay, need the raptor to face perpendicular to the Utahraptor
			//prior to the Utahraptor grabbing him for the toss.  So we'll do some fancy vector
			//work to achieve that end.  Namely, we'll test the raptor's forward facing vector
			//against the Utahraptor's forward facing vector AND, if necessary, his RIGHT facing
			//vector to we can adjust the raptor's facing direction in a logical way.

			Vector vecUtahraptorRight, vecUtahraptorUp, vecUtahraptorForward, vecMyForward;
			AngleVectors( m_pMyMaster->GetAbsAngles(), 
				&vecUtahraptorForward, &vecUtahraptorRight, &vecUtahraptorUp );
			AngleVectors( GetAbsAngles(), &vecMyForward );

			//Dot product between Utahraptor's FORWARD vector and my forward vector
			float dotForward = DotProduct( vecUtahraptorForward, vecMyForward );
			//Dot product between Utahraptor's RIGHT and my forward vector
			float dotRight = DotProduct( vecUtahraptorRight, vecMyForward );
			Msg( "dotForward is %f\ndotRight is %f\n", dotForward, dotRight );
			if ( (dotForward < 0.7) && (dotForward>-0.7) )
			{
				//The dot product is already perpendicular so further adjustments are not
				//necessary.
				m_bReachedUtahraptor = true;
				TaskComplete();
			}
			else
			{
				GetMotor()->UpdateYaw();
			}
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//
//
// Output : 
//-----------------------------------------------------------------------------
Class_T	CRaptorNPC::Classify( void )
{
	return	CLASS_ZOMBIE;
}

AI_BEGIN_CUSTOM_NPC( npc_raptor, CRaptorNPC )

	DECLARE_ACTIVITY( ACT_RAPTOR_LEAP_SOAR )
	DECLARE_ACTIVITY( ACT_RAPTOR_LEAP_STRIKE )
	DECLARE_ACTIVITY( ACT_RAPTOR_LAND_RIGHT )
	DECLARE_ACTIVITY( ACT_RAPTOR_LAND_LEFT )
	DECLARE_ACTIVITY( ACT_RAPTOR_STRIKETUMBLE )
	DECLARE_ACTIVITY( ACT_RAPTOR_DISTRACT )
	DECLARE_ACTIVITY( ACT_RAPTOR_CHARGE )
	DECLARE_ACTIVITY( ACT_RAPTOR_INAIR_TWIST )
	DECLARE_ACTIVITY( ACT_RAPTOR_JUMPBACK )
	DECLARE_ACTIVITY( ACT_RAPTOR_GRAB )
	DECLARE_ACTIVITY( ACT_RAPTOR_WRIGGLE )

	DECLARE_TASK( TASK_RAPTOR_LAND_RECOVER )
	DECLARE_TASK( TASK_RAPTOR_CHARGE )
	DECLARE_TASK( TASK_RAPTOR_DETACH )
	DECLARE_TASK( TASK_RAPTOR_SET_PATH_TO_UTAHRAPTOR )
	DECLARE_TASK( TASK_RAPTOR_FACE_UTAHRAPTOR )
	DECLARE_TASK( TASK_WAIT_FOR_UTAHRAPTOR )

	/*DECLARE_SQUADSLOT( SQUAD_SLOT_FLANK_LEFT )
	DECLARE_SQUADSLOT( SQUAD_SLOT_LEADER )
	DECLARE_SQUADSLOT( SQUAD_SLOT_FLANK_RIGHT )*/

	DECLARE_ANIMEVENT( AE_RAPTOR_ATTACK_RIGHT )
	DECLARE_ANIMEVENT( AE_RAPTOR_ATTACK_LEFT )
	DECLARE_ANIMEVENT( AE_RAPTOR_LEAP )
	DECLARE_ANIMEVENT( AE_RAPTOR_GALLOP_LEFT )
	DECLARE_ANIMEVENT( AE_RAPTOR_GALLOP_RIGHT )
	DECLARE_ANIMEVENT( AE_RAPTOR_STEP_LEFT )
	DECLARE_ANIMEVENT( AE_RAPTOR_STEP_RIGHT )

	DECLARE_CONDITION( COND_GOT_FRIENDS )
	DECLARE_CONDITION( COND_GOT_SQUAD )
	DECLARE_CONDITION( COND_RAPTOR_IN_FRONT_OF_ENEMY )
	DECLARE_CONDITION( COND_RAPTOR_TO_THE_SIDE_OF_ENEMY )
	DECLARE_CONDITION( COND_RAPTOR_BEHIND_ENEMY )
	DECLARE_CONDITION( COND_HIT_SOMETHING )
	DECLARE_CONDITION( COND_CLUBBED_INAIR )
	DECLARE_CONDITION( COND_CLUBBED_ONGROUND )
	DECLARE_CONDITION( COND_RAPTOR_ATTACHED )
	DECLARE_CONDITION( COND_PLAYER_PUSHED )
	DECLARE_CONDITION( COND_RAPTOR_REPORT_TO_UTAHRAPTOR )

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_CHASE_ENEMY,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_RAPTOR_ANGRY"
		"		TASK_SET_TOLERANCE_DISTANCE		200"
		"		TASK_GET_PATH_TO_ENEMY			0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_FACE_ENEMY			0"
		""
		"	Interrupts"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_CLUBBED_ONGROUND"
		"		COND_RAPTOR_REPORT_TO_UTAHRAPTOR"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_REPORT_TO_UTAHRAPTOR,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE				SCHEDULE:SCHED_RAPTOR_ANGRY"
		"		TASK_SET_TOLERANCE_DISTANCE			200"
		"		TASK_RAPTOR_SET_PATH_TO_UTAHRAPTOR	0"
		"		TASK_RUN_PATH						0"
		"		TASK_WAIT_FOR_MOVEMENT				0"
		"		TASK_RAPTOR_FACE_UTAHRAPTOR			0"
		"		TASK_PLAY_SEQUENCE					Activity:ACT_RAPTOR_GRAB"
		"		TASK_SET_ACTIVITY					Activity:ACT_RAPTOR_WRIGGLE"
		"		TASK_WAIT_FOR_UTAHRAPTOR			0"
		""
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_ANGRY,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE_FACE_ENEMY	ACTIVITY:ACT_IDLE_ANGRY"
		"	Interrupts"
		"		COND_CLUBBED_ONGROUND"
		"		COND_RAPTOR_REPORT_TO_UTAHRAPTOR"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_CHARGE,

		"	Tasks"
		"		TASK_FACE_ENEMY		0"
		"		TASK_RAPTOR_CHARGE	0"
		"	Interrupts"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_CLUBBED_ONGROUND"
		"		COND_RAPTOR_REPORT_TO_UTAHRAPTOR"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_MELEE_ATTACK1,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY		0"
		"		TASK_ANNOUNCE_ATTACK		1"  //1 = primary attack
		"		TASK_MELEE_ATTACK1			0"
		//"		TASK_SET_SCHEDULE			SCHEDULE:SCHED_RAPTOR_RUN_PAST_ENEMY"
		""
		"	Interrupts"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_CLUBBED_ONGROUND"
		"		COND_RAPTOR_REPORT_TO_UTAHRAPTOR"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_WANDER,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_WANDER					480384"
		"		TASK_WALK_PATH				0"
		"		TASK_WAIT_FOR_MOVEMENT		0"
		"		TASK_STOP_MOVING			0"
		"		TASK_WAIT_PVS				0"
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_RAPTOR_REPORT_TO_UTAHRAPTOR"
	)

	/*DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_RETREAT,

		"	Tasks"
		"	TASK_STOP_MOVING				0"
		"	TASK_WANDER						480384"
		"	TASK_RUN_PATH					0"
		"	TASK_WAIT_FOR_MOVEMENT			0"
		"	TASK_STOP_MOVING				0"
		"	TASK_SET_SCHEDULE				SCHEDULE:SCHED_RAPTOR_REASSESS"
		""
		"	Interrupts"
	)*/

	/*DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_REASSESS,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_WANDER						240192"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		""
		"	Interrupts"
	)*/

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_RUN_PAST_ENEMY,

		"	Tasks"
		"	TASK_STOP_MOVING							0"
		"	TASK_GET_FLANK_ARC_PATH_TO_ENEMY_LOS		-90"
		"	TASK_RUN_PATH								0"
		"	TASK_WAIT_FOR_MOVEMENT						0"
		"	TASK_FACE_ENEMY								0"
		""
		"	Interrupts"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_RAPTOR_REPORT_TO_UTAHRAPTOR"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_RETREAT,

		"	Tasks"
		//"	TASK_STOP_MOVING							0"
		"	TASK_GET_PATH_TO_RANDOM_NODE				0"
		"	TASK_RUN_PATH_FLEE							0"
		"	TASK_WAIT_FOR_MOVEMENT						0"
		"	TASK_SET_SCHEDULE							SCHEDULE:SCHED_TAKE_COVER_FROM_ENEMY"
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_RAPTOR_REPORT_TO_UTAHRAPTOR"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_RANGE_ATTACK1,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_RAPTOR_ANGRY"  //Angry because I hit something!!
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_RANGE_ATTACK1"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_RAPTOR_LEAP_STRIKE"
		"		TASK_RANGE_ATTACK1				0"
		"		TASK_WAIT						0.1"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_RAPTOR_STRIKETUMBLE"
		"	"
		"	Interrupts"
		"		COND_HIT_SOMETHING"
		"       COND_CLUBBED_INAIR"
		"		COND_RAPTOR_ATTACHED"
	)
	
	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_LEADER_DISTRACT,

		"	Tasks"
		"		TASK_FACE_ENEMY					0"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_RAPTOR_DISTRACT"
		""
		"	Interrupts"
		"		COND_RAPTOR_REPORT_TO_UTAHRAPTOR"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_MOVE_TO_FRONT,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_GET_FLANK_ARC_PATH_TO_ENEMY_LOS	0"  //Probably have to do custom tasks for this
		"		TASK_RUN_PATH							0"
		"		TASK_WAIT_FOR_MOVEMENT					0"
		"		TASK_FACE_ENEMY							0"
		""
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_MOVE_TO_LEFT,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_GET_FLANK_ARC_PATH_TO_ENEMY_LOS	90" //Probably have to do custom tasks for this
		"		TASK_RUN_PATH							0"
		"		TASK_WAIT_FOR_MOVEMENT					0"
		"		TASK_FACE_ENEMY							0"
		""
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_MOVE_TO_RIGHT,

		"	Tasks"
		"		TASK_STOP_MOVING						0"
		"		TASK_GET_FLANK_ARC_PATH_TO_ENEMY_LOS	-90" //Probably have to do custom tasks for this
		"		TASK_RUN_PATH							0"
		"		TASK_WAIT_FOR_MOVEMENT					0"
		"		TASK_FACE_ENEMY							0"
		""
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_CLUBBED_INAIR,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE			Activity:ACT_RAPTOR_INAIR_TWIST"
		""
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_ATTACHED,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE		SCHEDULE:SCHED_RAPTOR_DETACH"
		"		TASK_PLAY_SEQUENCE			Activity:ACT_RAPTOR_LEAP_STRIKE"
		""
		"	Interrupts"
		"		COND_PLAYER_PUSHED"
		"		COND_ENEMY_DEAD"		
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_DETACH,

		"	Tasks"
		"		TASK_RAPTOR_DETACH			0"
		"		TASK_PLAY_SEQUENCE			Activity:ACT_RAPTOR_INAIR_TWIST"
		""
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_RAPTOR_CLUBBED_ONGROUND,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE_FACE_ENEMY	Activity:ACT_RAPTOR_JUMPBACK"
		""
		"	Interrupts"
	)

AI_END_CUSTOM_NPC()