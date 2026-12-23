//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PORTAL2BASEPANEL_H
#define PORTAL2BASEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "BasePanel.h"

//-----------------------------------------------------------------------------
// Purpose: This is the panel at the top of the panel hierarchy for GameUI
//			It handles all the menus, background images, and loading dialogs
//-----------------------------------------------------------------------------
class CPortal2BasePanel : public CBasePanel
{
	DECLARE_CLASS_SIMPLE( CPortal2BasePanel, CBasePanel );

public:
	CPortal2BasePanel();
	virtual ~CPortal2BasePanel();

public:
	// notifications
	virtual void OnLevelLoadingStarted( const char *levelName, bool bShowProgressDialog );
	virtual void OnLevelLoadingFinished();

	// update the taskbar a frame
	virtual void RunFrame();

	// handles gameUI being shown
	virtual void OnGameUIActivated();

	virtual void CloseBaseDialogs( void );

protected:
	virtual void RunMenuCommand( const char *command );

private:
	void OnOpenPortal2MatchmakingDialog();

	vgui::DHANDLE<vgui::Frame> m_hPortal2MatchmakingDialog;
};


#endif // PORTAL2BASEPANEL_H
