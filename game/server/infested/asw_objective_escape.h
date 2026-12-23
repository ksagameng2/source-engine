#ifndef _INCLUDED_ASW_OBJECTIVE_ESCAPE_H
#define _INCLUDED_ASW_OBJECTIVE_ESCAPE_H
#pragma once

#include "asw_objective.h"

// An objective that completes when all other non-optional objectives
//   are completed and all live marines are in the exit area
// It may also have an associated countdown, forcing players to exit 
// the area after a certain point in time or face consequences.

class CBaseTrigger;

class CASW_Objective_Escape : public CASW_Objective
{
public:
	DECLARE_CLASS( CASW_Objective_Escape, CASW_Objective );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CASW_Objective_Escape();
	virtual ~CASW_Objective_Escape();
	 
	void CheckEscapeStatus();
	bool OtherObjectivesComplete();
	bool AllLiveMarinesInExit();
	virtual void SetComplete( bool bComplete, CBaseEntity *pCompletor = NULL );

	inline bool IsCountingDown() { return  m_fCountdownFinishTime >= 0; }
	void ResetCountdown(); ///< removes onscreen vgui as well

	void InputMarineInEscapeArea( inputdata_t &inputdata );
	void InputStartCountdown( inputdata_t &inputdata );

	CBaseTrigger* GetTrigger();
	EHANDLE m_hTrigger;

protected:
	int CountMarinesInExit();
	void EndLevel();

	void OnCountdownExpire(); ///< a think func called once, as a callback

	/* // this is handled on the client side:
	void DisplayCountdownUI();
	void RemoveCountdownUI();
	*/

	/// write any specific response . returns the parameter
	virtual AI_CriteriaSet *GatherObjectiveCriteria( AI_CriteriaSet *pCriteria );


	// This timer should be initiated when players are able to exit,
	// and counts down to encourage them to exit promptly.
	// Players not in the exit when it expires face consequences.
	// it's -1 when not counting down.
	CNetworkVar(float, m_fCountdownFinishTime);

};

#endif /* _INCLUDED_ASW_OBJECTIVE_ESCAPE_H */