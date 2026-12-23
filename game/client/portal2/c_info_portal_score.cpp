//========= Copyright © 1996-2011, Valve Corporation, All rights reserved. ============//
//
//	Keeps track of players score in competitive mp portal match
//
//=============================================================================//
#include "cbase.h"

#include "hud_vs_score_panel.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_InfoPortalScore : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_InfoPortalScore, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_InfoPortalScore( void );

	virtual void UpdateOnRemove();
	virtual void OnDataChanged( DataUpdateType_t type );
private:
	void UpdateScorePanel( void );

	int m_nBlueScore;
	int m_nBlueRounds;
	int m_nOrangeScore;
	int m_nOrangeRounds;
	int m_nRoundsToWin;
	float m_flTotalTime;

	char m_strGameDescription[MAX_PATH];

	bool m_bOldGameStarted;
	bool m_bGameStarted;

	CHUDVSScorePanel *m_pScorePanel;
};


IMPLEMENT_CLIENTCLASS_DT( C_InfoPortalScore, DT_InfoPortalScore, CInfoPortalScore )
	RecvPropInt( RECVINFO( m_nBlueScore ) ),
	RecvPropInt( RECVINFO( m_nBlueRounds ) ),
	RecvPropInt( RECVINFO( m_nOrangeScore ) ),
	RecvPropInt( RECVINFO( m_nOrangeRounds ) ),
	RecvPropInt( RECVINFO( m_nRoundsToWin ) ) ,
	RecvPropFloat( RECVINFO( m_flTotalTime ) ),
	RecvPropString( RECVINFO(m_strGameDescription) )
END_RECV_TABLE()


C_InfoPortalScore::C_InfoPortalScore( void )
				 : m_flTotalTime( 0.0f ),
				   m_nBlueScore( 0 ),
				   m_nBlueRounds( 0 ),
				   m_nOrangeScore( 0 ),
				   m_nOrangeRounds( 0 )
{
}


void C_InfoPortalScore::UpdateOnRemove()
{
	if( m_pScorePanel )
	{
		m_pScorePanel->SetScorePanelEnable( false );
	}

	BaseClass::UpdateOnRemove();
}


void C_InfoPortalScore::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );

	if( type == DATA_UPDATE_CREATED )
	{
		//Get the score panel hud element
		m_pScorePanel = GET_HUDELEMENT( CHUDVSScorePanel );
		Assert( m_pScorePanel );
		m_pScorePanel->SetScorePanelEnable( true );
		m_pScorePanel->SetGameRules( m_flTotalTime, m_strGameDescription, m_nRoundsToWin );
		UpdateScorePanel();
	}
	else if ( type == DATA_UPDATE_DATATABLE_CHANGED )
	{
		UpdateScorePanel();
	}
}


void C_InfoPortalScore::UpdateScorePanel( void )
{
	if( m_pScorePanel )
	{
		m_pScorePanel->SetScores( m_nBlueScore, m_nOrangeScore, m_nBlueRounds, m_nOrangeRounds );
	}
}
