#ifndef _INCLUDED_ASW_DEBRIEF_STATS_H
#define _INCLUDED_ASW_DEBRIEF_STATS_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_shareddefs.h"

// this class networks marine and team stats to show to players during the debriefing

class CASW_Debrief_Stats : public CBaseEntity
{
public:
	DECLARE_CLASS( CASW_Debrief_Stats, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CASW_Debrief_Stats();
	virtual ~CASW_Debrief_Stats();
	void Spawn( void );	
	
	virtual int ShouldTransmit( const CCheckTransmitInfo *pInfo );
	int UpdateTransmitState();
	
	// per marine
	CNetworkArray( int,		m_iKills,		ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( float,	m_fAccuracy,	ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( int,		m_iFF,			ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( int,		m_iDamage,		ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( int,		m_iShotsFired,		ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( int,		m_iWounded,		ASW_MAX_MARINE_RESOURCES );	
	CNetworkArray( int,		m_iAliensBurned,		ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( int,		m_iHealthHealed,		ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( int,		m_iFastHacks,		ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( bool,	m_bSurvived,		ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( int,		m_iAwardedMoney,		ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( int,		m_iMoneyRank,		ASW_MAX_MARINE_RESOURCES );
	CNetworkArray( int,		m_iSkillPointsAwarded,		ASW_MAX_MARINE_RESOURCES );

	// for the team
	CNetworkVar( int,		m_iNumSurvivors );
	CNetworkVar( float,		m_fTimeTaken );
	CNetworkVar( int,		m_iTotalKills );
	CNetworkVar( int,		m_iEggKills );
	CNetworkVar( int,		m_iParasiteKills );
	CNetworkVar( int,		m_iDroneKills );
	CNetworkVar( int,		m_iShieldbugKills );

	// debrief text
	CNetworkString( m_DebriefText1, 255 );
	CNetworkString( m_DebriefText2, 255 );
	CNetworkString( m_DebriefText3, 255 );

	CNetworkVar( bool, m_bJustUnlockedCarnage );
	CNetworkVar( bool, m_bJustUnlockedUber );
	CNetworkVar( bool, m_bJustUnlockedHardcore );
	CNetworkVar( bool, m_bBeatSpeedrunTime );

	CNetworkVar( float, m_fBestTimeTaken );
	CNetworkVar( int, m_iBestKills );
	CNetworkVar( int, m_iSpeedrunTime );	
};


#endif /* _INCLUDED_ASW_DEBRIEF_STATS_H */