//========= Copyright © 1996-2006, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PORTAL2_ECON_UI_H
#define PORTAL2_ECON_UI_H
#ifdef _WIN32
#pragma once
#endif

#include "econ_ui.h"
#include "vgui_controls/frame.h"
#include "gameeventlistener.h"
#include "backpack_panel.h"
#include "portal2_item_inventory.h"
#include "gameui/portal2/basemodpanel.h"
#include "gameui/portal2/basemodframe.h"

class CPortalPlayerModelPanel;

#define	NUM_LOADOUT_ITEM_PANELS			((P2BOT_NUMBOTS-1) * LOADOUT_POSITION_COUNT)

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CPortal2EconUI : public vgui::Frame, public IEconRootUI, public CGameEventListener
{
	DECLARE_CLASS_SIMPLE( CPortal2EconUI, vgui::Frame );
public:
	CPortal2EconUI( vgui::Panel *parent );
	virtual ~CPortal2EconUI();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void ApplySettings( KeyValues *inResourceData );
	virtual void PerformLayout( void );
	virtual void OnCommand( const char *command );
	virtual void ShowPanel( bool bShow );
	virtual void OnKeyCodePressed(vgui::KeyCode code);
	virtual void PostChildPaint();

	void		 SetCheckForRoomOnExit( bool bCheck ) { m_bCheckForRoomOnExit = bCheck; }

	void		 FireGameEvent( IGameEvent *event );
	
	//---------------------------------------
	// IEconRootUI
	virtual IEconRootUI	*OpenEconUI( int iDirectToPage = 0, bool bCheckForInventorySpaceOnExit = false );
	virtual void		CloseEconUI( void );
	virtual bool		IsUIPanelVisible( EconBaseUIPanels_t iPanel );
	virtual void		SetPreventClosure( bool bPrevent ) { m_bPreventClosure = bPrevent; }

	// Sub panel access.
	// These are panels that are parented to the root EconUI.
	virtual CBackpackPanel *GetBackpackPanel( void ) { return m_pBackpackPanel; }
	virtual CCraftingPanel *GetCraftingPanel( void ) { return NULL; }

	// Gamestats access
	virtual void		Gamestats_ItemTransaction( int eventID, CEconItemView *item, const char *pszReason = NULL, int iQuality = 0 ) { return; }
	virtual void		Gamestats_Store( int eventID, CEconItemView* item=NULL, const char* panelName=NULL, 
		int classId=0, const cart_item_t* in_cartItem=NULL, int in_checkoutAttempts=0, const char* storeError=NULL, int in_totalPrice=0, int in_currencyCode=0 ) { return; }
	virtual void		SetExperimentValue( uint64 experimentValue ) { return; }

	// Open separate economy panels (they're not parented to the root EconUI)
	// This is here so that games can customize the implementation of these panels.
	CItemPickupPanel	*OpenItemPickupPanel( void );
	CItemDiscardPanel	*OpenItemDiscardPanel( void );

	// Store
	virtual void		CreateStorePanel( void );
	virtual CStorePanel	*OpenStorePanel( int iItemDef, bool bAddToCart );
	virtual CStorePanel	*GetStorePanel( void );

	//---------------------------------------
	// Loadout panel handling. Portal 2's Loadout screen is embedded directly in the root UI
	virtual void		AddNewItemPanel( int iPanelIndex );
	MESSAGE_FUNC_PTR( OnItemPanelEntered, "ItemPanelEntered", panel );
	MESSAGE_FUNC_PTR( OnItemPanelExited, "ItemPanelExited", panel );
	MESSAGE_FUNC_PTR( OnItemPanelMouseReleased, "ItemPanelMouseReleased", panel );
	MESSAGE_FUNC_PARAMS( OnSelectionReturned, "SelectionReturned", data );
	void				OnCancelSelection( void );
	void				SetSelectionPanel( Panel* pPanel ) { m_pSelectionPanel = pPanel; }

	void				HideMouseOverPanel( void );
	CItemModelPanel		*GetMouseOverPanel( void ) { return m_pMouseOverItemPanel; }
	virtual void		UpdateModelPanels( void );
	virtual void		SetBorderForItem( CItemModelPanel *pItemPanel, bool bMouseOver );
	virtual bool		IsIgnoringItemPanelEnters( void ) { return false; }

	// When the root UI is closed, send an "EconUIClosed" message to pListener.
	virtual void		AddPanelCloseListener( vgui::Panel *pListener ) {}

	// The panel at which we want back to actually close the UI - defaults to the root panel - a negative value can be passed in for class loadout panels
	virtual void		SetClosePanel( int iPanel ) {}

	// Call this to set which team the class loadout should display
	virtual void		SetDefaultTeam( int iTeam ) {}

protected:
	void				OpenSubPanel( EconBaseUIPanels_t nPanel );
	void				UpdateSubPanelVisibility( void );
	void				OpenTradingStartDialog( void );
	void				UpdatePlayerModelPanelItems( void );

private:

	bool				m_bPreventClosure;
	bool				m_bCheckForRoomOnExit;
	EconBaseUIPanels_t	m_nVisiblePanel;

	CBackpackPanel			*m_pBackpackPanel;

	//---------------------------------------
	// Portal 2's Loadout screen is embedded directly in the root UI
	CPortalPlayerModelPanel			*m_pPlayerModelPanels[P2BOT_NUMBOTS];
	CUtlVector<CItemModelPanel*>	m_pItemModelPanels;
	KeyValues						*m_pItemModelPanelKVs;
	bool							m_bReapplyItemKVs;
	CItemModelPanel					*m_pMouseOverItemPanel;
	CItemModelPanelToolTip			*m_pMouseOverTooltip;
	CItemModelPanel					*m_pItemPanelBeingMousedOver;
	Panel							*m_pSelectionPanel;
	int								m_iSelectingForBot;
	int								m_iSelectingForSlot;
	float							m_flFadeInStartTime;
	CExLabel						*m_pItemManagementLabel;
	vgui::ImagePanel				*m_pEnrichmentImage;

	CPanelAnimationVarAliasType( int, m_iItemXPosOffcenterA, "item_xpos_offcenter_a", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iItemXPosOffcenterB, "item_xpos_offcenter_b", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iItemYPos, "item_ypos", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iItemYDelta, "item_ydelta", "0", "proportional_int" );
};


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CPortal2StyledBackgroundPanel : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CPortal2StyledBackgroundPanel, vgui::EditablePanel );
public:
	CPortal2StyledBackgroundPanel(Panel *parent, const char *panelName);

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void	PaintTraverse(bool Repaint, bool allowForce = true);
	virtual void	PaintBackground( void );

private:
	CPanelAnimationVarAliasType( int, m_nTitleWide, "title_wide", "100", "proportional_int" );
	float			m_flTileWidth;
	float			m_flTileHeight;
	int				m_nTileImageId[BaseModUI::MAX_MENU_TILES];
};

#endif // PORTAL2_ECON_UI_H
