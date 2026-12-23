//============== Copyright (c) Valve Corporation, All rights reserved. =================//
//
// A radial menu-specific subclass of CPolygonButton
//
//=====================================================================================//

#ifndef RADIAL_BUTTON_H
#define RADIAL_BUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "polygonbutton.h"

class CRadialMenu;

class CRadialButton : public CPolygonButton
{
	DECLARE_CLASS_SIMPLE( CRadialButton, CPolygonButton );

public:
	CRadialButton( vgui::Panel *parent, const char *panelName );
	virtual ~CRadialButton();

	void ShowSubmenuIndicator( bool state );

	void SetPassthru( CRadialButton *button );

	void SetImage( const char *lpszImage );

	void GetImagePos( int &x, int &y );

	vgui::ImagePanel* GetIcon() { return m_pIcon; }

	CRadialButton *GetPassthru( void );

	void UpdateHotspots( KeyValues *data );

	Color GetRadialFgColor( void );
	Color GetRadialBgColor( void );

	void SetMaxScale( float fMaxScale );
	
	void GetHotspotBounds( int *minX, int *minY, int *maxX, int *maxY );

	virtual void PerformLayout( void );
	virtual void PaintBackground( void );
	virtual void PaintBorder( void );
	virtual void Paint( void );
	virtual void ApplySchemeSettings( vgui::IScheme *scheme );

	void SetChosen( bool chosen );
	
	void SetFakeArmed( bool armed );
	bool IsFakeArmed() { return m_fakeArmed; }

	virtual void OnCursorEntered( void );
	virtual void OnMousePressed( vgui::MouseCode code );
	bool IsChosen( void );

	void SetPulse( bool bPulse );

	int GetGLaDOSResponse( void ) const;
	void SetGLaDOSResponse( int nResponse );

private:
	CUtlVector< Vector2D > m_unscaledSubmenuPoints;
	vgui::Vertex_t *m_submenuPoints;
	int m_numSubmenuPoints;

	int m_nMainMaterial;
	bool m_hasBorders;

	Color m_disabledBgColor;
	Color m_disabledFgColor;

	Color m_chosenBgColor;
	Color m_chosenFgColor;
	bool m_chosen;

	Color m_armedBgColor;
	Color m_armedFgColor;
	bool m_fakeArmed;

	bool m_hasSubmenu;

	float m_fMaxScale;

	bool m_bPulse;

	int m_nGLaDOSResponse;

	vgui::HFont m_armedFont;
	vgui::HFont m_defaultFont;

	CRadialButton *m_passthru;
	CRadialMenu *m_parent;

	vgui::ImagePanel *m_pIcon;
};

#endif // RADIAL_BUTTON_H
