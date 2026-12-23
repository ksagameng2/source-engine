//========= Copyright © 1996-2006, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PORTAL2_ITEM_SELECTION_PANEL_H
#define PORTAL2_ITEM_SELECTION_PANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/editablepanel.h"
#include "econ_controls.h"
#include "vgui_controls/scrollableeditablepanel.h"

class CItemModelPanel;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CPortalItemSelectionPanel : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CPortalItemSelectionPanel, vgui::EditablePanel );
public:
	CPortalItemSelectionPanel(Panel *parent, int iBot, int iSlot);
	virtual ~CPortalItemSelectionPanel();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void ApplySettings( KeyValues *inResourceData );
	virtual void PerformLayout( void );
	virtual void OnCommand( const char *command );
	virtual void OnClose( void );

	MESSAGE_FUNC_PARAMS( OnButtonChecked, "CheckButtonChecked", pData );

	void		 UpdateModelPanels( void );
	void		 SetButtonToItem( int iButton, CEconItemView *pItem );

private:
	int								m_iBot;			// Bot we're selecting an item for
	int								m_iSlot;		// Slot on the player that we're selecting an item for
	int								m_iSelected;	// Slot that the player has currently selected

	vgui::EditablePanel				*m_pItemContainer;
	vgui::ScrollableEditablePanel	*m_pItemContainerScroller;
	CUtlVector<CExButton*>			m_vecEquipButtons;
	KeyValues						*m_pButtonKV;
	vgui::Label						*m_pItemSlotLabel;
	vgui::Label						*m_pEquipYourClassLabel;
	vgui::ImagePanel				*m_pCurrentlyEquippedImage;
	vgui::Label						*m_pNoItemsToEquipLabel;
	vgui::CheckButton				*m_pShowDuplicateItemsCheckbox;

	KeyValues						*m_pItemKV;
	CUtlVector<CItemModelPanel	*>	m_vecItemPanels;

	KeyValues						*m_pEquipLabelKV;

	CPanelAnimationVarAliasType( int, m_iItemPanelXPos, "itempanel_xpos", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iItemPanelYDelta, "itempanel_ydelta", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iButtonXPos, "button_xpos", "0", "proportional_int" );
};

#endif // PORTAL2_ITEM_SELECTION_PANEL_H
