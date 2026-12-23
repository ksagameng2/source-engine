//========= Copyright © 1996-2005, Valve LLC, All rights reserved. ============
//
//=============================================================================
#ifndef DOTA_BOT_COMMANDER_H
#define DOTA_BOT_COMMANDER_H
#ifdef _WIN32
#pragma once
#endif

#include "dota_shareddefs.h"

class CDOTA_Bot;
class CDOTA_Human;
class CDOTA_TeamCommander;
class CDOTAPlayer;
class CDOTA_BaseNPC_Hero;
class IDOTA_Hero_State;

extern const char *GetLaneStartNodeName( int iLane, int iTeam );

//=============================================================================
// DOTA Team Commander
//
class CDOTA_TeamCommander
{
public:

	void Init( int iTeam );
	void Shutdown();

	void LevelShutdownPreEntity();
	void LevelInitPostEntity();

	void RegisterHero( IDOTA_Hero_State *pHeroState );

	void Think();

	int					GetNumHeroes()				{ return m_HeroList.Count(); }
	IDOTA_Hero_State   *GetHeroState( int iIndex )	{ return m_HeroList[iIndex]; }

	DOTA_LANE FindCurrentLane( CDOTA_BaseNPC_Hero *pHero );
	Vector    FindLocationAlongLane( DOTA_LANE lane, float fAmountAlongLane, float fDistanceDelta = 0.0f );

	void DrawDebug( int *pLine );

private:

	void FindClosestLane( const Vector &vLoc, float fMaxDist, DOTA_LANE *pLane, float *pAmountAlongLane = NULL );
	
	int GetBaseLaneIndex()	{ return m_iTeam == DOTA_TEAM_GOODGUYS ? 0 : 3; }

	void UnregisterHero( CDOTA_BaseNPC_Hero *pHero );

	int m_iTeam;
	CUtlVector<IDOTA_Hero_State *> m_HeroList;
	CUtlVector<IDOTA_Hero_State *> m_LaneAssignments[ DOTA_LANE_MAX ];

	float m_LaneLengths[ DOTA_LANE_MAX ];

	friend CDOTA_Bot;
	friend CDOTA_Human;
};

//=============================================================================
// DOTA Bot Commander
//
class CDOTA_PlayerCommander : public CBaseGameSystemPerFrame
{
public:

	// CBaseGameSystem
	virtual bool Init();
	virtual void Shutdown();
	virtual void LevelShutdownPreEntity();
	virtual void LevelInitPostEntity();

	virtual char const *Name() { return "DOTA_BotCommander"; }
	virtual void FrameUpdatePreEntityThink();

	void RegisterPlayer( CDOTAPlayer *pPlayer );

	void DrawDebug();

private:

	CDOTA_TeamCommander m_GoodGuys;
	CDOTA_TeamCommander m_BadGuys;

};

CDOTA_PlayerCommander *DOTAPlayerCommanderSystem();

//=============================================================================

#endif // DOTA_BOT_COMMANDER_H
