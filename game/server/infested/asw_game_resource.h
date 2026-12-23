#ifndef ASW_GAME_RESOURCE_H
#define ASW_GAME_RESOURCE_H
#pragma once

#include "baseentity.h"
#include "asw_shareddefs.h"
#include "asw_game_resource_shared.h"
#include "asw_marine_profile.h"

class CASW_Marine_Resource;
class CASW_Objective;
class CASW_Player;
class CASW_Scanner_Info;
class CASW_Marine_Profile;
class CASW_Marine;
class CASW_Weapon;

#define ASW_LEADERID_LEN 128

// This class holds central game data that all clients should know about

class CASW_Game_Resource : public CBaseEntity
{
public:
	DECLARE_CLASS( CASW_Game_Resource, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CASW_Game_Resource();
	virtual ~CASW_Game_Resource();	

	// info about each marine
	CNetworkArray( EHANDLE, m_MarineResources, ASW_MAX_MARINE_RESOURCES );

	// mission objectives for this level
	CNetworkArray( EHANDLE, m_Objectives, ASW_MAX_OBJECTIVES );

	// which marines from the roster have been selected	
	CNetworkVar( bool, m_bOneMarineEach );
	CNetworkVar( bool, m_bOneOfEachClass );
	CNetworkVar( int, m_iMaxMarines );
	void SetMaxMarines(int iMaxMarines, bool bOneEach) { m_iMaxMarines = iMaxMarines; m_bOneMarineEach = bOneEach; }

	// ready status of players
	CNetworkArray( bool, m_bPlayerReady, ASW_MAX_READY_PLAYERS );
	bool IsPlayerReady(CASW_Player *pPlayer);
	bool IsPlayerReady(int iPlayerEntIndex);

	bool m_bPlayerNotReady[ ASW_MAX_READY_PLAYERS ];

	bool AreThereOtherPlayers( int iPlayerEntIndex );
	// checking if we can start the game yet or not
	bool AreAllOtherPlayersReady(int iPlayerEntIndex);
	bool AreAllPlayersReady();

	// which player is the leader
	CNetworkHandle (CASW_Player, m_Leader);
	CNetworkVar(int, m_iLeaderIndex);
	void RememberLeaderID();
	const char* GetLastLeaderNetworkID();
	void SetLastLeaderNetworkID(const char* szID);

	CASW_Player* GetLeader();

	CASW_Scanner_Info* GetScannerInfo();
	CNetworkHandle(CASW_Scanner_Info, m_hScannerInfo);

	virtual int	ShouldTransmit( const CCheckTransmitInfo *pInfo );
	
	CASW_Objective* GetObjective(int i);
	void FindObjectivesOfClass(const char *szClass);
	void FindObjectives();		// searches through all entities to find the objectives

	bool AtLeastOneMarine();	// is at least one marine selected?
	int m_iNumMarinesSelected;

	int GetStartingMarineCount() { return m_iStartingMarineCount; }
	void SetStartingMarineCount( int iCount ) { m_iStartingMarineCount = iCount; }
	int m_iStartingMarineCount;		// number of marines when mission started

	void SetLeader(CASW_Player *pPlayer);

	CASW_Marine_Resource* GetMarineResource( int iMarineResourceIndex );
	CASW_Marine_Resource* GetMarineResourceFromProfile( CASW_Marine_Profile *pProfile );
	CASW_Marine_Profile* GetMarineProfile( int iMarineResourceIndex );
	int GetMarineResourceIndex( CASW_Marine_Resource *pMR );
	void AddMarineResource( CASW_Marine_Resource* m );
	void DeleteMarineResource( CASW_Marine_Resource *m );		
	CASW_Marine_Resource* GetFirstMarineResourceForPlayer( CASW_Player *pPlayer );	// returns the first marine resource controlled by this player

	int GetMaxMarineResources() { return ASW_MAX_MARINE_RESOURCES; }
	int GetNumMarines(CASW_Player *pPlayer = NULL, bool bAliveOnly=false);	// returns how many marines this player has selected (if player is null, it'll return the total)

	int m_NumObjectives;

	CASW_Marine* FindMarineByVoiceType( ASW_Voice_Type voice );

	// player medals
	CNetworkArray( string_t, m_iszPlayerMedals, ASW_MAX_READY_PLAYERS );

	// voting
	CNetworkArray(int, m_iKickVotes, ASW_MAX_READY_PLAYERS);
	CNetworkArray(int, m_iLeaderVotes, ASW_MAX_READY_PLAYERS);

	// returns current number of alive (non-KOed players)
	int CountAllAliveMarines( void );

	// returns the number of marines who started this mission, whether they be alive or dead
	int CountAllMarinesAliveOrDead( void );

	// returns count of all marines in these bounds
	int EnumerateMarinesInBox(Vector &mins, Vector &maxs);
	CASW_Marine* EnumeratedMarine(int i);
	CASW_Marine* m_pEnumeratedMarines[ASW_MAX_MARINE_RESOURCES];
	int m_iNumEnumeratedMarines;

	// money
	int  GetTeamMoney() { return m_iTeamMoney; }
	void SetTeamMoney( int iAmount ) { m_iTeamMoney = iAmount; }
	void IncrementTeamMoney( int iAmount ) { m_iTeamMoney += iAmount; }
	CNetworkVar( int, m_iTeamMoney );

	// XP
	int  GetTeamXP() { return m_iTeamXP; }
	void SetTeamXP( int iAmount ) { m_iTeamXP = iAmount; }
	void IncrementTeamXP( int iAmount ) { m_iTeamXP += iAmount; }
	CNetworkVar( int, m_iTeamXP );

	int  GetObjectiveXP() { return m_iObjectiveXP; }
	void SetObjectiveXP( int iAmount ) { m_iObjectiveXP = iAmount; }
	void IncrementObjectiveXP( int iAmount ) { m_iObjectiveXP += iAmount; }
	CNetworkVar( int, m_iObjectiveXP );

	// Quest items
	int GetTotalQuestItems( void );
	int GetNumQuestItems( void ) { return m_nQuestItems.Get(); }
	void DropQuestItems( int nNumToDrop );
	void PickupQuestItem( CASW_Weapon *pQuestItem );
	CNetworkVar( int, m_nQuestItems );

	// Curing infested marines
	int GetInfestationCuresLeft() { return m_iInfestationCuresLeft.Get(); }
	void SetInfestationCuresLeft( int iNumCures ); 
	CNetworkVar( int, m_iInfestationCuresLeft );

	// random map generation
	CNetworkVar( float, m_fMapGenerationProgress );
	CNetworkString( m_szMapGenerationStatus, 128 );
	
	// alien spawning notifiers
	CNetworkVar( float, m_flHordeBuildUpVolume );
};

extern CASW_Game_Resource *g_pASWGameResource;

inline CASW_Game_Resource* ASWGameResource()
{
	return g_pASWGameResource;
}

#endif /* ASW_GAME_RESOURCE_H */