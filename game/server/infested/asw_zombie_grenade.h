#ifndef _INCLUDED_ASW_ZOMBIE_GRENADE_H
#define _INCLUDED_ASW_ZOMBIE_GRENADE_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_zombie.h"
#include "util_shared.h"

#define ZOMBIE_GRENADE_MELEE_REACH	55

class CASW_ZombieGrenade : public CASW_Zombie
{
public:

	DECLARE_CLASS( CASW_ZombieGrenade, CASW_Zombie  );
	DECLARE_DATADESC();
	
	void Spawn();
	void Precache();

	virtual void HandleAnimEvent( animevent_t *pEvent );

	Class_T		Classify( void ) { return CLASS_COMBINE; }
	
	// sounds
	virtual void PainSound( const CTakeDamageInfo &info );
	virtual void AlertSound();
	virtual void DeathSound( const CTakeDamageInfo &info );
	virtual void AttackSound();
	virtual void IdleSound();
	virtual void FootscuffSound( bool fRightFoot );

	virtual void PrescheduleThink( void );
	virtual void OnScheduleChange ( void );
	virtual int SelectSchedule( void );
	virtual void BuildScheduleTestBits( void );
	virtual int TranslateSchedule( int scheduleType );

	virtual void RunTask( const Task_t *pTask );
	
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr );
	virtual int  MeleeAttack1Conditions( float flDot, float flDist );

	void GatherGrenadeConditions( void );

	virtual Activity NPC_TranslateActivity( Activity baseAct );

	bool AllowedToSprint( void );
	void Sprint( bool bMadSprint = false );
	void StopSprint( void );

	void DropGrenade( Vector vDir );

	bool IsSprinting( void ) { return m_flSprintTime > gpGlobals->curtime;	}
	bool HasGrenade( void ) { return m_hGrenade != NULL; }

private:
	DEFINE_CUSTOM_AI;

private:

	float	m_flSprintTime;
	float	m_flSprintRestTime;

	float	m_flSuperFastAttackTime;
	float   m_flGrenadePullTime;
	
	int		m_iGrenadeCount;

	EHANDLE	m_hGrenade;
};

//=========================================================
// conditions
//=========================================================
enum
{
	COND_ZOMBIE_GRENADE = LAST_BASE_ZOMBIE_CONDITION,
};

//=========================================================
// schedules
//=========================================================
enum	
{
	SCHED_ZOMBIE_PULL_GRENADE = LAST_BASE_ZOMBIE_SCHEDULE,
};

#endif	//_INCLUDED_ASW_ZOMBIE_GRENADE_H
