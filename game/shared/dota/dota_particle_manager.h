//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef DOTA_PARTICLE_MANAGER_H
#define DOTA_PARTICLE_MANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "particle_parse.h"

#define DOTA_PARTICLE_MANAGER_MAX_ELEMENTS 1024

#define DOTA_PARTICLE_MANAGER_SERVER_FIRST_ELEMENT 0
#define DOTA_PARTICLE_MANAGER_LAST_SERVER_ELEMENT ((DOTA_PARTICLE_MANAGER_MAX_ELEMENTS >> 1)-1)

#define DOTA_PARTICLE_MANAGER_CLIENT_FIRST_ELEMENT (DOTA_PARTICLE_MANAGER_LAST_SERVER_ELEMENT+1)
#define DOTA_PARTICLE_MANAGER_LAST_CLIENT_ELEMENT DOTA_PARTICLE_MANAGER_MAX_ELEMENTS



class CDOTA_ParticleElement
{
public:

#ifdef CLIENT_DLL
//	CNewParticleEffect *m_pEffect;
//	CUtlReference<CNewParticleEffect> m_hEffect;
	CNewParticleEffect *m_hEffect;
	bool m_bDestroyImmediatly;
#endif

	int m_iIndex;
};

enum
{
	DOTA_PARTICLE_MANAGER_EVENT_CREATE = 0,
	DOTA_PARTICLE_MANAGER_EVENT_UPDATE,
	DOTA_PARTICLE_MANAGER_EVENT_RELEASE,
};

//-----------------------------------------------
//CDOTA_QueuedParticleEvent
//-----------------------------------------------
class CDOTA_QueuedParticleEvent
{
public:

	CDOTA_QueuedParticleEvent( int iEventType, int m_iSlot,	long m_nEncodedHandled = 0, int m_iAttachType = 0, int m_iControlPoint = 0, const char *pszParticleName = "", const char *pszAttachmentName = "" );

	long m_nEncodedHandled;
	int m_iSlot;
	int m_iControlPoint;
	int m_iAttachType;
	char m_szAttachmentName[MAX_PATH];
	char m_szParticleName[MAX_PATH];
	int m_iEventType;
	Vector m_vVector;

	bool m_bExecuted;
};

//-----------------------------------------------
//CDOTA_ParticleManager
//-----------------------------------------------
class CDOTA_ParticleManager
{
public:

	DECLARE_CLASS_NOBASE( CDOTA_ParticleManager );

	CDOTA_ParticleManager();

	~CDOTA_ParticleManager();

	int CreateParticle( const char *pParticleName, int iAttachType, CBaseEntity *pEntity );
	void SetParticleControl( int iSlot, int iPoint, Vector vecPosition );
	void SetParticleControlEnt( int iSlot, int iPoint, CBaseEntity *pEnt, int iAttachType, const char *pAttachmentName );
	void ReleaseParticleIndex( int iSlot );
	void DestroyParticleEffect( int iSlot, bool bDestroyImmediatly );

	void RemoveAllParticles( void );

	int GetFirstElement( void );
	int GetLastElement( void );

	bool HasActiveParticleInSlot( int iSlot ) { return m_pParticles[iSlot] != NULL; }
	bool HasPendingParticleCreationForSlot( int iSlot );

	//DONT CALL THIS ONE DIRECTLY!
	void CreateParticleEffectInternal( int iSlot, const char *pParticleName, int iAttachType, CBaseEntity *pEnt );
	
	void AddEventToQueue( CDOTA_QueuedParticleEvent &particleevent );
	void RemoveAllEventsForSlot( int iSlot );
	void ExecutePendingEventsForHandle( CBaseEntity *pEntity );

private:
	CDOTA_ParticleElement *m_pParticles[DOTA_PARTICLE_MANAGER_MAX_ELEMENTS];
	CUtlVector< CDOTA_QueuedParticleEvent > m_eventqueue;

	int FindEmptyParticleSlot( void );
};

class CDOTA_ParticleManagerSystem : public CAutoGameSystem
{
public:
	virtual void LevelInitPreEntity( void )
	{
		m_pDOTAParticleManager = new CDOTA_ParticleManager;
	}

	virtual void LevelShutdownPostEntity( void )
	{
		delete m_pDOTAParticleManager;
		m_pDOTAParticleManager = NULL;
	}

	CDOTA_ParticleManager *m_pDOTAParticleManager;
};

extern CDOTA_ParticleManagerSystem g_DOTAParticleManagerSystem;

CDOTA_ParticleManager *GetParticleManager( void );

void MsgFunc_ParticleManagerCreate( bf_read &msg );
void MsgFunc_ParticleManagerUpdate( bf_read &msg );
void MsgFunc_ParticleManagerUpdateEnt( bf_read &msg );
void MsgFunc_ParticleManagerDestroy( bf_read &msg );
void MsgFunc_ParticleManagerReleaseParticleIndex( bf_read &msg );


#endif	// DOTA_PARTICLE_MANAGER_H
