//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "dota_modifier_manager.h"
#include "dota_gamerules.h"
#include "dota_shareddefs.h"
#include "gamestringpool.h"
#include "utlsymbollarge.h"
#include "filesystem.h"

#ifdef CLIENT_DLL
#include "dt_utlvector_recv.h"
#include "c_dota_player.h"
#include "c_dota_npc_base.h"
#include "usermessages.h"
#else
#include "dota_player.h"
#include "dota_utils.h"
#include "dota_npc_base.h"
#include "dt_utlvector_send.h"
#include "dota_fog_of_war.h"
#endif

extern IScriptManager *scriptmanager;

ConVar dota_modifier_debug( "dota_modifier_debug", "0", FCVAR_CHEAT | FCVAR_REPLICATED );

void ScriptInstallPreSpawnHook( void );

#define MODIFIER_EVENT_NAME "modifier_event"

#ifdef CLIENT_DLL
BEGIN_NETWORK_TABLE_NOBASE( CDOTA_ModifierManager, DT_DOTA_ModifierManager )
	RecvPropEHandle( RECVINFO( m_hParent) ),
END_NETWORK_TABLE()

#else
BEGIN_NETWORK_TABLE_NOBASE( CDOTA_ModifierManager, DT_DOTA_ModifierManager )
	SendPropEHandle (SENDINFO( m_hParent )),
END_NETWORK_TABLE()

CDOTA_ActiveModifiersList g_DOTAActiveModifiers;

void CDOTA_ActiveModifiersList::LevelInitPreEntity( void )
{
	m_modifiers.RemoveAll();
}

CDOTA_ModifierManager *CDOTA_ActiveModifiersList::GetActiveModifierByIndex( int iIndex )
{
	return m_modifiers[iIndex];
}

//-----------------------------------------------------------------------------
// Purpose: Goes through all buffs and fires an notifies them of an event
//-----------------------------------------------------------------------------
void FireModifierEvent( modifierfunction Event, KeyValues *pKV )
{
	VPROF_BUDGET( "FireModifierEvent", "DOTA::MODIFIERS" );

	for ( int i = g_DOTAActiveModifiers.GetActiveModifierCount() - 1; i >= 0; i-- )
	{
		CDOTA_ModifierManager *pManager = g_DOTAActiveModifiers.GetActiveModifierByIndex( i );

		if ( pManager->GetBuffCount() > 0 )
		{
			// Build list of buffs (necessary in case any of the notifications remove a buff
			CUtlVector< CDOTA_Buff *> buffList;
			for ( int iBuff = 0; iBuff < pManager->GetBuffCount(); iBuff++ )
			{
				CDOTA_Buff *pBuff = pManager->GetBuffByIndex( iBuff );
				if ( pBuff )
				{
					buffList.AddToTail( pBuff );
				}
			}

			// Do the notifications
			for ( int i = 0; i < buffList.Count(); i++ )
			{
				buffList[ i ]->ModifierEvent( Event, pKV );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Goes through all buffs and notifies the first one with 
//-----------------------------------------------------------------------------
void FireSingleModifierEvent( modifierfunction Event, KeyValues *pKV )
{
	VPROF_BUDGET( "FireSingleModifierEvent", "DOTA::MODIFIERS" );

	for ( int i = g_DOTAActiveModifiers.GetActiveModifierCount() - 1; i >= 0; i-- )
	{
		CDOTA_ModifierManager *pManager = g_DOTAActiveModifiers.GetActiveModifierByIndex( i );

		if ( pManager->GetBuffCount() > 0 )
		{
			for ( int iBuff = 0; iBuff < pManager->GetBuffCount(); iBuff++ )
			{
				CDOTA_Buff *pBuff = pManager->GetBuffByIndex( iBuff );

				if ( pBuff && pBuff->ModifierEvent( Event, pKV ) )
				{
					return;
				}
			}
		}
	}
}

#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_ModifierManager::CDOTA_ModifierManager( void )
{
	m_iBuffIndex = 0;
	m_bLocked = false;
}

//-----------------------------------------------------------------------------
// Purpose:  
//-----------------------------------------------------------------------------
CDOTA_ModifierManager::~CDOTA_ModifierManager( void )
{
	//m_bufflist.RemoveAll();
	m_bufflist.PurgeAndDeleteElements();

#ifdef GAME_DLL
	g_DOTAActiveModifiers.RemoveModifierFromList( this );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Sorts buffs by priority
//-----------------------------------------------------------------------------
int BuffSortFunction( CDOTA_Buff* const *pBuff1, CDOTA_Buff* const *pBuff2 )
{
	return ( (*pBuff2)->GetPriority() - (*pBuff1)->GetPriority() );
}

long GetEntitySerial( CBaseEntity *pEntity )
{
	if ( pEntity == NULL )
		return 0;

	long iEncodedEHandle;

	EHANDLE hEnt = pEntity;

	int iSerialNum = hEnt.GetSerialNumber() & (1 << NUM_NETWORKED_EHANDLE_SERIAL_NUMBER_BITS) - 1;
	iEncodedEHandle = hEnt.GetEntryIndex() | (iSerialNum << MAX_EDICT_BITS);

	return iEncodedEHandle;
}

//-----------------------------------------------------------------------------
// Purpose: Adds a new modifier to the parent unit
//-----------------------------------------------------------------------------
CDOTA_Buff *CDOTA_ModifierManager::AddNewModifier( CBaseEntity *pCaster, CBaseEntity *pAbility, const char *pszScriptName, KeyValues *pKV, int iForcedIndex )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::AddNewModifier", "DOTA::MODIFIERS" );

	CDOTA_Buff *pBuff = FindModifierByName( pszScriptName );

	if ( pBuff && !(pBuff->GetAttributes() & MODIFIER_ATTRIBUTE_MULTIPLE ) )
	{
		if ( pBuff->GetAttributes() & MODIFIER_ATTRIBUTE_UPGRADABLE )
		{
			////STACK IT
			pBuff->OnUpgrade( pKV );
		}
		else
		{
			pBuff->DoRefresh( pKV );
			pBuff->SendBuffRefreshToClients( pKV );

			pBuff->OnRefresh( pKV );
		}

		return pBuff;
	}

	m_iBuffIndex++;

#ifdef GAME_DLL
	pKV->SetUint64( "caster", GetEntitySerial( pCaster ) );
	pKV->SetUint64( "ability", GetEntitySerial( pAbility ) );
#endif

	CDOTA_Buff *pNewBuff = ModifierFactoryDictionary()->Create( pszScriptName );

	if ( pNewBuff )
	{
		m_bufflist.AddToTail( pNewBuff );
	
		pKV->SetFloat( "creationtime", gpGlobals->curtime );

		pNewBuff->Prepare( pszScriptName, GetParent() );

		if ( iForcedIndex == -1 )
			pNewBuff->SetIndex( m_iBuffIndex );
		else
			pNewBuff->SetIndex( iForcedIndex );

#ifdef GAME_DLL
		pNewBuff->SetCaster( pCaster );
		pNewBuff->SetAbility( pAbility );
#endif

		// Notify the modifier of creation once it's been fully created
		pNewBuff->DoCreate( pKV ); 
		pNewBuff->SaveInitialTable( pKV );

		pNewBuff->OnCreated( pKV );

		CDOTA_BaseNPC *pParentUnit = ToDOTABaseNPC( GetParent() );

		if ( pParentUnit )
		{
			pParentUnit->GainedModifier( pNewBuff );
		}

#ifdef GAME_DLL
		pNewBuff->SendBuffCreationToClients();
#endif
	
		return pNewBuff;
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ModifierManager::RemoveModifier( CDOTA_Buff *pModifier )
{
	m_bufflist.FindAndRemove( pModifier );

	CDOTA_BaseNPC *pParentUnit = ToDOTABaseNPC( m_hParent );

	if ( pParentUnit )
	{
		pParentUnit->LostModifier( pModifier );
	}


	// Now that the buff has been removed, send destroy events and delete it
	pModifier->OnDestroy();

	delete pModifier;
}

//-----------------------------------------------------------------------------
// Purpose: Finds a modifier by name and removes it
//-----------------------------------------------------------------------------
void CDOTA_ModifierManager::RemoveModifierByName( const char *pszScriptName )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::RemoveModifierByName", "DOTA::MODIFIERS" );

	for ( int i = 0; i < GetBuffCount(); i++ )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pBuff )
		{
			if ( FStrEq( pBuff->GetName(), pszScriptName ) )
			{
				pBuff->Destroy();
				break;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Gets a value by adding all modifiers
//-----------------------------------------------------------------------------
float CDOTA_ModifierManager::GetModifier_Percentage_Additive( modifierfunction func, KeyValues *pKV )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::GetModifier_Percentage_Additive", "DOTA::MODIFIERS" );

	float flReturn = 1.0;

	for ( int i = 0; i < GetBuffCount(); i++ )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pBuff )
		{
			ScriptVariant_t returnvalue;

			if ( pBuff->GetFunctionValue( func, returnvalue, pKV ) )
			{
				flReturn += ( returnvalue.Get<float>() / 100.0f );
			}
		}
	}

	return flReturn;
}

//-----------------------------------------------------------------------------
// Purpose: Gets a value by returning the first one found from all modifiers
//-----------------------------------------------------------------------------
int	CDOTA_ModifierManager::GetModifier_Constant_First( modifierfunction func, KeyValues *pKV )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::GetModifier_Constant_First", "DOTA::MODIFIERS" );

	for ( int i = 0; i < GetBuffCount(); i++ )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pBuff )
		{
			ScriptVariant_t returnvalue;

			if ( pBuff->GetFunctionValue( func, returnvalue, pKV ) )
			{
				return returnvalue.Get<int>();
			}
		}
	}

	return -1;
}

//-----------------------------------------------------------------------------
// Purpose: Gets a value by the highest modifier value found
//-----------------------------------------------------------------------------
float CDOTA_ModifierManager::GetModifier_Percentage_Highest( modifierfunction func, KeyValues *pKV )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::GetModifier_Percentage_Highest", "DOTA::MODIFIERS" );

	float flReturn = 1.0;

	for ( int i = 0; i < GetBuffCount(); i++ )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pBuff )
		{
			ScriptVariant_t returnvalue;

			if ( pBuff->GetFunctionValue( func, returnvalue, pKV ) )
			{
				float flVal = ( returnvalue.Get<float>() );

				if ( flReturn < flVal )
				{
					flReturn = flVal;
				}
			}
		}
	}

	return flReturn;
}

//-----------------------------------------------------------------------------
// Purpose: Gets a modifier constant value by adding all the values
//-----------------------------------------------------------------------------
float CDOTA_ModifierManager::GetModifier_Constant_Highest( modifierfunction func, KeyValues *pKV )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::GetModifier_Constant_Highest", "DOTA::MODIFIERS" );

	float flReturn = 0.0;

	for ( int i = 0; i < GetBuffCount(); i++ )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pBuff )
		{
			ScriptVariant_t returnvalue;
			if ( pBuff->GetFunctionValue( func, returnvalue, pKV ) )
			{
				if ( flReturn < returnvalue.Get<float>() )
				{
					flReturn = returnvalue.Get<float>();
				}
			}
		}
	}

	return flReturn;
}

//-----------------------------------------------------------------------------
// Purpose: Gets a value by the highest modifier value found
//-----------------------------------------------------------------------------
float CDOTA_ModifierManager::GetModifier_Constant_Additive( modifierfunction func, KeyValues *pKV  )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::GetModifier_Constant_Additive", "DOTA::MODIFIERS" );

	float flReturn = 0.0;

	for ( int i = 0; i < GetBuffCount(); i++ )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pBuff )
		{
			ScriptVariant_t returnvalue;
			if ( pBuff->GetFunctionValue( func, returnvalue, pKV ) )
			{
				flReturn += returnvalue.Get<float>();
			}
		}
	}

	return flReturn;
}

//-----------------------------------------------------------------------------
// Purpose: Removes all modifiers from a unit
// This can also be made to only remove friendly buffs or enemy debuffs
//-----------------------------------------------------------------------------
void CDOTA_ModifierManager::RemoveAllModifiers( int targets, bool bNow )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::RemoveAllModifiers", "DOTA::MODIFIERS" );

	for ( int i = GetBuffCount() - 1; i >= 0; i-- )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );
		
		if ( pBuff )
		{	
			if ( targets != DOTA_BUFF_REMOVE_ALL )
			{
				if ( pBuff->IsDebuff() == true && targets == DOTA_BUFF_REMOVE_ALLY )
					continue;
				else if ( pBuff->IsDebuff() == false && targets == DOTA_BUFF_REMOVE_ENEMY )
					continue;
			}

			if ( pBuff->GetAttributes() & MODIFIER_ATTRIBUTE_PERMANENT )
				continue;

			pBuff->Destroy();					
		}			 
	}

	if ( bNow == true && IsLocked() == false )
	{
		int iBuffCount = GetBuffCount();

		for ( int i = iBuffCount - 1; i >= 0; i-- )
		{
			CDOTA_Buff *pBuff = GetBuffByIndex( i, true );

			if ( pBuff && pBuff->IsMarkedForDeletion() == true )
			{
				pBuff->FinalDestroy();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ModifierManager::Think( void )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::Think", "DOTA::MODIFIERS" );

	int iBuffCount = GetBuffCount();

	for ( int i = iBuffCount - 1; i >= 0; i-- )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pBuff )
		{
			//This buff is going away so don't bother
			if ( pBuff->IsMarkedForDeletion() == true )
				continue;

			//Lock the manager's modifiers
			//This means modifiers cannot be deleted during this time
			Lock();

			pBuff->OnThink();
			pBuff->OnCheckLifetime();

			UnLock();
		}
	}

	//Now go through all the buffs and delete ones marked for deletion
	for ( int i = iBuffCount - 1; i >= 0; i-- )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i, true );

		if ( pBuff && pBuff->IsMarkedForDeletion() == true )
		{
			pBuff->FinalDestroy();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Finds a modifier by name
//-----------------------------------------------------------------------------
CDOTA_Buff *CDOTA_ModifierManager::FindModifierByName( const char *pName )
{
	IModifierFactory *pFactory = ModifierFactoryDictionary()->FindFactory( pName );
	if ( pFactory == NULL )
	{
		Warning( "No factory for %s!\n", pName );
		return NULL;
	}

	if ( pFactory == NULL )
		return NULL;

	for ( int i = 0; i < GetBuffCount(); i++ )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pFactory->IsSameType( pBuff ) == true )
			return pBuff;
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_Buff *CDOTA_ModifierManager::FindBuffByInternalIndex( int iIndex )
{
	for ( int i = 0; i < GetBuffCount(); i++ )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pBuff && pBuff->GetIndex() == iIndex )
			return pBuff;
	}
	
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_ModifierManager::CheckState( modifierstate state )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::CheckState", "DOTA::MODIFIERS" );

	int iPriority = -999;
	bool bPriorityReturn = false;

	for ( int i = 0; i < GetBuffCount(); i++ )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pBuff )
		{
			int iBuffPriority = pBuff->GetPriority();

			if ( iBuffPriority > iPriority )
				iPriority = iBuffPriority;
			
			if ( iBuffPriority < iPriority )
				continue;
			
			//Found a state that matches.
			int iState = pBuff->CheckState( state );

			if ( iState == MODIFIER_STATE_VALUE_NO_ACTION )
				continue;

			if ( iState == MODIFIER_STATE_VALUE_ENABLED )
				bPriorityReturn = true;

			//TODO: come back to this.
			if ( iState == MODIFIER_STATE_VALUE_DISABLED )
				bPriorityReturn = false;
		}
	}

	return bPriorityReturn;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_ModifierManager::SendBuffsToClients( void )
{
	for ( int i = 0; i < GetBuffCount(); i++ )
	{
		CDOTA_Buff *pBuff = GetBuffByIndex( i );

		if ( pBuff )
		{
			pBuff->SendBuffCreationToClients();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Returns a buff by the index in the table. WARNING: THIS CAN RETURN NULL
//-----------------------------------------------------------------------------
CDOTA_Buff *CDOTA_ModifierManager::GetBuffByIndex( int iIndex, bool bIncludeMarked )
{
	if ( m_bufflist.IsValidIndex( iIndex ) == false )
		return NULL;

	CDOTA_Buff *pBuff = m_bufflist[iIndex];

	if ( pBuff && pBuff->IsMarkedForDeletion() == true && bIncludeMarked == false )
		return NULL;

	return pBuff;
}

///BUFFS



#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: (CLIENT ONLY) Reads the modifier's creation table
//-----------------------------------------------------------------------------
void ReadTable( bf_read &msg, KeyValues *pKV )
{
	int iVarCount = msg.ReadShort();

	for( int i = 0; i < iVarCount; i++ )
	{
		char szName[MAX_PATH];
		msg.ReadString( szName, sizeof( szName ) );
		int iType = msg.ReadShort();
		
		switch ( iType )
		{
			case KeyValues::TYPE_UINT64:
			{
				pKV->SetUint64( szName, msg.ReadLong() );
				break;
			}
		case KeyValues::TYPE_INT:
			{
				pKV->SetInt( szName, msg.ReadShort() );
				break;
			}
		case KeyValues::TYPE_FLOAT:
			{
				pKV->SetFloat( szName, msg.ReadFloat() );
				break;
			}
		case KeyValues::TYPE_STRING:
			{
				char szValue[MAX_PATH];
				msg.ReadString( szValue, sizeof( szValue ) );
				pKV->SetString( szName, szValue );
				break;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: (CLIENT ONLY) Receives notification about a new modifier and creates it
//-----------------------------------------------------------------------------
void CDOTA_ModifierManager::MessageModifierCreate( bf_read &msg )
{
	CDOTA_BaseNPC *pNPC = ToDOTABaseNPC( GetParent() );

	char szName[MAX_PATH];
	msg.ReadString( szName, sizeof( szName ) );

	int iBuffIndex = msg.ReadShort();
	
	KeyValues *pKV = new KeyValues( "modifier_create_client" );

	ReadTable( msg, pKV );

	//Msg( "iBuffID: %d\n", iBuffID );
	
	if ( pNPC )
	{
		pNPC->AddNewModifier( szName, pKV, iBuffIndex );
	}
	
	pKV->deleteThis();
}


//-----------------------------------------------------------------------------
// Purpose: (CLIENT ONLY) Receives notification about a modifier going away and removes it
//-----------------------------------------------------------------------------
void CDOTA_ModifierManager::MessageModifierRemoval( bf_read &msg )
{
	int iBuffIndex = msg.ReadShort();

	CDOTA_BaseNPC *pNPC = (CDOTA_BaseNPC *)GetParent().Get();
	
	if ( pNPC )
	{
		CDOTA_Buff *pBuff = pNPC->GetModifierManager()->FindBuffByInternalIndex( iBuffIndex );

		if ( pBuff )
		{
			pBuff->Destroy();
		}
	}
}


void CDOTA_ModifierManager::MessageModifierRefresh( bf_read &msg )
{
	int iBuffIndex = msg.ReadShort();

	CDOTA_BaseNPC *pNPC = (CDOTA_BaseNPC *)GetParent().Get();

	if ( pNPC )
	{
		CDOTA_Buff *pBuff = pNPC->GetModifierManager()->FindBuffByInternalIndex( iBuffIndex );

		if ( pBuff )
		{
			KeyValues *pKV = new KeyValues( "modifier_refresh" );

			ReadTable( msg, pKV );
			
			pBuff->DoRefresh( pKV );
			pBuff->OnRefresh( pKV );
			
			pKV->deleteThis();
		}
	}
}

#endif


#ifdef GAME_DLL
extern CBaseEntity *GetNextCommandEntity( CBasePlayer *pPlayer, const char *name, CBaseEntity *ent );

void Modifier_Create_Test( CBasePlayer* pPlayer, int iIndex, const char *pszModifierName, float flduration )
{
	if ( !pPlayer )
		return;

	CBaseEntity *pEntity = UTIL_EntityByIndex( iIndex );

	if ( pEntity == NULL )
	{
		pEntity = pPlayer->FindPickerEntity();
	}
	
	CDOTA_BaseNPC *pNPC = ToDOTABaseNPC( pEntity );

	if ( pNPC )
	{
//		HSCRIPT hTable = g_pScriptVM->CreateScope( "modifier_test" );

//		g_pScriptVM->SetValue( hTable, "duration", flduration );

		KeyValues *pKV = new KeyValues( "modifier_test" );
		pKV->SetFloat( "duration", flduration );

		pNPC->AddNewModifier( pNPC, pNPC, pszModifierName, pKV );

//		g_pScriptVM->ReleaseScope( hTable );

		pKV->deleteThis();
	}
}

void CC_Modifier_Create_Test( const CCommand& args )
{
	Modifier_Create_Test( UTIL_GetCommandClient(), atoi( args[1] ), args[2], atof( args[3] ) );
}

static ConCommand dota_modifier_test( "dota_modifier_test", CC_Modifier_Create_Test, "Creates a test modifier on unit: dota_modifier_test <entityindex> <modifiername> <duration>", FCVAR_CHEAT);

#endif
