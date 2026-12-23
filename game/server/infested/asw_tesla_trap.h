//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef ASW_TESLATRAP_H
#define ASW_TESLATRAP_H

#ifdef _WIN32
#pragma once
#endif

#include "Color.h"
#include "asw_prop_physics.h"

class CSoundPatch;

//---------------------------------------------------------
//---------------------------------------------------------
#define ASW_TESLATRAP_HOOK_RANGE		64

class CASW_TeslaTrap : public CBaseCombatCharacter
{
	DECLARE_CLASS( CASW_TeslaTrap, CBaseCombatCharacter );

public:
	DECLARE_SERVERCLASS();

	CASW_TeslaTrap() { m_pWarnSound = NULL; m_bPlacedByPlayer = true; }
	void Precache();
	void Spawn();
	void OnRestore();

	void SetTrapState( int iState );
	int GetTrapState() { return m_iTrapState; }

	void LayFlat( void );

	void TeslaTouch( CBaseEntity *pOther );
	void TeslaSettleThink( void );
	void TeslaChargeThink( void );
	void TeslaSearchThink( void );

	bool ZapTarget( CBaseEntity *pEntity );

	//bool IsCharged() { return m_bCharged; }
	//void SetCharged( bool bSetCharged );
	float FindNearestNPC();
	void SetNearestNPC( CBaseEntity *pNearest ) { m_hNearestNPC.Set( pNearest ); }
	//int OnTakeDamage( const CTakeDamageInfo &info );
	bool IsFriend( CBaseEntity *pEntity );

	void SetRadius( float flRadius ) { m_flRadius = flRadius; }
	void SetDamage( float flDamage ) { m_flDamage = flDamage; }
	void SetNextFullChargeTime( float flNextFullChargeTime ) { m_flNextFullChargeTime = flNextFullChargeTime; }

	bool IsPlayerPlaced() { return m_bPlacedByPlayer; }

	DECLARE_DATADESC();

private:
	//bool	m_bCharged;
	EHANDLE	m_hNearestNPC;

	CSoundPatch	*m_pWarnSound;

	bool	m_bLockSilently;
	bool	m_bFoeNearest;

	float	m_flIgnoreWorldTime;

	bool	m_bDisarmed;

	bool	m_bPlacedByPlayer;

	//int     m_iModification;

	CNetworkVar(int, m_iTrapState);

	CNetworkVar(float, m_flRadius);
	CNetworkVar(float, m_flDamage);

	CNetworkVar(float, m_flNextFullChargeTime);

};



#endif // ASW_TESLATRAP_H
