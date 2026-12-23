#include "cbase.h"
#include "asw_debrief_stats.h"
#include "asw_shareddefs.h"
#include "asw_marine.h"
#include "asw_marine_resource.h"
#include "asw_game_resource.h"
#include "asw_gamerules.h"
#include "asw_debrief_info.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_debrief_stats, CASW_Debrief_Stats );
PRECACHE_REGISTER( asw_debrief_stats );

IMPLEMENT_SERVERCLASS_ST(CASW_Debrief_Stats, DT_ASW_Debrief_Stats)	
	SendPropArray3	( SENDINFO_ARRAY3(m_iKills), SendPropInt( SENDINFO_ARRAY(m_iKills) ) ),
	SendPropArray3	( SENDINFO_ARRAY3(m_fAccuracy), SendPropFloat( SENDINFO_ARRAY(m_fAccuracy) ) ),
	SendPropArray3	( SENDINFO_ARRAY3(m_iFF), SendPropInt( SENDINFO_ARRAY(m_iFF) ) ),
	SendPropArray3	( SENDINFO_ARRAY3(m_iDamage), SendPropInt( SENDINFO_ARRAY(m_iDamage) ) ),
	SendPropArray3	( SENDINFO_ARRAY3(m_iShotsFired), SendPropInt( SENDINFO_ARRAY(m_iShotsFired) ) ),
	SendPropArray3	( SENDINFO_ARRAY3(m_iWounded), SendPropInt( SENDINFO_ARRAY(m_iWounded) ) ),
	SendPropArray3	( SENDINFO_ARRAY3(m_iAliensBurned), SendPropInt( SENDINFO_ARRAY(m_iAliensBurned) ) ),
	SendPropArray3	( SENDINFO_ARRAY3(m_iHealthHealed), SendPropInt( SENDINFO_ARRAY(m_iHealthHealed) ) ),
	SendPropArray3	( SENDINFO_ARRAY3(m_iFastHacks), SendPropInt( SENDINFO_ARRAY(m_iFastHacks) ) ),	
	SendPropArray3	( SENDINFO_ARRAY3(m_iSkillPointsAwarded), SendPropInt( SENDINFO_ARRAY(m_iSkillPointsAwarded) ) ),	
	
	SendPropFloat(SENDINFO(m_fTimeTaken)),
	SendPropInt(SENDINFO(m_iTotalKills)),
	SendPropInt(SENDINFO(m_iEggKills)),
	SendPropInt(SENDINFO(m_iParasiteKills)),
	SendPropInt(SENDINFO(m_iDroneKills)),
	SendPropInt(SENDINFO(m_iShieldbugKills)),

	SendPropString( SENDINFO( m_DebriefText1 ) ),
	SendPropString( SENDINFO( m_DebriefText2 ) ),
	SendPropString( SENDINFO( m_DebriefText3 ) ),

	SendPropBool( SENDINFO( m_bJustUnlockedCarnage ) ),
	SendPropBool( SENDINFO( m_bJustUnlockedUber ) ),
	SendPropBool( SENDINFO( m_bJustUnlockedHardcore ) ),
	SendPropBool( SENDINFO( m_bBeatSpeedrunTime ) ),

	SendPropFloat(SENDINFO(m_fBestTimeTaken)),
	SendPropInt(SENDINFO(m_iBestKills)),
	SendPropInt(SENDINFO(m_iSpeedrunTime)),
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Debrief_Stats )
END_DATADESC()

CASW_Debrief_Stats::CASW_Debrief_Stats()
{
	//Msg("[S] CASW_Debrief_Stats created\n");
	m_bBeatSpeedrunTime = false;
}

CASW_Debrief_Stats::~CASW_Debrief_Stats()
{
	//Msg("[S] CASW_Debrief_Stats destroyed\n");
}

void CASW_Debrief_Stats::Spawn( void )
{
	BaseClass::Spawn();

	CASW_Debrief_Info* pDebriefInfo = dynamic_cast<CASW_Debrief_Info*>(gEntList.FindEntityByClassname( NULL, "asw_debrief_info" ));
	if (pDebriefInfo)
	{
		Q_strncpy( m_DebriefText1.GetForModify(), STRING( pDebriefInfo->m_DebriefText1 ), 255 );
		Q_strncpy( m_DebriefText2.GetForModify(), STRING( pDebriefInfo->m_DebriefText2 ), 255 );
		Q_strncpy( m_DebriefText3.GetForModify(), STRING( pDebriefInfo->m_DebriefText3 ), 255 );
	}
	else
	{
		Q_snprintf(m_DebriefText1.GetForModify(), 255, "");
		Q_snprintf(m_DebriefText2.GetForModify(), 255, "");
		Q_snprintf(m_DebriefText3.GetForModify(), 255, "");
	}	
}

int CASW_Debrief_Stats::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

int CASW_Debrief_Stats::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_FULLCHECK );
}

int CASW_Debrief_Stats::GetSkillPointsAwarded(int iProfileIndex)
{
	if (!ASWGameRules())
		return 4;
	CASW_Game_Resource *pGameResource = ASWGameResource();
	if (!pGameResource)
		return 4;

	for (int i=0;i<ASW_MAX_MARINE_RESOURCES;i++)
	{
		CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
		if (pMR && pMR->GetProfileIndex() == iProfileIndex)
			return m_iSkillPointsAwarded[i];
	}
	return 4;
}

CASW_Debrief_Stats* GetDebriefStats()
{
	return ASWGameRules() ? ASWGameRules()->m_hDebriefStats.Get() : NULL;
}