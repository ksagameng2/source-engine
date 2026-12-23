#ifndef _INCLUDED_ASW_BUFF_INSTANTFREEZE_H
#define _INCLUDED_ASW_BUFF_INSTANTFREEZE_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff_Disease C_ASW_Buff_Disease
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "asw_buff.h"

class CNewParticleEffect;

class CASW_Buff_InstantFreeze : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_InstantFreeze, CASW_Buff );
public:	

	CASW_Buff_InstantFreeze();
	virtual ~CASW_Buff_InstantFreeze();

#ifdef GAME_DLL
	virtual void		Update( float flFrameTime );
#endif
};

#endif // _INCLUDED_ASW_BUFF_INSTANTFREEZE_H