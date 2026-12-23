//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#include "EpisodicBasePanel.h"

#include "EngineInterface.h"
#include "steam/steam_api.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CEpisodicBasePanel	*g_pEpisodicBasePanel = NULL;

//-----------------------------------------------------------------------------
// Purpose: singleton accessor
//-----------------------------------------------------------------------------
CBasePanel *BasePanel()
{
	return g_pEpisodicBasePanel;
}

//-----------------------------------------------------------------------------
// Purpose: singleton accessor (constructs)
//-----------------------------------------------------------------------------
CBasePanel *BasePanelSingleton()
{
	if ( !g_pEpisodicBasePanel )
	{
		g_pEpisodicBasePanel = new CEpisodicBasePanel();
	}
	return g_pEpisodicBasePanel;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CEpisodicBasePanel::CEpisodicBasePanel()
: BaseClass( "EpisodicBasePanel" )
{
}

//-----------------------------------------------------------------------------
CEpisodicBasePanel::~CEpisodicBasePanel()
{
}

