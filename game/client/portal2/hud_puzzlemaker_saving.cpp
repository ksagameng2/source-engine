//========= Copyright � 1996-2009, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//

#include "cbase.h"

#if defined( PORTAL2_PUZZLEMAKER )

#include "hudelement.h"
#include "iclientmode.h"
#include <vgui_controls/editablepanel.h>

#include <vgui_controls/imagepanel.h>

#include "portal2/gameui/portal2/basemodui.h"
#include "portal2/gameui/portal2/vgenericconfirmation.h"
#include "puzzlemaker/puzzlemaker.h"
#include "portal2/gameui/portal2/vpuzzlemakersavedialog.h"
#include "portal2/gameui/portal2/vpuzzlemakercompiledialog.h"
#include "portal2/gameui/portal2/vpuzzlemakerpublishprogress.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
class CHUDPuzzleMakerSaving : public CHudElement, public EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHUDPuzzleMakerSaving, EditablePanel );
public:
	CHUDPuzzleMakerSaving( const char *pElementName );

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual bool ShouldDraw( void );

	void DisplaySaveDialog();
	void DisplayCompileDialog();
	void DisplayPublishDialog();
	void DisplayCompileDialogForPublish();

protected:
	virtual void OnThink();

private:
	bool CheckValidPuzzle() const;
	void DisplayBuildErrorWarningDialog() const;
	void DisplayOverLimitWarningDialog() const;

	ImagePanel *m_pSpinner;
};


DECLARE_HUDELEMENT_FLAGS( CHUDPuzzleMakerSaving, HUDELEMENT_SS_FULLSCREEN_ONLY );


//-----------------------------------------------------------------------------
CHUDPuzzleMakerSaving::CHUDPuzzleMakerSaving( const char *pElementName )
					 : CHudElement( pElementName ),
					   BaseClass( NULL, "PuzzleMakerSaving" )
{
	SetParent( GetFullscreenClientMode()->GetViewport() );
	SetHiddenBits( HIDEHUD_PLAYERDEAD );
	SetScheme("basemodui_scheme");

	m_pSpinner = new ImagePanel( this, "SavingSpinner" );
}


//-----------------------------------------------------------------------------
bool CHUDPuzzleMakerSaving::ShouldDraw( void )
{
	bool bShouldDraw = g_pPuzzleMaker->IsSaving();//g_pPuzzleMaker->GetActive() /*&& !g_pPuzzleMaker->IsVisible()*/ && g_pPuzzleMaker->HasUncompiledChanges();
	return bShouldDraw ? CHudElement::ShouldDraw() : false;
}


//-----------------------------------------------------------------------------
void CHUDPuzzleMakerSaving::ApplySchemeSettings( IScheme *pScheme )
{
	LoadControlSettings( "resource/ui/hud_puzzlemaker_saving.res" );

	BaseClass::ApplySchemeSettings( pScheme );
}


void CHUDPuzzleMakerSaving::OnThink()
{
	BaseClass::OnThink();

	//Update spinner
	int nAnimFrame = ( uint64 )( Plat_FloatTime() * 10 );
	m_pSpinner->SetFrame( nAnimFrame );
}


void CHUDPuzzleMakerSaving::DisplaySaveDialog()
{
	engine->ExecuteClientCmd("gameui_activate");
	BaseModUI::CBaseModFrame *pInGameMenu = BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_INGAMEMAINMENU, NULL, true );
	GameUI().PreventEngineHideGameUI();

	BaseModUI::CPuzzleMakerSaveDialog *pSaveDialog =
		static_cast<BaseModUI::CPuzzleMakerSaveDialog*>( BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_PUZZLEMAKERSAVEDIALOG, pInGameMenu, true ) );
	if ( pSaveDialog )
	{
		pSaveDialog->SetReason( BaseModUI::PUZZLEMAKER_SAVE_SHORTCUT );
	}
}

void DismissWarningDialogCallback( void )
{
	GameUI().AllowEngineHideGameUI();
	GameUI().HideGameUI();
}


bool CHUDPuzzleMakerSaving::CheckValidPuzzle() const
{
	if ( g_pPuzzleMaker->HasErrors() )
	{
		DisplayBuildErrorWarningDialog();
		return false;
	}
	else if ( g_pPuzzleMaker->IsOverLimits() )
	{
		DisplayOverLimitWarningDialog();
		return false;
	}

	return true;
}


void CHUDPuzzleMakerSaving::DisplayBuildErrorWarningDialog() const
{
	BaseModUI::GenericConfirmation *pConfirmation = static_cast< BaseModUI::GenericConfirmation * >( BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_GENERICCONFIRMATION, NULL, true ) );
	BaseModUI::GenericConfirmation::Data_t data;
	data.pWindowTitle = "#PORTAL2_PuzzleMaker_CompileFailedTitle";
	data.pMessageText = "#PORTAL2_PuzzleMaker_CompileFailed_HasErrors";
	data.bOkButtonEnabled = true;
	data.bCancelButtonEnabled = false;
	data.pfnOkCallback = &DismissWarningDialogCallback;
	data.pOkButtonText = "#L4D360UI_Ok";

	pConfirmation->SetUsageData( data );
}


void CHUDPuzzleMakerSaving::DisplayOverLimitWarningDialog() const
{
	BaseModUI::GenericConfirmation *pConfirmation = static_cast< BaseModUI::GenericConfirmation * >( BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_GENERICCONFIRMATION, NULL, true ) );
	BaseModUI::GenericConfirmation::Data_t data;
	data.pWindowTitle = "#PORTAL2_PuzzleMaker_CompileFailedTitle";
	data.pMessageText = "#PORTAL2_PuzzleMaker_CompileFailed_OverLimits";
	data.bOkButtonEnabled = true;
	data.bCancelButtonEnabled = false;
	data.pfnOkCallback = &DismissWarningDialogCallback;
	data.pOkButtonText = "#L4D360UI_Ok";

	pConfirmation->SetUsageData( data );
}


void CHUDPuzzleMakerSaving::DisplayCompileDialog()
{
	engine->ExecuteClientCmd("gameui_activate");
	GameUI().PreventEngineHideGameUI();

	// If the map has errors, don't kick off a compile until they're fixed
	if ( !CheckValidPuzzle() )
	{
		return;
	}

	engine->ExecuteClientCmd("gameui_activate");
	BaseModUI::CBaseModFrame *pInGameMenu = BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_INGAMEMAINMENU, NULL, true );

	BaseModUI::CPuzzleMakerCompileDialog *pCompileDialog =
		static_cast<BaseModUI::CPuzzleMakerCompileDialog*>( BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_PUZZLEMAKERCOMPILEDIALOG, pInGameMenu, true ) );
	if ( pCompileDialog )
	{
		pCompileDialog->SetFromShortcut( true );
		g_pPuzzleMaker->CompilePuzzle();
	}
}

void CHUDPuzzleMakerSaving::DisplayCompileDialogForPublish()
{
	engine->ExecuteClientCmd("gameui_activate");
	GameUI().PreventEngineHideGameUI();

	// If the map has errors, don't kick off a compile until they're fixed
	if ( !CheckValidPuzzle() )
	{
		return;
	}

	BaseModUI::CBaseModFrame *pInGameMenu = BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_INGAMEMAINMENU, NULL, true );

	BaseModUI::CPuzzleMakerCompileDialog *pCompileDialog =
		static_cast<BaseModUI::CPuzzleMakerCompileDialog*>( BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_PUZZLEMAKERCOMPILEDIALOG, pInGameMenu, true ) );
	if ( pCompileDialog )
	{
		pCompileDialog->SetFromShortcut( true );
		g_pPuzzleMaker->PublishPuzzle_Dev();
	}
}

void CHUDPuzzleMakerSaving::DisplayPublishDialog()
{
	engine->ExecuteClientCmd("gameui_activate");
	BaseModUI::CBaseModFrame *pInGameMenu = BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_INGAMEMAINMENU, NULL, true );
	GameUI().PreventEngineHideGameUI();

	BaseModUI::CPuzzleMakerSaveDialog *pSaveDialog =
		static_cast<BaseModUI::CPuzzleMakerSaveDialog*>( BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_PUZZLEMAKERSAVEDIALOG, pInGameMenu, true ) );
	if ( pSaveDialog )
	{
		pSaveDialog->SetReason( BaseModUI::PUZZLEMAKER_SAVE_PUBLISHFROMPAUSE );
	}
}

void cc_puzzlemaker_save_chamber( const CCommand &args )
{
	// It's a fullscreen hud element, so we don't need to activate it for other slots
	if ( GET_ACTIVE_SPLITSCREEN_SLOT() != 0 )
		return;

	CHUDPuzzleMakerSaving *pPuzzleMakerSaving = GET_HUDELEMENT( CHUDPuzzleMakerSaving );
	if ( pPuzzleMakerSaving )
	{
		pPuzzleMakerSaving->DisplaySaveDialog();
	}
}
static ConCommand puzzlemaker_save_chamber( "puzzlemaker_save_chamber", cc_puzzlemaker_save_chamber );


void cc_puzzlemaker_compile_and_preview( const CCommand &args )
{
	// It's a fullscreen hud element, so we don't need to activate it for other slots
	if ( GET_ACTIVE_SPLITSCREEN_SLOT() != 0 )
		return;

	CHUDPuzzleMakerSaving *pPuzzleMakerSaving = GET_HUDELEMENT( CHUDPuzzleMakerSaving );
	if ( pPuzzleMakerSaving )
	{
		pPuzzleMakerSaving->DisplayCompileDialog();
	}
	//OpenPortalHUDLeaderboard( nLevelState );
}
static ConCommand puzzlemaker_compile_and_preview( "puzzlemaker_compile_and_preview", cc_puzzlemaker_compile_and_preview );


void cc_puzzlemaker_compile_and_publish( const CCommand &args )
{
	// It's a fullscreen hud element, so we don't need to activate it for other slots
	if ( GET_ACTIVE_SPLITSCREEN_SLOT() != 0 )
		return;

	CHUDPuzzleMakerSaving *pPuzzleMakerSaving = GET_HUDELEMENT( CHUDPuzzleMakerSaving );
	if ( pPuzzleMakerSaving )
	{
		pPuzzleMakerSaving->DisplayCompileDialogForPublish();
	}

}
static ConCommand puzzlemaker_compile_and_publish( "puzzlemaker_compile_and_publish", cc_puzzlemaker_compile_and_publish );


void CloseUI()
{
	GameUI().AllowEngineHideGameUI();
	engine->ExecuteClientCmd("gameui_hide");
	BaseModUI::CBaseModPanel::GetSingleton().CloseAllWindows();
}

void cc_puzzlemaker_show_overlay_webpage( const CCommand &args )
{
	if ( steamapicontext && steamapicontext->SteamFriends() )
	{
		if( steamapicontext->SteamUtils() && steamapicontext->SteamUtils()->IsOverlayEnabled() )
		{
			if ( !V_stricmp( args.ArgS(), "hints" ) )
			{
				steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "http://www.thinkwithportals.com/puzzlemaker/hints.php" );
			}
			else if ( !V_stricmp( args.ArgS(), "keys" ) )
			{
				steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "http://www.thinkwithportals.com/puzzlemaker/editorkeys.php" );
			}
			else if ( !V_stricmp( args.ArgS(), "wiki" ) )
			{
				steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "http://www.thinkwithportals.com/puzzlemaker/wiki.php" );
			}
			else if ( !V_stricmp( args.ArgS(), "home" ) )
			{
				steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "http://www.thinkwithportals.com/puzzlemaker/home.php" );
			}
		}
		else
		{
			engine->ExecuteClientCmd("gameui_activate");
			GameUI().PreventEngineHideGameUI();

			BaseModUI::GenericConfirmation* pConfirmation =
			static_cast<BaseModUI::GenericConfirmation*>( BaseModUI::CBaseModPanel::GetSingleton().OpenWindow( BaseModUI::WT_GENERICCONFIRMATION, NULL, true ) );

			BaseModUI::GenericConfirmation::Data_t data;
			data.pWindowTitle = "#L4D360UI_SteamOverlay_Title";
			data.pMessageText = "#L4D360UI_SteamOverlay_Text";

			data.pCancelButtonText = "#L4D360UI_Ok";
			data.bCancelButtonEnabled = true;
			data.pfnCancelCallback = CloseUI;

			pConfirmation->SetUsageData( data );
		}
	}
}
static ConCommand puzzlemaker_show_overlay_web_page( "puzzlemaker_show_overlay_web_page", cc_puzzlemaker_show_overlay_webpage );

#endif //PORTAL2_PUZZLEMAKER
