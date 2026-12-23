//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#ifndef HUD_VS_SCORE_PANEL
#define HUD_VS_SCORE_PANEL
#ifdef _WIN32
#pragma once
#endif

#include "hudelement.h"
#include <vgui_controls/editablepanel.h>
#include "vs_game_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CHUDVSScorePanel : public CHudElement, public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHUDVSScorePanel, vgui::EditablePanel );
public:
	CHUDVSScorePanel( const char *pElementName );

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void Paint( void );
	virtual bool ShouldDraw( void );
	virtual void PerformLayout( void );
	virtual void OnTick( void );

	void SetScorePanelEnable( bool bEnable );
	void SetScores( int nBlueScore, int nOrangeScore, int nBlueRounds, int nOrangeRounds );

	void SetGameWinner( VSGameWinner winner );
	void SetGameRules( float flTime, string_t strGameDescription, int m_nRoundsToWin );
	void StartGame( bool bDoCountdown );
	void RoundEnd( VSGameWinner winner );

private:
	void ResetScorePanel( void );
	void UpdateTimerLabel( void );
	void DisplayScores( void );

	vgui::Label *m_pBlueTeamLabel;
	vgui::Label *m_pOrangeTeamLabel;
	vgui::Label *m_pBlueScoreLabel;
	vgui::Label *m_pOrangeScoreLabel;
	vgui::Label *m_pWinnerLabel;
	vgui::Label *m_pGameDescriptionLabel;
	vgui::Label *m_pCountdownLabel;
	vgui::Label *m_pTimerLabel;
	vgui::Label *m_pBlueRoundsLabel;
	vgui::Label *m_pOrangeRoundsLabel;

	float m_flRoundTime;
	float m_flTimerDuration;
	float m_flLastUpdateTime;
	float m_flLastFlashTime;
	float m_flGameStartTime;
	bool m_bFlashIn;
	bool m_bInCountdown;
	int m_nRoundsToWin;

	bool m_bEnabled;
};

#endif //HUD_VS_SCORE_PANEL
