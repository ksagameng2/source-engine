#ifndef DOTA_CHARACTER_BUILDING_H
#define DOTA_CHARACTER_BUILDING_H
#ifdef _WIN32
#pragma once
#endif

#include "dota_npc_base.h"
#include "ai_localnavigator.h"

class CDOTA_BaseNPC_Building : public CDOTA_BaseNPC
{
	DECLARE_CLASS( CDOTA_BaseNPC_Building, CDOTA_BaseNPC );
public:

	DECLARE_DATADESC();
	DECLARE_ENT_SCRIPTDESC();

	DECLARE_NETWORKCLASS();

	void Spawn( void );
	void UpdateOnRemove( void );
	bool IsVulnerableOnCreepSpawn( void );
	void GetLinkedTower( HSCRIPT entities );
	void GetBuildingName( void );
	int GetUpgradeIdentifier( void );

	virtual bool IsBuilding( void ) { return true; }

private:

	Obstacle_t m_obstacle;
	string_t m_iszLinkedUnit;
	bool m_bVulnerableOnCreepSpawn;
	int m_iLane;
	int m_iUpgradeIdentifier;
};

class CDOTA_BaseNPC_Tower : public CDOTA_BaseNPC_Building
{
public:
	DECLARE_CLASS( CDOTA_BaseNPC_Tower, CDOTA_BaseNPC_Building );
	virtual bool IsTower( void ) { return true; }
};

#endif //DOTA_CHARACTER_BUILDING_H