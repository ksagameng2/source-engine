#ifndef _INCLUDED_ASW_PATHFINDER_H
#define _INCLUDED_ASW_PATHFINDER_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_basenpc.h"

class CASW_Path_Utils_NPC;

class CASW_Path_Utils
{
public:
	inline AI_Waypoint_t *BuildRoute( const Vector &vStart, const Vector &vEnd, CBaseEntity *pTarget, float goalTolerance, Navigation_t curNavType = NAV_NONE, int nBuildFlags = 0 );
	void DeleteRoute( AI_Waypoint_t *pWaypointList );
	AI_Waypoint_t *BuildRouteForHull( const Vector &vStart, const Vector &vEnd, CBaseEntity *pTarget, float goalTolerance, Hull_t eHull, Navigation_t curNavType = NAV_NONE, int nBuildFlags = 0 );
	AI_Waypoint_t *GetLastRoute() { return m_pLastRoute; }

private:
	CASW_Path_Utils_NPC* GetPathfinderNPC();

	CHandle<CASW_Path_Utils_NPC> m_hPathfinderNPC;
	AI_Waypoint_t *m_pLastRoute;
};

CASW_Path_Utils* ASWPathUtils();


inline AI_Waypoint_t *CASW_Path_Utils::BuildRoute( const Vector &vStart, const Vector &vEnd, 
										   CBaseEntity *pTarget, float goalTolerance, 
										   Navigation_t curNavType, int nBuildFlags )
{
	return BuildRouteForHull( vStart, vEnd, pTarget, goalTolerance, HULL_MEDIUMBIG, curNavType, nBuildFlags );
}


#endif // _INCLUDED_ASW_PATHFINDER_H