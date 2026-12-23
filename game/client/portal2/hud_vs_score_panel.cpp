//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#include "cbase.h"

#include "hud_vs_score_panel.h"
#include <vgui_controls/label.h>
#include <vgui/ivgui.h>
#include "iclientmode.h"
#include "c_user_message_register.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

ConVar hud_score_panel_flash_time( "hud_score_panel_flash_time", "0.5f", FCVAR_DEVELOPMENTONLY, "The duration for each flash of the timer label." );
ConVar hud_score_panel_timer_base_color( "hud_score_panel_timer_base_color", "255 255 255 255", FCVAR_DEVELOPMENTONLY, "The color for the timer label when not flashing." );
ConVar hud_score_panel_timer_flash_color( "hud_score_panel_timer_flash_color", "255 0 0 255", FCVAR_DEVELOPMENTONLY, "The color for the timer label when it flashes towards the end." );

DECLARE_HUDELEMENT( CHUDVSScorePanel );

//-----------------------------------------------------------------------------
CHUDVSScorePanel::CHUDVSScorePanel( const char *pElementName )
				: CHudElement( pElementName ), BaseClass( NULL, "VSScorePanel" ),
				  m_bEnabled( false ),
				  m_flRoundTime( 0.f ),
				  m_flTimerDuration( 0.0f ),
				  m_flLastUpdateTime( 0.0f ),
				  m_flLastFlashTime( 0.0f ),
				  m_bFlashIn( false ),
				  m_bInCountdown( false )
{
	SetParent( GetClientMode()->GetViewport() );

	m_pBlueTeamLabel = new Label( this, "BlueTeamLabel", "" );
	m_pOrangeTeamLabel = new Label( this, "OrangeTeamLabel", "" );

	m_pBlueScoreLabel = new Label( this, "BlueScoreLabel", "" );
	m_pOrangeScoreLabel = new Label( this, "OrangeScoreLabel", "" );

	m_pBlueRoundsLabel = new Label( this, "BlueRoundsLabel", "" );
	m_pOrangeRoundsLabel = new Label( this, "OrangeRoundsLabel", "" );

	m_pWinnerLabel = new Label( this, "WinnerLabel", "" );
	m_pTimerLabel = new Label( this, "TimerLabel", "" );

	m_pGameDescriptionLabel = new Label( this, "GameDescriptionLabel", "" );
	m_pCountdownLabel = new Label( this, "CountdownLabel", "" );
}


//-----------------------------------------------------------------------------
void SetScoreLabelPosition( Label *pScoreLabel, Label *pTeamLabel, int nOffset )
{
	int x, y;
	pTeamLabel->GetPos(x, y);
	int wide, tall;
	pTeamLabel->GetContentSize(wide, tall);
	pScoreLabel->SetPos( x + wide + nOffset, y );
}


//-----------------------------------------------------------------------------
void CHUDVSScorePanel::PerformLayout( void )
{
	BaseClass::PerformLayout();

	//SetScoreLabelPosition( m_pBlueScoreLabel, m_pBlueTeamLabel, 0 );
	//SetScoreLabelPosition( m_pOrangeScoreLabel, m_pOrangeTeamLabel, 0 );
	
	//Set the color for the labels
	m_pBlueTeamLabel->SetFgColor( Color( 0, 128, 255, 255 ) );
	m_pBlueScoreLabel->SetFgColor( Color( 0, 128, 255, 255 ) );
	m_pBlueRoundsLabel->SetFgColor( Color( 0, 128, 255, 255 ) );
	m_pOrangeTeamLabel->SetFgColor( Color( 240, 110, 0, 255 ) );
	m_pOrangeScoreLabel->SetFgColor( Color( 240, 110, 0, 255 ) );
	m_pOrangeRoundsLabel->SetFgColor( Color( 240, 110, 0, 255 ) );

	//Center some of the labels on the screen
	int x, y;
	m_pGameDescriptionLabel->GetPos( x, y );
	m_pGameDescriptionLabel->SetPos( 0, y );
	m_pGameDescriptionLabel->SetWide( ScreenWidth() );
	m_pCountdownLabel->GetPos( x, y );
	m_pCountdownLabel->SetPos( 0, y );
	m_pCountdownLabel->SetWide( ScreenWidth() );
	m_pWinnerLabel->GetPos( x, y );
	m_pWinnerLabel->SetPos( 0, y );
	m_pWinnerLabel->SetWide( ScreenWidth() );

	ResetScorePanel();
}


//-----------------------------------------------------------------------------
void CHUDVSScorePanel::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "resource/ui/hud_vs_score_panel.res" );
}


//-----------------------------------------------------------------------------
void CHUDVSScorePanel::Paint( void )
{
	BaseClass::Paint();
}


//-----------------------------------------------------------------------------
bool CHUDVSScorePanel::ShouldDraw( void )
{
	return m_bEnabled;
}


//-----------------------------------------------------------------------------
void CHUDVSScorePanel::SetScorePanelEnable( bool bEnabled )
{
	m_bEnabled = bEnabled;

	if( m_bEnabled )
	{
		ResetScorePanel();
	}
	else
	{
		ivgui()->RemoveTickSignal( GetVPanel() );
	}
}


void CHUDVSScorePanel::ResetScorePanel( void )
{
	//Reset all the data for the score panel
	m_pBlueTeamLabel->SetVisible( false );
	m_pBlueScoreLabel->SetVisible( false );
	m_pBlueRoundsLabel->SetVisible( false );
	m_pOrangeTeamLabel->SetVisible( false );
	m_pOrangeScoreLabel->SetVisible( false );
	m_pOrangeRoundsLabel->SetVisible( false );
	m_pTimerLabel->SetVisible( false );
	m_pWinnerLabel->SetVisible( false );
	m_pGameDescriptionLabel->SetVisible( false );
	m_pCountdownLabel->SetVisible( false );

	SetScores( 0, 0, 0, 0 );

	m_flTimerDuration = 0.0f;
	m_flLastUpdateTime = 0.0f;
	m_flLastFlashTime = 0.0f;
	m_bFlashIn = false;
	m_bInCountdown = false;

	m_pTimerLabel->SetFgColor( hud_score_panel_timer_base_color.GetColor() );
}


//-----------------------------------------------------------------------------
void UpdateScoreLabel( Label *pScoreLabel, int nScore )
{
	char szScore[32];
	V_snprintf( szScore, sizeof(szScore), "%d", nScore );

	pScoreLabel->SetText( szScore );
}


//-----------------------------------------------------------------------------
void CHUDVSScorePanel::SetScores( int nBlueScore, int nOrangeScore, int nBlueRounds, int nOrangeRounds )
{
	char szString[32];
	V_snprintf( szString, sizeof(szString), "Points: %d", nBlueScore );
	m_pBlueScoreLabel->SetText( szString );

	V_snprintf( szString, sizeof(szString), "Points: %d", nOrangeScore );
	m_pOrangeScoreLabel->SetText( szString );

	
	V_snprintf( szString, sizeof(szString), "%i", nBlueRounds );
	for( int i=0; i<m_nRoundsToWin; ++i )
	{
		if( i+1 > nBlueRounds )
		{
			V_strncat( szString, "X", sizeof(szString) );
		}
		else
		{
			V_strncat( szString, "O", sizeof(szString) );
		}
	}
	m_pBlueRoundsLabel->SetText( szString );

	V_snprintf( szString, sizeof(szString), "%i", nOrangeRounds );
	for( int i=0; i<m_nRoundsToWin; ++i )
	{
		if( i+1 > nOrangeRounds )
		{
			V_strncat( szString, "X", sizeof(szString) );
		}
		else
		{
			V_strncat( szString, "O", sizeof(szString) );
		}
	}
	m_pOrangeRoundsLabel->SetText( szString );

	//UpdateScoreLabel( m_pBlueScoreLabel, nBlueScore );
	//UpdateScoreLabel( m_pOrangeScoreLabel, nOrangeScore );
	//UpdateScoreLabel( m_pBlueRoundsLabel, nBlueRounds );
	//UpdateScoreLabel( m_pOrangeRoundsLabel, nOrangeRounds );
}


//-----------------------------------------------------------------------------
void CHUDVSScorePanel::OnTick( void )
{
	float flDeltaTime = gpGlobals->curtime - m_flLastUpdateTime;
	m_flLastUpdateTime = gpGlobals->curtime;
	float flCountdownTime = gpGlobals->curtime - m_flGameStartTime;

	//Doing the countdown sequence
	if( m_bInCountdown )
	{
		if( flCountdownTime > 4.0f )
		{
			m_bInCountdown = false;
			m_pCountdownLabel->SetVisible( false );
			m_pGameDescriptionLabel->SetVisible( false );
			DisplayScores();
		}
		else if( flCountdownTime > 3.0f )
		{
			m_pCountdownLabel->SetText( "1" );
		}
		else if( flCountdownTime > 2.0f )
		{
			m_pCountdownLabel->SetText( "2" );
		}
		else if( flCountdownTime > 1.0f )
		{
			m_pCountdownLabel->SetText( "3" );
		}

	}

	if( flCountdownTime > 4.0f )
	{
		m_pGameDescriptionLabel->SetVisible( false );
	}

	if( !m_bInCountdown )
	{
		m_flTimerDuration -= flDeltaTime;

		//The timer is up
		if( m_flTimerDuration <= 0.0f )
		{
			m_pTimerLabel->SetFgColor( hud_score_panel_timer_base_color.GetColor() );
			m_flTimerDuration = 0.0f;
			ivgui()->RemoveTickSignal( GetVPanel() );
		}
		//The timer is almost up, start flashing
		else if( m_flTimerDuration < 10.0f )
		{
			//Flash the timer
			if( gpGlobals->curtime - m_flLastFlashTime > hud_score_panel_flash_time.GetFloat() )
			{
				m_flLastFlashTime = gpGlobals->curtime;
				m_bFlashIn = !m_bFlashIn;
			}

			if( m_bFlashIn )
			{
				m_pTimerLabel->SetFgColor( hud_score_panel_timer_flash_color.GetColor() );
			}
			else
			{
				m_pTimerLabel->SetFgColor( hud_score_panel_timer_base_color.GetColor() );
			}
		}
	}

	UpdateTimerLabel();
}


//-----------------------------------------------------------------------------
void CHUDVSScorePanel::UpdateTimerLabel( void )
{
	//Convert the seconds to mm:ss:ms
	float flTotalSeconds = m_flTimerDuration;
	int seconds = flTotalSeconds;
	int miliseconds = (flTotalSeconds - seconds) * 100;
	int minutes = seconds/60;
	seconds = seconds%60;

	char szTime[32];
	V_snprintf( szTime, sizeof(szTime), "%02d:%02d:%02d", minutes, seconds, miliseconds );

	m_pTimerLabel->SetText( szTime );
}


//-----------------------------------------------------------------------------
void CHUDVSScorePanel::SetGameWinner( VSGameWinner winner )
{
	switch( winner )
	{
	case BLUE_WINNER:
		{
			m_pWinnerLabel->SetText( "BLUE WINS!!" );
			m_pWinnerLabel->SetFgColor( Color( 0, 128, 255, 255 ) );
		}
		break;
	case ORANGE_WINNER:
		{
			m_pWinnerLabel->SetText( "ORANGE WINS!!" );
			m_pWinnerLabel->SetFgColor( Color( 240, 110, 0, 255 ) );
		}
		break;
	case TIE_GAME:
		{
			m_pWinnerLabel->SetText( "TIE GAME" );
			m_pWinnerLabel->SetFgColor( Color( 255, 255, 255, 255 ) );
		}
		break;
	}
	
	m_pWinnerLabel->SetVisible( true );
}

//-----------------------------------------------------------------------------
void CHUDVSScorePanel::SetGameRules( float flTotalTime, string_t strGameDescription, int nRoundsToWin )
{
	//Set the timer
	m_flRoundTime = m_flTimerDuration = flTotalTime;
	UpdateTimerLabel();

	//Set the label text
	m_pGameDescriptionLabel->SetText( strGameDescription );

	m_nRoundsToWin = nRoundsToWin;
}


//-----------------------------------------------------------------------------
void CHUDVSScorePanel::StartGame( bool bDoCountdown )
{
	m_bInCountdown = bDoCountdown;

	ivgui()->AddTickSignal( GetVPanel(), 10 );
	m_flGameStartTime = gpGlobals->curtime;
	m_flLastUpdateTime = gpGlobals->curtime;
	m_flTimerDuration = m_flRoundTime;

	m_pWinnerLabel->SetVisible( false );
	m_pGameDescriptionLabel->SetVisible( true );
	m_pCountdownLabel->SetText( "Game starts in..." );

	if( !m_bInCountdown )
	{
		DisplayScores();
	}
	else
	{
		m_pCountdownLabel->SetVisible( true );
	}
}


//-----------------------------------------------------------------------------
void CHUDVSScorePanel::DisplayScores( void )
{
	m_pBlueTeamLabel->SetVisible( true );
	m_pBlueScoreLabel->SetVisible( true );
	m_pBlueRoundsLabel->SetVisible( true );
	m_pOrangeTeamLabel->SetVisible( true );
	m_pOrangeScoreLabel->SetVisible( true );
	m_pOrangeRoundsLabel->SetVisible( true );
	m_pTimerLabel->SetVisible( true );
}

void CHUDVSScorePanel::RoundEnd( VSGameWinner winner )
{
	m_flTimerDuration = 0.0f;
	m_flLastUpdateTime = 0.0f;
	m_flLastFlashTime = 0.0f;

	UpdateTimerLabel();

	if( winner == BLUE_WINNER )
	{
		m_pWinnerLabel->SetText( "Blue wins the round" );
		m_pWinnerLabel->SetFgColor( Color( 0, 128, 255, 255 ) );
	}
	else
	{
		m_pWinnerLabel->SetText( "Orange wins the round" );
		m_pWinnerLabel->SetFgColor( Color( 240, 110, 0, 255 ) );
	}

	m_pWinnerLabel->SetVisible( true );
}


// FIXME: Bring this back for DLC2
//-----------------------------------------------------------------------------
//static void __MsgFunc_MPVSGameStart( bf_read &msg )
//{
//	CHUDVSScorePanel *pVSScorePanel = GET_HUDELEMENT( CHUDVSScorePanel );
//	if( !pVSScorePanel )
//	{
//		return;
//	}
//
//	//Tell the score panel who won
//	bool bDoCountdown = msg.ReadByte() ? true : false;
//	pVSScorePanel->StartGame( bDoCountdown );
//}
//USER_MESSAGE_REGISTER( MPVSGameStart );
//
//
////-----------------------------------------------------------------------------
//static void __MsgFunc_MPVSGameOver( bf_read &msg )
//{
//	CHUDVSScorePanel *pVSScorePanel = GET_HUDELEMENT( CHUDVSScorePanel );
//	if( !pVSScorePanel )
//	{
//		return;
//	}
//	
//	//Tell the score panel who won
//	VSGameWinner winner = (VSGameWinner)msg.ReadByte();
//	pVSScorePanel->SetGameWinner( winner );
//}
//USER_MESSAGE_REGISTER( MPVSGameOver );
//
////-----------------------------------------------------------------------------
//static void __MsgFunc_MPVSRoundEnd( bf_read &msg )
//{
//	CHUDVSScorePanel *pVSScorePanel = GET_HUDELEMENT( CHUDVSScorePanel );
//	if( !pVSScorePanel )
//	{
//		return;
//	}
//	
//	VSGameWinner winner = (VSGameWinner)msg.ReadByte();
//	pVSScorePanel->RoundEnd( winner );
//}
//USER_MESSAGE_REGISTER( MPVSRoundEnd );