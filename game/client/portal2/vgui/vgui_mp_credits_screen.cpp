//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#include "cbase.h"
#include "c_vguiscreen.h"
#include "vgui_controls/label.h"
#include "vgui_bitmappanel.h"
#include "vgui/ilocalize.h"
#include <vgui/ivgui.h>
#include <vgui/isurface.h>
#include "ienginevgui.h"
#include "fmtstr.h"
#include "vgui_controls/imagepanel.h"
#include <vgui_controls/animationcontroller.h>
#include "c_portal_player.h"
#include "portal_mp_gamerules.h"
#include "filesystem.h"
#include <keyvalues.h>
#include "c_portal_mp_stats.h"
#include "c_team.h"

using namespace vgui;

#define MAX_CREDIT_NAMES_ONSCREEN 8
#define MAX_CREDIT_TEXTLINES_ONSCREEN 10

//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CVGUI_MP_CreditsScreen : public CVGuiScreenPanel
{
	DECLARE_CLASS( CVGUI_MP_CreditsScreen, CVGuiScreenPanel );

public:
	CVGUI_MP_CreditsScreen( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void PerformLayout();
	virtual void Paint();

	virtual bool Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData );
	virtual void OnTick();
	
protected:
	virtual void UpdateLevelLabel( void );

	void UpdateNamesList();
	void UpdateGenericBlockText();
	void FadeCreditText( int nCreditsState );

	int			m_nNameIndex;
	int			m_nLastNamePanel;
	int			m_nLastTextPanel;
private:
	Label		*m_pCreditNamesLabelSetup;
	Label		*m_pCreditNamesLabels[MAX_CREDIT_NAMES_ONSCREEN];
	Label		*m_pCreditTextLabels[MAX_CREDIT_TEXTLINES_ONSCREEN];
	ImagePanel	*m_pHumanImage;
	ImagePanel	*m_pUnknownImage;
	ImagePanel	*m_pScanningLine;
	ImagePanel	*m_pBlackDataBlocker;

	Label		*m_pDataDigits[4];

	Label		*m_pScanningText;
	Label		*m_pJobText;

	bool		m_bInitialized;
	bool		m_bIsAlreadyVisible;

	//CBaseModPanel *pMovie;
	int m_nNameLabelH;
	int m_nTextLabelH;

	int		m_nCreditsState;
	int		m_nCreditsScanType;
	bool	m_bCoopFadeCreditsState;
	int		m_nHeaderSpace;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_CreditsScreen, "mp_coop_credits_screen" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_CreditsScreen::CVGUI_MP_CreditsScreen( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_CreditsScreen" ) 
{
	SetScheme("basemodui_scheme");
	m_nNameIndex = 0;
	// start at 1 because 0 is hidden offscreen
	m_nLastNamePanel = 0;
	m_nLastTextPanel = 0;
	m_bInitialized = false;
	m_bIsAlreadyVisible = false;

	for (int i=0; i<4; i++)
	{
		m_pDataDigits[i] = NULL;
	}
	m_pHumanImage = NULL;
	m_pUnknownImage = NULL;

	m_pScanningText = NULL;
	m_pJobText = NULL;

	m_nNameLabelH = 0;
	m_nTextLabelH = 0;

	m_nCreditsState = 0;
	m_nCreditsScanType = 0;
	m_bCoopFadeCreditsState = false;
	m_nHeaderSpace = 0;

	for (int i=0; i<MAX_CREDIT_NAMES_ONSCREEN; i++)
	{
		m_pCreditNamesLabels[i] = new Label( this, VarArgs( "CreditName%d", i ), "" );
	}
	for (int i=0; i<MAX_CREDIT_TEXTLINES_ONSCREEN; i++)
	{
		m_pCreditTextLabels[i] = new Label( this, VarArgs( "CreditText%d", i ), "" );
	}
}

void CVGUI_MP_CreditsScreen::Paint()
{
	BaseClass::Paint();
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_CreditsScreen::UpdateLevelLabel( void )
{
	if ( !g_pGameRules->IsMultiplayer() || !PortalMPGameRules()->IsCoOp() || !m_bInitialized )
		return;

	//LIST_NAMES  = 0,
	//SHOW_TEXT_BLOCK,
	bool	bSomethingChanged = false;

	bool bFadeState = PortalMPGameRules()->GetCoopCreditsFadeState();
	int nState = PortalMPGameRules()->GetCoopCreditsState();
	if ( bFadeState != m_bCoopFadeCreditsState )
	{
		bSomethingChanged = true;
		m_nLastTextPanel = 0;
		m_nLastNamePanel = 0;
		FadeCreditText( nState );
	}

	if ( m_bCoopFadeCreditsState != bFadeState )
		bSomethingChanged = true;

	m_bCoopFadeCreditsState = bFadeState;
	m_nCreditsState = nState;

	int nNewIndex = PortalMPGameRules()->GetCoopCreditsNameIndex();
	int nScanState = PortalMPGameRules()->GetCoopCreditsScanState();

	if ( m_nNameIndex != nNewIndex || m_nCreditsScanType != nScanState )
		bSomethingChanged = true;

	if ( bSomethingChanged )
	{
		m_pHumanImage->SetAlpha( 0 );
		m_pUnknownImage->SetAlpha( 0 );
		m_pJobText->SetAlpha( 0 );
		
		if ( nScanState > 0 )
		{
			int w, h;
			GetSize( w, h );
			m_pScanningLine->SetPos( 198, 210 );
			GetAnimationController()->RunAnimationCommand( m_pScanningLine, "ypos", h-54, 0.0, 0.25f, AnimationController::INTERPOLATOR_LINEAR );

			bool bUnknown = false;
			if ( nScanState == 1 || nScanState == 2 )
			{
				GetAnimationController()->RunAnimationCommand( m_pHumanImage, "alpha", 255, 0.1, 0.75f, AnimationController::INTERPOLATOR_DEACCEL );
				m_pJobText->SetText( PortalMPGameRules()->GetCoopCreditsJobTitle() );
				GetAnimationController()->RunAnimationCommand( m_pJobText, "alpha", 255, 0.1, 0.75f, AnimationController::INTERPOLATOR_DEACCEL );
			}
			else
			{
				bUnknown = true;
				GetAnimationController()->RunAnimationCommand( m_pUnknownImage, "alpha", 255, 0.1, 0.75f, AnimationController::INTERPOLATOR_DEACCEL );
			}

			if ( nScanState == 0 )
				m_pScanningText->SetText( "#P2COOP_Waiting" );
			else
				m_pScanningText->SetText( "#P2COOP_Scanning" );

			float flDelay = 0.1f;
			for (int i=0; i<4; i++)
			{
				m_pDataDigits[i]->SetAlpha( 0 );
				if ( bUnknown )
					m_pDataDigits[i]->SetText( "??????" );
				else
					m_pDataDigits[i]->SetText( VarArgs( "%6d", RandomInt( 0, 999999 ) ) );

				GetAnimationController()->RunAnimationCommand( m_pDataDigits[i], "alpha", 200, flDelay, 0.5f, AnimationController::INTERPOLATOR_DEACCEL );
				flDelay += 0.05f;
			}
		}
	}

	m_nCreditsScanType = nScanState;

	if ( m_nNameIndex == nNewIndex )
		return;

	m_nNameIndex = nNewIndex;

	if ( PortalMPGameRules()->GetCoopCreditsState() == LIST_NAMES )
	{
		UpdateNamesList();
	}
	else if ( PortalMPGameRules()->GetCoopCreditsState() == SHOW_TEXT_BLOCK  )
	{
		UpdateGenericBlockText();
	}
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_CreditsScreen::UpdateNamesList( void )
{
	//Setting the label from a non-wide string caused characters with signed negative values to be converted to the incorrect wide characters.
	//By converting them first to wide characters from unsigned chars, then setting the label from the correct wide string it works.
	//The root problem can be fixed in SetText, but I was afraid to changed this just before Alien Swarm launched.

	const unsigned char *pchCurrentChar = static_cast< const unsigned char * >( static_cast< const void * >( PortalMPGameRules()->GetCoopCreditsNameSingle() ) );
	wchar_t msg[ 128 ];
	int nCharNumber = 0;

	while ( *pchCurrentChar && nCharNumber < 127 )
	{
		msg[ nCharNumber ] = *pchCurrentChar;
		pchCurrentChar++;
		nCharNumber++;
	}

	msg[ nCharNumber ] = L'\0';

	//char szName[128];
	//V_snprintf( szName, sizeof(szName), "%s", PortalMPGameRules()->GetCoopCreditsNameSingle() );

	//Msg( "Scanning %s at %.2f : index %d\n", msg, gpGlobals->curtime, m_nNameIndex );

	m_pCreditNamesLabels[m_nLastNamePanel]->SetText( msg );
	m_pCreditNamesLabels[m_nLastNamePanel]->SetAlpha( 0 );
	GetAnimationController()->RunAnimationCommand( m_pCreditNamesLabels[m_nLastNamePanel], "alpha", 255, 0.0, 0.25, AnimationController::INTERPOLATOR_LINEAR );
	GetAnimationController()->RunAnimationCommand( m_pCreditNamesLabels[m_nLastNamePanel], "xpos", 0, 0.0, 0.25, AnimationController::INTERPOLATOR_LINEAR );

	int nLastPanel = m_nLastNamePanel-1;
	if ( nLastPanel < 0 )
		nLastPanel = MAX_CREDIT_NAMES_ONSCREEN-1;

	int w, h;
	GetSize( w, h );

	for (int i=0; i<MAX_CREDIT_NAMES_ONSCREEN; i++)
	{
		if ( i == nLastPanel )
		{
			m_pCreditNamesLabels[i]->SetPos( -w, m_nHeaderSpace );
		}
		else if ( i != m_nLastNamePanel )
		{
			int x, y;
			m_pCreditNamesLabels[i]->SetAlpha( 255 );
			m_pCreditNamesLabels[i]->GetPos( x, y );
			GetAnimationController()->RunAnimationCommand( m_pCreditNamesLabels[i], "ypos", y+m_nNameLabelH, 0.0, 0.25, AnimationController::INTERPOLATOR_LINEAR );
		}
	}

	// flip it around
	m_nLastNamePanel--;
	if ( m_nLastNamePanel < 0 )
		m_nLastNamePanel = MAX_CREDIT_NAMES_ONSCREEN-1;
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_CreditsScreen::UpdateGenericBlockText( void )
{
	char szName[128];
	V_snprintf( szName, sizeof(szName), "%s", PortalMPGameRules()->GetCoopCreditsNameSingle() );

	//Msg( "Scanning %s at %.2f : index %d\n", szName, gpGlobals->curtime, m_nNameIndex );

	m_pCreditTextLabels[m_nLastTextPanel]->SetText( szName );
	m_pCreditTextLabels[m_nLastTextPanel]->SetAlpha( 0 );
	GetAnimationController()->RunAnimationCommand( m_pCreditTextLabels[m_nLastTextPanel], "alpha", 255, 0.0, 0.5, AnimationController::INTERPOLATOR_LINEAR );

	m_nLastTextPanel++;
	if ( m_nLastTextPanel >= MAX_CREDIT_TEXTLINES_ONSCREEN )
		m_nLastTextPanel = 0;
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_CreditsScreen::FadeCreditText( int nCreditsState )
{
	if ( nCreditsState == LIST_NAMES )
	{
		GetAnimationController()->RunAnimationCommand( m_pBlackDataBlocker, "alpha", 0, 0.0, 0.5, AnimationController::INTERPOLATOR_LINEAR );
	}
	else if ( nCreditsState == SHOW_TEXT_BLOCK )
	{
		GetAnimationController()->RunAnimationCommand( m_pBlackDataBlocker, "alpha", 255, 0.0, 0.5, AnimationController::INTERPOLATOR_LINEAR );
	}

	for (int i=0; i<MAX_CREDIT_NAMES_ONSCREEN; i++)
	{
		GetAnimationController()->RunAnimationCommand( m_pCreditNamesLabels[i], "alpha", 0, 0.0, 0.5, AnimationController::INTERPOLATOR_LINEAR );
	}

	for (int i=0; i<MAX_CREDIT_TEXTLINES_ONSCREEN; i++)
	{
		GetAnimationController()->RunAnimationCommand( m_pCreditTextLabels[i], "alpha", 0, 0.0, 0.5, AnimationController::INTERPOLATOR_LINEAR );
	}
}

void CVGUI_MP_CreditsScreen::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	SetPaintBackgroundType(0);
	SetPaintBackgroundEnabled(true);
	SetBgColor( Color(16,16,16,192) );
	SetAlpha(255);
	SetMouseInputEnabled(false);

	//m_pCreditNamesLabelSetup = (Label *) FindChildByName( "CreditNamesLabelSetup" );

	for (int i=0; i<MAX_CREDIT_NAMES_ONSCREEN; i++)
	{
		vgui::HFont hFont = pScheme->GetFont( "CoopCreditsFont", false );
		m_pCreditNamesLabels[i]->SetFont( hFont );
		m_pCreditNamesLabels[i]->SetFgColor( Color(255, 135, 30,255) );
		m_pCreditNamesLabels[i]->SetText( "" );
		m_pCreditNamesLabels[i]->SetContentAlignment(vgui::Label::a_east);
		m_pCreditNamesLabels[i]->SetAlpha(255);
		m_pCreditNamesLabels[i]->SetVisible( true );
		m_pCreditNamesLabels[i]->SetZPos( 10 );
	}

	for (int i=0; i<MAX_CREDIT_TEXTLINES_ONSCREEN; i++)
	{
		vgui::HFont hFont = pScheme->GetFont( "CoopCreditsFont", false );
		m_pCreditTextLabels[i]->SetFont( hFont );
		m_pCreditTextLabels[i]->SetFgColor( Color(255, 135, 30,255) );
		m_pCreditTextLabels[i]->SetText( "" );
		m_pCreditTextLabels[i]->SetContentAlignment(vgui::Label::a_east);
		m_pCreditTextLabels[i]->SetAlpha(255);
		m_pCreditTextLabels[i]->SetVisible( true );
		m_pCreditTextLabels[i]->SetZPos( 10 );
	}

	for (int i=0; i<4; i++)
	{
		m_pDataDigits[i] = dynamic_cast< vgui::Label * > ( FindChildByName( VarArgs( "DataDigits%d", i ) ) );
		if ( m_pDataDigits[i] )
		{
			m_pDataDigits[i]->SetAlpha(200);
			m_pDataDigits[i]->SetVisible( true );
		}
	}

	m_pScanningText = dynamic_cast< vgui::Label * > ( FindChildByName( "ScanningText" ) );
	if ( !m_pScanningText )
	{
		Msg( "Can't find Label named ScanningText" );
		return;
	}

	m_pJobText = dynamic_cast< vgui::Label * > ( FindChildByName( "JobDescription" ) );
	if ( !m_pJobText )
	{
		Msg( "Can't find Label named JobDescription" );
		return;
	}

	m_pScanningLine = dynamic_cast< vgui::ImagePanel * > ( FindChildByName( "ScanningLine" ) );
	if ( m_pScanningLine )
	{
		m_pScanningLine->SetVisible( true );
		m_pScanningLine->SetDrawColor( Color(255,170,60,255) );
	}

	m_pBlackDataBlocker = dynamic_cast< vgui::ImagePanel * > ( FindChildByName( "BlackDataBlocker" ) );
	if ( m_pBlackDataBlocker )
	{
		m_pBlackDataBlocker->SetVisible( true );
		m_pBlackDataBlocker->SetAlpha( 0 );
	}

	m_pHumanImage = dynamic_cast< vgui::ImagePanel * > ( FindChildByName( "Scan_Human" ) );
	if ( m_pHumanImage )
	{
		m_pHumanImage->SetVisible( true );
		m_pHumanImage->SetAlpha( 0 );
	}
	m_pUnknownImage = dynamic_cast< vgui::ImagePanel * > ( FindChildByName( "Scan_Unknown" ) );
	if ( m_pUnknownImage )
	{
		m_pUnknownImage->SetVisible( true );
		m_pUnknownImage->SetAlpha( 0 );
	}

	m_bInitialized = true;
}


void CVGUI_MP_CreditsScreen::PerformLayout()
{
	BaseClass::PerformLayout();

	int w, h;
	GetSize( w, h );

	m_nHeaderSpace = 94; 

	m_nNameLabelH = (h-m_nHeaderSpace) / (MAX_CREDIT_NAMES_ONSCREEN-2);
	int nNameLabelY = m_nHeaderSpace-m_nNameLabelH;
	for (int i=0; i<MAX_CREDIT_NAMES_ONSCREEN; i++)
	{
		m_pCreditNamesLabels[i]->SetBounds( 0, nNameLabelY, w-12, m_nNameLabelH );
		nNameLabelY += m_nNameLabelH;
	}

	m_nTextLabelH = (h-m_nHeaderSpace) / MAX_CREDIT_TEXTLINES_ONSCREEN;
	int nTextLabelY = m_nHeaderSpace;
	for (int i=0; i<MAX_CREDIT_TEXTLINES_ONSCREEN; i++)
	{
		m_pCreditTextLabels[i]->SetBounds( 0, nTextLabelY, w-12, m_nTextLabelH );
		nTextLabelY += m_nTextLabelH;
	}

	if ( m_pDataDigits[0] )
	{
		int nDigLabelY = m_nHeaderSpace+122;
		for (int i=0; i<4; i++)
		{
			m_pDataDigits[i]->SetBounds( 0, nDigLabelY, (w/2)-110, 40 );
			nDigLabelY += 40;
		}
	}
}

//-----------------------------------------------------------------------------
// Initialization 
//-----------------------------------------------------------------------------
bool CVGUI_MP_CreditsScreen::Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData )
{
	// Make sure we get ticked...
	vgui::ivgui()->AddTickSignal( GetVPanel() );

	if ( BaseClass::Init( pKeyValues, pInitData ) == false )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Update the display string
//-----------------------------------------------------------------------------
void CVGUI_MP_CreditsScreen::OnTick()
{
	BaseClass::OnTick();

	if ( !m_bIsAlreadyVisible )
	{
		SetVisible( true );
		m_bIsAlreadyVisible = true;
	}

	UpdateLevelLabel();
}
