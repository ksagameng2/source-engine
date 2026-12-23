//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "dota_base_ability.h"
#include "dota_gamerules.h"
#include "dota_shareddefs.h"
#include "dota_player.h"
#include "dota_utils.h"
#include "dota_modifier_manager.h"
#include "dota_fog_of_war.h"

void ScriptInstallPreSpawnHook( void );

ConVar dota_ability_debug( "dota_ability_debug", "0", FCVAR_CHEAT  );

#define ABILITY_STRING_FORMAT "abilities/ability_%s"

CDOTABaseAbility *DOTA_CreateAbility( const char *pScriptName, CBaseEntity *pOwner )
{
	CDOTABaseAbility *pAbility = static_cast< CDOTABaseAbility * >( CreateEntityByName( pScriptName) );

	if ( pAbility )
	{
		pAbility->SetParent( pOwner );
		pAbility->SetLocalOrigin( vec3_origin );
		pAbility->SetLocalAngles( vec3_angle );
		pAbility->SetOwnerEntity( pOwner );
		pAbility->ChangeTeam( pOwner->GetTeamNumber() );
		pAbility->SetName( AllocPooledString( pScriptName ) );
		DispatchSpawn( pAbility );

		return pAbility;
	}

	return NULL;
}

////////////////////////
//BASE ABILITY
///////////////////////
CDOTABaseAbility::CDOTABaseAbility( void )
{
	m_iAbilityType = ABILITY_TYPE_BASIC;
}

CDOTABaseAbility::~CDOTABaseAbility()
{
}

/*BEGIN_ENT_SCRIPTDESC( CDOTABaseAbility, CBaseEntity, "Root class of all dota abilities" )
	DEFINE_SCRIPTFUNC( GetCursorTarget, "" )
	DEFINE_SCRIPTFUNC( GetCursorPosition, "" )
	DEFINE_SCRIPTFUNC( GetCaster, "" )
	DEFINE_SCRIPTFUNC( GetPlayer, "" )
	DEFINE_SCRIPTFUNC( GetLevel, "" )
	DEFINE_SCRIPTFUNC( SetLevel, "" )
	DEFINE_SCRIPTFUNC( GetCastRange, "" )
	DEFINE_SCRIPTFUNC_NAMED( GetAbilityDamage, "GetDamage", "" )
	DEFINE_SCRIPTFUNC( GetChargeFactor, "" )
	DEFINE_SCRIPTFUNC( StartCooldown, "" )
	DEFINE_SCRIPTFUNC( PayManaCost, "" )
	DEFINE_SCRIPTFUNC( IsItem, "" )
	DEFINE_SCRIPTFUNC( IsCooldownReady, "" )
	DEFINE_SCRIPTFUNC( IsOwnersManaEnough, "" )
	DEFINE_SCRIPTFUNC( GetToggleState, "" )
	DEFINE_SCRIPTFUNC( CreateVisibilityNode, "" )
	DEFINE_SCRIPTFUNC( GetLevelSpecialValueFor, "" )
	DEFINE_SCRIPTFUNC( GetSpecialValueFor, "" )
	DEFINE_SCRIPTFUNC( GetChannelTime, "" )
	DEFINE_SCRIPTFUNC( GetDuration, "" )
END_SCRIPTDESC();*/

BEGIN_DATADESC( CDOTABaseAbility )
	// General.
	DEFINE_KEYFIELD_NOT_SAVED( m_iszAbilityName, FIELD_STRING, "AbilityName" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iAbilityType, FIELD_INTEGER, "AbilityType" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iAbilityBehavior, FIELD_INTEGER, "AbilityBehavior" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iUnitTargetType, FIELD_INTEGER, "AbilityUnitTargetType" ),
	// Casting.
	DEFINE_KEYFIELD_NOT_SAVED( m_iszCastRange, FIELD_STRING, "AbilityCastRange" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszCastPoint, FIELD_STRING, "AbilityCastPoint" ),	
	DEFINE_KEYFIELD_NOT_SAVED( m_iszCastTime, FIELD_STRING, "AbilityCastTime" ),	
	DEFINE_KEYFIELD_NOT_SAVED( m_nCastBehavior, FIELD_INTEGER, "AbilityCastBehavior" ),	
	// Time.
	DEFINE_KEYFIELD_NOT_SAVED( m_iszChargeTime, FIELD_STRING, "AbilityChargeTime" ),	
	DEFINE_KEYFIELD_NOT_SAVED( m_iszChannelTime, FIELD_STRING, "AbilityChannelTime" ),	
	DEFINE_KEYFIELD_NOT_SAVED( m_iszCooldown, FIELD_STRING, "AbilityCooldown" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iszDuration, FIELD_STRING, "AbilityDuration" ),
	// Damage.
	DEFINE_KEYFIELD_NOT_SAVED( m_iszDamage, FIELD_STRING, "AbilityDamage" ),
	// Cost.
	DEFINE_KEYFIELD_NOT_SAVED( m_iszManaCost, FIELD_STRING, "AbilityManaCost" ),	
	//...
	DEFINE_KEYFIELD( m_iszSharedCooldownName,   FIELD_STRING,   "AbilitySharedCooldown" ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CDOTABaseAbility, DT_DOTABaseAbility )
	SendPropInt( SENDINFO( m_iLevel ), 5, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iAbilityBehavior ), -1, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iUnitTargetType ), -1, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iManaCost ), -1, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iCooldownLength ), -1, SPROP_UNSIGNED ),
	SendPropTime( SENDINFO( m_flCooldown ) ),
	SendPropStringT( SENDINFO( m_iszAbilityName ) ),
	SendPropStringT( SENDINFO( m_iszSharedCooldownName ) ),
	SendPropInt( SENDINFO( m_iMaxLevel ), 5, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iAbilityType ), 4, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iCastRange ), -1, SPROP_UNSIGNED ), 
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( dota_base_ability, CDOTABaseAbility );

void CDOTABaseAbility::Spawn( void )
{
	LoadAbilitiesFile();
	LoadScriptKeyValues();

	Precache();

	BaseClass::Spawn();

	SetLevel( 0 );
	m_flCooldown = gpGlobals->curtime;
	m_iManaCost = 0;

	m_bToggleState = false;

	SetDefaultAbilityTypeValues();
}

void CDOTABaseAbility::Precache( void )
{

}

void CDOTABaseAbility::LoadScriptKeyValues( void )
{
}


CBaseEntity *CDOTABaseAbility::GetCursorTarget( void )
{
	if ( GetCaster() && GetCaster()->GetCursorCastTarget() )
		return GetCaster()->GetCursorCastTarget();

	return NULL;
}

Vector CDOTABaseAbility::GetCursorPosition( void )
{
	if ( GetCaster() )
		return GetCaster()->GetCursorCastPosition();

	return vec3_origin;
}

void CDOTABaseAbility::UseResources( void )
{
	// Toggling off an ability is free.
	if ( GetBehavior() & DOTA_ABILITY_BEHAVIOR_TOGGLE && m_bToggleState == true )
		return;

	if ( dota_ability_debug.GetBool() == 0 )
	{
		StartCooldown();
		PayManaCost();
	}
}

void CDOTABaseAbility::OnToggle( void )
{
	m_bToggleState = !m_bToggleState;
}

int CDOTABaseAbility::OnTakeDamage( const CTakeDamageInfo &info )
{
	OnParentTakeDamage( (CDOTA_BaseNPC*)info.GetAttacker(), info.GetDamage() );

	return 1;
}

void CDOTABaseAbility::CastAbility( void )
{  
	UseResources();
 	
	KeyValues *pKV = new KeyValues( "CastAbility" );
	pKV->SetPtr( "unit", GetCaster() );
	pKV->SetPtr( "ability", this );

	FireModifierEvent( MODIFIER_EVENT_ON_ABILITY_EXECUTED, pKV );

	if ( GetBehavior() & DOTA_ABILITY_BEHAVIOR_TOGGLE )
	{
		OnToggle();
	}
	else
	{	
		OnSpellStart();
	}
	
	pKV->deleteThis();
}

void CDOTABaseAbility::EndChannel( void )
{
	OnSpellFinish();

	KeyValues *pKV = new KeyValues( "CastAbility" );
	pKV->SetPtr( "unit", GetCaster() );
	pKV->SetPtr( "ability", this );

	FireModifierEvent( MODIFIER_EVENT_ON_ABILITY_END_CHANNEL, pKV );

	pKV->deleteThis();
}

void CDOTABaseAbility::EndCharge( void )
{
	OnSpellFinish();
}

void CDOTABaseAbility::EndCasting( void )
{
	OnSpellFinish();
}

void CDOTABaseAbility::Interrupted( void )
{
	OnSpellInterrupted();
}

void CDOTABaseAbility::PayManaCost( void )
{
	int nManaCost = GetManaCost();
	GetCaster()->SpendMana( nManaCost );
}

void CDOTABaseAbility::CreateVisibilityNode( const Vector &vLocation, float fRadius, float fDuration )
{
	g_DOTAFogOfWarSystem.AddTempViewer( GetTeamNumber(), vLocation, fRadius, fDuration );
}


void CDOTABaseAbility::StartCooldown( float flCooldown )
{
	if ( flCooldown == -1 )
	{
		flCooldown = m_flCooldowns[GetEffectiveLevel()]; 
	}
	
	GetCaster()->GetInventory()->StartCooldown( this, flCooldown );

	m_flCooldown = gpGlobals->curtime + flCooldown;
	m_iCooldownLength = flCooldown;
}

void CDOTABaseAbility::SetLevel( int iLevel )
{
	m_iLevel = iLevel;

	if ( GetCaster()->IsHero() )
	{
		CDOTA_BaseNPC_Hero *pHero = static_cast<CDOTA_BaseNPC_Hero *>( GetCaster() );
		pHero->CalculateStatBonus();
	}
}

void CDOTABaseAbility::UpgradeAbility( void )
{
	Assert( CanAbilityBeUpgraded() );

	SetLevel( m_iLevel + 1 );

	OnUpgrade();

	if ( GetAbilityType() == ABILITY_TYPE_ATTRIBUTES )
		return;

	InitBaseValues();
}

void CDOTABaseAbility::OwnerRespawned( void )
{
	if ( GetLevel() == 0 && !IsItem() )
		return;
	
	m_bToggleState = false;
	
	OnOwnerSpawned();
}

CDOTAPlayer *CDOTABaseAbility::GetControllingPlayer( void )
{
	if ( GetCaster() )
	{
		return ToDOTAPlayer( GetCaster()->GetOwnerEntity() );
	}

	return NULL;
}

void CDOTABaseAbility::SetDefaultAbilityTypeValues( void )
{
	if ( m_iAbilityType == ABILITY_TYPE_BASIC )
	{
		m_iMaxLevel = DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX;
	}
	else if ( m_iAbilityType == ABILITY_TYPE_ULTIMATE )
	{
		m_iMaxLevel = DOTA_DEFAULT_UPGRADE_ULTIMATE_LEVEL_MAX;
	}
	else if ( m_iAbilityType == ABILITY_TYPE_ATTRIBUTES )
	{
		m_iMaxLevel = DOTA_DEFAULT_UPGRADE_ATTRIBUTES_LEVEL_MAX;
	}
}

Activity CDOTABaseAbility::GetCastAnimation( void )
{
	Activity act = (Activity)(ACT_DOTA_FIRST_CAST_ANIMATION + m_iAbilityIndex);

	if ( GetCaster()->SelectWeightedSequence( act ) == ACT_INVALID )
	{
		act = ACT_DOTA_IDLE;
	}

	return act;
}

void CDOTABaseAbility::SetAbilityIndex( int iIndex )
{
	m_iAbilityIndex = iIndex;
}
	

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : Returns true on success, false on failure
//-----------------------------------------------------------------------------
bool CDOTABaseAbility::LoadAbilitiesFile()
{
	// Create a key values buffer and load the heroes file.
	KeyValues *pKV = DOTAGameRules()->GetAbilitiesKeyValues();
	if ( !pKV )
		return false;

	// Debug.
	DevMsg( 2, "Loading ability...%s\n", GetEntityName() );

	// Get the file version.
	int nVersion = pKV->GetInt( "Version", 0 );

	// Load the base ability data.
	LoadAbilityData( nVersion, pKV->FindKey( "ability_base" ), NULL );

	// Load the specific ability data.
	CDotaDict *pDict = NULL;
	LoadAbilityData( nVersion, pKV->FindKey( STRING( GetEntityName() ) ), pDict );

	// Parse abilities.
	ParseAbilityData();

	// Successful.
	DevMsg( 2, "...done!\n" );
	return true;
}

extern bool ParseKeyvalue( void *pObject, typedescription_t *pFields, int iNumFields, const char *szKeyName, const char *szValue );

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDOTABaseAbility::LoadAbilityData( int nVersion, KeyValues *pKV, CDotaDict *pDict )
{
	// Add keys and values to the variables found in the data description.
	for ( KeyValues *pKeyValue = pKV->GetFirstSubKey(); pKeyValue != NULL; pKeyValue = pKeyValue->GetNextKey() )
	{
		// Get the data description.
		for ( datamap_t *pDataMap = GetDataDescMap(); pDataMap != NULL; pDataMap = pDataMap->baseMap )
		{
			if ( ParseKeyvalue( this, pDataMap->dataDesc, pDataMap->dataNumFields, pKeyValue->GetName(), pKeyValue->GetString() ) )
			{
				DevMsg( 2, "Key: %s Value: %s\n", pKeyValue->GetName(), pKeyValue->GetString() );
			}
		}
	}

	// Load the special ability data.
	LoadAbilityDataSpecial( nVersion, pKV, pDict );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDOTABaseAbility::LoadAbilityDataSpecial( int nVersion, KeyValues *pKV, CDotaDict *pDict )
{
	// Find the special section, if it exists.
	KeyValues *pSpecialKey = pKV->FindKey( "AbilitySpecial" );
	if ( !pSpecialKey )
		return;

	// Load all the keys and put them in a special list.
	for ( KeyValues *pKey = pSpecialKey->GetFirstSubKey(); pKey != NULL; pKey = pKey->GetNextKey() )
	{
		// Add a new ability.
		int nIndex = m_SpecialAbilities.AddToTail();
		DOTASpecialAbility_t *pSpecialAbility = &m_SpecialAbilities.Element( nIndex );
		if ( !pSpecialAbility )
		{
			DevMsg( 1, "Failed to load special ability %s(%s)!\n", GetEntityName(), pKey->GetName() );
			return;
		}

		// Get the field type - the first subkey.
		KeyValues *pSubKey = pKey->GetFirstSubKey();
		pSpecialAbility->m_FieldType = GetFieldType( pSubKey->GetString() );
		if ( pSpecialAbility->m_FieldType == FIELD_VOID )
		{
			DevMsg( 1, "Unsupported special ability type in %s(%s)!\n", GetEntityName(), pKey->GetName() );
		}

		// Get the data fields.
		pSubKey = pSubKey->GetNextKey();
		pSpecialAbility->m_iszName = AllocPooledString( pSubKey->GetName() );
		pSpecialAbility->m_iszValue = AllocPooledString( pSubKey->GetString() );

		CUtlVector<char*> szValues;
		V_SplitString( STRING( pSpecialAbility->m_iszValue ), " ", szValues );
		pSpecialAbility->m_nCount = szValues.Count(); 
		for( int iValue = 0 ; iValue < szValues.Count(); ++iValue )
		{
			SetSpecialValue( pSpecialAbility, iValue, szValues[iValue] );
		}
	}

	// Debug!
	DumpSpecialAbilities();
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *szFieldTypeName - 
// Output : fieldtype_t
//-----------------------------------------------------------------------------
fieldtype_t CDOTABaseAbility::GetFieldType( const char *szFieldTypeName )
{
	if ( !V_stricmp( szFieldTypeName, "FIELD_FLOAT" ) )
		return FIELD_FLOAT;

	if ( !V_stricmp( szFieldTypeName, "FIELD_INTEGER" ) )
		return FIELD_INTEGER;

	return FIELD_VOID;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pSpecialAbility - 
//			*pszValue - 
//-----------------------------------------------------------------------------
void CDOTABaseAbility::SetSpecialValue( DOTASpecialAbility_t *pSpecialAbility, int nSlot, const char *pszValue )
{
	switch ( pSpecialAbility->m_FieldType )
	{
	case FIELD_FLOAT:
		{
			pSpecialAbility->m_flValues[nSlot] = atof( pszValue );
			break;
		}
	case FIELD_INTEGER:
		{
			pSpecialAbility->m_nValues[nSlot] = atoi( pszValue );
			break;
		}
	default:
		{
			DevMsg( 1, "Unknown Type!\n" );
			break;
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDOTABaseAbility::DumpSpecialAbilities()
{
	if ( developer.GetInt() >= 2)
	{
		int nSpecialCount = m_SpecialAbilities.Count();
		for ( int iSpecial = 0; iSpecial < nSpecialCount; ++iSpecial )
		{
			DOTASpecialAbility_t *pSpecialAbility = &m_SpecialAbilities.Element( iSpecial );
			if ( !pSpecialAbility )
				continue;

			Msg( "%s(%s)\n", STRING( pSpecialAbility->m_iszName ), STRING( pSpecialAbility->m_iszValue ) );

			switch ( pSpecialAbility->m_FieldType )
			{
			case FIELD_FLOAT:
				{
					Msg( "  " );
					for ( int iValue = 0; iValue < pSpecialAbility->m_nCount; ++iValue )
					{
						Msg( " %f", pSpecialAbility->m_flValues[iValue] );
					}
					Msg( "\n" );
					break;
				}
			case FIELD_INTEGER:
				{
					Msg( "  " );
					for ( int iValue = 0; iValue < pSpecialAbility->m_nCount; ++iValue )
					{
						Msg( " %d", pSpecialAbility->m_nValues[iValue] );
					}
					Msg( "\n" );
					break;
				}
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CDOTABaseAbility::ParseAbilityData()
{
	// Set this earlier...so that it can be used here.
	SetDefaultAbilityTypeValues();

	CUtlVector<char*> szTmpValues;

	// Casting ranges.
	const char *pTmpString = STRING( m_iszCastRange );
	V_SplitString( pTmpString, " ", szTmpValues );
	int nStringCount = szTmpValues.Count();
	Assert( nStringCount <= DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX );	
	for ( int iString = 0; iString < nStringCount; ++iString )
	{
		m_nCastRanges[iString] = atoi( szTmpValues[iString] );
	}
	szTmpValues.Purge();

	// Casting points.
	pTmpString = STRING( m_iszCastPoint );
	V_SplitString( pTmpString, " ", szTmpValues );
	nStringCount = szTmpValues.Count();
	Assert( nStringCount <= DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX );	
	for ( int iString = 0; iString < nStringCount; ++iString )
	{
		m_flCastPoints[iString] = atof( szTmpValues[iString] );
	}
	szTmpValues.Purge();

	// Casting times.
	pTmpString = STRING( m_iszCastTime );
	V_SplitString( pTmpString, " ", szTmpValues );
	nStringCount = szTmpValues.Count();
	Assert( nStringCount <= DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX );	
	for ( int iString = 0; iString < nStringCount; ++iString )
	{
		m_flCastTimes[iString] = atof( szTmpValues[iString] );
	}
	szTmpValues.Purge();

	// Charge times.
	pTmpString = STRING( m_iszChargeTime );
	V_SplitString( pTmpString, " ", szTmpValues );
	nStringCount = szTmpValues.Count();
	Assert( nStringCount <= DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX );	
	for ( int iString = 0; iString < nStringCount; ++iString )
	{
		m_flChargeTimes[iString] = atof( szTmpValues[iString] );
	}
	szTmpValues.Purge();

	// Channel times.
	pTmpString = STRING( m_iszChannelTime );
	V_SplitString( pTmpString, " ", szTmpValues );
	nStringCount = szTmpValues.Count();
	Assert( nStringCount <= DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX );	
	for ( int iString = 0; iString < nStringCount; ++iString )
	{
		m_flChannelTimes[iString] = atof( szTmpValues[iString] );
	}
	szTmpValues.Purge();

	// Cooldown times.
	pTmpString = STRING( m_iszCooldown );
	V_SplitString( pTmpString, " ", szTmpValues );
	nStringCount = szTmpValues.Count();
	Assert( nStringCount <= DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX );	
	for ( int iString = 0; iString < nStringCount; ++iString )
	{
		m_flCooldowns[iString] = atof( szTmpValues[iString] );
	}
	szTmpValues.Purge();

	// Duration.
	pTmpString = STRING( m_iszDuration );
	V_SplitString( pTmpString, " ", szTmpValues );
	nStringCount = szTmpValues.Count();
	Assert( nStringCount <= DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX );	
	for ( int iString = 0; iString < nStringCount; ++iString )
	{
		m_flDurations[iString] = atof( szTmpValues[iString] );
	}
	szTmpValues.Purge();

	// Damage.
	pTmpString = STRING( m_iszDamage );
	V_SplitString( pTmpString, " ", szTmpValues );
	nStringCount = szTmpValues.Count();
	Assert( nStringCount <= DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX );	
	for ( int iString = 0; iString < nStringCount; ++iString )
	{
		m_nDamages[iString] = atoi( szTmpValues[iString] );
	}
	szTmpValues.Purge();

	// Mana cost.
	pTmpString = STRING( m_iszManaCost );
	V_SplitString( pTmpString, " ", szTmpValues );
	nStringCount = szTmpValues.Count();
	Assert( nStringCount <= DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX );	
	for ( int iString = 0; iString < nStringCount; ++iString )
	{
		m_nManaCosts[iString] = atoi( szTmpValues[iString] );
	}
	szTmpValues.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTABaseAbility::GetBackswingTime( void )
{
	return 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTABaseAbility::GetManaCost( void )
{
	return m_nManaCosts[GetEffectiveLevel()];
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTABaseAbility::InitBaseValues( void )
{
	m_iManaCost = GetManaCost();
	m_iCooldownLength = m_flCooldowns[GetEffectiveLevel()];
	m_iCastRange = GetCastRange();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTABaseAbility::OnUpgrade( void )
{
	RefreshIntrinsicModifier();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTABaseAbility::OnOwnerSpawned( void )
{
	RefreshIntrinsicModifier();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_Buff *CDOTABaseAbility::RefreshIntrinsicModifier( void )
{
	CDOTA_Buff *pBuff = NULL;

	if ( GetIntrinsicModifierName() != NULL )
	{
		KeyValues *pKV = new KeyValues( "RefreshIntrinsicModifier" );
		
		pBuff = GetCaster()->AddNewModifier( GetCaster(), this, GetIntrinsicModifierName(), pKV );

		pKV->deleteThis();
	}

	return pBuff;
}