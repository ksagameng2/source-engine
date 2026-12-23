#ifndef DOTA_CHARACTER_CREEP_H
#define DOTA_CHARACTER_CREEP_H
#ifdef _WIN32
#pragma once
#endif

#include "dota_npc_base.h"
#include "ai_localnavigator.h"

class CDOTA_BaseNPC_Creep : public CDOTA_BaseNPC
{
	DECLARE_CLASS( CDOTA_BaseNPC_Creep, CDOTA_BaseNPC );

public:
	void Precache( void );
	void Spawn( void );
	void PostNPCInit( void );
	int	SelectSchedule( void );
	void StartTask( const Task_t *pTask );
	void GatherConditions( void );
	void UpdateLanePath( void );
	int TranslateSchedule( int scheduleType );

	//DEFINE_CUSTOM_AI;
};


#endif //DOTA_CHARACTER_CREEP_H