//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef DOTAMATCHMAKINGDIALOG_H
#define DOTAMATCHMAKINGDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/frame.h"
#include "vgui_controls/PanelListPanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/tgaimagepanel.h"
#include "tier1/KeyValues.h"
#include "matchmaking/imatchframework.h"

struct DOTAGameInfo_t
{
	wchar_t szGameName[128];
	wchar_t szGameDescription[256];
	XUID iFriendXUID;
	bool bSweepExists;

	void SetGameName( const wchar_t *szName );
	void SetGameName( const char *szName );
	void SetGameDescription( const wchar_t *szDescription );
	void SetGameDescription( const char *szDescription );
};


//////////////////////////////////////////////////////////////////////////// 
// PC version
//////////////////////////////////////////////////////////////////////////
class CDOTAMatchmakingDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE ( CDOTAMatchmakingDialog, vgui::Frame );

public:
	CDOTAMatchmakingDialog( vgui::Panel *parent );
	~CDOTAMatchmakingDialog();

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void OnCommand( const char* command );

	virtual void UpdateGameDialogInfo( void );
	virtual void PerformLayout( void );
	void UpdateGameList( void );
	virtual void OnThink();

	void OpenLobby( bool bIsMatchHost );

	vgui::PanelListPanel	*m_pGameList;
	vgui::ImagePanel		*m_pListBG;

	CUtlLinkedList<DOTAGameInfo_t> m_FoundGames;

	vgui::DHANDLE<vgui::Frame>	m_hLobby;
};

//////////////////////////////////////////////////////////////////////////
// Individual item panel, displaying games we can join
class CDOTAMatchmakingDialogItemPanel : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CDOTAMatchmakingDialogItemPanel, vgui::EditablePanel );

public:
	CDOTAMatchmakingDialogItemPanel( vgui::PanelListPanel *parent, const char* name, int iListItemID );
	~CDOTAMatchmakingDialogItemPanel();

	virtual void ApplySchemeSettings( IScheme *pScheme );
	void UpdateGameInfo( IScheme *pScheme );

	void PreloadResourceFile( void );
	void SetGameInfo( const DOTAGameInfo_t *pInfo );
	const DOTAGameInfo_t *GetGameInfo( void );
	//virtual void OnMousePressed(MouseCode code);
	virtual void OnMouseDoublePressed(MouseCode code);
	//virtual void OnCursorEntered();

private:
	vgui::PanelListPanel *m_pParent;
	vgui::IScheme			*m_pSchemeSettings;
	vgui::Label *m_pGameNameLabel;
	vgui::Label *m_pGameDescLabel;

	const DOTAGameInfo_t *m_pInfo;

	int m_iListItemID;
};

#endif // DOTAMATCHMAKINGDIALOG_H
