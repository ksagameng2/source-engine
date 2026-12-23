//===== Copyright  Valve Corporation, All rights reserved. ======//
//
//  Portal leaderboard graph panel
//
//================================================================//
#ifndef PORTAL_LEADERBOARD_GRAPH_PANEL_H
#define PORTAL_LEADERBOARD_GRAPH_PANEL_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/editablepanel.h>

#include "splinegraphpanel.h"
#include "portal2_leaderboard.h"

namespace vgui
{
	class Label;
	class ImagePanel;
};

class CPortalLeaderboardGraphPanel : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CPortalLeaderboardGraphPanel, vgui::EditablePanel );
public:
	CPortalLeaderboardGraphPanel( vgui::Panel *parent, const char *name, LeaderboardType graphType );
	~CPortalLeaderboardGraphPanel();

	// vgui overrides for rounded corner background
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void PerformLayout();

	void SetPlayerScore( int nScore );

	void UpdateGraph( CPortalLeaderboard* pLeaderboard, LeaderboardType type );

	void ClearData();

	void UpdateStickman( void );

private:
	void InitFriendGraph( uint32 unMin, uint32 unMax, uint32 unEntries, const uint32* pData, uint32 unDataCount );
	void InitGlobalGraph( uint32 unMin, uint32 unMax, uint32 unEntries, const uint32* pData, uint32 unDataCount );
	void SetMinScoreText( int nMinScore, LeaderboardType type );
	void SetMaxScoreText( int nMaxScore, LeaderboardType type );

private:
	SplineGraphPanel *m_pFriendGraph;
	SplineGraphPanel *m_pGlobalGraph;

	vgui::Label	*m_pMinScoreText;
	vgui::Label	*m_pMaxScoreText;

	vgui::ImagePanel *m_pYourPositionImage;

	int m_nPlayerScore;
	int m_nMinScore;
	int m_nMaxScore;

	LeaderboardType m_GraphType;

	CPanelAnimationVarAliasType( int, m_nXOffset, "x_offset", "20", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_nYOffset, "y_offset", "20", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_nTextYOffset, "text_y_offset", "10", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_nTextXOffset, "text_x_offset", "10", "proportional_int" );
};

const char* ScoreToString( int score, LeaderboardType type, bool bMilliseconds = true );

#endif // PORTAL_LEADERBOARD_GRAPH_PANEL_H
