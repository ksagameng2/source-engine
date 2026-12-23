//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Shared code for entities that take hitbox damage.
//
//=============================================================================//

#ifndef SHARED_HITBOX_DAMAGED_ENTITY_H
#define SHARED_HITBOX_DAMAGED_ENTITY_H

void EmitParticles( CBaseAnimating* pOwnerEntity, DamagedEntityType entityType, int damageEffectIndex, int particleEffectIndex );
void EmitGibs( CBaseAnimating* pOwnerEntity, DamagedEntityType entityType, int damageEffectIndex );

template< typename BaseAnimatingType >
void HitBoxDamagedEntity<BaseAnimatingType>::ApplyDamageEffectShared( int damageEffectIndex, int particleEffectIndex )
{
	const DamageInfoVector& damageInfo = g_DamageDatabase.GetDamageInfoVector( GetDamagedEntityType() );

	AssertMsg( damageEffectIndex >= 0 && damageEffectIndex < damageInfo.Count(), "Damage effect index is out of bounds." );
	if( damageEffectIndex < 0 || damageEffectIndex >= damageInfo.Count() )
	{
		Warning( "Damage effect index %d is out of bounds.", damageEffectIndex );
		return;
	}

	// Gibs
#ifdef CLIENT_DLL
	EmitGibs( this, GetDamagedEntityType(), damageEffectIndex );
#endif

	// Model swap
	if( damageInfo[damageEffectIndex].swapModelName[0] )
		this->SetModel( damageInfo[damageEffectIndex].swapModelName );

	// Particles
	EmitParticles( this, GetDamagedEntityType(), damageEffectIndex, particleEffectIndex );

	// TODO: Death Animation
	//if( damageInfoVector[damageEffectIndex].m_DeathThroes[0] )
	//{
	//}
}

#endif // ifndef SHARED_HITBOX_DAMAGED_ENTITY_H
