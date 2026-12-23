//========= Copyright � 1996-2009, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//

#include "cbase.h"

#if defined( PORTAL2_PUZZLEMAKER )

#include "hudelement.h"
#include "iclientmode.h"
#include <vgui_controls/editablepanel.h>

#include <vgui_controls/label.h>
#include <vgui/ivgui.h>
#include <vgui/isurface.h>

#include "portal2/gameui/portal2/basemodui.h"
#include "puzzlemaker/puzzlemaker.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
class CHUDPuzzleMakerMapOutOfDate : public CHudElement, public EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHUDPuzzleMakerMapOutOfDate, EditablePanel );
public:
	CHUDPuzzleMakerMapOutOfDate( const char *pElementName );

	virtual bool ShouldDraw( void );

	virtual void ApplySchemeSettings( IScheme *pScheme );

private:

	Label *m_pTitle;
	Label *m_pDescription;
};


DECLARE_HUDELEMENT_FLAGS( CHUDPuzzleMakerMapOutOfDate, HUDELEMENT_SS_FULLSCREEN_ONLY );



//-----------------------------------------------------------------------------
CHUDPuzzleMakerMapOutOfDate::CHUDPuzzleMakerMapOutOfDate( const char *pElementName )
						   : CHudElement( pElementName ),
						     BaseClass( NULL, "PuzzleMakerMapOutOfDate" )
{
	SetParent( GetFullscreenClientMode()->GetViewport() );
	SetHiddenBits( HIDEHUD_PLAYERDEAD );
	SetScheme("basemodui_scheme");

	m_pTitle = new Label( this, "PuzzleMakerMapOutOfDateTitleLabel", "" );
	m_pDescription = new Label( this, "PuzzleMakerMapOutOfDateDescriptionLabel", "" );
}


//-----------------------------------------------------------------------------
bool CHUDPuzzleMakerMapOutOfDate::ShouldDraw( void )
{
	bool bShouldDraw = g_pPuzzleMaker->GetActive() && !g_pPuzzleMaker->IsVisible() && g_pPuzzleMaker->HasUncompiledChanges();
	return bShouldDraw ? CHudElement::ShouldDraw() : false;
}


//-----------------------------------------------------------------------------
void CHUDPuzzleMakerMapOutOfDate::ApplySchemeSettings( IScheme *pScheme )
{
	LoadControlSettings( "resource/ui/hud_puzzlemaker_map_out_of_date.res" );

	BaseClass::ApplySchemeSettings( pScheme );
}

#endif //PORTAL2_PUZZLEMAKER
