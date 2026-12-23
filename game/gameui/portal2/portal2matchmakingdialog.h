//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PORTAL2MATCHMAKINGDIALOG_H
#define PORTAL2MATCHMAKINGDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/frame.h"
#include "vgui_controls/PanelListPanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/tgaimagepanel.h"
#include "tier1/KeyValues.h"
#include "matchmaking/imatchframework.h"

struct GameInfo_t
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
class CPortal2MatchmakingDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE ( CPortal2MatchmakingDialog, vgui::Frame );

public:
	CPortal2MatchmakingDialog( vgui::Panel *parent );
	~CPortal2MatchmakingDialog();
//ValveGames/main/game/portal2/resource/UI/portal2matchmakingdialog.res
	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void OnCommand( const char* command );

	virtual void UpdateGameDialogInfo( void );
	virtual void PerformLayout( void );
	void UpdateGameList( void );
	virtual void OnThink();

	void OpenLobby( bool bIsMatchHost );

	vgui::PanelListPanel	*m_pGameList;
	vgui::ImagePanel		*m_pListBG;

	CUtlLinkedList<GameInfo_t> m_FoundGames;

	vgui::DHANDLE<vgui::Frame>	m_hLobby;
};

//////////////////////////////////////////////////////////////////////////
// Individual item panel, displaying games we can join
class CPortal2MatchmakingDialogItemPanel : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CPortal2MatchmakingDialogItemPanel, vgui::EditablePanel );

public:
	CPortal2MatchmakingDialogItemPanel( vgui::PanelListPanel *parent, const char* name, int iListItemID );
	~CPortal2MatchmakingDialogItemPanel();

	virtual void ApplySchemeSettings( IScheme *pScheme );
	void UpdateGameInfo( IScheme *pScheme );

	void PreloadResourceFile( void );
	void SetGameInfo( const GameInfo_t *pInfo );
	const GameInfo_t *GetGameInfo( void );
	//virtual void OnMousePressed(MouseCode code);
	virtual void OnMouseDoublePressed(MouseCode code);
	//virtual void OnCursorEntered();

private:
	vgui::PanelListPanel *m_pParent;
	vgui::IScheme			*m_pSchemeSettings;
	vgui::Label *m_pGameNameLabel;
	vgui::Label *m_pGameDescLabel;

	const GameInfo_t *m_pInfo;

	int m_iListItemID;
};

#endif // PORTAL2MATCHMAKINGDIALOG_H
