//================ Copyright (c) 1996-2009 Valve Corporation. All Rights Reserved. =================
//
//
//
//==================================================================================================

#include "cbase.h"
#include "player.h"


#define NUM_SPAM_VALUES	32

#define SPAM_LIFETIME	6


// ------------------------------------------------------------------------------------------------------------------------------------------------ //
// ------------------------------------------------------------------------------------------------------------------------------------------------ //
// NETSPAM EXAMPLE 1
// ------------------------------------------------------------------------------------------------------------------------------------------------ //
// ------------------------------------------------------------------------------------------------------------------------------------------------ //
class CNetSpam : public CBaseEntity
{
public:
	DECLARE_CLASS( CNetSpam, CBaseEntity );
	DECLARE_SERVERCLASS();

	virtual void Spawn();
	void SpamThink();

public:
	CNetworkArray( int, m_nValues, NUM_SPAM_VALUES );
};


LINK_ENTITY_TO_CLASS( netspam, CNetSpam );

IMPLEMENT_SERVERCLASS_ST( CNetSpam, DT_NetSpam )
	SendPropArray_AllAtOnce( m_nValues, SendPropInt( SENDINFO_ARRAY( m_nValues ) ) )
END_SEND_TABLE()


void CNetSpam::Spawn()
{
	SetCreateTime( gpGlobals->curtime );
	SetTransmitState( FL_EDICT_ALWAYS );
	SetThink( &CNetSpam::SpamThink );
	SetNextThink( gpGlobals->curtime + 0.01 );
}

void CNetSpam::SpamThink()
{
	// Think hard.
	SetNextThink( gpGlobals->curtime + 1.0/20 );

	// Modify one element in the array.
	int nArrayElementToModify = RandomInt( 0, NUM_SPAM_VALUES - 1 );
	m_nValues.Set( nArrayElementToModify, RandomInt( 0, 0xFFFF ) );

	// Create some blood 10x/sec.
	UTIL_BloodStream( GetAbsOrigin(), RandomVector( -1, 1 ), 0, 200 );

	// Get rid of ourselves after a certain point?
	if ( gpGlobals->curtime - GetCreateTime() > SPAM_LIFETIME )
	{
		UTIL_Remove( this );
	}
}







// ------------------------------------------------------------------------------------------------------------------------------------------------ //
// ------------------------------------------------------------------------------------------------------------------------------------------------ //
// NETSPAM EXAMPLE 2
// ------------------------------------------------------------------------------------------------------------------------------------------------ //
// ------------------------------------------------------------------------------------------------------------------------------------------------ //
class CNetSpam2 : public CBaseEntity
{
public:
	DECLARE_CLASS( CNetSpam2, CBaseEntity );
	DECLARE_SERVERCLASS();

	virtual void Spawn();
	void SpamThink();

public:
	CNetworkArray( int, m_nValues, NUM_SPAM_VALUES );
};


LINK_ENTITY_TO_CLASS( netspam2, CNetSpam2 );

IMPLEMENT_SERVERCLASS_ST( CNetSpam2, DT_NetSpam2 )
	SendPropArray_UniqueElements( m_nValues, SendPropInt( SENDINFO_ARRAY( m_nValues ) ) )
END_SEND_TABLE()


void CNetSpam2::Spawn()
{
	SetCreateTime( gpGlobals->curtime );
	SetTransmitState( FL_EDICT_ALWAYS );
	SetThink( &CNetSpam2::SpamThink );
	SetNextThink( gpGlobals->curtime + 0.01 );
}

void CNetSpam2::SpamThink()
{
	// Think hard.
	SetNextThink( gpGlobals->curtime + 1.0/20 );

	// Modify one element in the array.
	int nArrayElementToModify = RandomInt( 0, NUM_SPAM_VALUES - 1 );
	m_nValues.Set( nArrayElementToModify, RandomInt( 0, 0xFFFF ) );

	// Create some blood 10x/sec.
	UTIL_BloodStream( GetAbsOrigin(), RandomVector( -1, 1 ), 0, 200 );

	// Get rid of ourselves after a certain point?
	if ( gpGlobals->curtime - GetCreateTime() > SPAM_LIFETIME )
	{
		UTIL_Remove( this );
	}
}







// ------------------------------------------------------------------------------------------------------------------------------------------------ //
// ------------------------------------------------------------------------------------------------------------------------------------------------ //
// NETSPAM EXAMPLE 3
// ------------------------------------------------------------------------------------------------------------------------------------------------ //
// ------------------------------------------------------------------------------------------------------------------------------------------------ //
class CNetSpam3 : public CBaseEntity
{
public:
	DECLARE_CLASS( CNetSpam3, CBaseEntity );
	DECLARE_SERVERCLASS();

	virtual void Spawn();
	void SpamThink();

public:
	CNetworkArray( int, m_nValues, NUM_SPAM_VALUES );
};


LINK_ENTITY_TO_CLASS( netspam3, CNetSpam3 );

IMPLEMENT_SERVERCLASS_ST( CNetSpam3, DT_NetSpam3 )
	SendPropArray_UniqueElements( m_nValues, SendPropInt( SENDINFO_ARRAY( m_nValues ) ) )
END_SEND_TABLE()


void CNetSpam3::Spawn()
{
	SetCreateTime( gpGlobals->curtime );
	SetTransmitState( FL_EDICT_ALWAYS );
	SetThink( &CNetSpam3::SpamThink );
	SetNextThink( gpGlobals->curtime + 0.01 );
}

void CNetSpam3::SpamThink()
{
	// Think hard.
	SetNextThink( gpGlobals->curtime + 1.0/20 );

	// Modify one element in the array.
	int nArrayElementToModify = RandomInt( 0, NUM_SPAM_VALUES - 1 );
	m_nValues.Set( nArrayElementToModify, RandomInt( 0, 0xFFFF ) );

	// Get rid of ourselves after a certain point?
	if ( gpGlobals->curtime - GetCreateTime() > SPAM_LIFETIME )
	{
		UTIL_Remove( this );
	}
}












// Analysis example
//	1. We've got some slow net performance.
//	2. Run net_graph. Notice that entities + tempents are taking lots of bandwidth.
//	3. Run cl_entityreport. Notice which ones light up.
//	4. Run -dti. Now it's isolated to a couple entity classes.
//	5. Change to a SendPropArray_UniqueElements
//	6. Rerun and note the difference in net_graph.
//	7. Move the tempent creation to the client side.5

void CC_NetSpam( const CCommand &args )
{
	if ( args.ArgC() < 2 )
		return;

	// Create 10 CNetSpam objects in front of the player.
	CBasePlayer *pPlayer = ToBasePlayer( CBaseEntity::Instance( 1 ) );
	if ( !pPlayer )
		return;

	Vector vForward, vRight, vUp;
	AngleVectors( pPlayer->EyeAngles(), &vForward, &vRight, &vUp );

	for ( int i=0; i < 10; i++ )
	{
		Vector vPos = pPlayer->WorldSpaceCenter() + vForward * 300 + vRight * RandomFloat( -100, 100 ) + vUp * RandomFloat( -50, 50 );
		QAngle angles( RandomFloat( 0, 360 ), RandomFloat( 0, 360 ), RandomFloat( 0, 360 ) );
		
		CBaseEntity *pEnt = NULL;
		if ( V_stricmp( args[1], "1" ) == 0 )
		{
			pEnt = CBaseEntity::Create( "netspam", vPos, angles );
		}
		else if ( V_stricmp( args[1], "2" ) == 0 )
		{
			pEnt = CBaseEntity::Create( "netspam2", vPos, angles );
		}
		else if ( V_stricmp( args[1], "3" ) == 0 )
		{
			pEnt = CBaseEntity::Create( "netspam3", vPos, angles );
		}
	}
}

static ConCommand cc_netspam( "netspam", CC_NetSpam, "Do bad things", 0 );



