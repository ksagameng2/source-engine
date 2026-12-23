//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#include "cbase.h"

#include "hudelement.h"
#include "c_portal_player.h"
#include "portal_player_shared.h"
#include "vgui_controls/panel.h"
#include <vgui/isurface.h>
#include "iclientmode.h"
#include "hud_macros.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


using namespace vgui;

int ScreenTransform( const Vector& point, Vector& screen );

ConVar cl_coop_ping_indicator_scale ( "cl_coop_ping_indicator_scale", "64" );

class CHudCoopPingIndicator : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudCoopPingIndicator, vgui::Panel );

public:
	CHudCoopPingIndicator( const char *pElementName );
	virtual ~CHudCoopPingIndicator();
	virtual void Init( void );
	virtual void LevelInit( void );
	virtual void ApplySchemeSettings( IScheme *scheme );
	virtual bool ShouldDraw( void );
	virtual void Paint();
	
	void MsgFunc_HudPingIndicator( bf_read &msg );
private:
	
	void	DrawIndicatorHint( void );

	float	m_flStartDisplayTime;
	Vector	m_vecPingLocation;
	
	int		m_nArrowTexture;
};

DECLARE_HUDELEMENT( CHudCoopPingIndicator );
DECLARE_HUD_MESSAGE( CHudCoopPingIndicator, HudPingIndicator );

CHudCoopPingIndicator::CHudCoopPingIndicator( const char *pElementName ) :
	CHudElement( pElementName ), BaseClass( NULL, "CHudCoopPingIndicator" )
{
	vgui::Panel *pParent = GetClientMode()->GetViewport();
	SetParent( pParent );

	m_nArrowTexture = -1;
}

CHudCoopPingIndicator::~CHudCoopPingIndicator()
{
	if ( vgui::surface() && m_nArrowTexture != -1 )
	{
		vgui::surface()->DestroyTextureID( m_nArrowTexture );
		m_nArrowTexture = -1;
	}
}

void CHudCoopPingIndicator::ApplySchemeSettings( IScheme *scheme )
{
	BaseClass::ApplySchemeSettings( scheme );

	SetPaintBackgroundEnabled( false );
}


void CHudCoopPingIndicator::Init( void )
{
	// For draw the direction to our nearest portal
	if ( m_nArrowTexture == -1 )
	{
		m_nArrowTexture = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nArrowTexture, "HUD/hud_icon_arrow", true, false );
	}

	HOOK_HUD_MESSAGE( CHudCoopPingIndicator, HudPingIndicator );
}

void CHudCoopPingIndicator::LevelInit( void )
{
	// Start this strictly less than curtime + duration so it doesn't display till we get the ping message.
	m_flStartDisplayTime = -sv_portal_coop_ping_hud_indicitator_duration.GetFloat() - 1.0f;
}
//-----------------------------------------------------------------------------
// Purpose: Save CPU cycles by letting the HUD system early cull
// costly traversal.  Called per frame, return true if thinking and 
// painting need to occur.
//-----------------------------------------------------------------------------
bool CHudCoopPingIndicator::ShouldDraw( void )
{
	C_BasePlayer *player = C_BasePlayer::GetLocalPlayer();
	if ( player == NULL )
		return false;

	if ( GameRules()->IsMultiplayer() == false )
		return false;

	if ( m_flStartDisplayTime + sv_portal_coop_ping_hud_indicitator_duration.GetFloat() < gpGlobals->curtime )
	{
		return false;
	}

	return ( CHudElement::ShouldDraw() && !engine->IsDrawingLoadingImage() );
}


void CHudCoopPingIndicator::DrawIndicatorHint( void )
{
	if ( m_vecPingLocation == vec3_invalid )
		return;

	Vector vecScreen;
	ScreenTransform( m_vecPingLocation, vecScreen );

	float xCenter = ScreenWidth() / 2;
	float yCenter = ScreenHeight() / 2;

	float x = xCenter;
	float y = yCenter;

	// Find the real screen position
	x += 0.5 * vecScreen[0] * ScreenWidth() + 0.5;
	y -= 0.5 * vecScreen[1] * ScreenHeight() + 0.5;

	// Find the distance from the center of the screen
	float flDist = sqrt( Square(x-xCenter) + Square(y-yCenter) );
	
	// We want to map a circle onto the screen with some amount of padding
	const float flInnerCircle = (MIN(ScreenWidth(), ScreenHeight()) * 0.9f)/2;
	float flAng = atan2( y-yCenter, x-xCenter );

	float sa, ca;
	SinCos( flAng, &sa, &ca );

	// Now put it back
	x = (ScreenWidth()/2) + ( ca * MIN(flDist/2, flInnerCircle) );
	y = (ScreenHeight()/2) + ( sa * MIN(flDist/2, flInnerCircle) );

	const float flScale = cl_coop_ping_indicator_scale.GetFloat();

	Vertex_t verts[4];

	// Rotate about the center of the bitmap
	Vector2D center( x, y );

	// Choose a basis...
	Vector2D axis[2];
	axis[0].x = ca;
	axis[0].y = sa;
	axis[1].x = -axis[0].y;
	axis[1].y = axis[0].x;

	verts[0].m_TexCoord.Init( 0, 0 );
	Vector2DMA( center, -0.5f * flScale, axis[0], verts[0].m_Position );
	Vector2DMA( verts[0].m_Position, -0.5f * flScale, axis[1], verts[0].m_Position );

	verts[1].m_TexCoord.Init( 1, 0 );
	Vector2DMA( verts[0].m_Position, flScale, axis[0], verts[1].m_Position );

	verts[2].m_TexCoord.Init( 1, 1 );
	Vector2DMA( verts[1].m_Position, flScale, axis[1], verts[2].m_Position );

	verts[3].m_TexCoord.Init( 0, 1 );
	Vector2DMA( verts[0].m_Position, flScale, axis[1], verts[3].m_Position );

	// Get our color
	Color color = UTIL_Portal_Color( 0 );
	color[3] = (int) RemapValClamped( flDist, flInnerCircle/2, flInnerCircle, 0, 128 );

	surface()->DrawSetColor( color );
	surface()->DrawSetTexture( m_nArrowTexture );
	surface()->DrawTexturedPolygon( 4, verts );
}



void CHudCoopPingIndicator::Paint()
{
	DrawIndicatorHint();
}

void CHudCoopPingIndicator::MsgFunc_HudPingIndicator( bf_read &msg )
{
	C_Portal_Player *pPlayer = (C_Portal_Player *) C_BasePlayer::GetLocalPlayer();
	if ( pPlayer == NULL )
		return;

	m_flStartDisplayTime = gpGlobals->curtime;
	m_vecPingLocation.x = msg.ReadFloat();
	m_vecPingLocation.y = msg.ReadFloat();
	m_vecPingLocation.z = msg.ReadFloat();
}