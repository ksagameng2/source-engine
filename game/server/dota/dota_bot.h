//========= Copyright © 1996-2005, Valve LLC, All rights reserved. ============
//
//=============================================================================
#ifndef DOTA_BOT_H
#define DOTA_BOT_H
#ifdef _WIN32
#pragma once
#endif

#include "dota_shareddefs.h"

#define BOT_THINK_INTERVAL (0.1f) 

class CDOTAPlayer;
class CDOTA_BaseNPC_Hero;
class CDOTA_TeamCommander;

//=============================================================================
// DOTA Hero State -- an interface that both bots and humans implement that
// supplies information about their "AI" state: which lane they're currently
// in, how aggressive they're being, etc.  This just reveals internal state
// of bots, and is surmised from human actions.
//
class IDOTA_Hero_State
{
public:

	// Common Interface

	virtual void Init() = 0;
	virtual void Think() = 0;

	virtual CDOTAPlayer		   *GetPlayer() = 0;
	virtual CDOTA_BaseNPC_Hero *GetHero() = 0;

	virtual DOTA_LANE	GetCurrentLane() const = 0;
	virtual float		GetAggression() const = 0;

	virtual bool IsHuman() = 0;

	// Bots only

	virtual void SetLaneAssignment( DOTA_LANE assignment ) = 0;
	virtual DOTA_LANE GetLaneAssignment() const = 0;


	// Humans only

};

//=============================================================================
// DOTA Bot -- local decision making for AI-controlled heroes
//
class CDOTA_Bot : public IDOTA_Hero_State
{
public:

	CDOTA_Bot( CDOTAPlayer *pPlayer, CDOTA_TeamCommander *pTeamCommander );

	// IDOTA_Hero_State
	virtual void Init();
	virtual void Think();

	virtual void SetLaneAssignment( DOTA_LANE assignment );
	virtual DOTA_LANE GetLaneAssignment() const				{ return m_Assignment; }

	virtual CDOTAPlayer *GetPlayer()		{ return m_pPlayer; }
	virtual CDOTA_BaseNPC_Hero *GetHero()	{ return m_pHero; }

	virtual DOTA_LANE	GetCurrentLane() const { return m_CurrentLane; }
	virtual float		GetAggression() const  { return m_fAggression; }

	virtual bool IsHuman() { return false; }

private:

	void MoveTo( const Vector &location );

	Vector GetLaneSkirmishPoint( DOTA_LANE lane );

	CDOTAPlayer *m_pPlayer;
	CDOTA_BaseNPC_Hero *m_pHero;
	CDOTA_TeamCommander *m_pTeamCommander;

	DOTA_LANE m_CurrentLane;
	float m_fAggression;

	DOTA_LANE m_Assignment;
	float m_fLaneEvaluationTime;
};

//=============================================================================
// DOTA Human -- a wrapper for human-controlled heroes
//
class CDOTA_Human : public IDOTA_Hero_State
{
public:

	CDOTA_Human( CDOTAPlayer *pPlayer, CDOTA_TeamCommander *pTeamCommander );

	// IDOTA_Hero_State
	virtual void Init();
	virtual void Think();

	virtual void SetLaneAssignment( DOTA_LANE assignment );
	virtual DOTA_LANE GetLaneAssignment() const;

	virtual CDOTAPlayer *GetPlayer()		{ return m_pPlayer; }
	virtual CDOTA_BaseNPC_Hero *GetHero()	{ return m_pHero; }

	virtual DOTA_LANE	GetCurrentLane() const { return m_CurrentLane; }
	virtual float		GetAggression() const  { return m_fAggression; }

	virtual bool IsHuman() { return true; }

private:

	CDOTAPlayer *m_pPlayer;
	CDOTA_BaseNPC_Hero *m_pHero;
	CDOTA_TeamCommander *m_pTeamCommander;

	DOTA_LANE m_CurrentLane;
	float m_fAggression;
};

//=============================================================================

#endif // DOTA_BOT_H
