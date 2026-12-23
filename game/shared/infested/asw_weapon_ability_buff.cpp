#include "cbase.h"
#include "asw_weapon_ability_buff.h"

#ifdef CLIENT_DLL
	#include "c_asw_player.h"
	#include "c_asw_marine.h"
	#include "prediction.h"
	#include "c_asw_alien.h"
#else
	#include "asw_marine.h"
	#include "asw_player.h"
	#include "asw_alien.h"
	#include "ndebugoverlay.h"
#endif
#include "particle_parse.h"
#include "asw_shareddefs.h"
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_Buff, DT_ASW_Weapon_Ability_Buff )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_Buff, DT_ASW_Weapon_Ability_Buff )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_Buff )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_ability_buff, CASW_Weapon_Ability_Buff );

ConVar asw_buff_range( "asw_buff_range", "700", FCVAR_REPLICATED | FCVAR_CHEAT, "Max range of projectile buffs" );
ConVar asw_buff_debug( "asw_buff_debug", "0", FCVAR_CHEAT | FCVAR_REPLICATED, "Show AoE buff ranges and successful buff targets");
#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_Buff )
END_DATADESC()

#endif /* not client */

CASW_Weapon_Ability_Buff::CASW_Weapon_Ability_Buff() : m_Buffs( 4, 4 )
{
}



/// icky, icky hack to determine whether one buff can be
/// cast on a character already having another buff.
/// this is placeholder and cannot stand
static bool IsBuffCompatibleWithTargetBuff( const char *pszApplyingBuff, const char *pszExtantBuff )
{
	const static unsigned sBifurcate = HashStringCaseless("bifurcate");
	const static unsigned sShrink = HashStringCaseless("shrink");
	unsigned extant = HashStringCaseless(pszExtantBuff);
	if ( extant == sBifurcate || extant == sShrink ) 
		return false;

	return true;
}

/// icky, icky hack to determine whether one buff can be
/// cast on a character already having another buff.
/// this is placeholder and cannot stand
static bool IsBuffCompatibleWithTarget( const char *pszApplyingBuff, IBuffable *pTarget )
{
	// loop through each buff on the target and return false if any are incompatible.
	CASW_Buff_Manager* pManager = pTarget->BuffManager();
	for ( int i = pManager->GetNumBuffs() - 1 ; i >= 0 ; --i )
	{
		if (!IsBuffCompatibleWithTargetBuff(pszApplyingBuff, pManager->GetBuff(i)->GetBuffName()))
			return false;
	}
	return true;
}

void CASW_Weapon_Ability_Buff::PrimaryAttack()
{
	CASW_Player *pPlayer = GetCommander();
	CASW_Marine *pMarine = GetMarine();
	
	if ( !pMarine || !pPlayer )
		return;

	bool bFired = false;
	bool bDelayFire = false;

	for ( int i = 0; i < m_Buffs.Count(); i++ )
	{
		ability_buff_data_t* pBuffData = &m_Buffs[i];

		IBuffable *pTarget = NULL;
		if ( pBuffData->m_BuffTargetMode == ASW_BTM_SELF )
		{
			pTarget = pMarine;
		}
		else if ( pBuffData->m_BuffTargetMode == ASW_BTM_AOE )
		{
			if ( !pBuffData->m_bTriggerBuffOnAnimEvent )
			{
				ApplyAOEBuff( i );
				bFired = true;
			}
		}
		else
		{
			if ( pMarine->m_bFiredFromGamepad )
			{
				// Behave like a projectile
				
				Vector vecForward;
				AngleVectors( pPlayer->EyeAngles(), &vecForward );
				vecForward.z = 0;
				vecForward.NormalizeInPlace();
				vecForward *= asw_buff_range.GetFloat();
				Vector vecStart = pMarine->WorldSpaceCenter();

				trace_t tr;
				UTIL_TraceLine( vecStart, vecStart + vecForward, MASK_SOLID, pMarine, COLLISION_GROUP_PLAYER_MOVEMENT, &tr );
				if ( !tr.DidHit() )
				{
					pTarget = NULL;
				}
				else
				{
					pTarget = dynamic_cast<IBuffable*>( tr.m_pEnt );
				}
				
				if ( pTarget == NULL )
				{
					DenyAbilitySound( ABILITY_DENY_INVALID_TARGET );
				}
			}
			else
			{
				pTarget = dynamic_cast<IBuffable*>( pPlayer->GetHighlightEntity() );
			}
		}

		if ( pBuffData->m_bCancelOnRebuff )
		{
			if ( pTarget->BuffManager()->GetActiveBuff( pBuffData->m_szBuffName ) )
			{
				pTarget->BuffManager()->RemoveBuff( pBuffData->m_szBuffName );
				pMarine->EndCastSelectedSuitAbility();
				continue;
			}
		}

		// don't rebuff if buff is already active
		if ( !pBuffData->m_bAllowRebuff )
		{
			if ( pTarget->BuffManager()->GetActiveBuff( pBuffData->m_szBuffName ) )
			{
				return;
			}
		}

		if ( pBuffData->m_bTriggerBuffOnAnimEvent )
		{
			// TODO: Handle multiple abilities being triggered at once?  Or ensure cooldowns are long enough.
			// TODO: Support delayed buffs when casting on other targets
			GetMarine()->m_hAbilityAwaitingAnimEvent = this;
			bDelayFire = true;
		}
		else if ( !pBuffData->m_bPassive )	// Area of effect applies buffs above
		{
			if ( pTarget && IsBuffCompatibleWithTarget( pBuffData->m_szBuffName , pTarget ) )
			{
				ApplyBuff( pTarget, i );
				bFired = true;
			}
			else if ( !pTarget )
			{
				bFired = false;
			}
		}
	}

	// if any of our buffs fired off, then use up suit power and play any associated melee animation and particle effects
	if ( bFired )
	{
		if ( m_szParticleEffect )
		{
			float flRadius = 36.0f;

			CASW_Skill_Details* pDetails = GetSkillDetails();
			if ( pDetails )
			{
				flRadius = pDetails->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() );
			}
			DispatchParticleEffect( m_szParticleEffect, pMarine->GetAbsOrigin(), Vector( flRadius, 0, 0 ), QAngle( 0, 0, 0 ) );
		}
	}

	if ( bFired || bDelayFire )
	{
		CheckMeleeAttack( false );
		pMarine->RemoveSuitPower( GetAbilityCost() );
		pMarine->EndCastSelectedSuitAbility();

		m_bIsFiring = true;
		m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
	}
}

void CASW_Weapon_Ability_Buff::OnBuffAnimEvent()
{
	CASW_Player *pPlayer = GetCommander();
	CASW_Marine *pMarine = GetMarine();

	if ( !pMarine || !pPlayer )
		return;

	if ( m_szParticleEffect )
	{
		float flRadius = 36.0f;

		CASW_Skill_Details* pDetails = GetSkillDetails();
		if ( pDetails )
		{
			flRadius = pDetails->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() );
		}
		DispatchParticleEffect( m_szParticleEffect, pMarine->GetAbsOrigin(), Vector( flRadius, 0, 0 ), QAngle( 0, 0, 0 ) );
	}

	for ( int i = 0; i < m_Buffs.Count(); i++ )
	{
		ability_buff_data_t* pBuffData = &m_Buffs[i];
		if ( pBuffData->m_BuffTargetMode == ASW_BTM_SELF )
		{
			ApplyBuff( pMarine, i );
		}
		else if ( pBuffData->m_BuffTargetMode == ASW_BTM_AOE )
		{
			ApplyAOEBuff( i );
		}
	}
}

void CASW_Weapon_Ability_Buff::ApplyAOEBuff( int nBuffIndex )
{
	CASW_Player *pPlayer = GetCommander();
	CASW_Marine *pMarine = GetMarine();

	if ( !pMarine || !pPlayer )
		return;

	ability_buff_data_t* pBuffData = &m_Buffs[nBuffIndex];

	if ( pBuffData->m_BuffTargetMode != ASW_BTM_AOE )
		return;

	CBaseEntity *pNearby[64];
	float flRadius = 36.0f;

	CASW_Skill_Details* pDetails = GetSkillDetails();
	if ( pDetails )
	{
		flRadius = pDetails->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() );
	}

#ifdef GAME_DLL
	if ( asw_buff_debug.GetBool() )
	{
		NDebugOverlay::Sphere( pMarine->GetAbsOrigin(), vec3_angle, flRadius, 0, 128, 0, 128, false, 1.5f );
	}
#endif

	int nCount = UTIL_EntitiesInSphere( pNearby, 64, pMarine->GetAbsOrigin(), flRadius, FL_NPC );
	int nNumBuffed = 0;
	for ( int j = 0; j < nCount; j++ )
	{
		IBuffable *pTarget = dynamic_cast<IBuffable*>( pNearby[j] );
		if ( !pTarget )
			continue;

		ApplyBuff( pTarget, nBuffIndex );
		nNumBuffed++;
	}
}

void CASW_Weapon_Ability_Buff::Equip( CBaseCombatCharacter *pOwner )
{
	BaseClass::Equip( pOwner );

	for ( int i = 0; i < m_Buffs.Count(); i++ )
	{
		ability_buff_data_t* pBuffData = &m_Buffs[i];

		if ( pBuffData->m_bPassive && pBuffData->m_BuffTargetMode == ASW_BTM_SELF )
		{
			ApplyBuff( GetMarine(), i );
		}
	}
}
void CASW_Weapon_Ability_Buff::ApplyAllBuffs( IBuffable *pTarget )
{
	for( int i = 0; i < m_Buffs.Count(); i++ )
	{
		ApplyBuff( pTarget, i );
	}
}

void CASW_Weapon_Ability_Buff::ApplyBuff( IBuffable *pTarget, int nBuffIndex )
{
	m_bShotDelayed = false;
	
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

	if ( !pTarget )
		return;

	CASW_Skill_Details* pSkill = GetSkillDetails();
	if ( !pSkill )
		return;
	
	float flDuration = pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() );
	CASW_Buff *pBuff = pTarget->BuffManager()->AddBuff( m_Buffs[ nBuffIndex ].m_szBuffName, flDuration, GetMarine(), pSkill, GetSkillPoints() );
	if ( pBuff )
	{
		// Adjust value of buffs based on skill points
		int iAttribs = pBuff->GetNumAttributes();
		for ( int i = 0; i < iAttribs; i++ )
		{
			CScriptCreatedAttribute *pAttrib = pBuff->GetAttribute( i );
			if ( !pAttrib )
				continue;

			attribute_scriptfile_data *pAttribData = pAttrib->GetStaticData();
			if ( !pAttribData )
				continue;

			float flNewValue = pSkill->GetValue( pAttribData->m_pszDefinitionName, GetSkillPoints() );
			pAttrib->SetValue( flNewValue );
		}
	}

	if ( !m_Buffs[ nBuffIndex ].m_bPassive )
	{
		ActivateAbilitySound();
		
		m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
	}
}

AbilityDeny_t CASW_Weapon_Ability_Buff::CanActivateAbility()
{
	for ( int i = 0; i < m_Buffs.Count(); i++ )
	{
		ability_buff_data_t* pBuffData = &m_Buffs[i];

		if ( pBuffData->m_bCancelOnRebuff )		// skip suit power checks if we're canceling our buff
		{
			CASW_Player *pPlayer = GetCommander();
			CASW_Marine *pMarine = GetMarine();
			if ( pMarine && pPlayer )
			{
				IBuffable *pTarget = NULL;
				if ( pBuffData->m_BuffTargetMode == ASW_BTM_SELF )
				{
					pTarget = pMarine;
				}
				else
				{
					pTarget = dynamic_cast<IBuffable*>( pPlayer->GetHighlightEntity() );
				}

				if ( pTarget && pTarget->BuffManager()->GetActiveBuff( pBuffData->m_szBuffName ) )
					return ABILITY_ALLOWED;
			}
		}
	}
	return BaseClass::CanActivateAbility();
}

void CASW_Weapon_Ability_Buff::InitAbilityData()
{
	BaseClass::InitAbilityData();

	CASW_Skill_Details* pDetails = GetSkillDetails();
	if ( pDetails )
	{
		m_szParticleEffect = pDetails->m_pKV->GetString( "ParticleEffect", NULL );
		m_szSustainedParticleEffect = pDetails->m_pKV->GetString( "SustainedParticleEffect", NULL );
		for ( KeyValues *pKey = pDetails->m_pKV->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
		{
			if ( !Q_stricmp( pKey->GetName(), "BUFF" ) )
			{
				int index = m_Buffs.AddToTail();
				m_Buffs[ index ].m_szBuffName = pKey->GetString( "BuffName" );
				
				const char *szBuffTargetMode = pKey->GetString ( "BuffTargetMode" );

				if ( !Q_stricmp( szBuffTargetMode, "Self" ) ) 
				{
					m_Buffs[ index ].m_BuffTargetMode = ASW_BTM_SELF;
				}
				else if ( !Q_stricmp( szBuffTargetMode, "AOE" ) )
				{
					m_Buffs[ index ].m_BuffTargetMode = ASW_BTM_AOE;
				}
				else if ( !Q_stricmp( szBuffTargetMode, "Target" ) )
				{
					m_Buffs[ index ].m_BuffTargetMode = ASW_BTM_TARGET;
				}
				else
				{
					ASW_WPN_WAR( "Unknown buff targeting mode \"%s\"", szBuffTargetMode );
					m_Buffs[ index ].m_BuffTargetMode = ASW_BTM_TARGET;
				}
				
				m_Buffs[ index ].m_bPassive = pKey->GetBool( "Passive", false );
				m_Buffs[ index ].m_bCancelOnRebuff = pKey->GetBool( "CancelOnRebuff", false );
				m_Buffs[ index ].m_bAllowRebuff = pKey->GetBool( "AllowRebuff", true );
				m_Buffs[ index ].m_bCancelOnRebuff = pKey->GetBool( "CancelOnRebuff", false );
				m_Buffs[ index ].m_bTriggerBuffOnAnimEvent = pKey->GetBool( "TriggerBuffOnAnimEvent" );
			}
		}

	}
}

#ifdef CLIENT_DLL
void CASW_Weapon_Ability_Buff::UpdateEffects()
{
	CASW_Marine *pMarine = GetMarine();

	if ( !pMarine )
	{
		return;
	}

	if ( m_bIsFiring )
	{
		// add a self particle effect for AoE buffs, etc
		if ( m_szSustainedParticleEffect && !m_hParticleEffect )
		{
			float flRadius = 36.0f;

			CASW_Skill_Details* pDetails = GetSkillDetails();
			if ( pDetails )
			{
				flRadius = pDetails->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() );
			}

			m_hParticleEffect = pMarine->ParticleProp()->Create( m_szSustainedParticleEffect, PATTACH_ABSORIGIN_FOLLOW );
			m_hParticleEffect->SetControlPoint( 1, Vector( flRadius, 0.0f, 0.0f ) );
		}	
	}
	else
	{
		if ( m_hParticleEffect )
		{
			m_hParticleEffect->StopEmission();
			m_hParticleEffect = NULL;
		}
	}
}
#endif