//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=====================================================================================//

#include "cbase.h"
#include "c_vguiscreen.h"
#include "vgui_controls/label.h"
#include "vgui_bitmappanel.h"
#include <vgui/ivgui.h>
#include <vgui/isurface.h>
#include "ienginevgui.h"
#include "fmtstr.h"
#include "vgui_controls/imagepanel.h"

#include "c_indicator_panel.h"

using namespace vgui;

#define PROGRAMMATIC_PIE 0

//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CIndicatorScreen : public CVGuiScreenPanel
{
	DECLARE_CLASS( CIndicatorScreen, CVGuiScreenPanel );

public:
	CIndicatorScreen( vgui::Panel *parent, const char *panelName );
	virtual ~CIndicatorScreen();

	virtual void ApplySchemeSettings( IScheme *pScheme );

	virtual bool Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData );
	virtual void OnTick( void );
	virtual void Paint( void );

private:
	void	PaintCountdownTimer( void );
	void	PaintIndicator( void );

	int		m_nCheckTextureID;
	int		m_nUncheckedTextureID;

	int		m_nXTextureID;
	int		m_nOTextureID;

	int		m_nTimerBackgroundTextureID;

#if !PROGRAMMATIC_PIE
	int		m_nTimerBackgroundActiveTextureID;
	int		m_nTimerUpperSliceTextureID;
	int		m_nTimerLowerSliceTextureID;
#endif // PROGRAMMATIC_PIE

	bool	m_bWasCounting;
	float	m_flFadeUpTime;

	// Internal data pointers
	CHandle<C_VGuiScreen>			m_hVGUIScreen;
	CHandle<C_LabIndicatorPanel>	m_hScreenEntity;
};


DECLARE_VGUI_SCREEN_FACTORY( CIndicatorScreen, "indicator_panel" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CIndicatorScreen::CIndicatorScreen( vgui::Panel *parent, const char *panelName )
	: BaseClass( parent, "CIndicatorScreen", vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "scripts/screens/indicator_panel.res", "IndicatorPanelScreen" ) ) 
{
	m_bWasCounting = false;
	m_flFadeUpTime = 0.0f;
	m_nTimerBackgroundTextureID = -1;
#if !PROGRAMMATIC_PIE
	m_nTimerBackgroundActiveTextureID = -1;
	m_nTimerUpperSliceTextureID = -1;
	m_nTimerLowerSliceTextureID = -1;
#endif // PROGRAMMATIC_PIE
	m_nCheckTextureID = -1;
	m_nUncheckedTextureID = -1;
	m_nXTextureID = -1;
	m_nOTextureID = -1;
}
CIndicatorScreen::~CIndicatorScreen()
{
	// Try not to leave crap lying around
	if ( surface() )
	{
		if ( m_nTimerBackgroundTextureID != -1 )
			surface()->DestroyTextureID( m_nTimerBackgroundTextureID );
#if !PROGRAMMATIC_PIE
		if ( m_nTimerBackgroundActiveTextureID != -1 )
			surface()->DestroyTextureID( m_nTimerBackgroundActiveTextureID );
		if ( m_nTimerUpperSliceTextureID != -1 )
			surface()->DestroyTextureID( m_nTimerUpperSliceTextureID );
		if ( m_nTimerLowerSliceTextureID != -1 )
			surface()->DestroyTextureID( m_nTimerLowerSliceTextureID );
#endif // PROGRAMMATIC_PIE
		if ( m_nCheckTextureID != -1 )
			surface()->DestroyTextureID( m_nCheckTextureID );
		if ( m_nUncheckedTextureID != -1 )
			surface()->DestroyTextureID( m_nUncheckedTextureID );
		if ( m_nXTextureID != -1 )
			surface()->DestroyTextureID( m_nXTextureID );
		if ( m_nOTextureID != -1 )
			surface()->DestroyTextureID( m_nOTextureID );
	}
}

void CIndicatorScreen::ApplySchemeSettings( IScheme *pScheme )
{
	Assert( pScheme );
}

//-----------------------------------------------------------------------------
// Initialization 
//-----------------------------------------------------------------------------
bool CIndicatorScreen::Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData )
{
	// Make sure we get ticked...
	vgui::ivgui()->AddTickSignal( GetVPanel() );

	if (!BaseClass::Init(pKeyValues, pInitData))
		return false;

	// Save this for simplicity later on
	m_hVGUIScreen = dynamic_cast<C_VGuiScreen *>( GetEntity() );
	if ( m_hVGUIScreen != NULL )
	{
		// Also get the associated entity
		m_hScreenEntity = dynamic_cast<C_LabIndicatorPanel*>(m_hVGUIScreen->GetOwnerEntity());
	}

#if PROGRAMMATIC_PIE

	// Background texture
	if ( m_nTimerBackgroundTextureID == -1 )
	{
		m_nTimerBackgroundTextureID = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nTimerBackgroundTextureID, "vgui/screens/screen", true, false );
	}
	
#else

	// Background textures
	if ( m_nTimerBackgroundTextureID == -1 )
	{
		m_nTimerBackgroundTextureID = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nTimerBackgroundTextureID, "vgui/signage/vgui_countdown_background", true, false );
	}
	if ( m_nTimerBackgroundActiveTextureID == -1 )
	{
		m_nTimerBackgroundActiveTextureID = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nTimerBackgroundActiveTextureID, "vgui/signage/vgui_countdown_background_on", true, false );
	}
	// Progress slices
	if ( m_nTimerUpperSliceTextureID == -1 )
	{
		m_nTimerUpperSliceTextureID = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nTimerUpperSliceTextureID, "vgui/signage/vgui_countdown_slice1", true, false );
	}
	if ( m_nTimerLowerSliceTextureID == -1 )
	{
		m_nTimerLowerSliceTextureID = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nTimerLowerSliceTextureID, "vgui/signage/vgui_countdown_slice2", true, false );
	}

#endif // PROGRAMMATIC_PIE

	// Background textures
	if ( m_nCheckTextureID == -1 )
	{
		m_nCheckTextureID = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nCheckTextureID, "vgui/signage/vgui_indicator_checked", true, false );
	}
	if ( m_nUncheckedTextureID == -1 )
	{
		m_nUncheckedTextureID = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nUncheckedTextureID, "vgui/signage/vgui_indicator_unchecked", true, false );
	}
	if ( m_nXTextureID == -1 )
	{
		m_nXTextureID = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nXTextureID, "vgui/signage/vgui_shape04", true, false );
	}
	if ( m_nOTextureID == -1 )
	{
		m_nOTextureID = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nOTextureID, "vgui/signage/vgui_shape05", true, false );
	}

	return true;
}

//-----------------------------------------------------------------------------
// Update the display string
//-----------------------------------------------------------------------------
void CIndicatorScreen::OnTick()
{
	BaseClass::OnTick();
}

#define	FADE_UP_DURATION	0.25f

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CIndicatorScreen::PaintCountdownTimer( void )
{
#if PROGRAMMATIC_PIE

	// Draw the background first
	surface()->DrawSetColor( Color( 255, 255, 255, 255 ) );
	surface()->DrawSetTexture( m_nTimerBackgroundTextureID );
	surface()->DrawTexturedRect( 0, 0, GetWide(), GetTall() );

	// Must have an entity to access
	if ( m_hScreenEntity.Get() == NULL )
		return;

	const int NUM_PIE_SECTIONS = 64;	// NEAT!
	const int PIE_INSET = 2;
	const int PIE_RADIUS = ( GetWide() / 2 ) - PIE_INSET;

	const float PIE_INCR = (2*M_PI) / NUM_PIE_SECTIONS;
	// const float PIE_SURROUND_INCR = PIE_INCR / 4.0f;
	// const int PIE_SECTION_WIDTH = 4;

	// Find the number of slices, currently
	int	nNumSections = (float) NUM_PIE_SECTIONS * m_hScreenEntity->GetCountdownPercentage();

	int cx = GetWide() / 2;
	int cy = GetTall() / 2;

	// Draw the surrounding border
	surface()->DrawSetColor( Color(0, 0, 0, 255) );
	surface()->DrawOutlinedCircle( cx, cy, PIE_RADIUS, 32 );

	float x, y;
	for ( int i = 0; i < nNumSections; i++ )
	{
		float flRad = ( -PIE_INCR * i ) - (M_PI/2.0f);
		SinCos( flRad, &y, &x );

		surface()->DrawLine( cx, cy, cx + (x*(float)PIE_RADIUS), cy + (y*(float)PIE_RADIUS) );
	}

#else
	const int NUM_PIE_SECTIONS = 8;

	// Drawing info
	float flPerc = (float) NUM_PIE_SECTIONS * m_hScreenEntity->GetCountdownPercentage();
	int	nWhole = ceil( flPerc );
	float flFraction =  nWhole - flPerc;
	float flAlpha = RemapValClamped( flFraction, 0.0f, 1.0f, 255, 0 );

	// Find the middle
	int cx = GetWide() / 2;
	int cy = GetTall() / 2;

	// Draw the background first
	surface()->DrawSetColor( Color( 255, 255, 255, 255 ) );

	bool bTimedOut = flPerc <= FLT_EPSILON;

	if ( m_hScreenEntity->IsCountingDown() && bTimedOut == false ) 
	{
		surface()->DrawSetTexture( m_nTimerBackgroundActiveTextureID );
	}
	else
	{
		surface()->DrawSetTexture( m_nTimerBackgroundTextureID );
	}

	surface()->DrawTexturedRect( 0, 0, GetWide(), GetTall() );

	float flGlobalAlpha = 255.0f;

	// HACK!
	if ( bTimedOut )
	{
		flPerc = NUM_PIE_SECTIONS;
		if ( m_bWasCounting )
		{
			m_flFadeUpTime = gpGlobals->curtime;
			flGlobalAlpha = 0.0f;
			m_bWasCounting = false;
		}
		else
		{
			flGlobalAlpha = RemapValClamped( gpGlobals->curtime, m_flFadeUpTime, m_flFadeUpTime+FADE_UP_DURATION, 0.0f, 255.0f );
		}
	}
	else
	{
		m_bWasCounting = true;
	}

	//
	// Upper-right quad top
	if ( flPerc > 7.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, (bTimedOut) ? flGlobalAlpha : flAlpha ) );
		surface()->DrawSetTexture( m_nTimerUpperSliceTextureID );
		surface()->DrawTexturedRect( cx, 0, cx + GetWide()/2, GetTall()/2 );
	}

	// Upper-right quad bottom
	if ( flPerc > 6.0f && flPerc < 7.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flAlpha ) );
		surface()->DrawSetTexture( m_nTimerLowerSliceTextureID );
		surface()->DrawTexturedRect( cx, 0, cx + GetWide()/2, GetTall()/2 );
	}
	else if ( flPerc > 7.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flGlobalAlpha ) );
		surface()->DrawSetTexture( m_nTimerLowerSliceTextureID );
		surface()->DrawTexturedRect( cx, 0, cx + GetWide()/2, GetTall()/2 );
	}

	//
	// Lower-right quad top
	if ( flPerc > 5.0f  && flPerc < 6.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flAlpha ) );
		surface()->DrawSetTexture( m_nTimerLowerSliceTextureID );
		surface()->DrawTexturedSubRect( cx, cy, cx + GetWide()/2, cy + GetTall()/2, 0, 1, 1, 0 );
	}
	else if ( flPerc > 6.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flGlobalAlpha ) );
		surface()->DrawSetTexture( m_nTimerLowerSliceTextureID );
		surface()->DrawTexturedSubRect( cx, cy, cx + GetWide()/2, cy + GetTall()/2, 0, 1, 1, 0 );
	}

	// Lower-right quad bottom
	if ( flPerc > 4.0f && flPerc < 5.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flAlpha ) );
		surface()->DrawSetTexture( m_nTimerUpperSliceTextureID );
		surface()->DrawTexturedSubRect( cx, cy, cx + GetWide()/2, cy + GetTall()/2, 0, 1, 1, 0 );
	}
	else if ( flPerc > 5.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flGlobalAlpha ) );
		surface()->DrawSetTexture( m_nTimerUpperSliceTextureID );
		surface()->DrawTexturedSubRect( cx, cy, cx + GetWide()/2, cy + GetTall()/2, 0, 1, 1, 0 );
	}

	//
	// Lower-left quad bottom
	if ( flPerc > 3.0f && flPerc < 4.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flAlpha ) );
		surface()->DrawSetTexture( m_nTimerUpperSliceTextureID );
		surface()->DrawTexturedSubRect( 0, cy, cx, cy + GetTall()/2, 1, 1, 0, 0 );
	}
	else if ( flPerc > 4.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flGlobalAlpha ) );
		surface()->DrawSetTexture( m_nTimerUpperSliceTextureID );
		surface()->DrawTexturedSubRect( 0, cy, cx, cy + GetTall()/2, 1, 1, 0, 0 );
	}

	// Lower-left quad top
	if ( flPerc > 2.0f && flPerc < 3.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flAlpha ) );
		surface()->DrawSetTexture( m_nTimerLowerSliceTextureID );
		surface()->DrawTexturedSubRect( 0, cy, cx, cy + GetTall()/2, 1, 1, 0, 0 );
	}
	else if ( flPerc > 3.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flGlobalAlpha ) );
		surface()->DrawSetTexture( m_nTimerLowerSliceTextureID );
		surface()->DrawTexturedSubRect( 0, cy, cx, cy + GetTall()/2, 1, 1, 0, 0 );
	}

	//
	// Upper-left quad bottom
	if ( flPerc > 1.0f && flPerc < 2.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flAlpha ) );
		surface()->DrawSetTexture( m_nTimerLowerSliceTextureID );
		surface()->DrawTexturedSubRect( 0, 0, cx, GetTall()/2, 1, 0, 0, 1 );
	}
	else if ( flPerc > 2.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flGlobalAlpha ) );
		surface()->DrawSetTexture( m_nTimerLowerSliceTextureID );
		surface()->DrawTexturedSubRect( 0, 0, cx, GetTall()/2, 1, 0, 0, 1 );
	}

	// Upper-left quad top
	if ( flPerc > 0.0f && flPerc < 1.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flAlpha ) );
		surface()->DrawSetTexture( m_nTimerUpperSliceTextureID );
		surface()->DrawTexturedSubRect( 0, 0, cx, GetTall()/2, 1, 0, 0, 1 );
	}
	else if ( flPerc > 1.0f )
	{
		surface()->DrawSetColor( Color( 255, 255, 255, flGlobalAlpha ) );
		surface()->DrawSetTexture( m_nTimerUpperSliceTextureID );
		surface()->DrawTexturedSubRect( 0, 0, cx, GetTall()/2, 1, 0, 0, 1 );
	}

#endif // PROGRAMMATIC_PIE
}

//-----------------------------------------------------------------------------
// Purpose: Update and draw the frame
//-----------------------------------------------------------------------------
void CIndicatorScreen::PaintIndicator( void )
{
	int nTextureID;
	
	switch( m_hScreenEntity->GetPlayerPinged() )
	{
	case 0:
		surface()->DrawSetColor( Color( 40, 40, 40, 255 ) );
		surface()->DrawFilledRect( 0, 0, GetWide(), GetTall() );
		return;
	case 1:
		nTextureID = m_nXTextureID;
		break;
	case 2:
		nTextureID = m_nOTextureID;
		break;
	default:
		nTextureID = ( m_hScreenEntity->IsChecked() ) ? m_nCheckTextureID : m_nUncheckedTextureID;
		break;
	}

	// Draw the background first
	surface()->DrawSetColor( Color( 255, 255, 255, 255 ) );
	surface()->DrawSetTexture( nTextureID );
	surface()->DrawTexturedRect( 0, 0, GetWide(), GetTall() );	
}

//-----------------------------------------------------------------------------
// Purpose: Update and draw the frame
//-----------------------------------------------------------------------------
void CIndicatorScreen::Paint( void )
{
	// Parent's turn
	BaseClass::Paint();

	if ( m_hScreenEntity == NULL )
		return;

	// Pick the type to update
	if ( m_hScreenEntity->IsCountdownTimer() )
	{
		PaintCountdownTimer();
	}
	else
	{
		PaintIndicator();
	}
}
