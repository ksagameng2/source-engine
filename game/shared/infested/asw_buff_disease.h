#ifndef _INCLUDED_ASW_BUFF_DISEASE_H
#define _INCLUDED_ASW_BUFF_DISEASE_H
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

class CASW_Buff_Disease : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_Disease, CASW_Buff );
public:	

	CASW_Buff_Disease();
	virtual ~CASW_Buff_Disease();

	// two different models for disease spread
	enum InfectionMode_t
	{
		kINFECT_ON_DEATH,  ///< disease spreads from this alien to others only when this alien dies
		kINFECT_AT_INTERVALS, ///< disease spreads from this alien to others at regular intervals in time
	};

	/// const static integral type lets the compiler elide the unused code path (like an #ifdef) 
	const static InfectionMode_t sm_nInfectMode = kINFECT_ON_DEATH;

#ifdef GAME_DLL
	virtual void	Update( float flFrameTime );
	virtual void	OnOuterEvent_Killed( const CTakeDamageInfo& info );

	float m_flDiseaseSpreadTime;

protected:
	void InfectNearbyAliens( float flWithinRadius );
#endif
};

#endif // _INCLUDED_ASW_BUFF_DISEASE_H