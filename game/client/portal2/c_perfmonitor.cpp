//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: Tracks performance characteristics and reports results to remote
// web service.
//
// $NoKeywords: $
//===========================================================================//

#include "cbase.h"
#include "fmtstr.h"
#include "platform.h"
#include "c_portal_player.h"
#include "c_weapon_portalgun.h"
#include "view.h"
#include "utlvector.h"
#include <time.h>
#include "shaderapi/gpumemorystats.h"
#if defined(_PS3)
#include "../../common/ps3/ps3_console.h"
#elif defined(_X360)
#include "../../common/xbox/xbox_console.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if 0 // DISABLED UNTIL IT NO LONGER BREAKS VXCONSOLE COMMS    ifndef _DEBUG // Only want perf data for non-debug builds

#define MAX_PERF_MSG 2048
#define MSG_CHUNK_SIZE 256

#if defined(_PS3)
static const char *szPerfMsgPrefix = "XPRF!";
#else
static const char *szPerfMsgPrefix = "XPRF";
#endif

// A debuggable function to break a message apart and send it via XBX_SendPrefixedMsg
void SendPerfMsg( const char *pMsg )
{
#if defined(_X360) || defined(_PS3)
	char *pNext = const_cast<char*>(pMsg);
	int iLen = Q_strlen(pMsg);
	const char *pEnd = pMsg + iLen;
	do 
	{
		if( *pNext == '\n' )
		{
			++pNext;
			continue;
		}

		// Break the string up into chunks delimited by newlines, max size 256 bytes
		const char *pNewline = strchr( pNext, '\n');
		const int ciBufferSize = MSG_CHUNK_SIZE - sizeof("XPRF!");
		const int ciChunkStep = pNewline ? MIN( ciBufferSize , pNewline - pNext + 1 ) : ciBufferSize;

		char szTempMsg[ ciBufferSize + 1 ];
		V_snprintf( szTempMsg, ciChunkStep + 1, pNext );
		szTempMsg[ciChunkStep] = '\0';
		XBX_SendPrefixedMsg( szPerfMsgPrefix, szTempMsg , true );
		pNext += ciChunkStep;

	} while ( pNext < pEnd );

  #else
  	DevMsg(2, pMsg);
  #endif
}

void PublishPerfSaves( void )
{
#if defined (_X360 ) || defined( _PS3 )
	XBX_SendRemoteCommand( "PublishPerfSaves()", true );
#endif
}

#define PerfMsg( szFormat, ... ) \
{ \
	if( !cl_perfmon_enabled.GetBool() || !s_pPerfMonitor->IsConnected() ) \
		return; \
	char	strTemp[MAX_PERF_MSG]; \
	V_snprintf( strTemp, sizeof( strTemp ), szFormat , ##__VA_ARGS__ ); \
	SendPerfMsg( strTemp ); \
}

class C_PerfMonitor : public CAutoGameSystemPerFrame
{
public:
	C_PerfMonitor( void );

	// Init, shutdown
	// return true on success. false to abort DLL init!
	virtual bool Init( void );
	virtual void Shutdown( void );

	// Level init, shutdown
	virtual void LevelInitPostEntity( void );
	virtual void LevelShutdownPreEntity( void );

	// Called before rendering
	virtual void PreRender( void );

	// Gets called each frame
	virtual void Update( float frametime );

	// Called after rendering
	virtual void PostRender( void );

	void Reset( void );

	bool IsConnected( void );

	// ConVar callbacks
	static void cl_perfmon_frames_to_average_changed_f( IConVar *var, const char *pOldValue, float flOldValue );
	static void cl_perfmon_enabled_changed_f( IConVar *var, const char *pOldValue, float flOldValue );
private:

	static void PerfmonOnConnect_f( void );

	uint64 GetLocalTimeInSeconds( void );

	uint64 GetSessionStartTime( void );

	void UpdateFramesToAverage( void );

	void StartSession( void );

	void SetupConnectionDelegates( void );

	uint32	m_uFramesBelowDesired;
	float	m_fPreviousFrameTime;
	float	m_fPeakFrametime;
	float	m_fMinFrametime;
	float	m_fLevelStartTime;
	uint32	m_uTotalFrames;
	float	m_fLastLowTime;
	float	m_fLastLowFramerate;
	char	m_szLastPerfMsg[MAX_PERF_MSG];
	CUtlVector<float>	m_FrametimeHistory;
	uint32	m_uOldestFrame;
	uint64	m_luSessionStartTime;
	bool	m_bSessionStarted;
	uint64 m_luLastLowTimeLong;
	float	m_fLastSaveTime;
	float	m_fLastMemoryDumpTime;
	int		m_uFramesToSkip;
};

static C_PerfMonitor *s_pPerfMonitor = new C_PerfMonitor();

static ConVar cl_perfmon_desired_framerate("cl_perfmon_desired_framerate", "25", FCVAR_DEVELOPMENTONLY | FCVAR_CLIENTDLL );
static ConVar cl_perfmon_enabled( "cl_perfmon_enabled", "0", FCVAR_DEVELOPMENTONLY | FCVAR_CLIENTDLL , "Enable perfmonitor.", C_PerfMonitor::cl_perfmon_enabled_changed_f );
static ConVar cl_perfmon_interval( "cl_perfmon_interval", "2", FCVAR_DEVELOPMENTONLY | FCVAR_CLIENTDLL );
static ConVar cl_perfmon_frames_until_dump( "cl_perfmon_frames_until_dump", "5", FCVAR_DEVELOPMENTONLY | FCVAR_CLIENTDLL );
static ConVar cl_perfmon_frames_to_average( "cl_perfmon_frames_to_average", "15", FCVAR_DEVELOPMENTONLY | FCVAR_CLIENTDLL, "The number of frames to use when computing the simple moving average of the framerate.", C_PerfMonitor::cl_perfmon_frames_to_average_changed_f );
static ConVar cl_perfmon_save_enabled( "cl_perfmon_save_enabled", "1", FCVAR_DEVELOPMENTONLY | FCVAR_CLIENTDLL, "Enable/disable save file creation when low perf areas are hit." );
static ConVar cl_perfmon_save_interval( "cl_perfmon_save_interval", "10", FCVAR_DEVELOPMENTONLY | FCVAR_CLIENTDLL, "The minimum amount of time (in seconds) between low perf saves." );
static ConVar cl_perfmon_memory_interval( "cl_perfmon_memory_interval", "5", FCVAR_DEVELOPMENTONLY | FCVAR_CLIENTDLL, "The time between perfmon memory stat messages." );
static ConVar cl_perfmon_skipped_frames( "cl_perfmon_skipped_frames", "3", FCVAR_DEVELOPMENTONLY | FCVAR_CLIENTDLL, "The number of frames to ignore after map load." );

C_PerfMonitor::C_PerfMonitor( void )
: CAutoGameSystemPerFrame("PerfMonitor")
, m_uFramesBelowDesired(0)
, m_fPreviousFrameTime(0)
, m_uOldestFrame(0)
, m_luSessionStartTime(0)
, m_bSessionStarted(false)
{
	m_szLastPerfMsg[0] = 0;
}

void C_PerfMonitor::Reset( void )
{
	UpdateFramesToAverage();
	FOR_EACH_VEC( m_FrametimeHistory, i)
	{
		m_FrametimeHistory[i] = FLT_MIN;
	}
	double dbCurrTime = Plat_FloatTime();
	m_fLevelStartTime = dbCurrTime;
	m_fMinFrametime = FLT_MAX;
	m_fPeakFrametime = 0;
	m_fPreviousFrameTime = dbCurrTime;
	m_uTotalFrames = 0;
	m_fLastLowFramerate = FLOAT32_MAX;
	m_fLastLowTime = dbCurrTime;
	m_szLastPerfMsg[0] = 0;
	m_luLastLowTimeLong = 0;
	m_fLastSaveTime = 0;
	m_fLastMemoryDumpTime = 0;
	m_uFramesToSkip = cl_perfmon_skipped_frames.GetInt();
}

bool C_PerfMonitor::Init( void )
{
	Reset();
	m_luSessionStartTime = GetLocalTimeInSeconds();

	// If the console isn't connected, add an OnConnect delegate to start the session
	if( IsConnected() )
	{
		StartSession();
	}
	else
	{
		SetupConnectionDelegates();
	}

	return true;
}

void C_PerfMonitor::Shutdown( void )
{

}

void C_PerfMonitor::LevelInitPostEntity( void )
{
	// Init map start values
	Reset();
}

void C_PerfMonitor::LevelShutdownPreEntity( void )
{
	if( !cl_perfmon_enabled.GetBool() )
		return;

	// Output map stats
	PerfMsg( "<MapEndNode map=\"%s\" timesubmitted=\"%llu\" totalframes=\"%i\" minframe=\"%f\" peakframe=\"%f\" avgframe=\"%f\"/>\n", 
		engine->GetLevelNameShort(),
		GetLocalTimeInSeconds(),
		m_uTotalFrames, 
		m_fMinFrametime, 
		m_fPeakFrametime, 
		(m_uTotalFrames/(Plat_FloatTime() - m_fLevelStartTime) ));

	// Tell VXConsole to publish the save files
	PublishPerfSaves();
}

void C_PerfMonitor::Update( float frametime )
{
	// Make sure the game's started
	if( !GetLocalPlayerIndex() )
		return;

	// Skip so many frames after map load
	if( m_uFramesToSkip > 0 )
	{
		--m_uFramesToSkip;
		return;
	}

	// Update the frame timer
	float fCurrTime = (float)Plat_FloatTime();
	float fElapsedTime = fCurrTime - m_fPreviousFrameTime;
	m_fPreviousFrameTime = fCurrTime;
	++m_uTotalFrames;

	// Send memory stats every so often
	if( cl_perfmon_memory_interval.GetFloat() < fCurrTime - m_fLastMemoryDumpTime )
	{
		m_fLastMemoryDumpTime = fCurrTime;

		// Get memory stats
		size_t usedMemory, freeMemory;
		g_pMemAlloc->GlobalMemoryStatus( &usedMemory, &freeMemory );

		GPUMemoryStats stats;
		materials->GetGPUMemoryStats( stats );
		char szMemoryMsg[MAX_PERF_MSG] = {0};

		V_snprintf( szMemoryMsg, ARRAYSIZE(szMemoryMsg),
			"<MemoryNode map=\"%s\" timesubmitted=\"%llu\" mainfree=\"%f\" gpufree=\"%f\" textures=\"%f\" rendtargs=\"%f\" vbs=\"%f\" ibs=\"%f\" unknown=\"%f\" />\n" ,
			engine->GetLevelNameShort(),
			GetLocalTimeInSeconds(),
			freeMemory/1024.0f,
			stats.nGPUMemFree/1024.0f,
			stats.nTextureSize/1024.0f, 
			stats.nRTSize/1024.0f, 
			stats.nVBSize/1024.0f, 
			stats.nIBSize/1024.0f, 
			stats.nUnknown/1024.0f );

		PerfMsg( szMemoryMsg );
	}

	// Track the simple moving average of the frametime, recording the lowest every so many seconds
	m_FrametimeHistory[m_uOldestFrame] = fElapsedTime;
	float fAvgFrameTime = 0.0f;
	int iFramesToAvg = cl_perfmon_frames_to_average.GetInt();
	for( int i=0; i < iFramesToAvg; ++i )
	{
		fAvgFrameTime += m_FrametimeHistory[ (m_uOldestFrame + i) % iFramesToAvg ] * 1 / (float)iFramesToAvg;
	}
	m_uOldestFrame = (m_uOldestFrame + 1) % iFramesToAvg;
	float fSMAFramerate = 1 / fAvgFrameTime;

	// Track frames below desired framerate
	if( fAvgFrameTime > m_fPeakFrametime )
	{
		m_fPeakFrametime = fAvgFrameTime;
	}
	if( fAvgFrameTime < m_fMinFrametime )
	{
		m_fMinFrametime = fAvgFrameTime;
	}

	if( !cl_perfmon_enabled.GetBool() || !m_bSessionStarted )
		return;

	// If cl_perfmon_interval has passed, record the low perf spot
	if( fCurrTime - m_fLastLowTime > cl_perfmon_interval.GetFloat() && m_szLastPerfMsg[0] != 0 )
	{
		m_fLastLowTime = fCurrTime;
		m_fLastLowFramerate = FLT_MAX;
		PerfMsg(m_szLastPerfMsg);
		m_szLastPerfMsg[0] = 0;
		m_uFramesBelowDesired = 0;

		if( cl_perfmon_save_enabled.GetBool() && cl_perfmon_save_interval.GetFloat() < fCurrTime - m_fLastSaveTime )
		{
			m_fLastSaveTime = fCurrTime;
			engine->ClientCmd( CFmtStr("minisave lowframe_%lu", m_luLastLowTimeLong) );
		}
	}

	// If the current SMA is higher than the desired, skip it
	if( cl_perfmon_desired_framerate.GetInt() < fSMAFramerate )
	{
		return;
	}

	// If the SMA is lower than the last recorded, save the current frame as the lowest
	if( m_fLastLowFramerate < fSMAFramerate )
	{
		return;
	}

	// If a save game is being written, ignore the SMA
	if( engine->IsSaveInProgress() )
	{
		return;
	}

	// Record the framerate and long time of submission
	m_fLastLowFramerate = fSMAFramerate;
	m_luLastLowTimeLong = GetLocalTimeInSeconds();

	// Send the first part of the perf message.
	char szLowFrameMsg[MAX_PERF_MSG];
	int iCurrChar = V_snprintf( szLowFrameMsg, 
		MAX_PERF_MSG, 
		"<LowFrameNode map=\"%s\" timesubmitted=\"%llu\" framerate=\"%f\" frame=\"%i\">\n"
		"\t<Players>\n", 
		engine->GetLevelNameShort(),
		m_luLastLowTimeLong,
		fSMAFramerate,
		m_uTotalFrames);

	// Fill in player information
	FOR_EACH_VALID_SPLITSCREEN_PLAYER( hh )
	{
		C_BasePlayer *pl = C_BasePlayer::GetLocalPlayer( hh );
		if ( !pl )
		{
			continue;
		}

		// Get player position, angle, and both portal positions
		Vector vPlayerPos = pl->GetAbsOrigin();
		QAngle vPlayerAng = MainViewAngles(hh);
		CPortal_Player *pPortalPlayer = ToPortalPlayer( pl );
		Assert(pPortalPlayer);

		Vector vBluePortalPos(0,0,0);
		QAngle vBluePortalAng(0,0,0);
		Vector vOrangePortalPos(0,0,0);
		QAngle vOrangePortalAng(0,0,0);

		C_WeaponPortalgun *pPortalgun = dynamic_cast<C_WeaponPortalgun*>( pPortalPlayer->GetActiveWeapon() );
		if ( pPortalgun != NULL )
		{
			pPortalgun->GetPrimaryPortalPosition( vBluePortalPos, vBluePortalAng );
			pPortalgun->GetSecondaryPortalPosition( vOrangePortalPos, vOrangePortalAng );
		}

		iCurrChar += V_snprintf( szLowFrameMsg + iCurrChar, 
			MAX_PERF_MSG - iCurrChar,
			"\t\t<Player index=\"%i\">\n"
			"\t\t\t<Position x=\"%f\" y=\"%f\" z=\"%f\"/>\n"
			"\t\t\t<Angle x=\"%f\" y=\"%f\" z=\"%f\"/>\n"
			"\t\t\t<BluePortalPos x=\"%f\" y=\"%f\" z=\"%f\"/>\n"
			"\t\t\t<BluePortalAng x=\"%f\" y=\"%f\" z=\"%f\"/>\n"
			"\t\t\t<OrangePortalPos x=\"%f\" y=\"%f\" z=\"%f\"/>\n"
			"\t\t\t<OrangePortalAng x=\"%f\" y=\"%f\" z=\"%f\"/>\n"
			"\t\t</Player>\n",
			hh, 
			vPlayerPos.x, 
			vPlayerPos.y, 
			vPlayerPos.z, 
			vPlayerAng.x, 
			vPlayerAng.y, 
			vPlayerAng.z,
			vBluePortalPos.x,
			vBluePortalPos.y,
			vBluePortalPos.z,
			vBluePortalAng.x,
			vBluePortalAng.y,
			vBluePortalAng.z,
			vOrangePortalPos.x,
			vOrangePortalPos.y,
			vOrangePortalPos.z,
			vOrangePortalAng.x,
			vOrangePortalAng.y,
			vOrangePortalAng.z);
	}

	// Send perf message
	V_snprintf( m_szLastPerfMsg, MAX_PERF_MSG, "%s%s", szLowFrameMsg, "\t</Players>\n</LowFrameNode>\n" );
}

void C_PerfMonitor::PreRender( void )
{

}

void C_PerfMonitor::PostRender( void )
{

}

uint64 C_PerfMonitor::GetLocalTimeInSeconds( void )
{
	time_t now;
	time(&now);
	return (uint64)now;
}

void C_PerfMonitor::UpdateFramesToAverage( void )
{
	m_FrametimeHistory.SetCount( cl_perfmon_frames_to_average.GetInt() );
}

uint64 C_PerfMonitor::GetSessionStartTime( void )
{
	return m_luSessionStartTime;
}

void C_PerfMonitor::StartSession( void )
{
	if( m_bSessionStarted || !cl_perfmon_enabled.GetBool() || !IsConnected() )
	{
		return;
	}

	// Send a start session message
	Msg("Perfmon session started.\n");
	PerfMsg( "<SessionNode starttime=\"%llu\"/>\n", GetSessionStartTime() );
	m_bSessionStarted = true;
}

void C_PerfMonitor::cl_perfmon_frames_to_average_changed_f( IConVar *var, const char *pOldValue, float flOldValue )
{
	s_pPerfMonitor->UpdateFramesToAverage( );
}

void C_PerfMonitor::cl_perfmon_enabled_changed_f( IConVar *var, const char *pOldValue, float flOldValue )
{
	// If perfmon is enabled for the first time, create a new session
	s_pPerfMonitor->StartSession();
}

void C_PerfMonitor::PerfmonOnConnect_f( void )
{
	s_pPerfMonitor->StartSession();
}

bool C_PerfMonitor::IsConnected( void )
{
#if defined(_PS3)
	return g_pValvePS3Console->IsConsoleConnected();
#elif defined(_X360)
	return g_pXboxConsole->IsConsoleConnected();
#else
return true;
#endif
}

void C_PerfMonitor::SetupConnectionDelegates( void )
{
#if defined(_PS3)
	if( !g_pValvePS3Console->IsConsoleConnected() )
	{
		g_pValvePS3Console->AddOnConnectDelegate(PerfmonOnConnect_f);
		return;
	}
#endif
	StartSession();
}

CON_COMMAND_F( cl_upload_perf_saves, "Force upload of cached perf saved", FCVAR_DONTRECORD | FCVAR_DEVELOPMENTONLY )
{
	if( s_pPerfMonitor->IsConnected() )
	{
		PublishPerfSaves();
	}
}
#endif // #ifndef _DEBUG
