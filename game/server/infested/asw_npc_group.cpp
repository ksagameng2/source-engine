#include "cbase.h"
#include "asw_npc_group.h"
#include "ai_basenpc.h"
#include "asw_director.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CASW_NPC_Group::CASW_NPC_Group()
{
	m_bAutoDelete = false;
	m_flGroupPositionTime = NULL;
	m_iMaxGroupSize = 0;
	m_NPCs.Purge();
	m_flCreationTime = gpGlobals->curtime;
	m_hTarget = NULL;
	m_bDamagedByMarine = false;
}

CASW_NPC_Group::~CASW_NPC_Group()
{
	for ( int i = 0; i < m_NPCs.Count(); i++ )
	{
		m_NPCs[i]->SetNPCGroup( NULL );
	}
	ASWDirector()->OnNPCGroupDeleted( this );
}


void CASW_NPC_Group::OnNPCKilled( IASW_Spawnable_NPC *pSpawnableNPC )
{
	RemoveNPC( pSpawnableNPC );
}

void CASW_NPC_Group::OnNPCDeleted( IASW_Spawnable_NPC *pSpawnableNPC )
{
	RemoveNPC( pSpawnableNPC );
}

void CASW_NPC_Group::RemoveNPC( IASW_Spawnable_NPC *pSpawnableNPC )
{
	if ( !pSpawnableNPC )
		return;

	int index = m_NPCs.Find( pSpawnableNPC );

	if ( index == m_NPCs.InvalidIndex() )
		return;

	m_NPCs.Remove( index );
	pSpawnableNPC->SetNPCGroup( NULL );

	if ( m_NPCs.Count() == 0 && m_bAutoDelete )
	{
		delete this;
	}
}

void CASW_NPC_Group::AddNPC( IASW_Spawnable_NPC *pSpawnableNPC )
{
	if ( !pSpawnableNPC )
		return;

	if ( m_NPCs.Find( pSpawnableNPC ) != m_NPCs.InvalidIndex() )
		return;

	pSpawnableNPC->SetNPCGroup( this );
	m_NPCs.AddToTail( pSpawnableNPC );
	m_iMaxGroupSize = MAX( m_iMaxGroupSize, m_NPCs.Count() );
}

IASW_Spawnable_NPC* CASW_NPC_Group::GetNPC( int index )
{
	if ( index < 0 || index >= m_NPCs.Count() )
		return NULL;

	return m_NPCs[ index ];
}

// returns the average position of the group
const Vector& CASW_NPC_Group::GetGroupPosition()
{
	if ( m_NPCs.Count() <= 0 )
	{
		return vec3_origin;
	}
	if ( m_flGroupPositionTime == 0 || gpGlobals->curtime > m_flGroupPositionTime + 1.0f )
	{
		m_vecGroupPosition = vec3_origin;
		int iCount = 0;
		for ( int i = 0; i < m_NPCs.Count(); i++ )
		{
			CAI_BaseNPC* pEnt = m_NPCs[i]->GetNPC();
			if ( !pEnt )
				continue;

			m_vecGroupPosition += pEnt->GetAbsOrigin();
			iCount++;
		}		
		m_vecGroupPosition /= iCount;
	}
	return m_vecGroupPosition;
}

// =====================================================================

CASW_NPC_Horde_Group::CASW_NPC_Horde_Group()
{
	m_flRelativeGroupSize = 0.0f;
	m_flDestroyGroupTime = 0.0f;
}

CASW_NPC_Horde_Group::~CASW_NPC_Horde_Group()
{

}

float CASW_NPC_Horde_Group::GetHordeVolume()
{
	if ( m_iMaxGroupSize <= 0 )
		return 0.0f;

	return ( (float) m_NPCs.Count() / (float) m_iMaxGroupSize ) * m_flRelativeGroupSize;
}

void CASW_NPC_Horde_Group::OnAsleep( IASW_Spawnable_NPC *pSpawnableNPC )
{
	// hordes want to empty out if the aliens go asleep, so the sound stops
	RemoveNPC( pSpawnableNPC );
}