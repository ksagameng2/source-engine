//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Object Director
//
//=============================================================================
#ifndef ASW_DIRECTOR_OBJECT_H
#define ASW_DIRECTOR_OBJECT_H
#ifdef _WIN32
#pragma once
#endif

class CASW_Director;

//=============================================================================
//
// CASW_Director_Object
//
class CASW_Director_Object
{
public:

	// Constructor.
	CASW_Director_Object();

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

	void InitialBarrelSpawn();

private:

	// Director.
	CASW_Director *m_pDirector;
};

#endif // ASW_DIRECTOR_OBJECT_H