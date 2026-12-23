//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef DOTABASEPANEL_H
#define DOTABASEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "BasePanel.h"

//-----------------------------------------------------------------------------
// Purpose: This is the panel at the top of the panel hierarchy for GameUI
//			It handles all the menus, background images, and loading dialogs
//-----------------------------------------------------------------------------
class CDOTABasePanel : public CBasePanel
{
	DECLARE_CLASS_SIMPLE( CDOTABasePanel, CBasePanel );

public:
	CDOTABasePanel();
	virtual ~CDOTABasePanel();

public:
	// notifications
	virtual void OnLevelLoadingFinished();

	// update the taskbar a frame
	virtual void RunFrame();

	// handles gameUI being shown
	virtual void OnGameUIActivated();

	virtual void CloseBaseDialogs( void );

protected:
	virtual void RunMenuCommand( const char *command );

private:
	void OnOpenDOTAMatchmakingDialog();

	vgui::DHANDLE<vgui::Frame> m_hDOTAMatchmakingDialog;

};


#endif // DOTABASEPANEL_H
