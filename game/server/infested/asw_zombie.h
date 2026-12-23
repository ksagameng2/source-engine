#ifndef _INCLUDED_ASW_ZOMBIE_H
#define _INCLUDED_ASW_ZOMBIE_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien.h"
#include "ai_blended_movement.h"
#include "util_shared.h"

//typedef CAI_BlendingHost< CAI_BehaviorHost<CASW_BlendedAlien> > CAI_DroneBase;

#define ZOMBIE_MELEE_REACH	55

// Pass these to claw attack so we know where to draw the blood.
#define ZOMBIE_BLOOD_LEFT_HAND		0
#define ZOMBIE_BLOOD_RIGHT_HAND		1
#define ZOMBIE_BLOOD_BOTH_HANDS		2
#define ZOMBIE_BLOOD_BITE			3

//class CASW_Door;
//class CASW_Drone_Movement;
//class CASW_Parasite;

class CASW_Zombie : public CASW_BlendedAlien
{
public:

	DECLARE_CLASS( CASW_Zombie, CASW_BlendedAlien  );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	void Spawn();
	void Precache();
	float GetIdealSpeed() const;
	float GetIdealAccel( ) const;
	float MaxYawSpeed( void );

	Class_T		Classify( void ) { return CLASS_ZOMBIE; }

	virtual bool OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval );
	virtual int SelectSchedule();
	virtual int SelectDeadSchedule();
	virtual void BuildScheduleTestBits();
	virtual bool ShouldGib( const CTakeDamageInfo &info );
	Activity		NPC_TranslateActivity( Activity eNewActivity );
	virtual int TranslateSchedule( int scheduleType );
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual int OnTakeDamage_Alive( const CTakeDamageInfo &info );

	virtual void WeaponHitBleed( const Vector &pos, const Vector &dir, int amount );
	virtual void MeleeBleed(CTakeDamageInfo* info);

	virtual CBaseEntity *ClawAttack( float flDist, int iDamage, QAngle &qaViewPunch, Vector &vecVelocityPunch, int BloodOrigin );

	virtual float GetClawAttackRange() const { return ZOMBIE_MELEE_REACH; }
	virtual int RangeAttack1Conditions ( float flDot, float flDist ) { return( 0 ); }
	virtual bool FCanCheckAttacks();
	virtual void HandleAnimEvent( animevent_t *pEvent );

	// sounds
	virtual void PainSound( const CTakeDamageInfo &info );
	virtual void AlertSound();
	virtual void DeathSound( const CTakeDamageInfo &info );
	virtual void AttackSound();
	virtual void AttackHitSound( void );
	virtual void AttackMissSound( void );
	virtual void IdleSound();
	virtual void PoundSound();
	virtual bool ShouldPlayIdleSound( void ) { return false; }
	virtual void FootstepSound( bool fRightFoot );
	virtual void FootscuffSound( bool fRightFoot );
	
	virtual bool IsHeavyDamage( const CTakeDamageInfo &info );

	float m_fGibTime;
		
	static float s_fNextPainSoundTime;

protected:
	DEFINE_CUSTOM_AI;
};

//=========================================================
// schedules
//=========================================================
enum
{
	SCHED_ZOMBIE_CHASE_ENEMY = LAST_ASW_ALIEN_SHARED_SCHEDULE,
	SCHED_ZOMBIE_WANDER_MEDIUM,	// medium range wandering behavior.
	SCHED_ZOMBIE_WANDER_FAIL,
	SCHED_ZOMBIE_WANDER_STANDOFF,
	SCHED_ZOMBIE_MELEE_ATTACK1,
	SCHED_ZOMBIE_POST_MELEE_WAIT,

	LAST_BASE_ZOMBIE_SCHEDULE,
};

//=========================================================
// tasks
//=========================================================
enum 
{
	TASK_ZOMBIE_DIE = LAST_ASW_ALIEN_SHARED_TASK,
	TASK_ZOMBIE_WAIT_POST_MELEE,

	LAST_BASE_ZOMBIE_TASK,
};


//=========================================================
// Zombie conditions
//=========================================================
enum Zombie_Conds
{
	COND_ZOMBIE_CAN_SWAT_ATTACK = LAST_ASW_ALIEN_SHARED_CONDITION,

	LAST_BASE_ZOMBIE_CONDITION,
};

#endif	//_INCLUDED_ASW_ZOMBIE_H
