//===== Copyright © 1996-2009, Valve Corporation, All rights reserved. ======//
//
// This class is a giant hack to get server entity i/o relating to surveys
//
//=============================================================================//

#include "cbase.h"
#include "pointsurvey.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// leaving the cl prefix for legacy reasons
ConVar cl_disable_survey_panel( "cl_disable_survey_panel", IsGameConsole() ? "1" : "0", FCVAR_ARCHIVE | FCVAR_REPLICATED );

LINK_ENTITY_TO_CLASS( point_survey, CPointSurvey );


BEGIN_DATADESC( CPointSurvey )

	DEFINE_KEYFIELD( m_iszSurveyName, FIELD_STRING, "surveyname" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ShowSurvey", InputShowSurvey ),
	DEFINE_OUTPUT( m_OnSurveyComplete, "OnSurveyComplete" ),

END_DATADESC()


IMPLEMENT_SERVERCLASS_ST( CPointSurvey, DT_PointSurvey )

	SendPropStringT( SENDINFO( m_iszSurveyName ) ),

END_SEND_TABLE()

void CPointSurvey::InputShowSurvey( inputdata_t &inputdata )
{
	if ( cl_disable_survey_panel.GetBool() || IsGameConsole() )
	{
		OnSurveyCompleted();
		return;
	}

	CBroadcastRecipientFilter filter;
	filter.MakeReliable();
	UserMessageBegin( filter, "StartSurvey" );
	WRITE_EHANDLE( this );
	MessageEnd();
}

void CPointSurvey::OnSurveyCompleted( void )
{
	m_OnSurveyComplete.FireOutput( this, this );
}


void CPointSurvey::Activate()
{
	BaseClass::Activate();
	SetTransmitState( FL_EDICT_ALWAYS ); 
}