#include "cbase.h"
#include "asw_buff_disease.h"
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
#include "asw_buff_class_map.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#else
#include "asw_marine.h"
#include "asw_alien.h"
#include "particle_parse.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_disease, CASW_Buff_Disease );

#define DISEASE_SPREAD_INTERVAL 1.0f
#define DISEASE_SPREAD_RADIUS 200.0f

CASW_Buff_Disease::CASW_Buff_Disease()
{
#ifdef GAME_DLL
	m_flDiseaseSpreadTime = gpGlobals->curtime + DISEASE_SPREAD_INTERVAL;
#endif
}

CASW_Buff_Disease::~CASW_Buff_Disease()
{

}

#ifdef GAME_DLL
void CASW_Buff_Disease::Update( float flFrameTime )
{
	BaseClass::Update( flFrameTime );

	if ( sm_nInfectMode == kINFECT_AT_INTERVALS )
	{
		// Periodically check for nearby entities to spread to
		if ( gpGlobals->curtime > m_flDiseaseSpreadTime )
		{
			InfectNearbyAliens( DISEASE_SPREAD_RADIUS );
			m_flDiseaseSpreadTime = gpGlobals->curtime + DISEASE_SPREAD_INTERVAL;
		}
	}
}

void CASW_Buff_Disease::InfectNearbyAliens( float flWithinRadius )
{
	CBaseEntity *pNearby[64];
	int nCount = UTIL_EntitiesInSphere( pNearby, 64, GetOuter()->GetAbsOrigin(), flWithinRadius, FL_NPC );
	const char * const pszMyBuffName = GetStaticData()->m_pszBuffName;
	const int nBuffDefinitionIndex = GetBuffDefinitionIndex();
	const float flInitialDuration = GetInitialDuration();
	CBaseEntity * const pOuter = GetOuter();

	DispatchParticleEffect( "disease_burst", pOuter->GetAbsOrigin(), Vector( flWithinRadius, 0, 0 ), QAngle( 0, 0, 0 ) );
	GetOuter()->EmitSound( "ASW_Disease.Burst" );

	for ( int i = 0; i < nCount; i++ )
	{
		if ( !IsAlienClass( pNearby[i]->Classify() ) )		// only spread to aliens
		{
			continue;
		}

		CASW_Alien *pAlien = static_cast< CASW_Alien* >( pNearby[i] );
		CASW_Buff *pTargetHasBuff = pAlien->BuffManager()->GetActiveBuff( pszMyBuffName );
		// if we're in infect-on-death mode, and the target already has the disease buff,
		// then reapply the buff (which will cause it to reset the end time on the buff
		// already present). Otherwise, only infect healthy aliens.
		if ( !pTargetHasBuff || sm_nInfectMode == kINFECT_ON_DEATH )		
		{
			// infect them
			pAlien->BuffManager()->AddBuff( nBuffDefinitionIndex, flInitialDuration, pOuter );
		}
	}
}

void CASW_Buff_Disease::OnOuterEvent_Killed( const CTakeDamageInfo& info )
{
	BaseClass::OnOuterEvent_Killed(info);

	if ( sm_nInfectMode == kINFECT_ON_DEATH )
	{
		InfectNearbyAliens( DISEASE_SPREAD_RADIUS );
	}
}

#endif
