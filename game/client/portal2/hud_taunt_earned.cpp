//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//

#include "cbase.h"

#include "hud_taunt_earned.h"

#include "iclientmode.h"
#include "hudelement.h"
#include <vgui_controls/label.h>
#include <vgui_controls/imagepanel.h>
#include <vgui_controls/animationcontroller.h>
#include <vgui/ivgui.h>
#include <vgui/isurface.h>
#include "radialmenu_taunt.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


DECLARE_HUDELEMENT( CHUDTauntEarned );

CHUDTauntEarned::CHUDTauntEarned( const char *pElementName )
			: CHudElement( pElementName ), BaseClass( NULL, "TauntEarned" )
{
	SetParent( GetClientMode()->GetViewport() );
	SetHiddenBits( HIDEHUD_PLAYERDEAD );

	m_pGestureLabel = new vgui::Label( this, "GestureLabel", "" );
	m_pGestureImage = new vgui::ImagePanel( this, "GestureImage" );
}

void CHUDTauntEarned::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "resource/ui/hud_taunt_earned.res" );
}

void CHUDTauntEarned::PerformLayout( void )
{
	BaseClass::PerformLayout();

	SetAlpha( 0 );
	SetVisible( false );
}

void CHUDTauntEarned::OnTauntUnlocked( const TauntStatusData *pTaunt )
{
	// Cutting this feature for now! Never show it!
	return;

	if ( !pTaunt )
		return;

	m_pGestureImage->SetImage( pTaunt->szIcon );

	CLocalPlayerFilter filter;
	C_BaseEntity::EmitSound( filter, -1 /*SOUND_FROM_LOCAL_PLAYER*/, "Weapon_Portalgun.powerup" );

	m_bActive = true;
	
	// Start at the top of the screen
	SetPos( ScreenWidth() / 2 - GetWide() / 2, 0 - GetTall() );
	SetAlpha( 255 );

	// Slide down, then fade out
	vgui::GetAnimationController()->RunAnimationCommand( this, "ypos", ScreenHeight() - GetTall() * 2, 0.0, 1.0f, vgui::AnimationController::INTERPOLATOR_DEACCEL );
	vgui::GetAnimationController()->RunAnimationCommand( this, "alpha", 0, 8.0, 0.5f, vgui::AnimationController::INTERPOLATOR_DEACCEL );

	SetVisible( true );
}

void CHUDTauntEarned::PaintBackground( void )
{
	// Cycle the green brightness
	m_rgbaCurrent = Color( 8, 128.0f + ( sinf( gpGlobals->curtime * 4.0f ) + 1.0f ) * 0.25f * 127.0f, 16, 255 );

	m_pGestureImage->SetDrawColor( m_rgbaCurrent );
	m_pGestureLabel->SetFgColor( m_rgbaCurrent );

	// Fancy vegas lights border
	vgui::surface()->DrawSetColor( m_rgbaCurrent );

	const int nSpacing = GetWide() * GetTall() * 0.0006f;
	const int nSize = 3;
	const int nYBottom = GetTall() - nSize - nSize;
	const int nXRight = GetWide() - nSize - nSize;

	int nX = nSize;
	int nOffset = static_cast< int >( gpGlobals->curtime * 45.0f ) % nSpacing;

	while ( nX < GetWide() + nSpacing )
	{
		int nXStart = nX + nOffset;
		if ( nXStart < nXRight )
		{
			vgui::surface()->DrawFilledRect( nXStart, nSize, nXStart + nSize, nSize + nSize );
		}

		nXStart = nX + ( nSpacing - nOffset );
		if ( nXStart < nXRight )
		{
			vgui::surface()->DrawFilledRect( nXStart, nYBottom, nXStart + nSize, nYBottom + nSize );
		}

		nX += nSpacing;
	}

	int nY = nSize;

	while ( nY < GetTall() + nSpacing )
	{
		int nYStart = nY + ( nSpacing - nOffset );
		if ( nYStart < nYBottom )
		{
			vgui::surface()->DrawFilledRect( nSize, nYStart, nSize + nSize, nYStart + nSize );
		}

		nYStart = nY + nOffset;
		if ( nYStart < nYBottom )
		{
			vgui::surface()->DrawFilledRect( nXRight, nYStart, nXRight + nSize, nYStart + nSize );
		}

		nY += nSpacing;
	}

	if ( GetAlpha() <= 0 )
	{
		SetVisible( false );
	}
}

void CHUDTauntEarned::Paint( void )
{
	BaseClass::Paint();
}
