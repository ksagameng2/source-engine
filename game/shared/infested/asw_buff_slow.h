#ifndef _INCLUDED_ASW_BUFF_SLOW_H
#define _INCLUDED_ASW_BUFF_SLOW_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff_Slow C_ASW_Buff_Slow
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "asw_buff.h"
#include "utlsortvector.h"

	// really a debuff: after a few seconds, the alien splits in twain
class CASW_Buff_Slow : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_Slow, CASW_Buff );
public:	

#ifdef GAME_DLL

	virtual void Init( int iBuffID, float flDuration, bool bGenerateAttributes );
	virtual void BuffRemoved();

protected:

	float m_flSlowFactor; 

#endif
};



#endif // _INCLUDED_ASW_BUFF_SLOW_H