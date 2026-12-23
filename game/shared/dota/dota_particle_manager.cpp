//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "dota_particle_manager.h"
#include "particle_parse.h"
#include "particles/particles.h"

CDOTA_ParticleManagerSystem g_DOTAParticleManagerSystem;

CDOTA_ParticleManager *GetParticleManager( void )
{
	return g_DOTAParticleManagerSystem.m_pDOTAParticleManager;
}

CDOTA_ParticleManager::CDOTA_ParticleManager()
{
	V_memset( m_pParticles, 0, sizeof( m_pParticles ) );
	m_eventqueue.RemoveAll();
}

CDOTA_ParticleManager::~CDOTA_ParticleManager()
{
	RemoveAllParticles();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_ParticleManager::CreateParticle( const char *pParticleName, int iAttachType, CBaseEntity *pEntity )
{
	int iSlot = FindEmptyParticleSlot();

	CreateParticleEffectInternal( iSlot, pParticleName, iAttachType, pEntity );

	return iSlot;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ParticleManager::ReleaseParticleIndex( int iSlot )
{
	if ( m_pParticles[iSlot] )
	{
		delete m_pParticles[iSlot];
	}
	
	m_pParticles[iSlot] = NULL;

#ifdef GAME_DLL
	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "ReleaseParticleIndex" );
		WRITE_SHORT( iSlot );
	MessageEnd();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ParticleManager::CreateParticleEffectInternal( int iSlot, const char *pParticleName, int iAttachType, CBaseEntity *pEnt )
{
	CDOTA_ParticleElement *pNewParticle = new CDOTA_ParticleElement;
	m_pParticles[iSlot] = pNewParticle;
	
#ifdef CLIENT_DLL
	if ( iAttachType == PATTACH_WORLDORIGIN )
	{
		CParticleSystemDefinition *pDef = g_pParticleSystemMgr->FindPrecachedParticleSystem( GetParticleSystemIndex( pParticleName ));
		if ( pDef )
		{
			CUtlReference<CNewParticleEffect> pEffect = CNewParticleEffect::CreateOrAggregate( NULL, pDef, vec3_origin, NULL, -1 );
			if ( pEffect.IsValid() )
			{
				m_pParticles[iSlot]->m_hEffect = pEffect;
			}
		}
	}
	else
	{
		if ( pEnt )
		{
			m_pParticles[iSlot]->m_hEffect = pEnt->ParticleProp()->CreatePrecached( GetParticleSystemIndex( pParticleName ), (ParticleAttachment_t)iAttachType);
		}
	}
#else
	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "CreateParticle" );
		WRITE_SHORT( iSlot );
		WRITE_STRING( pParticleName );
		WRITE_SHORT( iAttachType );
		WRITE_EHANDLE( pEnt );
	MessageEnd();
#endif

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ParticleManager::DestroyParticleEffect( int iSlot, bool bDestroyImmediatly )
{
	if ( m_pParticles[iSlot] == NULL )
		return;

#ifdef CLIENT_DLL
	if ( m_pParticles[iSlot] && m_pParticles[iSlot]->m_hEffect )
	{
		if ( m_pParticles[iSlot]->m_hEffect->GetOwner() )
		{
			m_pParticles[iSlot]->m_hEffect->GetOwner()->ParticleProp()->StopEmission( m_pParticles[iSlot]->m_hEffect, true, true, bDestroyImmediatly, true );
		}
		else
		{
			m_pParticles[iSlot]->m_hEffect->StopEmission( false, bDestroyImmediatly );
		}
	}
#else
	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "DestroyParticle" );
		WRITE_SHORT( iSlot );
		WRITE_BOOL( bDestroyImmediatly );
	MessageEnd();
#endif

	delete m_pParticles[iSlot];
	m_pParticles[iSlot] = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ParticleManager::SetParticleControl( int iSlot, int iPoint, Vector vecPosition )
{
#ifdef CLIENT_DLL

	if ( m_pParticles[iSlot] && m_pParticles[iSlot]->m_hEffect )
	{
		m_pParticles[iSlot]->m_hEffect->SetControlPoint( iPoint, vecPosition );
	}

#else
	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "UpdateParticle" );
		WRITE_SHORT( iSlot );
		WRITE_SHORT( iPoint );
		WRITE_VEC3COORD( vecPosition );
	MessageEnd();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ParticleManager::SetParticleControlEnt( int iSlot, int iPoint, CBaseEntity *pEnt, int iAttachType, const char *pAttachmentName )
{
#ifdef CLIENT_DLL

	if ( m_pParticles[iSlot] && m_pParticles[iSlot]->m_hEffect && m_pParticles[iSlot]->m_hEffect->GetOwner() )
	{
		if ( pAttachmentName && Q_strlen(pAttachmentName) == 0 )
			 pAttachmentName = NULL;

		m_pParticles[iSlot]->m_hEffect->GetOwner()->ParticleProp()->AddControlPoint( m_pParticles[iSlot]->m_hEffect, iPoint, pEnt, (ParticleAttachment_t)iAttachType, pAttachmentName, vec3_origin );
	}

#else
	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "UpdateParticleEnt" );
		WRITE_SHORT( iSlot );
		WRITE_SHORT( iPoint );
		WRITE_EHANDLE( pEnt );
		WRITE_SHORT( iAttachType );
		WRITE_STRING( pAttachmentName );
	MessageEnd();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ParticleManager::RemoveAllParticles( void )
{
	for ( int i = 0; i < DOTA_PARTICLE_MANAGER_MAX_ELEMENTS; i++ )
	{
		if ( m_pParticles[i] != NULL )
		{
			delete m_pParticles[i];
			m_pParticles[i] = NULL;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_ParticleManager::FindEmptyParticleSlot( void )
{
	for ( int i = GetFirstElement(); i < GetLastElement(); i++ ) 
	{
		if ( m_pParticles[i] == NULL )
			return i;
	}

	return -1;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_ParticleManager::GetFirstElement( void )
{
#ifdef CLIENT_DLL
	return DOTA_PARTICLE_MANAGER_CLIENT_FIRST_ELEMENT;
#endif

	return DOTA_PARTICLE_MANAGER_SERVER_FIRST_ELEMENT;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_ParticleManager::GetLastElement( void )
{
#ifdef CLIENT_DLL
	return DOTA_PARTICLE_MANAGER_LAST_CLIENT_ELEMENT;
#endif

	return DOTA_PARTICLE_MANAGER_LAST_SERVER_ELEMENT;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ParticleManager::AddEventToQueue( CDOTA_QueuedParticleEvent &particleevent )
{
	m_eventqueue.AddToTail( particleevent );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_ParticleManager::HasPendingParticleCreationForSlot( int iSlot )
{
	for ( int i = 0; i < m_eventqueue.Count(); i++ )
	{
		if( m_eventqueue[i].m_iEventType == DOTA_PARTICLE_MANAGER_EVENT_CREATE && m_eventqueue[i].m_iSlot == iSlot )
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ParticleManager::RemoveAllEventsForSlot( int iSlot )
{
	for ( int i = m_eventqueue.Count() - 1; i >= 0; i-- )
	{
		if ( m_eventqueue[i].m_iSlot == iSlot )
		{
			m_eventqueue.Remove( i );
		}
	}
}

void CDOTA_ParticleManager::ExecutePendingEventsForHandle( CBaseEntity *pEntity )
{

#ifdef CLIENT_DLL
	for ( int i = 0; i < m_eventqueue.Count(); i++ )
	{
		if ( m_eventqueue[i].m_iEventType == DOTA_PARTICLE_MANAGER_EVENT_CREATE && UTIL_EntityFromUserMessageEHandle( m_eventqueue[i].m_nEncodedHandled ) == pEntity )
		{
			m_eventqueue[i].m_bExecuted = true;
			CreateParticleEffectInternal( m_eventqueue[i].m_iSlot, m_eventqueue[i].m_szParticleName, m_eventqueue[i].m_iAttachType, pEntity );
		}
		else
		{
			if ( HasActiveParticleInSlot( m_eventqueue[i].m_iSlot ) )
			{
				if ( m_eventqueue[i].m_iEventType == DOTA_PARTICLE_MANAGER_EVENT_UPDATE )
				{
					if ( UTIL_EntityFromUserMessageEHandle( m_eventqueue[i].m_nEncodedHandled ) == pEntity )
					{
						GetParticleManager()->SetParticleControlEnt( m_eventqueue[i].m_iSlot, m_eventqueue[i].m_iControlPoint, pEntity, m_eventqueue[i].m_iAttachType, m_eventqueue[i].m_szAttachmentName );
					}
					else
					{
						GetParticleManager()->SetParticleControl( m_eventqueue[i].m_iSlot, m_eventqueue[i].m_iControlPoint, m_eventqueue[i].m_vVector );
					}
				}
				else if ( m_eventqueue[i].m_iEventType == DOTA_PARTICLE_MANAGER_EVENT_RELEASE )
				{
					GetParticleManager()->ReleaseParticleIndex( m_eventqueue[i].m_iSlot );
				}

				m_eventqueue[i].m_bExecuted = true;
			}
		}
	}

	for ( int i = m_eventqueue.Count() - 1; i >= 0; i-- )
	{
		if ( m_eventqueue[i].m_bExecuted == true )
		{
			m_eventqueue.Remove( i );
		}
	}
#endif

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void MsgFunc_ParticleManagerCreate( bf_read &msg )
{

#ifdef CLIENT_DLL
	int iSlot = msg.ReadShort();

	char szParticleName[MAX_PATH];
	msg.ReadString( szParticleName, sizeof( szParticleName ) );

	int iAttachType = msg.ReadShort();
	long nHandle = msg.ReadLong();

	CBaseEntity *pEntity = UTIL_EntityFromUserMessageEHandle( nHandle );

	//No entity? Save it for later.
	if ( pEntity == NULL && iAttachType != PATTACH_WORLDORIGIN )
	{
		CDOTA_QueuedParticleEvent particleevent( DOTA_PARTICLE_MANAGER_EVENT_CREATE, iSlot, nHandle, iAttachType, 0, szParticleName );
		GetParticleManager()->AddEventToQueue( particleevent );
	}
	else
	{
		GetParticleManager()->CreateParticleEffectInternal( iSlot, szParticleName, iAttachType, pEntity );
	}
		
#endif 

}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void MsgFunc_ParticleManagerUpdate( bf_read &msg )
{
#ifdef CLIENT_DLL
	int iSlot = msg.ReadShort();
	int iControlPoint = msg.ReadShort();

	Vector vVector;
	msg.ReadBitVec3Coord( vVector );

	//Particle is active and good to go so update it
	if ( GetParticleManager()->HasActiveParticleInSlot( iSlot ) )
	{
		GetParticleManager()->SetParticleControl( iSlot, iControlPoint, vVector );
	}
	else if ( GetParticleManager()->HasPendingParticleCreationForSlot( iSlot ) ) //Particle is not created yet but it'll be eventually
	{
		CDOTA_QueuedParticleEvent particleevent( DOTA_PARTICLE_MANAGER_EVENT_UPDATE, iSlot );
		particleevent.m_iControlPoint = iControlPoint;
		particleevent.m_vVector = vVector;

		GetParticleManager()->AddEventToQueue( particleevent );
	}
	

#endif 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void MsgFunc_ParticleManagerDestroy( bf_read &msg )
{

#ifdef CLIENT_DLL
	int iSlot = msg.ReadShort();
	bool bDestroy = !!msg.ReadOneBit();

	if ( GetParticleManager()->HasActiveParticleInSlot( iSlot ) )
	{
		GetParticleManager()->DestroyParticleEffect( iSlot, bDestroy );
	}
	else if ( GetParticleManager()->HasPendingParticleCreationForSlot( iSlot ) ) //Particle is not created yet but it'll be eventually
	{
		//Particle events for this slot were never execute so just nuke them all
		GetParticleManager()->RemoveAllEventsForSlot( iSlot );
	}
	
#endif

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void MsgFunc_ParticleManagerUpdateEnt( bf_read &msg )
{
#ifdef CLIENT_DLL
	int iSlot = msg.ReadShort();
	int iControlPoint = msg.ReadShort();

	long nHandle = msg.ReadLong();

	CBaseEntity *pEntity = UTIL_EntityFromUserMessageEHandle( nHandle );
	
	int iAttachType = msg.ReadShort();

	char szAttachmentName[MAX_PATH];
	msg.ReadString( szAttachmentName, sizeof( szAttachmentName ) );

	if ( GetParticleManager()->HasActiveParticleInSlot( iSlot ) ) 
	{
		GetParticleManager()->SetParticleControlEnt( iSlot, iControlPoint, pEntity, iAttachType, szAttachmentName );
	}
	else if ( GetParticleManager()->HasPendingParticleCreationForSlot( iSlot ) )
	{
		CDOTA_QueuedParticleEvent particleevent( DOTA_PARTICLE_MANAGER_EVENT_UPDATE, iSlot );
		particleevent.m_iControlPoint = iControlPoint;
		particleevent.m_nEncodedHandled = nHandle;
		particleevent.m_iAttachType = iAttachType;
		V_strcpy( particleevent.m_szAttachmentName, szAttachmentName );

		GetParticleManager()->AddEventToQueue( particleevent );
	}

#endif 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void MsgFunc_ParticleManagerReleaseParticleIndex( bf_read &msg )
{
	int iSlot = msg.ReadShort();

	if ( GetParticleManager()->HasActiveParticleInSlot( iSlot ) )
	{
		GetParticleManager()->ReleaseParticleIndex( iSlot );
	}
	else if ( GetParticleManager()->HasPendingParticleCreationForSlot( iSlot ) )
	{
		CDOTA_QueuedParticleEvent particleevent( DOTA_PARTICLE_MANAGER_EVENT_RELEASE, iSlot );
		GetParticleManager()->AddEventToQueue( particleevent );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_QueuedParticleEvent::CDOTA_QueuedParticleEvent( int iEventType, int iSlot, long nEncodedHandled, int iAttachType, int iControlPoint, const char *pszParticleName /*= ""*/, const char *pszAttachmentName /*= "" */ )
{
	m_iEventType = iEventType;
	m_iSlot = iSlot;
	m_nEncodedHandled = nEncodedHandled;
	m_iControlPoint = iControlPoint;
	m_iAttachType = iAttachType;

	m_bExecuted = false;
	
	V_strcpy( m_szParticleName, pszParticleName );
	V_strcpy( m_szAttachmentName, pszAttachmentName );
}