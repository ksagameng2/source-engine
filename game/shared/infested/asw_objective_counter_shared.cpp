#include "cbase.h"
#include "asw_objective_counter_shared.h"
#include "asw_marine_shared.h"

#ifdef CLIENT_DLL
	#include "c_asw_marine.h"
	#include "vgui/ILocalize.h"
	#include "tier3/tier3.h"
#else
	#include "asw_marine.h"
#endif

#include "missionchooser/iasw_mission_chooser.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_objective_counter, CASW_Objective_Counter );

#ifdef GAME_DLL

BEGIN_DATADESC( CASW_Objective_Counter )
	DEFINE_KEYFIELD( m_iTarget, FIELD_INTEGER,	"TargetCount" ),
	DEFINE_AUTO_ARRAY( m_PluralToken, FIELD_CHARACTER ),
	DEFINE_AUTO_ARRAY( m_SingularToken, FIELD_CHARACTER ),
	DEFINE_FIELD( m_iCurrent, FIELD_INTEGER ),

	DEFINE_INPUTFUNC( FIELD_VOID, "SetComplete", InputSetComplete ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SetIncomplete", InputSetIncomplete ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SetFailed", InputSetFailed ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Increment", InputIncrement ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Decrement", InputDecrement ),
END_DATADESC()

#endif

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Objective_Counter, DT_ASW_Objective_Counter )
BEGIN_NETWORK_TABLE( CASW_Objective_Counter, DT_ASW_Objective_Counter )
#ifdef CLIENT_DLL
	RecvPropInt		( RECVINFO( m_iTarget ) ),
	RecvPropInt		( RECVINFO( m_iCurrent ) ),
	RecvPropString	( RECVINFO( m_PluralToken ) ),
	RecvPropString	( RECVINFO( m_SingularToken ) ),
#else
	SendPropInt		( SENDINFO( m_iTarget ) ),
	SendPropInt		( SENDINFO( m_iCurrent ) ),
	SendPropString	( SENDINFO( m_PluralToken ) ),
	SendPropString	( SENDINFO( m_SingularToken ) ),
#endif
END_NETWORK_TABLE()

CASW_Objective_Counter::CASW_Objective_Counter()
{
	m_iCurrent = 0;

#ifdef CLIENT_DLL
	m_pPluralText = NULL;
	m_pSingularText = NULL;
	m_bFoundText = false;
	m_dest_buffer[0] = '\0';
	m_iPrevCount = -1;
#endif
}


CASW_Objective_Counter::~CASW_Objective_Counter()
{
}


#ifdef GAME_DLL

void CASW_Objective_Counter::LevelInitPostEntity()
{
	BaseClass::LevelInitPostEntity();

	if ( m_iTarget == 0 )
	{
		// count how many outputs are pointing at our Increment input
		CBaseEntity *pEntity = gEntList.FirstEnt();
		while( pEntity )
		{
			datamap_t *dmap = pEntity->GetDataDescMap();
			while ( dmap )
			{
				int fields = dmap->dataNumFields;
				for ( int i = 0; i < fields; i++ )
				{
					typedescription_t *dataDesc = &dmap->dataDesc[i];
					if ( ( dataDesc->fieldType == FIELD_CUSTOM ) && ( dataDesc->flags & FTYPEDESC_OUTPUT ) )
					{
						CBaseEntityOutput *pOutput = ( CBaseEntityOutput * )( ( int )pEntity + ( int )dataDesc->fieldOffset );
						if ( pOutput )
						{
							CEventAction *pAction = pOutput->GetFirstAction();
							while ( pAction )
							{
								//Msg(" entity %d action target %s input %s\n", entindex(), STRING( pAction->m_iTargetInput ), STRING( pAction->m_iTarget ) );
								if ( !Q_stricmp( STRING( pAction->m_iTargetInput ), "Increment" )
									&& !Q_stricmp( STRING( pAction->m_iTarget ), STRING( m_iName.Get() ) ) )
								{
									m_iTarget++;
								}
								pAction = pAction->m_pNext;
							}
						}
					}
				}
				dmap = dmap->baseMap;
			}

			pEntity = gEntList.NextEnt( pEntity );
		}
	}
}

void CASW_Objective_Counter::InputSetComplete( inputdata_t &inputdata )
{
	SetComplete( true, inputdata.pActivator );
}

void CASW_Objective_Counter::InputSetIncomplete( inputdata_t &inputdata )
{
	SetComplete( false );
	SetFailed( false );
}

void CASW_Objective_Counter::InputSetFailed( inputdata_t &inputdata )
{
	SetFailed( true );
}

void CASW_Objective_Counter::InputIncrement( inputdata_t &inputdata )
{
	if ( IsObjectiveComplete() )
		return;

	m_iCurrent++;
	Advance();
	if ( m_iCurrent >= m_iTarget )
	{
		SetComplete( true, inputdata.pActivator );
	}
}

void CASW_Objective_Counter::InputDecrement( inputdata_t &inputdata )
{	
	m_iCurrent--;
	Decrease();

	if ( IsObjectiveComplete() && m_iCurrent < m_iTarget )
	{
		SetComplete( false );
	}
}

bool CASW_Objective_Counter::KeyValue( const char *szKeyName, const char *szValue )
{
	if ( FStrEq( szKeyName, "PluralToken" ) )
	{
		Q_strncpy( m_PluralToken.GetForModify(), szValue, 255 );
		return true;
	}
	else if ( FStrEq( szKeyName, "SingularToken" ) )
	{
		Q_strncpy( m_SingularToken.GetForModify(), szValue, 255 );
		return true;
	}
	return BaseClass::KeyValue( szKeyName, szValue );
}


AI_CriteriaSet * CASW_Objective_Counter::GatherObjectiveCriteria( AI_CriteriaSet *pCriteria )
{
	BaseClass::GatherObjectiveCriteria( pCriteria );
	AppendCompletionStageCriteria( pCriteria, m_iTarget, m_iCurrent );
	return pCriteria;
}

#else
// CLIENT

void CASW_Objective_Counter::OnDataChanged(DataUpdateType_t updateType)
{
	if ( updateType == DATA_UPDATE_CREATED )
	{
		FindText();
	}
	BaseClass::OnDataChanged(updateType);
}

const wchar_t* CASW_Objective_Counter::GetObjectiveTitle()
{
	if ( !m_bFoundText || !m_pPluralText || !m_pSingularText )
	{
		return L"";
	}

	if ( m_iPrevCount != m_iCurrent )	// update the string
	{		
		m_iPrevCount = m_iCurrent;
		char number_buffer[12];
		Q_snprintf( number_buffer, sizeof(number_buffer), "%d", m_iCurrent );
		wchar_t wnumber_buffer[24];
		g_pVGuiLocalize->ConvertANSIToUnicode( number_buffer, wnumber_buffer, sizeof( wnumber_buffer ) );

		Q_snprintf( number_buffer, sizeof(number_buffer), "%d", m_iTarget );
		wchar_t wnumber_buffer2[24];
		g_pVGuiLocalize->ConvertANSIToUnicode( number_buffer, wnumber_buffer2, sizeof( wnumber_buffer2 ) );

		g_pVGuiLocalize->ConstructString( m_dest_buffer, sizeof( m_dest_buffer ),
			g_pVGuiLocalize->Find( GetObjectiveTitleSource() ), 3,
			m_iTarget > 1 ? m_pPluralText : m_pSingularText, wnumber_buffer, wnumber_buffer2 );
	}
	return m_dest_buffer;
}

bool CASW_Objective_Counter::NeedsTitleUpdate()
{
	return ( m_iPrevCount != m_iCurrent );
}

void CASW_Objective_Counter::FindText()
{
	m_pPluralText = GetPluralText();
	m_pSingularText = GetSingularText();
	m_bFoundText = true;
}

wchar_t *CASW_Objective_Counter::GetPluralText()
{
	return g_pVGuiLocalize->Find( m_PluralToken );
}

wchar_t *CASW_Objective_Counter::GetSingularText()
{
	return g_pVGuiLocalize->Find( m_SingularToken );
}





/// return a pointer to m_ObjectiveTitle or a database string as appropriate
const char *CASW_Objective::GetObjectiveTitleSource() 
{
	if ( IASW_Mission_Text_Database::IsIDValid( m_nObjectiveTextIdx ) )
	{
		const char * retval = missionchooser->MissionTextDatabase()->GetShortDescriptionByID( m_nObjectiveTextIdx );
		if (retval)
			return retval;
	}

	if ( !m_bDummy && !m_bWarnedAboutMissingText )
	{
		Msg( "Couldn't find onscreen text for objective %s (class %s) in mission text database.\n", const_cast<CASW_Objective *>(this)->GetDebugName(), GetClassname() );
		m_bWarnedAboutMissingText = true ;
	}

	return m_ObjectiveTitle;
}



#endif