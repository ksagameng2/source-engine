//========= Copyright © 2011, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PORTAL2_STORE_PREVIEW_ITEM_H
#define PORTAL2_STORE_PREVIEW_ITEM_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/panel.h>
#include "store/store_preview_item.h"

class CPortalPlayerModelPanel;
class CStorePreviewClassIcon;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CPortalStorePreviewItemPanel : public CStorePreviewItemPanel
{
	DECLARE_CLASS_SIMPLE( CPortalStorePreviewItemPanel, CStorePreviewItemPanel );
public:
	CPortalStorePreviewItemPanel( vgui::Panel *pParent, const char *pResFile, const char *pPanelName, CStorePage *pOwner );

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void OnCommand( const char *command );
	virtual void PerformLayout( void );
	virtual void OnTick( void );

	virtual void	PreviewItem( int iClass, item_definition_index_t iItemDef, const econ_store_entry_t* pEntry=NULL ) OVERRIDE;
	virtual void	SetState( preview_state_t iState );

	MESSAGE_FUNC_PARAMS( OnClassIconSelected, "ClassIconSelected", data );
	MESSAGE_FUNC( OnHideClassIconMouseover, "HideClassIconMouseover" );
	MESSAGE_FUNC_PARAMS( OnShowClassIconMouseover, "ShowClassIconMouseover", data );

private:
	void			UpdateModelPanel( void );
	void			SetPlayerModelVisible( bool bVisible );
	void			UpdatePlayerModelButtons( void );
	void			UpdateNextStyleButton( void );
	void			UpdateZoomButton( void );
	void			UpdateTeamButton( void );
	void			UpdatePaintButton( void );
	virtual void	UpdateIcons( void );

	void			CyclePaint( void );
	void			CycleStyle( void );
	void			ResetHandles( void );

private:
	vgui::Label					*m_pClassIconMouseoverLabel;
	vgui::DHANDLE<CPortalPlayerModelPanel>	m_pPlayerModelPanel;
	CUtlVector<CStorePreviewClassIcon*>	m_pClassIcons;

	int							m_iCurrentClass;
	int							m_iCurrentHeldItem;
	int							m_iPaint;

	CExButton					*m_pRotRightButton;
	CExButton					*m_pRotLeftButton;
	CExButton					*m_pNextWeaponButton;
	CExButton					*m_pNextStyleButton;
	CExButton					*m_pZoomButton;
	CExButton					*m_pTeamButton;
	CExButton					*m_pPaintButton;
	vgui::Label					*m_pPaintNameLabel;
	vgui::Label					*m_pStyleNameLabel;
};

#endif // PORTAL2_STORE_PREVIEW_ITEM_H
