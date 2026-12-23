#include "cbase.h"
#include "asw_objective_dummy.h"
#include "asw_gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_objective_dummy, CASW_Objective_Dummy );

BEGIN_DATADESC( CASW_Objective_Dummy )
	DEFINE_KEYFIELD( m_iMasterName, FIELD_STRING, "mastername" ),
	DEFINE_KEYFIELD( m_bDontShowUpdates, FIELD_STRING, "dontshowupdates" ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CASW_Objective_Dummy, DT_ASW_Objective_Dummy )	
	SendPropEHandle( SENDINFO(m_hMaster) ),
END_SEND_TABLE()


// dummy objectives are complete automatically
CASW_Objective_Dummy::CASW_Objective_Dummy() : CASW_Objective()
{
	m_bDummy = true;
	m_bComplete = true;
}


CASW_Objective_Dummy::~CASW_Objective_Dummy()
{
}

void CASW_Objective_Dummy::UpdateOnRemove( void )
{
	BaseClass::UpdateOnRemove();

	ShowUpdate();
}

void CASW_Objective_Dummy::Spawn( void )
{
}

void CASW_Objective_Dummy::Activate( void )
{	
	BaseClass::Activate();

	if ( m_iMasterName != NULL_STRING )
	{
		m_hMaster = dynamic_cast<CASW_Objective *>( gEntList.FindEntityByName( NULL, m_iMasterName ) );
	}
}

void CASW_Objective_Dummy::SetComplete( bool bComplete, CBaseEntity *pCompletor )
{
	if ( bComplete != m_bComplete )
	{
		ShowUpdate();
	}

	BaseClass::SetComplete( bComplete, pCompletor );
}

void CASW_Objective_Dummy::SetVisible( bool bVisible )
{
	if ( bVisible != m_bVisible )
	{
		ShowUpdate();
	}

	BaseClass::SetVisible( bVisible );
}

void CASW_Objective_Dummy::ShowUpdate( void )
{
	if ( m_bDontShowUpdates )
		return;

	CASW_Objective *pMaster = m_hMaster.Get();
	if ( pMaster )
	{
		ASWGameRules()->ShowObjectiveMessage( pMaster, MISSION_COMPLETE_SEQUENCE_UPDATE );
	}
}