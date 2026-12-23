//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#ifndef TRIGGER_CATAPULT_H
#define TRIGGER_CATAPULT_H
#pragma once


#include "c_triggers.h"


DECLARE_AUTO_LIST( ITriggerCatapultAutoList );


class C_TriggerCatapult : public C_BaseTrigger, public ITriggerCatapultAutoList
{
	DECLARE_CLASS( C_TriggerCatapult, C_BaseTrigger );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

public:
	// ITriggerTractorBeamAutoList
	IMPLEMENT_AUTO_LIST_GET();

	void			LaunchByTarget( CBaseEntity *pVictim, CBaseEntity *pTarget  );
	Vector			CalculateLaunchVector( CBaseEntity *pVictim, CBaseEntity *pTarget  );
	Vector			CalculateLaunchVectorPreserve( Vector vecInitialVelocity, CBaseEntity *pVictim, CBaseEntity *pTarget, bool bForcePlayer = false );

	void			LaunchByDirection( CBaseEntity *pVictim  );
	void			OnLaunchedVictim( CBaseEntity *pVictim );

	virtual void	Spawn( void );
	virtual bool	ShouldPredict( void ) { return m_bPlayersPassTriggerFilters; };
	virtual C_BasePlayer *GetPredictionOwner( void );
	virtual void	UpdatePartitionListEntry();
	virtual void	StartTouch( CBaseEntity *pOther );

	float			m_flRefireDelay[ MAX_PLAYERS + 1 ]; // 0 for physics object the rest for each player userid
	float			m_flPlayerVelocity;
	float			m_flPhysicsVelocity;
	QAngle			m_vecLaunchAngles;
	//string_t		m_strLaunchTarget;

	int				m_ExactVelocityChoice;
	bool			m_bUseExactVelocity;

	bool			m_bUseThresholdCheck;
	float			m_flLowerThreshold;
	float			m_flUpperThreshold;
	float			m_flEntryAngleTolerance;

	bool			m_bApplyAngularImpulse;

	bool			m_bOnlyVelocityCheck;

	CHandle<CBaseEntity> m_hLaunchTarget;

	bool			m_bPlayersPassTriggerFilters;
	float			m_flAirControlSupressionTime;
	bool			m_bDirectionSuppressAirControl;

	C_TriggerCatapult();
	virtual ~C_TriggerCatapult();
};

typedef C_TriggerCatapult CTriggerCatapult;

#endif //TRIGGER_CATAPULT_H
