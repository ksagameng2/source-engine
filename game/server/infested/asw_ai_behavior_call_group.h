//====== Copyright © 1996-2009, Valve Corporation, All rights reserved. =======//
//
// Purpose:	Call Group AI Behavior
//
//=============================================================================//
#ifndef ASW_AI_BEHAVIOR_CALL_GROUP_H
#define ASW_AI_BEHAVIOR_CALL_GROUP_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_ai_behavior.h"

class CAI_ASW_CallGroupBehavior : public CAI_ASW_Behavior
{
	DECLARE_CLASS( CAI_ASW_CallGroupBehavior, CAI_ASW_Behavior );

public:

	// Init/Shutdown.
	CAI_ASW_CallGroupBehavior();
	~CAI_ASW_CallGroupBehavior();

	// Id.
	virtual BehaviorClass_T		Classify( void ) { return ( BehaviorClass_T )BEHAVIOR_CLASS_CALL_GROUP; }
	static	const char			*GetClassName() { return "behavior_call_group"; }
	virtual const char			*GetClassNameV() { return GetClassName(); }
	virtual const char			*GetName() { return "Call Group"; }

	virtual bool	KeyValue( const char *szKeyName, const char *szValue );
	virtual void	Precache( void );

	// Schedules.
	virtual bool	CanSelectSchedule();
	virtual void	OnStartSchedule( int scheduleType );

	enum
	{
		SCHED_CALL_GROUP_SCREAM = BaseClass::NEXT_SCHEDULE,		
		NEXT_SCHEDULE,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

	// Conditions.
	virtual void	GatherConditions( );
	virtual void	GatherConditionsNotActive( );

	enum
	{
		COND_CALL_GROUP_SCREAM = BaseClass::NEXT_CONDITION,	
		NEXT_CONDITION,
	};

	// Tasks.
	virtual void	StartTask( const Task_t *pTask );
	virtual void	RunTask( const Task_t *pTask );

	enum
	{
		TASK_CALL_GROUP_START_SOUND = BaseClass::NEXT_TASK,
		TASK_CALL_GROUP_SPAWN,
		NEXT_TASK,
	};

	// Schedule.
	virtual int		SelectSchedule( );

protected:
	// Conditions.
	virtual void	GatherCommonConditions( );

private:

	float	m_flSeeRadiusSq;
	bool	m_bScreamed;

	DECLARE_DATADESC();
};

#endif // ASW_AI_BEHAVIOR_CALL_GROUP_H


