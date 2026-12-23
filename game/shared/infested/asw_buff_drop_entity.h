#ifndef _INCLUDED_ASW_BUFF_DROP_HEALTH_H
#define _INCLUDED_ASW_BUFF_DROP_HEALTH_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff_Drop_Entity C_ASW_Buff_Drop_Entity
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "asw_buff.h"

class CASW_Buff_Drop_Entity : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_Drop_Entity, CASW_Buff );
public:	

#ifdef GAME_DLL
	CASW_Buff_Drop_Entity();
	virtual void			Init( int iBuffID, float flDuration, bool bGenerateAttributes );
	virtual void			OnOuterTakeDamage( const CTakeDamageInfo& info );

	float m_flLastDropTime;
	int m_iNumDropped;

	const char *m_szDropEntity;
	float m_flDropFlatSpeed;
#endif
};

#endif // _INCLUDED_ASW_BUFF_ENTRENCH_H