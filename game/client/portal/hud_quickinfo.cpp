//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "iclientmode.h"
#include "engine/ienginesound.h"
#include "vgui_controls/animationcontroller.h"
#include "vgui_controls/controls.h"
#include "vgui_controls/panel.h"
#include "vgui/isurface.h"
#include "c_portal_player.h"
#include "c_weapon_portalgun.h"
#include "igameuifuncs.h"
#include "portal_mp_gamerules.h"
#include "radialmenu.h"
#include "ivieweffects.h"
#include "input.h"

#include "c_weapon_paintgun.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define	HEALTH_WARNING_THRESHOLD	25

#define PIXEL_CROSSHAIR

extern bool g_bShowGhostedPortals;

static ConVar	hud_quickinfo( "hud_quickinfo", "1", FCVAR_ARCHIVE );
static ConVar	hud_quickinfo_swap( "hud_quickinfo_swap", "0", FCVAR_ARCHIVE );

extern ConVar crosshair;

#define QUICKINFO_EVENT_DURATION	1.0f
#define	QUICKINFO_BRIGHTNESS_FULL	255
#define	QUICKINFO_BRIGHTNESS_DIM	64
#define	QUICKINFO_FADE_IN_TIME		0.5f
#define QUICKINFO_FADE_OUT_TIME		2.0f

/*
==================================================
CHUDQuickInfo 
==================================================
*/

using namespace vgui;

class CHUDQuickInfo : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHUDQuickInfo, vgui::Panel );
public:
	CHUDQuickInfo( const char *pElementName );
	virtual ~CHUDQuickInfo();

	void Init( void );
	void VidInit( void );
	bool ShouldDraw( void );

	virtual void Paint();
	virtual void ApplySchemeSettings( IScheme *scheme );

private:
	void	DrawCrosshair( Color color, float flApparentZ );
	void	DrawPortalHint( const Vector &vecPosition, bool bBluePortal );
	void	DrawPortalHints( void );

	void	DrawWarning( int x, int y, CHudTexture *icon, float &time );
	void	UpdateEventTime( void );
	bool	EventTimeElapsed( void );

	float	m_flLastEventTime;
	
	float	m_fLastPlacedAlpha[2];
	bool	m_bLastPlacedAlphaCountingUp[2];

#if !defined( PIXEL_CROSSHAIR )
	CHudTexture	*m_icon_c;
#endif

	CHudTexture	*m_icon_rbn;	// right bracket
	CHudTexture	*m_icon_lbn;	// left bracket

	CHudTexture	*m_icon_rb;		// right bracket, full
	CHudTexture	*m_icon_lb;		// left bracket, full

//	CHudTexture	*m_icon_rbe;	// right bracket, empty
//	CHudTexture	*m_icon_lbe;	// left bracket, empty

//	CHudTexture	*m_icon_rbnone;	// right bracket
//	CHudTexture	*m_icon_lbnone;	// left bracket
	
	int		m_nArrowTexture;

	int		m_nCursorRadius;
	int		m_nPortalIconOffsetX;
	int		m_nPortalIconOffsetY;
	float	m_flPortalIconScale;
};

DECLARE_HUDELEMENT( CHUDQuickInfo );

CHUDQuickInfo::CHUDQuickInfo( const char *pElementName ) :
	CHudElement( pElementName ), BaseClass( NULL, "HUDQuickInfo" )
{
	vgui::Panel *pParent = GetClientMode()->GetViewport();
	SetParent( pParent );

	SetHiddenBits( HIDEHUD_CROSSHAIR );

	m_fLastPlacedAlpha[0] = m_fLastPlacedAlpha[1] = 0.0f;
	m_bLastPlacedAlphaCountingUp[0] = m_bLastPlacedAlphaCountingUp[1] = true;

	m_nArrowTexture = -1;

	m_nCursorRadius = 0;
	m_nPortalIconOffsetX = 0;
	m_nPortalIconOffsetY = 0;
	m_flPortalIconScale = 1.0f;
}

CHUDQuickInfo::~CHUDQuickInfo()
{
	// Try not to leave crap lying around
	if ( surface() )
	{
		if ( m_nArrowTexture != -1 )
		{
			surface()->DestroyTextureID( m_nArrowTexture );
			m_nArrowTexture = -1;
		}
	}
}

void CHUDQuickInfo::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	if ( IsGameConsole() )
	{
		m_nCursorRadius = vgui::scheme()->GetProportionalScaledValue( 7 );

		m_nPortalIconOffsetX = vgui::scheme()->GetProportionalScaledValue( 4 );
		m_nPortalIconOffsetY = vgui::scheme()->GetProportionalScaledValue( 7 );
		m_flPortalIconScale = 0.6667f * (float)vgui::scheme()->GetProportionalScaledValue( 100 )/100.0f;
		if ( fabs( m_flPortalIconScale - 1.0f ) <= 0.001f )
		{
			// ideally want no scaling at 1280x720
			m_flPortalIconScale = 1.0f;
		}
	}
	else
	{
		m_nCursorRadius = 10;

		m_nPortalIconOffsetX = 6;
		m_nPortalIconOffsetY = 10;
		m_flPortalIconScale = 1.0f;
	}

	SetPaintBackgroundEnabled( false );
}


void CHUDQuickInfo::Init( void )
{
	// Clear this data
	m_flLastEventTime = 0.0f;

	// For draw the direction to our nearest portal
	if ( m_nArrowTexture == -1 )
	{
		m_nArrowTexture = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_nArrowTexture, "HUD/hud_icon_arrow", true, false );
	}
}


void CHUDQuickInfo::VidInit( void )
{
	Init();

#if !defined( PIXEL_CROSSHAIR )
	m_icon_c = HudIcons().GetIcon( "crosshair" );
#endif

	m_icon_rb = HudIcons().GetIcon( "portal_crosshair_right_valid" );
	m_icon_lb = HudIcons().GetIcon( "portal_crosshair_left_valid" );
//	m_icon_rbe = HudIcons().GetIcon( "portal_crosshair_last_placed" );
//	m_icon_lbe = HudIcons().GetIcon( "portal_crosshair_last_placed" );
	m_icon_rbn = HudIcons().GetIcon( "portal_crosshair_right_invalid" );
	m_icon_lbn = HudIcons().GetIcon( "portal_crosshair_left_invalid" );
//	m_icon_rbnone = HudIcons().GetIcon( "crosshair_right" );
//	m_icon_lbnone = HudIcons().GetIcon( "crosshair_left" );

}


void CHUDQuickInfo::DrawWarning( int x, int y, CHudTexture *icon, float &time )
{
	float scale	= (int)( fabs(sin(gpGlobals->curtime*8.0f)) * 128.0);

	// Only fade out at the low point of our blink
	if ( time <= (gpGlobals->frametime * 200.0f) )
	{
		if ( scale < 40 )
		{
			time = 0.0f;
			return;
		}
		else
		{
			// Counteract the offset below to survive another frame
			time += (gpGlobals->frametime * 200.0f);
		}
	}
	
	// Update our time
	time -= (gpGlobals->frametime * 200.0f);
	Color caution = GetHud().m_clrCaution;
	caution[3] = scale * 255;

	icon->DrawSelf( x, y, caution );
}

//-----------------------------------------------------------------------------
// Purpose: Save CPU cycles by letting the HUD system early cull
// costly traversal.  Called per frame, return true if thinking and 
// painting need to occur.
//-----------------------------------------------------------------------------
bool CHUDQuickInfo::ShouldDraw( void )
{
#if !defined( PIXEL_CROSSHAIR )
	if ( !m_icon_c )
		return false;
#endif

	if ( !m_icon_rb || !m_icon_rbn || !m_icon_lb || !m_icon_lbn )
		return false;

	if ( GetClientMode()->ShouldDrawCrosshair() == false )
		return false;

	C_BasePlayer *player = C_BasePlayer::GetLocalPlayer();
	if ( player == NULL )
		return false;

	if ( !crosshair.GetBool() )
		return false;

	if ( IsRadialMenuOpen() )
		return false;

	if ( player->GetPlayerRenderMode( GET_ACTIVE_SPLITSCREEN_SLOT() ) == PLAYER_RENDER_THIRDPERSON )
		return false;

	if ( player->GetViewEntity() != NULL && player->GetViewEntity() != player )
		return false;

	return ( CHudElement::ShouldDraw() && !engine->IsDrawingLoadingImage() );
}


void CHUDQuickInfo::DrawPortalHint( const Vector &vecPosition, bool bBluePortal )
{
	if ( vecPosition == vec3_invalid )
		return;

	Vector vecScreen;
	ScreenTransform( vecPosition, vecScreen );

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

	// Get our color
	Color color = UTIL_Portal_Color( (bBluePortal)?1:2, GetSplitScreenViewPlayer()->GetTeamNumber() );
	color[ 0 ] = ( color[ 0 ] < 5 ) ? ( 5 ) : ( MIN( 255.0f, color[ 0 ] + ( 1.0f - ( static_cast< float >( color[ 0 ] ) / 255.0f ) ) * 64.0f ) );
	color[ 1 ] = ( color[ 1 ] < 5 ) ? ( 5 ) : ( MIN( 255.0f, color[ 1 ] + ( 1.0f - ( static_cast< float >( color[ 1 ] ) / 255.0f ) ) * 64.0f ) );
	color[ 2 ] = ( color[ 2 ] < 5 ) ? ( 5 ) : ( MIN( 255.0f, color[ 2 ] + ( 1.0f - ( static_cast< float >( color[ 2 ] ) / 255.0f ) ) * 64.0f ) );

	color[3] = (int) RemapValClamped( flDist, flInnerCircle/2, flInnerCircle, 0, 128 );

	const float flScale = 64.0f;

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

	surface()->DrawSetTexture( m_nArrowTexture );
	surface()->DrawSetColor( color );
	surface()->DrawTexturedPolygon( 4, verts );
}

void CHUDQuickInfo::DrawPortalHints( void )
{
	// First, find all the portals in the map
	C_Portal_Player *pPortalPlayer = (C_Portal_Player*)( C_BasePlayer::GetLocalPlayer() );
	if ( pPortalPlayer == NULL )
		return;

	C_BaseCombatWeapon *pWeapon = pPortalPlayer->GetActiveWeapon();
	if ( pWeapon == NULL )
		return;

	C_WeaponPortalgun *pPortalgun = dynamic_cast<C_WeaponPortalgun*>( pWeapon );
	if ( pPortalgun == NULL )
		return;

	// Draw them both
	DrawPortalHint( pPortalgun->GetBluePortalPosition(), true );
	DrawPortalHint( pPortalgun->GetOrangePortalPosition(), false );
}

void CHUDQuickInfo::DrawCrosshair( Color color, float flApparentZ )
{
#if !defined( PIXEL_CROSSHAIR )
	int	xCenter	= ( ScreenWidth() - m_icon_c->Width() ) / 2;
	int	yCenter = ( ScreenHeight() - m_icon_c->Height() ) / 2;
	m_icon_c->DrawSelf( xCenter, yCenter, color );
#else
	int	xCenter	= ScreenWidth() / 2;
	int	yCenter = ScreenHeight() / 2;

	surface()->DrawSetApparentDepth( flApparentZ );
	surface()->DrawSetColor( color );
	surface()->DrawFilledRect( xCenter, yCenter, xCenter + 1, yCenter + 1 );
	surface()->DrawFilledRect( xCenter + m_nCursorRadius, yCenter, xCenter + m_nCursorRadius + 1, yCenter + 1 );
	surface()->DrawFilledRect( xCenter - m_nCursorRadius, yCenter, xCenter - m_nCursorRadius + 1, yCenter + 1 );
	surface()->DrawFilledRect( xCenter, yCenter + m_nCursorRadius, xCenter + 1, yCenter + m_nCursorRadius + 1 );
	surface()->DrawFilledRect( xCenter, yCenter - m_nCursorRadius, xCenter + 1, yCenter - m_nCursorRadius + 1 );
	surface()->DrawClearApparentDepth();
#endif
}

void CHUDQuickInfo::Paint()
{
	/*
	if ( g_bShowGhostedPortals )
	{
		DrawPortalHints();
	}
	*/

	C_Portal_Player *pPortalPlayer = (C_Portal_Player*)( GetSplitScreenViewPlayer() );
	if ( pPortalPlayer == NULL )
		return;

	C_BaseCombatWeapon *pWeapon = pPortalPlayer->GetActiveWeapon();

	// Find any full-screen fades
	byte color[4];
	bool blend;
	GetViewEffects()->GetFadeParams( &color[0], &color[1], &color[2], &color[3], &blend );

	SetActive( true );

	float flFadeAlpha = color[3];
	Color clrNormal = Color( 255, 255, 255, 255 );
	clrNormal[3] = (255-flFadeAlpha);	// Crossfade as a fullscreen fade is happening

	// Calculate depth for stereo rendering
	float flApparentZ = vgui::STEREO_NOOP;
	if ( materials->IsStereoActiveThisFrame() )
	{
		Vector pos, fwd, right, up;
		pPortalPlayer->EyePositionAndVectors(&pos, &fwd, &right, &up);
		Vector vecEnd = pos + ( fwd * MAX_TRACE_LENGTH );

		Ray_t ray;
		ray.Init( pos, vecEnd );

		// Cast a normal ray ignoring any portals
		trace_t tr;
		CTraceFilterSimple traceFilter( pPortalPlayer, COLLISION_GROUP_NONE );
		enginetrace->TraceRay( ray, MASK_SHOT, &traceFilter, &tr );
		if ( !tr.allsolid || !tr.startsolid )
		{
			// Ray is valid, so start with the distance to this first hit
			flApparentZ = ( tr.endpos - tr.startpos ).Length();

			// Check if the ray hit a portal, and if so, add the length of a second ray on the other side of the portal.
			// NOTE: I'm only going one portal deep because this is all we really need for stereo to look correct.
			float fMustBeCloserThan = tr.fraction + 0.01f;
			CPortal_Base2D *pIntersectedPortal = UTIL_Portal_FirstAlongRay( ray, fMustBeCloserThan );
			if ( pIntersectedPortal )
			{
				// Ray hit a portal, so generate a new ray on the other side of the portal by transforming the
				// ray intersection and the original end point of the ray by the portal transform.
				Vector newStartPos;
				UTIL_Portal_PointTransform( pIntersectedPortal->MatrixThisToLinked(), tr.endpos, newStartPos );

				Vector newEndPos;
				UTIL_Portal_PointTransform( pIntersectedPortal->MatrixThisToLinked(), vecEnd, newEndPos );

				Ray_t newRay;
				newRay.Init( newStartPos, newEndPos );

				trace_t tr2;
				CTraceFilterSimple traceFilter( pIntersectedPortal, COLLISION_GROUP_NONE );
				enginetrace->TraceRay( newRay, MASK_SHOT | CONTENTS_WATER | CONTENTS_SLIME, &traceFilter, &tr2 );
				if ( !tr2.allsolid )
				{
					flApparentZ += ( tr2.endpos - tr2.startpos ).Length();
				}
			}
		}
	}

	DrawCrosshair( clrNormal, flApparentZ );

	if ( !pWeapon )
		return;

#if 0
	// paint hud
	C_WeaponPaintGun *pPaintGun = dynamic_cast<C_WeaponPaintGun*>( pWeapon );
	if ( pPaintGun )
	{
		if ( !pPaintGun->HasAnyPaintPower() )
		{
			return;
		}

		clrNormal = MapPowerToColor( pPaintGun->GetSubType() );
	}
#endif

	// adjust center for the bigger crosshairs
	int xCenter	= ScreenWidth() / 2;
	int yCenter = ScreenHeight() / 2;

	C_WeaponPortalgun *pPortalgun = dynamic_cast<C_WeaponPortalgun*>( pWeapon );

	if ( !hud_quickinfo.GetInt() || !pPortalgun || ( !pPortalgun->CanFirePortal1() && !pPortalgun->CanFirePortal2() ) )
	{
		return;
	}

	const unsigned char iAlphaStart = 150;
	
	int iTeamNumber = pPortalPlayer->GetTeamNumber();

	bool bCompleteWeapon = ( pPortalgun->CanFirePortal1() && pPortalgun->CanFirePortal2() );

	bool bSwaped = hud_quickinfo_swap.GetBool();
	if ( ::input->ControllerModeActive() && bCompleteWeapon )
	{
		bSwaped = !bSwaped;
	}

	Color portal1Color = UTIL_Portal_Color( bSwaped ? 2 : 1, iTeamNumber );
	Color portal2Color = UTIL_Portal_Color( bSwaped ? 1 : 2, iTeamNumber );

	portal1Color[ 0 ] = ( portal1Color[ 0 ] < 5 ) ? ( 5 ) : ( MIN( 255.0f, portal1Color[ 0 ] + ( 1.0f - ( static_cast< float >( portal1Color[ 0 ] ) / 255.0f ) ) * 64.0f ) );
	portal1Color[ 1 ] = ( portal1Color[ 1 ] < 5 ) ? ( 5 ) : ( MIN( 255.0f, portal1Color[ 1 ] + ( 1.0f - ( static_cast< float >( portal1Color[ 1 ] ) / 255.0f ) ) * 64.0f ) );
	portal1Color[ 2 ] = ( portal1Color[ 2 ] < 5 ) ? ( 5 ) : ( MIN( 255.0f, portal1Color[ 2 ] + ( 1.0f - ( static_cast< float >( portal1Color[ 2 ] ) / 255.0f ) ) * 64.0f ) );

	portal2Color[ 0 ] = ( portal2Color[ 0 ] < 5 ) ? ( 5 ) : ( MIN( 255.0f, portal2Color[ 0 ] + ( 1.0f - ( static_cast< float >( portal2Color[ 0 ] ) / 255.0f ) ) * 64.0f ) );
	portal2Color[ 1 ] = ( portal2Color[ 1 ] < 5 ) ? ( 5 ) : ( MIN( 255.0f, portal2Color[ 1 ] + ( 1.0f - ( static_cast< float >( portal2Color[ 1 ] ) / 255.0f ) ) * 64.0f ) );
	portal2Color[ 2 ] = ( portal2Color[ 2 ] < 5 ) ? ( 5 ) : ( MIN( 255.0f, portal2Color[ 2 ] + ( 1.0f - ( static_cast< float >( portal2Color[ 2 ] ) / 255.0f ) ) * 64.0f ) );

	portal1Color[ 3 ] = portal2Color[ 3 ] = clamp( iAlphaStart-flFadeAlpha, 0, 255 );

	const int iBaseLastPlacedAlpha = 128;
	Color lastPlaced1Color = Color( portal1Color[0], portal1Color[1], portal1Color[2], iBaseLastPlacedAlpha );
	Color lastPlaced2Color = Color( portal2Color[0], portal2Color[1], portal2Color[2], iBaseLastPlacedAlpha );

	if ( pPortalgun->CanFirePortal1() && pPortalgun->CanFirePortal2() )
	{
		bool bBluePortalOpen = ( ( bSwaped ) ? ( pPortalgun->GetOrangePortalPosition() != vec3_invalid ) : ( pPortalgun->GetBluePortalPosition() != vec3_invalid ) );
		bool bOrangePortalOpen = ( ( bSwaped ) ? ( pPortalgun->GetBluePortalPosition() != vec3_invalid ) : ( pPortalgun->GetOrangePortalPosition() != vec3_invalid ) );

		lastPlaced1Color[3] = ( bBluePortalOpen ) ? (255-flFadeAlpha) : 0.0f;
		lastPlaced2Color[3] = ( bOrangePortalOpen ) ? (255-flFadeAlpha) : 0.0f;
	}

	Color clrPortal = ( pPortalgun->CanFirePortal1() ) ? portal1Color : portal2Color;
	clrPortal[3] = clamp( clrPortal[3]-flFadeAlpha, 0, 255 );

	// Draw both outlines
	m_icon_lbn->DrawSelf( 
		xCenter - m_nPortalIconOffsetX - m_icon_lbn->EffectiveWidth( m_flPortalIconScale )/2, 
		yCenter - m_nPortalIconOffsetY - m_icon_lbn->EffectiveHeight( m_flPortalIconScale )/2, 
		m_icon_lbn->EffectiveWidth( m_flPortalIconScale ),
		m_icon_lbn->EffectiveHeight( m_flPortalIconScale ),
		bCompleteWeapon ? portal1Color : clrPortal,
		flApparentZ );

	m_icon_rbn->DrawSelf( 
		xCenter + m_nPortalIconOffsetX - m_icon_rbn->EffectiveWidth( m_flPortalIconScale )/2, 
		yCenter + m_nPortalIconOffsetY - m_icon_rbn->EffectiveHeight( m_flPortalIconScale )/2, 
		m_icon_rbn->EffectiveWidth( m_flPortalIconScale ),
		m_icon_rbn->EffectiveHeight( m_flPortalIconScale ),
		bCompleteWeapon ? portal2Color : clrPortal,
		flApparentZ );

	// Draw the "filled" portion to show which we fired last
	m_icon_lb->DrawSelf( 
		xCenter - m_nPortalIconOffsetX - m_icon_lb->EffectiveWidth( m_flPortalIconScale )/2, 
		yCenter - m_nPortalIconOffsetY - m_icon_lb->EffectiveHeight( m_flPortalIconScale )/2, 
		m_icon_lb->EffectiveWidth( m_flPortalIconScale ),
		m_icon_lb->EffectiveHeight( m_flPortalIconScale ),
		bCompleteWeapon ? lastPlaced1Color : clrPortal,
		flApparentZ );

	m_icon_rb->DrawSelf( 
		xCenter + m_nPortalIconOffsetX - m_icon_rb->EffectiveWidth( m_flPortalIconScale )/2, 
		yCenter + m_nPortalIconOffsetY - m_icon_rb->EffectiveHeight( m_flPortalIconScale )/2, 
		m_icon_rb->EffectiveWidth( m_flPortalIconScale ),
		m_icon_rb->EffectiveHeight( m_flPortalIconScale ),
		bCompleteWeapon ? lastPlaced2Color : clrPortal, 
		flApparentZ );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHUDQuickInfo::UpdateEventTime( void )
{
	m_flLastEventTime = gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CHUDQuickInfo::EventTimeElapsed( void )
{
	if (( gpGlobals->curtime - m_flLastEventTime ) > QUICKINFO_EVENT_DURATION )
		return true;

	return false;
}

