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
#include "dota_particle_manager.h"

#ifdef CLIENT_DLL
#include "dota\c_dota_base_ability.h"
#include "c_dota_item.h"
#define CDOTA_BaseNPC_Hero C_DOTA_BaseNPC_Hero
#else
#include "dota_player.h"
#include "dota_utils.h"
#include "dota_npc_base.h"
#include "dt_utlvector_send.h"
#include "dota_fog_of_war.h"
#include "dota_base_ability.h"
#include "dota_item.h"
#endif

extern ConVar dota_modifier_debug;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_Buff::ModifierEvent( modifierfunction Event, KeyValues *pKV )
{
	if( m_Functions[Event] )
	{
		(this->*m_Functions[Event])(pKV);
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::Prepare( const char *pScriptName, CBaseEntity *pParent )
{
	m_hParent = pParent;
	m_name = AllocPooledString( pScriptName );

	m_iCachedPriority = -1;

	CDOTA_BaseNPC *pParentNPC = ToDOTABaseNPC( pParent );

	if ( pParentNPC )
	{
		m_pManager = pParentNPC->GetModifierManager();
	}

	if ( dota_modifier_debug.GetBool() )
	{
		Msg( "%c [%2.2f] Adding buff '%s' to '%s'.\n", IsServerDll() ? 'S' : 'C', gpGlobals->curtime, pScriptName, pParent->GetEntityName() );
	}

	m_bMarkedForDeletion = false;

	m_iCachedPriority = GetPriority();
	m_flCreationTime = gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::SaveInitialTable( KeyValues *pKV )
{
	m_pInitialValues = pKV->MakeCopy();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_Buff::~CDOTA_Buff()
{
	if ( m_pInitialValues )
	{
		if ( dota_modifier_debug.GetBool() )
		{
			Msg( "%c [%2.2f] Removing buff '%s' from %s.\n", IsServerDll() ? 'S' : 'C', gpGlobals->curtime, GetName(), GetParent()->GetEntityName() );
		}

		m_pInitialValues->deleteThis();
	}

	DestroyParticles();
}


//PROPERTIES
/*	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE], "GetModifierPreAttack_BonusDamage" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_PHYSICAL], "GetModifierProcAttack_BonusDamage_Physical" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_MAGICAL], "GetModifierProcAttack_BonusDamage_Magical" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_COMPOSITE], "GetModifierProcAttack_BonusDamage_Composite" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_PURE], "GetModifierProcAttack_BonusDamage_Pure" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_POST_ATTACK], "GetModifierPostAttack" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_INVISIBILITY_LEVEL], "GetModifierInvisibilityLevel" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MOVESPEED_BONUS_CONSTANT], "GetModifierMoveSpeedBonus_Constant" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MOVESPEED_BONUS_PERCENTAGE], "GetModifierMoveSpeedBonus_Percentage" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MOVESPEED_BONUS_UNIQUE], "GetModifierMoveSpeedBonus_Special_Boots" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MOVESPEED_ABSOLUTE], "GetModifierMoveSpeedBonus_Absolute" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_ATTACKSPEED_BONUS_CONSTANT], "GetModifierAttackSpeedBonus_Constant");
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_DAMAGEOUTGOING_PERCENTAGE], "GetModifierDamageOutgoing_Percentage" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_BASEDAMAGEOUTGOING_PERCENTAGE], "GetModifierBaseDamageOutgoing_Percentage" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_INCOMING_DAMAGE_PERCENTAGE], "GetModifierIncomingDamage_Percentage" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_INCOMING_SPELL_DAMAGE_PERCENTAGE], "GetModifierIncomingSpellDamage_Percentage" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_EVASION_CONSTANT], "GetModifierEvasion_Constant" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PHYSICAL_ARMOR_BONUS], "GetModifierPhysicalArmorBonus" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MAGICAL_ARMOR_BONUS], "GetModifierMagicalArmorBonus" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MANA_REGEN_CONSTANT], "GetModifierConstantManaRegen" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MANA_REGEN_PERCENTAGE], "GetModifierPercentageManaRegen" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MANA_REGEN_TOTAL_PERCENTAGE], "GetModifierTotalPercentageManaRegen" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_HEALTH_REGEN_CONSTANT], "GetModifierConstantHealthRegen" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_HEALTH_REGEN_PERCENTAGE], "GetModifierPercentageHealthRegen" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_HEALTH_BONUS], "GetModifierHealthBonus" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_MANA_BONUS], "GetModifierManaBonus" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_STATS_STRENGTH_BONUS], "GetModifierBonusStats_Strength" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_STATS_AGILITY_BONUS], "GetModifierBonusStats_Agility" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_STATS_INTELLECT_BONUS], "GetModifierBonusStats_Intellect" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_REINCARNATION], "GetModifierReincarnation" );		
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_RESPAWNTIME], "GetModifierConstantRespawnTime" );		
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_DEATHGOLDCOST], "GetModifierConstantDeathGoldCost" );		
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PREATTACK_CRITICALSTRIKE], "GetModifierPreAttack_CriticalStrike" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_PHYSICAL_CONSTANT_BLOCK], "GetModifierPhysical_ConstantBlock" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_ISDEBUFF], "IsDebuff" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_OVERRIDE_ANIMATION], "GetOverrideAnimation" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_SHOULDTARGET], "GetShouldTarget" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierProperties[MODIFIER_PROPERTY_IS_HIDDEN], "IsHidden" );


//FUNCTIONS
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_ONTHINK], "OnThink" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_ONTHINK_INTERNAL], "OnThinkInternal" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_ONDESTROY], "OnDestroy" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_ONDESTROY_INTERNAL], "OnDestroyInternal" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_ONCREATED], "OnCreated" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_CHECKLIFETIME], "CheckLifeTime" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_GETPRIORITY], "GetPriority" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_GETATTRIBUTES], "GetAttributes" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_DECLARE_NETWORKVARS], "DeclareBaseNetworkVars" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_GET_DIETIME], "GetDieTime" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_GET_DURATION], "GetDuration" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_GET_TEXTURE], "GetTexture" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierFunctions[MODIFIER_FUNCTION_GET_TOOLTIP], "GetTooltip" );		

//STATES
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_ROOTED], "IsRooted" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_NO_ATTACK], "IsUnableToAttack" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_NO_ATTACKED], "IsUnableToBeAttacked" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_SILENCED], "IsSilenced" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_NO_ORDERS], "IsUnableToReceiveOrders" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_STUNNED], "IsStunned" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_INVISIBLE], "IsInvisible" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_INVULNERABLE], "IsInvulnerable" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_MAGIC_IMMUNE], "IsMagicImmune" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierStates[MODIFIER_STATE_NO_UNIT_COLLISION], "CanMoveThroughUnits" );

//EVENTS
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ATTACK], "OnAttack" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_NEW_ENEMY], "OnNewEnemy" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ABILITY_EXECUTED], "OnAbilityExecuted" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ABILITY_END_CHANNEL], "OnAbilityEndChannel" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_PROCESS_UPGRADE], "OnProcessUpgrade" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_REFRESH], "OnRefresh" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_TAKEDAMAGE], "OnTakeDamage" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_STATE_CHANGED], "OnStateChanged" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ORB_EFFECT], "OnOrbEffect" );
DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ATTACKED], "OnAttacked" );*/

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_Buff::CheckState( modifierstate state )
{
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
}

void CDOTA_Buff::FinalDestroy( void )
{
	//what?
	if ( m_bMarkedForDeletion == false )
		return;

#ifdef GAME_DLL
	SendBuffRemovalToClients();
#endif
	
	GetManager()->RemoveModifier( this );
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
int CDOTA_Buff::GetPriority( void )
{
	return MODIFIER_PRIORITY_NORMAL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_Buff::GetAttributes( void )
{
	return MODIFIER_ATTRIBUTE_NONE;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_Buff::GetFunctionValue( int iFunction, ScriptVariant_t &returnvalue, KeyValues *pKV )
{
	if ( m_Functions[iFunction] == NULL )
		return false;

	returnvalue = (this->*m_Functions[iFunction])( pKV );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_Buff::GetDieTime( void )
{
	return m_flDieTime;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_Buff::GetDuration( void )
{
	return m_flDuration;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CDOTA_Buff::GetTexture( void )
{
	return "";
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CDOTA_Buff::GetTooltip( void )
{
	return GetName();
}

//-----------------------------------------------------------------------------
// Purpose: (SERVER ONLY) Packages the modifier's creation table
//-----------------------------------------------------------------------------
void CDOTA_Buff::PackageTable( KeyValues *pKV )
{
#ifdef GAME_DLL
	int iCount = 0;

	for ( KeyValues *pKeyValue = pKV->GetFirstSubKey(); pKeyValue != NULL; pKeyValue = pKeyValue->GetNextKey() )
	{
		iCount++;
	}

	WRITE_SHORT( iCount );

	for ( KeyValues *pKeyValue = pKV->GetFirstSubKey(); pKeyValue != NULL; pKeyValue = pKeyValue->GetNextKey() )
	{
		WRITE_STRING( pKeyValue->GetName() );
		WRITE_SHORT( pKeyValue->GetDataType() );

		switch ( pKeyValue->GetDataType() )
		{
		case KeyValues::TYPE_UINT64:
			{
				WRITE_LONG( pKeyValue->GetUint64() );
				break;
			}
		case KeyValues::TYPE_INT:
			{
				WRITE_SHORT( pKeyValue->GetInt() );
				break;
			}
		case KeyValues::TYPE_FLOAT:
			{
				WRITE_FLOAT( pKeyValue->GetFloat() );
				break;
			}
		case KeyValues::TYPE_STRING:
			{
				WRITE_STRING( pKeyValue->GetString() );
				break;
			}
		}
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: (SERVER ONLY) Sends a new modifier to all clients that can see the unit
//						  In case the unit is in the fog it is queued for later.
//-----------------------------------------------------------------------------
void CDOTA_Buff::SendBuffCreationToClients( void )
{
#ifdef GAME_DLL
	EntityMessageBegin( GetParent(), true );
		WRITE_BYTE( DOTA_BUFF_MESSAGE_CREATE );
		WRITE_STRING( STRING( m_name ) );
		WRITE_SHORT( GetIndex() );
		PackageTable( m_pInitialValues );
	MessageEnd();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: (SERVER ONLY) Removes a modifier on all clients that can see the unit
//						  In case the unit is in the fog it is queued for later.
//-----------------------------------------------------------------------------
void CDOTA_Buff::SendBuffRemovalToClients( void )
{
#ifdef GAME_DLL
	EntityMessageBegin( GetParent(), true );
		WRITE_BYTE( DOTA_BUFF_MESSAGE_REMOVAL );
		WRITE_SHORT( GetIndex() ); 
	MessageEnd();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: (SERVER ONLY) Sends a new modifier to all clients that can see the unit
//						  In case the unit is in the fog it is queued for later.
//-----------------------------------------------------------------------------
void CDOTA_Buff::SendBuffRefreshToClients( KeyValues *pKV )
{
#ifdef GAME_DLL
	EntityMessageBegin( GetParent(), true );
		WRITE_BYTE( DOTA_BUFF_MESSAGE_REFRESH );
		WRITE_SHORT( GetIndex() );
		PackageTable( pKV );
	MessageEnd();
#endif
}

CBaseEntity *GetEntityFromSerial( long nEncodedEHandle )
{
	int nEntity, nSerialNum;
	if( nEncodedEHandle == INVALID_NETWORKED_EHANDLE_VALUE )
		return NULL;

	nEntity = nEncodedEHandle & ((1 << MAX_EDICT_BITS) - 1);
	nSerialNum = nEncodedEHandle >> MAX_EDICT_BITS;

	EHANDLE hEntity( nEntity, nSerialNum );
	return hEntity.Get();
}
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::DoCreate( KeyValues *pKV )
{
	m_flCreationTime = pKV->GetFloat( "creationtime" );

	SetDuration( pKV->GetFloat( "duration", -1 ) );
	SetDieTime( gpGlobals->curtime + GetDuration() );

	//HACK HACK OH GOD
#ifdef CLIENT_DLL
	m_hCaster = GetEntityFromSerial( pKV->GetUint64( "caster", 0 ) );
	m_hAbility = GetEntityFromSerial( pKV->GetUint64( "ability", 0 ) );
#endif

	m_iDOTDamageValue = pKV->GetInt( "dot_damage", 1 );
	m_flDOTDamageInterval = pKV->GetFloat( "dot_interval", -1 );
	m_flNextDotTick = gpGlobals->curtime + m_flDOTDamageInterval;

	m_bIsAura = pKV->GetBool( "aura", false );

	m_szModifierAura = AllocPooledString( pKV->GetString( "aura_apply_modifier" ) );
	m_iAuraSearchPattern = pKV->GetInt( "aura_search_pattern" );
	m_iAuraRadius = pKV->GetInt( "aura_radius" );

#ifdef CLIENT_DLL
	if ( Q_strcmp( pKV->GetString( "effectname" ), "" ) != 0 )
	{
		int iIndex = GetParticleManager()->CreateParticle( pKV->GetString( "effectname" ), PATTACH_ABSORIGIN_FOLLOW, GetParent() );
		AddParticle( iIndex );
	}
#endif
	DeclareFunctions();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::SetDuration( float flDuration )
{
	m_flDuration = flDuration;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::SetDieTime( float flDieTime )
{
	m_flDieTime = flDieTime;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::OnThink( void )
{
	if ( IsServerDll() )
	{
		PerformDOT();
		CheckAura();
	}

	if ( m_flIntervalThink != -1 )
	{
		if ( m_flNextIntervalThink <= gpGlobals->curtime )
		{
			OnIntervalThink();
			m_flNextIntervalThink = gpGlobals->curtime + m_flIntervalThink;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::PerformDOT( void )
{
#ifdef GAME_DLL
	if ( m_flDOTDamageInterval != -1 && GetCaster() && m_flNextDotTick <= gpGlobals->curtime )
	{
		GetCaster()->ApplyDamageInflictor( GetParent(), m_iDOTDamageValue, DAMAGE_TYPE_MAGICAL, GetAbility() );
		m_flNextDotTick = gpGlobals->curtime + m_flDOTDamageInterval;
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::CheckAura( void )
{
#ifdef GAME_DLL

	if( IsAura() == false )
		return;

	CUtlVector< EHANDLE > entities;
	FindUnitsInRadius( GetParent()->GetTeamNumber(), GetParent()->WorldSpaceCenter(), GetAuraRadius(), &entities, GetAuraSearchPattern() );

	KeyValues *pKV = new KeyValues( "aura" );
	pKV->SetFloat( "duration", MODIFIER_AURA_THINK_BUFFER );
		
	for ( int i = 0; i < entities.Count(); i++ )
	{
		CDOTA_BaseNPC *pUnit = (CDOTA_BaseNPC *)entities[i].Get();

		if ( pUnit == NULL )
			continue;

		CDOTA_Buff *pBuff = pUnit->FindModifierByName( STRING( m_szModifierAura ) );

		if ( pBuff == NULL )
		{
			pUnit->AddNewModifier( GetCaster(), GetAbility(), STRING( m_szModifierAura ), pKV );
		}
		else
		{
			pBuff->SetDieTime( gpGlobals->curtime + pBuff->GetDuration() );
		}
	}

	pKV->deleteThis();

#endif
}	


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTABaseAbility *CDOTA_Buff::GetAbility( void )
{
	if ( m_hAbility == NULL )
		return NULL;

	return (CDOTABaseAbility *)m_hAbility.Get();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_BaseNPC *CDOTA_Buff::GetCaster( void )
{
	if ( m_hCaster == NULL )
		return NULL;

	return (CDOTA_BaseNPC *)m_hCaster.Get();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::OnCheckLifetime( void )
{
	if ( IsClientDll() )
		return;

	if ( GetDuration() == -1 )
		return;

	if ( GetDieTime() > 0 && GetDieTime() <= gpGlobals->curtime )
	{
		OnDurationExpired();

		//Done
		Destroy();
	}	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::StartIntervalThink( float flInterval )
{
	m_flIntervalThink = flInterval;
	m_flNextIntervalThink = gpGlobals->curtime + flInterval;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_Buff::CDOTA_Buff()
{
	m_pInitialValues = NULL;
	m_pAuraData = NULL;
	m_flIntervalThink = -1;

	V_memset( m_Functions, 0, sizeof( m_Functions ) );

	m_bLocked = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::DoRefresh( KeyValues *pKV )
{
	SetDuration( pKV->GetFloat( "duration", GetDuration() ) );
	SetDieTime( gpGlobals->curtime + GetDuration() );
}

CDOTA_BaseNPC *CDOTA_Buff::GetParent( void )
{
	return ( CDOTA_BaseNPC * )m_hParent.Get();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::DestroyParticles( void )
{
	for( int i = 0; i < m_iParticles.Count(); i++ )
	{
		GetParticleManager()->DestroyParticleEffect( m_iParticles[i].m_iIndex, m_iParticles[i].m_bDestroyImmediatly );
	}

	m_iParticles.RemoveAll();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Buff::AddParticle( int iIndex, bool bDestroyImmediatly )
{
	for( int i = 0; i < m_iParticles.Count(); i++ )
	{
		if ( m_iParticles[i].m_iIndex == iIndex )
			return;
	}

	m_iParticles.AddToTail( CDOTA_BuffParticle( iIndex, bDestroyImmediatly ) );
}

//-----------------------------------------------------------------------------
// Singleton accessor
//-----------------------------------------------------------------------------
CModifieractoryDictionary *ModifierFactoryDictionary()
{
	static CModifieractoryDictionary s_ModifierFactory;
	return &s_ModifierFactory;
}

CModifieractoryDictionary::CModifieractoryDictionary() : m_Factories( true, 0, 128 )
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CModifieractoryDictionary::InstallFactory( IModifierFactory *pFactory, const char *pClassName )
{
	AssertMsg1( FindFactory( pClassName ) == NULL, "Double installation of factory for %s", pClassName );
	m_Factories.Insert( pClassName, pFactory );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_Buff *CModifieractoryDictionary::Create( const char *pClassName )
{
	IModifierFactory *pFactory = FindFactory( pClassName );

	if ( !pFactory )
	{
		Warning("Attempted to create unknown modifier type %s!\n", pClassName );
		return NULL;
	}

	return pFactory->Create();
}

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
const char *CModifieractoryDictionary::GetCannonicalName( const char *pClassName )
{
	return m_Factories.GetElementName( m_Factories.Find( pClassName ) );
}

//-----------------------------------------------------------------------------
// Destroy a networkable
//-----------------------------------------------------------------------------
void CModifieractoryDictionary::Destroy( const char *pClassName, CDOTA_Buff *pBuff )
{
	IModifierFactory *pFactory = FindFactory( pClassName );
	if ( !pFactory )
	{
		Warning("Attempted to destroy unknown modifier type %s!\n", pClassName );
		return;
	}

	pFactory->Destroy( pBuff );
}

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
IModifierFactory *CModifieractoryDictionary::FindFactory( const char *pClassName )
{
	unsigned short nIndex = m_Factories.Find( pClassName );
	if ( nIndex == m_Factories.InvalidIndex() )
		return NULL;
	return m_Factories[nIndex];
}

CDOTA_Item *CDOTA_Buff_Item::GetItem( void )
{
	return dynamic_cast<CDOTA_Item *>( GetAbility() );
}