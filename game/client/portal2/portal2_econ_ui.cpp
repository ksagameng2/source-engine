//========= Copyright © 1996-2006, Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//


#include "cbase.h"
#include "portal2_econ_ui.h"
#include "vgui/iinput.h"
#include <vgui/ilocalize.h>
#include "ienginevgui.h"
#include "econ_item_inventory.h"
#include "backpack_panel.h"
#include "item_pickup_panel.h"
#include "portal2_item_selection_panel.h"
#include "store/store_panel.h"
#include "portal2_playermodelpanel.h"
#include "portal2/basemodui.h"
#include "portal2/transitionpanel.h"
#include "vgui/isurface.h"
#include "confirm_dialog.h"
#include "radialmenu_taunt.h"
#include "store/store_viewcart.h"
#include "inputsystem/iinputsystem.h"

#ifndef NO_STEAM
#include "gc_clientsystem.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

using namespace BaseModUI;

ConVar econui_fade_time( "econui_fade_time", "1.0", FCVAR_DEVELOPMENTONLY, "" );

CStoreViewCartPanel *GetStoreViewCartPanel( void );

static vgui::DHANDLE<CPortal2EconUI> g_EconSampleRootUIPanel;
IEconRootUI *EconUI( void )
{
	if (!g_EconSampleRootUIPanel.Get())
	{
		g_EconSampleRootUIPanel = vgui::SETUP_PANEL( new CPortal2EconUI( NULL ) );
		g_EconSampleRootUIPanel->InvalidateLayout( false, true );
	}
	return g_EconSampleRootUIPanel;
}

static vgui::DHANDLE<CItemPickupPanel> g_ItemPickupPanel;
static vgui::DHANDLE<CItemDiscardPanel> g_ItemDiscardPanel;

bool IsLeftBotLoadoutPanel( int iPanelIdx ) { return ( iPanelIdx < LOADOUT_POSITION_COUNT ); }

//-----------------------------------------------------------------------------
// Purpose: Basic help dialog
//-----------------------------------------------------------------------------
CPortal2EconUI::CPortal2EconUI( vgui::Panel *parent ) : vgui::Frame(parent, "portal2_econ_ui")
{
	// Econ UI is parented to the game UI panel (not the client DLL panel).
	vgui::VPANEL gameuiPanel = enginevgui->GetPanel( PANEL_GAMEUIDLL );
	SetParent( gameuiPanel );

	SetMoveable( false );
	SetSizeable( false );
	SetCloseButtonVisible( false );

	vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "resource/ClientScheme.res", "ClientScheme");
	SetScheme(scheme);
	SetProportional( true );

	ListenForGameEvent( "gameui_hidden" );
	ListenForGameEvent( "inventory_updated" );
	ListenForGameEvent( "gc_connected" );

	// Create our subpanels
	m_pBackpackPanel = new CBackpackPanel( this, "backpack_panel" );

	for ( int i = 0; i < P2BOT_NUMBOTS; i++ )
	{
		m_pPlayerModelPanels[i] = NULL;
	}

	m_pItemModelPanelKVs = NULL;
	m_pMouseOverItemPanel = vgui::SETUP_PANEL( new CItemModelPanel( this, "mouseoveritempanel" ) );
	m_pMouseOverTooltip = new CItemModelPanelToolTip( this );
	m_pMouseOverTooltip->SetupPanels( this, m_pMouseOverItemPanel );

	m_pSelectionPanel = NULL;
	m_iSelectingForBot = P2BOT_PBODY;
	m_iSelectingForSlot = LOADOUT_POSITION_INVALID;

	// Start with just the base UI visible
	m_nVisiblePanel = ECONUI_BASEUI;
	UpdateSubPanelVisibility();

	SetPaintBackgroundEnabled( true );

	m_flFadeInStartTime = 0;
	SetPostChildPaintEnabled( true );

	m_pItemManagementLabel = NULL;
	m_pEnrichmentImage = NULL;

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPortal2EconUI::~CPortal2EconUI()
{
	if ( m_pItemModelPanelKVs )
	{
		m_pItemModelPanelKVs->deleteThis();
		m_pItemModelPanelKVs = NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "Resource/UI/EconUI.res" );

	for ( int i = 1; i < P2BOT_NUMBOTS; i++ )
	{
		m_pPlayerModelPanels[i] = dynamic_cast<CPortalPlayerModelPanel*>( FindChildByName( VarArgs("botmodelpanel_%d",i) ) );
	}

	m_bReapplyItemKVs = true;
	for ( int i = 0; i < m_pItemModelPanels.Count(); i++ )
	{
		SetBorderForItem( m_pItemModelPanels[i], false );
	}

	m_pItemManagementLabel = dynamic_cast<CExLabel*>( FindChildByName( "ItemManagementLabel" ) );
	m_pEnrichmentImage = dynamic_cast<vgui::ImagePanel*>( FindChildByName( "EnrichmentImage" ) );

	UpdateSubPanelVisibility();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	KeyValues *pItemKV = inResourceData->FindKey( "modelpanels_kv" );
	if ( pItemKV )
	{
		if ( m_pItemModelPanelKVs )
		{
			m_pItemModelPanelKVs->deleteThis();
		}
		m_pItemModelPanelKVs = new KeyValues("modelpanels_kv");
		pItemKV->CopySubkeys( m_pItemModelPanelKVs );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::PerformLayout( void ) 
{
	if ( GetVParent() )
	{
		int w,h;
		vgui::ipanel()->GetSize( GetVParent(), w, h );
		SetBounds(0,0,w,h);
	}

	if ( m_bReapplyItemKVs )
	{
		m_bReapplyItemKVs = false;

		if ( m_pItemModelPanelKVs )
		{
			for ( int i = 0; i < m_pItemModelPanels.Count(); i++ )
			{
				m_pItemModelPanels[i]->ApplySettings( m_pItemModelPanelKVs );
				SetBorderForItem( m_pItemModelPanels[i], false );
				m_pItemModelPanels[i]->InvalidateLayout();
			}
		}
	}

	BaseClass::PerformLayout();

	bool bHasInventory = InventoryManager()->GetLocalInventory()->RetrievedInventoryFromSteam();
	// @note Tom Bui: last ditch effort, just in case the listener hasn't been registered
	if ( !bHasInventory )
	{
		InventoryManager()->UpdateLocalInventory();
		bHasInventory = InventoryManager()->GetLocalInventory()->RetrievedInventoryFromSteam();
	}
	vgui::Panel *pNoSteamBG = FindChildByName( "NoSteamBackgroundImage" );
	vgui::Panel *pNoSteamLabel = FindChildByName( "NoSteamLabel" );
	if ( pNoSteamBG )
	{
		pNoSteamBG->SetVisible( !bHasInventory );
	}
	if ( pNoSteamLabel )
	{
		pNoSteamLabel->SetVisible( !bHasInventory );
	}
	// ask for the inventory
	if ( !bHasInventory )
	{
		GCSDK::CProtoBufMsg< CMsgRequestInventoryRefresh > msg( k_EMsgGCRequestInventoryRefresh );
		GCClientSystem()->BSendMessage( msg );
	}
	
	if ( m_pMouseOverItemPanel->IsVisible() )
	{
		// The mouseover panel was visible. Fake a panel entry into the original panel to get it to show up again properly.
		if ( m_pItemPanelBeingMousedOver )
		{
			OnItemPanelEntered( m_pItemPanelBeingMousedOver );
		}
		else
		{
			HideMouseOverPanel();
		}
	}

	for ( int i = 0; i < m_pItemModelPanels.Count(); i++ )
	{
		m_pItemModelPanels[i]->SetNoItemText( GetItemSchema()->GetLoadoutStringsForDisplay()[ i % LOADOUT_POSITION_COUNT ] );

		bool bShowLoadout = ( m_nVisiblePanel == ECONUI_BASEUI || m_nVisiblePanel == ECONUI_LOADOUT );
		m_pItemModelPanels[i]->SetVisible( bShowLoadout );

		int iCenter = GetWide() * 0.5;
		int iOffsetX = 0;
		int iYButtonPos = 0;
		if ( IsLeftBotLoadoutPanel(i) )
		{
			// Left Bot's item model panels
			iOffsetX = m_iItemXPosOffcenterA;
			iYButtonPos = i;
		}
		else
		{
			// Right Bot's item model panels
			iOffsetX = m_iItemXPosOffcenterB;
			iYButtonPos = i - LOADOUT_POSITION_COUNT;
		}

		m_pItemModelPanels[i]->SetPos( iCenter + iOffsetX, m_iItemYPos + (m_iItemYDelta * iYButtonPos) );
	}

	if ( m_pItemManagementLabel && m_pEnrichmentImage )
	{
		int x,y,w,h;
		m_pItemManagementLabel->GetContentSize( w,h );
		m_pEnrichmentImage->GetPos(x,y);
		m_pEnrichmentImage->SetPos( ((GetWide() - w - XRES(16)) * 0.5) - m_pEnrichmentImage->GetWide(), y );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::ShowPanel(bool bShow)
{
	if ( IsVisible() && !bShow )
	{
		// econ ui temp disabled transitions, restore state
		CBaseModPanel::GetSingleton().GetTransitionEffectPanel()->SuspendTransitions( false );
	}

	if ( !IsVisible() && bShow && !m_flFadeInStartTime )
	{
		// run a transition to fade in
		m_flFadeInStartTime = Plat_FloatTime();
	}

	if ( m_pSelectionPanel )
	{
		m_pSelectionPanel->SetVisible( false );
		m_pSelectionPanel->MarkForDeletion();
		m_pSelectionPanel = NULL;
	}

	m_bPreventClosure = false;
	SetVisible( bShow );

	if ( bShow )
	{
		MoveToFront();
		m_nVisiblePanel = ECONUI_BASEUI;
		UpdateSubPanelVisibility();

		InventoryManager()->ShowItemsPickedUp( true, false );

		int iNumPanels = NUM_LOADOUT_ITEM_PANELS;
		if ( m_pItemModelPanels.Count() < iNumPanels )
		{
			for ( int i = m_pItemModelPanels.Count(); i < iNumPanels; i++ )
			{
				AddNewItemPanel(i);
			}
		}

		UpdateModelPanels();

		g_pInputSystem->ActivateSteamControllerActionSetForSlot( STEAM_CONTROLLER_HANDLE_ALL_CONTROLLERS, GAME_ACTION_SET_PUZZLEMAKER );
	}
	else
	{
		// reset for next hide/show cycle
		m_flFadeInStartTime = 0;
		g_pInputSystem->ActivateSteamControllerActionSetForSlot( STEAM_CONTROLLER_HANDLE_ALL_CONTROLLERS, GAME_ACTION_SET_MENUCONTROLS );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::FireGameEvent( IGameEvent *event )
{
	// If we're not visible, ignore all events
	if ( !IsVisible() )
		return;

	const char * type = event->GetName();

	if ( Q_strcmp(type, "gameui_hidden") == 0 )
	{
		if ( m_bPreventClosure )
		{
			engine->ClientCmd_Unrestricted( "gameui_activate" );
		}
		else
		{
			ShowPanel( false );
		}
	}
	else if ( Q_strcmp( "inventory_updated", type ) == 0 )
	{
		// We need to refresh our model panels, because the items may have changed.
		UpdateModelPanels();

		// Need to see if our taunts need refreshing too
		if ( engine->IsInGame() )
		{
			GetClientMenuManagerTaunt().SetTauntMenuStale();
		}
	}
	else if ( Q_strcmp( "gc_connected", type ) == 0 )
	{
		InvalidateLayout();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::UpdatePlayerModelPanelItems( void )
{
	for ( int i = 1; i < P2BOT_NUMBOTS; i++ )
	{
		if ( !m_pPlayerModelPanels[i] )
			continue;

		if ( m_pPlayerModelPanels[i]->IsVisible() )
		{
			m_pPlayerModelPanels[i]->HoldFirstValidItem();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::OnCommand( const char *command )
{
	if ( !Q_stricmp( command, "close" ) )
	{
		ShowPanel( false );
		// If we're connected to a game server, we also close the game UI.
		if ( engine->IsInGame() )
		{
			bool bClose = true;
			if ( m_bCheckForRoomOnExit )
			{
				// Check to make sure the player has room for all his items. If not, bring up the discard panel. Otherwise, go away.
				// We need to do this to catch players who used the "Change Loadout" button in the pickup panel, and may be out of room.
				bClose = !InventoryManager()->CheckForRoomAndForceDiscard();
			}
			
			if ( bClose )
			{
				engine->ClientCmd_Unrestricted( "gameui_hide" );
			}
		}
	}
	else if ( !Q_stricmp( command, "back" ) )
	{
		ShowPanel( true );
	}
	else if ( !Q_strnicmp( command, "backpack", 8 ) )
	{
		OpenSubPanel( ECONUI_BACKPACK );
	}
	else if ( !Q_strnicmp( command, "crafting", 8 ) )
	{
		OpenSubPanel( ECONUI_CRAFTING );
	}
	else if ( !Q_strnicmp( command, "armory", 6 ) )
	{
		OpenSubPanel( ECONUI_ARMORY );
	}
	else if ( !Q_strnicmp( command, "store", 5 ) )
	{
		EconUI()->OpenStorePanel( 0, false );	
	}
	else if ( !Q_strnicmp( command, "trading", 7 ) )
	{
// 		if ( IsFreeTrialAccount() )
// 		{
// 			ShowMessageBox( "#TF_Trial_CannotTrade_Title",  "#TF_Trial_CannotTrade_Text", "#TF_OK" );
//			return;
// 		}

		ShowMessageBox( "#P2Econ_TradingTitle",  "#P2Econ_TradingText", "#P2Econ_CLOSE" );

		OpenTradingStartDialog();
	}
	else if ( !Q_strnicmp( command, "change", 6 ) )
	{
		const char *pszNum = command+6;
		if ( pszNum && pszNum[0] )
		{
			int iPanel = atoi(pszNum);
			m_iSelectingForSlot = iPanel % LOADOUT_POSITION_COUNT;
			m_iSelectingForBot = (iPanel < LOADOUT_POSITION_COUNT) ? P2BOT_PBODY : P2BOT_ATLAS;

			// Create the selection screen. It removes itself on close.
			m_pSelectionPanel = vgui::SETUP_PANEL( new CPortalItemSelectionPanel( this, m_iSelectingForBot, m_iSelectingForSlot ) );
			m_pSelectionPanel->MoveToFront();
		}

		return;
	}
	else if ( !Q_stricmp( command, "reloadscheme" ) )
	{
		InvalidateLayout( false, true );
		UpdateSubPanelVisibility();
	}
	else
	{
		engine->ClientCmd( const_cast<char *>( command ) );
	}

	BaseClass::OnCommand( command );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::OnKeyCodePressed(vgui::KeyCode code)
{
	if ( code == KEY_ESCAPE || code == KEY_XBUTTON_B || code == STEAMCONTROLLER_B )
	{
		if ( !m_bPreventClosure )
		{
			ShowPanel( false );
		}
	}
	else
	{
		BaseClass::OnKeyCodePressed( code );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
IEconRootUI	*CPortal2EconUI::OpenEconUI( int iDirectToPage, bool bCheckForInventorySpaceOnExit )
{
	engine->ClientCmd_Unrestricted( "gameui_activate" );
	ShowPanel( true );

	if ( iDirectToPage == ECONUI_BACKPACK )
	{
	}
	else if ( iDirectToPage == ECONUI_CRAFTING )
	{
	}
	else if ( iDirectToPage == ECONUI_ARMORY )
	{
	}

	SetCheckForRoomOnExit( bCheckForInventorySpaceOnExit );

	CBaseModFrame *pFrame = CBaseModPanel::GetSingleton().GetWindow( WT_FADEOUTTOECONUI );
	if ( pFrame )
	{
		// prevent any accidental underneath transitions
		CBaseModPanel::GetSingleton().GetTransitionEffectPanel()->SuspendTransitions( true );

		pFrame->NavigateBack();
	}

	return this;
}

void CPortal2EconUI::PostChildPaint( void )
{
	BaseClass::PostChildPaint();

	if ( m_flFadeInStartTime > 0 )
	{
		int screenWide, screenTall;
		vgui::surface()->GetScreenSize( screenWide, screenTall );

		float flLerp = 0;
		if ( m_flFadeInStartTime > 0 )
		{
			flLerp = RemapValClamped( Plat_FloatTime(), m_flFadeInStartTime, m_flFadeInStartTime + econui_fade_time.GetFloat(), 1.0f, 0.0f );
			if ( flLerp == 0.0f )
			{
				// end of fade in for this cycle
				m_flFadeInStartTime = -1;
			}
		}

		vgui::surface()->DrawSetColor( Color( 0, 0, 0, flLerp * 255.0f ) );
		vgui::surface()->DrawFilledRect( 0, 0, screenWide, screenTall );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::CloseEconUI( void )
{
	if ( IsVisible() )
	{
		ShowPanel( false );
	}
	if ( GetStorePanel() && !GetStorePanel()->IsPreventingClosure() )
	{
		GetStorePanel()->ShowPanel( false );
	}
	if ( g_ItemPickupPanel )
	{
		g_ItemPickupPanel->ShowPanel( false );
	}
	if ( g_ItemDiscardPanel )
	{
		g_ItemDiscardPanel->ShowPanel( false );
	}
	if ( GetStoreViewCartPanel() )
	{
		GetStoreViewCartPanel()->ShowPanel( false );
	}
	if ( GetBackpackPanel() )
	{
		GetBackpackPanel()->OnCancelSelection();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortal2EconUI::IsUIPanelVisible( EconBaseUIPanels_t iPanel )
{
	if ( !IsVisible() )
		return false;

	switch ( iPanel )
	{
	case ECONUI_BASEUI:
		return true;

	case ECONUI_BACKPACK:
		return (GetBackpackPanel() && GetBackpackPanel()->IsVisible());

	case ECONUI_CRAFTING:
		//return (GetCraftingPanel() && GetCraftingPanel()->IsVisible());
		break;

	case ECONUI_ARMORY:
		break;

	case ECONUI_TRADING:
		break;
	case ECONUI_LOADOUT:
		break;

	default:
		Assert(0);
		break;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::OpenSubPanel( EconBaseUIPanels_t nPanel )
{
	m_nVisiblePanel = nPanel;
	UpdateSubPanelVisibility();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::OpenTradingStartDialog( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::UpdateSubPanelVisibility( void )
{
	bool bBackpackVisible = (m_nVisiblePanel == ECONUI_BACKPACK);
	if ( m_pBackpackPanel->IsVisible() != bBackpackVisible )
	{
		m_pBackpackPanel->ShowPanel( false, bBackpackVisible );
	}

	UpdateModelPanels();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::AddNewItemPanel( int iPanelIndex )
{
	CItemModelPanel *pPanel = vgui::SETUP_PANEL( new CItemModelPanel( this, VarArgs("modelpanel%d", iPanelIndex) ) );
	pPanel->SetActAsButton( true, true );
	m_pItemModelPanels.AddToTail( pPanel );

	pPanel->SetTooltip( m_pMouseOverTooltip, "" );

	Assert( iPanelIndex == (m_pItemModelPanels.Count()-1) );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::OnItemPanelEntered( vgui::Panel *panel )
{
	CItemModelPanel *pItemPanel = dynamic_cast < CItemModelPanel * > ( panel );

	if ( pItemPanel && IsVisible() )
	{
		CEconItemView *pItem = pItemPanel->GetItem();
		if ( pItem && !IsIgnoringItemPanelEnters() && !pItemPanel->IsGreyedOut() )
		{
			m_pItemPanelBeingMousedOver = pItemPanel;
		}

		if ( !pItemPanel->IsSelected() )
		{
			SetBorderForItem( pItemPanel, true );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::OnItemPanelExited( vgui::Panel *panel )
{
	CItemModelPanel *pItemPanel = dynamic_cast < CItemModelPanel * > ( panel );

	if ( pItemPanel && IsVisible() )
	{
		if ( !pItemPanel->IsSelected() )
		{
			SetBorderForItem( pItemPanel, false );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::OnItemPanelMouseReleased( vgui::Panel *panel )
{
	CItemModelPanel *pItemPanel = dynamic_cast < CItemModelPanel * > ( panel );

	if ( pItemPanel && IsVisible() )
	{
		for ( int i = 0; i < m_pItemModelPanels.Count(); i++ )
		{
			if ( m_pItemModelPanels[i] == pItemPanel  )
			{
				OnCommand( VarArgs("change%d", i) );
				return;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::OnSelectionReturned( KeyValues *data )
{
	if ( data )
	{
		uint32 iIndexHigh = data->GetInt( "itemindexhigh", -1 );
		uint32 iIndexLow  = data->GetInt( "itemindexlow", -1 );
		uint64 iIndex = ((((int64)iIndexHigh)<<32) | iIndexLow);
		if ( iIndex == -1 )
		{
			iIndex = data->GetInt( "itemindex", -1 );
		}
		if ( iIndex != -1 )
		{
			PortalInventoryManager()->EquipItemInLoadout( m_iSelectingForBot, m_iSelectingForSlot, iIndex );

			IGameEvent *event = gameeventmanager->CreateEvent( "client_loadout_changed" );
			if ( event )
			{
				gameeventmanager->FireEventClientSide( event );
			}
		}

		UpdateModelPanels();
	}

	// It'll have deleted itself, so we don't need to clean it up
	m_pSelectionPanel = NULL;
	OnCancelSelection();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::OnCancelSelection( void )
{
	if ( m_pSelectionPanel )
	{
		m_pSelectionPanel->SetVisible( false );
		m_pSelectionPanel->MarkForDeletion();
		m_pSelectionPanel = NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::HideMouseOverPanel( void )
{
	if ( m_pMouseOverItemPanel->IsVisible() )
	{
		m_pMouseOverItemPanel->SetVisible( false );
		m_pItemPanelBeingMousedOver = NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::UpdateModelPanels( void )
{
	bool bShowLoadout = ( m_nVisiblePanel == ECONUI_BASEUI || m_nVisiblePanel == ECONUI_LOADOUT );

	// Player model panels
	for ( int i = 1; i < P2BOT_NUMBOTS; i++ )
	{
		if ( !m_pPlayerModelPanels[i] )
			continue;

		m_pPlayerModelPanels[i]->SetVisible( bShowLoadout );
		if ( bShowLoadout )
		{
			m_pPlayerModelPanels[i]->SetToBot( i );
			m_pPlayerModelPanels[i]->ClearCarriedItems();
		}
	}

	// Item model panels
	for ( int i = 0; i < m_pItemModelPanels.Count(); i++ )
	{
		m_pItemModelPanels[i]->SetVisible( bShowLoadout );

		int iSlot = i % LOADOUT_POSITION_COUNT;
		int iBot = (i < LOADOUT_POSITION_COUNT) ? P2BOT_PBODY : P2BOT_ATLAS;
		CEconItemView *pItemData = PortalInventoryManager()->GetItemInLoadoutForClass( iBot, iSlot );
		m_pItemModelPanels[i]->SetItem( pItemData );
		m_pItemModelPanels[i]->SetShowQuantity( true );

		// Add the item to the player
		int iPlayer = IsLeftBotLoadoutPanel(i) ? P2BOT_PBODY : P2BOT_ATLAS;
		if ( m_pPlayerModelPanels[iPlayer] && pItemData && pItemData->IsValid() )
		{
			m_pPlayerModelPanels[iPlayer]->AddCarriedItem( pItemData );
		}
	}

	UpdatePlayerModelPanelItems();

	InvalidateLayout();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::SetBorderForItem( CItemModelPanel *pItemPanel, bool bMouseOver )
{
	if ( !pItemPanel )
		return;

	const char *pszBorder = NULL;
	if ( bMouseOver )
	{
		pszBorder = "LoadoutItemMouseOverBorder";
	}
	else
	{
		pszBorder = "LoadoutItemBorder";
	}

	vgui::IScheme *pScheme = vgui::scheme()->GetIScheme( GetScheme() );
	pItemPanel->SetBorder( pScheme->GetBorder( pszBorder ) );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CItemPickupPanel *CPortal2EconUI::OpenItemPickupPanel( void )
{
	if (!g_ItemPickupPanel.Get())
	{
		g_ItemPickupPanel = vgui::SETUP_PANEL( new CItemPickupPanel( NULL ) );
		g_ItemPickupPanel->InvalidateLayout( false, true );
	}

	engine->ClientCmd_Unrestricted( "gameui_activate" );
	g_ItemPickupPanel->ShowPanel( true );

	return g_ItemPickupPanel;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CItemDiscardPanel *CPortal2EconUI::OpenItemDiscardPanel( void )
{
	if (!g_ItemDiscardPanel.Get())
	{
		g_ItemDiscardPanel = vgui::SETUP_PANEL( new CItemDiscardPanel( NULL ) );
		g_ItemDiscardPanel->InvalidateLayout( false, true );
	}

	engine->ClientCmd_Unrestricted( "gameui_activate" );
	g_ItemDiscardPanel->ShowPanel( true );

	return g_ItemDiscardPanel;
}

static vgui::DHANDLE<CStorePanel> g_StorePanel;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2EconUI::CreateStorePanel( void )
{
	// Create the store panel
	if ( g_StorePanel.Get() )
	{
		g_StorePanel->MarkForDeletion();
	}
	g_StorePanel = vgui::SETUP_PANEL( new CStorePanel( NULL ) );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CStorePanel	*CPortal2EconUI::OpenStorePanel( int iItemDef, bool bAddToCart )
{
	// Make sure we've got the appropriate connections to Steam
	if ( !steamapicontext || !steamapicontext->SteamUtils() )
	{
		OpenStoreStatusDialog( NULL, "#StoreUpdate_SteamRequired", true, false );
		return NULL;
	}

	if ( !steamapicontext->SteamUtils()->IsOverlayEnabled() )
	{
		OpenStoreStatusDialog( NULL, "#StoreUpdate_OverlayRequired", true, false );
		return NULL;
	}

	if ( !CStorePanel::IsPricesheetLoaded() )
	{
		OpenStoreStatusDialog( NULL, "#StoreUpdate_Loading", false, false );

		CStorePanel::SetShouldShowWarnings( true );
		CStorePanel::RequestPricesheet();
		return NULL;
	}

	if ( !g_StorePanel )
		return NULL;

	engine->ClientCmd_Unrestricted( "gameui_activate" );

	if ( iItemDef )
	{
		g_StorePanel->StartAtItemDef( iItemDef, bAddToCart );
	}

	g_StorePanel->ShowPanel( true );

	return g_StorePanel;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CStorePanel	*CPortal2EconUI::GetStorePanel( void )
{
	return g_StorePanel;	
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void Open_EconUI( const CCommand &args )
{
	EconUI()->OpenEconUI();
}
ConCommand open_econui( "open_econui", Open_EconUI );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void Open_EconUIBackpack( const CCommand &args )
{
	EconUI()->OpenEconUI( ECONUI_BACKPACK );	
}
ConCommand open_econui_backpack( "open_econui_backpack", Open_EconUIBackpack, "Open the backpack.", FCVAR_NONE );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void Open_EconUICrafting( const CCommand &args )
{
	EconUI()->OpenEconUI( ECONUI_CRAFTING );	
}
ConCommand open_econui_crafting( "open_econui_crafting", Open_EconUICrafting, "Open the crafting screen.", FCVAR_NONE );

DECLARE_BUILD_FACTORY( CPortal2StyledBackgroundPanel );
extern const char *g_TileImageNames[BaseModUI::MAX_MENU_TILES];

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPortal2StyledBackgroundPanel::CPortal2StyledBackgroundPanel(Panel *parent, const char *panelName) : vgui::EditablePanel( parent, panelName )
{
	m_flTileWidth = 0;
	m_flTileHeight = 0;

	COMPILE_TIME_ASSERT( ARRAYSIZE( g_TileImageNames ) == ARRAYSIZE( m_nTileImageId ) );
	for ( int i = 0; i < ARRAYSIZE( m_nTileImageId ); i++ )
	{
		m_nTileImageId[i] = -1;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2StyledBackgroundPanel::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	vgui::IScheme *pBaseModScheme = vgui::scheme()->GetIScheme( BaseModUI::CBaseModPanel::GetSingleton().GetScheme() );

	int screenwide, screentall;
	vgui::surface()->GetScreenSize( screenwide, screentall );
	int proH, proW;
	vgui::surface()->GetProportionalBase( proW, proH );
	double scale = (double)screentall / (double)proH;

	m_flTileWidth = atoi( pBaseModScheme->GetResourceString( "Dialog.TileWidth" )) * scale;
	m_flTileHeight = atoi( pBaseModScheme->GetResourceString( "Dialog.TileHeight" )) * scale;

	for ( int i = 0; i < ARRAYSIZE( m_nTileImageId ); i++ )
	{
		m_nTileImageId[i] = BaseModUI::CBaseModPanel::GetSingleton().GetImageId( g_TileImageNames[i] );
	}

	SetPaintBackgroundEnabled( true );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2StyledBackgroundPanel::PaintTraverse(bool Repaint, bool allowForce )
{
	BaseClass::PaintTraverse( Repaint, allowForce );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortal2StyledBackgroundPanel::PaintBackground( void )
{
	int wide;
	int tall;
	GetSize( wide, tall );

	int xpos, ypos;
	GetPos( xpos, ypos );

	if ( !m_flTileWidth || !m_flTileHeight )
		return;

	vgui::surface()->DrawSetColor( Color( 255, 255, 255, 255 ) );

	int x = 0;
	int y = 0;
	int xSteps = 0;
	int ySteps = 0;

	for ( ySteps = 0; y < tall; ySteps++ )
	{
		x = 0;
		y = (ySteps * m_flTileHeight);

		for ( xSteps = 0; x < wide; xSteps++ )
		{
			x = (xSteps * m_flTileWidth);

			if ( !y && m_nTitleWide && x >= m_nTitleWide )
				break;

			// select the tile texture
			int nTexture;
			if ( !y )
			{
				if ( !x )
					nTexture = BaseModUI::MT_TOP_LEFT;
				else if ( x + m_flTileWidth < wide && !m_nTitleWide )
					nTexture = BaseModUI::MT_TOP;
				else if ( x + m_flTileWidth < wide && x + m_flTileWidth < m_nTitleWide )
					nTexture = BaseModUI::MT_TOP;
				else
					nTexture = BaseModUI::MT_TOP_RIGHT;
			}
			else if ( y < tall - m_flTileHeight )
			{
				if ( !x )
					nTexture = BaseModUI::MT_LEFT;
				else if ( x + m_flTileWidth < wide )
				{
					if ( y == m_flTileHeight && m_nTitleWide && x >= m_nTitleWide )
						nTexture = BaseModUI::MT_TOP;
					else if ( y == m_flTileHeight && m_nTitleWide && x + m_flTileWidth >= m_nTitleWide )
						nTexture = BaseModUI::MT_INTERIOR_ALT;
					else
						nTexture = BaseModUI::MT_INTERIOR;
				}
				else
				{
					if ( y == m_flTileHeight && m_nTitleWide && x > m_nTitleWide )
						nTexture = BaseModUI::MT_TOP_RIGHT;
					else
						nTexture = BaseModUI::MT_RIGHT;
				}
			}
			else
			{
				if ( !x )
					nTexture = BaseModUI::MT_BOTTOM_LEFT;
				else if ( x + m_flTileWidth < wide )
					nTexture = BaseModUI::MT_BOTTOM;
				else
					nTexture = BaseModUI::MT_BOTTOM_RIGHT;
			}

			vgui::surface()->DrawSetTexture( m_nTileImageId[nTexture] );
			vgui::surface()->DrawTexturedSubRect( x, y, x + ceil(m_flTileWidth), y + ceil(m_flTileHeight), 0, 0, 1, 1 );
		}
	}
}
