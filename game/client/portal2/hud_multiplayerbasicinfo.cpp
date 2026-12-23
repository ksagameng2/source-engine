//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Displays the player's time slowing ability
//
//=====================================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "iclientmode.h"
#include "ienginevgui.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "c_basehlplayer.h"
#include "c_team.h"
#include "portal_mp_gamerules.h"
#include "c_playerresource.h"

#include <vgui/ilocalize.h>
#include <vgui/isurface.h>
#include <vgui/ivgui.h>
#include "vgui_controls/animationcontroller.h"
#include <vgui_controls/editablepanel.h>

#include "portal_render_targets.h"
#include "materialsystem/imaterialsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: Draws the zoom screen
//-----------------------------------------------------------------------------
class CHudMultiplayerBasicInfo : public EditablePanel, public CHudElement
{
	DECLARE_CLASS_SIMPLE( CHudMultiplayerBasicInfo, EditablePanel );

public:
	CHudMultiplayerBasicInfo( const char *pElementName );

//	void MsgFunc_TakePhoto( bf_read &msg );

protected:
	virtual void Reset( void );
	virtual void Init( void );
	virtual void ApplySchemeSettings( vgui::IScheme *scheme );
	virtual void Paint( void );
	virtual bool ShouldDraw( void );

	CPanelAnimationVar( vgui::HFont, m_hTextFont, "TextFont", "Default" );
};

DECLARE_HUDELEMENT_DEPTH( CHudMultiplayerBasicInfo, 100 );


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CHudMultiplayerBasicInfo::CHudMultiplayerBasicInfo( const char *pElementName ) : CHudElement(pElementName), BaseClass( NULL, "MultiplayerBasicInfo" )
{
	vgui::Panel *pParent = GetClientMode()->GetViewport();
	SetParent( pParent );

	SetHiddenBits( HIDEHUD_PLAYERDEAD );

	LoadControlSettings( "resource/multiplayerbasicinfo.res" );
}

//-----------------------------------------------------------------------------
// Purpose: Init
//-----------------------------------------------------------------------------
void CHudMultiplayerBasicInfo::Init( void )
{
	int screenWide, screenTall;
	GetHudSize( screenWide, screenTall );
	SetSize( 150, 80 );
	SetPos( screenWide - 200, screenTall - 130 );
}

//-----------------------------------------------------------------------------
// Purpose: Init
//-----------------------------------------------------------------------------
void CHudMultiplayerBasicInfo::Reset( void )
{
	Init();
}

//-----------------------------------------------------------------------------
// Purpose: sets scheme colors
//-----------------------------------------------------------------------------
void CHudMultiplayerBasicInfo::ApplySchemeSettings( vgui::IScheme *scheme )
{
	LoadControlSettings( "resource/multiplayerbasicinfo.res" );
	BaseClass::ApplySchemeSettings( scheme );

	SetPaintBackgroundEnabled( true );
	SetPaintBorderEnabled( false );
	SetPaintBackgroundType( 2 );

	SetVisible( false );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CHudMultiplayerBasicInfo::ShouldDraw( void )
{
	return g_pGameRules && g_pGameRules->IsMultiplayer() && !PortalMPGameRules()->IsCoOp();
}

//-----------------------------------------------------------------------------
// Purpose: draws the zoom effect
//-----------------------------------------------------------------------------
void CHudMultiplayerBasicInfo::Paint( void )
{
	C_BaseHLPlayer *pPlayer = (C_BaseHLPlayer *) C_BasePlayer::GetLocalPlayer();
	if ( pPlayer == NULL || pPlayer->GetTeam() == NULL )
		return;

	// Start with a default background color for the panel
	Color clrPanelBg( 0, 0, 0, 128 );

	if( pPlayer->GetTeam()->GetTeamNumber() == TEAM_RED )
	{
		clrPanelBg[0] = 255;
		clrPanelBg[1] = 75;
		clrPanelBg[2] = 20;
	}
	else if( pPlayer->GetTeam()->GetTeamNumber() == TEAM_BLUE )
	{
		clrPanelBg[0] = 100;
		clrPanelBg[1] = 175;
		clrPanelBg[2] = 255;
	}

	SetBgColor( clrPanelBg );

	// Get the user's data
	Color clrText( 255, 255, 255, 255 );
	//surface()->DrawSetColor( clrText );
	//surface()->DrawUnicodeString( 

	int iTextY = 10;
	//print your score
	{
		wchar_t text[32];
		Q_snwprintf( text, sizeof( text ) / sizeof(wchar_t), L"Your Score: %i", g_PR->GetPlayerScore( pPlayer->entindex() ) );

		vgui::surface()->DrawSetTextFont( m_hTextFont );
		vgui::surface()->DrawSetTextColor( clrText );
		vgui::surface()->DrawSetTextPos( 10, iTextY );
		vgui::surface()->DrawUnicodeString( text );

		iTextY += surface()->GetFontTall( m_hTextFont ) + 10;
	}

	//print your team's score
	{
		wchar_t text[32];
		Q_snwprintf( text, sizeof( text ) / sizeof(wchar_t), L"Team Score: %i", g_PR->GetTeamScore( pPlayer->GetTeamNumber() ) );

		vgui::surface()->DrawSetTextFont( m_hTextFont );
		vgui::surface()->DrawSetTextColor( clrText );
		vgui::surface()->DrawSetTextPos( 10, iTextY );
		vgui::surface()->DrawUnicodeString( text );

		iTextY += surface()->GetFontTall( m_hTextFont ) + 10;
	}

	//print your team's score
	{
		int iOtherTeam = (pPlayer->GetTeamNumber() == TEAM_BLUE) ? TEAM_RED : TEAM_BLUE;
		wchar_t text[32];
		Q_snwprintf( text, sizeof( text ) / sizeof(wchar_t), L"Other Team: %i", g_PR->GetTeamScore( iOtherTeam ) );

		Color clrEnemyTeam( 0, 0, 0, 255 );
		if( iOtherTeam == TEAM_RED )
			clrEnemyTeam[0] = 255;
		else
			clrEnemyTeam[2] = 255;
			
		vgui::surface()->DrawSetTextFont( m_hTextFont );
		vgui::surface()->DrawSetTextColor( clrEnemyTeam );
		vgui::surface()->DrawSetTextPos( 10, iTextY );
		vgui::surface()->DrawUnicodeString( text );

		iTextY += surface()->GetFontTall( m_hTextFont ) + 10;
	}

	BaseClass::Paint();
}

