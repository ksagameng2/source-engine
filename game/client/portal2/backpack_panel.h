//========= Copyright � 1996-2006, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef BACKPACK_PANEL_H
#define BACKPACK_PANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "base_loadout_panel.h"

#define BACKPACK_SLOTS_PER_PAGE		50
#define BACKPACK_ROWS				5
#define BACKPACK_COLUMNS			(BACKPACK_SLOTS_PER_PAGE / BACKPACK_ROWS)

//-----------------------------------------------------------------------------
// An inventory screen that handles displaying the backpack
//-----------------------------------------------------------------------------
class CBackpackPanel : public CBaseLoadoutPanel
{
	DECLARE_CLASS_SIMPLE( CBackpackPanel, CBaseLoadoutPanel );
public:
	CBackpackPanel( vgui::Panel *parent, const char *panelName );

	virtual const char *GetResFile( void ) { return "Resource/UI/econ/BackpackPanel.res"; }
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void PerformLayout( void );

	virtual void UpdateModelPanels( void );
	virtual int	 GetNumItemPanels( void ) { return BACKPACK_SLOTS_PER_PAGE; };
	virtual void OnShowPanel( bool bVisible, bool bReturningFromArmory );
	virtual void OnKeyCodeTyped(vgui::KeyCode code);
	virtual void OnKillFocus();
	virtual void PostShowPanel( bool bVisible );
	virtual bool UsesRarityControls( void ) { return true; }
	virtual bool AllowSelection( void ) { return true; }
	virtual bool AllowDragging( CItemModelPanel *panel ) { return true; }

	virtual int	 GetNumSlotsPerPage( void ) { return BACKPACK_SLOTS_PER_PAGE; }
	virtual int	 GetNumColumns( void ) { return BACKPACK_COLUMNS; }
	virtual int	 GetNumRows( void ) { return BACKPACK_ROWS; }
	virtual int	 GetNumPages( void );

	virtual void AssignItemToPanel( CItemModelPanel *pPanel, int iIndex );

	MESSAGE_FUNC_PTR( OnItemPanelMousePressed, "ItemPanelMousePressed", panel );
	MESSAGE_FUNC_PTR( OnItemPanelMouseReleased, "ItemPanelMouseReleased", panel );
	MESSAGE_FUNC_INT_INT( OnCursorMoved, "OnCursorMoved", x, y );
	MESSAGE_FUNC_INT_INT( OnItemPanelCursorMoved, "ItemPanelCursorMoved", x, y );
	MESSAGE_FUNC_PARAMS( OnConfirmDelete, "ConfirmDlgResult", data );
	MESSAGE_FUNC_PARAMS( OnTextChanged, "TextChanged", data );
	MESSAGE_FUNC_PARAMS( OnButtonChecked, "CheckButtonChecked", pData );
	MESSAGE_FUNC( OnCancelSelection, "CancelSelection" );
	virtual void OnCommand( const char *command );
	virtual void OnTick( void );

	virtual void OnMouseReleased(vgui::MouseCode code);
	virtual void OnMouseCaptureLost(); 

	virtual void OpenArmory( CEconItemView* item );

	void		 ToggleSelectBackpackItemPanel( CItemModelPanel *pPanel );
	void		 DeSelectAllBackpackItemPanels( void );

	CEconItemView* GetStyleSeletionItem() { return &m_StyleSelectionItem; }

protected:
	virtual void StartDrag( int x, int y );
	virtual void StopDrag( bool bSucceeded );
	virtual bool CanDragTo( CItemModelPanel *pItemPanel, int iPanelIndex ) { return true; }
	virtual void HandleDragTo( CItemModelPanel *pItemPanel, int iPanelIndex );
	virtual int GetBackpackPosForPanelIndex( int iPanelIndex ) { return iPanelIndex + 1 + (m_iCurrentBackpackPage * GetNumSlotsPerPage()); }
	virtual bool NeedsDerivedTickSignal( void ) { return false; }

	int			GetBackpackPositionForPanel( CItemModelPanel *pItemPanel );
	void		UpdateActionButtons( void );
	virtual const char *GetGreyOutItemPanelReason( CItemModelPanel *pItemPanel );
	virtual void	SetBorderForItem( CItemModelPanel *pItemPanel, bool bMouseOver );
	virtual bool	IsIgnoringItemPanelEnters( void ) { return m_bDragging; }
	virtual void	AddNewItemPanel( int iPanelIndex );
	virtual CItemModelPanel *GetItemPanelAtPos( int x, int y );
	virtual void	PositionItemPanel( CItemModelPanel *pPanel, int iIndex );

	void		CancelToolSelection( void );
	void		SetShowBaseItems( bool bShow );

	virtual ConVar		*GetExplanationConVar( void );
	bool				ShouldShowExplanations( void ) { return (!m_bItemsOnly && !m_bInToolSelectionMode); }

protected:
	CExButton			*m_pNextPageButton;
	CExButton			*m_pPrevPageButton;
	CExButton			*m_pShowExplanationsButton;
	vgui::Label			*m_pCurPageLabel;
	vgui::CheckButton	*m_pShowRarityCheckBox;
	vgui::CheckButton	*m_pShowBaseItemsCheckbox;
	int					m_iCurrentBackpackPage;
	CExButton			*m_pDragToNextPageButton;
	CExButton			*m_pDragToPrevPageButton;
	float				m_flPreventDragPageSwitchUntil;
	float				m_flStartExplanationsAt;

	// Dragging support
	float				m_flMouseDownTime;
	int					m_iMouseDownX;
	int					m_iMouseDownY;
	CItemModelPanel		*m_pItemDraggedFromPanel;
	int					m_iDraggedFromPage;
	bool				m_bMouseDownOnItemPanel;
	bool				m_bDragging;
	CItemModelPanel		*m_pMouseDragItemPanel;
	int					m_iDragOffsetX;
	int					m_iDragOffsetY;
	CItemModelPanel		*m_pPrevDragOverItemPanel;

	// Deletion
	CExButton			*m_pDeleteButton;
	vgui::EditablePanel *m_pConfirmDeleteDialog;

	// Tool support
	bool				m_bInToolSelectionMode;
	CEconItemView		m_ToolSelectionItem;
	CExButton			*m_pCancelToolButton;
	vgui::ScalableImagePanel *m_pToolIcon;

	CEconItemView	m_StyleSelectionItem;

	CExButton			*m_pCraftButton;

	CExButton			*m_pUseButton;		// for modifying items with tools
	CExButton			*m_pDetailsButton;
	CExButton			*m_pStyleButton;

	// base items or backpack items
	bool				m_bShowBaseItems;

	// positions of all our item panels, so we can handle drag & drop
	struct backpackitempos_t
	{
		int x,y;
	};
	CUtlVector<backpackitempos_t>	m_ItemModelPanelPos;
};

#endif // BACKPACK_PANEL_H
