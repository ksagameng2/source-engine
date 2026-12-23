#ifndef _INCLUDED_ASW_BUFF_GHOST_TRAIL_H
#define _INCLUDED_ASW_BUFF_ENTRENCH_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff_Ghost_Trail C_ASW_Buff_Ghost_Trail
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "asw_buff.h"

class CNewParticleEffect;

class CASW_Buff_Ghost_Trail : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_Ghost_Trail, CASW_Buff );
public:	

	CASW_Buff_Ghost_Trail();
	virtual ~CASW_Buff_Ghost_Trail();

	virtual void		Update( float flFrameTime );

#ifdef CLIENT_DLL
	float m_flNextGhostTrailTime;
#else
#endif

};

#endif // _INCLUDED_ASW_BUFF_GHOST_TRAIL_H