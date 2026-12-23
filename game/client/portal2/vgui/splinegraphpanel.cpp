//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include <vgui/ischeme.h>
#include <vgui/isurface.h>
#include <vgui/ivgui.h>
#include "splinegraphpanel.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

using namespace vgui;

DECLARE_BUILD_FACTORY( SplineGraphPanel );

ConVar cl_splinegraph_bucket( "cl_splinegraph_bucket", "10", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
SplineGraphPanel::SplineGraphPanel(Panel *parent, const char *name) : BaseClass(parent, name)
{
	m_unMin = m_unMax = 0;
	m_unEntries = 0;
}


SplineGraphPanel::~SplineGraphPanel()
{
	ClearData();
}


void SplineGraphPanel::Init( uint32 unMin, uint32 unMax, uint32 unEntries, const uint32* pData, uint32 unDataCount )
{
	m_unMin = unMin;
	m_unMax = unMax;
	m_unEntries = unEntries;

	m_data.Purge();
	m_data.CopyArray( pData, unDataCount );

	InvalidateLayout();
}


void SplineGraphPanel::ClearData()
{
	m_data.Purge();
	m_yOnGraph.Purge();
}


void SplineGraphPanel::Paint()
{
	if ( m_yOnGraph.Count() == 0 )
		return;

	// set render color
	surface()->DrawSetColor(GetFgColor());

	int width = GetWide();
	int height = GetTall();
	for ( int x=0; x<width; ++x )
	{
		surface()->DrawLine( x, height - m_yOnGraph[x], x, height );
	}
}


void SplineGraphPanel::PerformLayout()
{
	BaseClass::PerformLayout();

	GenerateGraph();
}


void SplineGraphPanel::GenerateGraph()
{
	uint32 unDataCount = m_data.Count();
	// do nothing if no data
	if ( unDataCount == 0 )
		return;

	// cleanup old graph
	m_yOnGraph.Purge();

	// get panel with and height
	int width = GetWide();
	int height = GetTall();

	m_yOnGraph.EnsureCount( width );
	if ( m_unMin == m_unMax )
	{
		m_yOnGraph.FillWithValue( height );
		return;
	}

	// convert bucket data into 2D graph control points base on panel width and height
	const float flMaxGraphHeight = height - 10;
	CUtlVector< Vector > controlPoints;
	controlPoints.EnsureCount( unDataCount );
	for ( uint32 i=0; i<unDataCount; ++i )
	{
		float x = RemapValClamped( i, 0, unDataCount - 1, 0.f, width );
		float y = RemapValClamped( m_data[i], 0, m_unEntries, 0.f, flMaxGraphHeight );

		controlPoints[i] = Vector( floor( x + 0.5f ), floor( y + 0.5f ), 0.f );
	}


	// Add offset to head of graph to make bell curve
	Vector vHead = controlPoints.Head();
	controlPoints.AddToHead( vHead );
	Vector vTail = controlPoints.Tail();
	controlPoints.AddToTail( vTail );


	for ( int i=0; i + 3 < controlPoints.Count(); ++i )
	{
		const Vector& p0 = controlPoints[i];
		const Vector& p1 = controlPoints[i+1];
		const Vector& p2 = controlPoints[i+2];
		const Vector& p3 = controlPoints[i+3];

		float flDiff = p2.x - p1.x;
		for ( float f=0.f; f<flDiff; f++ )
		{
			Vector output;
			float t = f/flDiff;
			Catmull_Rom_Spline( p0, p1, p2, p3, t, output );
			m_yOnGraph[ p1.x + f ] = output.y;
		}
	}
}
