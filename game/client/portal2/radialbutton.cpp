//============== Copyright © Valve Corporation, All rights reserved. =================//
//
//=====================================================================================//

#include "cbase.h"

#include <vgui_controls/imagepanel.h>

#include "radialbutton.h"
#include "radialmenu.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


extern ConVar RadialMenuDebug;


#define RADIAL_BUTTON_ICON_SIZE 80


CRadialButton::CRadialButton( vgui::Panel *parent, const char *panelName )
	: CPolygonButton( parent, panelName )
{
	if ( RadialMenuDebug.GetBool() )
	{
		SetCursor( vgui::dc_crosshair );
	}
	else
	{
		SetCursor( NULL );
	}

	m_nMainMaterial = vgui::surface()->CreateNewTextureID();
	vgui::surface()->DrawSetTextureFile( m_nMainMaterial, "vgui/white" , true, false );

	m_chosen = false;
	m_hasBorders = true;
	m_armedFont = m_defaultFont = NULL;

	m_unscaledSubmenuPoints.RemoveAll();
	m_submenuPoints = NULL;
	m_numSubmenuPoints = 0;
	m_hasSubmenu = false;
	m_fakeArmed = false;

	m_fMaxScale = 1.0f;

	m_bPulse = false;

	m_nGLaDOSResponse = 0;

	m_passthru = NULL;
	m_parent = dynamic_cast< CRadialMenu * >(parent);

	// Setup our icon image
	m_pIcon = new vgui::ImagePanel( this, "RadialButtonImage" );
	m_pIcon->SetVisible( false );
	m_pIcon->SetPos( 0, 0 );
	m_pIcon->SetZPos( 2 );
	m_pIcon->SetEnabled( true );
	m_pIcon->SetShouldScaleImage( true );
	m_pIcon->SetSize( 128, 128 );
	m_pIcon->SetMouseInputEnabled( false );
}

CRadialButton::~CRadialButton()
{
	if ( vgui::surface() && m_nMainMaterial != -1 )
	{
		vgui::surface()->DestroyTextureID( m_nMainMaterial );
		m_nMainMaterial = -1;
	}
}


void CRadialButton::ShowSubmenuIndicator( bool state )
{
	m_hasSubmenu = state;
}


void CRadialButton::SetPassthru( CRadialButton *button )
{
	m_passthru = button;
	if ( button )
	{
		SetZPos( -1 );
	}
	else
	{
		SetZPos( 0 );
	}
}


void CRadialButton::SetImage( const char *lpszImage )
{
	if ( m_pIcon )
	{
		m_pIcon->SetImage( lpszImage );
		m_pIcon->SetVisible( true );
	}
}


void CRadialButton::GetImagePos( int &x, int &y )
{
	if ( m_pIcon )
	{
		m_pIcon->GetPos( x, y );
		LocalToScreen( x, y );
	}
}


CRadialButton *CRadialButton::GetPassthru( void )
{
	return m_passthru;
}


void CRadialButton::UpdateHotspots( KeyValues *data )
{
	BaseClass::UpdateHotspots( data );

	// clear out our old submenu hotspot
	if ( m_submenuPoints )
	{
		delete[] m_submenuPoints;
		m_submenuPoints = NULL;
		m_numSubmenuPoints = 0;
	}
	m_unscaledSubmenuPoints.RemoveAll();

	// read in a new one
	KeyValues *points = data->FindKey( "SubmenuHotspot", false );
	if ( points )
	{
		for ( KeyValues *value = points->GetFirstValue(); value; value = value->GetNextValue() )
		{
			const char *str = value->GetString();

			float x, y;
			if ( 2 == sscanf( str, "%f %f", &x, &y ) )
			{
				m_unscaledSubmenuPoints.AddToTail( Vector2D( x, y ) );
			}
		}
	}

	if ( RadialMenuDebug.GetBool() )
	{
		InvalidateLayout( false, true );
	}
}


void CRadialButton::PerformLayout( void )
{
	int wide, tall;
	GetSize( wide, tall );

	if ( m_submenuPoints )
	{
		delete[] m_submenuPoints;
		m_submenuPoints = NULL;
		m_numSubmenuPoints = 0;
	}

	// generate scaled points
	m_numSubmenuPoints = m_unscaledSubmenuPoints.Count();
	if ( m_numSubmenuPoints )
	{
		m_submenuPoints = new vgui::Vertex_t[ m_numSubmenuPoints ];
		for ( int i=0; i<m_numSubmenuPoints; ++i )
		{
			float x = m_unscaledSubmenuPoints[i].x * wide;
			float y = m_unscaledSubmenuPoints[i].y * tall;
			m_submenuPoints[i].Init( Vector2D( x, y ), m_unscaledSubmenuPoints[i] );
		}
	}

	bool isArmed = ( IsArmed() || m_fakeArmed );
	vgui::HFont currentFont = (isArmed) ? m_armedFont : m_defaultFont;
	if ( currentFont )
	{
		SetFont( currentFont );
	}

	BaseClass::PerformLayout();

	float flScale;
	if ( isArmed )
	{
		flScale = MIN( m_fMaxScale, 1.0f );
	}
	else if ( m_bPulse )
	{
		flScale = MIN( m_fMaxScale, 0.5f + 0.25f * fabsf( sinf( gpGlobals->curtime * 5.0f ) ) );
	}
	else
	{
		flScale = MIN( m_fMaxScale, 0.5f );
	}

	flScale *= MIN( YRES( RADIAL_BUTTON_ICON_SIZE ), 128.0f ) / 128.0f;

	// Fix up the image position
	Vector2D center( (m_hotspotMins + m_hotspotMaxs) * 0.5f );
	m_pIcon->GetSize( wide, tall );

	wide = (float) wide * flScale;
	tall = (float) tall * flScale;
	m_pIcon->SetPos( center.x-(wide/2), center.y-(tall/2) );
	m_pIcon->SetScaleAmount( flScale );
	SetText(""); // FIXME: Don't draw our text

	int flAlpha = ( isArmed ) ? 255 : 160;
	if ( !IsEnabled() )
	{
		flAlpha = 16;
	}
	m_pIcon->SetAlpha( flAlpha );	
}


Color CRadialButton::GetRadialFgColor( void )
{
	Color c = BaseClass::GetButtonFgColor();
	if ( !IsEnabled() || GetPassthru() )
	{
		c = m_disabledFgColor;
	}
	else if ( m_chosen )
	{
		c = m_chosenFgColor;
	}
	else if ( m_fakeArmed )
	{
		c = m_armedFgColor;
	}
	c[3] = 64;
	return c;
}


Color CRadialButton::GetRadialBgColor( void )
{
	Color c = BaseClass::GetButtonBgColor();
	if ( GetPassthru() )
	{
		if ( IsArmed() || m_fakeArmed )
		{
			for ( int i=0; i<4; ++i )
			{
				c[i] = m_disabledBgColor[i] * 0.8f + m_armedBgColor[i] * 0.2f;
			}
		}
		else
		{
			c = m_disabledBgColor;
		}
	}
	else if ( !IsEnabled() )
	{
		c = m_disabledBgColor;
	}
	else if ( m_chosen )
	{
		c = m_chosenBgColor;
	}
	else if ( m_fakeArmed )
	{
		c = m_armedBgColor;
	}
	
	return c;
}


void CRadialButton::SetMaxScale( float fMaxScale )
{
	if ( m_fMaxScale == fMaxScale )
		return;

	if ( m_fMaxScale > fMaxScale )
	{
		int a = 10;
		a = 1;
	}

	m_fMaxScale = fMaxScale;
	InvalidateLayout();
}


void CRadialButton::GetHotspotBounds( int *minX, int *minY, int *maxX, int *maxY )
{
	if ( minX )
	{
		*minX = (int) m_hotspotMins.x;
	}

	if ( minY )
	{
		*minY = (int) m_hotspotMins.y;
	}

	if ( maxX )
	{
		*maxX = (int) m_hotspotMaxs.x;
	}

	if ( maxY )
	{
		*maxY = (int) m_hotspotMaxs.y;
	}
}


//-----------------------------------------------------------------------------
// Purpose: Paints the polygonal background
//-----------------------------------------------------------------------------
void CRadialButton::PaintBackground( void )
{
	if ( RadialMenuDebug.GetBool() && (IsArmed() || m_fakeArmed) )
	{
		Color c = GetRadialFgColor();
		vgui::surface()->DrawSetColor( c );
		vgui::surface()->DrawFilledRect( m_hotspotMins.x, m_hotspotMins.y, m_hotspotMaxs.x, m_hotspotMaxs.y );
	}

	Color c = GetRadialBgColor();
	vgui::surface()->DrawSetColor( c );
	vgui::surface()->DrawSetTexture( m_nMainMaterial );

	if ( RadialMenuDebug.GetInt() == 2 )
	{
		vgui::surface()->DrawTexturedPolygon( m_numHotspotPoints, m_hotspotPoints );
	}
	else
	{
		vgui::surface()->DrawTexturedPolygon( m_numVisibleHotspotPoints, m_visibleHotspotPoints );
	}

	if ( m_numSubmenuPoints && m_hasSubmenu )
	{
		vgui::surface()->DrawTexturedPolygon( m_numSubmenuPoints, m_submenuPoints );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Paints the polygonal border
//-----------------------------------------------------------------------------
void CRadialButton::PaintBorder( void )
{
	if ( !m_hasBorders )
		return;

	Color c = GetRadialFgColor();
	vgui::surface()->DrawSetColor( c );
	vgui::surface()->DrawSetTexture( m_nWhiteMaterial );

	if ( RadialMenuDebug.GetInt() == 2 )
	{
		vgui::surface()->DrawTexturedPolyLine( m_hotspotPoints, m_numHotspotPoints );
	}
	else
	{
		vgui::surface()->DrawTexturedPolyLine( m_visibleHotspotPoints, m_numVisibleHotspotPoints );
	}

	if ( m_numSubmenuPoints && m_hasSubmenu )
	{
		vgui::surface()->DrawTexturedPolyLine( m_submenuPoints, m_numSubmenuPoints );
	}
}


void CRadialButton::Paint( void )
{
	BaseClass::Paint();

	if ( ( IsArmed() || m_fakeArmed ) && m_pIcon->GetNumFrames() > 1 )
	{
		int nFrame = MIN( ( sinf( gpGlobals->curtime * 7.5f ) + 1.0f ) * 0.5f * m_pIcon->GetNumFrames(), m_pIcon->GetNumFrames() - 1 );
		m_pIcon->SetFrame( nFrame );
	}
	else
	{
		m_pIcon->SetFrame( 0 );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Hard-coding colors for now
//-----------------------------------------------------------------------------
void CRadialButton::ApplySchemeSettings( vgui::IScheme *scheme )
{
	BaseClass::ApplySchemeSettings( scheme );
	MEM_ALLOC_CREDIT();
	SetDefaultColor( scheme->GetColor( "rosette.DefaultFgColor", Color( 255, 176, 0, 255 ) ), scheme->GetColor( "rosette.DefaultBgColor", Color( 0, 0, 0, 128 ) ) );
	m_armedFgColor = scheme->GetColor( "rosette.DefaultFgColor", Color( 255, 176, 0, 255 ) );
	m_armedBgColor = scheme->GetColor( "rosette.ArmedBgColor", Color( 0, 28, 192, 128 ) );
	SetArmedColor( m_armedFgColor, m_armedBgColor );
	m_disabledBgColor = scheme->GetColor( "rosette.DisabledBgColor", Color( 0, 0, 0, 128 ) );
	m_disabledFgColor = scheme->GetColor( "rosette.DisabledFgColor", Color( 0, 0, 0, 128 ) );
	m_chosenFgColor = scheme->GetColor( "rosette.DefaultFgColor", Color( 255, 176, 0, 255 ) );
	m_chosenBgColor = scheme->GetColor( "rosette.ArmedBgColor", Color( 0, 28, 192, 128 ) );
	SetMouseClickEnabled( MOUSE_RIGHT, true );
	SetMouseClickEnabled( MOUSE_LEFT, true );
	SetButtonActivationType( ACTIVATE_ONPRESSED );

	m_hasBorders = false;
	const char *borderStr = scheme->GetResourceString( "rosette.DrawBorder" );
	if ( borderStr && atoi( borderStr ) )
	{
		m_hasBorders = true;
	}

	const char *fontStr = scheme->GetResourceString( "rosette.DefaultFont" );
	if ( fontStr )
	{
		m_defaultFont = scheme->GetFont( fontStr, true );
	}
	else
	{
		m_defaultFont = scheme->GetFont( "Default", true );
	}

	fontStr = scheme->GetResourceString( "rosette.ArmedFont" );
	if ( fontStr )
	{
		m_armedFont = scheme->GetFont( fontStr, true );
	}
	else
	{
		m_armedFont = scheme->GetFont( "Default", true );
	}
	SetFont( m_defaultFont );

	if ( RadialMenuDebug.GetBool() )
	{
		SetCursor( vgui::dc_crosshair );
	}
	else
	{
		SetCursor( NULL );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Mark this button as "chosen".  Basically, it means we draw a different color as the radial menu fades out.
//-----------------------------------------------------------------------------
void CRadialButton::SetChosen( bool chosen )
{
	m_chosen = chosen;		
}


//----------------------------------------------------------------------------------------------------
// Mark this button as "armed" because of a cursor pos off the screen (low FPS).
//----------------------------------------------------------------------------------------------------
void CRadialButton::SetFakeArmed( bool armed )
{
	m_fakeArmed = armed;
}


//----------------------------------------------------------------------------------------------------
// Plays a rollover sound if the cursor has left the center
//----------------------------------------------------------------------------------------------------
void CRadialButton::OnCursorEntered( void )
{
	int nSlot = vgui::ipanel()->GetMessageContextId( GetVPanel() );
	ACTIVE_SPLITSCREEN_PLAYER_GUARD( nSlot );

	int wide, tall;
	GetSize( wide, tall );

	int centerx = wide / 2;
	int centery = tall / 2;

	int x, y;
	vgui::surface()->SurfaceGetCursorPos( x, y );
	ScreenToLocal( x, y );

	if ( x != centerx || y != centery )
	{
		if ( m_parent )
		{
			m_parent->OnCursorEnteredButton( x, y, this );
		}
	}

	m_fakeArmed = false;

	BaseClass::OnCursorEntered();
}

//----------------------------------------------------------------------------------------------------
// Right-click cancels, otherwise, the normal button logic applies
//----------------------------------------------------------------------------------------------------
void CRadialButton::OnMousePressed( vgui::MouseCode code )
{
	if ( code == MOUSE_RIGHT )
	{
		SetCommand( "done" );
	}
	else
	{
		SetChosen( true );
	}
	
	// FIXME: Is there a better way to pass this up?
	if ( m_parent )
	{
		m_parent->OnMousePressed( code );
	}
	
	BaseClass::OnMousePressed( code );
}


bool CRadialButton::IsChosen( void )
{
	return m_chosen;
}


void CRadialButton::SetPulse( bool bPulse )
{
	m_bPulse = bPulse;
}


int CRadialButton::GetGLaDOSResponse( void ) const
{
	return m_nGLaDOSResponse;
}


void CRadialButton::SetGLaDOSResponse( int nResponse )
{
	m_nGLaDOSResponse = nResponse;
}
