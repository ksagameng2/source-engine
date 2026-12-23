//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#include "Portal2BasePanel.h"
#include "Portal2MatchmakingDialog.h"

#include "EngineInterface.h"
#include "steam/steam_api.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CPortal2BasePanel	*g_pPortal2BasePanel = NULL;

//-----------------------------------------------------------------------------
// Purpose: singleton accessor
//-----------------------------------------------------------------------------
CBasePanel *BasePanel()
{
	return g_pPortal2BasePanel;
}

//-----------------------------------------------------------------------------
// Purpose: singleton accessor (constructs)
//-----------------------------------------------------------------------------
CBasePanel *BasePanelSingleton()
{
	if ( !g_pPortal2BasePanel )
	{
		g_pPortal2BasePanel = new CPortal2BasePanel();
	}
	return g_pPortal2BasePanel;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CPortal2BasePanel::CPortal2BasePanel()
: BaseClass( "Portal2BasePanel" )
{
}

//-----------------------------------------------------------------------------
CPortal2BasePanel::~CPortal2BasePanel()
{
}

//-----------------------------------------------------------------------------
void CPortal2BasePanel::OnLevelLoadingStarted( const char *levelName, bool bShowProgressDialog )
{
	BaseClass::OnLevelLoadingStarted( levelName, bShowProgressDialog );
}

//-----------------------------------------------------------------------------
void CPortal2BasePanel::OnLevelLoadingFinished()
{
	BaseClass::OnLevelLoadingFinished();
}

//-----------------------------------------------------------------------------
void CPortal2BasePanel::OnOpenPortal2MatchmakingDialog()
{
	if( IsPC() && (steamapicontext->SteamMatchmaking() == NULL) )
	{
		Warning( "Steam must be running or matchmaking will crash\n" );
		return;
	}

	if (!m_hPortal2MatchmakingDialog.Get())
	{
		m_hPortal2MatchmakingDialog = new CPortal2MatchmakingDialog( this );
		int x, y, wide, tall;
		GetBounds( x, y, wide, tall );
		m_hPortal2MatchmakingDialog->SetBounds( x, y, wide, tall );
	}

	m_hPortal2MatchmakingDialog->SetVisible( true );

	m_hPortal2MatchmakingDialog->Activate();
}

//-----------------------------------------------------------------------------
void CPortal2BasePanel::RunFrame()
{
	BaseClass::RunFrame();
}

//-----------------------------------------------------------------------------
void CPortal2BasePanel::OnGameUIActivated()
{
	BaseClass::OnGameUIActivated();
}

//-----------------------------------------------------------------------------
void CPortal2BasePanel::RunMenuCommand(const char *command)
{
	if ( !Q_stricmp( command, "OpenPortal2MatchmakingDialog" ) )
	{
		OnOpenPortal2MatchmakingDialog();
	}
	else
	{
		BaseClass::RunMenuCommand( command );
	}
}

//-----------------------------------------------------------------------------
void CPortal2BasePanel::CloseBaseDialogs( void )
{
	if( m_hPortal2MatchmakingDialog.Get() )
		m_hPortal2MatchmakingDialog->Close();

	BaseClass::CloseBaseDialogs();
}

