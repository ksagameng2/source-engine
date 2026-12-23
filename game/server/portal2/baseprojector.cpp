//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Handles common functionality on portal objects that want to 'project'
//			themselves through a portal recursively and upates this chain of entity's
//			state when portals are {re}moved
//
//=====================================================================================//

#include "cbase.h"					// for pch
#include "baseprojector.h"			// header for class def
#include "portal_util_shared.h"
#include "saverestore_utlvector.h"	// save restore vector member
#include "info_placement_helper.h"	// we make a placement helper at the endpoint of the first projected entity 


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// maximum number of times we create an additional projected entity to be redirected through a portal
#define MAX_REDIRECTIONS 16

#define PROJECTOR_THINK_RATE 0.05f
char const* const TEST_PROJECTION_CHANGES_CONTEXT = "TestProjectionChanges";

ConVar sv_projected_entities_use_placement_helper ( "sv_projected_entities_use_placement_helper", "1" );

BEGIN_DATADESC( CBaseProjector )
	DEFINE_FIELD( m_hFirstChild, FIELD_EHANDLE ),

	DEFINE_KEYFIELD( m_bEnabled, FIELD_BOOLEAN, "StartEnabled" ),

	DEFINE_KEYFIELD( m_bDisablePlacementHelper, FIELD_BOOLEAN, "DisableHelper" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
	
	DEFINE_THINKFUNC( TestProjectionChangesThink ),

END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CBaseProjector, DT_BaseProjector )
	
	SendPropEHandle( SENDINFO( m_hFirstChild ) ),
	SendPropBool( SENDINFO( m_bEnabled ) )

END_SEND_TABLE()

static CUtlVector<CBaseProjector *> s_AllProjectors;


CBaseProjector::CBaseProjector()
		: m_bEnabled( true )
{
	m_hFirstChild = NULL;
	s_AllProjectors.AddToTail( this );
}

CBaseProjector::~CBaseProjector()
{
	Cleanup();
}

void CBaseProjector::UpdateOnRemove( void )
{
	s_AllProjectors.FindAndFastRemove( this );
	Cleanup();

	BaseClass::UpdateOnRemove();
}


void CBaseProjector::TestProjectionChangesThink()
{
	SetContextThink( &CBaseProjector::TestProjectionChangesThink, gpGlobals->curtime + PROJECTOR_THINK_RATE, TEST_PROJECTION_CHANGES_CONTEXT );

	TestAllForProjectionChanges();
}


void CBaseProjector::Spawn( void )
{
	BaseClass::Spawn();

	SetContextThink( &CBaseProjector::TestProjectionChangesThink, gpGlobals->curtime + PROJECTOR_THINK_RATE, TEST_PROJECTION_CHANGES_CONTEXT );
}

void CBaseProjector::Activate( void )
{
	BaseClass::Activate();
	if( m_bEnabled )
	{
		Project();
	}
}

void CBaseProjector::OnRestore( void )
{
	BaseClass::OnRestore();
	if( m_bEnabled )
	{
		Project();
	}
}

void CBaseProjector::Project( void )
{
	bool bCreateNew = (m_hFirstChild.Get() == NULL);
	if( bCreateNew )
	{
		m_hFirstChild = CreateNewProjectedEntity();
		if ( !m_hFirstChild.Get() )
		{
			Assert( 0 );
			return;
		}
	}

	m_hFirstChild.Get()->RecursiveProjection( bCreateNew, this, NULL, GetAbsOrigin(), GetAbsAngles(), MAX_REDIRECTIONS, m_bDisablePlacementHelper );	
}

void CBaseProjector::SetTransmit( CCheckTransmitInfo *pInfo, bool bAlways )
{
	BaseClass::SetTransmit( pInfo, bAlways );
	if ( m_hFirstChild != NULL )
	{
		m_hFirstChild->SetTransmit( pInfo, bAlways );
	}
}

void CBaseProjector::Cleanup( void )
{
	if( m_hFirstChild.Get() )
	{
		UTIL_Remove( m_hFirstChild.Get() );
		m_hFirstChild = NULL;
	}
}

int CBaseProjector::DrawDebugTextOverlays()
{
	int text_offset = BaseClass::DrawDebugTextOverlays();
	return text_offset;
}


void CBaseProjector::TestAllForProjectionChanges( void )
{
	for( int i = 0; i < s_AllProjectors.Count(); ++i )
	{
		CBaseProjectedEntity* pFirstChild = s_AllProjectors[i]->m_hFirstChild.Get();
		if( pFirstChild )
		{
			pFirstChild->TestForProjectionChanges();
		}
	}
}


void CBaseProjector::InputEnable( inputdata_t& data )
{
	EnableProjection( true );
}


void CBaseProjector::InputDisable( inputdata_t& data )
{
	EnableProjection( false );
}


void CBaseProjector::EnableProjection( bool bEnable )
{
	m_bEnabled = bEnable;

	if( m_bEnabled )
	{
		Project();
	}
	else
	{
		Shutdown();
		Cleanup();
	}
}

void CBaseProjector::Shutdown()
{
}
