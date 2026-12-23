//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm NPC management class.
//
//=============================================================================
#ifndef ASW_NPC_MANAGER_H
#define ASW_NPC_MANAGER_H
#ifdef _WIN32
#pragma once
#endif

class CASW_Alien;

class IASWNPCManager
{
public:

	// Creation/Destruction.
	virtual void AddNPC( CASW_Alien *pNPC ) = 0;
	virtual void RemoveNPC( CASW_Alien *pNPC ) = 0;

	virtual int			GetNPCCount( ) = 0;
	virtual CASW_Alien	*GetNPC( int nIndex ) = 0;
};

// Singleton.
IASWNPCManager *ASWNPCMgr();

#endif // ASW_NPC_MANAGER_H

