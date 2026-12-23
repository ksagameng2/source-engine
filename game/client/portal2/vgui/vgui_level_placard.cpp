//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Used to display the pre-test chamber placards
//
//==========================================================================//

#include "cbase.h"
#include "c_vguiscreen.h"
#include "vgui_controls/label.h"
#include "vgui_bitmappanel.h"
#include <vgui/ivgui.h>
#include "ienginevgui.h"
#include "vgui_controls/imagepanel.h"
#include <vgui/isurface.h>
#include "vguimatsurface/imatsystemsurface.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CLevelPlacardScreen : public CVGuiScreenPanel
{
	DECLARE_CLASS( CLevelPlacardScreen, CVGuiScreenPanel );

public:
	CLevelPlacardScreen( vgui::Panel *parent, const char *panelName );
	~CLevelPlacardScreen( void );

	virtual void ApplySchemeSettings( IScheme *pScheme );

	virtual bool Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData );
	virtual void OnTick( void );
	virtual void Paint( void );

private:
	bool	IsActive( void );

private:

	// Screen entity
	CHandle<C_VGuiScreen>	m_hVGUIScreen;

	int				m_nTextureId;

	// VGUI specifics
	Label			*m_pDisplayTextLabel;
};

DECLARE_VGUI_SCREEN_FACTORY( CLevelPlacardScreen, "level_placard_screen" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CLevelPlacardScreen::CLevelPlacardScreen( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CLevelPlacardScreen", vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "resource/LevelPlacardScreen.res", "LevelPlacardScreen" ) ) 
{
	m_pDisplayTextLabel = new vgui::Label( this, "NumberDisplay", "testing!");

	m_nTextureId = -1;
}

//-----------------------------------------------------------------------------
// Purpose: Clean up the movie
//-----------------------------------------------------------------------------
CLevelPlacardScreen::~CLevelPlacardScreen( void )
{
	// Clean up our texture reference
	if ( m_nTextureId != -1 )
	{
		g_pMatSystemSurface->DestroyTextureID( m_nTextureId );
		m_nTextureId = -1;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Setup our scheme
//-----------------------------------------------------------------------------
void CLevelPlacardScreen::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );

	m_pDisplayTextLabel->SetFgColor( Color(255,255,255,255) );
	m_pDisplayTextLabel->SetText( "" );
	m_pDisplayTextLabel->SetVisible( false );
}

//-----------------------------------------------------------------------------
// Initialization 
//-----------------------------------------------------------------------------
bool CLevelPlacardScreen::Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData )
{
	// Make sure we get ticked...
	vgui::ivgui()->AddTickSignal( GetVPanel() );

	if ( !BaseClass::Init( pKeyValues, pInitData ) )
		return false;

	// Save this for simplicity later on
	m_hVGUIScreen = dynamic_cast<C_VGuiScreen *>( GetEntity() );
	if ( m_hVGUIScreen != NULL )
	{
		// Also get the associated entity
		// m_hScreenEntity = dynamic_cast<C_MovieDisplay *>(m_hVGUIScreen->GetOwnerEntity());
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Helper function to check our active state
//-----------------------------------------------------------------------------
bool CLevelPlacardScreen::IsActive( void )
{
	bool bScreenActive = false;
	if ( m_hVGUIScreen != NULL )
	{
		bScreenActive = m_hVGUIScreen->IsActive();
	}

	return bScreenActive;
}

//-----------------------------------------------------------------------------
// Update the display string
//-----------------------------------------------------------------------------
void CLevelPlacardScreen::OnTick()
{
	BaseClass::OnTick();
}

//-----------------------------------------------------------------------------
// Purpose: Update and draw the frame
//-----------------------------------------------------------------------------
void CLevelPlacardScreen::Paint( void )
{
	// Sit in the "center"
	// int xpos, ypos;
	// GetPanelPos( xpos, ypos );

	// Black out the background (we could omit drawing under the video surface, but this is straight-forward)
	// if ( m_bBlackBackground )
	{
		surface()->DrawSetColor(  0, 0, 0, 255 );
		surface()->DrawFilledRect( 0, 0, GetWide(), GetTall() );
	}

	/*
	// Draw it
	surface()->DrawSetTexture( m_nTextureId );
	surface()->DrawSetColor(  255, 255, 255, 255 );
	surface()->DrawTexturedSubRect( xpos, ypos, xpos+m_nPlaybackWidth, ypos+m_nPlaybackHeight, 0.0f, 0.0f, m_playbackInfo.m_flU, m_playbackInfo.m_flV );
	*/

	// Parent's turn
	BaseClass::Paint();
}
