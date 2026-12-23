//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#if defined( PORTAL2 )
#pragma once
#include "../../shared/portal/portal_placement.h"
#ifndef PORTAL_ANALOG_SUCCESS_NO_BUMP
#define PORTAL_ANALOG_SUCCESS_NO_BUMP 1.0f
#define PORTAL_ANALOG_SUCCESS_BUMPED 0.3f
#define PORTAL_ANALOG_SUCCESS_CANT_FIT 0.1f
#define PORTAL_ANALOG_SUCCESS_CLEANSER 0.028f
#define PORTAL_ANALOG_SUCCESS_OVERLAP_LINKED 0.027f
#define PORTAL_ANALOG_SUCCESS_NEAR 0.0265f
#define PORTAL_ANALOG_SUCCESS_INVALID_VOLUME 0.026f
#define PORTAL_ANALOG_SUCCESS_INVALID_SURFACE 0.025f
#define PORTAL_ANALOG_SUCCESS_PASSTHROUGH_SURFACE 0.0f
#endif

#include "../../shared/paint/paint_shareddefs.h"

// The SDK portal gun uses values below 0.5 for failures, including distinct fizzle effects.
inline float PortalPlacementAnalogResult( PortalPlacementResult_t result )
{
	switch ( result )
	{
	case PORTAL_PLACEMENT_SUCCESS:
	case PORTAL_PLACEMENT_BUMPED:
	case PORTAL_PLACEMENT_USED_HELPER:
		return PORTAL_ANALOG_SUCCESS_NO_BUMP;
	case PORTAL_PLACEMENT_CANT_FIT: return PORTAL_ANALOG_SUCCESS_CANT_FIT;
	case PORTAL_PLACEMENT_CLEANSER: return PORTAL_ANALOG_SUCCESS_CLEANSER;
	case PORTAL_PLACEMENT_OVERLAP_LINKED:
	case PORTAL_PLACEMENT_OVERLAP_PARTNER_PORTAL:
		return PORTAL_ANALOG_SUCCESS_OVERLAP_LINKED;
	case PORTAL_PLACEMENT_INVALID_VOLUME: return PORTAL_ANALOG_SUCCESS_INVALID_VOLUME;
	case PORTAL_PLACEMENT_PASSTHROUGH_SURFACE: return PORTAL_ANALOG_SUCCESS_PASSTHROUGH_SURFACE;
	default: return PORTAL_ANALOG_SUCCESS_INVALID_SURFACE;
	}
}
#else
#ifndef PORTAL_PLACEMENT_H
#define PORTAL_PLACEMENT_H
#ifdef _WIN32
#pragma once
#endif


struct CPortalCornerFitData;

bool FitPortalOnSurface( const CProp_Portal *pIgnorePortal, Vector &vOrigin, const Vector &vForward, const Vector &vRight, 
						 const Vector &vTopEdge, const Vector &vBottomEdge, const Vector &vRightEdge, const Vector &vLeftEdge, 
						 int iPlacedBy, ITraceFilter *pTraceFilterPortalShot, 
						 int iRecursions = 0, const CPortalCornerFitData *pPortalCornerFitData = 0, const int *p_piIntersectionIndex = 0, const int *piIntersectionCount = 0 );
bool IsPortalIntersectingNoPortalVolume( const Vector &vOrigin, const QAngle &qAngles, const Vector &vForward );
bool IsPortalOverlappingOtherPortals( const CProp_Portal *pIgnorePortal, const Vector &vOrigin, const QAngle &qAngles, bool bFizzle = false );
float VerifyPortalPlacement( const CProp_Portal *pIgnorePortal, Vector &vOrigin, QAngle &qAngles, int iPlacedBy, bool bTest = false );


#endif // PORTAL_PLACEMENT_H

#endif // PORTAL2
