#ifndef _INCLUDED_ASW_BUFF_MAKE_FRIENDLY_H
#define _INCLUDED_ASW_BUFF_MAKE_FRIENDLY_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff_Make_Friendly C_ASW_Buff_Make_Friendly
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "asw_buff.h"

class CNewParticleEffect;

class CASW_Buff_Make_Friendly : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_Make_Friendly, CASW_Buff );
public:	

	CASW_Buff_Make_Friendly();
	virtual ~CASW_Buff_Make_Friendly();

	virtual void Init( int iBuffID, float flDuration, bool bGenerateAttributes );
	virtual void BuffRemoved();

#ifdef GAME_DLL
	virtual void		Update( float flFrameTime );

	float m_flEnemyCheckTime;
#endif
};

#endif // _INCLUDED_ASW_BUFF_MAKE_FRIENDLY_H