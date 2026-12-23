//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: Coop player spawn positions
//
//=====================================================================================//

#include "cbase.h"
#include "gamerules.h"
#include "player.h"
#include "items.h"
#include "engine/ienginesound.h"
#include "team.h"
#include "tier1/utlsortvector.h"
#include "portal_mp_gamerules.h"

#include "CegClientWrapper.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"	

extern int g_iPortalGunPlayerTeam;

class CInfo_Coop_Spawn : public CBaseAnimating
{
public:
	DECLARE_CLASS( CInfo_Coop_Spawn, CBaseAnimating );
	DECLARE_DATADESC();

	void Activate( void );
	void InputEnable( inputdata_t &inputdata );
	void InputDisable( inputdata_t &inputdata );
	void InputSetAsActiveSpawn( inputdata_t &inputdata );
	void UpdateOnRemove( void );
	bool StringCompare( const char *first, const char *second );

	int DrawDebugTextOverlays();

	bool m_bEnabled;
	int m_iStartingTeam;
	bool m_bForceGunOnSpawn;
};

BEGIN_DATADESC( CInfo_Coop_Spawn )
	DEFINE_KEYFIELD( m_bEnabled, FIELD_BOOLEAN, "Enabled" ),
	DEFINE_KEYFIELD( m_iStartingTeam, FIELD_INTEGER, "StartingTeam" ),
	DEFINE_KEYFIELD( m_bForceGunOnSpawn, FIELD_BOOLEAN, "ForceGunOnSpawn" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),

	DEFINE_INPUTFUNC( FIELD_VOID, "SetAsActiveSpawn", InputSetAsActiveSpawn ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( info_coop_spawn, CInfo_Coop_Spawn );

static CUtlVector<CInfo_Coop_Spawn *> s_SpawnLocations;

void CInfo_Coop_Spawn::Activate( void )
{
	s_SpawnLocations.AddToTail( this );
	ChangeTeam( m_iStartingTeam );
	BaseClass::Activate();
}

void CInfo_Coop_Spawn::InputEnable( inputdata_t &inputdata )
{
	m_bEnabled = true;
}

void CInfo_Coop_Spawn::InputDisable( inputdata_t &inputdata )
{
	m_bEnabled = false;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CInfo_Coop_Spawn::InputSetAsActiveSpawn( inputdata_t &inputdata )
{
	int iKnownLocations = s_SpawnLocations.Count();
	CInfo_Coop_Spawn **pKnownLocations = s_SpawnLocations.Base();

	//bool bFoundSpawn = 0;
	
	for( int i = 0; i != iKnownLocations; ++i )
	{
		if ( pKnownLocations[i] == NULL )
		{
			Warning( "info_coop_spawn was removed but is still in known location list.");
			continue;
		}

		if ( pKnownLocations[i] != this && pKnownLocations[i]->m_iStartingTeam == m_iStartingTeam )
		{
			pKnownLocations[i]->m_bEnabled = false;
			if ( m_debugOverlays )
			{
				NDebugOverlay::Cross3D( pKnownLocations[i]->GetAbsOrigin(), 4, 255, 0, 0, true, 2.0f );
			}
		}
	}

	if ( m_debugOverlays )
	{
		NDebugOverlay::Cross3D( GetAbsOrigin(), 4, 0, 255, 0, true, 2.0f );
	}
	m_bEnabled = true;
}

void CInfo_Coop_Spawn::UpdateOnRemove( void )
{
	s_SpawnLocations.FindAndFastRemove( this );
	BaseClass::UpdateOnRemove();
}

CEG_NOINLINE CBaseEntity *GetCoopSpawnLocation( int iTeam )
{
	int iKnownLocations = s_SpawnLocations.Count();
	CInfo_Coop_Spawn **pKnownLocations = s_SpawnLocations.Base();
	CInfo_Coop_Spawn **pValidLocations = (CInfo_Coop_Spawn **)stackalloc( iKnownLocations * sizeof( CInfo_Coop_Spawn * ) );
	int iValidLocations = 0;
	for( int i = 0; i != iKnownLocations; ++i )
	{
		if( pKnownLocations[i]->m_bEnabled )
		{
			if( (pKnownLocations[i]->GetTeamNumber() == iTeam) || (pKnownLocations[i]->GetTeamNumber() <= TEAM_SPECTATOR) )
			{
				pValidLocations[iValidLocations] = pKnownLocations[i];
				++iValidLocations;
			}
		}
	}

	Assert( iValidLocations != 0 );
	if( iValidLocations == 0 )
		return NULL;

	CInfo_Coop_Spawn *pValidSpawn = pValidLocations[RandomInt(0, iValidLocations - 1)];

	//HACKHACK: Force the player to start with the gun corresponding to their team
	if( pValidSpawn->m_bForceGunOnSpawn && ((CPortalMPGameRules *)g_pGameRules)->Is2GunsCoOp() )
	{
		g_iPortalGunPlayerTeam = TEAM_BLUE;
	}

	return pValidSpawn;
}

CEG_PROTECT_FUNCTION( GetCoopSpawnLocation );

//-----------------------------------------------------------------------------
// Draw debug overlays
//-----------------------------------------------------------------------------
int CInfo_Coop_Spawn::DrawDebugTextOverlays()
{
	int text_offset = BaseClass::DrawDebugTextOverlays();

	char tempstr[255];

	Q_snprintf( tempstr, sizeof(tempstr), "%s", m_bEnabled ? "Enabled" : "Disabled" );
	EntityText( text_offset, tempstr, 0 );
	text_offset++;

	return text_offset;
}
