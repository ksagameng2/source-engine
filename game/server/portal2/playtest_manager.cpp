//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
//===============================================================================

#include "cbase.h"

//#include "portal_gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sv_record_playtest( "sv_record_playtest", "0", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY, "Indicates that we want to record a playtest demo." );
ConVar sv_playtest_basename( "sv_playtest_basename", "", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY );
ConVar sv_playtest_increment( "sv_playtest_increment", "0", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY );


// TEMP HACK

class CPlaytestManager : public CBaseEntity
{
	DECLARE_CLASS( CPlaytestManager, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();
public:
	CPlaytestManager( void );

	virtual void Spawn( void );
	virtual int UpdateTransmitState( void );

	void InputStartRecording( inputdata_t &inputdata );
	void InputStopRecording(  inputdata_t &inputdata );
	void InputStopRecordingAbrupt( inputdata_t &inputdata );

private:

	void StopRecording();

	bool m_bActiveRecording;

	CNetworkVar( bool, m_bUploadDemo );
	CNetworkVar( bool, m_bAbruptStop );
	
};


BEGIN_DATADESC( CPlaytestManager )
	DEFINE_INPUTFUNC( FIELD_VOID, "StartRecording", InputStartRecording ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StopRecording", InputStopRecording ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StopRecordingAbrupt", InputStopRecordingAbrupt ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CPlaytestManager, DT_PlaytestManager )
	SendPropBool( SENDINFO( m_bUploadDemo ) ),
	SendPropBool( SENDINFO( m_bAbruptStop ) ), 
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( playtest_manager, CPlaytestManager );


CPlaytestManager::CPlaytestManager( void ) : m_bUploadDemo( false ), m_bAbruptStop( false ), m_bActiveRecording( false )
{

}


void CPlaytestManager::Spawn( void )
{
	BaseClass::Spawn();
}


int CPlaytestManager::UpdateTransmitState()
{
	// ALWAYS transmit to all clients.
	return SetTransmitState( FL_EDICT_ALWAYS );
}


void CPlaytestManager::InputStartRecording( inputdata_t &inputdata )
{
	// if we're recording in this map
	if ( sv_record_playtest.GetBool() )
	{

		// if this got triggered somehow while we're already recording
		if ( m_bActiveRecording )
		{
			// don't do anything
			return;
		}

		// mark that we're now recording
		m_bActiveRecording = true;
		
		// if we're starting the map for the first time (not post-death)
		if ( !V_stricmp( sv_playtest_basename.GetString(), "")  )
		{
			// set the demo file name we're going to record to
			struct tm time;
			Plat_GetLocalTime( &time );

			char szBaseName[ MAX_PATH ];
			V_snprintf( szBaseName, sizeof( szBaseName ), "%s_%04d_%02d_%02d__%02d_%02d_%02d",
				gpGlobals->mapname.ToCStr(), time.tm_year+1900, time.tm_mon+1, time.tm_mday, time.tm_hour, time.tm_min, time.tm_sec );

			sv_playtest_basename.SetValue( V_UnqualifiedFileName( szBaseName ) );

			// const char *pTempName = sv_playtest_basename.GetString();
			sv_playtest_increment.SetValue( 0 );
		}

		int nCurrentIncrement = sv_playtest_increment.GetInt() + 1;
		char szFullPlaytestName[ MAX_PATH ];
		V_snprintf( szFullPlaytestName, sizeof( szFullPlaytestName ), "%s_%d.dem",  sv_playtest_basename.GetString(), nCurrentIncrement );//V_UnqualifiedFileName( sv_playtest_basename.GetString() ), s_nPlaytestIncrement );
		sv_playtest_increment.SetValue( nCurrentIncrement );

		char szCommand[ MAX_PATH ];
		V_snprintf( szCommand, sizeof(szCommand), "record %s", szFullPlaytestName );		  

		// tell the clients to start recording
		for ( int i = 1; i <= gpGlobals->maxClients; ++i )
		{
			CBasePlayer *pl = UTIL_PlayerByIndex( i );
			if ( !pl )
				continue;

			edict_t *pClient = pl->edict();
			if ( !pClient || !pClient->GetUnknown() )
				continue;

			engine->ClientCommand( pClient, UTIL_VarArgs( "%s\n", szCommand ) );
		}
	}
}


void CPlaytestManager::StopRecording()
{
	// mark that we no longer have an active recording
	m_bActiveRecording = false;

	// tell the clients to stop recording
	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *pl = UTIL_PlayerByIndex( i );
		if ( !pl )
			continue;

		edict_t *pClient = pl->edict();
		if ( !pClient || !pClient->GetUnknown() )
			continue;

		engine->ClientCommand( pClient, "stop" );
	}

	// set convar to not record further demos
	sv_record_playtest.SetValue( false );

	// indicate to client entity that it can now upload the demo
	m_bUploadDemo = true;
}


void CPlaytestManager::InputStopRecording( inputdata_t &inputdata )
{
	if ( sv_record_playtest.GetBool() )
	{
		StopRecording();
	}
}


void CPlaytestManager::InputStopRecordingAbrupt( inputdata_t &inputdata )
{
	// tell the client it is an abrupt exit - return to menu when done
	m_bAbruptStop = true;
	StopRecording();
}
