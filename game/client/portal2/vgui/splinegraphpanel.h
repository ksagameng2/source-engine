//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Draw graph for Portal2 leaderboards
//
//=============================================================================//

#ifndef SPLINEGRAPHPANEL_H
#define SPLINEGRAPHPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/panel.h>
#include "utlvector.h"

//-----------------------------------------------------------------------------
// Purpose: Holds and displays a graph
//-----------------------------------------------------------------------------
class SplineGraphPanel : public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( SplineGraphPanel, vgui::Panel );

public:
	SplineGraphPanel(vgui::Panel *parent, const char *name);
	~SplineGraphPanel();

	void Init( uint32 unMin, uint32 unMax, uint32 unEntries, const uint32* pData, uint32 unDataCount );
	void ClearData();

protected:
	virtual void Paint();
	virtual void PerformLayout();

private:
	void GenerateGraph();

	// data
	uint32 m_unMin, m_unMax;
	uint32 m_unEntries;
	CUtlVector< uint32 > m_data;

	// render
	CUtlVector< int > m_yOnGraph;
};

#endif // SPLINEGRAPHPANEL_H
