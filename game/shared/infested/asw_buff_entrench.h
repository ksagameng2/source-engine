#ifndef _INCLUDED_ASW_BUFF_ENTRENCH_H
#define _INCLUDED_ASW_BUFF_ENTRENCH_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff_Entrench C_ASW_Buff_Entrench
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "asw_buff.h"

class CNewParticleEffect;

class CASW_Buff_Entrench : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_Entrench, CASW_Buff );
public:	

	CASW_Buff_Entrench();
	virtual ~CASW_Buff_Entrench();

	virtual void		Init( int iBuffID, float flDuration, bool bGenerateAttributes );
	virtual void		Update( float flFrameTime );
	virtual	bool			ShouldPreventMelee() { return true; }		// stop the player doing melee attacks while the buff is active

#ifdef CLIENT_DLL
	virtual void		AddEffects();
	virtual void		RemoveEffects();

	void Scan();
	void CreateRadiusBeamEdges( const Vector &vecStart, const Vector &vecDir, int iControlPoint );
	virtual void		AdjustMove( float flInputSampleTime, CUserCmd *pCmd );

	CUtlReference<CNewParticleEffect> m_hRadiusDisplay;
#else
#endif

};

#endif // _INCLUDED_ASW_BUFF_ENTRENCH_H