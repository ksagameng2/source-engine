//===== Copyright © 1996-2009, Valve Corporation, All rights reserved. ======//
//
//
//=============================================================================//

#ifndef SURVEYPANEL_H 
#define SURVEYPANEL_H
#if defined( COMPILER_MSVC )
#pragma once
#endif

class CPointSurvey : public CBaseEntity 
{
public:
	DECLARE_SERVERCLASS();
	DECLARE_CLASS( CPointSurvey, CBaseEntity );
	DECLARE_DATADESC();

	virtual void Activate();

	// Horrid: Player will call this when it gets a playercommand
	// indicating the survey is complete
	void OnSurveyCompleted();

protected:

	void InputShowSurvey( inputdata_t &inputdata );

	CNetworkVar ( string_t, m_iszSurveyName );
	COutputEvent	m_OnSurveyComplete;
};

#endif