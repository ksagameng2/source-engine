//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: The base classes for the light board progress screens
//
//==========================================================================//
#include "cbase.h"
#include "vgui/vgui_base_progress_screen.h"
#include <vgui/isurface.h>
#include <vgui/ivgui.h>
#include "filesystem.h"

const char *DEFAULT_INFO_PANEL_STARTUP_SEQUENCE = "default_flicker";

//If you add new icons to the icon texture sheet, you must add it here as well
const char *g_pszLightboardIcons[] =
{
	"dummy",
	"cube_drop",
	"cube_button",
	"cube_bonk",
	"drink_water",
	"goop",
	"crushers",
	"laser_cube",
	"turret",
	"turret_burn",
	"portal_fling",
	"plate_fling",
	"bridges",
	"bridge_block",
	"grinders",
	"tbeams",
	"paint_bounce",
	"paint_speed",
	"handoff",
	"button_stand",
	"laser_power",
	"portal_fling_2",
	"tbeam_polarity",
	"danger_field",

	//^^^Add new icons above this^^^
	NULL,
};

//-----------------------------------------------------------------------------
// Singleton instance
//-----------------------------------------------------------------------------
CProgressSignScreenKeys g_ProgressSignScreenKeys( "CProgressSignScreenKeys" );


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CProgressSignScreenKeys::CProgressSignScreenKeys( char const *name )
			: CAutoGameSystem( name ),
			  m_pPreloadedSPIconKeys( NULL ),
			  m_pPreloadedMPIconKeys( NULL ),
			  m_bStartupSequencesInitiailized( false )
{
}


//-----------------------------------------------------------------------------
// Purpose: Initialization
//-----------------------------------------------------------------------------
bool CProgressSignScreenKeys::Init()
{
	bool bInitialized = false;

	if( !m_pPreloadedSPIconKeys )
	{
		const char *pszSPFileName = "scripts/vscripts/transitions/sp_lightboard_icons.txt";
		m_pPreloadedSPIconKeys = new KeyValues( "sp_lightboard_icons" );
		m_pPreloadedSPIconKeys->LoadFromFile( filesystem, pszSPFileName, NULL );
		bInitialized = true;
	}

	if( !m_pPreloadedMPIconKeys )
	{
		const char *pszMPFileName = "scripts/vscripts/coop/coop_lightboard_icons.txt";
		m_pPreloadedMPIconKeys = new KeyValues( "coop_lightboard_icons" );
		m_pPreloadedMPIconKeys->LoadFromFile( filesystem, pszMPFileName, NULL );
		bInitialized = true;
	}

	bInitialized = SetupStartupSequenecs();

	return bInitialized;
}


//-----------------------------------------------------------------------------
// Purpose: Sets a float field for the startup sequence from a key
//-----------------------------------------------------------------------------
void SetSequenceFieldFromKey( KeyValues *pSequenceKey, const char *pszFieldName, float &flField )
{
	KeyValues *pFieldKey = pSequenceKey->FindKey( pszFieldName );
	if( pFieldKey )
	{
		flField = pFieldKey->GetFloat();
	}
}


//-----------------------------------------------------------------------------
// Purpose: Sets up the sequences defined in the key value file
//-----------------------------------------------------------------------------
bool CProgressSignScreenKeys::SetupStartupSequenecs()
{
	if( m_bStartupSequencesInitiailized )
	{
		return false;
	}

	//Add the default flicker to the vector
	ProgressSignStartupSequence_t defaultSequence;
	Q_strcpy( defaultSequence.m_szName, DEFAULT_INFO_PANEL_STARTUP_SEQUENCE );
	defaultSequence.m_flFlickerRateMin = 0.2f;
	defaultSequence.m_flFlickerRateMax = 0.65f;
	defaultSequence.m_flFlickerQuickMin = 0.02f;
	defaultSequence.m_flFlickerQuickMax = 0.12f;
	defaultSequence.m_flBGLength = 0.75f;
	defaultSequence.m_flNumDelay = 0.80f;
	defaultSequence.m_flIconDelay = 1.0f;
	defaultSequence.m_flProgDelay = 1.65f;
	m_StartupSequences.AddToTail( defaultSequence );

	//Load the startup sequences keys file
	const char *pszStartupSequencesFileName = "scripts/vscripts/transitions/lightboard_startup_sequences.txt";
	KeyValues *pStartupKeysFile = new KeyValues( "lightboard_startup_sequences" );
	if( pStartupKeysFile->LoadFromFile( filesystem, pszStartupSequencesFileName, NULL ) )
	{
		KeyValues *pStartupKey = pStartupKeysFile->FindKey( "Startups" );
		if( pStartupKey )
		{
			for( KeyValues *pSequenceKey = pStartupKey->GetFirstSubKey(); pSequenceKey; pSequenceKey = pSequenceKey->GetNextKey() )
			{
				ProgressSignStartupSequence_t startupSequence;

				//The name of the sequence
				const char *pszName = pSequenceKey->GetName();
				Q_strcpy( startupSequence.m_szName, pszName );

				//Setup all the fields for the startup sequence
				SetSequenceFieldFromKey( pSequenceKey, "flicker_rate_min", startupSequence.m_flFlickerRateMin );
				SetSequenceFieldFromKey( pSequenceKey, "flicker_rate_max", startupSequence.m_flFlickerRateMax );
				SetSequenceFieldFromKey( pSequenceKey, "flicker_quick_min", startupSequence.m_flFlickerQuickMin );
				SetSequenceFieldFromKey( pSequenceKey, "flicker_quick_max", startupSequence.m_flFlickerQuickMax );
				SetSequenceFieldFromKey( pSequenceKey, "bg_flicker_length", startupSequence.m_flBGLength );
				SetSequenceFieldFromKey( pSequenceKey, "level_number_delay", startupSequence.m_flNumDelay );
				SetSequenceFieldFromKey( pSequenceKey, "icon_delay", startupSequence.m_flIconDelay );
				SetSequenceFieldFromKey( pSequenceKey, "progress_delay", startupSequence.m_flProgDelay );

				m_StartupSequences.AddToTail( startupSequence );
			}
		}

		m_bStartupSequencesInitiailized = true;
		return true;
	}

	return false;
}


//-----------------------------------------------------------------------------
// Purpose: Finds the index for the specified startup sequence
//-----------------------------------------------------------------------------
int CProgressSignScreenKeys::FindStartupSequenceIndex( const char *pszSequenceName )
{
	if( !pszSequenceName )
	{
		return 0;
	}

	int nSequenceCount = m_StartupSequences.Count();
	for( int i = 0; i < nSequenceCount; ++i )
	{
		if( !Q_stricmp( pszSequenceName, m_StartupSequences[i].m_szName ) )
		{
			return i;
		}
	}

	return 0;
}


//-----------------------------------------------------------------------------
// Purpose: Finds the index for the specified startup sequence
//-----------------------------------------------------------------------------
int CProgressSignScreenKeys::GetRandomStartupSequenceIndex( void )
{
	return RandomInt( 0, m_StartupSequences.Count() - 1 );
}


//-----------------------------------------------------------------------------
// Purpose: Get the requested startup sequence
//-----------------------------------------------------------------------------
void CProgressSignScreenKeys::GetStartupSequences( int nIndex, ProgressSignStartupSequence_t &sequence )
{
	sequence = m_StartupSequences[nIndex];
}


//-----------------------------------------------------------------------------
// Purpose: Get the icon keys for single player
//-----------------------------------------------------------------------------
KeyValues* CProgressSignScreenKeys::GetSPIconKeyValues( void )
{
	return m_pPreloadedSPIconKeys;
}


//-----------------------------------------------------------------------------
// Purpose: Get the icon keys for multi player
//-----------------------------------------------------------------------------
KeyValues* CProgressSignScreenKeys::GetMPIconKeyValues( void )
{
	return m_pPreloadedMPIconKeys;
}


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CVGUI_Base_ProgressSignScreen::CVGUI_Base_ProgressSignScreen( vgui::Panel *parent, const char *panelName )
				: BaseClass( parent, panelName ),
				  m_nBackgroundTextureID( -1 ),
				  m_nNumberTextureID( -1 ),
				  m_nProgBarTextureID( -1 ),
				  m_nIconsTextureID( -1 ),
				  m_bStartingUp( false ),
				  m_nStartupSequenceIndex( 0 ),
				  m_flSU_StartTime( 0.0f ),
				  m_flSU_Length( 0.0f ),
				  m_flSU_FlickerRate( 0.0f ),
				  m_flSU_LastFlicker( 0.0f ),
				  m_flSU_FlickerRateQuick( 0.0f ),
				  m_nSU_BG_CurAlpha( 0 ),
				  m_nSU_Dirt_CurAlpha( 0 ),
				  m_bIsEnabledOld( false ),
				  m_bIsAlreadyVisible( false ),
				  m_flSU_IconAlphaScale( 0.0f ),
				  m_nDirtOverlayID( -1 )
{
	SetScheme("basemodui_scheme");
	memset( m_nDirtOverlayTextures, -1, sizeof( m_nDirtOverlayTextures ) );
	ResetLevelData();
}

CVGUI_Base_ProgressSignScreen::~CVGUI_Base_ProgressSignScreen()
{
	// Try not to leave crap lying around
	if ( vgui::surface() )
	{
		if ( m_nBackgroundTextureID != -1 )
			vgui::surface()->DestroyTextureID( m_nBackgroundTextureID );
		if ( m_nNumberTextureID != -1 )
			vgui::surface()->DestroyTextureID( m_nNumberTextureID );
		if ( m_nProgBarTextureID != -1 )
			vgui::surface()->DestroyTextureID( m_nProgBarTextureID );
		if ( m_nIconsTextureID != -1 )
			vgui::surface()->DestroyTextureID( m_nIconsTextureID );

		//Clear out all the dirt overlays
		for( int i = 0; i < DIRT_OVERLAY_TEXTURE_COUNT; ++i )
		{
			if ( m_nDirtOverlayTextures[i] != -1 )
				vgui::surface()->DestroyTextureID( m_nDirtOverlayTextures[i] );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Resets the icon flags to their initial state
//-----------------------------------------------------------------------------
void CVGUI_Base_ProgressSignScreen::ResetLevelData( void )
{
	memset( m_nDisplayedIcons, -1, sizeof( m_nDisplayedIcons ) );
	memset( m_bHighlightedIcons, false, sizeof( m_bHighlightedIcons ) );
}

//-----------------------------------------------------------------------------
// Purpose: Initialize the common textures used in both SP and MP
//-----------------------------------------------------------------------------
bool CVGUI_Base_ProgressSignScreen::Init(KeyValues *pKeyValues, VGuiScreenInitData_t *pInitData)
{
	if ( m_nBackgroundTextureID == -1 )
	{
		m_nBackgroundTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nBackgroundTextureID, "vgui/screens/vgui_coop_progress_board", true, false );
	}
	if ( m_nNumberTextureID == -1 )
	{
		m_nNumberTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nNumberTextureID, "vgui/screens/vgui_coop_progress_board_numbers", true, false );
	}
	if ( m_nProgBarTextureID == -1 )
	{
		m_nProgBarTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nProgBarTextureID, "vgui/screens/vgui_coop_progress_board_bar", true, false );
	}
	if ( m_nIconsTextureID == -1 )
	{
		m_nIconsTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nIconsTextureID, "vgui/screens/P2_lightboard_vgui", true, false );
	}

	//Dirt overlay textures
	if ( m_nDirtOverlayTextures[0] == -1 )
	{
		m_nDirtOverlayTextures[0] = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nDirtOverlayTextures[0], "vgui/elevator_video_overlay1", true, false );
	}
	if ( m_nDirtOverlayTextures[1] == -1 )
	{
		m_nDirtOverlayTextures[1] = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nDirtOverlayTextures[1], "vgui/elevator_video_overlay2", true, false );
	}
	if ( m_nDirtOverlayTextures[2] == -1 )
	{
		m_nDirtOverlayTextures[2] = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nDirtOverlayTextures[2], "vgui/elevator_video_overlay3", true, false );
	}

	//Set the default alphas for the different elements
	m_flGreyedIconAlpha = 134.0f;
	m_nMaxBGAlpha = 140;

	//Make sure we get ticked...
	vgui::ivgui()->AddTickSignal( GetVPanel() );

	if( pInitData )
	{
		//Get the vgui screen entity associated with this panel
		C_VGuiScreen *pOwnerScreenEntity = dynamic_cast<C_VGuiScreen*>( pInitData->m_pEntity );

		if( pOwnerScreenEntity )
		{
			m_bIsEnabledOld = pOwnerScreenEntity->GetScreenFlags() & VGUI_SCREEN_ACTIVE;
		}
	}

	if( BaseClass::Init( pKeyValues, pInitData ) == false )
	{
		return false;
	}


	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Update the common parts of the light board for both SP and MP
//-----------------------------------------------------------------------------
void CVGUI_Base_ProgressSignScreen::OnTick( void )
{
	BaseClass::OnTick();

	//If the screen wasn't enabled and is now
	if( !m_bIsEnabledOld && IsEnabled() )
	{
		BeginStartupSequence();
	}
	//The screen is in its start up sequence
	else if( m_bStartingUp &&
		   ( m_flSU_StartTime + m_flSU_Length ) < gpGlobals->curtime ) //Has been starting up for long enough
	{
		m_bStartingUp = false;
	}

	m_bIsEnabledOld = IsEnabled();

	if( !m_bIsAlreadyVisible )
	{
		SetVisible( true );
		m_bIsAlreadyVisible = true;
	}
}


//-----------------------------------------------------------------------------
// Purpose: Initializes the startup sequence
//-----------------------------------------------------------------------------
void CVGUI_Base_ProgressSignScreen::BeginStartupSequence( void )
{
	m_flSU_StartTime = gpGlobals->curtime;
	m_flSU_LastFlicker = m_flSU_StartTime;
	m_bStartingUp = true;

	ProgressSignStartupSequence_t startupSequence;
	g_ProgressSignScreenKeys.GetStartupSequences( m_nStartupSequenceIndex, startupSequence );
	m_flSU_FlickerRate = RandomFloat( startupSequence.m_flFlickerRateMin, startupSequence.m_flFlickerRateMax );
	m_flSU_FlickerRateQuick = RandomFloat( startupSequence.m_flFlickerQuickMin, startupSequence.m_flFlickerQuickMin );

	m_flSU_Length = MAX( MAX( startupSequence.m_flBGLength, startupSequence.m_flProgDelay ), MAX( startupSequence.m_flNumDelay, startupSequence.m_flIconDelay ) );
}


//-----------------------------------------------------------------------------
// Purpose: Updates the startup sequence
//-----------------------------------------------------------------------------
float CVGUI_Base_ProgressSignScreen::UpdateStartupSequence( void )
{
	float flStartupFrac = 0.0f;

	float flMaxNumAlpha = 255.0f;
	float flCurNumAlpha = flMaxNumAlpha;
	m_flSU_IconAlphaScale = 1.0f;

	ProgressSignStartupSequence_t startupSequence;
	g_ProgressSignScreenKeys.GetStartupSequences( m_nStartupSequenceIndex, startupSequence );

	if ( m_bStartingUp )
	{
		flStartupFrac = ( gpGlobals->curtime - m_flSU_StartTime) / m_flSU_Length;

		if( ( m_flSU_StartTime + startupSequence.m_flBGLength ) >= gpGlobals->curtime )
		{
			if( ( m_flSU_LastFlicker + m_flSU_FlickerRateQuick ) <= gpGlobals->curtime )
			{
				m_nSU_BG_CurAlpha = m_nMaxBGAlpha/4;
				m_nSU_Dirt_CurAlpha = 255/4;
			}

			//Flicker again
			if( ( m_flSU_LastFlicker + m_flSU_FlickerRate ) <= gpGlobals->curtime )
			{
				m_nSU_BG_CurAlpha = ( m_nSU_BG_CurAlpha == m_nMaxBGAlpha ) ? m_nMaxBGAlpha/4 : m_nMaxBGAlpha/2;
				m_nSU_Dirt_CurAlpha = ( m_nSU_Dirt_CurAlpha == 255 ) ? 255/4 : 255/2;
				m_flSU_LastFlicker = gpGlobals->curtime;
				m_flSU_FlickerRate = RandomFloat( startupSequence.m_flFlickerRateMin, startupSequence.m_flFlickerRateMax );
				m_flSU_FlickerRateQuick = RandomFloat( startupSequence.m_flFlickerQuickMin, startupSequence.m_flFlickerQuickMin );
			}
		}
		else
		{
			m_nSU_BG_CurAlpha = m_nMaxBGAlpha;
			m_nSU_Dirt_CurAlpha = 255;
		}

		if( ( m_flSU_StartTime + startupSequence.m_flNumDelay ) >= gpGlobals->curtime )
		{
			flCurNumAlpha = 2;
		}

		if( ( m_flSU_StartTime + startupSequence.m_flIconDelay ) >= gpGlobals->curtime )
		{
			m_flSU_IconAlphaScale = 0.1f;
		}
	}
	else
	{
		m_nSU_BG_CurAlpha = m_nMaxBGAlpha;
		m_nSU_Dirt_CurAlpha = 255;
		flCurNumAlpha = flMaxNumAlpha;
	}

	return flCurNumAlpha;
}


//-----------------------------------------------------------------------------
// Purpose: Renders the background texture
//-----------------------------------------------------------------------------
void CVGUI_Base_ProgressSignScreen::RenderBackground()
{
	int nPanelWidth, nPanelHeight;
	GetSize( nPanelWidth, nPanelHeight );

	//Bit sucky, but rendering the background half translucency to make up for the monstrous bloom
	vgui::surface()->DrawSetColor( m_nSU_BG_CurAlpha, m_nSU_BG_CurAlpha, m_nSU_BG_CurAlpha, 255 );
	vgui::surface()->DrawSetTexture( m_nBackgroundTextureID );
	vgui::surface()->DrawTexturedRect( 0, 0, nPanelWidth, nPanelHeight );
}


//-----------------------------------------------------------------------------
// Purpose: Renders the big level number ( Max is 99 )
//-----------------------------------------------------------------------------
void CVGUI_Base_ProgressSignScreen::RenderLevelNumber( int nLevelNumber, float flAlpha )
{
	int nIndentNumX = 70;

	//Render the 2 large digits
	int nNumHeight = GetTall() * 0.4f;
	int nNumWidth = nNumHeight/3;

	int nNumPerLine = 6;
	float flNumWidthFrac = 1.0f/(float)nNumPerLine;;

	vgui::surface()->DrawSetColor( 255, 255, 255, flAlpha );
	vgui::surface()->DrawSetTexture( m_nNumberTextureID );

	//We only support up to 99!
	int nWholeNumber = nLevelNumber;
	int nDig2 = nWholeNumber % 10;
	int nDig1 = (nWholeNumber - nDig2) / 10;

	//First digit
	float flNumX1 = 0;
	float flNumY1 = 0;
	int nMod1 = 0;
	if ( nDig1 > 5  )
	{
		nMod1 = nNumPerLine;
		flNumY1 += 0.5;
	}
	flNumX1= (nDig1-nMod1)*flNumWidthFrac;
	vgui::surface()->DrawTexturedSubRect( nIndentNumX, nNumHeight/4, nIndentNumX+nNumWidth, (nNumHeight/4)+nNumHeight, flNumX1, flNumY1, flNumX1+flNumWidthFrac, flNumY1+0.5f );

	//Second digit
	float flNumX2 = 0;
	float flNumY2 = 0;
	int nMod2 = 0;
	if( nDig2 > 5  )
	{
		nMod2 = nNumPerLine;
		flNumY2 += 0.5;
	}
	flNumX2 = (nDig2-nMod2)*flNumWidthFrac;
	vgui::surface()->DrawSetTexture( m_nNumberTextureID );
	vgui::surface()->DrawTexturedSubRect( nIndentNumX+nNumWidth, nNumHeight/4, nIndentNumX+(nNumWidth*2), (nNumHeight/4)+nNumHeight, flNumX2, flNumY2, flNumX2+flNumWidthFrac, flNumY2+0.5f );
}


//-----------------------------------------------------------------------------
// Purpose: Renders the level progress numbers and bar
//-----------------------------------------------------------------------------
void CVGUI_Base_ProgressSignScreen::RenderLevelProgress( int nCurrentLevel, int nTotalLevels, float flAlpha )
{
	//Render the progress bar thingy
	if( nTotalLevels > 0 )
	{
		vgui::surface()->DrawSetColor( 255, 255, 255, flAlpha );
		vgui::surface()->DrawSetTexture( m_nProgBarTextureID );
		int nIndentX = 81;
		int nIndentY = 461;
		int nTotalWidth = GetWide() - ( nIndentX * 2 );
		int nTotalHeight = 32;
		float flProgress = 1.0f;
		if( nCurrentLevel > 0 )
		{
			flProgress = (float)nCurrentLevel / (float)nTotalLevels;
		}

		vgui::surface()->DrawTexturedSubRect( nIndentX, nIndentY, nIndentX + ((float)nTotalWidth*flProgress), nIndentY + nTotalHeight, 0, 0, ((float)nTotalWidth/(float)nTotalHeight)*flProgress, 1.0f );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Renders the icons and highlights the flagged ones
//-----------------------------------------------------------------------------
void CVGUI_Base_ProgressSignScreen::RenderIcons( void )
{
	int nIndentX = 81;
	int nIconX = nIndentX;
	int nIconY = 577;
	int nIconWidth = 53;
	int nIconGap = nIconWidth/5;

	//Icons!
	for(int i = 0; i < MAX_LIGHTBOARD_ICONS; i++)
	{
		if( m_nDisplayedIcons[i] == -1 )
		{
			continue;
		}

		int nMod = ( m_nDisplayedIcons[ i ] - 1 ) % 5;
		int nDiv = ( m_nDisplayedIcons[ i ] - 1 ) / 5;
		float flPosX = nMod * 0.2f;
		float flPosY = nDiv * 0.2f;

		if( i == 5 )
		{
			nIconX = nIndentX;
			nIconY += ( nIconWidth + nIconGap );
		}

		if ( m_bHighlightedIcons[i] == true )
		{
			vgui::surface()->DrawSetColor( 0, 0, 0, 255.0f * m_flSU_IconAlphaScale );
		}
		else
		{
			vgui::surface()->DrawSetColor( 0, 0, 0, m_flGreyedIconAlpha * m_flSU_IconAlphaScale );
		}

		vgui::surface()->DrawSetTexture( m_nIconsTextureID );
		vgui::surface()->DrawTexturedSubRect( nIconX, nIconY, nIconX + nIconWidth, nIconY + nIconWidth, flPosX, flPosY, flPosX + 0.2f, flPosY + 0.2f );

		nIconX += ( nIconWidth + nIconGap );
	}
}


void CVGUI_Base_ProgressSignScreen::RenderDirtOverlays( void )
{
	int nPanelWidth, nPanelHeight;
	GetSize( nPanelWidth, nPanelHeight );
	vgui::surface()->DrawSetColor( 255, 255, 255, m_nSU_Dirt_CurAlpha );
	vgui::surface()->DrawSetTexture( m_nDirtOverlayTextures[m_nDirtOverlayID] );
	vgui::surface()->DrawTexturedRect( 0, 0, nPanelWidth, nPanelHeight );
}
