#include "cbase.h"
#include "asw_buff_bifurcate.h"
#include "asw_buff_shrink.h"
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
#include "asw_buff_class_map.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#else
#include "asw_marine.h"
#include "asw_npc_data.h"
#include "asw_alien.h"
#include "asw_director.h"
#endif
#include "particle_parse.h"
#include "asw_util_shared.h"
#include "asw_gamerules.h"
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_BUFF_TO_CLASS( asw_buff_bifurcate, CASW_Buff_Bifurcate );

#ifdef GAME_DLL

//-----------------------------------------------------------------------------


void CASW_Buff_Bifurcate::Update( float flFrameTime )
{
	if ( !m_bFlaggedForDeletion && gpGlobals->curtime + flFrameTime >= GetEndTime() )
	{
		BifurcateAlien();
		FlagForDeletion();
	}
}

void CASW_Buff_Bifurcate::BifurcateAlien()
{
	if ( !IsAlienClass(GetOuter()->Classify()) )
		return;

	CASW_Alien *pAlien = assert_cast<CASW_Alien *>(GetOuter());
	// get the bounding box of this alien and compute launch points for the other two aliens
	const Vector aabbMin = pAlien->WorldAlignMins();
	const Vector aabbMax = pAlien->WorldAlignMaxs();
	const Vector aabbSize = aabbMax - aabbMin;

	Vector vLaunchOffset( RandomFloat( -1, 1 ), 0, 0 );
	{
		float flY = sqrt( 1 - (vLaunchOffset.x * vLaunchOffset.x) );
		vLaunchOffset.y = RandomInt( 0, 1 ) ? flY : -flY;
	}
	vLaunchOffset *= aabbSize.Length2D();
	vLaunchOffset.z = 0; // 0.5f * aabbSize.z;

	float flParentAlienHealthRatio = ((float)pAlien->GetHealth()) / ((float)pAlien->GetMaxHealth());
	// kill me
	pAlien->TakeDamage( CTakeDamageInfo(  GetBuffSource() , GetBuffSource() , Vector(0, 0, 1), pAlien->GetAbsOrigin(), pAlien->GetMaxHealth(), DMG_CLUB | DMG_ALWAYSGIB ) );

	// create two little sub-aliens
	for ( int i = -1 ; i <= 1 ; i+=2 )
	{
		CASW_Alien *pMiniMe = assert_cast<CASW_Alien *>( 
			ASWDirector()->SpawnNPCAt( 
				pAlien->GetClassname(), 
				ASW_NPC_SPAWN_TYPE_BIFURCATE,
				pAlien->GetAbsOrigin() + ( i * vLaunchOffset + Vector(0,0,0.5f * aabbSize.z) ),
				pAlien->GetAbsAngles()
				)
			);
		if ( !pMiniMe )
		{
			AssertMsg1( false, "Failed to create sub-alien %s in bifurcation!\n", pAlien->GetClassname() );
			Warning( "Failed to create sub-alien %s in bifurcation!\n", pAlien->GetClassname() );
			return;
		}

		CASW_Buff_Shrink *pShrinkBuff = assert_cast<CASW_Buff_Shrink *>(pMiniMe->BuffManager()->AddBuff( 
			"Shrink", FLT_MAX, GetBuffSource() ));
		if ( pShrinkBuff )
		{
#pragma message("TODO: use 'size' attrib here rather than hardcode scale")
			float flMaxHealth = 0.5f * pAlien->GetMaxHealth();
			pMiniMe->SetMaxHealth( flMaxHealth );
			pMiniMe->SetHealth( flParentAlienHealthRatio * flMaxHealth );
		}
		if ( 0 && pShrinkBuff )
		{
			// Adjust value of buffs based on skill points
			int iAttribs = pShrinkBuff->GetNumAttributes();
			for ( int i = 0; i < iAttribs; i++ )
			{
				CScriptCreatedAttribute *pAttrib = pShrinkBuff->GetAttribute( i );
				if ( !pAttrib )
					continue;

				attribute_scriptfile_data *pAttribData = pAttrib->GetStaticData();
				if ( !pAttribData )
					continue;

				float flNewValue = pShrinkBuff->GetSkillDetails()->GetValue( pAttribData->m_pszDefinitionName, GetSkillPoints() );
				pAttrib->SetValue( flNewValue );
			}
		}

		// pMiniMe->SetModelScale( 0.5f );
	}
	
}
#endif