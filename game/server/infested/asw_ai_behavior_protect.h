//====== Copyright © 1996-2009, Valve Corporation, All rights reserved. =======//
//
// Purpose:	Protection AI Behavior
//
//=============================================================================//
#ifndef ASW_AI_BEHAVIOR_PROTECT_H
#define ASW_AI_BEHAVIOR_PROTECT_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_ai_behavior.h"

class CAI_ASW_ProtectBehavior : public CAI_ASW_Behavior
{
	DECLARE_CLASS( CAI_ASW_ProtectBehavior, CAI_ASW_Behavior );

public:

	// Constructor
	CAI_ASW_ProtectBehavior();

	// Names and Id.
	virtual BehaviorClass_T	Classify( void ) { return ( BehaviorClass_T )BEHAVIOR_CLASS_PROTECT; }
	static	const char *GetClassName() { return "behavior_protect"; }
	virtual const char *GetClassNameV() { return GetClassName(); }
	virtual const char *GetName() {	return "Protect"; }

	// Init.
	virtual bool KeyValue( const char *szKeyName, const char *szValue );
	virtual void Precache( void );
	virtual void Init();

	// Schedules.
	virtual bool CanSelectSchedule();
	virtual int SelectSchedule();

	// Tasks.
	virtual void StartTask( const Task_t *pTask );
	virtual void RunTask( const Task_t *pTask );

	// Conditions.
	virtual void GatherConditionsNotActive();

	// Protection data.
	void SetProtectPosition( const Vector &vecPosition )	{ m_vecProtectPoint = vecPosition; m_bSomethingToProtect = true; }
	const Vector &GetProtectPosition() const				{ return m_vecProtectPoint; }
	void SetProtectDistance( float flDistance )				{ m_flProtectDist = flDistance; m_flProtectDistSqr = ( flDistance * flDistance ); }
	float GetProtectDistance()								{ return m_flProtectDist; }

	enum
	{
 		SCHED_PROTECT_MOVE_TO_PROTECTION_SPOT = BaseClass::NEXT_SCHEDULE,		
 		NEXT_SCHEDULE,
 
 		TASK_PROTECT_SET_PATH = BaseClass::NEXT_TASK,
 		NEXT_TASK,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:

	Vector m_vecProtectPoint;					// The point we are protecting.
	float m_flProtectDist;						// Protection range.
	float m_flProtectDistSqr;					// Protection range squared for faster testing.
	bool m_bSomethingToProtect;					// Do we currently have something to protect.

	DECLARE_DATADESC();
};

#endif // ASW_AI_BEHAVIOR_PROTECT_H

