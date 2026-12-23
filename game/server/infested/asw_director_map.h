//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Map Director
//
//=============================================================================
#ifndef ASW_DIRECTOR_MAP_H
#define ASW_DIRECTOR_MAP_H
#ifdef _WIN32
#pragma once
#endif

class CASW_Director;
class CASW_Marine;
class CBaseEntity;

//=============================================================================
//
// CASW_Director_Map
//
class CASW_Director_Map
{
public:

	// Constructor.
	CASW_Director_Map();

	// Initialization/Shutdown.
	bool Init( CASW_Director *pDirector );
	void Shutdown();
	bool LevelInit();
	void FirstThink();

	// Message.
	bool ReceiveMessage( unsigned int nId, int nParam0 = 0, int nParam1 = 0 );

	// Update.
	void DirectorPreFrameUpdate()	{}
	void DirectorFrameUpdate();

private:

	// Rooms.
	void UpdateRooms();
	void OnEscapeRoomStart( CASW_Marine *pMarine );

private:

	// Director.
	CASW_Director *m_pDirector;

	bool m_bFiredEscapeRoom;
};



#endif // ASW_DIRECTOR_MAP_H