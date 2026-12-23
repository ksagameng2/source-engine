//========= Copyright © 1996-2006, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PORTAL_PLAYERMODELPANEL_H
#define PORTAL_PLAYERMODELPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "basemodel_panel.h"
#include "portal2_item_inventory.h"

// A model panel that knows how to imitate a Portal player, including wielding/wearing unlockable items.
class CPortalPlayerModelPanel : public CBaseModelPanel
{
	DECLARE_CLASS_SIMPLE( CPortalPlayerModelPanel, CBaseModelPanel );
public:
	CPortalPlayerModelPanel( vgui::Panel *pParent, const char *pName );

	void	ApplySettings( KeyValues *inResourceData );

	void	SetToBot( int iBot );
	bool	HoldItemInSlot( int iSlot );
	bool	HoldItem( int iItemNumber );
	void	HoldFirstValidItem( void );

	int		AddCarriedItem( CEconItemView *pItem );
	void	ClearCarriedItems( void );

	CUtlVector<CEconItemView> &GetCarriedItems() { return m_ItemsToCarry; }
	int		GetNumCarriedItems() const { return m_ItemsToCarry.Count(); }

	void	SetTeam( int iTeam );
	int		GetTeam( void ) { return m_iTeam; }

	void	SetStyle( int iStyle );
	int		GetStyle( void ) { return m_iStyle; }

	void	ToggleZoom( int iClass );
	bool	IsZoomed() const { return m_bZoomedToHead; }

	virtual void	OnMouseDoublePressed( vgui::MouseCode code );

private:
	void	EquipAllWearables( void );
	void	EquipItem( CEconItemView *pItem );
	bool	UpdateHeldItem( int iDesiredSlot );
	void	SwitchHeldItemTo( CEconItemView *pItem );
	void	UpdateWeaponBodygroups( void );
	void	UpdateHiddenBodyGroups( CEconItemView* pItem, int iState );
	CEconItemView *GetItemInSlot( int iSlot );

	void	FinishAttachAdditionalModel( const char *pMDLName, CEconItemView *pItem );
	void	RemoveAdditionalModels( void );

private:
	int				m_iBot;
	int				m_iCurrentSlotIndex;
	CUtlVector<CEconItemView>	m_ItemsToCarry;		// Items that our player should be seen carrying

	int				m_nBody;
	int				m_iTeam;		// Not used in Portal, but here for TF2 items
	int				m_iStyle;
	bool			m_bZoomedToHead;

	MDLHandle_t		m_MergeMDL;

	CEconItemView *pHeldItem;
};

#endif // PORTAL_PLAYERMODELPANEL_H
