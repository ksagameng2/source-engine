//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Item Director
//
//=============================================================================
#ifndef ASW_DIRECTOR_ITEM_H
#define ASW_DIRECTOR_ITEM_H
#ifdef _WIN32
#pragma once
#endif

class CASW_Director;

//=============================================================================
//
// CASW_Director_Item
//
class CASW_Director_Item
{
public:

	// Constructor.
	CASW_Director_Item();

	// Initialization/Shutdown.
	bool Init( CASW_Director *pDirector );
	void Shutdown();
	bool LevelInit();
	void FirstThink();

	// Message.
	bool ReceiveMessage( unsigned int nId, int nParam0 = 0, int nParam1 = 0 );

	// Update.
	void DirectorPreFrameUpdate()		{}
	void DirectorFrameUpdate()			{}

private:

	// Spawn.
	void InitialItemCrateSpawn();

private:

	// Director.
	CASW_Director *m_pDirector;
};


#endif // ASW_DIRECTOR_ITEM_H