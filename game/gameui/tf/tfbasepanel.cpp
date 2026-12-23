//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#include "TFBasePanel.h"

#include "EngineInterface.h"
#include "steam/steam_api.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CTFBasePanel	*g_pTFBasePanel = NULL;

//-----------------------------------------------------------------------------
// Purpose: singleton accessor
//-----------------------------------------------------------------------------
CBasePanel *BasePanel()
{
	return g_pTFBasePanel;
}

//-----------------------------------------------------------------------------
// Purpose: singleton accessor (constructs)
//-----------------------------------------------------------------------------
CBasePanel *BasePanelSingleton()
{
	if ( !g_pTFBasePanel )
	{
		g_pTFBasePanel = new CTFBasePanel();
	}
	return g_pTFBasePanel;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CTFBasePanel::CTFBasePanel()
: BaseClass( "TFBasePanel" )
{
}

//-----------------------------------------------------------------------------
CTFBasePanel::~CTFBasePanel()
{
}

