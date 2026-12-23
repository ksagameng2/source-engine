//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Implements the big scary boom-boom machine Antlions fear.
//
//=============================================================================//

#include "cbase.h"
#include "indicator_panel.h"
#include "envmessage.h"
#include "fmtstr.h"
#include "vguiscreen.h"
#include "filesystem.h"
#include "gameeventlistener.h"

//-----------------------------------------------------------------------------
// Save/load 
//-----------------------------------------------------------------------------
BEGIN_DATADESC( CLabIndicatorPanel )

	DEFINE_FIELD( m_bEnabled,			FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flTimerDuration,	FIELD_FLOAT ),
	DEFINE_FIELD( m_bIsCountdownTimer,	FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsChecked,			FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iPlayerPinged,		FIELD_INTEGER ),
	DEFINE_FIELD( m_flTimerStart,		FIELD_TIME ),
	DEFINE_FIELD( m_bStopped,			FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bCountingDown,		FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hScreen,			FIELD_EHANDLE ),
	
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable",	InputDisable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable",		InputEnable ),

END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CLabIndicatorPanel, DT_LabIndicatorPanel )
	SendPropBool( SENDINFO( m_bEnabled ) ),
	SendPropBool( SENDINFO( m_bStopped ) ),
	SendPropBool( SENDINFO( m_bCountingDown ) ),
	SendPropBool( SENDINFO( m_bIsCountdownTimer ) ),
	SendPropBool( SENDINFO( m_bIsChecked ) ),
	SendPropInt( SENDINFO( m_iPlayerPinged ) ),
	SendPropFloat( SENDINFO( m_flTimerDuration ) ),
	SendPropFloat( SENDINFO( m_flTimerStart ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( vgui_indicator_panel, CLabIndicatorPanel );

//-----------------------------------------------------------------------------
// Destructor
//-----------------------------------------------------------------------------
CLabIndicatorPanel::~CLabIndicatorPanel()
{
	if ( m_hScreen != NULL )
	{
		DestroyVGuiScreen( m_hScreen );
	}
}

int CLabIndicatorPanel::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_FULLCHECK );
}

void CLabIndicatorPanel::SetTransmit( CCheckTransmitInfo *pInfo, bool bAlways )
{
	// Are we already marked for transmission?
	if ( pInfo->m_pTransmitEdict->Get( entindex() ) )
		return;

	BaseClass::SetTransmit( pInfo, bAlways );

	// Force our screen to be sent too
	if ( m_hScreen != NULL )
	{
		m_hScreen->SetTransmit( pInfo, bAlways );
	}
}

void CLabIndicatorPanel::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

	SpawnControlPanels();

	// Always on
	m_bEnabled = true;
	ScreenVisible( m_bEnabled );

	// Default values
	m_bCountingDown = false;
	m_bStopped = false;
	m_flTimerStart = 0.0f;
}

void CLabIndicatorPanel::Precache( void )
{
	BaseClass::Precache();

	PrecacheVGuiScreen( "indicator_panel" );
}

void CLabIndicatorPanel::OnRestore( void )
{
	BaseClass::OnRestore();

	RestoreControlPanels();
	ScreenVisible( m_bEnabled );
}

void CLabIndicatorPanel::ScreenVisible( bool bVisible )
{
	if ( m_hScreen != NULL )
	{
		if ( bVisible )
		{
			m_hScreen->RemoveEffects( EF_NODRAW );
		}
		else
		{
			m_hScreen->AddEffects( EF_NODRAW );
		}
	}
}

void CLabIndicatorPanel::Disable( void )
{
	if ( !m_bEnabled )
		return;

	m_bEnabled = false;

	ScreenVisible( false );
}

void CLabIndicatorPanel::Enable( void )
{
	if ( m_bEnabled )
		return;

	m_bEnabled = true;

	ScreenVisible( true );
}


void CLabIndicatorPanel::InputDisable( inputdata_t &inputdata )
{
	Disable();
}

void CLabIndicatorPanel::InputEnable( inputdata_t &inputdata )
{
	Enable();
}

void CLabIndicatorPanel::GetControlPanelInfo( int nPanelIndex, const char *&pPanelName )
{
	pPanelName = "indicator_panel";
}

void CLabIndicatorPanel::GetControlPanelClassName( int nPanelIndex, const char *&pPanelName )
{
	pPanelName = "vgui_screen";
}

//-----------------------------------------------------------------------------
// This is called by the base object when it's time to spawn the control panels
//-----------------------------------------------------------------------------
void CLabIndicatorPanel::SpawnControlPanels()
{
	const char *pScreenName;
	GetControlPanelInfo( 0, pScreenName );
	if ( pScreenName == NULL )
		return;

	const char *pScreenClassname;
	GetControlPanelClassName( 0, pScreenClassname );
	if ( pScreenClassname == NULL )
		return;

	CVGuiScreen *pScreen = CreateVGuiScreen( pScreenClassname, pScreenName, this, this, -1 );
	pScreen->ChangeTeam( GetTeamNumber() );
	pScreen->SetActualSize( 32.0f, 32.0f );
	pScreen->SetActive( true );
	pScreen->MakeVisibleOnlyToTeammates( false );
	pScreen->SetTransparency( true );
	
	// Save this pointer
	m_hScreen = pScreen;
}

void CLabIndicatorPanel::RestoreControlPanels( void )
{
	if ( m_hScreen )
	{
		UTIL_RemoveImmediate( m_hScreen );
	}

	// Start over
	SpawnControlPanels();
}

// Timer mechanisms
void CLabIndicatorPanel::StartTimer( float flDuration )
{
	m_flTimerStart = gpGlobals->curtime;
	m_bStopped = false;
	m_bCountingDown = true;
	m_bIsCountdownTimer = true;
	m_flTimerDuration = flDuration;
}

void CLabIndicatorPanel::ResetTimer()
{
	m_bStopped = true;
	m_bCountingDown = false;
	m_bIsCountdownTimer = true;
}

void CLabIndicatorPanel::SetChecked( bool bIsChecked ) 
{
	m_bIsChecked = bIsChecked;
	m_bIsCountdownTimer = false;
}

void CLabIndicatorPanel::SetPlayerPinged( int iPlayerPinged ) 
{
	m_iPlayerPinged = iPlayerPinged;
	m_bIsCountdownTimer = false;
}

void CLabIndicatorPanel::SetIsTimer( bool bIsTimer )
{
	m_bIsCountdownTimer = bIsTimer;
}


//-----------------------------------------------------------------------------
//
// Timer / checkmark indicator panel
//
//-----------------------------------------------------------------------------

BEGIN_DATADESC( CPropIndicatorPanel )

DEFINE_KEYFIELD( m_bEnabled,			FIELD_BOOLEAN,	"Enabled" ),
DEFINE_KEYFIELD( m_flTimerDuration,		FIELD_FLOAT,	"TimerDuration" ),
DEFINE_KEYFIELD( m_bIsCountdownTimer,	FIELD_BOOLEAN,	"IsTimer" ),
DEFINE_KEYFIELD( m_bIsChecked,			FIELD_BOOLEAN,	"IsChecked" ),
DEFINE_KEYFIELD( m_strIndicatorLights,	FIELD_STRING,	"IndicatorLights" ),

DEFINE_FIELD( m_flTimerStart,		FIELD_TIME ),
DEFINE_FIELD( m_bStopped,			FIELD_BOOLEAN ),
DEFINE_FIELD( m_bCountingDown,		FIELD_BOOLEAN ),
DEFINE_FIELD( m_hIndicatorPanel,	FIELD_EHANDLE ),

DEFINE_INPUTFUNC( FIELD_VOID, "Check",		InputCheck ),
DEFINE_INPUTFUNC( FIELD_VOID, "Uncheck",	InputUncheck ),
DEFINE_INPUTFUNC( FIELD_VOID, "Start",		InputStart ),
DEFINE_INPUTFUNC( FIELD_VOID, "Stop",		InputStop ),
DEFINE_INPUTFUNC( FIELD_VOID, "Reset",		InputReset ),

DEFINE_THINKFUNC( ToggleThink ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_indicator_panel, CPropIndicatorPanel );


void CPropIndicatorPanel::Precache( void )
{
	UTIL_PrecacheOther( "vgui_indicator_panel" );
}

//-----------------------------------------------------------------------------
void CPropIndicatorPanel::Spawn( void )
{
	Precache();

	AddSolidFlags( FSOLID_NOT_SOLID );
	SetMoveType( MOVETYPE_NONE );
	AddEFlags( EFL_FORCE_CHECK_TRANSMIT );

	CreateIndicatorPanel();
}

//-----------------------------------------------------------------------------
void CPropIndicatorPanel::UpdateOnRemove( void )
{
	UTIL_Remove( m_hIndicatorPanel );
	
	BaseClass::UpdateOnRemove();
}

void CPropIndicatorPanel::SetTimerDuration( float flDuration )
{
	m_flTimerDuration = flDuration;
}

void CPropIndicatorPanel::StartTimer( void )
{
	if ( m_hIndicatorPanel )
	{
		m_hIndicatorPanel->StartTimer( m_flTimerDuration );
		
		// Turn the lights on
		ToggleIndicatorLights( true );
		SetThink( &CPropIndicatorPanel::ToggleThink );
		SetNextThink( gpGlobals->curtime + m_flTimerDuration );
	}
}


void CPropIndicatorPanel::StopTimer( void )
{
	// FIXME: Do we need this?
}

void CPropIndicatorPanel::ResetTimer( void )
{
	if( m_hIndicatorPanel )
	{
		m_hIndicatorPanel->ResetTimer();
	}
}

//-----------------------------------------------------------------------------
void CPropIndicatorPanel::InputStart( inputdata_t &indata )
{
	StartTimer();
}

//-----------------------------------------------------------------------------
void CPropIndicatorPanel::InputStop( inputdata_t &indata )
{
	StopTimer();
}

//-----------------------------------------------------------------------------
void CPropIndicatorPanel::InputReset( inputdata_t &indata )
{
	ResetTimer();
}

//-----------------------------------------------------------------------------
void CPropIndicatorPanel::InputCheck( inputdata_t &indata )
{
	if ( m_hIndicatorPanel )
	{
		m_hIndicatorPanel->SetChecked( true );
	}

	SetThink( NULL );
	ToggleIndicatorLights( true );
}

//-----------------------------------------------------------------------------
void CPropIndicatorPanel::InputUncheck( inputdata_t &indata )
{
	if ( m_hIndicatorPanel )
	{
		m_hIndicatorPanel->SetChecked( false );
	}

	SetThink( NULL );
	ToggleIndicatorLights( false );
}

//-----------------------------------------------------------------------------
void CPropIndicatorPanel::CreateIndicatorPanel( void )
{
	// Create the panel
	m_hIndicatorPanel = (CLabIndicatorPanel *) CreateEntityByName( "vgui_indicator_panel" );
	Assert( m_hIndicatorPanel != NULL );
	if ( m_hIndicatorPanel == NULL )
		return;

	// Take our facing
	QAngle angles = GetAbsAngles();

	// Because the vgui screen basis is strange (z is front, y is up, x is right) 
	// we need to rotate the typical basis before applying it
	VMatrix mat, rotation, tmp;
	MatrixFromAngles( angles, mat );
	MatrixBuildRotationAboutAxis( rotation, Vector( 0, 1, 0 ), 90 );
	MatrixMultiply( mat, rotation, tmp );
	MatrixBuildRotateZ( rotation, 90 );
	MatrixMultiply( tmp, rotation, mat );
	MatrixToAngles( mat, angles );
	m_hIndicatorPanel->SetAbsAngles( angles );

	// Reorient our panel to be in the proper place
	Vector vecForward, vecRight, vecUp;
	GetVectors( &vecForward, &vecRight, &vecUp );
	Vector vecOffset = ( vecForward * -1.0f ) + ( vecRight * 16.0f ) + ( vecUp * -16.0f );
	m_hIndicatorPanel->SetAbsOrigin( GetAbsOrigin() + vecOffset );

	// Follow us
	m_hIndicatorPanel->SetParent( this );

	// Setup our initial state
	m_hIndicatorPanel->SetPlayerPinged( -1 );
	m_hIndicatorPanel->SetChecked( m_bIsChecked );
	m_hIndicatorPanel->SetIsTimer( m_bIsCountdownTimer );

	// Go!
	DispatchSpawn( m_hIndicatorPanel );
}

//-----------------------------------------------------------------------------
void CPropIndicatorPanel::ToggleIndicatorLights( bool bLightsOn )
{
	CBaseEntity *pLight = NULL;
	while( ( pLight = gEntList.FindEntityByName( pLight, m_strIndicatorLights ) ) != NULL )
	{
		pLight->SetTextureFrameIndex( bLightsOn );
	}
}

//-----------------------------------------------------------------------------
void CPropIndicatorPanel::ToggleThink( void )
{
	// Turn the indicator lights off
	ToggleIndicatorLights( false );

	// Don't think again
	SetThink( NULL );
}



//-----------------------------------------------------------------------------
//
// Tic Tac Toe panel
//
//-----------------------------------------------------------------------------
BEGIN_DATADESC( CPropTicTacToePanel )

DEFINE_FIELD( m_bPlayed,			FIELD_BOOLEAN ),

DEFINE_OUTPUT( m_OnPlayer1Pinged, "OnPlayer1Pinged" ),
DEFINE_OUTPUT( m_OnPlayer2Pinged, "OnPlayer2Pinged" ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_tic_tac_toe_panel, CPropTicTacToePanel );

//-----------------------------------------------------------------------------
void CPropTicTacToePanel::Spawn( void )
{
	CPropIndicatorPanel::Spawn();

	ListenForGameEvent( "portal_player_ping" );

	//m_hIndicatorPanel->ScreenVisible( false );
	m_hIndicatorPanel->SetPlayerPinged( 0 );

	m_bPlayed = false;
}


//-----------------------------------------------------------------------------
void CPropTicTacToePanel::FireGameEvent( IGameEvent *event )
{
	if ( m_bPlayed )
	{
		return;
	}

	const char *name = event->GetName();
	if ( 0 == Q_strcmp( name, "portal_player_ping" ) )
	{
		int	playerId = event->GetInt( "userid", 0 );
		float flPingX = event->GetFloat( "ping_x", 0.0f );
		float flPingY = event->GetFloat( "ping_y", 0.0f );
		float flPingZ = event->GetFloat( "ping_z", 0.0f );

		for ( int i = 1; i <= MAX_PLAYERS; i++ )
		{
			CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );

			if ( pPlayer )
			{
				// this is the first player we found - set the player ID to 1
				if( playerId == pPlayer->GetUserID() )
				{
					playerId = 1;
				}
				else // if this isn't the right player then the ping must have come from player 2
				{
					playerId = 2;
				}
				break;
			}
		}
		
		Vector vecMin, vecMax;
		CollisionProp()->WorldSpaceAABB( &vecMin, &vecMax );

		// convert this to be a half-diagonal.
		vecMin -= GetAbsOrigin();
		
		// swap x and y to rotate by 90
		float temp = vecMin.x;
		vecMin.x = vecMin.y;
		vecMin.y = temp;

		// convert back to mins and maxes
		vecMax = GetAbsOrigin() - vecMin;
		vecMin += GetAbsOrigin();
			
		if( CalcSqrDistanceToAABB( vecMin, vecMax, Vector( flPingX, flPingY, flPingZ ) ) < 2.f )
		{
			m_hIndicatorPanel->SetPlayerPinged( playerId );
			m_hIndicatorPanel->ScreenVisible( true );

			if ( playerId == 1 )
			{
				m_OnPlayer1Pinged.FireOutput( NULL, NULL );
			}
			else
			{
				m_OnPlayer2Pinged.FireOutput( NULL, NULL );
			}
		}
	}
}
