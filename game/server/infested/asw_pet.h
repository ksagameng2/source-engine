#ifndef _ASW_PET_H
#define _ASW_PET_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_base_flying_bot.h"

class CASW_Marine;
class CASW_Player;
class CASW_Skill_Details;

enum ASW_Pet_Attack_t
{
	PET_ATTACK_NONE,
	PET_ATTACK_SELF_DESTRUCT,
	PET_ATTACK_TARGET_PAINT,
	PET_ATTACK_FOCUS_FIRE,

	NUM_PET_ATTACKS,
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CASW_Pet : public CASW_Base_Flying_Bot
{
	DECLARE_CLASS( CASW_Pet, CASW_Base_Flying_Bot );

public:
	CASW_Pet();

	virtual void	Spawn(void);
	virtual void	Precache();
	virtual void	StopLoopingSounds();

	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	virtual int SelectSchedule();
	virtual int SelectCombatSchedule();
	virtual void GatherConditions();
	virtual void StartTask( const Task_t *pTask );
	int				DrawDebugTextOverlays(void);

	virtual CBaseEntity *BestEnemy();
	virtual bool		ShouldChooseNewEnemy();

	virtual void FireThink();
	virtual bool FireAt( const Vector& vecPos );
	void SetFireInterval( float flInterval ) { m_flFireInterval = flInterval; }
	float GetFireInterval() { return m_flFireInterval; }
	void SetFireDamage( float flDamage ) { m_flFireDamage = flDamage; }
	float GetFireDamage() { return m_flFireDamage; }
	int GetLevel() { return m_iLevel; }
	void SetLevel( int iLevel ) { m_iLevel = iLevel; }
	virtual void MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType );
	const Vector& GetFiringPosition();
	virtual const Vector& GetBulletSpread( void )
	{
		static Vector cone;

		cone = VECTOR_CONE_5DEGREES;

		return cone;
	}

	bool PetCommand( const char *pszCommand, const char *pszOptions, CASW_Skill_Details *pSkill, int iSkillPoints, CBaseEntity *pTargetEnt, const Vector &vecTargetPos );
	CASW_Marine *GetMarine();
	CASW_Player *GetCommander();

	void OnMarineAttackedAlien( CBaseEntity *pAlien ) { m_hLastEnemyMarineAttacked = pAlien; m_flLastEnemyAttackedTime = gpGlobals->curtime; }
	void OnMarineFired( const Vector& vecImpactPos, float flFireInterval ) { m_vecLastMarineShootPos = vecImpactPos; m_flLastMarineShootTime = gpGlobals->curtime; m_flFireCopyTime = flFireInterval + 0.5f; }
	EHANDLE m_hLastEnemyMarineAttacked;
	float m_flLastEnemyAttackedTime;
	Vector m_vecLastMarineShootPos;
	float m_flLastMarineShootTime;
	float m_flFireCopyTime;

	virtual void		MoveToDivebomb(float flInterval);
	Vector m_vecDivebombPos;
	float m_flSelfDestructRadius;
	int m_iSelfDestructDamage;

	virtual void ClearPetAttacks();
	ASW_Pet_Attack_t m_nAttackType;
	float m_flPetAttackEndTime;

	// target painting
	void SetPaintTarget( CBaseEntity *pEnt );
	EHANDLE m_hDesiredPaintTarget;
	CNetworkHandle( CBaseEntity, m_hPaintTarget );

	// focus fire
	EHANDLE m_hDesiredFocusFireTarget;

protected:
	DEFINE_CUSTOM_AI;

	// Custom interrupt conditions
	enum
	{
		COND_TOO_FAR_FROM_MARINE = BaseClass::NEXT_CONDITION,
		COND_WAY_TOO_FAR_FROM_MARINE,

		NEXT_CONDITION,
	};

	// Custom schedules
	enum
	{
		SCHED_PET_FOLLOW_MARINE = BaseClass::NEXT_SCHEDULE,
		SCHED_PET_ATTACK,

		NEXT_SCHEDULE,
	};

	// Custom tasks
	enum
	{
		TASK_PET_SET_FOLLOW_MARINE = BaseClass::NEXT_TASK,

		NEXT_TASK,
	};

	float m_flFireInterval;
	float m_flFireDamage;
	float m_flFocusFireInterval;
	float m_iFocusFireShots;
	float m_flTargetPaintDamageScale;

	int m_iLevel;
};

#endif // _ASW_PET_H
