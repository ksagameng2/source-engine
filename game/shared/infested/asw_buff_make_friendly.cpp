#include "cbase.h"
#include "asw_buff_make_friendly.h"
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
#include "asw_buff_class_map.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#else
#include "asw_marine.h"
#include "asw_alien.h"
#include "asw_gamerules.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_make_friendly, CASW_Buff_Make_Friendly );

#define ENEMY_CHECK_INTERVAL 0.1f

CASW_Buff_Make_Friendly::CASW_Buff_Make_Friendly()
{
#ifdef GAME_DLL
	m_flEnemyCheckTime = gpGlobals->curtime + ENEMY_CHECK_INTERVAL;
#endif
}

CASW_Buff_Make_Friendly::~CASW_Buff_Make_Friendly()
{

}

void CASW_Buff_Make_Friendly::Init( int iBuffID, float flDuration, bool bGenerateAttributes )
{
	BaseClass::Init( iBuffID, flDuration, bGenerateAttributes );

#ifdef GAME_DLL
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( GetBuffSource() );
	if ( !pMarine )
		return;

	CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>( GetOuter() );
	if ( !pAlien )
		return;

	ASWGameRules()->MakeFriendlyToMarines( pAlien );
#endif
}

void CASW_Buff_Make_Friendly::BuffRemoved()
{
	BaseClass::BuffRemoved();

#ifdef GAME_DLL
	CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>( GetOuter() );
	if ( !pAlien )
		return;

	// NOTE: This assumes only one of this buff can ever be on a single alien

	ASWGameRules()->RestoreDefaultRelationships( pAlien );
#endif
}

#ifdef GAME_DLL
void CASW_Buff_Make_Friendly::Update( float flFrameTime )
{
	BaseClass::Update( flFrameTime );

	// Periodically check for nearby entities to spread to
	if ( gpGlobals->curtime > m_flEnemyCheckTime && GetOuter() && GetOuter()->IsNPC() && IsAlienClass( GetOuter()->Classify() ) )
	{
		CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>( GetOuter() );
		if ( !pAlien )
			return;

		if ( !pAlien->GetEnemy() && GetBuffSource() )
		{
			Vector vecPosition = GetBuffSource()->GetAbsOrigin();
			pAlien->SetMotive( ASW_MOTIVE_MOVE_TO, vecPosition, GetBuffSource() );
		}

		m_flEnemyCheckTime = gpGlobals->curtime + ENEMY_CHECK_INTERVAL;
	}
}
#endif
