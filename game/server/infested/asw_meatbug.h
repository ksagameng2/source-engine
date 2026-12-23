#ifndef _INCLUDED_ASW_MEATBUG_H
#define _INCLUDED_ASW_MEATBUG_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien.h"
#include "ai_blended_movement.h"
#include "util_shared.h"
#include "ai_speech.h"


//typedef CAI_BlendingHost< CAI_BehaviorHost<CASW_BlendedAlien> > CAI_DroneBase;

// Pass these to claw attack so we know where to draw the blood.
#define MEATBUG_BLOOD_LEFT_HAND		0
#define MEATBUG_BLOOD_RIGHT_HAND		1
#define MEATBUG_BLOOD_BOTH_HANDS		2
#define MEATBUG_BLOOD_BITE			3

//class CASW_Door;
//class CASW_Drone_Movement;
//class CASW_Parasite;


class CASW_Meatbug : public CAI_ExpresserHostWithData<CASW_BlendedAlien, CAI_Expresser>
{
public:

	DECLARE_CLASS( CASW_Meatbug, CAI_ExpresserHostWithData  );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	// Initialization and ID.
	CASW_Meatbug();
	void Spawn();
	void Precache();
	Class_T	Classify( void ) { return (Class_T) CLASS_ASW_MEATBUG; }

	// AI Overrides.
	virtual int SelectDeadSchedule();
	virtual void BuildScheduleTestBits();

	// Think.
	virtual void NPCThink();
	virtual void OnRangeAttack1( void );

	// Combat & Damage.
	virtual bool IsHeavyDamage( const CTakeDamageInfo &info );
	virtual int OnTakeDamage_Alive( const CTakeDamageInfo &info );

	void showDamageState();

	// Utility.
	float GetIdealAccel() const;
	float MaxYawSpeed();

	Activity GetFlinchActivity( bool bHeavyDamage, bool bGesture ) { return ACT_FLINCH_PHYSICS; };

protected:

	DEFINE_CUSTOM_AI;

	// Motives/Conditions.
	virtual void OverrideCombatConditions();

private:

	void UpdateHitTimer( float flDamage );

private:

	float m_flHitTimer;
	float m_flNextHitTime;
	int m_nHitCount;
	float m_flHealthPercent;
	int m_iDamageState;
	float m_flNextShootTime;
	float m_flLastShootTime;
};

#endif	//_INCLUDED_ASW_MEATBUG_H
