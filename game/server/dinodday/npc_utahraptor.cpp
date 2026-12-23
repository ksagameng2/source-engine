//-----------------------------------------------------------------------------
// Purpose: Utahraptor. A bigger, more viscious raptor.
//-----------------------------------------------------------------------------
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
#include "player.h"
#include "hl2_player.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define RAPTOR_CENTER 80

ConVar	sk_utahraptor_health( "sk_utahraptor_health","0");
ConVar  sk_utahraptor_dmg( "sk_utahraptor_dmg", "0");

//=========================================================
// Private activities
//=========================================================
Activity ACT_UTAHRAPTOR_CHARGE_START;
Activity ACT_UTAHRAPTOR_CHARGE_RUN;
Activity ACT_UTAHRAPTOR_CHARGE_STOP;
Activity ACT_UTAHRAPTOR_CHARGE_CRASH;
Activity ACT_UTAHRAPTOR_SUMMON;
Activity ACT_UTAHRAPTOR_LAND_PIN;
Activity ACT_UTAHRAPTOR_RAPTOR_WAIT;
Activity ACT_UTAHRAPTOR_GRAB_CENTER;
Activity ACT_UTAHRAPTOR_CARRY_THROW;

//=========================================================
// Custom schedules
//=========================================================
enum
{
	SCHED_UTAHRAPTOR_CHASE_ENEMY = LAST_SHARED_SCHEDULE,
	SCHED_UTAHRAPTOR_MELEE_ATTACK1,
	SCHED_UTAHRAPTOR_RANGE_ATTACK1,
	SCHED_UTAHRAPTOR_WANDER,
	SCHED_UTAHRAPTOR_CHARGE,
	SCHED_UTAHRAPTOR_RAPTOR_THROW,
};

//=========================================================
// Custom tasks
//=========================================================
enum 
{
	TASK_UTAHRAPTOR_CHARGE = LAST_SHARED_TASK,
	TASK_UTAHRAPTOR_RAPTOR_CALL,
	TASK_UTAHRAPTOR_RAPTOR_THROW,
	TASK_UTAHRAPTOR_WAIT_FOR_RAPTOR,

};


//=========================================================
// Custom Conditions
//=========================================================
enum 
{
	COND_UTAHRAPTOR_CAN_THROW_ATTACK = LAST_SHARED_CONDITION,
};

struct PhysicsObjectCriteria_t
{
	CBaseEntity *pTarget;
	Vector	vecCenter;		// Center point to look around
	float	flRadius;		// Radius to search within
	float	flTargetCone;
	bool	bPreferObjectsAlongTargetVector;	// Prefer objects that we can strike easily as we move towards our target
	float	flNearRadius;						// If we won't hit the player with the object, but get this close, throw anyway
};

#define		UTAHRAPTOR_MELEE_REACH		150;
#define		UTAHRAPTOR_MAXLEAP_Z		128;

// Pass these to claw attack so we know where to draw the blood.
#define RAPTOR_BLOOD_LEFT_HAND		0
#define RAPTOR_BLOOD_RIGHT_HAND		1
#define RAPTOR_BLOOD_BOTH_HANDS		2
#define RAPTOR_BLOOD_BITE			3

int AE_UTAHRAPTOR_ATTACK_RIGHT;
int AE_UTAHRAPTOR_ATTACK_LEFT;
int AE_UTAHRAPTOR_LEAP;
int AE_UTAHRAPTOR_GALLOP_LEFT;
int AE_UTAHRAPTOR_GALLOP_RIGHT;
int AE_UTAHRAPTOR_STEP_LEFT;
int AE_UTAHRAPTOR_STEP_RIGHT;
int AE_UTAHRAPTOR_GRAB;
int AE_UTAHRAPTOR_TOSS;


//=========================================================
//=========================================================
class CUtahraptorNPC : public CAI_BaseNPC
{
	DECLARE_CLASS( CUtahraptorNPC, CAI_BaseNPC );
	DECLARE_DATADESC();

private:
	float m_fJustJumped;
	float m_flJumpStartAltitude;
	float	m_flNextMeleeAttack;
	bool  m_bLoseHead;
	bool  m_bAttached;
	//bool	m_bGotSquad;
	bool  m_bDecidedNotToStop;

	//bool	m_bIsLeader;
	//bool	m_bIsFlankRight;
	//bool	m_bIsFlankLeft;

	CRaptorNPC *m_pMyPrey;
	CBaseEntity *m_pPreyRagdoll;
	//CAI_BaseNPC *m_pMyFriend2;

public:
	void	Precache( void );
	void	Spawn( void );
	CBaseEntity *ClawAttack( float flDist, int iDamage, QAngle &qaViewPunch, Vector &vecVelocityPunch, int BloodOrigin  );
	float	GetClawAttackRange() const { return UTAHRAPTOR_MELEE_REACH; }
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
	float	GetHitgroupDamageMultiplier( int iHitGroup, const CTakeDamageInfo &info );

	int		SelectUnreachableSchedule( void );
	CRaptorNPC*	FindNearestRaptor( void );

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
};

LINK_ENTITY_TO_CLASS( npc_utahraptor, CUtahraptorNPC );

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CUtahraptorNPC )

	DEFINE_FIELD( m_iDeleteThisField, FIELD_INTEGER ),

END_DATADESC()

//-----------------------------------------------------------------------------
// Purpose: 
//
//
//-----------------------------------------------------------------------------
void CUtahraptorNPC::Precache( void )
{
	PrecacheModel( "models/Dinosaurs/utahraptor.mdl" );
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
void CUtahraptorNPC::Spawn( void )
{
	m_fJustJumped = false;
	//m_bGotSquad = false;
	//m_bIsLeader = false;
	//m_bIsFlankRight = false;
	//m_bIsFlankLeft = false;

	Precache();

	SetModel( "models/Dinosaurs/utahraptor.mdl" );

	SetSolid( SOLID_BBOX );
	SetHullType( HULL_HUMAN );
	SetHullSizeNormal( true );
	//CollisionProp()->SetSurroundingBoundsType( USE_OBB_COLLISION_BOUNDS );

	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_STEP );
	SetBloodColor( BLOOD_COLOR_RED );
	SetHealth( sk_utahraptor_health.GetFloat() );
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

	//SetBodygroup( 1, 1 );   //Make sure body group 1 (the head) has a head to start off with
	m_bLoseHead = false;  //Don't want to lose our head just yet
	m_bAttached = false;

	NPCInit();

	m_flNextAttack = gpGlobals->curtime;
}

void CUtahraptorNPC::Think( void )
{
	//NDebugOverlay::Box( GetLocalOrigin(), GetHullMins(), GetHullMaxs(), 255, 0, 0, 0, 15.0f );
	CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
	CHL2_Player *pPlr = dynamic_cast<CHL2_Player*>(pPlayer);
	if ( pPlr )
	{
		/*if ( pPlr->IsPinned() )
		{
			if ( pPlr->m_nButtons & IN_ATTACK2 )
			{
				pPlr->SetPinned( false );
				pPlr->SetMoveType( MOVETYPE_WALK );
			}
		}*/
	}
	BaseClass::Think();
}

//-----------------------------------------------------------------------------
// Purpose: Sound of a footstep
//-----------------------------------------------------------------------------
void CUtahraptorNPC::FootstepSound( bool fRightFoot )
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
void CUtahraptorNPC::AttackHitSound( void )
{
	EmitSound( "Raptor.AttackHit" );
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack miss sound
//-----------------------------------------------------------------------------
void CUtahraptorNPC::AttackMissSound( void )
{
	// Play a random attack miss sound
	EmitSound( "Raptor.AttackMiss" );
}

//-----------------------------------------------------------------------------
// Purpose: Play a random attack sound.
//-----------------------------------------------------------------------------
void CUtahraptorNPC::LeapAttackSound( void )
{
	EmitSound( "Raptor.Attack" );
}
//-----------------------------------------------------------------------------
// Purpose: Selects custom schedules before calling the base class
//
//
// Output : Integer that refers to the selected schedule
//-----------------------------------------------------------------------------
void CUtahraptorNPC::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->event == AE_UTAHRAPTOR_GRAB )
	{
		if ( m_pMyPrey )
		{
			int attach = LookupAttachment( "prey_attach" );
			m_pMyPrey->SetParent( this, attach );
			m_pMyPrey->AddSolidFlags( FSOLID_NOT_SOLID );
			
			//Make it bloody!
			Vector vecBloodPos, vecBloodDir;
			GetAttachment( "prey_attach", vecBloodPos );
			vecBloodDir = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() );
			VectorNormalize( vecBloodDir );
			SpawnBlood( vecBloodPos, vecBloodDir, BloodColor(), 100 );
		}
		return;
	}

	if ( pEvent->event == AE_UTAHRAPTOR_TOSS )
	{
		if ( m_pMyPrey )
		{
			m_pMyPrey->SetParent( NULL );
			m_pMyPrey->SetAbsVelocity( Vector(0,0,0) );
			Vector dir = (GetEnemy()->WorldSpaceCenter() - GetAbsOrigin() );
			dir *= 1500.0f;
			m_pMyPrey->DoUtahraptorRagdoll( dir );
			m_pMyPrey = NULL;
			return;
		}
		else return;
	}

	if ( pEvent->event == AE_UTAHRAPTOR_ATTACK_RIGHT )
	{
		Vector right;
		AngleVectors( GetLocalAngles(), NULL, &right, NULL );
		right = right * -50;

		ClawAttack( GetClawAttackRange(), sk_utahraptor_dmg.GetFloat(), QAngle( -3, -5, -3 ), right, RAPTOR_BLOOD_RIGHT_HAND );
		return;
	}

	if ( pEvent->event == AE_UTAHRAPTOR_ATTACK_LEFT )
	{
		Vector right;
		AngleVectors( GetLocalAngles(), NULL, &right, NULL );
		right = right * 50;
		ClawAttack( GetClawAttackRange(), sk_utahraptor_dmg.GetFloat(), QAngle( -3, 5, -3 ), right, RAPTOR_BLOOD_LEFT_HAND );
		return;
	}

	if ( pEvent->event == AE_UTAHRAPTOR_STEP_LEFT )
	{
		FootstepSound( false );
		return;
	}

	if ( pEvent->event == AE_UTAHRAPTOR_STEP_RIGHT )
	{
		FootstepSound( true );
		return;
	}

	if ( pEvent->event == AE_UTAHRAPTOR_LEAP )
	{
		LeapAttack();
		return;
	}
	BaseClass::HandleAnimEvent( pEvent );
}

//=========================================================
// 
//=========================================================
void CUtahraptorNPC::BeginAttackJump( void )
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
void CUtahraptorNPC::LeapAttack( void )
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
void CUtahraptorNPC::LeapAttackTouch( CBaseEntity *pOther )
{
	if ( !pOther->IsSolid() )
	{
		// Touching a trigger or something.
		return;
	}

	Vector forward;
	AngleVectors( GetLocalAngles(), &forward );
	QAngle qaPunch( 15, random->RandomInt(-5,5), random->RandomInt(-5,5) );
	
	ClawAttack( GetClawAttackRange(), (sk_utahraptor_dmg.GetFloat() * 2), qaPunch, forward * 500, RAPTOR_BLOOD_BOTH_HANDS );

	SetTouch( NULL );

	if ( pOther->IsPlayer() )
	{
		//Fire the game event telling everyone listening that the player is pinned.
		//Msg("Setting the pinned variable in Utahraptor.\n");
		//CHL2_Player *pPlayer = dynamic_cast<CHL2_Player*>(pOther);
		//EHANDLE hPlayer = pPlayer;
		//pPlayer->SetObserverTarget( hPlayer );
		//pPlayer->StartObserverMode( OBS_MODE_CHASE );
		
		//pPlayer->SetPinned( true );
		//pPlayer->SetMoveType( MOVETYPE_NONE );
	}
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
CBaseEntity *CUtahraptorNPC::ClawAttack( float flDist, int iDamage, QAngle &qaViewPunch, Vector &vecVelocityPunch, int BloodOrigin  )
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
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), 30 );
				break;

			case RAPTOR_BLOOD_RIGHT_HAND:
				if( GetAttachment( "blood_right", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), 30 );
				break;

			case RAPTOR_BLOOD_BOTH_HANDS:
				if( GetAttachment( "blood_left", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), 30 );

				if( GetAttachment( "blood_right", vecBloodPos ) )
					SpawnBlood( vecBloodPos, g_vecAttackDir, pHurt->BloodColor(), 30 );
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

int	CUtahraptorNPC::OnTakeDamage_Alive( const CTakeDamageInfo &info ) 
{
	CTakeDamageInfo dInfo = info;
	EmitSound( "Raptor.Pain" );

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

//-----------------------------------------------------------------------------
//  Purpose:  Searches all AIs and returns the nearest "npc_raptor"
//-----------------------------------------------------------------------------
CRaptorNPC* CUtahraptorNPC::FindNearestRaptor( void )
{
	CAI_BaseNPC **ppAIs = g_AI_Manager.AccessAIs();

	CRaptorNPC *pMyPrey = NULL;

	int nAIs = g_AI_Manager.NumAIs();
	int nearestDist = 20000;  //Set to some arbitrarily high number, get a constant in here for crying out loud

	for ( int i =0; i < nAIs; i++ ) //look through all the AIs and check each
	{
		CAI_BaseNPC *pNPC = ppAIs[i]; 
		if ( !pNPC )
			continue;

		//Msg("Class names:%s\n", pNPC->GetClassname() );
		if ( ( strcmp( pNPC->GetClassname(), "npc_raptor" ) == 0 ) &&
			pNPC->IsAlive() )
		{
			Msg("Found raptor.\n");
			float dist = UTIL_DistApprox( this->GetAbsOrigin(), pNPC->GetAbsOrigin() );

			if ( dist < nearestDist )
			{
				//Msg("Setting a raptor as my prey.\n");
				nearestDist = dist;
				pMyPrey = dynamic_cast<CRaptorNPC*>(pNPC);
			}
		}
	}

	return pMyPrey;  //This will be NULL if we didn't find any raptors
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
float CUtahraptorNPC::GetHitgroupDamageMultiplier( int iHitGroup, const CTakeDamageInfo &info )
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
int	CUtahraptorNPC::SelectSchedule( void )
{			
		switch( m_NPCState )
		{
		case NPC_STATE_NONE:
			return SCHED_IDLE_STAND;

		case NPC_STATE_COMBAT:

				if( HasCondition( COND_CAN_MELEE_ATTACK1 ) ) return SCHED_UTAHRAPTOR_MELEE_ATTACK1;

				if( HasCondition( COND_CAN_RANGE_ATTACK1 ) ) 
				{
					return SCHED_UTAHRAPTOR_RANGE_ATTACK1;
				}

				//if( HasCondition( COND_ENEMY_UNREACHABLE ) )
				//{
					return SelectUnreachableSchedule();
				//}

				if( HasCondition( COND_LOST_ENEMY ) ) return SCHED_UTAHRAPTOR_WANDER;

				if( HasCondition( COND_NEW_ENEMY ) && GetEnemy() ) return SCHED_UTAHRAPTOR_CHASE_ENEMY;

				if( HasCondition( COND_SEE_ENEMY ) && GetEnemy() ) return SCHED_UTAHRAPTOR_CHASE_ENEMY;
		}

	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
// Purpose: Our enemy is unreachable. Select a schedule.
//-----------------------------------------------------------------------------
int CUtahraptorNPC::SelectUnreachableSchedule( void )
{
	// First, see if there are any raptors on the map
	m_pMyPrey = FindNearestRaptor();
	if ( m_pMyPrey )
	{
		return SCHED_UTAHRAPTOR_RAPTOR_THROW;
	}
	else
	{/*
		// First, look for objects near ourselves
		PhysicsObjectCriteria_t	criteria;
		criteria.bPreferObjectsAlongTargetVector = false;
		criteria.flNearRadius = (40*12);
		criteria.flRadius = (250*12);
		criteria.flTargetCone = -1.0f;
		criteria.pTarget = GetEnemy();
		criteria.vecCenter = GetAbsOrigin();

		CBaseEntity *pTarget = FindPhysicsObjectTarget( criteria );
		if ( pTarget == NULL && GetEnemy() )
		{
			// Use the same criteria, but search near the target instead of us
			criteria.vecCenter = GetEnemy()->GetAbsOrigin();
			pTarget = FindPhysicsObjectTarget( criteria );
		}

		// If we found one, we'll want to attack it
		if ( pTarget )
		{
			m_hPhysicsTarget = pTarget;
			SetCondition( COND_ANTLIONGUARD_PHYSICS_TARGET );
			m_vecPhysicsTargetStartPos = m_hPhysicsTarget->WorldSpaceCenter();
			
			// Tell any squadmates I'm going for this item so they don't as well
			if ( GetSquad() != NULL )
			{
				GetSquad()->BroadcastInteraction( g_interactionAntlionGuardFoundPhysicsObject, (void *)((CBaseEntity *)m_hPhysicsTarget), this );
			}

			return SCHED_ANTLIONGUARD_PHYSICS_ATTACK;
		}

		// Deal with a visible player
		if ( HasCondition( COND_SEE_ENEMY ) )
		{
			// Roar at the player as show of frustration
			if ( m_flNextRoarTime < gpGlobals->curtime )
			{
				m_flNextRoarTime = gpGlobals->curtime + RandomFloat( 20,40 );
				return SCHED_ANTLIONGUARD_ROAR;
			}

			// If we're under attack, then let's leave for a bit
			if ( GetEnemy() && HasCondition( COND_HEAVY_DAMAGE ) )
			{
				Vector dir = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
				VectorNormalize(dir);

				GetMotor()->SetIdealYaw( -dir );
				
				return SCHED_ANTLIONGUARD_TAKE_COVER_FROM_ENEMY;
			}
		}

		// If we're too far away, try to close distance to our target first
		float flDistToEnemySqr = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr();
		if ( flDistToEnemySqr > Square( 100*12 ) )
			return SCHED_ANTLIONGUARD_CHASE_ENEMY_TOLERANCE;

		// Fire that we're unable to reach our target!
		if ( GetEnemy() && GetEnemy()->IsPlayer() )
		{
			m_OnLostPlayer.FireOutput( this, this );
		}

		m_OnLostEnemy.FireOutput( this, this );
		GetEnemies()->MarkAsEluded( GetEnemy() );

		// Move randomly for the moment
		return SCHED_ANTLIONGUARD_CANT_ATTACK;
		*/
		return SCHED_UTAHRAPTOR_WANDER;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Translates schedules...obviously.
//
//
// Output :
//-----------------------------------------------------------------------------
int	CUtahraptorNPC::TranslateSchedule( int scheduleType )
{

	switch( scheduleType )
	{
		case SCHED_CHASE_ENEMY:
			return SCHED_UTAHRAPTOR_CHASE_ENEMY;

		case SCHED_MELEE_ATTACK1:
			return SCHED_UTAHRAPTOR_MELEE_ATTACK1;

		case SCHED_IDLE_WANDER:
			return SCHED_UTAHRAPTOR_WANDER;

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
				return SCHED_UTAHRAPTOR_RANGE_ATTACK1;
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
void CUtahraptorNPC::GatherEnemyConditions( CBaseEntity *pEnemy )
{
	BaseClass::GatherEnemyConditions( pEnemy );
}
//-----------------------------------------------------------------------------
// Purpose: Gathers conditions.
//
//
// Output :
//-----------------------------------------------------------------------------
void CUtahraptorNPC::GatherConditions()
{
	BaseClass::GatherConditions();


}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
#define RAPTOR_MINLEAP			300
#define RAPTOR_MAXLEAP			500
float CUtahraptorNPC::InnateRange1MaxRange( void ) 
{ 
	return RAPTOR_MAXLEAP; 
}
//-----------------------------------------------------------------------------
// Purpose: See if I can make my leaping attack!!
//
//
//-----------------------------------------------------------------------------
int CUtahraptorNPC::RangeAttack1Conditions( float flDot, float flDist )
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
void CUtahraptorNPC::StartTask( const Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_RANGE_ATTACK1:
		{
		// Make melee attacks impossible until we land!
		m_flNextMeleeAttack = gpGlobals->curtime + 60;
		SetTouch( &CUtahraptorNPC::LeapAttackTouch );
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

	case TASK_UTAHRAPTOR_RAPTOR_CALL:
		{
			Vector target, facing;
			AngleVectors( GetAbsAngles(), &facing );
			target = ( GetAbsOrigin() + (facing * RAPTOR_CENTER) );
			if ( m_pMyPrey )
			{
				m_pMyPrey->ReportToUtahraptor( dynamic_cast<CAI_BaseNPC*>(this), target );
			}

			SetActivity( ACT_IDLE );
			TaskComplete();
		}
		break;
	case TASK_UTAHRAPTOR_WAIT_FOR_RAPTOR:
		{
			if ( m_pMyPrey )
			{
				//Msg("Testing if raptor reached me.\n");
				if ( m_pMyPrey->ReachedUtahraptor() )
					TaskComplete();
			}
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
void CUtahraptorNPC::BuildScheduleTestBits( void )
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
void CUtahraptorNPC::RunTask( const Task_t *pTask )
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

	case TASK_UTAHRAPTOR_WAIT_FOR_RAPTOR:
		{
			if ( m_pMyPrey )
			{
				//Msg("Testing if raptor reached me.\n");
				if ( m_pMyPrey->ReachedUtahraptor() )
					TaskComplete();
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
Class_T	CUtahraptorNPC::Classify( void )
{
	return	CLASS_ZOMBIE;
}

AI_BEGIN_CUSTOM_NPC( npc_utahraptor, CUtahraptorNPC )

	DECLARE_ANIMEVENT( AE_UTAHRAPTOR_ATTACK_RIGHT )
	DECLARE_ANIMEVENT( AE_UTAHRAPTOR_ATTACK_LEFT )
	DECLARE_ANIMEVENT( AE_UTAHRAPTOR_LEAP )
	DECLARE_ANIMEVENT( AE_UTAHRAPTOR_GALLOP_LEFT )
	DECLARE_ANIMEVENT( AE_UTAHRAPTOR_GALLOP_RIGHT )
	DECLARE_ANIMEVENT( AE_UTAHRAPTOR_STEP_LEFT )
	DECLARE_ANIMEVENT( AE_UTAHRAPTOR_STEP_RIGHT )
	DECLARE_ANIMEVENT( AE_UTAHRAPTOR_GRAB )
	DECLARE_ANIMEVENT( AE_UTAHRAPTOR_TOSS )

	DECLARE_TASK( TASK_UTAHRAPTOR_CHARGE )
	DECLARE_TASK( TASK_UTAHRAPTOR_RAPTOR_CALL )
	DECLARE_TASK( TASK_UTAHRAPTOR_RAPTOR_THROW )
	DECLARE_TASK( TASK_UTAHRAPTOR_WAIT_FOR_RAPTOR )

	DECLARE_CONDITION( COND_UTAHRAPTOR_CAN_THROW_ATTACK )

	DECLARE_ACTIVITY( ACT_UTAHRAPTOR_CHARGE_START )
	DECLARE_ACTIVITY( ACT_UTAHRAPTOR_CHARGE_RUN )
	DECLARE_ACTIVITY( ACT_UTAHRAPTOR_CHARGE_STOP )
	DECLARE_ACTIVITY( ACT_UTAHRAPTOR_CHARGE_CRASH )
	DECLARE_ACTIVITY( ACT_UTAHRAPTOR_SUMMON )
	DECLARE_ACTIVITY( ACT_UTAHRAPTOR_LAND_PIN )
	DECLARE_ACTIVITY( ACT_UTAHRAPTOR_RAPTOR_WAIT )
	DECLARE_ACTIVITY( ACT_UTAHRAPTOR_GRAB_CENTER )
	DECLARE_ACTIVITY( ACT_UTAHRAPTOR_CARRY_THROW )

	DEFINE_SCHEDULE
	(
		SCHED_UTAHRAPTOR_CHASE_ENEMY,

		"	Tasks"
		//"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_RAPTOR_ANGRY"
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
	)

	DEFINE_SCHEDULE
	(
		SCHED_UTAHRAPTOR_MELEE_ATTACK1,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_ANNOUNCE_ATTACK		1"  //1 = primary attack
		"		TASK_MELEE_ATTACK1			0"
		//"		TASK_SET_SCHEDULE			SCHEDULE:SCHED_RAPTOR_RUN_PAST_ENEMY"
		""
		"	Interrupts"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_CLUBBED_ONGROUND"
	)

	DEFINE_SCHEDULE
	(
		SCHED_UTAHRAPTOR_WANDER,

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
	)

	DEFINE_SCHEDULE
	(
		SCHED_UTAHRAPTOR_RANGE_ATTACK1,

		"	Tasks"
		//"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_RAPTOR_ANGRY"  //Angry because I hit something!!
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_RANGE_ATTACK1"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_GLIDE"
		"		TASK_RANGE_ATTACK1		 		0"
		//"		TASK_WAIT						0.1"
		"		TASK_PLAY_SEQUENCE				ACTIVITY:ACT_UTAHRAPTOR_LAND_PIN"
		"	"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_UTAHRAPTOR_RAPTOR_THROW,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE				Activity:ACT_UTAHRAPTOR_SUMMON"
		"		TASK_FACE_ENEMY					0"
		"		TASK_UTAHRAPTOR_RAPTOR_CALL		0"
		"		TASK_UTAHRAPTOR_WAIT_FOR_RAPTOR 0"
		"		TASK_PLAY_SEQUENCE				Activity:ACT_UTAHRAPTOR_GRAB_CENTER"
		"		TASK_FACE_ENEMY					0"
		"		TASK_PLAY_SEQUENCE				Activity:ACT_UTAHRAPTOR_CARRY_THROW"
		"	"
		"	Interrupts"
	)

AI_END_CUSTOM_NPC()