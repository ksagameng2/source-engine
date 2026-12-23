//====== Copyright © 1996-2009, Valve Corporation, All rights reserved. =======//
//
// Purpose:	Alien Swarm Base AI
//
//=============================================================================//
#ifndef ASW_BASEAI_H
#define ASW_BASEAI_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_basenpc.h"
#include "ai_behavior.h"
#include "asw_shareddefs.h"

//typedef CAI_BlendingHost< CAI_BehaviorHost<CAI_BaseNPC> > CAI_BaseAlienBase;
typedef CAI_BehaviorHost<CAI_BaseNPC> CAI_BaseAlienBase;

#define ASW_MOTIVE_FLAGS_IGNORE_ENEMIES		( 1<<0 )
#define ASW_MOTIVE_FLAGS_MODIFY_COMBAT		( 1<<1 )
//#define ASW_MOTIVE_FLAGS_					( 1<<2 )

#define ASW_MOTIVE_FLAGS_DEBUG_FAILEDTOMOVE		( 1<<0 )

// Motive Data.
struct MotiveData_t
{
	ASWMotive_t	m_nMotive;
	Vector m_vecPosition;
	EHANDLE m_hObject;
	unsigned short m_fFlags;
	unsigned short m_fDebugFlags;

	MotiveData_t()
	{
		m_nMotive = ASW_MOTIVE_NONE;
		m_vecPosition.Init();
		m_hObject = NULL;
		m_fFlags = 0;
		m_fDebugFlags = 0;
	}

	bool HasFlags( unsigned short nFlags )				{ return ( ( m_fFlags & nFlags ) != 0 ); }
	void SetFlags( unsigned short nFlags )				{ m_fFlags |= nFlags; }
	void ClearFlags( unsigned short nFlags )			{ m_fFlags &= ~nFlags; }
	void ResetFlags()									{ m_fFlags = 0; }

	bool HasDebugFlags( unsigned short nFlags )			{ return ( ( m_fDebugFlags & nFlags ) != 0 ); }
	void SetDebugFlags( unsigned short nFlags )			{ m_fDebugFlags |= nFlags; }
	void ClearDebugFlags( unsigned short nFlags )		{ m_fDebugFlags &= ~nFlags; }
	void ResetDebugFlags()								{ m_fDebugFlags = 0; }
};

// Combat Data.
struct CombatConditionData_t 
{
	float m_flMinDist;
	float m_flMaxDist;
	float m_flDotAngle;
	bool m_bCheck;

	CombatConditionData_t()
	{
		m_flMinDist = 0.0f;
		m_flMaxDist = 0.0f;
		m_flDotAngle = 0.0f;
		m_bCheck = false;
	}

	void Init( float flMinDist, float flMaxDist, float flDot, bool bCheck = true )
	{
		m_flMinDist = flMinDist;
		m_flMaxDist = flMaxDist;
		m_flDotAngle = flDot;
		m_bCheck = bCheck;
	}
};

#define COMBAT_COND_NO_FACING_CHECK		-9999.0f

//=============================================================================
//
class CASW_BaseAI : public CAI_BaseAlienBase
{

	DECLARE_CLASS( CASW_BaseAI, CAI_BaseAlienBase );
	DECLARE_SERVERCLASS();

public:

	DECLARE_DATADESC();

	// Constructor/Destructor.
	CASW_BaseAI();
	virtual ~CASW_BaseAI();

	void InitAI();

	// Conditions.
	virtual void GatherConditions();

	virtual int	MeleeAttack1Conditions( float flDot, float flDist );
	virtual int	MeleeAttack2Conditions( float flDot, float flDist );
	virtual int	RangeAttack1Conditions( float flDot, float flDist );
	virtual int	RangeAttack2Conditions( float flDot, float flDist );

	CombatConditionData_t meleeAttack1;
	CombatConditionData_t meleeAttack2;
	CombatConditionData_t rangeAttack1;
	CombatConditionData_t rangeAttack2;

	// Motives.
	virtual void SetMotive( ASWMotive_t nMotive, const Vector &vecPosition, CBaseEntity *pObject = NULL );
	virtual MotiveData_t *GetMotive() 					{ return &m_MotiveData; }
	virtual bool IsMotive( ASWMotive_t nMotive )		{ return ( m_MotiveData.m_nMotive == nMotive ); }

	// Combat.
	virtual bool ShouldStopBeforeMeleeAttack() { return false; }

protected:

	// Motives.
	virtual int SelectMotive()							{ return ASW_MOTIVE_NONE; }
	virtual void MotiveConditionOverrides();
	virtual void OverrideCombatConditions()				{}
	
private:

	// Motives/Conditions.
	void ClearEnemyConditions();

private:

	// Motives.
	MotiveData_t	m_MotiveData;
};

#endif // ASW_BASEAI_H