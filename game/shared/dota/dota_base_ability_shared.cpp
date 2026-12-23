//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"

#ifdef CLIENT_DLL
	#include "dota\c_dota_base_ability.h"
	#define CDOTABaseAbility C_DOTABaseAbility
	#define CDOTA_BaseNPC C_DOTA_BaseNPC
	#define CDOTA_BaseNPC_Hero C_DOTA_BaseNPC_Hero
#else
	#include "dota_base_ability.h"
#endif

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *szName - 
// Output : DOTASpecialAbility_t
//-----------------------------------------------------------------------------
DOTASpecialAbility_t *CDOTABaseAbility::GetSpecialAbility( const char *szName )
{
	int nSpecialCount = m_SpecialAbilities.Count();
	for ( int iSpecial = 0; iSpecial < nSpecialCount; ++iSpecial )
	{
		DOTASpecialAbility_t *pSpecialAbility = &m_SpecialAbilities.Element( iSpecial );
		if ( !pSpecialAbility )
			continue;

		if ( !V_stricmp( STRING( pSpecialAbility->m_iszName ), szName ) )
			return pSpecialAbility;
	}

	return NULL;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *szName - 
// Output : HSCRIPT
//-----------------------------------------------------------------------------
ScriptVariant_t CDOTABaseAbility::GetLevelSpecialValueFor( const char *szName, int nLevel )
{
	if ( nLevel == -1 )
	{
		nLevel = GetEffectiveLevel();
	}

	DOTASpecialAbility_t *pSpecialAbility = GetSpecialAbility( szName );
	if ( pSpecialAbility )
	{
		if ( nLevel > pSpecialAbility->m_nCount-1 )
		{
			nLevel = pSpecialAbility->m_nCount-1;
		}

		switch ( pSpecialAbility->m_FieldType )
		{
		case FIELD_FLOAT:
			{
				float flValue = pSpecialAbility->GetFloat( nLevel );
				ScriptVariant_t returnValue( flValue );
				return returnValue;
			}
		case FIELD_INTEGER:
			{
				int nValue = pSpecialAbility->GetInt( nLevel );
				ScriptVariant_t returnValue( nValue );
				return returnValue;
			}
		}
	}

	int nValue = 0;
	ScriptVariant_t returnValue( nValue );
	return returnValue;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *szName - 
// Output : HSCRIPT
//-----------------------------------------------------------------------------
ScriptVariant_t CDOTABaseAbility::GetSpecialValueFor( const char *szName )
{
	return GetLevelSpecialValueFor( szName, 0 );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTABaseAbility::CanAbilityBeUpgraded( void )
{
	int iReq = DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_REQ;
	int iSkip = DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_SKIP;
	int iMaxlevel = DOTA_DEFAULT_UPGRADE_BASIC_ABILITY_LEVEL_MAX;

	if ( m_iAbilityType == ABILITY_TYPE_ULTIMATE )
	{
		iReq = DOTA_DEFAULT_UPGRADE_ULTIMATE_LEVEL_REQ;
		iSkip = DOTA_DEFAULT_UPGRADE_ULTIMATE_LEVEL_SKIP;
		iMaxlevel = DOTA_DEFAULT_UPGRADE_ULTIMATE_LEVEL_MAX;
	}
	else if ( m_iAbilityType == ABILITY_TYPE_ATTRIBUTES )
	{
		iReq = DOTA_DEFAULT_UPGRADE_ATTRIBUTES_LEVEL_REQ;
		iSkip = DOTA_DEFAULT_UPGRADE_ATTRIBUTES_LEVEL_SKIP;
		iMaxlevel = DOTA_DEFAULT_UPGRADE_ATTRIBUTES_LEVEL_MAX;
	}

	if ( m_iLevel >= iMaxlevel )
		return false;
	
	if ( GetHeroOwner() )
	{
		if ( GetHeroOwner()->GetLevel() < iReq + (iSkip * m_iLevel) )
			return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTABaseAbility::GetEffectiveLevel()
{
	return IsItem() ? GetLevel() : ( GetLevel() - 1 );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTABaseAbility::IsCooldownReady( void )
{
	return gpGlobals->curtime > GetCooldownTime();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTABaseAbility::GetCooldownTimeRemaining( void )
{
	return GetCooldownTime() - gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTABaseAbility::GetCooldownTime( void )
{
	if ( GetCaster() == NULL )
		return 0.0f;

	float fLocalCooldown = m_flCooldown;
	float fSharedCooldown = GetCaster()->GetInventory()->GetSharedCooldownTime( GetSharedCooldownName() );

	return ( fLocalCooldown > fSharedCooldown ) ? fLocalCooldown : fSharedCooldown;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTABaseAbility::IsOwnersManaEnough( void )
{
	CDOTA_BaseNPC *pNPC = GetCaster();

	if ( pNPC )
	{
		if ( pNPC->GetMana() >= m_iManaCost )
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_BaseNPC *CDOTABaseAbility::GetCaster( void )
{
	return (CDOTA_BaseNPC*)GetMoveParent();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_BaseNPC_Hero *CDOTABaseAbility::GetHeroOwner( void )
{
	return dynamic_cast < CDOTA_BaseNPC_Hero *> ( GetMoveParent() );
}
