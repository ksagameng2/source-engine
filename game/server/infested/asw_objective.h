#ifndef ASW_OBJECTIVEINFO_H
#define ASW_OBJECTIVEINFO_H
#ifdef _WIN32
#pragma once
#endif

#include "baseentity.h"


class CASW_Marine_Profile;
class CASW_Marine;
class CASW_Player;
class CASW_Alien;
class CASW_Egg;
class CASW_Alien_Goo;
class AI_CriteriaSet;
class CASW_Objective_Dummy;

// This class holds information about a particular mission objective


class CASW_Objective : public CBaseEntity
{
public:
	DECLARE_CLASS( CASW_Objective, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CASW_Objective();
	virtual ~CASW_Objective();

	virtual void Spawn( void );
	virtual void LevelInitPostEntity( void );

	virtual void AlienKilled(CBaseEntity* pAlien);
	virtual void MarineKilled(CASW_Marine* pMarine);
	virtual void EggKilled(CASW_Egg* pEgg);
	virtual void GooKilled(CASW_Alien_Goo* pGoo);
	virtual void MissionStarted(void);
	virtual void MissionFail(void);
	virtual void MissionSuccess(void);
	virtual void SetComplete( bool bComplete, CBaseEntity *pCompletor = NULL );
	virtual void SetFailed( bool bFailed );
	virtual void SetVisible( bool bVisible );
	virtual void ShowUpdate( void );
	virtual float	GetXPRewardForObjective( void );

	virtual int	 ShouldTransmit( const CCheckTransmitInfo *pInfo );
	virtual bool KeyValue( const char *szKeyName, const char *szValue );

	virtual bool IsObjectiveComplete() { return m_bComplete; }
	virtual bool IsObjectiveFailed() { return m_bFailed; }
	virtual bool IsObjectiveOptional() { return m_bOptional; }
	virtual bool IsObjectiveDummy() { return m_bDummy; }
	virtual bool IsObjectiveHidden() { return !m_bVisible; }

	CNetworkString( m_ObjectiveTitle, 255 );
	CNetworkString( m_ObjectiveDescription1, 255 );
	CNetworkString( m_ObjectiveDescription2, 255 );
	CNetworkString( m_ObjectiveDescription3, 255 );
	CNetworkString( m_ObjectiveDescription4, 255 );
	CNetworkString( m_ObjectiveImage, 255 );
	CNetworkString( m_ObjectiveMarkerName, 255 );
	CNetworkString( m_ObjectiveInfoIcon1, 255 );
	CNetworkString( m_ObjectiveInfoIcon2, 255 );
	CNetworkString( m_ObjectiveInfoIcon3, 255 );
	CNetworkString( m_ObjectiveInfoIcon4, 255 );
	CNetworkString( m_ObjectiveInfoIcon5, 255 );
	CNetworkString( m_ObjectiveIcon, 255 );
	CNetworkString( m_MapMarkings, 255 );
	CNetworkVar( bool, m_bComplete );
	CNetworkVar( bool, m_bFailed );
	CNetworkVar( bool, m_bOptional );
	CNetworkVar( bool, m_bDummy );
	CNetworkVar( bool, m_bVisible);
	CNetworkVar( int, m_Priority );
	CNetworkVar( int, m_nXPReward );
	CNetworkVar( float, m_flVisibleStartTime );
	CNetworkVar( float, m_flRadius );
	CNetworkHandle( CBaseEntity, m_hCompletor );
	CNetworkVar( uint16, m_nObjectiveTextIdx );
	
	COutputEvent m_OnObjectiveComplete;
	void InputSetVisible( inputdata_t &inputdata );
	void InputShowObjectiveMessage( inputdata_t &inputdata );
	void InputShowStoryScene( inputdata_t &inputdata );

	// get an active objective
	static CASW_Objective *GetActiveObjective();

	// get a dummy for given objective
	static CASW_Objective_Dummy *GetDummyForObjective( const CASW_Objective *pActiveObjective );

protected:

	/// return a pointer to m_ObjectiveTitle or a database string as appropriate
	const char *GetObjectiveTitleSource() ;

	/// write any specific response . returns the parameter
	virtual AI_CriteriaSet *GatherObjectiveCriteria( AI_CriteriaSet *pCriteria );

private:
	bool m_bWarnedAboutMissingText : 1;
};



/// A tiny shim class that will eventually refactor kill_aliens, kill_goo, etc --
/// just trying to normalize some common behavior.
/// Right now it just calls response rules, real refactoring will come later
/// (ie will move all the m_iCurrentKills, m_iTargetKills to be inherited from here)
class CASW_ObjectiveStaged : public CASW_Objective
{
public:
	DECLARE_CLASS( CASW_ObjectiveStaged, CASW_Objective );

	void Advance();
	void Decrease();

protected:


	/// convenience function for objectives that have a CompletionStagesTotal, 	CompletionStagesDone, CompletionRatio criteria triple
	static void AppendCompletionStageCriteria( AI_CriteriaSet *pCriteria, int totalStages, int completedStages );
};

#endif /* ASW_OBJECTIVEINFO_H */