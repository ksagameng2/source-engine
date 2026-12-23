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
#include "dota_player.h"
#include "dota_npc_utils.h"
#include "dota_npc_base.h"
#include "dt_utlvector_send.h"


ConVar dota_modifier_debug( "dota_modifier_debug", "0", FCVAR_CHEAT );

void ScriptInstallPreSpawnHook( void );

#define MODIFIER_EVENT_NAME "modifier_event"

BEGIN_ENT_SCRIPTDESC_ROOT( CDOTA_ModifierManager, "ModifierManager" )
END_SCRIPTDESC();


BEGIN_NETWORK_TABLE_NOBASE( CDOTA_ModifierManager, DT_DOTA_ModifierManager )
	/*SendPropUtlVector( 
				  SENDINFO_UTLVECTOR( m_bufflist ),
				  15, // max elements
				  SendPropDataTable( NULL, 0, &REFERENCE_SEND_TABLE( DT_DOTA_Buff ) )  )*/
END_NETWORK_TABLE()


CON_COMMAND_F( dota_modifier_reload, "Reloads all of this modifier's VScripts", FCVAR_DEVELOPMENTONLY | FCVAR_CHEAT )
{
	const char *pszTarget = "";
	if ( *args[1] )
	{
		pszTarget = args[1];
	}

	if ( !g_pScriptVM )
	{
		Msg( "Scripting disabled or no server running\n" );
		return;
	}

	CDOTABaseNPCCollector roster( FIND_ALL ,TEAM_ANY );
	TheNextBots().ForEachBot( roster );

	for ( int iNPC = 0; iNPC < roster.m_who.Count(); iNPC++ )
	{
		CDOTA_BaseNPC *pNpc = roster.m_who[ iNPC ];

		if ( pNpc && pNpc->GetModifierManager()->GetBuffCount() > 0 )
		{
			CDOTA_Buff *pBuff = pNpc->GetModifierManager()->FindModifierByName( pszTarget );

			if ( pBuff && pBuff->m_ScriptScope.IsInitialized() && pBuff->m_iszVScripts != NULL_STRING )
			{
				char szScriptsList[255];
				Q_strcpy( szScriptsList, STRING(pBuff->m_iszVScripts) );
				CUtlVector<char *>szScripts;
				V_SplitString( szScriptsList, " ", szScripts);

				pBuff->ReleaseScriptFunctions();
				pBuff->ValidateScriptScope();
				pBuff->ExecuteAllScripts();
				pBuff->PrepareScriptFunctions();
				
				Msg( "Reloaded %s succesfully!\n", pszTarget );
			}
		}
	}

	/*else
	{
		Msg( "Couldn't find an ability called: %s! - Format: heroname_abilityname (example: witchdoctor_paralyzing_cask\n", pszTarget );
	}*/
}

//-----------------------------------------------------------------------------
// Purpose: Goes through all buffs and fires an notifies them of an event
//-----------------------------------------------------------------------------
void FireModifierEvent( modifierevent Event, HSCRIPT hTable )
{
	VPROF_BUDGET( "FireModifierEvent", "DOTA::MODIFIERS" );

	CDOTABaseNPCCollector roster( FIND_ALL ,TEAM_ANY );
	TheNextBots().ForEachBot( roster );

	for ( int iNPC = 0; iNPC < roster.m_who.Count(); iNPC++ )
	{
		CDOTA_BaseNPC *pNpc = roster.m_who[ iNPC ];

		if ( pNpc && pNpc->GetModifierManager()->GetBuffCount() > 0 )
		{
			for ( int iBuff = 0; iBuff < pNpc->GetModifierManager()->GetBuffCount(); iBuff++ )
			{
				CDOTA_Buff *pBuff = pNpc->GetModifierManager()->GetBuffByIndex( iBuff );

				if ( pBuff )
				{
					pBuff->ModifierEvent( Event, hTable );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_ModifierManager::CDOTA_ModifierManager( void )
{
	Init();

	CreateScriptID( "modifiermanagerscope" );
	ValidateScriptScope();
}

//-----------------------------------------------------------------------------
// Purpose:  
//-----------------------------------------------------------------------------
CDOTA_ModifierManager::~CDOTA_ModifierManager( void )
{
	m_bufflist.PurgeAndDeleteElements();
}

//-----------------------------------------------------------------------------
// Purpose: Sorts buffs by priority
//-----------------------------------------------------------------------------
int BuffSortFunction( CDOTA_Buff* const *pBuff1, CDOTA_Buff* const *pBuff2 )
{
	return ( (*pBuff2)->GetPriority() - (*pBuff1)->GetPriority() );
}

//-----------------------------------------------------------------------------
// Purpose: Adds a new modifier to the parent unit
//-----------------------------------------------------------------------------
HSCRIPT CDOTA_ModifierManager::AddNewModifier( const char *pszScriptName, HSCRIPT hTable )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::AddNewModifier", "DOTA::MODIFIERS" );

	CDOTA_Buff *pBuff = FindModifierByName( pszScriptName );

	if ( pBuff && !(pBuff->GetAttributes() & MODIFIER_ATTRIBUTE_MULTIPLE ) )
	{
		if ( pBuff->GetAttributes() & MODIFIER_ATTRIBUTE_UPGRADABLE )
		{
			////STACK IT
			pBuff->ModifierEvent( MODIFIER_EVENT_ON_PROCESS_UPGRADE, hTable );
		}
		else
		{
			pBuff->ModifierEvent( MODIFIER_EVENT_ON_REFRESH, hTable );
		}

		return pBuff->GetScriptScope();
	}

	CDOTA_Buff *pNewBuff = new CDOTA_Buff( pszScriptName, hTable, GetParent() );

	if ( pNewBuff )
	{
		m_bufflist.AddToTail( pNewBuff );
		m_bufflist.Sort( BuffSortFunction );
		pNewBuff->CallFunction( MODIFIER_FUNCTION_ONCREATED, hTable );

		CDOTA_BaseNPC *pParentUnit = ToDOTABaseNPC( m_hParent );

		if ( pParentUnit )
		{
			pParentUnit->GainedModifier( pNewBuff );
		}

		return pNewBuff->GetScriptScope();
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
}

//-----------------------------------------------------------------------------
// Purpose: Finds a modifier by name and removes it
//-----------------------------------------------------------------------------
void CDOTA_ModifierManager::RemoveModifierByName( const char *pszScriptName )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::RemoveModifierByName", "DOTA::MODIFIERS" );

	for ( int i = 0; i < m_bufflist.Count(); i++ )
	{
		CDOTA_Buff *pBuff = m_bufflist[i];

		if ( pBuff && FStrEq( pBuff->GetName(), pszScriptName ) )
		{
			pBuff->Destroy();
			return;
		}
	}

	Warning( "Attempt to remove nonexistant modifier '%s'\n" );
}

//-----------------------------------------------------------------------------
// Purpose: Gets a value by adding all modifiers
//-----------------------------------------------------------------------------
float CDOTA_ModifierManager::GetModifier_Percentage_Additive( modifierproperty Property, HSCRIPT hScript )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::GetModifier_Percentage_Additive", "DOTA::MODIFIERS" );

	float flReturn = 1.0;

	for ( int i = 0; i < m_bufflist.Count(); i++ )
	{
		CDOTA_Buff *pBuff = m_bufflist[i];

		if ( pBuff )
		{
			ScriptVariant_t returnvalue;

			if ( pBuff->GetFunctionValue( Property , returnvalue, hScript ) )
			{
				flReturn += ( returnvalue.Get<float>() / 100.0f );
			}
		}
	}

	return flReturn;
}

//-----------------------------------------------------------------------------
// Purpose: Gets a value by the highest modifier value found
//-----------------------------------------------------------------------------
float CDOTA_ModifierManager::GetModifier_Percentage_Highest( modifierproperty Property, HSCRIPT hScript )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::GetModifier_Percentage_Highest", "DOTA::MODIFIERS" );

	float flReturn = 1.0;

	for ( int i = 0; i < m_bufflist.Count(); i++ )
	{
		CDOTA_Buff *pBuff = m_bufflist[i];

		if ( pBuff )
		{
			ScriptVariant_t returnvalue;

			if ( pBuff->GetFunctionValue( Property , returnvalue, hScript) )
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
float CDOTA_ModifierManager::GetModifier_Constant_Highest( modifierproperty Property, HSCRIPT hScript )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::GetModifier_Constant_Highest", "DOTA::MODIFIERS" );

	float flReturn = 0.0;

	for ( int i = 0; i < m_bufflist.Count(); i++ )
	{
		CDOTA_Buff *pBuff = m_bufflist[i];

		if ( pBuff )
		{
			ScriptVariant_t returnvalue;
			if ( pBuff->GetFunctionValue( Property, returnvalue, hScript ) )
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
float CDOTA_ModifierManager::GetModifier_Constant_Additive( modifierproperty Property, HSCRIPT hScript  )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::GetModifier_Constant_Additive", "DOTA::MODIFIERS" );

	float flReturn = 0.0;

	for ( int i = 0; i < m_bufflist.Count(); i++ )
	{
		CDOTA_Buff *pBuff = m_bufflist[i];

		if ( pBuff )
		{
			ScriptVariant_t returnvalue;
			if ( pBuff->GetFunctionValue( Property, returnvalue, hScript ) )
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
void CDOTA_ModifierManager::RemoveAllModifiers( int targets )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::RemoveAllModifiers", "DOTA::MODIFIERS" );

	for ( int i = 0; i < m_bufflist.Count(); i++ )
	{
		CDOTA_Buff *pBuff = m_bufflist[i];
		
		if ( pBuff )
		{	
			if ( targets != DOTA_BUFF_REMOVE_ALL )
			{
				ScriptVariant_t returnvalue;
				pBuff->GetFunctionValue( MODIFIER_PROPERTY_ISDEBUFF, returnvalue );

				if ( returnvalue.Get<bool>() == true && targets == DOTA_BUFF_REMOVE_ALLY )
					continue;
				else if ( returnvalue.Get<bool>() == false && targets == DOTA_BUFF_REMOVE_ENEMY )
					continue;
			}

			pBuff->SilentDestroy();					
		}			 
	}

	m_bufflist.RemoveAll();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void  CDOTA_ModifierManager::Think( void )
{
	VPROF_BUDGET( "CDOTA_ModifierManager::Think", "DOTA::MODIFIERS" );

	for ( int i = 0; i < m_bufflist.Count(); i++ )
	{
		CDOTA_Buff *pBuff = m_bufflist[i];

		if ( pBuff )
		{
			//This buff is going away so don't bother
			if ( pBuff->IsMarkedForDeletion() == true )
				continue;

			pBuff->CallFunction( MODIFIER_FUNCTION_ONTHINK );

			pBuff->CallFunction( MODIFIER_FUNCTION_CHECKLIFETIME );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Finds a modifier by name
//-----------------------------------------------------------------------------
CDOTA_Buff *CDOTA_ModifierManager::FindModifierByName( const char *pszModName )
{
	for ( int i = 0; i < m_bufflist.Count(); i++ )
	{
		CDOTA_Buff *pBuff = m_bufflist[i];

		if ( pBuff && FStrEq( pBuff->GetName(), pszModName ) )
			return pBuff;
	}

	return NULL;
}

HSCRIPT CDOTA_ModifierManager::FindModifierScopeByName( const char *pszModName )
{
	CDOTA_Buff *pBuff = FindModifierByName( pszModName );

	if ( pBuff )
	{
		return pBuff->GetScriptScope();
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

	for ( int i = 0; i < m_bufflist.Count(); i++ )
	{
		CDOTA_Buff *pBuff = m_bufflist[i];

		if ( pBuff )
		{
			int iBuffPriority = pBuff->GetPriority();

			if ( iBuffPriority > iPriority )
				iPriority = iBuffPriority;
			
			if ( iBuffPriority < iPriority )
				break;
			
			//Found a state that matches.
			int iState = pBuff->CheckState( state );

			if ( iState == MODIFIER_STATE_VALUE_NO_ACTION )
				continue;

			if ( iState == MODIFIER_STATE_VALUE_ENABLED )
				return true;

			//TODO: come back to this.
			if ( iState == MODIFIER_STATE_VALUE_DISABLED )
				return false;
		}
	}

	return false;
}

///BUFFS

BEGIN_ENT_SCRIPTDESC_ROOT( CDOTA_Buff, "Buffs" );
	DEFINE_SCRIPTFUNC( Destroy, "Destroy" )
	DEFINE_SCRIPTFUNC( GetParent, "GetParent" )
	DEFINE_SCRIPTFUNC( ValidateScriptScope, "ValidateScriptScope" )
END_SCRIPTDESC();

BEGIN_NETWORK_TABLE_NOBASE( CDOTA_Buff, DT_DOTA_Buff )
END_NETWORK_TABLE()


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_Buff::ValidateScriptScope( void )
{
	if ( BaseClass::ValidateScriptScope() == false )
		return false;

	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_STATE_VALUE_NO_ACTION );
	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_STATE_VALUE_DISABLED );
	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_STATE_VALUE_ENABLED );

	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_PRIORITY_LOW );
	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_PRIORTY_NORMAL );
	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_PRIORITY_HIGH );

	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_ATTRIBUTE_NONE );
	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_ATTRIBUTE_UPGRADABLE );
	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_ATTRIBUTE_PURGABLE );
	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_ATTRIBUTE_PERMANENT );
	VScriptAddEnumToScope( m_ScriptScope, MODIFIER_ATTRIBUTE_MULTIPLE );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::ModifierEvent( modifierevent Event, HSCRIPT hTable )
{
	if( m_ModifierEvents[Event] )
	{
		ScriptVariant_t test;
		m_ScriptScope.Call( m_ModifierEvents[Event], &test, hTable );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_Buff::CDOTA_Buff( const char *pScriptName, HSCRIPT hTable, CBaseEntity *pParent )
{
	Init();

	m_hParent = pParent;
	m_name = AllocPooledString( pScriptName );

	m_iCachedPriority = -1;

	CDOTA_BaseNPC *pParentNPC = ToDOTABaseNPC( pParent );

	if ( pParentNPC )
	{
		m_pManager = pParentNPC->GetModifierManager();
	}

	CreateScriptID( pScriptName );
	ValidateScriptScope();

	m_iszVScripts = AllocPooledString( pScriptName );

	ExecuteAllScripts();
	
	if ( dota_modifier_debug.GetBool() )
	{
		Msg( "Adding buff: %s\n", pScriptName );
	}

	m_bMarkedForDeletion = false;

	PrepareScriptFunctions();

	m_iCachedPriority = GetPriority();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_Buff::~CDOTA_Buff()
{
	if ( dota_modifier_debug.GetBool() )
	{
		Msg( "Removing buff: %s\n", GetName	() );
	}

	ReleaseScriptFunctions();

	m_ScriptScope.Term();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::ExecuteAllScripts( void )
{
	CUtlVector<char *>szScripts;
	V_SplitString( STRING( m_iszVScripts ), " ", szScripts);

	for( int i = 0 ; i < szScripts.Count() ; i++ )
	{
		ExecuteScriptFiles( szScripts[i] );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Links all avaliable modifier's script function
//-----------------------------------------------------------------------------
void CDOTA_Buff::PrepareScriptFunctions( void )
{
	//PROPERTIES
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE], "GetModifierPreAttack_BonusDamage" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_POST_ATTACK], "GetModifierPostAttack" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_INVISIBILITY_LEVEL], "GetModifierInvisibilityLevel" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MOVESPEED_BONUS_CONSTANT], "GetModifierMoveSpeedBonus_Constant" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MOVESPEED_BONUS_PERCENTAGE], "GetModifierMoveSpeedBonus_Percentage" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MOVESPEED_BONUS_UNIQUE], "GetModifierMoveSpeedBonus_Special_Boots" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_ATTACKSPEED_BONUS_CONSTANT], "GetModifierAttackSpeedBonus_Constant");
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_DAMAGEOUTGOING_PERCENTAGE], "GetModifierDamageOutgoing_Percentage" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_DAMAGEINCOMING_PERCENTAGE], "GetModifierDamageIncoming_Percentage" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_EVASION_PERCENTAGE], "GetModifierEvasion_Percentage" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PHYSICAL_ARMOR_BONUS], "GetModifierPhysicalArmorBonus" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MAGICAL_ARMOR_BONUS], "GetModifierMagicalArmorBonus" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MANA_REGEN_CONSTANT], "GetModifierConstantManaRegen" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MANA_REGEN_PERCENTAGE], "GetModifierPercentageManaRegen" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_HEALTH_REGEN_CONSTANT], "GetModifierConstantHealthRegen" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_HEALTH_BONUS], "GetModifierHealthBonus" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MANA_BONUS], "GetModifierManaBonus" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_STATS_STRENGTH_BONUS], "GetModifierBonusStats_Strength" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_STATS_AGILITY_BONUS], "GetModifierBonusStats_Agility" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_STATS_INTELLECT_BONUS], "GetModifierBonusStats_Intellect" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_REINCARNATION], "GetModifierReincarnation" );		   
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PREATTACK_CRITICALSTRIKE], "GetModifierPreAttack_CriticalStrike" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PHYSICAL_CONSTANT_BLOCK], "GetModifierPhysical_ConstantBlock" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_ISDEBUFF], "IsDebuff" );
		   	
	//FUNCTIONS
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_ONTHINK], "OnThink" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_ONDESTROY], "OnDestroy" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_ONCREATED], "OnCreated" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_CHECKLIFETIME], "CheckLifeTime" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_GETPRIORITY], "GetPriority" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_GETATTRIBUTES], "GetAttributes" );
	
	//STATES
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_ROOTED], "IsRooted" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_NO_ATTACK], "IsUnableToAttack" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_SILENCED], "IsSilenced" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_NO_ORDERS], "IsUnableToReceiveOrders" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_STUNNED], "IsStunned" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_INVISIBLE], "IsInvisible" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_INVULNERABLE], "IsInvulnerable" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_MAGIC_IMMUNE], "IsMagicImmune" );

	//EVENTS
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ATTACK], "OnAttack" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_NEW_ENEMY], "OnNewEnemy" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ABILITY_EXECUTED], "OnAbilityExecuted" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ABILITY_END_CHANNEL], "OnAbilityEndChannel" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_PROCESS_UPGRADE], "OnProcessUpgrade" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_REFRESH], "OnRefresh" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_TAKEDAMAGE], "OnTakeDamage" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::ReleaseScriptFunctions( void )
{
	for ( int i = 0; i < MODIFIER_PROPERTY_LAST; i++ )
	{
		if( m_ModifierProperties[i] )
		{
			m_ScriptScope.ReleaseFunction( m_ModifierProperties[i] );
			m_ModifierProperties[i] = NULL;
		}
	}

	for ( int i = 0; i < MODIFIER_FUNCTION_LAST; i++ )
	{
		if( m_ModifierFunctions[i] )
		{
			m_ScriptScope.ReleaseFunction( m_ModifierFunctions[i] );
			m_ModifierFunctions[i] = NULL;
		}
	}

	for ( int i = 0; i < MODIFIER_EVENT_LAST; i++ )
	{
		if( m_ModifierEvents[i] )
		{
			m_ScriptScope.ReleaseFunction( m_ModifierEvents[i] );
			m_ModifierEvents[i] = NULL;
		}
	}

	for ( int i = 0; i < MODIFIER_STATE_LAST; i++ )
	{
		if( m_ModifierStates[i] )
		{
			m_ScriptScope.ReleaseFunction( m_ModifierStates[i] );
			m_ModifierStates[i] = NULL;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::ExecuteScriptFiles( const char *pScriptName )
{
	HSCRIPT	hScript = VScriptServerCompileScript( pScriptName, true );

	if ( hScript && hScript != INVALID_HSCRIPT )
	{
		if ( m_ScriptScope == INVALID_HSCRIPT )
			return;

		g_pScriptVM->Run( hScript, m_ScriptScope, true );
		g_pScriptVM->ReleaseScript( hScript );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::CallFunction( modifierfunction Function, HSCRIPT hScript )
{
	if( m_ModifierFunctions[Function] )
	{
		ScriptVariant_t test;

		if ( hScript == INVALID_HSCRIPT )
		{
			m_ScriptScope.Call( m_ModifierFunctions[Function], &test );
		}
		else
		{
			m_ScriptScope.Call( m_ModifierFunctions[Function], &test, hScript );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_Buff::CheckState( modifierstate state )
{
	if( m_ModifierStates[state] )
	{
		ScriptVariant_t test;
		m_ScriptScope.Call( m_ModifierStates[state], &test );

		return test.Get<int>();
	}

	return MODIFIER_STATE_VALUE_NO_ACTION;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::Destroy( void )
{
	if ( m_bMarkedForDeletion == true )
		return;

	m_bMarkedForDeletion = true;

	CallFunction( MODIFIER_FUNCTION_ONDESTROY );
	GetManager()->RemoveModifier( this );

	delete this;
}

//-----------------------------------------------------------------------------
// Purpose: Same as above except its not removed from the modifier manager (someone else might be doing so)
//-----------------------------------------------------------------------------
void CDOTA_Buff::SilentDestroy( void )
{
	if ( m_bMarkedForDeletion == true )
		return;

	m_bMarkedForDeletion = true;

	CallFunction( MODIFIER_FUNCTION_ONDESTROY );
	delete this;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_ModifierManager *CDOTA_Buff::GetManager( void )
{
	return m_pManager;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
HSCRIPT CDOTA_Buff::GetParent( void )
{
	return ToHScript( m_hParent );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_Buff::GetPriority( void )
{
	if ( m_iCachedPriority != -1 )
		return	m_iCachedPriority;

	if( m_ModifierFunctions[MODIFIER_FUNCTION_GETPRIORITY] )
	{
		ScriptVariant_t test;
		m_ScriptScope.Call( m_ModifierFunctions[MODIFIER_FUNCTION_GETPRIORITY], &test );

		return test.Get<int>();
	}

	return MODIFIER_PRIORTY_NORMAL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_Buff::GetAttributes( void )
{
	if( m_ModifierFunctions[MODIFIER_FUNCTION_GETATTRIBUTES] )
	{
		ScriptVariant_t test;
		m_ScriptScope.Call( m_ModifierFunctions[MODIFIER_FUNCTION_GETATTRIBUTES], &test );

		return test.Get<int>();
	}

	return MODIFIER_ATTRIBUTE_NONE;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_Buff::GetFunctionValue( modifierproperty Property, ScriptVariant_t &returnvalue, HSCRIPT hScript )
{
	if( m_ModifierProperties[Property] )
	{
		if ( hScript != INVALID_HSCRIPT )
		{
			m_ScriptScope.Call( m_ModifierProperties[Property], &returnvalue, hScript );
		}
		else
		{
			m_ScriptScope.Call( m_ModifierProperties[Property], &returnvalue );
		}

		return true;
	}

	return false;
}


BEGIN_ENT_SCRIPTDESC_ROOT( CDOTA_ScriptBase, "CDOTA_ScriptBase" );
END_SCRIPTDESC();

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

CDOTA_ScriptBase::CDOTA_ScriptBase()
{
	
}

CDOTA_ScriptBase::~CDOTA_ScriptBase()
{
	m_ScriptScope.Term();
}

HSCRIPT CDOTA_ScriptBase::GetScriptInstance( void )
{
	if ( !m_hScriptInstance )
	{
		m_hScriptInstance = g_pScriptVM->RegisterInstance( GetScriptDesc(), this );
		g_pScriptVM->SetInstanceUniqeId( m_hScriptInstance, STRING(m_iszScriptId) );
	}
	return m_hScriptInstance;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDOTA_ScriptBase::Init( void )
{
	m_iszVScripts = NULL_STRING;
	m_hScriptInstance = NULL;
	m_iszScriptId = NULL_STRING;
}

HSCRIPT CDOTA_ScriptBase::GetScriptScope()
{
	return m_ScriptScope;
}

bool CDOTA_ScriptBase::ValidateScriptScope( void )
{
	if ( !m_ScriptScope.IsInitialized() )
	{
		if( scriptmanager == NULL )
		{
			ExecuteOnce( DevMsg( "Cannot execute script because scripting is disabled (-scripting)\n" ) );
			return false;
		}

		if( g_pScriptVM == NULL )
		{
			ExecuteOnce( DevMsg(" Cannot execute script because there is no available VM\n" ) );
			return false;
		}

		// Force instance creation
		GetScriptInstance();

		bool bResult = m_ScriptScope.Init( STRING(m_iszScriptId) );

		if( !bResult )
		{
			DevMsg("%s couldn't create ScriptScope!\n", STRING( m_iszScriptId )  );
			return false;
		}
	}

	g_pScriptVM->SetValue( m_ScriptScope, "self", GetScriptInstance() );

	return true;
}

void CDOTA_ScriptBase::CreateScriptID( const char *pScriptName )
{
	char *szName = (char *)stackalloc( 1024 );
	g_pScriptVM->GenerateUniqueKey( pScriptName, szName, 1024 );
	m_iszScriptId = AllocPooledString( szName );
}