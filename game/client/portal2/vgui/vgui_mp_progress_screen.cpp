//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#include "cbase.h"
#include "vgui/vgui_base_progress_screen.h"
#include "vgui_controls/label.h"
#include "portal_mp_gamerules.h"

using namespace vgui;

///////////////
//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CVGUI_MP_ProgressSignScreen : public CVGUI_Base_ProgressSignScreen
{
	DECLARE_CLASS( CVGUI_MP_ProgressSignScreen, CVGUI_Base_ProgressSignScreen );

public:
	CVGUI_MP_ProgressSignScreen( vgui::Panel *parent, const char *panelName );
	~CVGUI_MP_ProgressSignScreen();

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void PerformLayout();
	virtual void Paint();

	virtual bool Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData );
	virtual void OnTick();

protected:
	virtual void UpdateLevelLabel( void );

	void DoStartupSequence( void );

	// Day selection
	int			m_nDay;

private:
	Label		*m_pBranchNumLabel;
	Label		*m_pLevelProgressNumLabel;
	bool		m_bInitializedLevelLabel;

	int			m_nCurrentLevel;
	int			m_nTotalLevels;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_ProgressSignScreen, "mp_progress_sign" );


//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_ProgressSignScreen::CVGUI_MP_ProgressSignScreen( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_ProgressSignScreen" ) 
{
	m_nDay = 1;
	m_nCurrentLevel = 0;
	m_nTotalLevels = 0;
	m_bInitializedLevelLabel = false;
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CVGUI_MP_ProgressSignScreen::~CVGUI_MP_ProgressSignScreen()
{
}


void CVGUI_MP_ProgressSignScreen::Paint()
{
	float flCurrentAlpha = 255.0f;
	flCurrentAlpha = UpdateStartupSequence();

	RenderBackground();

	RenderLevelNumber( m_nCurrentLevel, flCurrentAlpha );

	RenderLevelProgress( m_nCurrentLevel, m_nTotalLevels, flCurrentAlpha );

	RenderIcons();

	if( m_nDirtOverlayID != -1 )
	{
		RenderDirtOverlays();
	}

	BaseClass::Paint();
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_ProgressSignScreen::UpdateLevelLabel( void )
{
	if ( !g_pGameRules->IsMultiplayer() || !PortalMPGameRules()->IsCoOp() || !m_bInitializedLevelLabel )
		return;

	int nDay = PortalMPGameRules()->GetCoopSection();
	if ( nDay <= 0 )
		return;

	int nTotalLevels = PortalMPGameRules()->GetBranchTotalLevelCount( nDay-1 );

	int nLevel = PortalMPGameRules()->GetCoopBranchLevel( nDay-1 );

	if ( m_nDay == nDay && m_nCurrentLevel == nLevel )
		return;

	m_nDay = nDay;
	m_nCurrentLevel = nLevel;
	m_nTotalLevels = nTotalLevels;

	char szBranchNumber[128];
	V_snprintf( szBranchNumber, sizeof( szBranchNumber ), "#P2COOP_TrackName_%d", m_nDay );

	char szProgressNumbers[128];
	V_snprintf( szProgressNumbers, sizeof(szProgressNumbers), "%02d/%02d", m_nCurrentLevel, nTotalLevels );

	if ( m_pBranchNumLabel && m_bInitializedLevelLabel )
		m_pBranchNumLabel->SetText( szBranchNumber );
	if ( m_pLevelProgressNumLabel && m_bInitializedLevelLabel )
		m_pLevelProgressNumLabel->SetText( szProgressNumbers );

	////////////////////////////////
	// ICONS
	////////////////////////////////
	KeyValues *pIconKeysFile = g_ProgressSignScreenKeys.GetMPIconKeyValues();
	if ( pIconKeysFile )
	{
		KeyValues *pAllTracksKey = pIconKeysFile->FindKey( "Tracks" );
		if ( !pAllTracksKey )
		{
			return;
		}

		KeyValues *pAllMapsKey = pIconKeysFile->FindKey( "Maps" );
		if ( !pAllMapsKey )
		{
			return;
		}

		KeyValues *pMapKey = pAllMapsKey->FindKey( engine->GetLevelNameShort() );
		if( pMapKey )
		{
			//Get the startup sequence to use for this map
			KeyValues *pStartupKey = pMapKey->FindKey( "startup" );
			if( pStartupKey )
			{
				m_nStartupSequenceIndex = g_ProgressSignScreenKeys.FindStartupSequenceIndex( pStartupKey->GetString() );
			}
			else //No startup sequence specified, use default one
			{
				m_nStartupSequenceIndex = g_ProgressSignScreenKeys.FindStartupSequenceIndex( DEFAULT_INFO_PANEL_STARTUP_SEQUENCE );
			}

			//Get the dirt overlay type to be used
			KeyValues *pDirtKey = pMapKey->FindKey( "dirt" );
			if( pDirtKey )
			{
				m_nDirtOverlayID = pDirtKey->GetInt();
				m_nDirtOverlayID = clamp( m_nDirtOverlayID, 0, DIRT_OVERLAY_TEXTURE_COUNT - 1 );
			}

			//Get the icons that should be displayed for this track
			char szTrackName[32];
			V_snprintf( szTrackName, sizeof( szTrackName ), "Track_%d", m_nDay );
			KeyValues *pTrackKey = pAllTracksKey->FindKey( szTrackName );

			//For all the icons in this track
			int nIconNum = 0;
			for ( KeyValues *pTrackIcon = pTrackKey->GetFirstSubKey(); pTrackIcon; pTrackIcon = pTrackIcon->GetNextKey() )
			{
				int iIcon = 0;
				while( g_pszLightboardIcons[iIcon] != NULL )
				{
					if ( !Q_stricmp( pTrackIcon->GetName(), g_pszLightboardIcons[iIcon] ) && pTrackIcon->GetInt() > 0 )
					{
						//Add this icon to the displayed list
						m_nDisplayedIcons[ nIconNum ] = iIcon;

						//See if this map should highlight this icon
						for ( KeyValues *pMapIcon = pMapKey->GetFirstSubKey(); pMapIcon; pMapIcon = pMapIcon->GetNextKey() )
						{
							if ( !Q_stricmp( pTrackIcon->GetName(), pMapIcon->GetName() ) && pMapIcon->GetInt() > 0 )
							{
								m_bHighlightedIcons[ nIconNum ] = true;
							}
						}

						break;
					}
					iIcon++;
				}

				if ( nIconNum > ( MAX_LIGHTBOARD_ICONS - 1 ) )
				{
					Warning( "Too many icons defined in the coop_lightboard_icons file" );
					return;
				}

				nIconNum++;

			}//for each icon defined in this map
		}//if pMapKey
	}//if pIconKeys
}

void CVGUI_MP_ProgressSignScreen::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_pBranchNumLabel = (Label *) FindChildByName( "BranchNumLabel" );
	m_pLevelProgressNumLabel = (Label *) FindChildByName( "LevelProgressNumLabel" );

	if ( m_pBranchNumLabel )
		m_pBranchNumLabel->SetFgColor( Color( 0, 0, 0, 255 ) );
	if ( m_pLevelProgressNumLabel )
		m_pLevelProgressNumLabel->SetFgColor( Color( 0, 0, 0, 255 ) );

	m_bInitializedLevelLabel = true;

	UpdateLevelLabel();
}


void CVGUI_MP_ProgressSignScreen::PerformLayout()
{
	BaseClass::PerformLayout();
}

//-----------------------------------------------------------------------------
// Initialization 
//-----------------------------------------------------------------------------
bool CVGUI_MP_ProgressSignScreen::Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData )
{
	if ( BaseClass::Init( pKeyValues, pInitData ) == false )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Update the display string
//-----------------------------------------------------------------------------
void CVGUI_MP_ProgressSignScreen::OnTick()
{
	UpdateLevelLabel();

	BaseClass::OnTick();
}
