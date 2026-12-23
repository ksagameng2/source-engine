//====== Copyright © 1996-2006, Valve Corporation, All rights reserved. =======//
//
// Purpose: 
//
//=============================================================================//
#ifndef ASW_GAMESTATS_H
#define ASW_GAMESTATS_H
#ifdef _WIN32
#pragma once
#endif

#include "GameStats.h"
#include "asw_gamestats_shared.h"
#include "GameEventListener.h"
#include "steam/ISteamUserItems.h"

class CASW_Player;
class CASW_Marine;
class CASW_Alien;

//=============================================================================
//
// Infested Game Stats Class
//
class CASWGameStats : public CBaseGameStats, public CGameEventListener, public CAutoGameSystem
{
public:

	// Constructor/Destructor.
	CASWGameStats( void );
	~CASWGameStats( void );

	virtual void Clear( void );

	virtual bool UseOldFormat() { return false; }
	// These methods used for new format gamestats only and control when data gets sent.
	virtual bool ShouldSendDataOnLevelShutdown();
	virtual bool AddDataForSend( KeyValues *pKV, StatSendType_t sendType );

	virtual bool Init();

	// Events.
	virtual void Event_LevelInit( void );
	virtual void Event_LevelShutdown( float flElapsed );

	void Event_MarineKilled( CASW_Marine *pMarine, const CTakeDamageInfo &info, bool bKO );
	void Event_MarineTookDamage( CASW_Marine *pMarine, const CTakeDamageInfo &info );
	void Event_MarineBreadcrumb( CASW_Marine *pMarine );
	void Event_AlienSpawned( CASW_Alien *pAlien );
	void Event_AlienKilled( CASW_Alien *pAlien, const CTakeDamageInfo &info );
	void Event_MissionStarted();
	void Event_MissionComplete( bool bSuccess );
	// TODO: Event for item drops (do at end of mission, so we know if the item was picked up or not)
	void Event_ItemDropped( CBaseEntity *pSource, ASW_Drop_Source_t DropSource, const Vector &vecDropPosition,
		uint64 itemID, uint32 iEntityLevel, EItemQuality iEntityQuality, uint32 iItemDefinitionIndex, uint32 iNumAttribs );
	void Event_ItemClaimed( CSteamID &steamID, CScriptCreatedItem *pScriptCreatedItem );

	virtual void FireGameEvent( IGameEvent * event );

	void AddGameData();
	void ClearCurrentGameData();

	// Utilities.
	ASW_Gamestats_LevelStats_t	*GetCurrentMap( void )			{ return m_reportedStats.m_pCurrentGame; }

private:
	void AddEndOfMissionStats();
	bool m_bAddedEndOfMissionStats;

	int GetStatsClassForEquip( int iEquipIndex, bool bExtra );

public:
	ASWReportedStats_t			m_reportedStats;		// Stats which are uploaded from TF server to Steam
};

extern CASWGameStats CASW_GameStats;

#endif // ASW_GAMESTATS_H
