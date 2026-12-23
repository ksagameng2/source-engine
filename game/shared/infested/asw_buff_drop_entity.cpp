#include "cbase.h"
#include "asw_buff_drop_entity.h"
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
#include "asw_buff_class_map.h"
#include "asw_marine_skills.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#else
#include "asw_marine.h"
#include "asw_pickup_money.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_drop_entity, CASW_Buff_Drop_Entity );

#ifdef GAME_DLL

extern ConVar asw_crystal_pickup_delay;

CASW_Buff_Drop_Entity::CASW_Buff_Drop_Entity()
{
	m_flLastDropTime = 0;
	m_iNumDropped = 0;
	m_szDropEntity = NULL;
	m_flDropFlatSpeed = 0.0f;
}

void CASW_Buff_Drop_Entity::Init( int iBuffID, float flDuration, bool bGenerateAttributes )
{
	BaseClass::Init( iBuffID, flDuration, bGenerateAttributes );

	m_szDropEntity = GetStaticData()->pKVBuff->GetString( "drop_entity", NULL );

	if ( !m_szDropEntity )
	{
		Warning( "%s(): Invalid or unspecified drop entity specified on buff \"%s\"", __FUNCTION__, GetBuffName() );
		return;
	}

	m_flDropFlatSpeed = GetStaticData()->pKVBuff->GetFloat( "drop_flat_speed", 120.0f );
}

void CASW_Buff_Drop_Entity::OnOuterTakeDamage( const CTakeDamageInfo& info )
{
	BaseClass::OnOuterTakeDamage( info );

	if ( !m_szDropEntity )
	{
		return;
	}

	float flDropInterval = 0.5f;
	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( pSkill )
	{
		flDropInterval = pSkill->GetValue( CASW_Skill_Details::Interval, GetSkillPoints() );
	}

	if ( gpGlobals->curtime > m_flLastDropTime + flDropInterval )
	{
		m_flLastDropTime = gpGlobals->curtime;
		int iMaxDrop = 10;
		if ( pSkill )
		{
			iMaxDrop = pSkill->GetValue( "MaxDropped", GetSkillPoints() );
		}
		if ( m_iNumDropped < iMaxDrop )
		{
			CASW_Pickup_Crystal *pMoney = (CASW_Pickup_Crystal *)CreateEntityByName( m_szDropEntity );		
			UTIL_SetOrigin( pMoney, GetOuter()->WorldSpaceCenter() + RandomVector( -25, 25 ) );
			pMoney->m_hAttacker = info.GetAttacker();
			pMoney->SetOwnerEntity( GetOuter() );
			pMoney->Spawn();
			pMoney->SetIsSpawnFlipping( asw_crystal_pickup_delay.GetFloat() );
			Vector vel = RandomVector( -1.0f, 1.0f );
			vel.z = 0;
			vel.NormalizeInPlace();

			float flSpread = m_flDropFlatSpeed / 2.0f;
			vel *= RandomFloat( m_flDropFlatSpeed - flSpread, m_flDropFlatSpeed + flSpread );
			vel.z = RandomFloat( 300, 400 );
			pMoney->SetAbsVelocity( vel );
			m_iNumDropped++;
			// TODO: If we've dropped out max, remove the buff (and notify clients that the buff is gone)
		}
	}
}

#endif