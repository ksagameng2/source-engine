#ifndef _INCLUDED_ASW_BUFF_FRIENDLYPARASITE_H
#define _INCLUDED_ASW_BUFF_FRIENDLYPARASITE_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff_Friendly_Parasite C_ASW_Buff_Friendly_Parasite
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "asw_buff.h"


class CASW_Buff_Friendly_Parasite : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_Friendly_Parasite, CASW_Buff );
public:	

	CASW_Buff_Friendly_Parasite();
	virtual ~CASW_Buff_Friendly_Parasite();

#ifdef GAME_DLL
	virtual void	Update( float flFrameTime );
	virtual void	OnOuterEvent_Killed( const CTakeDamageInfo& info );
#endif
};

#endif // _INCLUDED_ASW_BUFF_FRIENDLYPARASITE_H