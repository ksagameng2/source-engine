#ifndef _INCLUDED_ASW_FLOCK_SHARED_H
#define _INCLUDED_ASW_FLOCK_SHARED_H

#ifdef _WIN32
#pragma once
#endif

#if defined( CLIENT_DLL )
#define CASW_Flock C_ASW_Flock
#endif

#define MAX_FLOCK_MEMBERS 64
#define ASW_FLOCK_INTERPOLATION_TIME 0.2f
#define ASW_FLOCK_SIMULATION_TIME 0.1f

class CASW_Flock_Params
{
public:
	CASW_Flock_Params()
	{
		m_flFlockLeaderCohesion = 1.0f;
		m_flMaxFlockMemberDistance = 1024.0f;
	}

	float m_flFlockLeaderCohesion;
	float m_flMaxFlockMemberDistance;
};

#endif // _INCLUDED_ASW_FLOCK_SHARED_H