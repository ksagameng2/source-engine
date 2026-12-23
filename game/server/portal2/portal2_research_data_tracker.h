//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#if !defined( PORTAL2_RESEARCH_DATA_TRACKER_H ) && !defined( _GAMECONSOLE )
#define PORTAL2_RESEARCH_DATA_TRACKER_H

#include "portal_mp_stats.h"
#include "matchmaking/imatchframework.h"

class CPortal_Player;

class CPortal2ResearchDataTracker : public CAutoGameSystem, public IMatchEventsSink
{
public:
	// CAutoGameSystem
	virtual const char* Name() OVERRIDE { return "CPortal2ResearchDataTracker"; }
	virtual bool Init() OVERRIDE;
	virtual void Shutdown() OVERRIDE;
	virtual void LevelInitPostEntity() OVERRIDE;

	// IMatchEventSink
	virtual void OnEvent( KeyValues *pEvent ) OVERRIDE;

	void Event_PlayerGaveUp();
	void Event_LevelCompleted();

	void IncrementPortalFired( CPortal_Player* pPortalPlayer );
	void IncrementStepsTaken( CPortal_Player* pPortalPlayer );
	void IncrementDeath( CPortal_Player* pPortalPlayer );
	void SetPlayerName( CPortal_Player* pPortalPlayer );

private:
	// research data
	void ResetResearchData();
	bool ShouldResetStartTime();
	int GetStatIndex( CPortal_Player* pPortalPlayer );
	void BeginRecordResearchData();
	void WriteResearchDataToFile( bool bLevelCompleted );
	struct tm m_levelStartLocalTime;
	int m_nPortalFired[MAX_COOP_PLAYER_STATS];
	int m_nStepsTaken[MAX_COOP_PLAYER_STATS];
	int m_nDeaths[MAX_COOP_PLAYER_STATS];
	char m_pszName[MAX_COOP_PLAYER_STATS][64];
	bool m_bWritten;
};

extern CPortal2ResearchDataTracker g_Portal2ResearchDataTracker;

#endif // !defined( PORTAL2_RESEARCH_DATA_TRACKER_H ) && !defined( _GAMECONSOLE )
