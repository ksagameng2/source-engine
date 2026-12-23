//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef DOTAMATCHMAKINGLOBBY_H
#define DOTAMATCHMAKINGLOBBY_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/frame.h"
#include "vgui_controls/PanelListPanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/tgaimagepanel.h"
#include "tier1/KeyValues.h"
#include "matchmaking/imatchframework.h"

class CGameLobbyChatHistory;

//////////////////////////////////////////////////////////////////////////// 
// PC version
//////////////////////////////////////////////////////////////////////////
class CDOTAMatchmakingLobby : public vgui::Frame, IMatchEventsSink
{
	DECLARE_CLASS_SIMPLE ( CDOTAMatchmakingLobby, vgui::Frame );

public:
	CDOTAMatchmakingLobby( vgui::Panel *parent );
	~CDOTAMatchmakingLobby();

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void PerformLayout( void );
	virtual void OnThink();
	MESSAGE_FUNC_PARAMS( OnTextChanged, "TextChanged", data );
	void SetIsMatchHost( bool bIsHost );
	
	void UpdatePlayerList( vgui::PanelListPanel *pPlayerList, const char *szTeam );
	void AssignNewPlayers( void );

	KeyValues *GetPlayerKeyByXUID( XUID iPlayerID );
	
	virtual void OnEvent( KeyValues *pEvent );
	virtual void OnCommand( const char* command );

	vgui::PanelListPanel	*m_pPlayerListGood;
	vgui::PanelListPanel	*m_pPlayerListBad;
	vgui::ImagePanel		*m_pListBG;
	vgui::ComboBox			*m_pModeSelectorCombo;
	vgui::ComboBox			*m_pMaxPlayersCombo;
	CGameLobbyChatHistory	*m_pChatHistory;
	bool					m_bIsMatchHost;
	int						m_iCurrentModeMaxPlayers;
	bool					m_bUpdateMaxPlayers;
	bool					m_bUpdateModeSettings;
	bool					m_bReceivedSessionReady;
	bool					m_bInGame;

	int						m_iCountdown;
	float					m_fCountdownLastTick;

	KeyValues				*m_pLastChatPlayerKey;
};

//////////////////////////////////////////////////////////////////////////
// Individual item panel, displaying games we can join
class CDOTAMatchmakingLobbyPlayer : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CDOTAMatchmakingLobbyPlayer, vgui::EditablePanel );

public:
	CDOTAMatchmakingLobbyPlayer( vgui::PanelListPanel *parent, const char* name, int iListItemID );
	~CDOTAMatchmakingLobbyPlayer();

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

#endif // DOTAMATCHMAKINGLOBBY_H
