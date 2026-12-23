#ifndef _INCLUDED_ASW_OBJECTIVE_DUMMY_H
#define _INCLUDED_ASW_OBJECTIVE_DUMMY_H
#pragma once

#include "asw_objective.h"

// A dummy objective used to show some text on the objectives screen

class CASW_Objective_Dummy : public CASW_Objective
{
public:
	DECLARE_CLASS( CASW_Objective_Dummy, CASW_Objective );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CASW_Objective_Dummy();
	virtual ~CASW_Objective_Dummy();

	virtual void UpdateOnRemove( void );
	virtual void Spawn( void );
	virtual void Activate( void );

	virtual void SetComplete( bool bComplete, CBaseEntity *pCompletor = NULL );
	virtual void SetVisible( bool bVisible );
	virtual void ShowUpdate( void );
	
	CASW_Objective *GetMaster( void ) { return m_hMaster; }

private:

	string_t m_iMasterName;
	CNetworkHandle( CASW_Objective, m_hMaster );

	bool m_bDontShowUpdates;
};

#endif /* _INCLUDED_ASW_OBJECTIVE_DUMMY_H */