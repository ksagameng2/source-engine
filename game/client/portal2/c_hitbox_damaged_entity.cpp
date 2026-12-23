//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side entity to manage per-entity hitbox damage.
//
//=============================================================================//

#include "cbase.h"
#include "c_hitbox_damaged_entity.h"
#include "hud_macros.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IClientHitboxDamagedEntity::~IClientHitboxDamagedEntity()
{
}

void __MsgFunc_ApplyHitBoxDamageEffect( bf_read &msg )
{
	IClientHitboxDamagedEntity* pDamagedEntity = dynamic_cast<IClientHitboxDamagedEntity*>( UTIL_EntityFromUserMessageEHandle( msg.ReadLong() ) );
	if( pDamagedEntity )
	{
		const int damageEffectIndex = static_cast<int>( msg.ReadByte() );
		const int particleEffectIndex = static_cast<int>( msg.ReadByte() );
		pDamagedEntity->ApplyDamageEffect( damageEffectIndex, particleEffectIndex );
	}
}

class C_HitBoxDamageInitHelper : public CAutoGameSystem
{
	virtual bool Init()
	{
		for( int i = 0; i < MAX_SPLITSCREEN_PLAYERS; ++i )
		{
			ACTIVE_SPLITSCREEN_PLAYER_GUARD( i );
			HOOK_MESSAGE( ApplyHitBoxDamageEffect );
		}

		return true;
	}
};

C_HitBoxDamageInitHelper g_HitBoxDamageInitHelper;
