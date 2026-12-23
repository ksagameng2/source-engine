//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#include "cbase.h"
#include "c_neurotoxin_countdown.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


CUtlVector< C_NeurotoxinCountdown* > g_NeurotoxinCountdowns;


IMPLEMENT_CLIENTCLASS_DT(C_NeurotoxinCountdown, DT_NeurotoxinCountdown, CNeurotoxinCountdown)

	RecvPropBool( RECVINFO(m_bEnabled) ),
	RecvPropFloat( RECVINFO(m_flCountdownTime) ),

END_RECV_TABLE()


C_NeurotoxinCountdown::C_NeurotoxinCountdown()
{
	g_NeurotoxinCountdowns.AddToTail( this );
}

CEG_NOINLINE C_NeurotoxinCountdown::~C_NeurotoxinCountdown()
{
	CEG_PROTECT_MEMBER_FUNCTION( C_NeurotoxinCountdown_TildeC_NeurotoxinCountdown );

	g_NeurotoxinCountdowns.FindAndRemove( this );
}

void C_NeurotoxinCountdown::Spawn()
{
	BaseClass::Spawn();

	SetThink( &C_NeurotoxinCountdown::ClientThink );
	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

void C_NeurotoxinCountdown::ClientThink()
{
	if( m_bEnabled )
	{
		RANDOM_CEG_TEST_SECRET();

		m_flCountdownTime -= gpGlobals->frametime;
	}
}

float C_NeurotoxinCountdown::GetCountdownTime( void )
{
	return m_flCountdownTime;
}
