//====== Copyright © 1996-2003, Valve Corporation, All rights reserved. =======
//
// Purpose: Game rules for Alien Swarm: Infested
//
//=============================================================================

#ifndef ASW_GAMERULES_H
#define ASW_GAMERULES_H
#ifdef _WIN32
#pragma once
#endif

#include "gamerules.h"
#include "singleplay_gamerules.h"

#ifdef CLIENT_DLL
	#define CAlienSwarm C_AlienSwarm
	#define CAlienSwarmProxy C_AlienSwarmProxy
	
	#define CASW_Marine C_ASW_Marine

	#define CASW_Pickup C_ASW_Pickup
	class CASW_Game_Resource;
	class CScriptCreatedItem;
#else
	#include "asw_map_reset_filter.h"
	#include "asw_medals.h"
	class CASW_Game_Resource;
	class CASW_Alien;
	class CASW_Mission_Manager;	
	class CASW_Debrief_Stats;
	class CASW_Equip_Req;
	class CASW_Info_Heal;
#endif

#include "asw_marine_resource_shared.h"

class CASW_Marine_Profile;
class CASW_Marine_Resource;
class CASW_Ammo;
class CASW_Weapon;
class IASW_Map_Builder;
class CServerNavMeshBuilder;
class CASWScriptCreatedItem;

class CAlienSwarmProxy : public CGameRulesProxy
{
public:
	DECLARE_CLASS( CAlienSwarmProxy, CGameRulesProxy );
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	int m_iSpeedrunTime;
	int m_iSpeedrunTimeSingleplayer;
	int m_iMapDifficultyModifier;
};

class CASW_Player;
class CASW_Marine;
class CASW_Pickup;
class CASW_VoiceOfGod;

// special game modes
enum
{
	ASW_SM_CARNAGE	=				(1<<0),	// More aliens with less health
	ASW_SM_UBER		=				(1<<1),	// Occasional large slow big health aliens
	ASW_SM_HARDCORE	=				(1<<2),	// Instakill sites, no friendly fire damage reduction, etc.
};

// Faction defines
#define FACTION_MARINES				( LAST_SHARED_FACTION + 1 )
#define FACTION_ALIENS				( LAST_SHARED_FACTION + 2 )
#define FACTION_COMBINE				( LAST_SHARED_FACTION + 3 )
#define FACTION_FLARES				( LAST_SHARED_FACTION + 4 )
#define LAST_ASW_FACTION			(FACTION_FLARES)
#define NUM_ASW_FACTIONS			(LAST_ASW_FACTION + 1)

class CAlienSwarm : public CSingleplayRules
{
public:
	DECLARE_CLASS( CAlienSwarm, CSingleplayRules );

	virtual void LevelInitPostEntity();
	virtual void LevelInitPreEntity();
private:
	void InitializeRandomMissionLayoutAndOtherThingsFromMapName( const char *mapName );
public:

#ifdef CLIENT_DLL

	DECLARE_CLIENTCLASS_NOBASE(); // This makes datatables able to access our private vars.

	CAlienSwarm();
	virtual ~CAlienSwarm();
	
#else

	DECLARE_SERVERCLASS_NOBASE(); // This makes datatables able to access our private vars.

	CAlienSwarm();
	virtual ~CAlienSwarm();
	
	virtual void			Precache( void );
	virtual void			Think( void );
	virtual const char *	GetGameDescription( void ) { return "Alien Swarm: Infested"; }
	
	// briefing roster functions
	virtual void			ReassignMarines(CASW_Player *pPlayer);	// reassigns all this player's marines to someone else
	virtual void			SetMaxMarines( CASW_Player *pException = NULL );
	
	// loadout/equip
	virtual bool			CanHaveAmmo( CBaseCombatCharacter *pPlayer, int iAmmoIndex );
	void					ConvertPickupsToRandomWeapons();
	void					ConvertAmmoPickupsToAmmoItems();
	
	// item spawning
	virtual bool			GetDropPositionForSpawnedItem( CASW_Weapon *pWeapon, const Vector &vecStartPos, const float flNearbyDist, Vector *pVecResult  );
	virtual bool			GetDropPositionForSpawnedItem( CASW_Weapon *pWeapon, const Vector &vecStartPos, const int iGridMax, const float flNearbyDist, Vector *pVecResult  );

	// player spawning/connecting
	CBaseEntity*			GetMarineSpawnPoint(CBaseEntity *pStartEntity);	
	bool					IsValidMarineStart(CBaseEntity *pSpot);
	virtual void			PlayerThink( CBasePlayer *pPlayer );
	virtual void			PlayerSpawn( CBasePlayer *pPlayer );
	virtual bool			ClientConnected( edict_t *pEntity, const char *pszName, const char *pszAddress, char *reject, int maxrejectlen );
	virtual void			ClientDisconnected( edict_t *pClient );
	virtual void			ClientSettingsChanged( CBasePlayer *pPlayer );	
	virtual bool			ClientCommand( CBaseEntity *pEdict, const CCommand &args );
	virtual void			OnPlayerFullyJoined( CASW_Player *pPlayer );

	// item assigning
	void BuildPlayerAssignedItemList( void );
	void AddPlayerToAssignedItemList( CASW_Player *pPlayer );
	void RemovePlayerFromAssignedItemList( CASW_Player *pPlayer );
	int GetAssignmentForDroppedItem( CASW_Weapon *pWeapon );
	int m_iPlayerAssignItemList[ASW_MAX_PLAYERS];

	// starts a random map building and changes to it when done
	virtual void			BuildRandomMission( const char *szNewMapName, KeyValues *pMissionSettings, KeyValues *pMissionDefinition );		
	virtual bool			IsBuildingRandomMission();

	// cheats
	bool m_bMarineInvuln;
	virtual void			MarineInvuln();
	void					AllowBriefing();
	virtual void			OnSVCheatsEnabled();	// called from the engine when sv_cheats is turned on mid-game

	// Ammo
	//virtual void			PlayerThink( CBasePlayer *pPlayer );
	//virtual float			GetAmmoDamage( CBaseEntity *pAttacker, CBaseEntity *pVictim, int nAmmoType );
	
	// stim pack and time scaling
	virtual void			StartStim( float duration = 4.0f, CBaseEntity *pSource = NULL );	// activates X seconds of slomo
	virtual void			StopStim();		// deactivates slowmo

	// AI related
	virtual void			InitDefaultAIRelationships();
	virtual void			MakeFriendlyToMarines( CASW_Alien *pAlien );
	virtual void			RestoreDefaultRelationships( CASW_Alien *pAlien );
	virtual int				NumEntityClasses() const	{ return LAST_ASW_ENTITY_CLASS; }
	virtual int				NumFactions() const	{ return NUM_ASW_FACTIONS; }
	virtual void			AlienKilled(CBaseEntity *pAlien, const CTakeDamageInfo &info);

	// mission
	virtual void			RequestStartMission(CASW_Player *pPlayer);
	virtual void			StartMission( bool bForce = false );
	virtual void			SetLocationID( int nLocationID );
	virtual void			RestartMission(CASW_Player *pPlayer);
	virtual void			RestartMissionCountdown( CASW_Player *pPlayer );			// restart a mission mid-game, with a 5 second countdown
	virtual void			CheatCompleteMission();
	CASW_Mission_Manager*	GetMissionManager();
	CASW_Mission_Manager* m_pMissionManager;
	virtual void			MissionComplete(bool bSuccess);
	virtual void			ShowObjectiveMessage( CBaseEntity *pObjective, MissionCompleteSequence_t nType );
	virtual void			RemoveAllAliens();
	virtual void			RemoveNoisyWeapons();
	float m_fRemoveAliensTime;
	bool m_bShouldStartMission;
	float m_fObjectiveSlowDownEndTime;

	virtual void BroadcastMapLine(CASW_Player *pPlayer, int linetype, int world_x, int world_y);

	// used by the chatter class
	virtual void BlipSpeech(int iMarine);
	float GetChatterTime() { return m_fNextChatterTime; }
	float GetIncomingChatterTime() { return m_fNextIncomingChatterTime; }
	float GetNoAmmoChatterTime() { return m_fLastNoAmmoChatterTime; }
	void SetChatterTime(float f) { m_fNextChatterTime = f; }
	void SetIncomingChatterTime(float f) { m_fNextIncomingChatterTime = f; }
	void SetNoAmmoChatterTime(float f) { m_fLastNoAmmoChatterTime = f; }
	float m_fNextChatterTime;
	float m_fNextIncomingChatterTime;
	float m_fLastNoAmmoChatterTime;
	float m_fLastBlipSpeechTime;
	bool bPlayedBlipSpeech;

	CASW_VoiceOfGod *CreateAnnouncer();
	CASW_VoiceOfGod *GetAnnouncer();

	// map entity filter
	CASW_Map_Reset_Filter m_MapResetFilter;
	int m_iMissionRestartCount;

	// custom version of radius damage to hurt marines a little less
	void RadiusDamage( const CTakeDamageInfo &info, const Vector &vecSrcIn, float flRadius, int iClassIgnore, CBaseEntity *pEntityIgnore, bool bDoDamageAttributeEffects = false, bool bApplyEquallyToMarines = false );	
	void StumbleAliensInRadius( CBaseEntity *pInflictor, const Vector &vecSrcIn, float flRadius );
	void FreezeAliensInRadius( CBaseEntity *pInflictor, float flFreezeAmount, const Vector &vecSrcIn, float flRadius );
			
	// skill/difficulty level stuff
	virtual bool IsSkillLevel( int iLevel ) { return GetSkillLevel() == iLevel; }
	virtual void OnSkillLevelChanged( int iNewLevel );
	virtual void SetSkillLevel( int iLevel )
	{
		int oldLevel = m_iSkillLevel; 

		if ( iLevel < 1 )
		{
			iLevel = 1;
		}
		else if ( iLevel > 4 )
		{
			iLevel = 4; 
		}

		m_iSkillLevel = iLevel;

		if( m_iSkillLevel != oldLevel )
		{
			OnSkillLevelChanged( m_iSkillLevel );
		}
	}
	virtual void RequestSkillDown(CASW_Player *pPlayer);
	virtual void RequestSkillUp(CASW_Player *pPlayer);

	struct CASW_Initial_Health
	{
		EHANDLE m_hEntity;
		int m_iHealth;
		int m_iMaxHealth;
	};
	CUtlVector<CASW_Initial_Health*> m_pAdjustHealthEntities;

	// intro
	bool m_bStartedIntro;

	// medals
	CASW_Medals m_Medals;
	int m_iNumGrubs;
	CHandle<CASW_Debrief_Stats> m_hDebriefStats;
	int GetSpeedrunTime(bool bMultiplayer=true);	

	// voting
	void ClearLeaderKickVotes(CASW_Player *pPlayer, bool bClearLeader=true, bool bClearKick=true);	// clears out any kick/leader votes aimed at this player	
	void SetLeaderVote(CASW_Player *pPlayer, int iPlayerIndex);
	void SetKickVote(CASW_Player *pPlayer, int iPlayerIndex);
	// mission voting
	void StartVote(CASW_Player *pPlayer, int iVoteType, const char *szVoteName);
	void CastVote(CASW_Player *pPlayer, bool bVoteYes);
	void RemoveVote(CASW_Player *pPlayer);
	void UpdateVote();
	CUtlVector<string_t> m_PlayersVoted;	// IDs of players that have already voted
	char m_szCurrentVoteName[128];
	const char* GetCurrentVoteName() { return m_szCurrentVoteName; }

	// forced readiness	
	void SetForceReady(int iForceReadyType);
	int GetForceReady() { return m_iForceReadyType; }
	void CheckForceReady();
	void FinishForceReady();
	int m_iForceReadyType;
	int m_iForceReadyCount;

	// chatter
	bool m_bDoneCrashShieldbugConv;
	float m_fNextWWKillConv;
	float m_fNextCompliment;
	bool m_bSargeAndJaeger;	// are these marines on this mission?
	bool m_bWolfeAndWildcat;	

	void StartAllAmbientSounds();
	void StopAllAmbientSounds();
	virtual bool AllowSoundscapes( void );

	float m_fMissionStartedTime;
	float m_fLaunchOutroMapTime;

	void PreventStimMusicUntil( float flTime )					{ m_fPreventStimMusicTime = flTime; }

	// equip req
	void ReportMissingEquipment();

	bool m_bCheckAllPlayersLeft;
	float m_fEmptyServerTime;	

	// stepped launching
	virtual void UpdateLaunching();
	virtual bool SpawnNextMarine();	// spawns a marine for each entry in the marine resource list
	virtual bool SpawnMarineAt( CASW_Marine_Resource *pMR, const Vector &vecPos, const QAngle &angFacing, bool bResurrection = false );
	virtual void VerifySpawnLocation( CASW_Marine *pMarine );
	int m_iMarinesSpawned;
	float m_fNextLaunchingStep;
	CBaseEntity* m_pSpawningSpot;

	// misc
	void PlaytestMessage( const char *pchMessage, const char *pchName = NULL );
	void ExplodedLevel();
	void GrubSpawned(CBaseEntity *pGrub) { m_iNumGrubs++; }	
	float m_fLastFireTime;	// last time a marine fired a gun (used for avoiding casual chatter in a battle)
	void BroadcastSound( const char *sound );
	void BroadcastStopSound( const char *sound );

	void BroadcastPatchSound( const char *sound );
	void BroadcastStopPatchSound( const char *sound, float flFadeoutTime = 0.0f );

	virtual edict_t *DoFindClientInPVS( edict_t *pEdict, unsigned char *pvs, unsigned pvssize );

	virtual int	DefaultFOV( void ) { return 75; }
	void SetInfoHeal( CASW_Info_Heal *pInfoHeal );
	CASW_Info_Heal *GetInfoHeal();
	CHandle<CASW_Info_Heal> m_hInfoHeal;

	// item store
	bool m_bCreateItemStores;	

	virtual float ModifyDamageByLevel( float flDamage, int iLevel );
protected:
	// Subroutines for Think()
	void ThinkUpdateTimescale( void );
	void ThinkCheckForPlayersLeft( void );
	void ThinkUpdateMapbuilder( void );
	void ThinkResurrections( void );

	void Resurrect( CASW_Marine_Resource * RESTRICT pMR, CASW_Marine *pRespawnNearMarine );


private: 
	// To register a class as something that gets notified about difficulty
	// level changes, make it inherit from IDifficultyListener. The constructor
	// will autoregister it.
	virtual void RegisterDifficultyListener( IDifficultyListener* pListener );
	virtual void UnregisterDifficultyListener( IDifficultyListener* pListener );
	friend IDifficultyListener::IDifficultyListener();
	friend IDifficultyListener::~IDifficultyListener();

	CUtlVector<IDifficultyListener*> m_pDifficultyListeners;

	// To register a class as something that gets notified about the number 
	// of alive marines alive changing. The constructor will autoregister it.
	virtual void RegisterNumAliveMarinesListener( INumAliveMarinesListener* pListener );
	virtual void UnregisterNumAliveMarinesListener( INumAliveMarinesListener* pListener );
	friend INumAliveMarinesListener::INumAliveMarinesListener();
	friend INumAliveMarinesListener::~INumAliveMarinesListener();

	CUtlVector<INumAliveMarinesListener*> m_pNumAliveMarinesListeners;
	int m_nNumAliveMarines;

	float m_flNextResurrectionCheckTime;

public:

#endif

	// stim music
	bool	ShouldPlayStimMusic();
	float	GetStimEndTime() { return m_flStimEndTime.Get(); }
	float   GetStartStimTime() { return m_flStartStimTime.Get(); }
	CBaseEntity* GetStimSource() { return m_hStartStimPlayer.Get(); }
	CNetworkVar(float, m_flStimEndTime);
	CNetworkVar(float, m_flStartStimTime);		// time at which stims starts
	CNetworkVar(float, m_fPreventStimMusicTime);	// while under this time, clients won't play stim music
	CNetworkVar(EHANDLE, m_hStartStimPlayer);

	// voting
	CNetworkString(m_szCurrentVoteDescription, 128);
	CNetworkVar(int, m_iCurrentVoteYes);
	CNetworkVar(int, m_iCurrentVoteNo);
	CNetworkVar(int, m_iCurrentVoteType);
	CNetworkVar(float, m_fVoteEndTime);
	
	int GetCurrentVoteType() { return m_iCurrentVoteType; }
	int GetCurrentVoteYes() { return m_iCurrentVoteYes; }
	int GetCurrentVoteNo() { return m_iCurrentVoteNo; }
	const char* GetCurrentVoteDescription() { return m_szCurrentVoteDescription; }
	int GetCurrentVoteTimeLeft() { return m_fVoteEndTime - gpGlobals->curtime; }

	float GetForceReadyTime() { return m_fForceReadyTime.Get(); }
	CNetworkVar( float, m_fForceReadyTime );	

	// skills
	virtual void RefreshSkillData( bool forceUpdate );

	// weapon damage
	float GetWeaponDPS( float flDamage, float flFireRate ); //, float flReloadTime, float flMaxClip, float flPellets
	float GetBaseWeaponDPS( CASWScriptCreatedItem* pItem );
	float GetModifiedWeaponDPS( CASWScriptCreatedItem* pItem );
	float GetTotalWeaponDamage( float flDamage, CASW_Weapon *pWeapon, CASWScriptCreatedItem* pItem = NULL, CBaseEntity *pTarget = NULL );

	// xp
	virtual float GetObjectiveXPForTier( int nTier );

	// difficulty
	virtual int GetSkillLevel() { return m_iSkillLevel; }		// skill level (expanded HL2 style: 1 = easy, 2 = normal, 3 = hard, 4 = insane )
	CNetworkVar(int, m_iSkillLevel);	// 1 = easy, 2 = normal, 3 = hard, 4 = insane
	int GetMissionDifficulty() { return m_iMissionDifficulty; }	// overall difficulty of the mission from 2-10, based on skill level and campaign/map modifier	
	CNetworkVar(int, m_iMissionDifficulty);	
	CNetworkVar(bool, m_bCheated);
	
	// pickups
	/*
	virtual bool MarineCanEquip( CASW_Marine_Resource* pMarineResource, const char* szWeaponClass, const char* szSwappingClass=NULL );
	virtual bool MarineCanEquip( CASW_Marine_Profile* pProfile, const char* szWeaponClass, const char* szSwappingClass=NULL );
	virtual bool MarineCanEquip( ASW_Marine_Class marineClass, const char* szWeaponClass, const char* szSwappingClass=NULL );
	*/
	bool MarineCanPickupAmmo(CASW_Marine *pMarine, CASW_Ammo *pAmmo);
	const char* GetEquipDenialMessage() { return m_szEquipDenial; }
	virtual bool MarineHasRoomInAmmoBag(CASW_Marine *pMarine, int iAmmoIndex);
	virtual CBaseCombatWeapon *GetNextBestWeapon( CBaseCombatCharacter *pPlayer, CBaseCombatWeapon *pCurrentWeapon ); // I can't use this weapon anymore, get me the next best one.

	Color GetAttributeColoring( CScriptCreatedAttribute *pAttribute );
	Color GetAttributeColoring( const char *szAttributeGroup );
	Color GetCritIconColoring( int iCritType );

	// game state
	virtual int	GetGameState() { return m_iGameState; }
	virtual void SetGameState(int iNewState) { OnGameStateChanged( m_iGameState, iNewState ); m_iGameState = iNewState; }
	void OnGameStateChanged( int iOldState, int iNewState );
	CNetworkVar(unsigned char, m_iGameState);

	// misc
	virtual void CreateStandardEntities( void );	
	virtual bool IsMultiplayer();	
	bool CanFlareAutoaimAt(CASW_Marine* pMarine, CBaseEntity *pEntity);
	virtual bool ShouldCollide( int collisionGroup0, int collisionGroup1 );
	virtual const CViewVectors *GetViewVectors() const;
	
	// mission
	virtual bool GetMissionSuccess() { return m_bMissionSuccess; }
	virtual bool GetMissionFailed() { return m_bMissionFailed; }
	CNetworkVar(bool, m_bMissionRequiresTech);
	CNetworkVar(bool, m_bMissionSuccess);
	CNetworkVar(bool, m_bMissionFailed);

	// location
	CNetworkVar(int, m_nLocationID);
#ifdef CLIENT_DLL
	int m_nOldLocationID;
#endif
	
	// total amount of damage given to a marine by infestation (based on difficulty)
	int TotalInfestDamage();

	virtual bool	Damage_IsTimeBased( int iDmgType );			// Damage types that are time-based.
	virtual bool	Damage_ShouldGibCorpse( int iDmgType );		// Damage types that gib the corpse.
	virtual bool	Damage_NoPhysicsForce( int iDmgType );		// Damage types that don't have to supply a physics force & position.
	virtual bool	Damage_ShouldNotBleed( int iDmgType );		// Damage types that don't make the player bleed.
	//Temp: These will go away once DamageTypes become enums.
	virtual int		Damage_GetTimeBased( void );				// Actual bit-fields.
	virtual int		Damage_GetShouldGibCorpse( void );
	virtual int		Damage_GetNoPhysicsForce( void );
	virtual int		Damage_GetShouldNotBleed( void );

	// special game modes
#ifndef CLIENT_DLL
	void SetInitialGameMode();
	void SetCarnageMode(bool bCarnageMode);
	void SetUberMode(bool bUberMode);
	void SetHardcoreMode(bool bHardcoreMode);

	void StartTutorial(CASW_Player *pPlayer);
	bool ShouldQuickStart() { return m_bQuickStart; }
	bool m_bQuickStart;
	bool m_bEditingMap;
#else
	bool GetClassRestrictMessage( CScriptCreatedItem *pItem, wchar_t *unicodeOutput, int unicodeBufferSizeInBytes );

	// Gets called each frame
	virtual void Update( float frametime );
#endif
	bool IsCarnageMode() { return (m_iSpecialMode & ASW_SM_CARNAGE) != 0; }	
	bool IsUberMode() { return (m_iSpecialMode & ASW_SM_UBER) != 0; }	
	bool IsHardcoreMode() { return (m_iSpecialMode & ASW_SM_HARDCORE) != 0; }	
	int GetUnlockedModes() { return m_iUnlockedModes; }
	CNetworkVar(int, m_iSpecialMode);
	CNetworkVar(int, m_iUnlockedModes);

	virtual bool IsTopDown() { return true; }
	virtual const QAngle& GetTopDownMovementAxis();

	// special maps
	bool IsTutorialMap() { return m_bIsTutorial; }
	bool IsIntroMap() { return m_bIsIntro; }
	bool IsOutroMap() { return m_bIsOutro; }
	bool IsLobbyMap() { return m_bIsLobby; }
	bool IsRandomMap() { return m_bRandomMap; }

	bool m_bIsTutorial;
	bool m_bIsIntro;
	bool m_bIsOutro;
	bool m_bIsLobby;
	bool m_bRandomMap;

private:
	char m_szEquipDenial[128];

#ifdef CLIENT_DLL
	unsigned char m_nPriorGameState; // used to catch when gamestate has changed on the client.
#elif defined(GAME_DLL)
	IASW_Map_Builder *m_pMapBuilder;
	CServerNavMeshBuilder *m_pNavMeshBuilder;
	bool m_bMapBuildScheduled;
	EHANDLE m_hAnnouncer;
#endif
};

enum ASW_GameState
{
	ASW_GS_NONE = 0,
	ASW_GS_BRIEFING = 1,		// causes clients to launch their briefing frame
	ASW_GS_LAUNCHING = 2,		// server is spawning and equipping marines
	ASW_GS_INGAME = 3,
	ASW_GS_DEBRIEF = 4,			// causes clients to launch their debrief frame
	ASW_GS_CAMPAIGNMAP = 5,		// screen with hex map on
	ASW_GS_OUTRO = 6,			// todo: make clients show the credits scroller
};

enum ASW_Force_Ready
{
	ASW_FR_NONE = 0,
	ASW_FR_BRIEFING = 1,
	ASW_FR_RESTART = 2,
	ASW_FR_INGAME_RESTART = 3,
};

//-----------------------------------------------------------------------------
// Gets us at the Alien Swarm game rules
//-----------------------------------------------------------------------------
inline CAlienSwarm* ASWGameRules()
{
	return static_cast<CAlienSwarm*>(g_pGameRules);
}



#endif // ASW_GAMERULES_H
