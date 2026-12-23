//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Director Controller.
//
//=============================================================================
#ifndef ASW_DIRECTOR_CONTROL_H
#define ASW_DIRECTOR_CONTROL_H
#ifdef _WIN32
#pragma once
#endif

class CASW_Marine;

// Allows the level designer to send and receieve hints with the director

class CASW_Director_Control : public CLogicalEntity
{
public:

	DECLARE_CLASS( CASW_Director_Control, CLogicalEntity );
	DECLARE_DATADESC();

	virtual void Precache();

	virtual void OnEscapeRoomStart( CASW_Marine *pMarine );			// marine has entered the escape room with all objectives complete

private:
	void InputEnableHordes( inputdata_t &inputdata );
	void InputDisableHordes( inputdata_t &inputdata );
	void InputEnableWanderers( inputdata_t &inputdata );
	void InputDisableWanderers( inputdata_t &inputdata );

	COutputEvent m_OnEscapeRoomStart;
};

enum CASW_Holdout_t
{
	ASW_HOLDOUT_NONE = -1,
	ASW_HOLDOUT_REGULAR = 0,
	ASW_HOLDOUT_FINALE,
};

#define ASW_MAX_HOLDOUT_SPAWN_GROUPS 8

// Holdout entity - one of these exists for each holdout/finale in a mission

class CASW_Holdout_Control : public CLogicalEntity
{
public:

	DECLARE_CLASS( CASW_Holdout_Control, CLogicalEntity );
	DECLARE_DATADESC();

	virtual void Spawn();

	void InputStartHoldout( inputdata_t &inputdata );
	void InputStopHoldout( inputdata_t &inputdata );

	float GetDuration() const { return m_flDuration; }
	CASW_Holdout_t GetHoldoutType() const { return m_nHoldoutType; }
	string_t GetSpawnGroup( int i ) const { Assert( i >= 0 && i < ASW_MAX_HOLDOUT_SPAWN_GROUPS ); return m_iszSpawnGroup[ i ]; }
	bool HasSpawnGroup( const char *pszSpawnGroup ) const;
	int NumSpawnGroups( void ) const { return m_nNumSpawnGroups; }

private:
	int			m_nNumSpawnGroups;
	string_t	m_iszSpawnGroup[ ASW_MAX_HOLDOUT_SPAWN_GROUPS ];		// spawngroup names for asw_spawners that should be used during this holdout
	CASW_Holdout_t m_nHoldoutType;
	float		m_flDuration;
};

#endif // ASW_DIRECTOR_CONTROL_H