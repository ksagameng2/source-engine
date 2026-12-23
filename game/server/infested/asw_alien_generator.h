#ifndef _INCLUDED_ASW_ALIEN_GENERATOR_H
#define _INCLUDED_ASW_ALIEN_GENERATOR_H
#ifdef _WIN32
#pragma once
#endif

#include "iasw_spawnable_npc.h"
#include "asw_spawner.h"

class CASW_Alien;

class CASW_Alien_Generator : public CASW_Spawner
{
public:
	DECLARE_CLASS( CASW_Alien_Generator, CASW_Spawner );
	DECLARE_DATADESC();

	CASW_Alien_Generator();
	virtual ~CASW_Alien_Generator();

	virtual void Spawn();
	virtual void Precache();
	virtual void SpawnerThink();
	virtual const Vector& GetSpawnPosition();

	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual bool Dissolve( const char *pMaterialName, float flStartTime, bool bNPCOnly, int nDissolveType );

	Vector m_vecSpawnPosition;
};

#endif /* _INCLUDED_ASW_ALIEN_GENERATOR_H */