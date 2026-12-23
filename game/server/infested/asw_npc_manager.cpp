//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Alien Swarm NPC management class.
//
//=============================================================================

#include "cbase.h"
#include "asw_npc_manager.h"
#include "asw_alien.h"

//=============================================================================
//
// Implementation of the IASWNPCManager interface.
//
class CASWNPCManager : public IASWNPCManager
{
public:

	CASWNPCManager();
	~CASWNPCManager();

	virtual void AddNPC( CASW_Alien *pNPC );
	virtual void RemoveNPC( CASW_Alien *pNPC );

	virtual int			GetNPCCount( ) { return m_aNPCs.Count(); }
	virtual CASW_Alien	*GetNPC( int nIndex ) { return m_aNPCs[ nIndex ]; }

private:

	CUtlVector<CASW_Alien*>	m_aNPCs;				// List of all active npcs.
};

// Singleton.
static CASWNPCManager s_ASWNPCManager;
IASWNPCManager *ASWNPCMgr()
{
	return &s_ASWNPCManager;
}

//-----------------------------------------------------------------------------
// Purpose: Constructor.
//-----------------------------------------------------------------------------
CASWNPCManager::CASWNPCManager()
{
	m_aNPCs.Purge();
}


//-----------------------------------------------------------------------------
// Purpose: Destructor.
//-----------------------------------------------------------------------------
CASWNPCManager::~CASWNPCManager()
{
	m_aNPCs.Purge();
}


//-----------------------------------------------------------------------------
// Purpose: Create an NPC and add it to the global list.
// TODO: Performance!
//		- may want to try bucketing per NPC type
//		- may need to create a cache
//-----------------------------------------------------------------------------
void CASWNPCManager::AddNPC( CASW_Alien *pNPC )
{
	// Verify a valid NPC.
	Assert( pNPC );
	if ( !pNPC )
		return;

	// Verify the NPC doesn't exist in the list.
	Assert( m_aNPCs.Find( pNPC ) == -1 );

	// Add the npc to the list.
	m_aNPCs.AddToTail( pNPC );

	// Does a script file exist for this NPC class?
	char szScriptName[512];
	Q_snprintf( szScriptName, sizeof( szScriptName ), "npc/%s", pNPC->GetClassname() );
	HSCRIPT	hScript = VScriptServerCompileScript( szScriptName, true );
	if ( !hScript || hScript == INVALID_HSCRIPT )
		return;

	// A script file exists - setup the script load hierarchy.
	Q_snprintf( szScriptName, sizeof( szScriptName ), "npc/npc_base npc/%s", pNPC->GetClassname() );
	pNPC->m_iszVScripts = FindPooledString( szScriptName );
	if( pNPC->m_iszVScripts == NULL_STRING )
	{
		pNPC->m_iszVScripts = AllocPooledString( szScriptName );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Destroy and NPC and remove it from the global list.
//-----------------------------------------------------------------------------
void CASWNPCManager::RemoveNPC( CASW_Alien *pNPC )
{
	m_aNPCs.FindAndFastRemove( pNPC );
}


