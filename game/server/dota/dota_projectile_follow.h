//========= Copyright © 1996-2001, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef DOTA_PROJECTILE_FOLLOW_H
#define DOTA_PROJECTILE_FOLLOW_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "dota_projectile.h"
#include "dota_attack_records.h"


class CDOTA_Projectile_Follow : public CDOTA_Projectile
{
public:
	CDOTA_Projectile_Follow()
	{
		m_pRecord = NULL;
	}

	~CDOTA_Projectile_Follow();

	DECLARE_CLASS( CDOTA_Projectile_Follow, CDOTA_Projectile );
	DECLARE_ENT_SCRIPTDESC();

	void Spawn( void );

	void SetThinkFunction( void ) { }

	void CreateEffectPosition( const char *pEffect, Vector vOrigin );
	void CreateEffectEntity( const char *pEffect, HSCRIPT hEnt );

	void PerformCustomPhysics( Vector *pNewPosition, Vector *pNewVelocity, QAngle *pNewAngles, QAngle *pNewAngVelocity );
	
	CDOTA_AttackRecord *m_pRecord;
};

#endif //DOTA_PROJECTILE_FOLLOW_H
