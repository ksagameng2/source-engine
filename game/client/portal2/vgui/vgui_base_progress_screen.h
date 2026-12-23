//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#ifndef VGUI_BASE_PROGRESSSIGNSCREEN_H
#define VGUI_BASE_PROGRESSSIGNSCREEN_H

#include "c_vguiscreen.h"

const int MAX_LIGHTBOARD_ICONS = 10;
const int DIRT_OVERLAY_TEXTURE_COUNT = 3;

extern const char *DEFAULT_INFO_PANEL_STARTUP_SEQUENCE;
extern const char *g_pszLightboardIcons[];

struct ProgressSignStartupSequence_t
{
	char m_szName[128];

	//Flicker rates
	float m_flFlickerRateMin;
	float m_flFlickerRateMax;
	float m_flFlickerQuickMin;
	float m_flFlickerQuickMax;

	//Delays for displaying all the elements
	float m_flBGLength;
	float m_flNumDelay;
	float m_flProgDelay;
	float m_flIconDelay;
};

typedef CUtlVector<ProgressSignStartupSequence_t> ProgressSignStartupSequenceVector_t;

//-----------------------------------------------------------------------------
// The keys for the icons used in each map
//-----------------------------------------------------------------------------
class CProgressSignScreenKeys : public CAutoGameSystem
{
public:
	CProgressSignScreenKeys( char const *name );

	virtual bool Init();

	KeyValues *GetSPIconKeyValues( void );
	KeyValues *GetMPIconKeyValues( void );
	void GetStartupSequences( int nIndex, ProgressSignStartupSequence_t &sequence );
	int FindStartupSequenceIndex( const char *pszSequenceName );
	int GetRandomStartupSequenceIndex( void );

private:
	KeyValues *m_pPreloadedSPIconKeys;
	KeyValues *m_pPreloadedMPIconKeys;

	bool SetupStartupSequenecs( void );
	bool m_bStartupSequencesInitiailized;

	ProgressSignStartupSequenceVector_t m_StartupSequences;
};

extern CProgressSignScreenKeys g_ProgressSignScreenKeys;

//-----------------------------------------------------------------------------
// The base class for the sp and mp light board progress screens
//-----------------------------------------------------------------------------
class CVGUI_Base_ProgressSignScreen : public CVGuiScreenPanel
{
	DECLARE_CLASS( CVGUI_Base_ProgressSignScreen, CVGuiScreenPanel );

public:
	CVGUI_Base_ProgressSignScreen( vgui::Panel *parent, const char *panelName );
	virtual ~CVGUI_Base_ProgressSignScreen();

	virtual bool Init( KeyValues *pKeyValues, VGuiScreenInitData_t *pInitData );
	virtual void OnTick( void );

protected:
	void BeginStartupSequence( void );
	float UpdateStartupSequence( void );

	void ResetLevelData( void );

	//Rendering
	void RenderBackground( void );
	void RenderLevelNumber( int nLevelNumber, float flAlpha );
	void RenderLevelProgress( int nCurrentLevel, int nTotalLevels, float flAlpha );
	void RenderIcons( void );
	void RenderDirtOverlays( void );

	//Icons
	int m_nDisplayedIcons[MAX_LIGHTBOARD_ICONS];
	bool m_bHighlightedIcons[MAX_LIGHTBOARD_ICONS];

	//Startup sequence
	int m_nStartupSequenceIndex;
	bool m_bStartingUp;
	int m_nSU_Dirt_CurAlpha;
		
	//Visibility
	int m_nMaxBGAlpha;
	float m_flGreyedIconAlpha;

	//Dirt overlays
	int m_nDirtOverlayID;

private:
	//Textures
	int	m_nBackgroundTextureID;
	int	m_nNumberTextureID;
	int	m_nProgBarTextureID;
	int	m_nIconsTextureID;

	//Startup sequence
	float m_flSU_StartTime;
	float m_flSU_Length;
	int m_nSU_BG_CurAlpha;
	float m_flSU_IconAlphaScale;
	float m_flSU_ProgressLabelAlpha;
	bool m_bIsEnabledOld;

	//Flickers
	float m_flSU_FlickerRate;
	float m_flSU_LastFlicker;
	float m_flSU_FlickerRateQuick;

	//Dirt overlays
	int	m_nDirtOverlayTextures[DIRT_OVERLAY_TEXTURE_COUNT];

	bool m_bIsAlreadyVisible;
};

#endif //VGUI_BASE_PROGRESSSIGNSCREEN_H
