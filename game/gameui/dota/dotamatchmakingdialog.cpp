//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Display a list of achievements for the current game
//
//=============================================================================//

#include "dotamatchmakingdialog.h"
#include "dotamatchmakinglobby.h"

#include "vgui/ILocalize.h"
#include "vgui_controls\ImagePanel.h"
#include "MouseMessageForwardingPanel.h"
#include "FileSystem.h"

/*
#include "vgui_controls/Button.h"
#include "ixboxsystem.h"
#include "iachievementmgr.h"
#include "engineinterface.h"
#include "GameUI_Interface.h"
#include "vgui_controls\ComboBox.h"
#include "BasePanel.h"
#include "fmtstr.h"
#include "materialsystem/materialsystem_config.h"
#include "vgui_controls/scrollbar.h"
#include <ctype.h>
using namespace vgui;
*/

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

KeyValues *g_pDOTAPreloadedMatchmakingItemLayout = NULL;



//-----------------------------------------------------------------------------
// Purpose: creates child panels, passes down name to pick up any settings from res files.
//-----------------------------------------------------------------------------
CDOTAMatchmakingDialog::CDOTAMatchmakingDialog(vgui::Panel *parent) : BaseClass(parent, "DOTAMatchmakingDialog")
{
	SetDeleteSelfOnClose(true);
	SetSizeable( false );

	m_pGameList = new vgui::PanelListPanel( this, "listpanel_games" );
	m_pGameList->SetFirstColumnWidth( 0 );

	m_pListBG = new vgui::ImagePanel( this, "listpanel_background" );
	m_hLobby = NULL;
}

CDOTAMatchmakingDialog::~CDOTAMatchmakingDialog()
{
	m_pGameList->DeleteAllItems();
	delete m_pGameList;
	if( m_hLobby )
	{
		m_hLobby->Close();
	}
}

static bool IsJoinableGame( KeyValues *pSettings )
{
	int iNumSlots = pSettings->GetInt( "members/numSlots", -1 );
	Assert( iNumSlots >= 0 );

	int iNumPlayers = pSettings->GetInt( "members/numPlayers", -1 );
	Assert( iNumPlayers >= 0 );

	return ( iNumSlots > iNumPlayers );
}

void CDOTAMatchmakingDialog::UpdateGameList( void )
{
	IPlayerManager *pPlayerManager = g_pMatchFramework->GetMatchSystem()->GetPlayerManager();
	
	if( pPlayerManager->GetNumFriends() > 0 )
	{
		for( int i = m_FoundGames.Head(); i != m_FoundGames.InvalidIndex(); i = m_FoundGames.Next( i ) )
		{
			m_FoundGames[i].bSweepExists = false;
		}

		for( int i = 0; i < pPlayerManager->GetNumFriends(); ++i )
		{
			IPlayerFriend *pFriend = pPlayerManager->GetFriendByIndex( i );
			if( pFriend )
			{
				if( pFriend->GetOnlineState() == pFriend->STATE_ONLINE ) //also means they're playing THIS game.
				{
					KeyValues *pKV = pFriend->GetGameDetails();
					if( pKV && IsJoinableGame( pKV ) )
					{
						XUID iFriendXUID = pFriend->GetXUID();

						if( iFriendXUID != 0 )
						{
							DOTAGameInfo_t *pFoundGame = NULL;
							for( int j = m_FoundGames.Head(); j != m_FoundGames.InvalidIndex(); j = m_FoundGames.Next( j ) )
							{
								if( iFriendXUID == m_FoundGames[j].iFriendXUID )
								{
									m_FoundGames[j].bSweepExists = true;
									pFoundGame = &m_FoundGames[j];
									break;
								}
							}

							if( !pFoundGame )
							{
								//add the game to the found games list
								DOTAGameInfo_t gameInfo;
								gameInfo.SetGameDescription( L"" );
								gameInfo.SetGameName( L"" );
								gameInfo.iFriendXUID = iFriendXUID;
								gameInfo.bSweepExists = true;
								pFoundGame = &m_FoundGames[m_FoundGames.AddToTail( gameInfo )];
							}
							
							pFoundGame->SetGameName( pFriend->GetName() );
							if( pFriend->IsJoinable() )
							{
								pFoundGame->SetGameDescription( L"Joinable Friend Game" );
							}
							else
							{
								pFoundGame->SetGameDescription( L"Non-Joinable Friend Game" );
							}							
						}
					}
				}
			}
		}


		for( int i = m_FoundGames.Head(); i != m_FoundGames.InvalidIndex(); )
		{
			int iNext = m_FoundGames.Next( i );
			if( m_FoundGames[i].bSweepExists == false )
			{
				DOTAGameInfo_t *pDelete = &m_FoundGames[i];
				m_FoundGames.Remove( i );

				for( int j = m_pGameList->FirstItem(); j != m_pGameList->InvalidItemID(); j = m_pGameList->NextItem( j ) )
				{
					if( ((CDOTAMatchmakingDialogItemPanel *)m_pGameList->GetItemPanel( j ))->GetGameInfo() == pDelete )
					{
						m_pGameList->RemoveItem( j );
						break;
					}
				}
			}

			i = iNext;
		}

		int iListItemIndex = m_pGameList->FirstItem();
		int iHighestListIndex = (iListItemIndex != m_pGameList->InvalidItemID()) ? iListItemIndex : 0;
		for( int i = m_FoundGames.Head(); i != m_FoundGames.InvalidIndex(); i = m_FoundGames.Next( i ) )
		{
			CDOTAMatchmakingDialogItemPanel *pPanelItem;
			if( iListItemIndex != m_pGameList->InvalidItemID() )
			{
				if( iListItemIndex > iHighestListIndex )
				{
					iHighestListIndex = iListItemIndex;
				}
				pPanelItem = (CDOTAMatchmakingDialogItemPanel *)m_pGameList->GetItemPanel( iListItemIndex );
				iListItemIndex = m_pGameList->NextItem( iListItemIndex );
			}
			else
			{
				pPanelItem = new CDOTAMatchmakingDialogItemPanel( m_pGameList, "DOTAMatchmakingDialogItemPanel", iHighestListIndex );
				++iHighestListIndex;
				m_pGameList->AddItem( NULL, pPanelItem );
			}

			pPanelItem->SetGameInfo( &m_FoundGames[i] );
			pPanelItem->InvalidateLayout( true, true );
		}
	}
	else
	{
		m_pGameList->DeleteAllItems();
		m_FoundGames.RemoveAll();
	}

	UpdateGameDialogInfo();
	m_pGameList->InvalidateLayout( true, true );
}

void CDOTAMatchmakingDialog::PerformLayout( void )
{
	BaseClass::PerformLayout();

	m_pGameList->InvalidateLayout( true, true );

	int iStartItem = m_pGameList->FirstItem();
	if( iStartItem != m_pGameList->InvalidItemID() )
	{
		m_pGameList->SetSelectedPanel( m_pGameList->GetItemPanel( iStartItem ) );
		for( int i = iStartItem; i != m_pGameList->InvalidItemID(); i = m_pGameList->NextItem( i ) )
		{
			m_pGameList->GetItemPanel( i )->InvalidateLayout( true, true );
		}
	}
	/*for( int i = 0; i != m_pGameList->GetItemCount(); ++i )
	{
		m_pGameList->GetItemPanel(
	}*/
	//UpdateGameList();	
}

void CDOTAMatchmakingDialog::OnThink()
{
	UpdateGameList();
	BaseClass::OnThink();
}


//-----------------------------------------------------------------------------
// Purpose: Loads settings from dotamatchmakingdialog.res in hl2/resource/ui/
//-----------------------------------------------------------------------------
void CDOTAMatchmakingDialog::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	LoadControlSettings("resource/ui/dotamatchmakingdialog.res");

	// Set the size of the dialog to be nearly the maximum height of the game window
	//const MaterialSystem_Config_t &config = materials->GetCurrentConfigForVideoCard();
	//int width, height;
	//GetSize( width, height );
	//SetSize( width, config.m_VideoMode.m_Height - 100 );
	//MoveToCenterOfScreen();
	m_pGameList->InvalidateLayout( true, true );
}

//-----------------------------------------------------------------------------
// Purpose: Each sub-panel gets its data updated
//-----------------------------------------------------------------------------
void CDOTAMatchmakingDialog::UpdateGameDialogInfo( void )
{
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );

	for( int i = m_pGameList->FirstItem(); i != m_pGameList->InvalidItemID(); i = m_pGameList->NextItem( i ) )
	{
		((CDOTAMatchmakingDialogItemPanel *)m_pGameList->GetItemPanel( i ))->UpdateGameInfo( pScheme );
	}
}


void CDOTAMatchmakingDialog::OnCommand( const char *command )
{
	if ( !Q_strcasecmp( command, "ongameuiactivated" ) )
	{
		UpdateGameDialogInfo();
	}
	else if( !Q_stricmp( command, "CreateLobby" ) )
	{
		if( (g_pMatchFramework->GetMatchSession() == NULL) || //no session
			(g_pMatchFramework->GetMatchSession()->GetSessionSettings() == NULL) || //no session settings
			(Q_stricmp( g_pMatchFramework->GetMatchSession()->GetSessionSettings()->GetString( "game/state" ), "game" ) != 0 ) ) //or just not in a game
		{
			KeyValues *pSettings = new KeyValues( "settings" );
			pSettings->SetString( "system/network", "LIVE" );
			pSettings->SetString( "system/access", "public" );
			pSettings->SetString( "system/game", "dota" );
			KeyValues::AutoDelete autodelete( pSettings );

			g_pMatchFramework->CreateSession( pSettings );
		}

		OpenLobby( true );

		return;
	}

	BaseClass::OnCommand( command );
}

void CDOTAMatchmakingDialog::OpenLobby( bool bIsMatchHost )
{
	if( !m_hLobby )
		m_hLobby = new CDOTAMatchmakingLobby( this );

	((CDOTAMatchmakingLobby *)m_hLobby.Get())->SetIsMatchHost( bIsMatchHost );

	m_hLobby->SetVisible( true );
	m_hLobby->Activate();
}

//-----------------------------------------------------------------------------
// Purpose: creates child panels, passes down name to pick up any settings from res files.
//-----------------------------------------------------------------------------
CDOTAMatchmakingDialogItemPanel::CDOTAMatchmakingDialogItemPanel( vgui::PanelListPanel *parent, const char* name, int iListItemID ) : BaseClass( parent, name )
{
	m_iListItemID = iListItemID;
	m_pParent = parent;
	m_pSchemeSettings = NULL;
	m_pInfo = NULL;

	m_pGameNameLabel = new vgui::Label( this, "GameName", "name" );
	m_pGameDescLabel = new vgui::Label( this, "GameDesc", "desc" );

	m_pGameNameLabel->SetMouseInputEnabled( false );
	m_pGameDescLabel->SetMouseInputEnabled( false );

	CMouseMessageForwardingPanel *panel = new CMouseMessageForwardingPanel(this, NULL);
	panel->SetZPos(2);
}

CDOTAMatchmakingDialogItemPanel::~CDOTAMatchmakingDialogItemPanel()
{
	delete m_pGameNameLabel;
	delete m_pGameDescLabel;
}

//-----------------------------------------------------------------------------
// Purpose: Updates displayed achievement data. In applyschemesettings, and when gameui activates.
//-----------------------------------------------------------------------------
void CDOTAMatchmakingDialogItemPanel::UpdateGameInfo( IScheme* pScheme )
{
	if ( m_pInfo && m_pSchemeSettings )
	{
		SetBgColor( pScheme->GetColor( "AchievementsLightGrey", Color(255, 0, 0, 255) ) );
		// Set name, description and unlocked state text
		//m_pGameNameLabel->SetText( ACHIEVEMENT_LOCALIZED_NAME( m_pSourceAchievement ) );
		//m_pGameDescLabel->SetText( ACHIEVEMENT_LOCALIZED_DESC( m_pSourceAchievement ) );
		m_pGameNameLabel->SetText( m_pInfo->szGameName );
		m_pGameDescLabel->SetText( m_pInfo->szGameDescription );		
	}
	else
	{
		m_pGameNameLabel->SetText( L"" );
		m_pGameDescLabel->SetText( L"" );
	}
}

void CDOTAMatchmakingDialogItemPanel::SetGameInfo( const DOTAGameInfo_t *pInfo )
{
	m_pInfo = pInfo;
}

const DOTAGameInfo_t *CDOTAMatchmakingDialogItemPanel::GetGameInfo( void )
{
	return m_pInfo;
}

//-----------------------------------------------------------------------------
// Purpose: Makes a local copy of a pointer to the achievement entity stored on the client.
//-----------------------------------------------------------------------------
/*void CDOTAMatchmakingDialogItemPanel::SetAchievementInfo( IAchievement* pAchievement )
{
	if ( !pAchievement )
	{
		Assert( 0 );
		return;
	}

	//m_pSourceAchievement = pAchievement;
	//m_iSourceAchievementIndex = pAchievement->GetAchievementID();
}*/

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTAMatchmakingDialogItemPanel::PreloadResourceFile( void )
{
	const char *controlResourceName = "resource/ui/DOTAMatchMakingItem.res";

	g_pDOTAPreloadedMatchmakingItemLayout = new KeyValues(controlResourceName);
	g_pDOTAPreloadedMatchmakingItemLayout->LoadFromFile(g_pFullFileSystem, controlResourceName);
}

//-----------------------------------------------------------------------------
// Purpose: Loads settings from hl2/resource/ui/genericmatchmakingitem.res
//			Sets display info for this achievement item.
//-----------------------------------------------------------------------------
void CDOTAMatchmakingDialogItemPanel::ApplySchemeSettings( IScheme* pScheme )
{
	if ( !g_pDOTAPreloadedMatchmakingItemLayout )
	{
		PreloadResourceFile();
	}

	LoadControlSettings( "", NULL, g_pDOTAPreloadedMatchmakingItemLayout );

	m_pSchemeSettings = pScheme;

	BaseClass::ApplySchemeSettings( pScheme );

	// m_pSchemeSettings must be set for this.
	UpdateGameInfo( pScheme );
}


void DOTAGameInfo_t::SetGameName( const wchar_t *szName )
{
	V_wcsncpy( szGameName, szName, sizeof( szGameName ) );
}

void DOTAGameInfo_t::SetGameName( const char *szName )
{
	size_t iLength = V_strlen( szName ) + 1;
	size_t iWideSize = iLength * sizeof( wchar_t );
	wchar_t *pBuf = (wchar_t *)stackalloc( iWideSize );

	g_pVGuiLocalize->ConvertANSIToUnicode( szName, pBuf, iWideSize );
	SetGameName( pBuf );
}


void DOTAGameInfo_t::SetGameDescription( const wchar_t *szDescription )
{
	V_wcsncpy( szGameDescription, szDescription, sizeof( szGameDescription ) );
}

void DOTAGameInfo_t::SetGameDescription( const char *szDescription )
{
	size_t iLength = V_strlen( szDescription ) + 1;
	size_t iWideSize = iLength * sizeof( wchar_t );
	wchar_t *pBuf = (wchar_t *)stackalloc( iWideSize );

	g_pVGuiLocalize->ConvertANSIToUnicode( szDescription, pBuf, iWideSize );
	SetGameDescription( pBuf );
}

/*void CDOTAMatchmakingDialogItemPanel::OnMousePressed(MouseCode code)
{
	Msg( "Clicky\n" );
}*/

void CDOTAMatchmakingDialogItemPanel::OnMouseDoublePressed(MouseCode code)
{
	IPlayerManager *pPlayerManager = g_pMatchFramework->GetMatchSystem()->GetPlayerManager();
	IPlayerFriend *pFriend = pPlayerManager->GetFriendByXUID( m_pInfo->iFriendXUID );
	if( pFriend->IsJoinable() )
	{
		KeyValues *pKV = pFriend->GetGameDetails();
		if( pKV && IsJoinableGame( pKV ) )
		{
			Msg( "Joining Friend Game\n" );
			pFriend->Join();
			
			CDOTAMatchmakingDialog *pMatchDialog = ((CDOTAMatchmakingDialog *)(GetParent()->GetParent()->GetParent()));
			pMatchDialog->OpenLobby( false );			
		}
	}
}

CON_COMMAND( match_spewsession, "Spew the current matchmaking session keyvalues" )
{
	if( g_pMatchFramework && g_pMatchFramework->GetMatchSession() )
	{
		KeyValues *pSettings = g_pMatchFramework->GetMatchSession()->GetSessionSettings();
		pSettings->Dump( 0 );
	}
}

/*CON_COMMAND( match_start, "start the match" )
{
	if( g_pMatchFramework && g_pMatchFramework->GetMatchSession() )
	{
		g_pMatchFramework->GetMatchSession()->Command( KeyValues::AutoDeleteInline( new KeyValues( "Start" ) ) );
		//g_pMatchFramework->GetMatchSession()->Command( KeyValues::AutoDeleteInline( new KeyValues( "Cancel" ) ) ); //don't actually search for dedicated servers
	}
}*/


