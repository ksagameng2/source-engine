//========= Copyright © 1996-2005, Valve LLC, All rights reserved. ============
//
//=============================================================================
#ifndef DOTA_TEAM_H
#define DOTA_TEAM_H
#ifdef _WIN32
#pragma once
#endif

#include "utlvector.h"
#include "team.h"
#include "dota_shareddefs.h"


//=============================================================================
// D OTA Teams.
//
class CDOTATeam : public CTeam
{
	DECLARE_CLASS( CDOTATeam, CTeam );
	DECLARE_SERVERCLASS();

public:

	CDOTATeam();

	virtual int		ShouldTransmitToPlayer( CBasePlayer* pRecipient, CBaseEntity* pEntity );

	int GetPlayerTeamSlot( int iIndex );

	bool IsTeamFull( );

};


#endif // TF_TEAM_H
