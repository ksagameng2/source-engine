//===== Copyright  Valve Corporation, All rights reserved. ======//
//
//  Portal leaderboard graph panel
//
//================================================================//
#include "cbase.h"

#include "portal_leaderboard_graph_panel.h"
#include <vgui_controls/label.h>
#include <vgui_controls/imagepanel.h>
#include "gameui/portal2/uigamedata.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;


CPortalLeaderboardGraphPanel::CPortalLeaderboardGraphPanel( Panel *parent, const char *name, LeaderboardType graphType ) : EditablePanel( parent, name )
{
	SetScheme("basemodui_scheme");

	m_pFriendGraph = new SplineGraphPanel( this, "FriendGraph" );
	m_pGlobalGraph = new SplineGraphPanel( this, "GlobalGraph" );

	m_pMinScoreText = new Label( this, "MinScoreText", "" );
	m_pMaxScoreText = new Label( this, "MaxScoreText", "" );

	m_pYourPositionImage = new ImagePanel( this, "YourPositionImage" );

	m_nPlayerScore = -1;
	m_nMinScore = 0;
	m_nMaxScore = 1;

	m_GraphType = graphType;
}


CPortalLeaderboardGraphPanel::~CPortalLeaderboardGraphPanel()
{
}


void CPortalLeaderboardGraphPanel::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "Resource/UI/portal_leaderboard_graph_panel.res" );
	SetMouseInputEnabled( false );
	SetKeyBoardInputEnabled( false );

	SetBgColor( GetSchemeColor( "HybridButton.MouseOverCursorColor", pScheme ) );
	SetFgColor( GetSchemeColor( "FooterPanel.BorderDepressedColor", pScheme ) );
}


void CPortalLeaderboardGraphPanel::PerformLayout()
{
	BaseClass::PerformLayout();

	// make sure the images scale to whatever size the graph is set
	int wide, tall;
	GetSize( wide, tall );
	ImagePanel *pImagePanel = dynamic_cast< ImagePanel * >( FindChildByName("GridForegroundImage") );
	if ( pImagePanel )
	{
		pImagePanel->SetSize( wide, tall );
	}
	pImagePanel = dynamic_cast< ImagePanel * >( FindChildByName("GradientForegroundImage") );
	if ( pImagePanel )
	{
		pImagePanel->SetSize( wide, tall );
	}

	// size the graphs correctly
	if ( m_pFriendGraph )
	{
		m_pFriendGraph->SetSize( wide - m_nXOffset, tall - m_nYOffset );
	}
	if ( m_pGlobalGraph )
	{
		m_pGlobalGraph->SetSize( wide  - m_nXOffset, tall - m_nYOffset );
	}

	int nLabelWidth, nLabelHeight;
	// locate the text correctly
	Label *pLabel = dynamic_cast< Label * >( FindChildByName("MinScoreText") );
	if ( pLabel )
	{
		pLabel->GetSize( nLabelWidth, nLabelHeight );
		pLabel->SetPos( m_nTextXOffset, tall- nLabelHeight - m_nTextYOffset );
	}

	pLabel = dynamic_cast< Label * >( FindChildByName("MaxScoreText") );
	if ( pLabel )
	{
		pLabel->GetSize( nLabelWidth, nLabelHeight );
		pLabel->SetPos( wide - nLabelWidth - m_nTextXOffset, tall- nLabelHeight - m_nTextYOffset );
	}
}


void CPortalLeaderboardGraphPanel::UpdateGraph( CPortalLeaderboard* pLeaderboard, LeaderboardType type )
{
	ClearData();

	CLeaderboardBucketizer* pGlobalBuckets = pLeaderboard->GetBucketizedGlobalData( type );
	CLeaderboardBucketizer* pFriendBuckets = NULL/*pLeaderboard->GetBucketizedFriendData( type )*/;

	// update graphs
	if ( pGlobalBuckets )
	{
		const LeaderboardBuckets_t& globalBuckets = pGlobalBuckets->GetBuckets();
		int32 nMin = pGlobalBuckets->GetMin();
		int32 nMax = pGlobalBuckets->GetMax();

		uint32 unHighestEntries = 0;
		for ( int i=0; i<globalBuckets.Count(); ++i )
		{
			if ( unHighestEntries < globalBuckets[i] )
			{
				unHighestEntries = globalBuckets[i];
			}
		}

		InitGlobalGraph( nMin, nMax, unHighestEntries, globalBuckets.Base(), globalBuckets.Count() );
		SetMinScoreText(  nMin, type );
		SetMaxScoreText( nMax, type );

		if ( pFriendBuckets )
		{
			const LeaderboardBuckets_t& friendBuckets = pFriendBuckets->GetBuckets();
			InitFriendGraph( nMin, nMax, unHighestEntries, friendBuckets.Base(), friendBuckets.Count() );
		}
	}
	else if ( pFriendBuckets )
	{
		const LeaderboardBuckets_t& friendBuckets = pFriendBuckets->GetBuckets();
		uint32 unHighestEntries = 0;
		for ( int i=0; i<friendBuckets.Count(); ++i )
		{
			if ( unHighestEntries < friendBuckets[i] )
			{
				unHighestEntries = friendBuckets[i];
			}
		}

		InitFriendGraph( pFriendBuckets->GetMin(), pFriendBuckets->GetMax(), unHighestEntries, friendBuckets.Base(), friendBuckets.Count() );
	}

	UpdateStickman();

	InvalidateLayout();
}


const char* ScoreToString( int score, LeaderboardType type, bool bMilliseconds /*= true*/ )
{
	static char szScore[ 32 ];
	if ( score == -1 )
	{
		Q_strncpy(szScore, "", sizeof(szScore) );
	}
	else if ( type == LEADERBOARD_TIME )
	{
		int32 nMilliseconds = score % 100;
		int32 nSeconds = score / 100;
		int32 nMinutes = nSeconds / 60;
		nSeconds %= 60;

		if ( !bMilliseconds || nMinutes >= 10 )
		{
			// No milliseconds if we've reached 10 minutes
			Q_snprintf( szScore, sizeof( szScore ), "%01d:%02d", nMinutes, nSeconds );
		}
		else
		{
			Q_snprintf( szScore, sizeof( szScore ), "%01d:%02d.%02d", nMinutes, nSeconds, nMilliseconds );
		}
	}
	else
	{
		Q_snprintf( szScore, sizeof( szScore ), "%d", score );
	}

	return szScore;
}


void CPortalLeaderboardGraphPanel::SetMinScoreText( int nMinScore, LeaderboardType type )
{
	m_nMinScore = nMinScore;

	if ( m_pMinScoreText )
	{
		m_pMinScoreText->SetText( ScoreToString( nMinScore, type, false ) );
	}
}


void CPortalLeaderboardGraphPanel::SetMaxScoreText( int nMaxScore, LeaderboardType type )
{
	m_nMaxScore = nMaxScore;

	if ( m_pMaxScoreText )
	{
		m_pMaxScoreText->SetText( ScoreToString( nMaxScore, type, false ) );
	}
}

void CPortalLeaderboardGraphPanel::SetPlayerScore( int nScore )
{
	m_nPlayerScore = nScore;

	if( m_nPlayerScore != -1 && m_nPlayerScore <  m_nMinScore )
	{
		SetMinScoreText( m_nPlayerScore, m_GraphType );
	}

	UpdateStickman();
}


void CPortalLeaderboardGraphPanel::InitFriendGraph( uint32 unMin, uint32 unMax, uint32 unEntries, const uint32* pData, uint32 unDataCount )
{
	if ( m_pFriendGraph )
	{
		m_pFriendGraph->Init( unMin, unMax, unEntries, pData, unDataCount );
	}
}


void CPortalLeaderboardGraphPanel::InitGlobalGraph( uint32 unMin, uint32 unMax, uint32 unEntries, const uint32* pData, uint32 unDataCount )
{
	if ( m_pGlobalGraph )
	{
		m_pGlobalGraph->Init( unMin, unMax, unEntries, pData, unDataCount );
	}
}


void CPortalLeaderboardGraphPanel::ClearData()
{
	if ( m_pFriendGraph )
	{
		m_pFriendGraph->ClearData();
	}

	if ( m_pGlobalGraph )
	{
		m_pGlobalGraph->ClearData();
	}

	if ( m_pMinScoreText )
	{
		m_pMinScoreText->SetText("");
	}

	if ( m_pMaxScoreText )
	{
		m_pMaxScoreText->SetText("");
	}
}

void CPortalLeaderboardGraphPanel::UpdateStickman( void )
{
	// No score or we have a score off the graph, then don't draw the stick man
	if( m_nPlayerScore == -1 || m_nPlayerScore > m_nMaxScore )
	{
		m_pYourPositionImage->SetVisible( false );
		return;
	}

	int nX, nY;
	m_pYourPositionImage->GetPos( nX, nY );

	int wide, tall;
	GetSize( wide, tall );

	int posX, posY;
	GetPos( posX, posY );

	// The time graph is bucketized with only 31 entires, but out score currently is not.  Remap our score and the maxscore
	// to be within the number of buckets [0,30]
	int nMaxScore = RemapVal( m_nMaxScore, m_nMinScore, m_nMaxScore, m_nMinScore, LEADERBOARD_MAX_PORTAL_COUNT );
	int nPlayerScore = RemapVal( m_nPlayerScore, m_nMinScore, m_nMaxScore, m_nMinScore, LEADERBOARD_MAX_PORTAL_COUNT );

	if ( m_nMinScore == m_nMaxScore )
	{
		nX = m_nXOffset;
	}
	else
	{
		nX = RemapValClamped( nPlayerScore, m_nMinScore, nMaxScore, 0, GetWide() - m_nXOffset );
	}

	// Don't let hte stick man drift off the right side of the graph
	if( nX > GetWide() - m_pYourPositionImage->GetWide() )
	{
		nX = GetWide() - m_pYourPositionImage->GetWide();
	}

	m_pYourPositionImage->SetPos( nX, nY );
	m_pYourPositionImage->SetVisible( true );
}
