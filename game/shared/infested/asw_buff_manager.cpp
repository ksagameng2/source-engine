#include "cbase.h"
#include "asw_buff_manager.h"
#include "asw_buff.h"
#include "gamestringpool.h"
#include "asw_buff_class_map.h"
#include "asw_marine_skills.h"
#include "particle_parse.h"
#ifdef CLIENT_DLL
#include "c_user_message_register.h"
#else

#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


extern ConVar buff_debug;
/*
BEGIN_NETWORK_TABLE_NOBASE( CASW_Buff_Manager, DT_ASW_Buff_Manager )
#ifndef CLIENT_DLL
	SendPropEHandle( SENDINFO(m_hOuter) ),
	SendPropInt( SENDINFO(m_ProviderType), 4, SPROP_UNSIGNED ),
	SendPropBool( SENDINFO(m_bDirtyProviders) ),
#else
	RecvPropEHandle( RECVINFO(m_hOuter) ),
	RecvPropInt( RECVINFO(m_ProviderType) ),
	RecvPropBool( RECVINFO(m_bDirtyProviders) ),
#endif
END_NETWORK_TABLE()
*/
BEGIN_DATADESC( CASW_Buff_Manager )
	//DEFINE_EMBEDDED_AUTO_ARRAY( m_Buffs ),
END_DATADESC()

CASW_Buff_Manager::CASW_Buff_Manager()
{
}

//-----------------------------------------------------------------------------
// Purpose: Call this inside your entity's Spawn()
//-----------------------------------------------------------------------------
void CASW_Buff_Manager::InitializeAttributes( CBaseEntity *pEntity )
{
	BaseClass::InitializeAttributes( pEntity );

	ClearCache();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
float CASW_Buff_Manager::ApplyAttributeFloat( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, string_t iszAttribHook, CUtlVector<CBaseEntity*> *pItemList )
{
	if ( m_bPreventLoopback || !GetOuter() )
		return flValue;

	// We need to prevent loopback between two items both providing to the same entity.
	m_bPreventLoopback = true;

	// apply all the attributes on all the buffs in this manager
	for ( int b = 0; b < m_pBuffs.Count() ; b++ )
	{
		CASW_Buff &buff = *m_pBuffs[ b ];

		// Pretend that buffs flagged for deletion don't exist.
		if ( buff.IsFlaggedForDeletion() )
			continue;

		int iAttributes = buff.GetNumAttributes();
		for ( int i = 0; i < iAttributes; i++ )
		{
			if ( !buff.m_bAttributeUsed[i] )
				continue;

			CScriptCreatedAttribute *pAttribute = buff.GetAttribute(i);
			attribute_scriptfile_data *pData = pAttribute->GetStaticData();

			// The first time we try to compare to an attribute, we alloc this for faster future lookup
			if ( pData->m_iszAttributeClass == NULL_STRING && pData->m_pszAttributeClass )
			{
				pData->m_iszAttributeClass = AllocPooledString( pData->m_pszAttributeClass );
			}

			if ( pData->m_iszAttributeClass == iszAttribHook )
			{
				if ( buff_debug.GetBool() )
				{
					Msg(" buff altered float from %f", flValue );
				}
				switch ( pData->m_iDescriptionFormat )
				{
				case ATTDESCFORM_VALUE_IS_PERCENTAGE:
				case ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE:
					{
						flValue *= pAttribute->GetValue();
					}
					break;

				case ATTDESCFORM_VALUE_IS_ADDITIVE:
				case ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE:
					{
						flValue += pAttribute->GetValue();
					}
					break;

				case ATTDESCFORM_VALUE_IS_OR:
					{
						int iTmp = flValue;
						iTmp |= (int)pAttribute->GetValue();
						flValue = iTmp;
					}
					break;

				default:
					// Unknown value format. 
					Assert( 0 );
					break;
				}

				if ( buff_debug.GetBool() )
				{
					Msg(" to %f. attribute %s index %d affix %s\n", flValue, pAttribute->GetAffixText(), pAttribute->GetAttribIndex(), pAttribute->GetStaticData()->m_pszAffixText );
				}
			}
		}
	}

	m_bPreventLoopback = false;

	return BaseClass::ApplyAttributeFloat( flValue, pInitiator, pszAttribHook, iszAttribHook );
}

#ifdef GAME_DLL

// Broadcast this buff to each client
void CASW_Buff_Manager::SendBuffToClients( int iBuffID, float flDuration, CASW_Buff *pBuff )
{
	CBaseEntity *pSource = pBuff->GetBuffSource();

	CBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "ASWBuff" );
		WRITE_SHORT( GetOuter()->entindex() );
		WRITE_SHORT( iBuffID );
		WRITE_FLOAT( flDuration );
		WRITE_SHORT( pSource ? pSource->entindex() : 0 );
		if ( pBuff->GetSkillDetails() )		// skills may override buff values and other buff parameters
		{
			WRITE_BOOL( true );
			WRITE_BYTE( (int) pBuff->GetSkillDetails()->m_MarineClass );
			WRITE_BYTE( pBuff->GetSkillDetails()->m_iSkillIndex );
			WRITE_BYTE( pBuff->GetSkillPoints() );
		}
		else
		{
			WRITE_BOOL( false );
		}
		// NOTE: For marines, we can determine buff values based on the skill details sent above.
		// For aliens, we should have multiple entries in the buffs.txt for each different level of buff that aliens can cast.

		// allow each buff class to append custom data
		pBuff->WriteUserMessageData();

	MessageEnd();
}

#else

// Server has sent us a new buff event, add the buff to that entity clientside
void CASW_Buff_Manager::ReceiveBuff( bf_read &msg )
{
	CASW_Buff *pBuff = NULL;

	int iBuffID = msg.ReadShort();
	float flDuration = msg.ReadFloat();
	C_BaseEntity *pSource = C_BaseEntity::Instance( msg.ReadShort() );
	if ( msg.ReadOneBit() )
	{
		int iMarineClass = msg.ReadByte();
		int iSkillID = msg.ReadByte();
		int iSkillPoints = msg.ReadByte();
		CASW_Skill_Details *pSkill = MarineSkills()->GetSkillDetails( (ASW_Marine_Class) iMarineClass, iSkillID );
		pBuff = AddBuff( iBuffID, flDuration, pSource, pSkill, iSkillPoints );
	}
	else
	{
		pBuff = AddBuff( iBuffID, flDuration, pSource );
	}
	
	if ( pBuff )
	{		
		pBuff->ReceiveUserMessageData( msg );
	}
}

void __MsgFunc_ASWBuff( bf_read &msg )
{
	// find the entity this buff is meant for
	C_BaseEntity *pEnt = C_BaseEntity::Instance( msg.ReadShort() );
	IBuffable *pBuffable = dynamic_cast< IBuffable* >( pEnt );
	if ( pEnt && pBuffable && pBuffable->BuffManager() )
	{
		pBuffable->BuffManager()->ReceiveBuff( msg );
	}
}
USER_MESSAGE_REGISTER( ASWBuff );

void CASW_Buff_Manager::RebuildProviderList()
{
	//IBuffable *pBuffable = GetBuffableOuter();
	//if ( pBuffable )
	//{
		//pBuffable->RebuildProviderList();
	//}
}

#endif

CASW_Buff* CASW_Buff_Manager::AddBuff( const char *szBuffName, float flDuration, CBaseEntity *pSource, CASW_Skill_Details *pSkill, int iSkillPoints )
{
	int iBuffID = BuffData()->FindBuffID( szBuffName );
	if ( iBuffID == INVALID_BUFF_ID )
	{
		return NULL;
	}
	return AddBuff( iBuffID, flDuration, pSource, pSkill, iSkillPoints );
}

CASW_Buff* CASW_Buff_Manager::AddBuff( int iBuffID, float flDuration, CBaseEntity *pSource, CASW_Skill_Details *pSkill, int iSkillPoints )
{
	IBuffable *pOuter = GetBuffableOuter();

	// Check for (de)-buff resistance
	if ( pOuter && !pOuter->CanAddBuff( iBuffID ) )
	{
#ifdef GAME_DLL
		CBaseEntity *pHelpHelpImBeingSupressed = (CBaseEntity*) te->GetSuppressHost();
		te->SetSuppressHost( NULL );		

		DispatchParticleEffect( "buff_resisted", PATTACH_POINT_FOLLOW, GetOuter(), "attach_top" );
		
		te->SetSuppressHost( pHelpHelpImBeingSupressed );
#endif
		return NULL;
	}

	// Check for enemy only debuffs
#ifdef GAME_DLL
	CBaseCombatCharacter *pBCC = pSource->MyCombatCharacterPointer();
	if ( pBCC && BuffData()->GetStaticDataForBuff( iBuffID )->m_bEnemiesOnly && pBCC->IRelationType( GetOuter() ) != D_HT )
	{
		return NULL;
	}
#endif

	// If we have this buff already, just reset its duration
	for ( int i = 0; i < m_pBuffs.Count(); i++ )
	{
		// Pretend that buffs flagged for deletion don't exist.
		if ( m_pBuffs[i]->IsFlaggedForDeletion() )
			continue;

		if ( m_pBuffs[i]->GetBuffDefinitionIndex() == iBuffID )
		{
			if ( m_pBuffs[i]->GetEndTime() < gpGlobals->curtime + flDuration )
			{
				if ( buff_debug.GetBool() )
				{
					Msg(" Renewing buff %d old end time %f, new end time %f\n", i, m_pBuffs[i]->GetEndTime(), gpGlobals->curtime + flDuration );
				}
				m_pBuffs[i]->SetEndTime( gpGlobals->curtime + flDuration );
				m_pBuffs[i]->SetBuffSource( pSource );
				m_pBuffs[i]->SetSkillDetails( pSkill, iSkillPoints );
#ifdef CLIENT_DLL
				m_pBuffs[i]->AddEffects();
#endif
			}
#ifdef GAME_DLL
			SendBuffToClients( iBuffID, flDuration, m_pBuffs[i] );		// resend the buff so clients update
#endif			
			return m_pBuffs[i];
		}
	}



	CASW_Buff *pBuff = GetBuffClassMap().CreateBuff( BuffData()->GetStaticDataForBuff( iBuffID )->m_pszBuffClassname );
	if ( !pBuff )
	{
		Warning( "Failed to create buff %s\n", BuffData()->GetStaticDataForBuff( iBuffID )->m_pszBuffClassname );
		return NULL;
	}
	m_pBuffs.AddToTail( pBuff );
	pBuff->SetBuffManager( this );
	pBuff->SetBuffSource( pSource );
	pBuff->SetSkillDetails( pSkill, iSkillPoints );

	pBuff->Init( iBuffID, flDuration, true );
	ClearCache();

	
	if ( pOuter )
	{
		pOuter->OnBuffAdded( pBuff );
	}

#ifdef GAME_DLL
	SendBuffToClients( iBuffID, flDuration, pBuff );
#else
	pBuff->AddEffects();
#endif

	if ( buff_debug.GetBool() )
	{
		Msg( "%s:%d Added buff %s\n", GetOuter() ? GetOuter()->GetClassname() : "", GetOuter() ? GetOuter()->entindex() : -1, pBuff->GetBuffName() );
	}

	return pBuff;
}

void CASW_Buff_Manager::RemoveAllBuffs()
{
	IBuffable *pOuter = GetBuffableOuter();
	if ( pOuter )
	{
		for ( int i = 0; i < m_pBuffs.Count(); i++ )
		{
			// Don't notify people of buff removal more than once
			if ( !m_pBuffs[i]->IsFlaggedForDeletion() )
			{
				pOuter->OnBuffRemoved( m_pBuffs[ i ] );
				m_pBuffs[i]->BuffRemoved();
				m_pBuffs[i]->FlagForDeletion();
			}
			
		}
	}	
	ClearCache();
}

void CASW_Buff_Manager::RemoveBuff( CASW_Buff *pBuff )
{
	// Don't notify people of buff removal more than once
	if ( pBuff->IsFlaggedForDeletion() )
		return;

	int iIndex = m_pBuffs.Find( pBuff );
	if ( iIndex == m_pBuffs.InvalidIndex() )
		return;

	pBuff->BuffRemoved();

	if ( buff_debug.GetBool() )
	{
		Msg( "%s:%dRemoved buff %s\n", GetOuter() ? GetOuter()->GetClassname() : "", GetOuter() ? GetOuter()->entindex() : -1, pBuff->GetBuffName() );
	}
	IBuffable *pOuter = GetBuffableOuter();
	if ( pOuter )
	{
		pOuter->OnBuffRemoved( pBuff );
	}
	pBuff->FlagForDeletion();
	ClearCache();
}

void CASW_Buff_Manager::RemoveBuff( const char *szBuffName )
{
	CASW_Buff *pBuff = GetActiveBuff( szBuffName );
	if ( pBuff )
		RemoveBuff( pBuff );
}

IBuffable* CASW_Buff_Manager::GetBuffableOuter()
{
	return dynamic_cast<IBuffable*>( GetOuter() );
}

void CASW_Buff_Manager::Update( float flFrameTime )
{
	if ( GetOuter()->m_iHealth <= 0 )
	{
		// remove buffs on death
		RemoveAllBuffs();
	}
	else
	{
		// update all buffs
		for ( int i = 0; i < m_pBuffs.Count(); i++ )
		{
			if ( !m_pBuffs[i]->IsFlaggedForDeletion() )
			{
				m_pBuffs[i]->Update( flFrameTime );
			}
		}
	}

	// Remove any buffs flagged for deletion
	for ( int i = m_pBuffs.Count() - 1; i >= 0; -- i )
	{
		if ( m_pBuffs[i]->IsFlaggedForDeletion() )
		{
			delete m_pBuffs[i];
			m_pBuffs.Remove( i );
		}
	}
}

CASW_Buff *CASW_Buff_Manager::GetActiveBuff( const char *szBuffName )
{
	for ( int i = 0; i < m_pBuffs.Count(); i++ )
	{
		if ( m_pBuffs[i]->IsFlaggedForDeletion() )
			continue;

		buff_scriptfile_data *pData = m_pBuffs[i]->GetStaticData();
		if ( pData && !Q_stricmp( pData->m_pszBuffName, szBuffName ) )
			return m_pBuffs[i];
	}
	return NULL;
}

CASW_Buff *CASW_Buff_Manager::GetBuff( int i )
{
	if ( i < 0 || i >= m_pBuffs.Count() || m_pBuffs[i]->IsFlaggedForDeletion() )
		return NULL;

	return m_pBuffs[i];
}

#ifdef GAME_DLL
void CASW_Buff_Manager::OnOuterTakeDamage( const CTakeDamageInfo& info )
{
	for ( int i = 0; i < m_pBuffs.Count(); i++ )
	{
		if ( !m_pBuffs[i]->IsFlaggedForDeletion() )
		{
			m_pBuffs[i]->OnOuterTakeDamage( info );
		}
	}
}

void CASW_Buff_Manager::OnOuterEvent_Killed( const CTakeDamageInfo& info )
{
	for ( int i = 0; i < m_pBuffs.Count(); i++ )
	{
		if ( !m_pBuffs[i]->IsFlaggedForDeletion() )
		{
			m_pBuffs[i]->OnOuterEvent_Killed( info );
		}
	}
}

void CASW_Buff_Manager::OnOuterAddThreat( CBaseEntity *pThreatSource, float *pThreat )
{
	for ( int i = 0; i < m_pBuffs.Count(); i++ )
	{
		if ( !m_pBuffs[i]->IsFlaggedForDeletion() )
		{
			m_pBuffs[i]->OnOuterAddThreat( pThreatSource, pThreat );
		}
	}
}
#endif