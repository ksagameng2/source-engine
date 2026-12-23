//========= Copyright © 1996-2005, Valve LLC, All rights reserved. ============
//
//=============================================================================
#include "cbase.h"
#include "dota_team.h"
#include "entitylist.h"
#include "util.h"
#include "dota_npc_base.h"
#include "dota_fog_of_war.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define MAX_TEAM_SIZE 5

LINK_ENTITY_TO_CLASS( dota_team, CDOTATeam );

IMPLEMENT_SERVERCLASS_ST( CDOTATeam, DT_DOTATeam )
END_SEND_TABLE()

//-----------------------------------------------------------------------------
// Purpose: Constructor.
//-----------------------------------------------------------------------------
CDOTATeam::CDOTATeam()
{

}

int CDOTATeam::ShouldTransmitToPlayer( CBasePlayer* pRecipient, CBaseEntity* pEntity )
{
	//We're in the same team
	if ( pEntity->GetTeamNumber() == GetTeamNumber() )
		return FL_EDICT_ALWAYS;
	else
	{
		//We are not on the same team
		if ( pEntity->MyNextBotPointer() || (pEntity->GetParent() && pEntity->GetParent()->MyNextBotPointer()) )
		{
			if ( (pEntity->GetParent() && pEntity->GetParent()->MyNextBotPointer()) )
			{
				pEntity = pEntity->GetParent();
			}

			CDOTA_BaseNPC *pNPC = ToDOTABaseNPC( pEntity );

			if ( pNPC )
			{
				//Has anyone on my team seen me?
				//If so, then only send me if the camera is around
				//If they haven't seen me then don't send me
				if ( g_DOTAFogOfWarSystem.CanBeSeenByTeam( pNPC, GetTeamNumber() ) == true )
					return FL_EDICT_ALWAYS;
				else
					return FL_EDICT_DONTSEND;
			}
		}
		else 
		{
			// Always send everything else
			return FL_EDICT_ALWAYS;
		}
	}

	return FL_EDICT_DONTSEND;
}

int CDOTATeam::GetPlayerTeamSlot( int iIndex )
{
	for( int i = 0; i < m_aPlayers.Count(); i++ )
	{
		if ( GetPlayer(i)->entindex() == iIndex )
			return i + 1;
	}

	return 1;
}


bool CDOTATeam::IsTeamFull( )
{
	return m_aPlayers.Count() >= MAX_TEAM_SIZE;
}