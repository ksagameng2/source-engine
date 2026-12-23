//========= Copyright © 1996-2008, Valve Corporation, All rights reserved. ====
//
// Purpose:		Player for HL2.
//
//=============================================================================

#include "cbase.h"
#include "logic_timescale.h"
#include "game_timescale_shared.h"

LINK_ENTITY_TO_CLASS( logic_timescale, CLogicTimeScale);

BEGIN_DATADESC( CLogicTimeScale )

DEFINE_KEYFIELD(	m_flBlendTime, FIELD_FLOAT, "BlendTime" ),
DEFINE_INPUTFUNC(	FIELD_FLOAT,				"SetDesiredTimescale", InputSetDesiredTimescale ),
DEFINE_INPUTFUNC(	FIELD_FLOAT,				"SetTimescaleBlendTime", InputSetTimescaleBlendTime ),

END_DATADESC()

CLogicTimeScale::CLogicTimeScale( void )
{
}

CLogicTimeScale::~CLogicTimeScale()
{
}

void CLogicTimeScale::InputSetDesiredTimescale( inputdata_t &inputdata )
{
	GameTimescale()->SetDesiredTimescale( inputdata.value.Float(), m_flBlendTime, CGameTimescale::INTERPOLATOR_LINEAR );
}

void CLogicTimeScale::InputSetTimescaleBlendTime( inputdata_t &inputdata )
{
	if ( m_flBlendTime < 0 )
		return;

	m_flBlendTime = inputdata.value.Float();
}
