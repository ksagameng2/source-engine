#ifndef _INCLUDED_ASW_OBJECTIVE_COUNTER_H
#define _INCLUDED_ASW_OBJECTIVE_COUNTER_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
#define CASW_Objective_Counter C_ASW_Objective_Counter
#define CASW_Objective C_ASW_Objective
#define CASW_ObjectiveStaged C_ASW_Objective
#include "c_asw_objective.h"
#else
#include "asw_objective.h"
#endif

class CASW_Objective_Counter : public CASW_ObjectiveStaged
{
public:
	DECLARE_CLASS( CASW_Objective_Counter, CASW_ObjectiveStaged );
	DECLARE_NETWORKCLASS();

	CASW_Objective_Counter();
	virtual ~CASW_Objective_Counter();

#ifdef GAME_DLL
	DECLARE_DATADESC();

	virtual void LevelInitPostEntity();
	virtual bool KeyValue( const char *szKeyName, const char *szValue );

	// inputs
	void InputSetComplete( inputdata_t &inputdata );
	void InputSetIncomplete( inputdata_t &inputdata );
	void InputSetFailed( inputdata_t &inputdata );
	void InputIncrement( inputdata_t &inputdata );
	void InputDecrement( inputdata_t &inputdata );

	CNetworkString( m_PluralToken, 255 );
	CNetworkString( m_SingularToken, 255 );

protected:
	AI_CriteriaSet * GatherObjectiveCriteria( AI_CriteriaSet *pCriteria );
public:
#else
	virtual void OnDataChanged(DataUpdateType_t updateType);
	virtual const wchar_t* GetObjectiveTitle();
	virtual bool NeedsTitleUpdate();
	void FindText();
	wchar_t *GetPluralText();
	wchar_t *GetSingularText();

	wchar_t *m_pPluralText;
	wchar_t *m_pSingularText;
	bool m_bFoundText;

	wchar_t m_dest_buffer[64];
	int m_iPrevCount;

	char		m_PluralToken[255];
	char		m_SingularToken[255];
#endif

	CNetworkVar( int, m_iTarget );
	CNetworkVar( int, m_iCurrent );	
};


#endif /* _INCLUDED_ASW_OBJECTIVE_COUNTER_H */