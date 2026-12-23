#ifndef _INCLUDED_ASW_AIRSTRIKE_SHARED_H
#define _INCLUDED_ASW_AIRSTRIKE_SHARED_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
#include "c_basecombatcharacter.h"
#define CASW_Airstrike C_ASW_Airstrike
#define CBaseCombatCharacter C_BaseCombatCharacter
class Beam_t;
#else
#include "basecombatcharacter.h"
#endif

class CSprite;

// marks the ground for X seconds, then drops a bunch of grenades on it

class CASW_Airstrike : public CBaseEntity
{
	DECLARE_CLASS( CASW_Airstrike, CBaseEntity );
public:
	CASW_Airstrike();
	DECLARE_NETWORKCLASS();

#ifdef GAME_DLL
	DECLARE_DATADESC();

	virtual void	Spawn( void );
	virtual void	Precache( void );

	virtual void	FuseThink();
	virtual int		ShouldTransmit( const CCheckTransmitInfo *pInfo );
	virtual int		UpdateTransmitState();
	virtual void	StopLoopingSounds( void );

	void SetFuseLength( float fSeconds );

	static CASW_Airstrike *CASW_Airstrike::CreateAirstrike( const Vector &vecOrigin, const Vector &vecForward, CBaseEntity *pOwner,
					int iShells, float flDelay, float flBombardmentRadius, float flShellInterval, int iShellDamage );

	void SpawnShell();

	void SetShellDamage( int iDamage ) { m_iShellDamage = iDamage; }

private:
	int m_iShellDamage;
	float m_DmgRadius;
	float m_fDetonateTime;
	float m_fNextShellTime;
	int m_iShellsLeft;	
	float m_flDelay;
	float m_flShellInterval;

#else
	virtual void	PostDataUpdate( DataUpdateType_t updateType );
	virtual void	UpdateOnRemove();
private:
	CUtlReference<CNewParticleEffect> m_pGroundMarkEffect;

#endif

	CNetworkVar( float, m_flBombardmentRadius );

private:	
	CASW_Airstrike( const CASW_Airstrike & );
};

#endif // _INCLUDED_ASW_AIRSTRIKE_SHARED_H
