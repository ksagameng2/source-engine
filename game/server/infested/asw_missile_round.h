#ifndef _DEFINED_ASW_MISSILE_ROUND_H
#define _DEFINED_ASW_MISSILE_ROUND_H
#pragma once

#include "asw_grenade_vindicator.h"

class CASW_Missile_Round : public CBaseCombatCharacter
{
public:
	DECLARE_CLASS( CASW_Missile_Round, CBaseCombatCharacter );

#if !defined( CLIENT_DLL )
	DECLARE_DATADESC();
#endif

	static CASW_Missile_Round *Missile_Round_Create( int iDamage, float fRadius, int iClusters, const Vector &position, const QAngle &angles, const Vector &velocity, CBaseEntity *pOwner );	

	virtual void	Spawn( );
	virtual void	Precache( );
	virtual void	CreateEffects();

private:
	void			Touch( CBaseEntity *pOther );

	Vector			start;
	EHANDLE			m_hOwner;
	float				m_flDamage;
};


#endif // _DEFINED_ASW_MISSILE_ROUND_H
