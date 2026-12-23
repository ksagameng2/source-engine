#ifndef _INCLUDED_ASW_BUFF_MANAGER_H
#define _INCLUDED_ASW_BUFF_MANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_buff.h"

#ifdef CLIENT_DLL
#define CASW_Buff_Manager C_ASW_Buff_Manager
#else
#endif

class CASW_Buff_Manager;

#define MAX_BUFFS_PER_ENTITY 5

// To create a Buffable NPC:
/// 1) Implement IBuffable and IHasAttributes.
//  2) Include a CASW_Buff_Manager as the NPC's AttributeManager.
//  3) Call InitializeAttributes on the CASW_Buff_Manager in Spawn on the server or DATA_UPDATE_CREATED on the client.
//  4) Call Update on the CASW_Buff_Manager regularly to update buffs.
//  5) Call the buffmanager when important events occur (see events section below)

class IBuffable
{
public:
	virtual CASW_Buff_Manager* BuffManager() = 0;

	virtual void OnBuffAdded( CASW_Buff *pBuff ) = 0;
	virtual void OnBuffRemoved( CASW_Buff *pBuff ) = 0;
	virtual bool CanAddBuff( int nBuffID ) = 0;

#ifdef CLIENT_DLL
	virtual void RebuildProviderList() = 0;
#endif
};

//-----------------------------------------------------------------------------
// Purpose: This is an attribute manager that also knows how to contain buffs
//-----------------------------------------------------------------------------
class CASW_Buff_Manager : public CAttributeManager
{
public:
	DECLARE_DATADESC();
	DECLARE_CLASS( CASW_Buff_Manager, CAttributeManager );

	CASW_Buff_Manager();

	virtual void InitializeAttributes( CBaseEntity *pEntity );

#ifdef GAME_DLL

	void SendBuffToClients( int iBuffID, float flDuration, CASW_Buff *pBuff );

	// events
	virtual void OnOuterTakeDamage( const CTakeDamageInfo& info );
	virtual void OnOuterEvent_Killed( const CTakeDamageInfo& info );
	virtual void OnOuterAddThreat( CBaseEntity *pThreatSource, float *pThreat );
#else

	void			ReceiveBuff( bf_read &msg );
	virtual void	RebuildProviderList();

#endif
	CASW_Buff* AddBuff( const char *szBuffName, float flDuration, CBaseEntity *pSource, CASW_Skill_Details *pSkill = NULL, int iSkillPoints = 0 );
	CASW_Buff* AddBuff( int iBuffID, float flDuration, CBaseEntity *pSource, CASW_Skill_Details *pSkill = NULL, int iSkillPoints = 0 );
	void RemoveBuff( CASW_Buff *pBuff );
	void RemoveBuff( const char *szBuffName );
	void RemoveAllBuffs();

	// searches active buffs for the named buff
	CASW_Buff *GetActiveBuff( const char *szBuffName );

	int GetNumBuffs() { return m_pBuffs.Count(); }
	CASW_Buff *GetBuff( int i );

	void Update( float flFrameTime );	

	//--------------------------------------------------------
	// Attribute hook. Use the CALL_ATTRIB_HOOK macros in attribute_manager.h
	virtual float	ApplyAttributeFloat( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, string_t iszAttribHook = NULL_STRING, CUtlVector<CBaseEntity*> *pItemList = NULL );

	IBuffable* GetBuffableOuter();
/*
#ifdef GAME_DLL
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_bDirtyProviders );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_hOuter );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_ProviderType );
#endif
	*/

private:
	CUtlVector< CASW_Buff* > m_pBuffs;
};
/*
#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_ASW_Buff_Manager );
#else
EXTERN_SEND_TABLE( DT_ASW_Buff_Manager );
#endif
*/

#endif // _INCLUDED_ASW_BUFF_MANAGER_H