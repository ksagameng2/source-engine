//========= Copyright © 1996-2011, Valve Corporation, All rights reserved. ============//
//
//	Keeps track of players score in competitive multiplayer portal match
//
//=============================================================================//
#include "cbase.h"

#include "vs_game_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CInfoPortalScore : public CBaseEntity
{
public:
	DECLARE_CLASS( CInfoPortalScore, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CInfoPortalScore( void );

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual int UpdateTransmitState( void );

	void ScoreThink( void );
	void CountdownThink( void );

	void InputStartGame( inputdata_t &inputdata );
	void InputResetScore( inputdata_t &inputdata );

	void InputAddBlueScore( inputdata_t &inputdata );
	void InputAddOrangeScore( inputdata_t &inputdata );

private:
	CNetworkVar( int, m_nBlueScore );
	CNetworkVar( int, m_nBlueRounds );
	CNetworkVar( int, m_nOrangeScore );
	CNetworkVar( int, m_nOrangeRounds );
	CNetworkVar( float, m_flTotalTime );
	CNetworkVar( string_t, m_strGameDescription );
	CNetworkVar( int, m_nRoundsToWin );
	float m_flStartTime;

	float m_flNextTimerSoundTime;

	bool m_bShowCountdown;
	bool m_bInSuddenDeath;

	void ResetScore( void );
	bool IsGameOver( void );

	COutputEvent m_OnBlueWin;
	COutputEvent m_OnOrangeWin;
	COutputEvent m_OnTie;
	COutputEvent m_OnGameStart;
	COutputEvent m_OnGameEnd;
	COutputEvent m_OnRoundEnd;
	COutputEvent m_OnSuddenDeath;
};


IMPLEMENT_SERVERCLASS_ST( CInfoPortalScore, DT_InfoPortalScore )
	SendPropInt( SENDINFO( m_nBlueScore ) ),
	SendPropInt( SENDINFO( m_nOrangeScore ) ),
	SendPropInt( SENDINFO( m_nBlueRounds ) ),
	SendPropInt( SENDINFO( m_nOrangeRounds ) ),
	SendPropInt( SENDINFO( m_nRoundsToWin ) ),
	SendPropFloat( SENDINFO( m_flTotalTime ) ),
	SendPropStringT( SENDINFO( m_strGameDescription ) )
END_SEND_TABLE()

BEGIN_DATADESC( CInfoPortalScore )
	DEFINE_THINKFUNC( ScoreThink ),
	DEFINE_THINKFUNC( CountdownThink ),

	DEFINE_FIELD( m_flStartTime, FIELD_TIME ),

	DEFINE_KEYFIELD( m_flTotalTime, FIELD_FLOAT, "GameTime" ),
	DEFINE_KEYFIELD( m_bShowCountdown, FIELD_BOOLEAN, "DisplayCountdown" ),
	DEFINE_KEYFIELD( m_strGameDescription, FIELD_STRING, "GameDescription" ),
	DEFINE_KEYFIELD( m_nRoundsToWin, FIELD_INTEGER, "RoundsToWin"),

	DEFINE_INPUTFUNC( FIELD_VOID, "StartGame", InputStartGame ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ResetScore", InputResetScore ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "AddBlueScore", InputAddBlueScore ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "AddOrangeScore", InputAddOrangeScore ),

	DEFINE_OUTPUT( m_OnBlueWin, "OnBlueWin" ),
	DEFINE_OUTPUT( m_OnOrangeWin, "OnOrangeWin" ),
	DEFINE_OUTPUT( m_OnTie, "OnTie" ),
	DEFINE_OUTPUT( m_OnGameStart, "OnGameStart" ),
	DEFINE_OUTPUT( m_OnGameEnd, "OnGameEnd" ),
	DEFINE_OUTPUT( m_OnRoundEnd, "OnRoundEnd" ),
	DEFINE_OUTPUT( m_OnSuddenDeath, "OnSuddenDeath" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( info_portal_score, CInfoPortalScore );

CInfoPortalScore::CInfoPortalScore( void )
				: m_nOrangeScore( 0 ),
				  m_nOrangeRounds( 0 ),
				  m_nBlueScore( 0 ),
				  m_nBlueRounds( 0 ),
				  m_flTotalTime( 0.0f ),
				  m_flStartTime( 0.0f ),
				  m_flNextTimerSoundTime( 0.0f ),
				  m_nRoundsToWin( 0 ),
				  m_bShowCountdown( false ),
				  m_bInSuddenDeath( false )

{
}

void CInfoPortalScore::Precache( void )
{
	BaseClass::Precache();

	PrecacheScriptSound( "World.ApertureFacilityAlarm" );
	PrecacheScriptSound( "World.CoreElevatorArrival" );
	PrecacheScriptSound( "Portal.room1_TickTock" );
	PrecacheScriptSound( "glados.COOP_TEAMWORK_EXERCISE_ALT13" );
}

void CInfoPortalScore::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

	ResetScore();
}


void CInfoPortalScore::ScoreThink( void )
{
	float flRemainingGameTime = m_flTotalTime - ( gpGlobals->curtime - m_flStartTime );

	if( flRemainingGameTime <= 11.0f && m_flNextTimerSoundTime == 0.0f )
	{
		m_flNextTimerSoundTime = gpGlobals->curtime + 1.0f;
	}

	if( gpGlobals->curtime >= m_flNextTimerSoundTime )
	{
		m_flNextTimerSoundTime = gpGlobals->curtime + 1.0f;

		CReliableBroadcastRecipientFilter filter;
		if( flRemainingGameTime <= 3.0f )
		{
			EmitSound( filter, -1 /*SOUND_FROM_LOCAL_PLAYER*/, "World.ApertureFacilityAlarm" );
		}
		else if( flRemainingGameTime <= 10.0f )
		{
			EmitSound( filter, -1 /*SOUND_FROM_LOCAL_PLAYER*/, "Portal.room1_TickTock" );
		}
	}

	if( IsGameOver() )
	{
		bool bMatchWon = false;
		bool bRoundWon = false;
		VSGameWinner winner = TIE_GAME;

		//Check who won the game
		if( m_nBlueScore > m_nOrangeScore )
		{
			m_nBlueRounds++;
			winner = BLUE_WINNER;
			bRoundWon = true;
	
			if( m_nBlueRounds == m_nRoundsToWin )
			{
				m_OnBlueWin.FireOutput( this, this );
				bMatchWon = true;
			}
		}
		else if( m_nOrangeScore > m_nBlueScore )
		{
			m_nOrangeRounds++;
			winner = ORANGE_WINNER;
			bRoundWon = true;

			if( m_nOrangeRounds == m_nRoundsToWin )
			{
				m_OnOrangeWin.FireOutput( this, this );
				bMatchWon = true;
			}
		}

		if( bMatchWon )	// Match over.  Show the winner
		{
			m_OnGameEnd.FireOutput( this, this );

			CReliableBroadcastRecipientFilter filter;
			EmitSound( filter, -1 /*SOUND_FROM_LOCAL_PLAYER*/, "glados.COOP_TEAMWORK_EXERCISE_ALT13" );

			m_bInSuddenDeath = false;
			//Tell all the players who won the game
			CReliableBroadcastRecipientFilter player;
			player.AddAllPlayers();
			UserMessageBegin( player, "MPVSGameOver" );
			WRITE_BYTE( winner );
			MessageEnd();
		}
		else if( bRoundWon ) // Round over.  Reset players, scores, arena
		{
			m_bInSuddenDeath = false;
			// Tell all the players that the round has reset
			CReliableBroadcastRecipientFilter player;
			player.AddAllPlayers();
			UserMessageBegin( player, "MPVSRoundEnd" );
			WRITE_BYTE( winner );
			MessageEnd();

			m_OnRoundEnd.FireOutput( this, this );
		}
		else if( !m_bInSuddenDeath )	// SUDDEN DEATH
		{
			m_bInSuddenDeath = true;
			m_OnSuddenDeath.FireOutput( this, this );
		}

		if( !m_bInSuddenDeath )
			SetThink( NULL );
		else
			SetNextThink( gpGlobals->curtime + 0.1f );
			
	}
	else
	{
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}


void CInfoPortalScore::CountdownThink( void )
{
	float flCountdownTime = gpGlobals->curtime - m_flStartTime;

	CReliableBroadcastRecipientFilter filter;
	if( flCountdownTime > 1.0f && flCountdownTime <= 4.0f )
	{
		EmitSound( filter, -1 /*SOUND_FROM_LOCAL_PLAYER*/, "World.ApertureFacilityAlarm" );
	}
	else if( flCountdownTime > 4.0f )
	{
		EmitSound( filter, -1 /*SOUND_FROM_LOCAL_PLAYER*/, "World.CoreElevatorArrival" );
	}

	if( flCountdownTime > 4.0f )
	{
		m_flStartTime = gpGlobals->curtime;
		SetThink( &CInfoPortalScore::ScoreThink );
		SetNextThink( gpGlobals->curtime );
		m_OnGameStart.FireOutput( this, this );
	}
	else
	{
		SetNextThink( gpGlobals->curtime + 1.0f );
	}
}


void CInfoPortalScore::ResetScore( void )
{
	m_nBlueScore = 0;
	m_nOrangeScore = 0;
}


bool CInfoPortalScore::IsGameOver( void )
{
	return gpGlobals->curtime - m_flStartTime > m_flTotalTime;
}


int CInfoPortalScore::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_ALWAYS );
}


void CInfoPortalScore::InputStartGame( inputdata_t &inputdata )
{
	m_flStartTime = gpGlobals->curtime;
	m_bInSuddenDeath = false;

	if( m_bShowCountdown )
	{
		SetThink( &CInfoPortalScore::CountdownThink );
		SetNextThink( gpGlobals->curtime );
	}
	else
	{
		m_OnGameStart.FireOutput( this, this );
		SetThink( &CInfoPortalScore::ScoreThink );
		SetNextThink( gpGlobals->curtime );
	}

	//Tell all the players that the game has started
	CReliableBroadcastRecipientFilter player;
	player.AddAllPlayers();
	UserMessageBegin( player, "MPVSGameStart" );
	WRITE_BYTE( m_bShowCountdown );
	MessageEnd();
}

void CInfoPortalScore::InputResetScore( inputdata_t &inputdata )
{
	ResetScore();
}

void CInfoPortalScore::InputAddBlueScore( inputdata_t &inputdata )
{
	m_nBlueScore += inputdata.value.Int();
}


void CInfoPortalScore::InputAddOrangeScore(  inputdata_t &inputdata )
{
	m_nOrangeScore += inputdata.value.Int();
}
