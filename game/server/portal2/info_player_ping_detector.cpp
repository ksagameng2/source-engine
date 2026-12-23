//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "func_tank.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


class CInfo_Player_Ping_Detector : public CPointEntity, public CGameEventListener
{
	DECLARE_CLASS( CInfo_Player_Ping_Detector, CPointEntity );
public:
	
	CInfo_Player_Ping_Detector( void );
	~CInfo_Player_Ping_Detector( void );

	virtual void	Spawn( void );
	virtual void	UpdateOnRemove( void );
	virtual void	FireGameEvent( IGameEvent *event );

	// Inputs
	void	InputToggle( inputdata_t &inputdata );
	void	InputEnable( inputdata_t &inputdata );
	void	InputDisable( inputdata_t &inputdata );


protected:
	
	void	Toggle( void );
	void	Enable( void );
	void	Disable( void );

private:

	string_t	m_iszFuncTankName;		// func_tank that this entity will control

	bool		m_bEnabled;		//Denotes whether this entity is enabled
	
	bool		m_bDetectedNewPing;
	bool		m_bLookAtPlayerPings;
	int			m_nTeamToLookAt;

	Vector		m_vecPingLocation;

	COutputEvent m_OnPingDetected;

	DECLARE_DATADESC();
};

//Datatable
BEGIN_DATADESC( CInfo_Player_Ping_Detector )

	DEFINE_FIELD( m_vecPingLocation,			FIELD_VECTOR ),

	DEFINE_KEYFIELD( m_bEnabled,			FIELD_BOOLEAN, "Enabled" ),
	DEFINE_KEYFIELD( m_iszFuncTankName,		FIELD_STRING, "FuncTankName" ),
	DEFINE_KEYFIELD( m_bLookAtPlayerPings,	FIELD_BOOLEAN, "LookAtPlayerPings" ),
	DEFINE_KEYFIELD( m_nTeamToLookAt,		FIELD_INTEGER, "TeamToLookAt" ),

	// Inputs
	DEFINE_INPUTFUNC( FIELD_VOID, "Toggle", InputToggle ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),

	DEFINE_OUTPUT( m_OnPingDetected, "OnPingDetected" ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( info_player_ping_detector, CInfo_Player_Ping_Detector );

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
CInfo_Player_Ping_Detector::CInfo_Player_Ping_Detector( void )
{
	m_vecPingLocation	= Vector( 0.0f, 0.0f, 0.0f );

	m_bDetectedNewPing = false;
}

CInfo_Player_Ping_Detector::~CInfo_Player_Ping_Detector( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Spawn the entity
//-----------------------------------------------------------------------------
void CInfo_Player_Ping_Detector::Spawn( void )
{ 
	BaseClass::Spawn();

	if ( m_bEnabled )
		ListenForGameEvent( "portal_player_ping" );
}

void CInfo_Player_Ping_Detector::UpdateOnRemove( void )
{
	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
void CInfo_Player_Ping_Detector::FireGameEvent( IGameEvent *event )
{
	if ( !m_bEnabled )
		return;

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

		if ( m_nTeamToLookAt == 1 || m_nTeamToLookAt == nPlayerTeam )
		{
			m_vecPingLocation = vecPingPos;
			m_bDetectedNewPing = true;

			CBaseEntity *pNewEntity = NULL;
			while ((pNewEntity = gEntList.FindEntityByName( pNewEntity, STRING( m_iszFuncTankName ) )) != NULL)
			{
				CFuncTank *pTank = dynamic_cast< CFuncTank* >( pNewEntity );
				if ( pTank )
					pTank->AimAtTargetPosition( m_vecPingLocation );
			}

			m_OnPingDetected.FireOutput( NULL, NULL );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CInfo_Player_Ping_Detector::InputToggle( inputdata_t &inputdata )
{
	Toggle();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInfo_Player_Ping_Detector::InputEnable( inputdata_t &inputdata )
{
	Enable();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInfo_Player_Ping_Detector::InputDisable( inputdata_t &inputdata )
{
	Disable();
}

//-----------------------------------------------------------------------------
// Purpose: Toggle the turret's state
//-----------------------------------------------------------------------------
void CInfo_Player_Ping_Detector::Toggle( void )
{
	//Toggle the state
	if ( m_bEnabled )
	{
		Disable();
	}
	else 
	{
		Enable();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Enable the turret and deploy
//-----------------------------------------------------------------------------
void CInfo_Player_Ping_Detector::Enable( void )
{
	m_bEnabled = true;

	ListenForGameEvent( "portal_player_ping" );
}

//-----------------------------------------------------------------------------
// Purpose: Retire the turret until enabled again
//-----------------------------------------------------------------------------
void CInfo_Player_Ping_Detector::Disable( void )
{
	m_bEnabled = false;
	StopListeningForAllEvents();
}