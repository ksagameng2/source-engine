//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "props.h"
#include "asw_polytest.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


//#define POLYTEST_MODEL "models/swarm/marine/MarineTest.mdl"
#define POLYTEST_MODEL "models/swarm/drone/Drone.mdl"


LINK_ENTITY_TO_CLASS( asw_polytest, CASW_PolyTest );
PRECACHE_REGISTER( asw_polytest );
//---------------------------------------------------------
// 
//---------------------------------------------------------
IMPLEMENT_SERVERCLASS_ST(CASW_PolyTest, DT_ASW_PolyTest)
	
END_SEND_TABLE()


//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_PolyTest )
	DEFINE_THINKFUNC( AnimThink ),
END_DATADESC()


CASW_PolyTest::CASW_PolyTest()
{
	UseClientSideAnimation();
	//Msg("* Created PolyTest\n");
}


CASW_PolyTest::~CASW_PolyTest()
{
//	Msg("* Destroyed PolyTest\n");
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_PolyTest::SelectModel()
{
	//SetModelName( AllocPooledString( POLYTEST_MODEL ) );
}

CASW_PolyTest* g_PolyTest = NULL;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_PolyTest::Spawn( void )
{
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_SOLID );
	SetMoveType( MOVETYPE_NONE );

	//PrecacheModel(POLYTEST_MODEL);
	PrecacheModel(STRING(GetModelName()));
	Precache();
	SetModel(STRING(GetModelName()));

	BaseClass::Spawn();

	AddEFlags( EFL_NO_DISSOLVE | EFL_NO_MEGAPHYSCANNON_RAGDOLL | EFL_NO_PHYSCANNON_INTERACTION );	

	SetNextThink( TICK_NEVER_THINK );

	m_flAnimTime = gpGlobals->curtime;
	//m_flPlaybackRate = 1.0;
	//SetCycle( 0 );
	//SetSequence( G );	// set by keyvalues

	Msg("* Spawned PolyTest\n");

	g_PolyTest = this;

	SetThink( &CASW_PolyTest::AnimThink );
	SetNextThink( gpGlobals->curtime + 0.1f );
}


int CASW_PolyTest::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

int CASW_PolyTest::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_FULLCHECK );
}



void PolyTestInfo()
{
	if (g_PolyTest)
	{
		Msg("PolyTest origin = %f %f %f\n",
			g_PolyTest->GetAbsOrigin().x,
			g_PolyTest->GetAbsOrigin().y,
			g_PolyTest->GetAbsOrigin().z);
	}
}

void CASW_PolyTest::AnimThink( void )
{	
	SetNextThink( gpGlobals->curtime + 0.1f );
	
	StudioFrameAdvance();
}

ConCommand cc_PolyTestInfo("PolyTestInfo", PolyTestInfo, 0, FCVAR_CHEAT);