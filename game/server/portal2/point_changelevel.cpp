//===== Copyright © Valve Corporation, All rights reserved. =================//
//
// Purpose: Level transition simplifications for Portal 2
//
//===========================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
//#include "tier0/memdbgon.h"
#include "memdbgoff.h"

#include "eventqueue.h"

#define LANDMARK_NAME	"__p2_landmark"

// Held while transition happens
static char st_szOriginMap[32] = "";
static char st_szDestinationMap[32] = "";

ConVar sv_transition_fade_time( "sv_transition_fade_time", "0.5", FCVAR_DEVELOPMENTONLY );

// =======================================================================
//
// =======================================================================
class CInfoLandmark : public CPointEntity
{
public:
	DECLARE_CLASS( CInfoLandmark, CPointEntity );
	virtual void Activate ( void )
	{
		BaseClass::Activate();
		SetName( AllocPooledString( LANDMARK_NAME ) );
	}
};

// Here we're just squatting on these entity names to make map editing simpler
LINK_ENTITY_TO_CLASS( info_landmark_entry, CInfoLandmark );
LINK_ENTITY_TO_CLASS( info_landmark_exit, CInfoLandmark );

// =======================================================================
//
// =======================================================================
class CPointChangelevel : public CPointEntity
{
public:
	DECLARE_CLASS( CPointChangelevel, CPointEntity );
	DECLARE_DATADESC()

private:
	void InputChangeLevel( inputdata_t &inputdata );
	void InputChangeLevelPostFade( inputdata_t &inputdata );

	// Outputs
	COutputEvent	m_OnChangeLevel;
};

// Global Savedata for base trigger
BEGIN_DATADESC( CPointChangelevel )

	DEFINE_INPUTFUNC( FIELD_STRING, "ChangeLevel", InputChangeLevel ),
	DEFINE_INPUTFUNC( FIELD_STRING, "ChangeLevelPostFade", InputChangeLevelPostFade ),

	DEFINE_OUTPUT( m_OnChangeLevel, "OnChangeLevel"),

END_DATADESC()

LINK_ENTITY_TO_CLASS( point_changelevel, CPointChangelevel );

//------------------------------------------------------------------------------
// Purpose: Deal with changing the level
//------------------------------------------------------------------------------
void CPointChangelevel::InputChangeLevel( inputdata_t &inputdata )
{
#ifdef PORTAL2
	// For Portal2, we want to fade the screen and sound before starting the transition
	float flFadeTime = sv_transition_fade_time.GetFloat();

	// Client handles the fade out
	CReliableBroadcastRecipientFilter allplayers;
	UserMessageBegin( allplayers, "TransitionFade" );
		WRITE_FLOAT( flFadeTime );
	MessageEnd();

	// Start the real transition after the fade is finished
	variant_t val;
	val.SetFloat( flFadeTime );
	g_EventQueue.AddEvent( this, "ChangeLevelPostFade", inputdata.value, flFadeTime, inputdata.pActivator, inputdata.pCaller, inputdata.nOutputID );
#else
	InputChangeLevelPostFade( inputdata );
#endif
}

//------------------------------------------------------------------------------
// Purpose: Deal with changing the level
//------------------------------------------------------------------------------
void CPointChangelevel::InputChangeLevelPostFade( inputdata_t &inputdata )
{
	// Mark that we are changing levels
	m_OnChangeLevel.FireOutput( inputdata.pActivator, this );

	// Store the destination map and the origin map away so we can refer to them before and after the transition
	Q_strncpy( st_szOriginMap, STRING( gpGlobals->mapname ), sizeof(st_szOriginMap) );
	Q_strncpy( st_szDestinationMap, inputdata.value.String(), sizeof(st_szDestinationMap) );

	// Kick off the loading process
	g_pGameRules->OnBeginChangeLevel( st_szDestinationMap, NULL );
	engine->ChangeLevel( st_szDestinationMap, LANDMARK_NAME );

	// FIXME: Currently entities will not have an opportunity to know they're outside the transition space
	// NotifyEntitiesOutOfTransition();
}

const char *ChangeLevel_DestinationMapName( void )
{
	return st_szDestinationMap;
}

const char *ChangeLevel_OriginMapName( void )
{
	return st_szOriginMap;
}

const char *ChangeLevel_GetLandmarkName( void )
{
	return LANDMARK_NAME;
}
