//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TFBASEPANEL_H
#define TFBASEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "BasePanel.h"

//-----------------------------------------------------------------------------
// Purpose: This is the panel at the top of the panel hierarchy for GameUI
//			It handles all the menus, background images, and loading dialogs
//-----------------------------------------------------------------------------
class CTFBasePanel : public CBasePanel
{
	DECLARE_CLASS_SIMPLE( CTFBasePanel, CBasePanel );

public:
	CTFBasePanel();
	virtual ~CTFBasePanel();

};


#endif // TFBASEPANEL_H
