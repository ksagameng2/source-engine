#ifndef _INCLUDED_ASW_SHIELDBUG_H
#define _INCLUDED_ASW_SHIELDBUG_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien_shover.h"

//typedef CAI_BlendingHost< CASW_Alien_Shover > CASW_Shieldbug_Base;
typedef CASW_Alien_Shover CASW_Shieldbug_Base;

class CASW_Shieldbug : public CASW_Shieldbug_Base
{
	DECLARE_CLASS( CASW_Shieldbug, CASW_Shieldbug_Base );
public:
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();
	CASW_Shieldbug();
	virtual ~CASW_Shieldbug();

	void Spawn();
	void Precache();
	virtual void NPCThink();
	virtual float GetMovementSpeedModifier();
	float GetIdealAccel( ) const;
	float GetSequenceGroundSpeed( int iSequence );
	int MeleeAttack1Conditions( float flDot, float flDist );
	int MeleeAttack2Conditions ( float flDot, float flDist );
	void MeleeAttack( float distance, float damage, QAngle &viewPunch, Vector &shove );
	float MaxYawSpeed( void );
	void HandleAnimEvent( animevent_t *pEvent );	
	Class_T		Classify( void ) { return (Class_T) CLASS_ASW_SHIELDBUG; }	
	//bool CorpseGib( const CTakeDamageInfo &info );
	void BuildScheduleTestBits( void );
	void GatherEnemyConditions( CBaseEntity *pEnemy );
	void StartTask(const Task_t *pTask);
	void RunTask( const Task_t *pTask );
	int SelectSchedule();
	int TranslateSchedule( int scheduleType );
	bool OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval );
	void SetTurnActivity();	
	virtual bool ShouldLeaveDefending();
	float m_fNextHeadhitAttack;
	float m_fLastHurtTime;
	virtual int DrawDebugTextOverlays();

	Activity TranslateActivity( Activity baseAct, Activity *pIdealWeaponActivity );

	virtual void PrescheduleThink();
	virtual void PainSound( const CTakeDamageInfo &info );
	virtual void AlertSound();
	virtual void DeathSound( const CTakeDamageInfo &info );
	virtual void AttackSound();
	virtual void IdleSound();

	bool m_bDefending;
	float m_fNextFlinchTime;
	virtual bool CanFlinch();
	virtual void StudioFrameAdvance();
	virtual int OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual bool BlockedDamage( const Vector &vecDamagePos, Vector &sparkNormal );
	virtual bool CanIgnite( CBaseEntity *pAttacker, const Vector &vecBurnDamagePos );
	virtual void TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr );
	virtual void Bleed( const CTakeDamageInfo &info, const Vector &vecPos, const Vector &vecDir, trace_t *ptr );
	void CheckForShieldbugHint( const CTakeDamageInfo &info );

	virtual float GetMaxShoverObjectMass() { return 200.0f; }

	float m_fMarineBlockCounter;
	float m_fLastMarineBlockTime;

	static float s_fNextSpottedChatterTime;

	CNetworkVar( bool, m_bMeleeAttacking );

protected:
	DEFINE_CUSTOM_AI;
};

enum
{
	SCHED_SHIELDBUG_FLINCH_LEFT = LAST_ASW_ALIEN_SHOVER_SHARED_SCHEDULE,
	SCHED_SHIELDBUG_FLINCH_RIGHT = LAST_ASW_ALIEN_SHOVER_SHARED_SCHEDULE+1,	
	SCHED_ASW_SHIELDBUG_MELEE_ATTACK1 = LAST_ASW_ALIEN_SHOVER_SHARED_SCHEDULE+2,
	SCHED_ASW_SHIELDBUG_MELEE_ATTACK2 = LAST_ASW_ALIEN_SHOVER_SHARED_SCHEDULE+3,
	LAST_ASW_SHIELDBUG_SHARED_SCHEDULE,
};

//enum 
//{
	//TASK_SHIELDBUG_FLINCH = LAST_ASW_ALIEN_SHARED_TASK,	
	//LAST_ASW_SHIELDBUG_SHARED_TASK,
//};

#endif // _INCLUDED_ASW_SHIELDBUG_H
