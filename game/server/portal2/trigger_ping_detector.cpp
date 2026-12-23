//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Detects a player placing a "ping" indicator within a specified area
//
//==========================================================================//

#include "cbase.h"
#include "triggers.h"
#include "gameeventlistener.h"
#include "portal_mp_gamerules.h"

class CTriggerPingDetector : public CBaseTrigger, public CGameEventListener
{
public:
	DECLARE_CLASS( CTriggerPingDetector, CBaseTrigger );
	DECLARE_DATADESC();

	//-----------------------------------------------------------------------------
	virtual void Spawn( void )
	{
		ClearSpawnFlags();
		BaseClass::Spawn();
		InitTrigger();
		ListenForGameEvent( "portal_player_ping" );
	}

	//-----------------------------------------------------------------------------
	virtual void FireGameEvent( IGameEvent *event )
	{
		const char *name = event->GetName();
		if ( Q_strcmp( name, "portal_player_ping" ) == 0 )
		{
			int nPlayerTeam = TEAM_INVALID;
			int	playerId = event->GetInt( "userid", 0 );
			
			Vector vecPingPos;
			vecPingPos.x = event->GetFloat( "ping_x", 0.0f );
			vecPingPos.y = event->GetFloat( "ping_y", 0.0f );
			vecPingPos.z = event->GetFloat( "ping_z", 0.0f );

			for ( int i = 1; i <= MAX_PLAYERS; i++ )
			{
				CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
				if ( pPlayer && pPlayer->GetUserID() == playerId )
				{
					nPlayerTeam = pPlayer->GetTeamNumber();
					break;
				}
			}

			Ray_t shotRay;
			shotRay.Init( vecPingPos, vecPingPos );
			trace_t tr;
			enginetrace->ClipRayToEntity( shotRay, MASK_ALL, this, &tr );

			if ( tr.DidHitNonWorldEntity() && tr.m_pEnt == this )
			{
				if ( nPlayerTeam == TEAM_RED )
				{
					m_OnOrangePlayerPinged.FireOutput( NULL, NULL );
				}
				else
				{
					m_OnBluePlayerPinged.FireOutput( NULL, NULL );
				}
			}
		}
	}

private:
	COutputEvent	m_OnOrangePlayerPinged;
	COutputEvent	m_OnBluePlayerPinged;
};

BEGIN_DATADESC( CTriggerPingDetector )
	DEFINE_OUTPUT( m_OnOrangePlayerPinged,	"OnOrangePlayerPinged" ),
	DEFINE_OUTPUT( m_OnBluePlayerPinged,	"OnBluePlayerPinged" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( trigger_ping_detector, CTriggerPingDetector );
