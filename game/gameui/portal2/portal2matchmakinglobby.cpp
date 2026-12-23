//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Display a list of achievements for the current game
//
//=============================================================================//

#include "portal2matchmakinglobby.h"
#include "portal2matchmakingdialog.h"
#include "vgui_controls/Button.h"
#include "vgui/ILocalize.h"
#include "ixboxsystem.h"
#include "iachievementmgr.h"
#include "engineinterface.h"
#include "GameUI_Interface.h"
#include "MouseMessageForwardingPanel.h"
#include "FileSystem.h"
#include "vgui_controls\ImagePanel.h"
#include "vgui_controls\ComboBox.h"
#include "BasePanel.h"
#include "fmtstr.h"
#include "materialsystem/materialsystem_config.h"
#include "vgui_controls/scrollbar.h"
#include <ctype.h>
using namespace vgui;

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

KeyValues *g_pPreloadedMatchmakingLobbyPlayerLayout = NULL;



static void UpdateModeSettings( KeyValues *pModeSettings )
{
	IMatchSession *pSession = g_pMatchFramework->GetMatchSession();
	if( !(pSession && pSession->GetSessionSettings()) )
		return;

	//Msg( "Pre-Delete\n" );
	//g_pMatchFramework->GetMatchSession()->GetSessionSettings()->Dump();

	//delete the old mode settings
	{
		KeyValues *pOldModeSettings = pSession->GetSessionSettings()->FindKey( "game" );
		if( pOldModeSettings )
		{
			KeyValues *pSettings = new KeyValues( "settings" );
			KeyValues::AutoDelete autodelete( pSettings );

			KeyValues *pAction = new KeyValues( "delete" );
			pSettings->AddSubKey( pAction );
			pAction->AddSubKey( pOldModeSettings->MakeCopy() );

			pSession->UpdateSessionSettings( pSettings );
		}
	}


	//Msg( "Pre-Update\n" );
	//g_pMatchFramework->GetMatchSession()->GetSessionSettings()->Dump();

	//update with the new settings
	if( pModeSettings )
	{		
		KeyValues *pSettings = new KeyValues( "settings" );
		KeyValues::AutoDelete autodelete( pSettings );

		KeyValues *pAction = new KeyValues( "update" );
		pSettings->AddSubKey( pAction );

		pAction->AddSubKey( pModeSettings->MakeCopy() );
		pSession->UpdateSessionSettings( pSettings );
	}

	//Msg( "Post-Update\n" );
	//g_pMatchFramework->GetMatchSession()->GetSessionSettings()->Dump();
}


//-----------------------------------------------------------------------------
// Purpose: creates child panels, passes down name to pick up any settings from res files.
//-----------------------------------------------------------------------------
CPortal2MatchmakingLobby::CPortal2MatchmakingLobby(vgui::Panel *parent) : BaseClass(parent, "Portal2MatchmakingLobby")
{
	SetDeleteSelfOnClose(true);
	SetSizeable( false );
	m_bIsMatchHost = true;
	m_bUpdateMaxPlayers = true;
	m_bUpdateModeSettings = true;
	m_bReceivedSessionReady = false;
	m_bInGame = false;

	m_pPlayerList = new vgui::PanelListPanel( this, "listpanel_players" );
	m_pPlayerList->SetFirstColumnWidth( 0 );

	m_pListBG = new vgui::ImagePanel( this, "listpanel_background" );

	m_pModeSelectorCombo = new ComboBox(this, "mode_selector_combo", 10, false );
	m_pMaxPlayersCombo = new ComboBox( this, "maxplayers_combo", 5, false );

	g_pMatchFramework->GetEventsSubscription()->Subscribe( this );

	UpdatePlayerList();

	KeyValues *pKVFile = new KeyValues( "MatchModes" );
	KeyValues::AutoDelete pKVDelete( pKVFile );
	if( pKVFile->LoadFromFile( g_pFullFileSystem, "matchmodes.txt", "MOD" ) )
	{
		KeyValues *pKV = pKVFile->GetFirstTrueSubKey();
		if( pKV != NULL )
		{
			int iStartingMaxPlayers = pKV->GetInt( "maxplayers" );
			if( iStartingMaxPlayers == 0 )
				iStartingMaxPlayers = 32;

			m_iCurrentModeMaxPlayers = iStartingMaxPlayers;

			for( ; pKV != NULL; pKV = pKV->GetNextTrueSubKey() )
			{
				m_pModeSelectorCombo->AddItem( pKV->GetName(), pKV );
			}
		}
	}
	else
	{
		m_iCurrentModeMaxPlayers = 32;
		m_pModeSelectorCombo->AddItem( L"No Modes Found", NULL );
	}

	m_pModeSelectorCombo->ActivateItemByRow( 0 );

	{
		m_pMaxPlayersCombo->AddItem( "Max", NULL );

		for( int i = 1; i <= m_iCurrentModeMaxPlayers; ++i )
		{
			char szText[32];
			Q_snprintf( szText, sizeof( szText ), "%d", i );
			m_pMaxPlayersCombo->AddItem( szText, NULL );
		}
	}

	m_pMaxPlayersCombo->ActivateItemByRow( 0 );
}

CPortal2MatchmakingLobby::~CPortal2MatchmakingLobby()
{
	if( g_pMatchFramework && g_pMatchFramework->GetMatchSession() && 
		g_pMatchFramework->GetMatchSession()->GetSessionSettings() &&
		(Q_stricmp( g_pMatchFramework->GetMatchSession()->GetSessionSettings()->GetString( "game/state" ), "game" ) != 0) )
	{
		g_pMatchFramework->CloseSession();
	}

	if( g_pMatchFramework && g_pMatchFramework->GetEventsSubscription() )
		g_pMatchFramework->GetEventsSubscription()->Unsubscribe( this );

	m_pPlayerList->DeleteAllItems();
	delete m_pPlayerList;
}


void CPortal2MatchmakingLobby::PerformLayout( void )
{
	BaseClass::PerformLayout();

	m_pPlayerList->InvalidateLayout( true, true );

	int iStartItem = m_pPlayerList->FirstItem();
	if( iStartItem != m_pPlayerList->InvalidItemID() )
	{
		m_pPlayerList->SetSelectedPanel( m_pPlayerList->GetItemPanel( iStartItem ) );
		for( int i = iStartItem; i != m_pPlayerList->InvalidItemID(); i = m_pPlayerList->NextItem( i ) )
		{
			m_pPlayerList->GetItemPanel( i )->InvalidateLayout( true, true );
		}
	}

	vgui::Panel *pLaunch = FindChildByName( "Launch" );
	if( pLaunch )
		pLaunch->SetEnabled( m_bIsMatchHost );

	vgui::Panel *pModes = FindChildByName( "mode_selector_combo" );
	if( pModes )
		pModes->SetEnabled( m_bIsMatchHost );

	vgui::Panel *pMaxPlayers = FindChildByName( "maxplayers_combo" );
	if( pMaxPlayers )
		pMaxPlayers->SetEnabled( m_bIsMatchHost );

	m_pPlayerList->InvalidateLayout( true, true );
}

void CPortal2MatchmakingLobby::UpdatePlayerList( void )
{
	m_pPlayerList->DeleteAllItems();

	int iPlayerIndex = 0;
	if( g_pMatchFramework->GetMatchSession() )
	{
		KeyValues *pSettings = g_pMatchFramework->GetMatchSession()->GetSessionSettings();

		if( pSettings )
		{
			XUID iHostXUID = pSettings->GetUint64( "members/machine0/player0/xuid" );
			XUID iLocalPlayer0XUID = g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( 0 )->GetXUID();
			SetIsMatchHost( iHostXUID == iLocalPlayer0XUID );
			
			for( int iMachineCounter = 0; iMachineCounter != 64; ++iMachineCounter )
			{
				char szKey[128];
				Q_snprintf( szKey, sizeof( szKey ), "members/machine%d", iMachineCounter );
				
				KeyValues *pMachineKey = pSettings->FindKey( szKey );
				if( !pMachineKey )
					break;
					
				for( int iPlayerCounter = 0; iPlayerCounter != 64; ++iPlayerCounter )
				{
					Q_snprintf( szKey, sizeof( szKey ), "player%d", iPlayerCounter );
					KeyValues *pPlayerKey = pMachineKey->FindKey( szKey );
					if( !pPlayerKey )
						break;

					const char *szPlayerName = pPlayerKey->GetString( "name", "Error: Name Not Retrieved" );


					CPortal2MatchmakingLobbyPlayer *pPlayerItem = new CPortal2MatchmakingLobbyPlayer( m_pPlayerList, "Portal2MatchmakingLobbyPlayer", iPlayerIndex );
					pPlayerItem->SetPlayerName( szPlayerName );
					++iPlayerIndex;
					m_pPlayerList->AddItem( NULL, pPlayerItem );

					pPlayerItem->InvalidateLayout( true, true );
				}
			}
		}
	}
	m_pPlayerList->InvalidateLayout( true, true );
}

void CPortal2MatchmakingLobby::OnEvent( KeyValues *pEvent )
{
	char const *szEvent = pEvent->GetName();

	if ( !Q_stricmp( "OnMatchSessionUpdate", szEvent ) )
	{
		if ( KeyValues *kvUpdate = pEvent->FindKey( "update" ) )
		{
			if( !Q_stricmp( kvUpdate->GetString( "system/lock" ), "starting" ) )
			{
				GameUI().OnLevelLoadingStarted( NULL, true );
				GameUI().SetShowProgressText( true );
				GameUI().UpdateProgressBar( 0.0f, "Starting game..." );
				((CPortal2MatchmakingDialog *)GetParent())->SetVisible( false );
				SetVisible( false );
			}

			if( !Q_stricmp( kvUpdate->GetString( "game/state" ), "game" ) )
			{
				m_bInGame = true;
				((CPortal2MatchmakingDialog *)GetParent())->SetVisible( false );
				SetVisible( false );
			}
		}

		if ( !Q_stricmp( pEvent->GetString( "state" ), "ready" ) )
		{
			m_bReceivedSessionReady = true;
		}
	}

	IMatchSession *pSession = g_pMatchFramework->GetMatchSession();
	if( pSession && pSession->GetSessionSettings() )
	{
		bool bInGame = ( !Q_stricmp( pSession->GetSessionSettings()->GetString( "game/state" ), "game" ) );

		if( bInGame != m_bInGame )
		{
			m_bInGame = bInGame;
			SetVisible( !bInGame );
		}
	}

	UpdatePlayerList();
	
}


//----------------------------------------------------------
// New group was selected in the dropdown, recalc what achievements to show
//----------------------------------------------------------
void CPortal2MatchmakingLobby::OnTextChanged(KeyValues *data)
{
	Panel *pPanel = (Panel *)data->GetPtr( "panel", NULL );

	// first check which control had its text changed!
	if ( pPanel == m_pModeSelectorCombo )
	{
		KeyValues *pData = m_pModeSelectorCombo->GetActiveItemUserData();

		if ( pData )
		{
			int iMaxPlayers = pData->GetInt( "maxplayers" );

			if( iMaxPlayers == 0 )
				iMaxPlayers = 32;

			if( m_iCurrentModeMaxPlayers != iMaxPlayers )
			{
				m_iCurrentModeMaxPlayers = iMaxPlayers;

				int iCurrentSelection = m_pMaxPlayersCombo->GetActiveItem();
				m_pMaxPlayersCombo->DeleteAllItems();

				m_pMaxPlayersCombo->AddItem( "Max", NULL );
				for( int i = 1; i <= m_iCurrentModeMaxPlayers; ++i )
				{
					char szText[32];
					Q_snprintf( szText, sizeof( szText ), "%d", i );
					m_pMaxPlayersCombo->AddItem( szText, NULL );
				}

				if( iCurrentSelection > m_iCurrentModeMaxPlayers )
				{
					iCurrentSelection = m_iCurrentModeMaxPlayers;
					m_bUpdateMaxPlayers = true;
				}
				else if( iCurrentSelection == 0 )
				{
					m_bUpdateMaxPlayers = true;
				}

				m_pMaxPlayersCombo->ActivateItemByRow( iCurrentSelection );
			}

			m_bUpdateModeSettings = true;
		}
	}

	if ( pPanel == m_pMaxPlayersCombo )
	{
		m_bUpdateMaxPlayers = true;
	}
}

void CPortal2MatchmakingLobby::OnThink()
{
	BaseClass::OnThink();

	if( !m_bReceivedSessionReady || !m_bIsMatchHost )
		return;

	IMatchSession *pSession = g_pMatchFramework->GetMatchSession();
	if( (pSession == NULL) || (pSession->GetSessionSettings() == NULL) )
		return;

	//update max players
	if( m_bUpdateMaxPlayers )
	{
		m_bUpdateMaxPlayers = false;
		int iMaxPlayers = m_pMaxPlayersCombo->GetActiveItem();
		if( iMaxPlayers == 0 )
		{
			iMaxPlayers = m_iCurrentModeMaxPlayers;
		}

		{
			KeyValues *pUpdate = new KeyValues( "update" );
			pUpdate->SetInt( "members/numSlots", iMaxPlayers );

			KeyValues *pSettings = new KeyValues( "settings" );
			pSettings->AddSubKey( pUpdate );
			KeyValues::AutoDelete autodelete( pSettings );

			g_pMatchFramework->GetMatchSession()->UpdateSessionSettings( pSettings );
		}
	}

	//update mode settings
	if( m_bUpdateModeSettings )
	{
		m_bUpdateModeSettings = false;
		KeyValues *pData = m_pModeSelectorCombo->GetActiveItemUserData();
		if( pData )
		{
			UpdateModeSettings( pData->FindKey( "game" ) );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Loads settings from portal2matchmakingdialog.res in hl2/resource/ui/
//-----------------------------------------------------------------------------
void CPortal2MatchmakingLobby::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	LoadControlSettings("resource/ui/portal2matchmakinglobby.res");

	m_pPlayerList->InvalidateLayout();
}

void CPortal2MatchmakingLobby::OnCommand( const char *command )
{
	if( !Q_stricmp( command, "LaunchGame" ) )
	{
		g_pMatchFramework->GetMatchSession()->Command( KeyValues::AutoDeleteInline( new KeyValues( "Start" ) ) );
		GameUI().OnLevelLoadingStarted( NULL, true );
		GameUI().SetShowProgressText( true );
		GameUI().UpdateProgressBar( 0.0f, "Starting game..." );
		return;
	}

	BaseClass::OnCommand( command );
}

void CPortal2MatchmakingLobby::SetIsMatchHost( bool bIsHost )
{
	if( bIsHost != m_bIsMatchHost )
	{
		m_bIsMatchHost = bIsHost;

		vgui::Panel *pLaunch = FindChildByName( "Launch" );
		if( pLaunch )
			pLaunch->SetEnabled( m_bIsMatchHost );

		vgui::Panel *pModes = FindChildByName( "mode_selector_combo" );
		if( pModes )
			pModes->SetEnabled( m_bIsMatchHost );

		vgui::Panel *pMaxPlayers = FindChildByName( "maxplayers_combo" );
		if( pMaxPlayers )
			pMaxPlayers->SetEnabled( m_bIsMatchHost );

		if( m_bIsMatchHost )
		{
			m_bUpdateMaxPlayers = true;
			m_bUpdateModeSettings = true;
		}
		else
		{
			m_bReceivedSessionReady = false;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: creates child panels, passes down name to pick up any settings from res files.
//-----------------------------------------------------------------------------
CPortal2MatchmakingLobbyPlayer::CPortal2MatchmakingLobbyPlayer( vgui::PanelListPanel *parent, const char* name, int iListItemID ) : BaseClass( parent, name )
{
	m_iListItemID = iListItemID;
	m_pParent = parent;
	m_pSchemeSettings = NULL;

	m_pPlayerNameLabel = new vgui::Label( this, "PlayerName", "name" );
	m_pPlayerNameLabel->SetMouseInputEnabled( false );

	m_szPlayerName[0] = 0;

	CMouseMessageForwardingPanel *panel = new CMouseMessageForwardingPanel(this, NULL);
	panel->SetZPos(2);
}

CPortal2MatchmakingLobbyPlayer::~CPortal2MatchmakingLobbyPlayer()
{
	delete m_pPlayerNameLabel;
}

//-----------------------------------------------------------------------------
// Purpose: Updates displayed achievement data. In applyschemesettings, and when gameui activates.
//-----------------------------------------------------------------------------
void CPortal2MatchmakingLobbyPlayer::UpdatePlayerInfo( IScheme* pScheme )
{
	m_pPlayerNameLabel->SetText( m_szPlayerName );
	if ( m_pSchemeSettings )
	{
		SetBgColor( pScheme->GetColor( "AchievementsLightGrey", Color(255, 0, 0, 255) ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2MatchmakingLobbyPlayer::PreloadResourceFile( void )
{
	const char *controlResourceName = "resource/ui/portal2matchmakinglobbyplayer.res";

	g_pPreloadedMatchmakingLobbyPlayerLayout = new KeyValues(controlResourceName);
	g_pPreloadedMatchmakingLobbyPlayerLayout->LoadFromFile(g_pFullFileSystem, controlResourceName);
}

//-----------------------------------------------------------------------------
// Purpose: Loads settings from hl2/resource/ui/portal2matchmakingitem.res
//			Sets display info for this achievement item.
//-----------------------------------------------------------------------------
void CPortal2MatchmakingLobbyPlayer::ApplySchemeSettings( IScheme* pScheme )
{
	if ( !g_pPreloadedMatchmakingLobbyPlayerLayout )
	{
		PreloadResourceFile();
	}

	LoadControlSettings( "", NULL, g_pPreloadedMatchmakingLobbyPlayerLayout );

	m_pSchemeSettings = pScheme;

	BaseClass::ApplySchemeSettings( pScheme );

	// m_pSchemeSettings must be set for this.
	UpdatePlayerInfo( pScheme );
}

void CPortal2MatchmakingLobbyPlayer::SetPlayerName( const wchar_t *szName )
{
	Q_wcsncpy( m_szPlayerName, szName, sizeof( m_szPlayerName ) );
}

void CPortal2MatchmakingLobbyPlayer::SetPlayerName( const char *szName )
{
	size_t iLength = V_strlen( szName ) + 1;
	size_t iWideSize = iLength * sizeof( wchar_t );
	wchar_t *pBuf = (wchar_t *)stackalloc( iWideSize );

	g_pVGuiLocalize->ConvertANSIToUnicode( szName, pBuf, iWideSize );
	SetPlayerName( pBuf );
}

