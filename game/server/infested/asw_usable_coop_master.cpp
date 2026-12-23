//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "asw_usable_coop_master.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_DATADESC( IASW_Usable_Coop_Master )
	DEFINE_THINKFUNC( ThinkWithUsersWrapper ),
END_DATADESC()


const float IASW_Usable_Coop_Master::s_fkThinkInterval = 0.1f;

void IASW_Usable_Coop_Master::RegisterAddUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser )
{
	/// set true if we should start thinking. (If we already have a user, we're thinking already.)
	bool bCommenceThinking = m_hUsers.Count() == 0 ;

	CHandle<CASW_Marine> hUser(pUser);
	int nMarineIdx = m_hUsers.Find( CHandle<CASW_Marine>(hUser) );
	if ( nMarineIdx >= 0 )
	{
		AssertMsg3( false, "Added %s as user to %s via %s but it's already there!", 
			pUser->GetDebugName(), GetDebugName(), m_hSlaves[slaveIdx].Slave()->GetDebugName() );
	}
	else
	{
		m_hUsers.AddToTail( hUser );
	}

	if ( GetNumUsers() == GetNumUsersRequired() )
	{
		OnFull();
	}

	// don't start thinking if OnFull() disabled this  master.
	if ( bCommenceThinking && GetNumUsersRequired() > 0 )
	{
		SetThink( &IASW_Usable_Coop_Master::ThinkWithUsersWrapper );
		SetNextThink( gpGlobals->curtime );
	}
}

void IASW_Usable_Coop_Master::RegisterRemoveUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser )
{
	if ( !m_hUsers.FindAndFastRemove( CHandle<CASW_Marine>(pUser) ) )
	{
		AssertMsg3( false, "Tried to remove %s from %s (via %s) but it wasn't a user already!",
			pUser->GetDebugName(), GetDebugName(), m_hSlaves[slaveIdx].Slave()->GetDebugName() );
	}
}

void IASW_Usable_Coop_Master::ThinkWithUsersWrapper()
{
	if ( m_hUsers.Count() > 0 )
	{
		OnThinkWithUsers();
		SetNextThink( gpGlobals->curtime + s_fkThinkInterval ); 
	}
	else
	{
		// quit thinking
		SetThink(NULL);
	}
}

bool IASW_Usable_Coop_Master::IsBeingUsedByMarine( CASW_Marine *pMarine )
{
	return m_hUsers.Find(pMarine) != m_hUsers.InvalidIndex();
}

void IASW_Usable_Coop_Master::Disable()
{
	SetNumUsersRequired(0);
	// if we have users, remove them.
	while ( GetNumUsers() > 0 )
	{
		int slaveIdx = FindSlaveForMarine(m_hUsers[0]);
		if ( m_hSlaves.IsValidIndex(slaveIdx) )
		{
			RemoveUser( slaveIdx, m_hUsers[0] );
		}
		else
		{
			AssertMsg2( false, "Marine %s attached to %s but has no associated slave tether?",
				m_hUsers[0]->GetDebugName(), GetDebugName() );
			RemoveUserWhenSlaveHasBeenMisplaced( 0 );
		}
	}
}

void IASW_Usable_Coop_Master::RemoveUserWhenSlaveHasBeenMisplaced( int iMarineIdx )
{
	// just remove it from the directory, I guess
	m_hUsers.FastRemove(iMarineIdx);
}

void IASW_Usable_Coop_Master::RemoveUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser )
{
	SlaveInfo_t &slaveInfo = m_hSlaves[slaveIdx];
	Assert( slaveInfo.Slave() );
	Assert( slaveInfo.Slave()->IsMarineAttached(pUser)  );
	if ( pUser->m_hUsingEntity.Get() == slaveInfo.Entity() )
	{
		pUser->StopUsing();
	}
	else
	{
		AssertMsg2( false, "Tried to remove %s from %s but he wasn't using it!", 
			pUser->GetDebugName(), slaveInfo.Entity()->GetDebugName() );
	}
}


IASW_Usable_Coop_Master::SlaveIdx_t IASW_Usable_Coop_Master::FindSlaveForMarine( CASW_Marine *pMarine )
{
	const int nCount = m_hSlaves.Count();
	for ( int i = 0 ; i < nCount ; ++i )
	{
		IASW_Usable_Coop_Slave *pSlave = m_hSlaves[i].Slave();
		AssertMsg1( pSlave, "One of the slaves for %s has gone away!", GetDebugName() );
		if ( pSlave && pSlave->IsMarineAttached(pMarine) )
			return i;
	}
	return m_hSlaves.InvalidIndex();
}

IASW_Usable_Coop_Master::SlaveIdx_t IASW_Usable_Coop_Master::FindIndexForSlaveObject( IASW_Usable_Coop_Slave *pSlave )
{
	for ( int i = m_hSlaves.Count() - 1 ; i >= 0 ; --i )
	{
		if ( m_hSlaves[i].Slave() == pSlave )
			return i;
	}
	return m_hSlaves.InvalidIndex();
}

void IASW_Usable_Coop_Slave::MarineStartedUsing(CASW_Marine* pMarine)
{
	GetMaster()->RegisterAddUser( GetMaster()->FindIndexForSlaveObject(this), pMarine );
}

void IASW_Usable_Coop_Slave::MarineStoppedUsing(CASW_Marine* pMarine)
{
	GetMaster()->RegisterRemoveUser( GetMaster()->FindIndexForSlaveObject(this), pMarine );
}
