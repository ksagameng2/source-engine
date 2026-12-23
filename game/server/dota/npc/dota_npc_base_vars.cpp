#include "cbase.h"
#include "dota_npc_base.h"
#include "dota_player.h"
#include "ai_pathfinder.h"
#include "ai_route.h"
#include "vscript_server.h"
#include "eventqueue.h"


void CDOTA_BaseNPC::SetStartingValues( void )
{
	SetMaxHealth( m_iStartingMaxHealth);
	SetMaxMana( m_iStartingMaxMana);

	SetHealth( GetMaxHealth() );
	SetMana( GetMaxMana() );

// 	SetDistLook( m_iAcquisitionRange );
	SetStartingTeam();

	CreateAbilities();
}

void CDOTA_BaseNPC::SetAcquisitionRange( int iRange )
{
	m_iAcquisitionRange = iRange;
}

void CDOTA_BaseNPC::SetStartingTeam( void )
{
	if ( GetTeamNumber() == TEAM_UNASSIGNED )
	{
		ChangeTeam( m_iTeamName );
	}
}
