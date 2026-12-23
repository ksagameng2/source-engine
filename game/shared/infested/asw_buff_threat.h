#ifndef _INCLUDED_ASW_BUFF_THREAT_H
#define _INCLUDED_ASW_BUFF_THREAT_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff_Threat C_ASW_Buff_Threat
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "asw_buff.h"

class CASW_Buff_Threat : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_Threat, CASW_Buff );
public:	

#ifdef GAME_DLL
	virtual void			OnOuterAddThreat( CBaseEntity *pThreatSource, float *pThreat );
#endif
};

#endif // _INCLUDED_ASW_BUFF_THREAT_H