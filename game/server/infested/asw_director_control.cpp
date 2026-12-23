//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm Director Controller.
//
//=============================================================================
#include "cbase.h"
#include "asw_director_control.h"
#include "asw_director.h"
#include "asw_marine.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_director_control, CASW_Director_Control );

BEGIN_DATADESC( CASW_Director_Control )
	DEFINE_INPUTFUNC( FIELD_VOID,	"EnableHordes",	InputEnableHordes ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"DisableHordes",	InputDisableHordes ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"EnableWanderers",	InputEnableWanderers ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"DisableWanderers",	InputDisableWanderers ),
	DEFINE_OUTPUT( m_OnEscapeRoomStart, "OnEscapeRoomStart"),
END_DATADESC()

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Control::Precache()
{
	BaseClass::Precache();

	PrecacheModel( "models/swarmprops/MiscDeco/queenlaircorpsemodel1.mdl" );
	PrecacheModel( "models/swarmprops/MiscDeco/queenlaircorpsemodel2.mdl" );
	PrecacheModel( "models/swarmprops/MiscDeco/queenlaircorpsemodel3.mdl" );
	PrecacheModel( "models/swarmprops/MiscDeco/queenlaircorpsemodel4.mdl" );
}

void CASW_Director_Control::OnEscapeRoomStart( CASW_Marine *pMarine )
{
	m_OnEscapeRoomStart.FireOutput( pMarine, this );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Control::InputEnableHordes( inputdata_t &inputdata )
{
	if ( !ASWDirector() )	
		return;

	ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_ENABLE_HORDES, (int) this );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Control::InputDisableHordes( inputdata_t &inputdata )
{
	if ( !ASWDirector() )	
		return;

	ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_DISABLE_HORDES, (int) this );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Control::InputEnableWanderers( inputdata_t &inputdata )
{
	if ( !ASWDirector() )	
		return;

	ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_ENABLE_WANDERERS, (int) this );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Director_Control::InputDisableWanderers( inputdata_t &inputdata )
{
	if ( !ASWDirector() )	
		return;

	ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_DISABLE_WANDERERS, (int) this );
}

// Holdout entity

LINK_ENTITY_TO_CLASS( asw_holdout, CASW_Holdout_Control );

BEGIN_DATADESC( CASW_Holdout_Control )
	DEFINE_INPUTFUNC( FIELD_VOID,	"StartHoldout",	InputStartHoldout ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"StopHoldout",	InputStopHoldout ),
	DEFINE_KEYFIELD( m_nHoldoutType,	FIELD_INTEGER,	"HoldoutType" ),
	DEFINE_KEYFIELD( m_flDuration,	FIELD_FLOAT,	"Duration" ),
	DEFINE_KEYFIELD( m_iszSpawnGroup[0],	FIELD_STRING,	"SpawnGroup0" ),
	DEFINE_KEYFIELD( m_iszSpawnGroup[1],	FIELD_STRING,	"SpawnGroup1" ),
	DEFINE_KEYFIELD( m_iszSpawnGroup[2],	FIELD_STRING,	"SpawnGroup2" ),
	DEFINE_KEYFIELD( m_iszSpawnGroup[3],	FIELD_STRING,	"SpawnGroup3" ),
	DEFINE_KEYFIELD( m_iszSpawnGroup[4],	FIELD_STRING,	"SpawnGroup4" ),
	DEFINE_KEYFIELD( m_iszSpawnGroup[5],	FIELD_STRING,	"SpawnGroup5" ),
	DEFINE_KEYFIELD( m_iszSpawnGroup[6],	FIELD_STRING,	"SpawnGroup6" ),
	DEFINE_KEYFIELD( m_iszSpawnGroup[7],	FIELD_STRING,	"SpawnGroup7" ),
END_DATADESC()

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Holdout_Control::Spawn()
{
	// count how many spawn groups we have and remove any gaps in the list
	m_nNumSpawnGroups = 0;
	for( int nIndex = 0; nIndex < ASW_MAX_HOLDOUT_SPAWN_GROUPS; nIndex++ ) {
		if ( m_iszSpawnGroup[ nIndex ] != NULL_STRING )
		{
			if ( nIndex > m_nNumSpawnGroups )
			{
				m_iszSpawnGroup[ m_nNumSpawnGroups ] = m_iszSpawnGroup[ nIndex ];
				m_iszSpawnGroup[ nIndex ] = NULL_STRING;
			}

			m_nNumSpawnGroups++;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Holdout_Control::InputStartHoldout( inputdata_t &inputdata )
{
	if ( !ASWDirector() )	
		return;

	ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_HOLDOUT_START, (int) this );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Holdout_Control::InputStopHoldout( inputdata_t &inputdata )
{
	if ( !ASWDirector() )	
		return;

	ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_HOLDOUT_STOP );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CASW_Holdout_Control::HasSpawnGroup( const char *pszSpawnGroup ) const
{
	for( int nSpawnGroup = 0; nSpawnGroup < m_nNumSpawnGroups; nSpawnGroup++ )
	{
		if ( !Q_stricmp( STRING( m_iszSpawnGroup[ nSpawnGroup ] ), pszSpawnGroup ) ) {
			return true;
		}
	}
	return false;
}
