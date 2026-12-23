//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#include "DOTABasePanel.h"
#include "DOTAMatchmakingDialog.h"

#include "EngineInterface.h"
#include "steam/steam_api.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CDOTABasePanel	*g_pDOTABasePanel = NULL;

//-----------------------------------------------------------------------------
// Purpose: singleton accessor
//-----------------------------------------------------------------------------
CBasePanel *BasePanel()
{
	return g_pDOTABasePanel;
}

//-----------------------------------------------------------------------------
// Purpose: singleton accessor (constructs)
//-----------------------------------------------------------------------------
CBasePanel *BasePanelSingleton()
{
	if ( !g_pDOTABasePanel )
	{
		g_pDOTABasePanel = new CDOTABasePanel();
	}
	return g_pDOTABasePanel;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CDOTABasePanel::CDOTABasePanel()
: BaseClass( "DOTABasePanel" )
{
}

//-----------------------------------------------------------------------------
CDOTABasePanel::~CDOTABasePanel()
{
}

//-----------------------------------------------------------------------------
void CDOTABasePanel::OnLevelLoadingFinished()
{
	BaseClass::OnLevelLoadingFinished();
}

//-----------------------------------------------------------------------------
void CDOTABasePanel::OnOpenDOTAMatchmakingDialog()
{
	if( IsPC() && (steamapicontext->SteamMatchmaking() == NULL) )
	{
		Warning( "Steam must be running or matchmaking will crash\n" );
		return;
	}

	if (!m_hDOTAMatchmakingDialog.Get())
	{
		m_hDOTAMatchmakingDialog = new CDOTAMatchmakingDialog( this );
		int x, y, wide, tall;
		GetBounds( x, y, wide, tall );
		m_hDOTAMatchmakingDialog->SetBounds( x, y, wide, tall );
	}

	m_hDOTAMatchmakingDialog->SetVisible( true );

	m_hDOTAMatchmakingDialog->Activate();
}

//-----------------------------------------------------------------------------
void CDOTABasePanel::RunFrame()
{
	BaseClass::RunFrame();
}

//-----------------------------------------------------------------------------
void CDOTABasePanel::OnGameUIActivated()
{
	BaseClass::OnGameUIActivated();
}

//-----------------------------------------------------------------------------
void CDOTABasePanel::RunMenuCommand(const char *command)
{
	if ( !Q_stricmp( command, "OpenDOTAMatchmakingDialog" ) )
	{
		OnOpenDOTAMatchmakingDialog();
	}
	else
	{
		BaseClass::RunMenuCommand( command );
	}
}

//-----------------------------------------------------------------------------
void CDOTABasePanel::CloseBaseDialogs( void )
{
	if( m_hDOTAMatchmakingDialog.Get() )
		m_hDOTAMatchmakingDialog->Close();

	BaseClass::CloseBaseDialogs();
}

