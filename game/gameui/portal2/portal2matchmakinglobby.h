//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PORTAL2MATCHMAKINGLOBBY_H
#define PORTAL2MATCHMAKINGLOBBY_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/frame.h"
#include "vgui_controls/PanelListPanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/tgaimagepanel.h"
#include "tier1/KeyValues.h"
#include "matchmaking/imatchframework.h"


//////////////////////////////////////////////////////////////////////////// 
// PC version
//////////////////////////////////////////////////////////////////////////
class CPortal2MatchmakingLobby : public vgui::Frame, IMatchEventsSink
{
	DECLARE_CLASS_SIMPLE ( CPortal2MatchmakingLobby, vgui::Frame );

public:
	CPortal2MatchmakingLobby( vgui::Panel *parent );
	~CPortal2MatchmakingLobby();

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void PerformLayout( void );
	virtual void OnThink();
	MESSAGE_FUNC_PARAMS( OnTextChanged, "TextChanged", data );
	void SetIsMatchHost( bool bIsHost );
	
	void UpdatePlayerList( void );
	
	virtual void OnEvent( KeyValues *pEvent );
	virtual void OnCommand( const char* command );

	vgui::PanelListPanel	*m_pPlayerList;
	vgui::ImagePanel		*m_pListBG;
	vgui::ComboBox			*m_pModeSelectorCombo;
	vgui::ComboBox			*m_pMaxPlayersCombo;
	bool					m_bIsMatchHost;
	int						m_iCurrentModeMaxPlayers;
	bool					m_bUpdateMaxPlayers;
	bool					m_bUpdateModeSettings;
	bool					m_bReceivedSessionReady;
	bool					m_bInGame;
};

//////////////////////////////////////////////////////////////////////////
// Individual item panel, displaying games we can join
class CPortal2MatchmakingLobbyPlayer : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CPortal2MatchmakingLobbyPlayer, vgui::EditablePanel );

public:
	CPortal2MatchmakingLobbyPlayer( vgui::PanelListPanel *parent, const char* name, int iListItemID );
	~CPortal2MatchmakingLobbyPlayer();

	virtual void ApplySchemeSettings( IScheme *pScheme );
	void UpdatePlayerInfo( IScheme *pScheme );

	void PreloadResourceFile( void );
	void SetPlayerName( const wchar_t *szName );
	void SetPlayerName( const char *szName );

private:
	vgui::PanelListPanel *m_pParent;
	vgui::IScheme			*m_pSchemeSettings;
	vgui::Label *m_pPlayerNameLabel;
	wchar_t m_szPlayerName[64];

	int m_iListItemID;
};

#endif // PORTAL2MATCHMAKINGLOBBY_H
