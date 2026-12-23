//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PORTALCLIENTSCOREBOARDDIALOG_H
#define PORTALCLIENTSCOREBOARDDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include <clientscoreboarddialog.h>

//-----------------------------------------------------------------------------
// Purpose: Game ScoreBoard
//-----------------------------------------------------------------------------
class CPortalClientScoreBoardDialog : public CClientScoreBoardDialog
{
private:
	DECLARE_CLASS_SIMPLE( CPortalClientScoreBoardDialog, CClientScoreBoardDialog );
	
public:
	CPortalClientScoreBoardDialog( IViewPort *pViewPort );
	~CPortalClientScoreBoardDialog();

	virtual void Reset();
	virtual void Update();

	// vgui overrides for rounded corner background
	virtual void PaintBackground();
	virtual void PaintBorder();
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

private:
	void InitPlayerList( vgui::SectionedListPanel *pPlayerList, int teamNumber );
	void UpdateTeamInfo();
	void UpdatePlayerList();
	void UpdateSpectatorList();
	bool GetPlayerScoreInfo( int playerIndex, KeyValues *outPlayerInfo );
	
	bool ShouldShowAsSpectator( int iPlayerIndex );
	virtual void FireGameEvent( IGameEvent *event );

	static bool PortalPlayerSortFunc( vgui::SectionedListPanel *list, int itemID1, int itemID2 );

	// rounded corners
	Color					 m_bgColor;
	Color					 m_borderColor;

	// player lists
	vgui::SectionedListPanel *m_pPlayerListT;
	vgui::SectionedListPanel *m_pPlayerListCT;

	vgui::Label	*m_pPlayerCountLabel_T;
	vgui::Label	*m_pScoreLabel_T;
	vgui::Label	*m_pPingLabel_T;
	vgui::Label	*m_pPlayerCountLabel_CT;
	vgui::Label	*m_pScoreLabel_CT;
	vgui::Label	*m_pPingLabel_CT;
};


#endif // PORTALCLIENTSCOREBOARDDIALOG_H
