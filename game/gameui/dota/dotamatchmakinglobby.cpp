//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Display a list of achievements for the current game
//
//=============================================================================//

#include "dotamatchmakinglobby.h"
#include "dotamatchmakingdialog.h"

#include "lobbychat.h"
#include "matchmaking/mm_helpers.h"
#include "vgui/ISystem.h"

#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/ComboBox.h"
#include "FileSystem.h"
#include "GameUI_Interface.h"
#include "MouseMessageForwardingPanel.h"
#include "vgui/ILocalize.h"

/*

#include "vgui_controls/Button.h"
#include "ixboxsystem.h"
#include "iachievementmgr.h"
#include "engineinterface.h"
#include "BasePanel.h"
#include "fmtstr.h"
#include "materialsystem/materialsystem_config.h"
#include "vgui_controls/scrollbar.h"
#include <ctype.h>
*/

ConVar dota_chat_gold_cost( "dota_chat_gold_cost", "25", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar dota_chat_gold_prize( "dota_chat_gold_prize", "50", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );

using namespace vgui;

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

KeyValues *g_pDOTAPreloadedMatchmakingLobbyPlayerLayout = NULL;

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
CDOTAMatchmakingLobby::CDOTAMatchmakingLobby(vgui::Panel *parent) : BaseClass(parent, "DOTAMatchmakingLobby")
{
	SetDeleteSelfOnClose(true);
	SetSizeable( false );
	m_bIsMatchHost = true;
	m_bUpdateMaxPlayers = true;
	m_bUpdateModeSettings = true;
	m_bReceivedSessionReady = false;
	m_bInGame = false;

	m_pPlayerListGood = new vgui::PanelListPanel( this, "listpanel_players_good" );
	m_pPlayerListGood->SetFirstColumnWidth( 0 );

	m_pPlayerListBad = new vgui::PanelListPanel( this, "listpanel_players_bad" );
	m_pPlayerListBad->SetFirstColumnWidth( 0 );

	m_pListBG = new vgui::ImagePanel( this, "listpanel_background" );

	m_pModeSelectorCombo = new ComboBox(this, "mode_selector_combo", 10, false );
	m_pMaxPlayersCombo = new ComboBox( this, "maxplayers_combo", 5, false );

	g_pMatchFramework->GetEventsSubscription()->Subscribe( this );

	UpdatePlayerList( m_pPlayerListGood, "goodguys" );
	UpdatePlayerList( m_pPlayerListBad, "badguys" );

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

	//
	// Add chat history on PC, note the chat objects are autonomous
	// and will be deleted when the parent window is deleted.
	//
#ifndef _GAMECONSOLE
	new CGameLobbyChatInputLine( this, "ChatInputLine" );
	m_pChatHistory = new CGameLobbyChatHistory( this, "LobbyChatHistory" );
#endif

	m_pLastChatPlayerKey = NULL;
	m_iCountdown = -1;
	m_fCountdownLastTick = 0.0f;
}

CDOTAMatchmakingLobby::~CDOTAMatchmakingLobby()
{
	if( g_pMatchFramework && g_pMatchFramework->GetMatchSession() && 
		g_pMatchFramework->GetMatchSession()->GetSessionSettings() &&
		(Q_stricmp( g_pMatchFramework->GetMatchSession()->GetSessionSettings()->GetString( "game/state" ), "game" ) != 0) )
	{
		g_pMatchFramework->CloseSession();
	}

	if( g_pMatchFramework && g_pMatchFramework->GetEventsSubscription() )
		g_pMatchFramework->GetEventsSubscription()->Unsubscribe( this );

	m_pPlayerListGood->DeleteAllItems();
	delete m_pPlayerListGood;

	m_pPlayerListBad->DeleteAllItems();
	delete m_pPlayerListBad;
}


void CDOTAMatchmakingLobby::PerformLayout( void )
{
	BaseClass::PerformLayout();

	m_pPlayerListGood->InvalidateLayout( true, true );

	int iStartItem = m_pPlayerListGood->FirstItem();
	if( iStartItem != m_pPlayerListGood->InvalidItemID() )
	{
		m_pPlayerListGood->SetSelectedPanel( m_pPlayerListGood->GetItemPanel( iStartItem ) );
		for( int i = iStartItem; i != m_pPlayerListGood->InvalidItemID(); i = m_pPlayerListGood->NextItem( i ) )
		{
			m_pPlayerListGood->GetItemPanel( i )->InvalidateLayout( true, true );
		}
	}

	m_pPlayerListBad->InvalidateLayout( true, true );
	iStartItem = m_pPlayerListBad->FirstItem();
	if( iStartItem != m_pPlayerListBad->InvalidItemID() )
	{
		m_pPlayerListBad->SetSelectedPanel( m_pPlayerListBad->GetItemPanel( iStartItem ) );
		for( int i = iStartItem; i != m_pPlayerListBad->InvalidItemID(); i = m_pPlayerListBad->NextItem( i ) )
		{
			m_pPlayerListBad->GetItemPanel( i )->InvalidateLayout( true, true );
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

	m_pPlayerListGood->InvalidateLayout( true, true );
	m_pPlayerListBad->InvalidateLayout( true, true );
}

void CDOTAMatchmakingLobby::UpdatePlayerList( vgui::PanelListPanel *pPlayerList, const char *szTeam )
{
	AssignNewPlayers();

	pPlayerList->DeleteAllItems();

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

					if ( Q_stricmp( szTeam, pPlayerKey->GetString( "game/team", "" ) ) == 0 ) 
					{
						CDOTAMatchmakingLobbyPlayer *pPlayerItem = new CDOTAMatchmakingLobbyPlayer( pPlayerList, "DOTAMatchmakingLobbyPlayer", iPlayerIndex );
						pPlayerItem->SetPlayerName( szPlayerName );
						++iPlayerIndex;
						pPlayerList->AddItem( NULL, pPlayerItem );

						pPlayerItem->InvalidateLayout( true, true );
					}
				}
			}
		}
	}

	pPlayerList->InvalidateLayout( true, true );
}

void CDOTAMatchmakingLobby::AssignNewPlayers()
{
	if ( g_pMatchFramework == NULL || g_pMatchFramework->GetMatchSession() == NULL )
		return;

	KeyValues *pSettings = g_pMatchFramework->GetMatchSession()->GetSessionSettings();

	int nGoodGuys = 0;
	int nBadGuys = 0;

	// First count how many we already have on each team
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

			if ( Q_stricmp( "goodguys", pPlayerKey->GetString( "game/team", "" ) ) == 0 ) 
				nGoodGuys++;

			if ( Q_stricmp( "badguys", pPlayerKey->GetString( "game/team", "" ) ) == 0 ) 
				nBadGuys++;
		}
	}

	// Then assign unassigned players to the whichever side needs it more
	for( int iMachineCounter = 0; iMachineCounter != 64; ++iMachineCounter )
	{
		char szKey[128];
		Q_snprintf( szKey, sizeof( szKey ), "Members/machine%d", iMachineCounter );

		KeyValues *pMachineKey = pSettings->FindKey( szKey );
		if( !pMachineKey )
			break;

		for( int iPlayerCounter = 0; iPlayerCounter != 64; ++iPlayerCounter )
		{
			Q_snprintf( szKey, sizeof( szKey ), "player%d", iPlayerCounter );
			KeyValues *pPlayerKey = pMachineKey->FindKey( szKey );
			if( !pPlayerKey )
				break;

			if ( Q_stricmp( "", pPlayerKey->GetString( "game/team", "" ) ) == 0 ) 
			{
				if ( nBadGuys < nGoodGuys )
				{
					pPlayerKey->SetString( "game/team", "badguys" );
					nBadGuys++;
				}
				else
				{
					pPlayerKey->SetString( "game/team", "goodguys" );
					nGoodGuys++;
				}
			}
		}
	}
}

KeyValues *CDOTAMatchmakingLobby::GetPlayerKeyByXUID( XUID iPlayerID )
{
	if ( g_pMatchFramework == NULL || g_pMatchFramework->GetMatchSession() == NULL )
		return NULL;

	KeyValues *pSettings = g_pMatchFramework->GetMatchSession()->GetSessionSettings();

	for( int iMachineCounter = 0; iMachineCounter != 64; ++iMachineCounter )
	{
		char szKey[128];
		Q_snprintf( szKey, sizeof( szKey ), "Members/machine%d", iMachineCounter );

		KeyValues *pMachineKey = pSettings->FindKey( szKey );
		if( !pMachineKey )
			break;

		for( int iPlayerCounter = 0; iPlayerCounter != 64; ++iPlayerCounter )
		{
			Q_snprintf( szKey, sizeof( szKey ), "player%d", iPlayerCounter );
			KeyValues *pPlayerKey = pMachineKey->FindKey( szKey );
			if( !pPlayerKey )
				break;

			if ( pPlayerKey->GetUint64( "xuid" ) == iPlayerID )
			{
				return pPlayerKey;
			}
		}
	}

	return NULL;
}

void CDOTAMatchmakingLobby::OnEvent( KeyValues *pEvent )
{
	char const *szEvent = pEvent->GetName();

	//Msg( "%s\n", szEvent );

	if ( !Q_stricmp( "OnMatchSessionUpdate", szEvent ) )
	{
		if ( KeyValues *kvUpdate = pEvent->FindKey( "update" ) )
		{
			if( !Q_stricmp( kvUpdate->GetString( "system/lock" ), "starting" ) )
			{
				GameUI().OnLevelLoadingStarted( NULL, true );
				GameUI().SetShowProgressText( true );
				GameUI().UpdateProgressBar( 0.0f, "Starting game..." );
				((CDOTAMatchmakingDialog *)GetParent())->SetVisible( false );
				SetVisible( false );
			}

			if( !Q_stricmp( kvUpdate->GetString( "game/state" ), "game" ) )
			{
				m_bInGame = true;
				((CDOTAMatchmakingDialog *)GetParent())->SetVisible( false );
				SetVisible( false );
			}
		}

		if ( !Q_stricmp( pEvent->GetString( "state" ), "ready" ) )
		{
			m_bReceivedSessionReady = true;
		}
	}
	else if ( !Q_stricmp( "Command::Game::Chat", szEvent ) )
	{
		KeyValues *pPlayerKey = GetPlayerKeyByXUID( pEvent->GetUint64( "xuid" ) );
		if ( pPlayerKey )
		{
			if ( m_iCountdown == 0 )
			{
				int iGoldAdjust = pPlayerKey->GetInt( "goldadjust", 0 );
				iGoldAdjust -= dota_chat_gold_cost.GetInt();
				pPlayerKey->SetInt( "goldadjust", iGoldAdjust );

				m_pLastChatPlayerKey = pPlayerKey;
			}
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

	UpdatePlayerList( m_pPlayerListGood, "goodguys" );
	UpdatePlayerList( m_pPlayerListBad, "badguys" );
}


//----------------------------------------------------------
// New group was selected in the dropdown, recalc what achievements to show
//----------------------------------------------------------
void CDOTAMatchmakingLobby::OnTextChanged(KeyValues *data)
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

void CDOTAMatchmakingLobby::OnThink()
{
	BaseClass::OnThink();

	if ( m_iCountdown == 0 && (float)system()->GetCurrentTime() > ( m_fCountdownLastTick + 1.0f ) )
	{
		KeyValues *pSettings = g_pMatchFramework->GetMatchSession()->GetSessionSettings();
		pSettings->SetString( "game/bspname", "dota" );

		if ( m_pLastChatPlayerKey )
		{
			int iGoldAdjust = m_pLastChatPlayerKey->GetInt( "goldadjust" );
			iGoldAdjust += dota_chat_gold_prize.GetInt();
			m_pLastChatPlayerKey->SetInt( "goldadjust", iGoldAdjust );
		}

		g_pMatchFramework->GetMatchSession()->Command( KeyValues::AutoDeleteInline( new KeyValues( "Start" ) ) );
		GameUI().OnLevelLoadingStarted( NULL, true );
		GameUI().SetShowProgressText( true );
		GameUI().UpdateProgressBar( 0.0f, "Starting game..." );
		return;
	}

	if ( m_iCountdown > 0 && (float)system()->GetCurrentTime() > ( m_fCountdownLastTick + 1.0f ) )
	{
		IMatchSession *pIMatchSession = g_pMatchFramework->GetMatchSession();
		if ( pIMatchSession )
		{
			KeyValues *pRequest = new KeyValues( "Game::Chat" );
			KeyValues::AutoDelete autodelete( pRequest );

			pRequest->SetString( "run", "all" );
			pRequest->SetString( "chat", CFmtStr( "Game Starting in %d...", m_iCountdown ) );

			pIMatchSession->Command( pRequest );
		}

		m_fCountdownLastTick = (float)system()->GetCurrentTime();
		m_iCountdown--;
	}

	if( !m_bReceivedSessionReady || !m_bIsMatchHost )
		return;

	IMatchSession *pSession = g_pMatchFramework->GetMatchSession();
	if( (pSession == NULL) || (pSession->GetSessionSettings() == NULL) )
		return;

	//update max players
	if( m_bUpdateMaxPlayers )
	{
		m_bUpdateMaxPlayers = false;
		int iMaxPlayers = m_iCurrentModeMaxPlayers;
		
		KeyValues *pUpdate = new KeyValues( "update" );
		pUpdate->SetInt( "members/numSlots", iMaxPlayers );

		KeyValues *pSettings = new KeyValues( "settings" );
		pSettings->AddSubKey( pUpdate );
		KeyValues::AutoDelete autodelete( pSettings );

		g_pMatchFramework->GetMatchSession()->UpdateSessionSettings( pSettings );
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
// Purpose: Loads settings from genericmatchmakingdialog.res in hl2/resource/ui/
//-----------------------------------------------------------------------------
void CDOTAMatchmakingLobby::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	LoadControlSettings("resource/ui/dotamatchmakinglobby.res");

	m_pPlayerListGood->InvalidateLayout();
	m_pPlayerListBad->InvalidateLayout();
}

void CDOTAMatchmakingLobby::OnCommand( const char *command )
{
	if( !Q_stricmp( command, "LaunchGame" ) )
	{
		m_iCountdown = 5;
		m_fCountdownLastTick = (float)system()->GetCurrentTime();
	}
	else if ( char const *pszAvatar = StringAfterPrefix( command, "swapteam" ) )
	{
		KeyValues *pRequest = new KeyValues( "Game::Team" );
		KeyValues::AutoDelete autodelete( pRequest );

		int iController = 0;
		XUID xuid = g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( iController )->GetXUID();

		KeyValues *pSettings = g_pMatchFramework->GetMatchSession()->GetSessionSettings();

		KeyValues *pPlayer = SessionMembersFindPlayer( pSettings, xuid );
		if ( !pPlayer )
			return;

		const char *pTeam = ( Q_stricmp( "goodguys", pPlayer->GetString( "game/team", "" ) ) == 0 ) ? "badguys" : "goodguys";

		pRequest->SetString( "run", "host" );
		pRequest->SetUint64( "xuid", xuid );
		pRequest->SetString( "team", pTeam );

		g_pMatchFramework->GetMatchSession()->Command( pRequest );
	}

	BaseClass::OnCommand( command );
}

void CDOTAMatchmakingLobby::SetIsMatchHost( bool bIsHost )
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
CDOTAMatchmakingLobbyPlayer::CDOTAMatchmakingLobbyPlayer( vgui::PanelListPanel *parent, const char* name, int iListItemID ) : BaseClass( parent, name )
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

CDOTAMatchmakingLobbyPlayer::~CDOTAMatchmakingLobbyPlayer()
{
	delete m_pPlayerNameLabel;
}

//-----------------------------------------------------------------------------
// Purpose: Updates displayed achievement data. In applyschemesettings, and when gameui activates.
//-----------------------------------------------------------------------------
void CDOTAMatchmakingLobbyPlayer::UpdatePlayerInfo( IScheme* pScheme )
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
void CDOTAMatchmakingLobbyPlayer::PreloadResourceFile( void )
{
	const char *controlResourceName = "resource/ui/dotamatchmakinglobbyplayer.res";

	g_pDOTAPreloadedMatchmakingLobbyPlayerLayout = new KeyValues(controlResourceName);
	g_pDOTAPreloadedMatchmakingLobbyPlayerLayout->LoadFromFile(g_pFullFileSystem, controlResourceName);
}

//-----------------------------------------------------------------------------
// Purpose: Loads settings from hl2/resource/ui/genericmatchmakingitem.res
//			Sets display info for this achievement item.
//-----------------------------------------------------------------------------
void CDOTAMatchmakingLobbyPlayer::ApplySchemeSettings( IScheme* pScheme )
{
	if ( !g_pDOTAPreloadedMatchmakingLobbyPlayerLayout )
	{
		PreloadResourceFile();
	}

	LoadControlSettings( "", NULL, g_pDOTAPreloadedMatchmakingLobbyPlayerLayout );

	m_pSchemeSettings = pScheme;

	BaseClass::ApplySchemeSettings( pScheme );

	// m_pSchemeSettings must be set for this.
	UpdatePlayerInfo( pScheme );
}

void CDOTAMatchmakingLobbyPlayer::SetPlayerName( const wchar_t *szName )
{
	Q_wcsncpy( m_szPlayerName, szName, sizeof( m_szPlayerName ) );
}

void CDOTAMatchmakingLobbyPlayer::SetPlayerName( const char *szName )
{
	size_t iLength = V_strlen( szName ) + 1;
	size_t iWideSize = iLength * sizeof( wchar_t );
	wchar_t *pBuf = (wchar_t *)stackalloc( iWideSize );

	g_pVGuiLocalize->ConvertANSIToUnicode( szName, pBuf, iWideSize );
	SetPlayerName( pBuf );
}

