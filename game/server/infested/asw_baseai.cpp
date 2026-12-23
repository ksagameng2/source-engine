//====== Copyright © 1996-2009, Valve Corporation, All rights reserved. =======//
//
// Purpose:	Alien Swarm Base AI
//
//=============================================================================//
#include "cbase.h"
#include "asw_baseai.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Server network table.
IMPLEMENT_SERVERCLASS_ST( CASW_BaseAI, DT_ASW_BaseAI )
END_SEND_TABLE()

// Data description.
BEGIN_DATADESC( CASW_BaseAI )
END_DATADESC()


//-----------------------------------------------------------------------------
// Purpose: Constructor.
//-----------------------------------------------------------------------------
CASW_BaseAI::CASW_BaseAI()
{
}


//-----------------------------------------------------------------------------
// Purpose: Destructor.
//-----------------------------------------------------------------------------
CASW_BaseAI::~CASW_BaseAI()
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_BaseAI::InitAI()
{
	// Defaults taken from CAI_BaseNPC.
	meleeAttack1.Init( 0.0f, 64.0f, 0.7f, false );
	meleeAttack2.Init( 0.0f, 64.0f, 0.7f, false );
	rangeAttack1.Init( 64.0f, 786.0f, 0.5f, false );
	rangeAttack2.Init( 64.0f, 512.0f, 0.5f, false );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_BaseAI::GatherConditions()
{
	BaseClass::GatherConditions();
	MotiveConditionOverrides();
}


//-----------------------------------------------------------------------------
// Purpose:
// NOTE: I removed the ON_GROUND check for Alien Swarm.  Do we need to put it 
//	back?
//-----------------------------------------------------------------------------
int	CASW_BaseAI::MeleeAttack1Conditions( float flDot, float flDist )
{
	// Should we even check this condition?
	if ( !meleeAttack1.m_bCheck )
		return COND_NONE;

	// Check range.
	if ( flDist < meleeAttack1.m_flMinDist )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > meleeAttack1.m_flMaxDist )
		return COND_TOO_FAR_TO_ATTACK;

	// Check facing.
	if ( meleeAttack1.m_flDotAngle != COMBAT_COND_NO_FACING_CHECK )
	{
		if ( flDot < meleeAttack1.m_flDotAngle )
			return COND_NOT_FACING_ATTACK;
	}

	return COND_CAN_MELEE_ATTACK1;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CASW_BaseAI::MeleeAttack2Conditions( float flDot, float flDist )
{
	// Should we even check this condition?
	if ( !meleeAttack2.m_bCheck )
		return COND_NONE;

	// Check ranges.
	if ( flDist < meleeAttack2.m_flMinDist )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > meleeAttack2.m_flMaxDist )
		return COND_TOO_FAR_TO_ATTACK;

	// Check facing.
	if ( meleeAttack1.m_flDotAngle != COMBAT_COND_NO_FACING_CHECK )
	{
		if ( flDot < meleeAttack2.m_flDotAngle )
			return COND_NOT_FACING_ATTACK;
	}

	return COND_CAN_MELEE_ATTACK2;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CASW_BaseAI::RangeAttack1Conditions ( float flDot, float flDist )
{
	// Should we even check this condition?
	if ( !rangeAttack1.m_bCheck )
		return COND_NONE;

	// Check ranges.
	if ( flDist < rangeAttack1.m_flMinDist )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > rangeAttack1.m_flMaxDist )
		return COND_TOO_FAR_TO_ATTACK;

	// Check facing.
	if ( meleeAttack1.m_flDotAngle != COMBAT_COND_NO_FACING_CHECK )
	{
		if ( flDot < rangeAttack1.m_flDotAngle )
			return COND_NOT_FACING_ATTACK;
	}

	return COND_CAN_RANGE_ATTACK1;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CASW_BaseAI::RangeAttack2Conditions ( float flDot, float flDist )
{
	// Should we even check this condition?
	if ( !rangeAttack2.m_bCheck )
		return COND_NONE;

	// Check ranges.
	if ( flDist < rangeAttack2.m_flMinDist )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > rangeAttack2.m_flMaxDist )
		return COND_TOO_FAR_TO_ATTACK;

	// Check facing.
	if ( meleeAttack1.m_flDotAngle != COMBAT_COND_NO_FACING_CHECK )
	{
		if ( flDot < rangeAttack2.m_flDotAngle )
			return COND_NOT_FACING_ATTACK;
	}

	return COND_CAN_RANGE_ATTACK2;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_BaseAI::SetMotive( ASWMotive_t nMotive, const Vector &vecPosition, CBaseEntity *pObject )
{
	// Set motive data.
	m_MotiveData.m_nMotive = nMotive;
	m_MotiveData.m_vecPosition = vecPosition;

	if ( pObject )
	{
		m_MotiveData.m_hObject = pObject;
	}

	// Force update the AI think.
	ForceDecisionThink();	
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_BaseAI::MotiveConditionOverrides()
{
	// Modify the combat conditions.
	if ( GetMotive()->HasFlags( ASW_MOTIVE_FLAGS_MODIFY_COMBAT ) )
	{
		OverrideCombatConditions();
	}

	// Ignore enemies...
	if ( GetMotive()->HasFlags( ASW_MOTIVE_FLAGS_IGNORE_ENEMIES ) )
	{
		ClearEnemyConditions();
	}
}


//-----------------------------------------------------------------------------
// Purpose: We want to ignore enemies - clear enemy conditions.  This is 
//	pretty brute force, but....
//-----------------------------------------------------------------------------
void CASW_BaseAI::ClearEnemyConditions()
{
	ClearCondition( COND_CAN_MELEE_ATTACK1 );
	ClearCondition( COND_CAN_MELEE_ATTACK2 );
	ClearCondition( COND_CAN_RANGE_ATTACK1 );
	ClearCondition( COND_CAN_RANGE_ATTACK2 );
	ClearCondition( COND_ENEMY_DEAD );
	ClearCondition( COND_HEAR_BULLET_IMPACT );
	ClearCondition( COND_HEAR_COMBAT );
	ClearCondition( COND_HEAR_DANGER );
	ClearCondition( COND_HEAR_PHYSICS_DANGER );
	ClearCondition( COND_NEW_ENEMY );
	ClearCondition( COND_PROVOKED );
	ClearCondition( COND_SEE_ENEMY );
	ClearCondition( COND_SEE_FEAR );
	ClearCondition( COND_SMELL );
	ClearCondition( COND_HEAVY_DAMAGE );
	ClearCondition( COND_LIGHT_DAMAGE );
	ClearCondition( COND_RECEIVED_ORDERS );
}
