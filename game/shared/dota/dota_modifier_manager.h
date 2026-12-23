//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef DOTA_MODIFIER_MANAGER_H
#define DOTA_MODIFIER_MANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "dota_shareddefs.h"
#include "dota_modifier_buff.h"


//-----------------------------------------------
//CDOTA_ModifierManager: Keeps tracks of all the buffs a unit has
//-----------------------------------------------
class CDOTA_ModifierManager
{
	DECLARE_EMBEDDED_NETWORKVAR();
public:
//	DECLARE_ENT_SCRIPTDESC();

	DECLARE_CLASS_NOBASE( CDOTA_ModifierManager );

	CDOTA_ModifierManager();
	~CDOTA_ModifierManager();

	// Add a new buff to the modifier
	CDOTA_Buff *AddNewModifier( CBaseEntity *pCaster, CBaseEntity *pAbility, const char *pszScriptName, KeyValues *pKV, int iForcedIndex = -1 );
	
	// Removes a modifier by name
	void	RemoveModifierByName( const char *pszScriptName );

	// Removes a modifier by its pointer
	void	RemoveModifier( CDOTA_Buff *pModifier );

	// Checks to see if a modifer is on or off or ignored
	bool	CheckState( modifierstate state );

	// Run all modifier's thinks
	void	Think( void );
	
	CDOTA_Buff *FindModifierByName( const char *pName );

	// Gets a value by adding all modifiers
	float	GetModifier_Percentage_Additive( modifierfunction Property, KeyValues *pKV = NULL );

	// Gets a value by the highest modifier value found
	float	GetModifier_Percentage_Highest( modifierfunction Property, KeyValues *pKV = NULL );

	// Gets a modifier constant value by adding all the values
	float	GetModifier_Constant_Additive( modifierfunction Property, KeyValues *pKV = NULL );

	// Gets a value by the highest modifier value found
	float	GetModifier_Constant_Highest( modifierfunction Property, KeyValues *pKV = NULL );

	// Return the first value found
	int		GetModifier_Constant_First( modifierfunction Property, KeyValues *pKV = NULL );
	
	void	RemoveAllModifiers( int targets = DOTA_BUFF_REMOVE_ALL, bool bNow = false );

	int		GetBuffCount( void ) { return m_bufflist.Count(); }
	CDOTA_Buff *GetBuffByIndex( int iIndex, bool bIncludeMarked = false );
	CDOTA_Buff *FindBuffByInternalIndex( int iIndex );

	void	SetParent( CBaseEntity *pParent ) { m_hParent = pParent; }
	EHANDLE GetParent( void ) { return m_hParent.Get(); }

	void	SendBuffsToClients( void );

	void Lock( void ){ m_bLocked = true; }
	void UnLock( void ){ m_bLocked = false; }
	bool IsLocked( void ){ return m_bLocked; }

#ifdef CLIENT_DLL
	void MessageModifierCreate( bf_read &msg );
	void MessageModifierRemoval( bf_read &msg );
	void MessageModifierRefresh( bf_read &msg );
#endif

private:

	CNetworkHandle( CBaseEntity, m_hParent );
	CUtlVector< CDOTA_Buff *> m_bufflist;
	int m_iBuffIndex;
	bool m_bLocked;
};

class CDOTA_ActiveModifiersList : public CAutoGameSystem
{
public:
	CDOTA_ActiveModifiersList()
	{
		m_modifiers.RemoveAll();
	}

	virtual void LevelInitPreEntity( void );

	void	AddModifierToList( CDOTA_ModifierManager *pModifier )
	{
		if ( m_modifiers.Find( pModifier ) == m_modifiers.InvalidIndex() )
		{
			m_modifiers.AddToTail( pModifier );
		}
	}

	void	RemoveModifierFromList( CDOTA_ModifierManager *pModifier )
	{
		m_modifiers.FindAndRemove( pModifier );
	}

	CDOTA_ModifierManager *GetActiveModifierByIndex( int iIndex );

	int GetActiveModifierCount( void ) { return m_modifiers.Count(); }

private:

	CUtlVector< CDOTA_ModifierManager *> m_modifiers;
};

extern CDOTA_ActiveModifiersList g_DOTAActiveModifiers;

void FireModifierEvent( modifierfunction Event, KeyValues *pKV );
void FireSingleModifierEvent( modifierfunction Event, KeyValues *pKV );

#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_DOTA_ModifierManager );
#else
EXTERN_SEND_TABLE( DT_DOTA_ModifierManager );
#endif


#endif //DOTA_MODIFIER_MANAGER_H