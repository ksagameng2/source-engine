#include "cbase.h"
#include "asw_objective.h"
#include "asw_game_resource.h"
#include "asw_mission_manager.h"
#include "missionchooser/iasw_mission_chooser.h"
#include "missionchooser/iasw_random_missions.h"
#include "asw_gamerules.h"
#include "asw_player.h"
#include "asw_announcer.h"
#include "ai_criteria.h"
#include "asw_objective_dummy.h"
#include "asw_marine.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_mission_objective, CASW_Objective );

IMPLEMENT_SERVERCLASS_ST(CASW_Objective, DT_ASW_Objective)	
	//SendPropInt		(SENDINFO(m_MarineProfileIndex), 10 ),
	//SendPropEHandle (SENDINFO(m_MarineEntity) ),
	//SendPropEHandle (SENDINFO(m_Commander) ),
	SendPropString( SENDINFO( m_ObjectiveTitle ) ),
	SendPropString( SENDINFO( m_ObjectiveDescription1 ) ),
	SendPropString( SENDINFO( m_ObjectiveDescription2 ) ),
	SendPropString( SENDINFO( m_ObjectiveDescription3 ) ),
	SendPropString( SENDINFO( m_ObjectiveDescription4 ) ),
	SendPropString( SENDINFO( m_ObjectiveImage ) ),
	SendPropString( SENDINFO( m_ObjectiveMarkerName ) ),
	SendPropString( SENDINFO( m_ObjectiveInfoIcon1 ) ),
	SendPropString( SENDINFO( m_ObjectiveInfoIcon2 ) ),
	SendPropString( SENDINFO( m_ObjectiveInfoIcon3 ) ),
	SendPropString( SENDINFO( m_ObjectiveInfoIcon4 ) ),
	SendPropString( SENDINFO( m_ObjectiveInfoIcon5 ) ),
	SendPropString( SENDINFO( m_ObjectiveIcon ) ),
	SendPropString( SENDINFO( m_MapMarkings ) ),	
	SendPropBool( SENDINFO( m_bComplete ) ),
	SendPropBool( SENDINFO( m_bFailed ) ),
	SendPropBool( SENDINFO( m_bOptional ) ),	
	SendPropBool( SENDINFO( m_bDummy ) ),
	SendPropBool( SENDINFO( m_bVisible ) ),
	SendPropInt( SENDINFO( m_Priority ) ),
	SendPropInt( SENDINFO( m_nXPReward ) ),
	SendPropFloat( SENDINFO( m_flVisibleStartTime ) ),
	SendPropFloat( SENDINFO( m_flRadius ) ),
	SendPropEHandle( SENDINFO( m_hCompletor ) ),
	SendPropInt( SENDINFO( m_nObjectiveTextIdx ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Objective )

	// Variables.
	DEFINE_AUTO_ARRAY( m_ObjectiveTitle, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveDescription1, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveDescription2, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveDescription3, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveDescription4, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveImage, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveMarkerName, FIELD_CHARACTER ),
	DEFINE_FIELD( m_nObjectiveTextIdx, FIELD_SHORT ),
	DEFINE_FIELD( m_bComplete, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bFailed, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_bOptional, FIELD_BOOLEAN, "Optional" ),
	DEFINE_FIELD( m_bDummy, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_bVisible, FIELD_BOOLEAN, "Visible" ),
	DEFINE_KEYFIELD( m_Priority, FIELD_INTEGER,	"Priority" ),
	DEFINE_FIELD( m_flVisibleStartTime, FIELD_TIME ),
	DEFINE_KEYFIELD( m_flRadius, FIELD_FLOAT, "Radius" ),
	DEFINE_FIELD( m_hCompletor, FIELD_EHANDLE ),
	DEFINE_AUTO_ARRAY( m_ObjectiveInfoIcon1, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveInfoIcon2, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveInfoIcon3, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveInfoIcon4, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveInfoIcon5, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_ObjectiveIcon, FIELD_CHARACTER ),	
	DEFINE_AUTO_ARRAY( m_MapMarkings, FIELD_CHARACTER ),

	DEFINE_OUTPUT( m_OnObjectiveComplete, "OnObjectiveComplete" ),

	DEFINE_INPUTFUNC( FIELD_BOOLEAN,	"SetVisible",			InputSetVisible ),
	DEFINE_INPUTFUNC( FIELD_VOID,		"ShowObjectiveMessage",	InputShowObjectiveMessage ),
	DEFINE_INPUTFUNC( FIELD_STRING,		"ShowStoryScene",		InputShowStoryScene ),
END_DATADESC()


CASW_Objective::CASW_Objective() : m_bWarnedAboutMissingText(false)
{
	AddEFlags( EFL_FORCE_CHECK_TRANSMIT );

	m_bVisible = true;
	m_flVisibleStartTime = gpGlobals->curtime;
	m_flRadius = 300.0f;
	m_nObjectiveTextIdx = IASW_Mission_Text_Database::INVALID_INDEX;
}


CASW_Objective::~CASW_Objective()
{
}

// alien swarm objectives in random maps get decorated with the 
// room name, like room54_objective_foo, so that if the same
// tile is placed more than once we won't have an entity IO collision.
// So, to get the original entity name, we skip to just after the first
// underscore. 
// The exception is if the entity name starts with @ which is the 
// nomenclature for a nondecorated name.
static const char *UndecorateEntityName( const string_t &decoratedName )
{
	if ( !decoratedName ) return NULL;
	const char *psz = decoratedName.ToCStr();
	AssertMsg( psz, "Received NULL entity name from a CASW_Objective.\n" );
	if ( psz[0] == '@' )
	{
		return psz;
	}
	else
	{
		// find the first _
		const char *pUnderscore = V_strnchr( psz, '_', 256 );
		if ( pUnderscore )
		{
			return pUnderscore + 1;
		}
		else
		{
			AssertMsg1( false, "Objective entity name %s could not be undecorated.", psz );
			return psz;
		}
	}
}

void CASW_Objective::Spawn( void )
{
	BaseClass::Spawn();
	const char *pszMissionFilename = NULL;
	{
		KeyValues *pGenerationOptions = missionchooser->RandomMissions()->GetGenerationOptions();
		if ( pGenerationOptions )
		{
			KeyValues *pkvFilename = pGenerationOptions->FindKey( "Filename" );
			if ( pkvFilename )
			{
				pszMissionFilename = pkvFilename->GetString();
			}

			m_nObjectiveTextIdx = missionchooser->MissionTextDatabase()->FindMissionTextID( UndecorateEntityName(GetEntityName()), pszMissionFilename );
		}
	}
}

void CASW_Objective::LevelInitPostEntity( void )
{
	// don't reward XP for dummy objectives, the main objective does this
	if ( m_bDummy )
		return;

	if ( !missionchooser || !missionchooser->LocationGrid() )
		return;

	// get the index of the current mission based on the map name
	char mapName[255];
	//Q_FileBase( engine->GetLevelName(), mapName, sizeof(mapName) );	
	Q_strcpy( mapName, STRING(gpGlobals->mapname) );
	if ( Q_strnicmp( mapName, "gridrandom", 10 ) )
		return;

	const char* pCoordStart = mapName + 10;
	if ( *pCoordStart == 0 )
		return;

	int mission_id = atoi( pCoordStart );
	IASW_Location *pLoc = missionchooser->LocationGrid()->GetLocationByID( mission_id );
	if ( pLoc )
	{
		m_nXPReward = pLoc->GetXPReward() / ASWGameRules()->GetMissionManager()->GetTotalObjectives();
	}
}

// always send this info to players
int CASW_Objective::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

void CASW_Objective::SetComplete( bool bComplete, CBaseEntity *pCompletor )
{
	m_hCompletor = pCompletor;

	if ( m_bComplete == bComplete ) 
		return;

	bool bOld = m_bComplete;
	m_bComplete = bComplete;

	if ( !bOld && m_bComplete )
	{
		m_OnObjectiveComplete.FireOutput(this, this);
		ASWGameResource()->IncrementObjectiveXP( GetXPRewardForObjective() );
		ASWGameRules()->ShowObjectiveMessage( this, MISSION_COMPLETE_SEQUENCE_COMPLETED );
	}
	
	if (ASWGameRules() && ASWGameRules()->GetMissionManager() && ASWGameRules()->GetGameState() == ASW_GS_INGAME)	// only emit objective complete sounds in the middle of a mission
	{
		if ( !ASWGameRules()->IsTutorialMap() )
		{
			if ( !ASWGameRules()->GetMissionManager()->CheckMissionComplete() ) // mission is not complete
			{
				// play objective complete sound
				if (!bOld && bComplete)
				{
					for ( int i = 1; i <= gpGlobals->maxClients; i++ )
					{
						CASW_Player* pPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

						if ( pPlayer )
						{
							pPlayer->EmitPrivateSound("Game.ObjectiveComplete");
						}
					}

					{
						AI_CriteriaSet criteria;
						ASWGameRules()->GetAnnouncer()->DispatchResponse( "ObjectiveComplete", GatherObjectiveCriteria( &criteria ) );
					}
				}
			}
			else // mission is complete, play mission complete vox
			{
				if (!bOld && bComplete)
				{
					AI_CriteriaSet criteria;
					ASWGameRules()->GetAnnouncer()->DispatchResponse( "MissionComplete", GatherObjectiveCriteria( &criteria ) );
				}
			}
		}
	}
}

void CASW_Objective::SetFailed(bool bFailed)
{
	if ( m_bFailed != bFailed )
	{
		if ( bFailed )
		{
			AI_CriteriaSet criteria;
			ASWGameRules()->GetAnnouncer()->DispatchResponse( "ObjectiveFailed", GatherObjectiveCriteria( &criteria ) );	
		}
		else
		{
			AI_CriteriaSet criteria;
			ASWGameRules()->GetAnnouncer()->DispatchResponse( "ObjectiveUnfailed", GatherObjectiveCriteria( &criteria ) );	
		}
	}

	m_bFailed = bFailed;

	if (ASWGameRules() && ASWGameRules()->GetMissionManager())
		ASWGameRules()->GetMissionManager()->CheckMissionComplete();
}

void CASW_Objective::SetVisible( bool bVisible )
{
	bool bOldVisibilityValue = m_bVisible;
	m_bVisible = bVisible;

	if ( m_bVisible )
	{
		m_flVisibleStartTime = gpGlobals->curtime;
	}

	if ( bOldVisibilityValue != m_bVisible )
	{
		AI_CriteriaSet criteria( "visible", m_bVisible ? "1" : "0"  );
		ASWGameRules()->GetAnnouncer()->DispatchResponse( "ObjectiveSetVisible", GatherObjectiveCriteria( &criteria ) );	
	}

	Msg("Objective %s SetVisible %d\n", STRING(GetEntityName()), m_bVisible.Get());

	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "ShowObjectives" );
		WRITE_FLOAT( 5.0f );
	MessageEnd();
}

void CASW_Objective::ShowUpdate( void )
{
	Msg( "Objective %s ShowObjectivesMessage\n", STRING(GetEntityName()) );

	ASWGameRules()->ShowObjectiveMessage( this, MISSION_COMPLETE_SEQUENCE_UPDATE );
}

float CASW_Objective::GetXPRewardForObjective( void )
{
	return m_nXPReward;
}

void CASW_Objective::AlienKilled(CBaseEntity* pAlien) { }
void CASW_Objective::MarineKilled(CASW_Marine* pMarine) { }
void CASW_Objective::EggKilled(CASW_Egg* pEgg) { }
void CASW_Objective::GooKilled(CASW_Alien_Goo* pGoo) { }
void CASW_Objective::MissionStarted(void) { }
void CASW_Objective::MissionFail(void) { }
void CASW_Objective::MissionSuccess(void) { }

bool CASW_Objective::KeyValue( const char *szKeyName, const char *szValue )
{
	if ( FStrEq( szKeyName, "objectivetitle" ) )
	{
		Q_strncpy( m_ObjectiveTitle.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectivedescription1" ) )
	{
		Q_strncpy( m_ObjectiveDescription1.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectivedescription2" ) )
	{
		Q_strncpy( m_ObjectiveDescription2.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectivedescription3" ) )
	{
		Q_strncpy( m_ObjectiveDescription3.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectivedescription4" ) )
	{
		Q_strncpy( m_ObjectiveDescription4.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectiveimage" ) )
	{
		Q_strncpy( m_ObjectiveImage.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectivemarkername" ) )
	{
		Q_strncpy( m_ObjectiveMarkerName.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectiveinfoicon1" ) )
	{
		Q_strncpy( m_ObjectiveInfoIcon1.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectiveinfoicon2" ) )
	{
		Q_strncpy( m_ObjectiveInfoIcon2.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectiveinfoicon3" ) )
	{
		Q_strncpy( m_ObjectiveInfoIcon3.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectiveinfoicon4" ) )
	{
		Q_strncpy( m_ObjectiveInfoIcon4.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectiveinfoicon5" ) )
	{
		Q_strncpy( m_ObjectiveInfoIcon5.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "objectiveicon" ) )
	{
		Q_strncpy( m_ObjectiveIcon.GetForModify(), szValue, 255 );
		return true;
	}
	if ( FStrEq( szKeyName, "mapmarkings" ) )
	{
		Q_strncpy( m_MapMarkings.GetForModify(), szValue, 255 );
		return true;
	}
	
	if ( FStrEq( szKeyName, "priority" ) )
	{
		m_Priority = atoi( szValue );
		return true;
	}

	return BaseClass::KeyValue( szKeyName, szValue );
}



AI_CriteriaSet * CASW_Objective::GatherObjectiveCriteria( AI_CriteriaSet * RESTRICT pCriteria )
{
	// store the symbols for the criteria we will often add
	static const CUtlSymbol sIsComplete = AI_CriteriaSet::ComputeCriteriaSymbol( "isComplete" );
	static const CUtlSymbol sIsFailed   = AI_CriteriaSet::ComputeCriteriaSymbol( "isFailed" );
	static const CUtlSymbol sIsOptional = AI_CriteriaSet::ComputeCriteriaSymbol( "isOptional" );
	static const CUtlSymbol sIsDummy    = AI_CriteriaSet::ComputeCriteriaSymbol( "isDummy" );
	static const CUtlSymbol sIsHidden   = AI_CriteriaSet::ComputeCriteriaSymbol( "isHidden" );
	static const CUtlSymbol sObjectiveEntityName    = AI_CriteriaSet::ComputeCriteriaSymbol( "objectiveentityname" );
	static const CUtlSymbol sObjectiveClassName     = AI_CriteriaSet::ComputeCriteriaSymbol( "objectiveclassname" );

	pCriteria->AppendCriteria( sIsComplete,	IsObjectiveComplete()	? "1" : "0" );
	pCriteria->AppendCriteria( sIsFailed,	IsObjectiveFailed()		? "1" : "0" );
	pCriteria->AppendCriteria( sIsOptional, IsObjectiveOptional()	? "1" : "0" );
	pCriteria->AppendCriteria( sIsDummy,	IsObjectiveDummy()		? "1" : "0" );
	pCriteria->AppendCriteria( sIsHidden,	IsObjectiveHidden()		? "1" : "0" );

	pCriteria->AppendCriteria( sObjectiveEntityName, GetEntityName().ToCStr() );
	pCriteria->AppendCriteria( sObjectiveClassName,  GetClassname() );

	return pCriteria;
}


void CASW_Objective::InputSetVisible( inputdata_t &inputdata )
{
	SetVisible( inputdata.value.Bool() );
}

void CASW_Objective::InputShowObjectiveMessage( inputdata_t &inputdata )
{
	ShowUpdate();
}

void CASW_Objective::InputShowStoryScene( inputdata_t &inputdata )
{
	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "ShowStoryScene" );
	WRITE_STRING( inputdata.value.String() );
	MessageEnd();
}


/// convenience function for objectives that have a CompletionStagesTotal, 	CompletionStagesDone, CompletionRatio criteria triple
void CASW_ObjectiveStaged::AppendCompletionStageCriteria( AI_CriteriaSet * RESTRICT pCriteria, int totalStages, int completedStages )
{
	static const CUtlSymbol sCompletionStagesTotal = AI_CriteriaSet::ComputeCriteriaSymbol( "CompletionStagesTotal" );
	static const CUtlSymbol sCompletionStagesDone  = AI_CriteriaSet::ComputeCriteriaSymbol( "CompletionStagesDone" );
	static const CUtlSymbol sCompletionRatio  = AI_CriteriaSet::ComputeCriteriaSymbol( "CompletionRatio" );

	char buf[16];
	float flCompletionPercentage = ((float) completedStages) / ((float) totalStages);

	Q_snprintf( buf, 16, "%d", totalStages );
	pCriteria->AppendCriteria( sCompletionStagesTotal, buf );

	Q_snprintf( buf, 16, "%d", completedStages );
	pCriteria->AppendCriteria( sCompletionStagesDone, buf );

	Q_snprintf( buf, 16, "%.3f", flCompletionPercentage );
	pCriteria->AppendCriteria( sCompletionRatio, buf );
}


void CASW_ObjectiveStaged::Advance()
{
	AI_CriteriaSet criteria;
	ASWGameRules()->GetAnnouncer()->DispatchResponse( "ObjectiveStageAdvance", GatherObjectiveCriteria( &criteria ) );	
}

void CASW_ObjectiveStaged::Decrease()
{
	AI_CriteriaSet criteria;
	ASWGameRules()->GetAnnouncer()->DispatchResponse( "ObjectiveStageDecrease", GatherObjectiveCriteria( &criteria ) );	
}


CASW_Objective_Dummy * CASW_Objective::GetDummyForObjective( const CASW_Objective *pActiveObjective )
{
	if ( !pActiveObjective )
	{
		return NULL;
	}

	// Find the markers
	for ( int iObjective = 0; iObjective < ASW_MAX_OBJECTIVES; ++iObjective )
	{
		CASW_Objective *pObjective = ASWGameResource()->GetObjective( iObjective );

		if ( pObjective && pObjective->IsObjectiveDummy() && !pObjective->IsObjectiveHidden() )
		{
			CASW_Objective_Dummy *pDummyObjective = static_cast<CASW_Objective_Dummy*>( pObjective );
			CASW_Objective *pParentObjective = pDummyObjective->GetMaster();

			if ( pParentObjective && pParentObjective == pActiveObjective )
			{
				return pDummyObjective;
			}
		}
	}

	return NULL;
}

CASW_Objective * CASW_Objective::GetActiveObjective()
{
	CASW_Objective *pActiveObjective = NULL;

	for ( int iObjective = 0; iObjective < ASW_MAX_OBJECTIVES; ++iObjective )
	{
		CASW_Objective *pObjective = ASWGameResource()->GetObjective( iObjective );

		if ( pObjective && !pObjective->IsObjectiveDummy() && 
			!pObjective->IsObjectiveHidden() && !pObjective->IsObjectiveComplete() && !pObjective->IsObjectiveFailed() )
		{
			pActiveObjective = pObjective;
			break;
		}
	}

	return pActiveObjective;
}