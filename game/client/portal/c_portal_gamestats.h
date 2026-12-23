//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#if !defined( PORTAL_CLIENTGAMESTATS_H ) && !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
#define PORTAL_CLIENTGAMESTATS_H
#ifdef _WIN32
#pragma once
#endif

#include "gamestats.h"
#include "gameeventlistener.h"
#include "utlvector.h"
#include "../shared/portal/portal_gamestats_shared.h"
#include "matchmaking/imatchframework.h"

class CPortal_Player;
class CPortal_StuckPlayer;
struct SUIUsage;
struct SMicUsage;
struct SAchievementData;
struct SSessionData;

typedef CUtlVector< CPortal_StuckPlayer* > VectorStuckPlayer;
typedef CUtlVector< SUIUsage* > VectorUIUsage;
typedef CUtlVector< SMicUsage* > VectorMicUsage;
typedef CUtlVector< SAchievementData* > VectorAchievementData;

// Stats tracked once per mission, tracks various non-damaging weapon stats
struct SConfigStats : public BaseStatData 
{
	SConfigStats() { m_bUseGlobalData = false; m_StereoRendering = false; }

	char m_TextLanguage[64];
	char m_AudioLanguage[64];
	char m_CountryCode[64];
	byte m_ReverseMouse;
	byte m_AllowConsole;
	byte m_AllowGamepad;
	byte m_OpenMic;
	byte m_ColorBlind;
	byte m_Captions;
	byte m_LowViolence;
	byte m_Vsync;
	byte m_BufferingMode;
	byte m_StereoRendering;

	BEGIN_STAT_TABLE( "P2ConfigData" )
		REGISTER_STAT_STRING( m_TextLanguage )
		REGISTER_STAT_STRING( m_AudioLanguage )
		REGISTER_STAT_STRING( m_CountryCode )
		REGISTER_STAT( m_ReverseMouse )
		REGISTER_STAT( m_AllowConsole )
		REGISTER_STAT( m_AllowGamepad )
		REGISTER_STAT( m_OpenMic )
		REGISTER_STAT( m_ColorBlind )
		REGISTER_STAT( m_Captions )
		REGISTER_STAT( m_LowViolence )
		REGISTER_STAT( m_Vsync )
		REGISTER_STAT( m_BufferingMode )
		REGISTER_STAT( m_StereoRendering )
	END_STAT_TABLE()
};

struct SUIUsage : public BaseStatData
{
	SUIUsage( uint64 xuid, const char* action, uint64 gameFlags, const char* map ):
	m_PlayerID( xuid ),
	m_GameFlags( gameFlags )
	{ 
		m_bUseGlobalData = false;
		if ( map )
			V_strncpy( m_Map, map, ARRAYSIZE( m_Map ) );
		else
			V_strncpy( m_Map, "none", ARRAYSIZE( m_Map ) );

		if ( action )
			V_strncpy( m_Action, action , ARRAYSIZE( m_Action ) );
		else
			V_strncpy( m_Action, "none", ARRAYSIZE( m_Action ) );
		
	}

	uint64 m_PlayerID;
	uint64 m_GameFlags;
	char   m_Action[64];
	char   m_Map[64];

	BEGIN_STAT_TABLE( "P2UIUsageData" )
		REGISTER_STAT_NAMED( m_PlayerID, "PlayerID" )
		REGISTER_STAT_NAMED( m_GameFlags, "GameFlags" )
		REGISTER_STAT_STRING_NAMED( m_Action, "ActionID" )
		REGISTER_STAT_STRING_NAMED( m_Map, "MapID" )
	END_STAT_TABLE()
};

struct SMicUsage : public BaseStatData
{
	SMicUsage( uint64 xuid, float speakDuration, float startSpeechTime, Vector pos, Vector look ) 
		: m_PlayerID( xuid ),
		m_SpeakDuration( speakDuration ),
		m_StartSpeechTime( startSpeechTime ),
		m_Position( pos ),
		m_Look( look )
	{ 
		m_bUseGlobalData = true; 
	}

	float m_SpeakDuration;
	float m_StartSpeechTime;
	Vector m_Position;
	Vector m_Look;
	uint64 m_PlayerID;

	BEGIN_STAT_TABLE( "P2MicUsage" )
		REGISTER_STAT_NAMED( m_SpeakDuration, "SpeakDuration" )
		REGISTER_STAT_NAMED( m_StartSpeechTime, "StartSpeakTime" )
		REGISTER_STAT_POSITION_NAMED( m_Position, "Position" )
		REGISTER_STAT_POSITION_NAMED( m_Look, "Look" )
		REGISTER_STAT_NAMED( m_PlayerID, "PlayerID" )
	END_STAT_TABLE()
};

struct SAchievementData : public BaseStatData 
{
	SAchievementData( const char *achieveID, const Vector &position, uint64 playerID ) : m_Position( position ), m_PlayerID( playerID )
	{
		if ( achieveID )
			V_strncpy( m_AchievementID, achieveID, ARRAYSIZE( m_AchievementID ) );
		else
			V_strncpy( m_AchievementID, "unknown", ARRAYSIZE( m_AchievementID ) );
	}

	char   m_AchievementID[64];
	Vector	m_Position;
	uint64	m_PlayerID;

	BEGIN_STAT_TABLE( "P2AchievementData" )
		REGISTER_STAT_POSITION( m_Position )
		REGISTER_STAT( m_PlayerID )
		REGISTER_STAT_STRING( m_AchievementID )
	END_STAT_TABLE()
};

struct SSessionData : public BaseStatData
{
	SSessionData() 
	{
		m_bUseGlobalData = false;
		Clear();
	}

	void Clear( void )
	{
		m_PlayerID = 0;
		m_StartTime = 0;
		m_EndTime = 0;
		m_TotalTime = 0;
		m_GameType = 0;
		m_StartMapID[0] = NULL;
		m_EndMapID[0] = NULL;
		m_NumMapsCompleted = 0;
		m_FinishedGame = 0;
		m_PlayingWithFriend = 0;
		MatchMakingMethod = 0;
	}

	uint64 m_PlayerID;
	uint64 m_StartTime;
	uint64 m_EndTime;
	uint64 m_TotalTime;
	uint8 m_GameType;
	char m_StartMapID[64];
	char m_EndMapID[64];
	uint32 m_NumMapsCompleted;
	uint8 m_FinishedGame;
	uint8 m_PlayingWithFriend;
	uint32 MatchMakingMethod;

	BEGIN_STAT_TABLE( "P2SessionData" )
		REGISTER_STAT_NAMED( m_PlayerID, "PlayerID" )
		REGISTER_STAT_NAMED( m_StartTime, "StartTime" )
		REGISTER_STAT_NAMED( m_EndTime, "EndTime" )
		REGISTER_STAT_NAMED( m_TotalTime, "TotalTime" )
		REGISTER_STAT_NAMED( m_GameType, "GameType" )
		REGISTER_STAT_STRING_NAMED( m_StartMapID, "StartMapID" )
		REGISTER_STAT_STRING_NAMED( m_EndMapID, "EndMapID" )
		REGISTER_STAT_NAMED( m_NumMapsCompleted, "NumMapsCompleted" )
		REGISTER_STAT_NAMED( m_FinishedGame, "FinishedGame" )
		REGISTER_STAT_NAMED( m_PlayingWithFriend, "PlayingWithFriend" )
		REGISTER_STAT_NAMED( MatchMakingMethod, "MatchMakingMethod" )
	END_STAT_TABLE()
};

class C_CPortalGameStats : public CBaseGameStats, public CGameEventListener, public CAutoGameSystemPerFrame, public IGameStatTracker, public IMatchEventsSink
{
public:

	// Constructor/Destructor.
	C_CPortalGameStats( void )
	{
		m_bSessionActive = false;
		m_pSessionData	= NULL;
		m_pConfigData	= NULL;
	}

	virtual ~C_CPortalGameStats( void )
	{
	}

	virtual void OnEvent( KeyValues *pEvent );

	virtual void Event_LevelInit( void );
	virtual void Event_LevelShutdown( float flElapsed );
	virtual void Event_UIEvent( uint64 xuid, const char* action, uint64 gameFlags, const char *map );
	virtual void Event_MicUsage( int iIndex, float flDuration, float flStartTime );

#ifdef PORTAL2_PUZZLEMAKER
	void StartNewEditorSession( int nGameType );
	void Event_PuzzleMakerActivate();
	void Event_PuzzleMakerDeactivate();
	void Event_PuzzleMakerStartEditing();
	void Event_PuzzleMakerStartPreviewing();
#endif // PORTAL2_PUZZLEMAKER

	virtual bool ShouldSendDataOnLevelShutdown() { return true; }
	virtual bool ShouldSendDataOnAppShutdown() { return true; }
	virtual void FireGameEvent( IGameEvent * event ) {}
	virtual bool UseOldFormat() { return false; }
	virtual void Update( float frametime );
	virtual bool AddDataForSend( KeyValues *pKV, StatSendType_t sendType );
	virtual void SubmitGameStats( KeyValues *pKV );
	void AddMapData( void );
	void AddSessionData( bool bEndSession = true );
	void SetGameType();
	virtual void OnSessionStart( void );
	virtual void OnSessionEnd( void );

	virtual bool Init( void );
	virtual void Shutdown( void );

	virtual StatContainerList_t* GetStatContainerList( void )
	{
		return s_StatLists;
	}

private:

	void GetConfigData( void );

	// A static list of all the stat containers, one for each data structure being tracked
	static StatContainerList_t * s_StatLists;

	VectorStuckPlayer	m_VectorStuckPlayer;
	VectorUIUsage		m_VectorUIUsage;
	VectorMicUsage		m_VectorMicUsage;
	VectorAchievementData		m_AchievementData;
	SConfigStats		*m_pConfigData;
	SSessionData		*m_pSessionData;
	bool				m_bSessionActive;
};

extern C_CPortalGameStats g_PortalGameStats;

#endif

