//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#include "cbase.h"
#include "vgui/vgui_base_progress_screen.h"
#include "vgui_controls/label.h"
#include <vgui/isurface.h>

#if defined( PORTAL2_PUZZLEMAKER )
#include "puzzlemaker/puzzlemaker.h"
#include "ugc_file_info_manager.h"
#include "gameui/portal2/basemodui.h"
#include "gameui/basemodpanel.h"
#endif // PORTAL2_PUZZLEMAKER

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: The single player light board screen
//-----------------------------------------------------------------------------
class CVGUI_SP_ProgressSignScreen : public CVGUI_Base_ProgressSignScreen
{
	DECLARE_CLASS( CVGUI_SP_ProgressSignScreen, CVGUI_Base_ProgressSignScreen );
public:
	CVGUI_SP_ProgressSignScreen( Panel *parent, const char *panelName );

	virtual bool Init( KeyValues *pKeyValues, VGuiScreenInitData_t *pInitData );
	virtual void ApplySchemeSettings( IScheme *pScheme );

	virtual void OnTick( void );

	virtual void Paint( void );

protected:

private:
	void UpdateLevelData( void );
	void DoStartupSequence( void );


	Label *m_pLevelProgressLabel;
#if defined( PORTAL2_PUZZLEMAKER )
	void InitCommunityTagData( void );
	void UpdateCommunityLevelData( void );
	int GetInfoIconForTag( const char *pszTag );
	bool AddIconForTag( const char *pszTag, CUtlVector<int> &vecUsedIcons, CUtlVector<int> &vecFreeIcons, int nIconNum );

	struct TagToIcon_t
	{
		TagToIcon_t( const char *pszTag, const char *pszIcon )
				: m_pszTag( pszTag ),
				  m_pszIcon( pszIcon )
		{}

		const char *m_pszTag;
		const char *m_pszIcon;
	};
	CUtlVector<TagToIcon_t> m_TagToIconMap;

	Label *m_pLevelNameLabel;
	int m_nNumInfoIcons;
#endif // PORTAL2_PUZZLEMAKER

	bool m_bInitializedLevelLabel;

	char m_pszCurrentLevelName[128];
	int m_nCurrentLevel;
	int m_nTotalLevels;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_SP_ProgressSignScreen, "sp_progress_sign" );


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CVGUI_SP_ProgressSignScreen::CVGUI_SP_ProgressSignScreen( Panel *parent, const char *panelName )
				: BaseClass( parent, "CVGUI_SP_ProgressSignScreen" ),
				  m_pLevelProgressLabel( NULL ),
				  m_nCurrentLevel( 0 ),
				  m_nTotalLevels( 0 ),
				  m_bInitializedLevelLabel( false )
#if defined( PORTAL2_PUZZLEMAKER )
				  ,
				  m_pLevelNameLabel( NULL )
#endif //PORTAL2_PUZZLEMAKER
{
	memset( m_pszCurrentLevelName, 0, sizeof( m_pszCurrentLevelName ) );

#if defined( PORTAL2_PUZZLEMAKER )
	InitCommunityTagData();
#endif // PORTAL2_PUZZLEMAKER
}


//-----------------------------------------------------------------------------
// Purpose: Initialization
//-----------------------------------------------------------------------------
bool CVGUI_SP_ProgressSignScreen::Init( KeyValues *pKeyValues, VGuiScreenInitData_t *pInitData )
{
	if( BaseClass::Init( pKeyValues, pInitData ) == false )
	{
		return false;
	}

	//Set the default alphas for the different elements
	m_flGreyedIconAlpha = 112.0f;
	m_nMaxBGAlpha = 100;

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Loads the scheme settings for the screen
//-----------------------------------------------------------------------------
void CVGUI_SP_ProgressSignScreen::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_pLevelProgressLabel = (Label*)FindChildByName( "LevelProgressLabel" );

	if( m_pLevelProgressLabel )
	{
		m_pLevelProgressLabel->SetFgColor( Color( 0, 0, 0, 255 ) );
	}

#if defined( PORTAL2_PUZZLEMAKER )
	m_pLevelNameLabel = (Label *) FindChildByName( "LevelNameLabel" );
	if ( m_pLevelNameLabel )
	{
		m_pLevelNameLabel->SetFgColor( Color( 0, 0, 0, 255 ) );
	}
#endif // PORTAL2_PUZZLEMAKER

	m_bInitializedLevelLabel = true;

	UpdateLevelData();
}


//-----------------------------------------------------------------------------
// Purpose: Gets the icon data for the current map
//-----------------------------------------------------------------------------
void CVGUI_SP_ProgressSignScreen::UpdateLevelData( void )
{
	bool bIsCommunityMap = false;
	
#if defined( PORTAL2_PUZZLEMAKER )
	//If we are in a community map
#if !defined( NO_STEAM )
	if ( BASEMODPANEL_SINGLETON.GetCurrentCommunityMapID() != 0 || V_stristr( engine->GetLevelName(), "puzzlemaker" ) != NULL )
#else
	if ( V_stristr( engine->GetLevelName(), "puzzlemaker" ) != NULL )
#endif
	{
		bIsCommunityMap = true;
	}
#endif // PORTAL2_PUZZLEMAKER

	//Don't update the icon data when in a non-community multiplayer map
	if( !m_bInitializedLevelLabel || ( !bIsCommunityMap && g_pGameRules->IsMultiplayer() ) )
	{
		return;
	}

	const char *pszCurrentLevelName = engine->GetLevelNameShort();
	//Don't update the icon data if the map has not changed
	if( !Q_stricmp( m_pszCurrentLevelName, pszCurrentLevelName ) )
	{
		return;
	}
	else
	{
		//Store the current level name
		Q_strcpy( m_pszCurrentLevelName, pszCurrentLevelName );
	}

	//Reset the data
	ResetLevelData();

#if defined( PORTAL2_PUZZLEMAKER )
	//If we are in a community map
	if ( bIsCommunityMap )
	{
		UpdateCommunityLevelData();
		return;
	}
	else if ( m_pLevelNameLabel )
	{
		m_pLevelNameLabel->SetVisible( false );
	}
#endif // PORTAL2_PUZZLEMAKER

	KeyValues *pIconKeysFile = g_ProgressSignScreenKeys.GetSPIconKeyValues();
	if( pIconKeysFile )
	{
		KeyValues *pAllMapsKey = pIconKeysFile->FindKey( "Maps" );
		if( !pAllMapsKey )
		{
			return;
		}

		KeyValues *pMapKey = pAllMapsKey->FindKey( pszCurrentLevelName );
		if( pMapKey )
		{
			//Get the level number of the map
			KeyValues *pLevelNumberKey = pMapKey->FindKey( "level_number" );
			if( pLevelNumberKey )
			{
				m_nCurrentLevel = pLevelNumberKey->GetInt();
			}

			//Get the total number of levels for this group of maps
			KeyValues *pTotalLevelsKey = pMapKey->FindKey( "total_levels" );
			if( pTotalLevelsKey )
			{
				m_nTotalLevels = pTotalLevelsKey->GetInt();
			}

			//Update the level progress label
			char szProgressNumbers[128];
			V_snprintf( szProgressNumbers, sizeof( szProgressNumbers ), "%02d/%02d", m_nCurrentLevel, m_nTotalLevels );
			if( m_pLevelProgressLabel && m_bInitializedLevelLabel )
			{
				m_pLevelProgressLabel->SetText( szProgressNumbers );
			}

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

			//Get the icons to be used in this map
			KeyValues *pIconsKey = pMapKey->FindKey( "icons" );
			if( pIconsKey )
			{
				//Loop for each icon defined for this map
				int nIconNum = 0;
				for( KeyValues *pIcon = pIconsKey->GetFirstSubKey(); pIcon; pIcon = pIcon->GetNextKey() )
				{
					//See if the icon requested is defined in the global list of icons
					int iIcon = 0;
					while( g_pszLightboardIcons[iIcon] != NULL )
					{
						//If the icon is found on the list
						if( !Q_stricmp( pIcon->GetName(), g_pszLightboardIcons[iIcon] ) )
						{
							//Set this icon to be displayed and highlighted if needed
							m_nDisplayedIcons[nIconNum] = iIcon;
							m_bHighlightedIcons[nIconNum] = pIcon->GetBool();

							break;
						}
						iIcon++;
					}

					//If too many icons have been defined for this map
					if( nIconNum > ( MAX_LIGHTBOARD_ICONS - 1 ) )
					{
						DevWarning( "Too many lightboard icons defined for map %s\n", pszCurrentLevelName );
						break;
					}

					nIconNum++;

				}//for each icon defined in this map
			}//if pIconsKey
		}//if pMapsKey
	} //if pIconKeysFile
}

//-----------------------------------------------------------------------------
// Purpose: Draws all the elements of the sign
//-----------------------------------------------------------------------------
void CVGUI_SP_ProgressSignScreen::Paint( void )
{
	float flCurrentAlpha = 255.0f;
	flCurrentAlpha = UpdateStartupSequence();

	RenderBackground();

	RenderLevelNumber( m_nCurrentLevel, flCurrentAlpha );

	m_pLevelProgressLabel->SetFgColor( Color( 0, 0, 0, flCurrentAlpha ) );
	RenderLevelProgress( m_nCurrentLevel, m_nTotalLevels, flCurrentAlpha );

	RenderIcons();

	if( m_nDirtOverlayID != -1 )
	{
		RenderDirtOverlays();
	}

	BaseClass::Paint();
}


//-----------------------------------------------------------------------------
// Purpose: Updates the data for the screen
//-----------------------------------------------------------------------------
void CVGUI_SP_ProgressSignScreen::OnTick( void )
{
	UpdateLevelData();

	BaseClass::OnTick();
}


#if defined( PORTAL2_PUZZLEMAKER )
//-----------------------------------------------------------------------------
// Purpose: Gets the icon data for the community map
//-----------------------------------------------------------------------------
void CVGUI_SP_ProgressSignScreen::UpdateCommunityLevelData( void )
{

	m_nStartupSequenceIndex = g_ProgressSignScreenKeys.FindStartupSequenceIndex( DEFAULT_INFO_PANEL_STARTUP_SEQUENCE );
	m_nDirtOverlayID = -1;//RandomInt( 0, DIRT_OVERLAY_TEXTURE_COUNT - 1 );

	char szLevelName[MAX_PATH];

	//Add the indices of all the available icons to a list
	CUtlVector< int > vecFreeIcons;
	for ( int i = 1; i < m_nNumInfoIcons; ++i )
	{
		vecFreeIcons.AddToTail( i );
	}

	//Keep track of the used icons
	CUtlVector< int > vecUsedIcons;
	int nIconNum = 0;

#if !defined( NO_STEAM )
	if ( BASEMODPANEL_SINGLETON.GetCurrentCommunityMapID() != 0 ) //Get the data from the published file
	{
		switch ( BASEMODPANEL_SINGLETON.GetCommunityMapQueueMode() )
		{
		case QUEUEMODE_USER_QUEUE:
		case QUEUEMODE_USER_COOP_QUEUE:
			{
				m_nCurrentLevel = BASEMODPANEL_SINGLETON.GetCurrentCommunityMapQueuePosition();
				m_nTotalLevels = BASEMODPANEL_SINGLETON.GetNumCommunityMapsInQueue();
				break;
			}
		case QUEUEMODE_QUICK_PLAY:
		case QUEUEMODE_COOP_QUICK_PLAY:
			{
				m_nCurrentLevel = BASEMODPANEL_SINGLETON.GetNumCommunityMapsPlayedThisSession();
				m_nTotalLevels = 0;
				break;
			}
		}

		DevMsg( "LightboardID: ConVar:%s -> MapID:%llu\n", cm_current_community_map.GetString(),  BASEMODPANEL_SINGLETON.GetCurrentCommunityMapID() );
		const PublishedFileInfo_t *pFileInfo = BASEMODPANEL_SINGLETON.GetCurrentCommunityMap();
		if ( pFileInfo != NULL )
		{
			V_snprintf( szLevelName, sizeof( szLevelName ), "%s", pFileInfo->m_rgchTitle );
			CUtlStringList vecTags;
			V_SplitString( pFileInfo->m_rgchTags, ",", vecTags );
			DevMsg( "Map Name: %s\n", pFileInfo->m_rgchTitle );
			DevMsg( "Map Tags:\n" );
			for ( int i = 0; i < vecTags.Count() && nIconNum < MAX_LIGHTBOARD_ICONS; ++i )
			{
				if ( AddIconForTag( vecTags[i], vecUsedIcons, vecFreeIcons, nIconNum ) )
				{
					DevMsg( "%s<--\n", vecTags[i] );
					nIconNum++;
				}
				else
				{
					DevMsg( "%s\n", vecTags[i] );
				}
			}
		}
	}
	else //Get the data from the preview map
#endif // !NO_STEAM
	{
		V_snprintf( szLevelName, sizeof( szLevelName ), "%s", "Preview" );
		m_nCurrentLevel = 0;
		m_nTotalLevels = 0;

		//Get the current tags from the puzzlemaker
		CUtlVector< const char * > vecTags;
		g_pPuzzleMaker->GetTagsForCurrentPuzzle( vecTags );

		for ( int i = 0; i < vecTags.Count() && nIconNum < MAX_LIGHTBOARD_ICONS; ++i )
		{
			if ( AddIconForTag( vecTags[i], vecUsedIcons, vecFreeIcons, nIconNum ) )
			{
				nIconNum++;
			}
		}
	}

	//Update the level progress label
	char szProgressNumbers[128];
	V_snprintf( szProgressNumbers, sizeof( szProgressNumbers ), "%02d/%02d", m_nCurrentLevel, m_nTotalLevels );
	if( m_pLevelProgressLabel && m_bInitializedLevelLabel )
	{
		m_pLevelProgressLabel->SetText( szProgressNumbers );
		m_pLevelProgressLabel->SetVisible( (m_nTotalLevels!=0) );	// Don't display this if we don't have an "end" map to progress towards
	}

	//The level name
	if( m_pLevelNameLabel && m_bInitializedLevelLabel )
	{
		m_pLevelNameLabel->SetText( szLevelName );
	}

	//Add some available icons to the list if there is room
	while ( nIconNum < MAX_LIGHTBOARD_ICONS )
	{
		//Add a random icon to the used list and remove it from the available list
		int nFreeIconIndex = vecFreeIcons[RandomInt( 0, vecFreeIcons.Count() - 1 )];
		vecUsedIcons.AddToTail( nFreeIconIndex );
		vecFreeIcons.FindAndRemove( nFreeIconIndex );

		//Set this icon to be displayed but not highlighted
		m_nDisplayedIcons[nIconNum] = nFreeIconIndex;
		m_bHighlightedIcons[nIconNum] = false;
		nIconNum++;
	}

	//Randomize the order of the used icons a little
	for ( int i = 0; i < vecUsedIcons.Count(); ++i )
	{
		int nSwap = RandomInt( 0, vecUsedIcons.Count() - 1 );
		if ( nSwap == i )
		{
			continue;
		}

		V_swap( m_nDisplayedIcons[i],	m_nDisplayedIcons[nSwap] );
		V_swap( m_bHighlightedIcons[i],	m_bHighlightedIcons[nSwap] );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Initializes the data for the community map tags
//-----------------------------------------------------------------------------
void CVGUI_SP_ProgressSignScreen::InitCommunityTagData( void )
{
	//Mapping all the community tags to the corresponding info icon
	m_TagToIconMap.AddToTail( TagToIcon_t( "Goo",							"goop" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Reflector Cube",				"laser_cube" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Turret",						"turret" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Faith Plate",					"plate_fling" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Light Bridge",					"bridges" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Tractor Beam",					"tbeams" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Bounce Gel",					"paint_bounce" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Speed Gel",						"paint_speed" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Laser Field",					"danger_field" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Weighted Cube Dropper",			"cube_drop" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Companion Cube Dropper",		"cube_drop" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Reflector Cube Dropper",		"cube_drop" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Edgeless Safety Cube Dropper",	"cube_drop" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Franken Cube Dropper",			"cube_drop" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Tractor Beam Polarity",			"tbeam_polarity" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Laser Catcher",					"laser_power" ) );
	m_TagToIconMap.AddToTail( TagToIcon_t( "Cube Button",					"cube_button" ) );

	//Find the total number of info icons
	int nNumInfoIcons = 0;
	while (  g_pszLightboardIcons[nNumInfoIcons] != NULL )
	{
		nNumInfoIcons++;
	}
	m_nNumInfoIcons = nNumInfoIcons;
}


//-----------------------------------------------------------------------------
// Purpose: Gets the index for the info icon corresponding to a community tag
//-----------------------------------------------------------------------------
int CVGUI_SP_ProgressSignScreen::GetInfoIconForTag( const char *pszTag )
{
	for ( int i = 0; i < m_TagToIconMap.Count(); ++i )
	{
		if ( !Q_stricmp( pszTag, m_TagToIconMap[i].m_pszTag ) )
		{
			//See if the icon requested is defined in the global list of icons
			for ( int j = 0; j < m_nNumInfoIcons; ++j )
			{
				//If the icon is found on the list
				if( !Q_stricmp( m_TagToIconMap[i].m_pszIcon, g_pszLightboardIcons[j] ) )
				{
					return j;
				}
			}
		}
	}

	return -1;
}


bool CVGUI_SP_ProgressSignScreen::AddIconForTag( const char *pszTag, CUtlVector<int> &vecUsedIcons, CUtlVector<int> &vecFreeIcons, int nIconNum )
{
	int nInfoIconIndex = GetInfoIconForTag( pszTag );
	if ( nInfoIconIndex != -1 )
	{
		bool bAddIcon = true;
		for ( int j = 0; j < MAX_LIGHTBOARD_ICONS; ++j )
		{
			if ( m_nDisplayedIcons[j] == nInfoIconIndex )
			{
				bAddIcon = false;
				break;
			}
		}
		if ( bAddIcon )
		{
			//Set this icon to be displayed and highlighted
			m_nDisplayedIcons[nIconNum] = nInfoIconIndex;
			m_bHighlightedIcons[nIconNum] = true;

			//Keep track of used and available icons
			vecUsedIcons.AddToTail( nInfoIconIndex );
			vecFreeIcons.FindAndRemove( nInfoIconIndex );

			return true;
		}
	}

	return false;
}

#endif //PORTAL2_PUZZLEMAKER
