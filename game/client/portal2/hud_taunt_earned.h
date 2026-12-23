#ifndef HUD_TAUNT_EARNED
#define HUD_TAUNT_EARNED
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/editablepanel.h>
#include "hudelement.h"
#include "radialmenu_taunt.h"

namespace vgui
{
	class Label;
	class ImagePanel;
};

class CHUDTauntEarned : public CHudElement, public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHUDTauntEarned, vgui::EditablePanel );
public:
	CHUDTauntEarned( const char *pElementName );

	virtual void PaintBackground( void );
	virtual void Paint( void );

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void PerformLayout( void );

	void OnTauntUnlocked( const TauntStatusData *pTaunt );

private:

	vgui::Label *m_pGestureLabel;
	vgui::ImagePanel *m_pGestureImage;
	Color m_rgbaCurrent;
};

#endif //HUD_TAUNT_EARNED
