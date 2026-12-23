//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Server-side entity to manage per-entity hitbox damage.
//
//=============================================================================//

#ifndef SERVER_HITBOX_DAMAGED_ENTITY_H
#define SERVER_HITBOX_DAMAGED_ENTITY_H

#include "damage_database.h"

extern ConVar max_hitbox_damage_effects_per_entity;
extern ConVar hitbox_damage_enabled;

template< typename BaseAnimatingType >
class HitBoxDamagedEntity : public BaseAnimatingType
{
public:
	DECLARE_CLASS( HitBoxDamagedEntity, BaseAnimatingType );

	explicit HitBoxDamagedEntity( DamagedEntityType damagedEntityType );
	virtual ~HitBoxDamagedEntity();

	virtual void Spawn();

	virtual void TraceAttack( const CTakeDamageInfo& info, const Vector &direction, trace_t* pTrace );
	bool ApplyDamageEffect( int damageEffectIndex );
	DamagedEntityType GetDamagedEntityType() const;

protected:
	virtual void TakeDamage( const CTakeDamageInfo& info, const Vector &direction, trace_t* pTrace );
	virtual bool CanApplyDamageEffect( int damageEffectIndex ) const;
	void ApplyDamageEffectShared( int damageEffectIndex, int particleEffectIndex );

private:
	typedef CUtlVector<int> DamageEffectIndexVector;
	DamageEffectIndexVector m_AppliedDamageEffects;
	DamagedEntityType m_DamagedEntityType;
};

template< typename BaseAnimatingType >
HitBoxDamagedEntity<BaseAnimatingType>::HitBoxDamagedEntity( DamagedEntityType damagedEntityType )
	: m_DamagedEntityType( damagedEntityType )
{
}

template< typename BaseAnimatingType >
HitBoxDamagedEntity<BaseAnimatingType>::~HitBoxDamagedEntity()
{
}

template< typename BaseAnimatingType >
void HitBoxDamagedEntity<BaseAnimatingType>::Spawn()
{
	BaseClass::Spawn();

	// TODO: Implement a way to remove damage.
	m_AppliedDamageEffects.RemoveAll();
}

template< typename BaseAnimatingType >
void HitBoxDamagedEntity<BaseAnimatingType>::TraceAttack( const CTakeDamageInfo& info, const Vector &direction, trace_t* pTrace )
{
	//RememberLastHitGroup( ptr );
	BaseClass::TraceAttack( info, direction, pTrace );

	if( hitbox_damage_enabled.GetBool() )
		TakeDamage( info, direction, pTrace );
}

template< typename BaseAnimatingType >
bool HitBoxDamagedEntity<BaseAnimatingType>::ApplyDamageEffect( int damageEffectIndex )
{
	if( CanApplyDamageEffect( damageEffectIndex ) )
	{
		const DamageInfoVector& damageInfo = g_DamageDatabase.GetDamageInfoVector( GetDamagedEntityType() );

		int particleEffectIndex = -1;
		int nCurChance = RandomInt( 0, damageInfo[damageEffectIndex].particleEffectTotalChance );
		for( int i = 0; i < damageInfo[damageEffectIndex].particleEffectCount; ++i )
		{
			nCurChance -= damageInfo[damageEffectIndex].particleEffectsChance[i];
			if( nCurChance <= 0 )
			{
				particleEffectIndex = i;
				break;
			}
		}

		ApplyDamageEffectShared( damageEffectIndex, particleEffectIndex );

		// Send user message
		CReliableBroadcastRecipientFilter filter;

		UserMessageBegin( filter, "ApplyHitBoxDamageEffect" );
		WRITE_EHANDLE( this );
		WRITE_BYTE( damageEffectIndex );
		WRITE_BYTE( particleEffectIndex );
		MessageEnd();

		// Add the applied damage effect
		m_AppliedDamageEffects.AddToTail( damageEffectIndex );
		return true;
	}

	return false;
}

template< typename BaseAnimatingType >
DamagedEntityType HitBoxDamagedEntity<BaseAnimatingType>::GetDamagedEntityType() const
{
	return m_DamagedEntityType;
}

template< typename BaseAnimatingType >
void HitBoxDamagedEntity<BaseAnimatingType>::TakeDamage( const CTakeDamageInfo& info, const Vector &direction, trace_t* pTrace )
{
	// Since this code only runs on the server, make sure it shows the tempents it creates.
	CDisablePredictionFiltering disabler;

	// Find all potential effects to use
	int potentialDamageEffects[16];
	const int potentialEffectCount = g_DamageDatabase.FindPotentialDamageEffects( potentialDamageEffects,
																				  ARRAYSIZE(potentialDamageEffects),
																				  GetDamagedEntityType(),
																				  info.GetDamageType(),
																				  pTrace->hitbox );

	if( potentialEffectCount > 0 )
	{
		// Choose a random effect
		const int randomPotentialEffectIndex = RandomInt( 0, potentialEffectCount - 1 );

		// Try to apply a random effect
		int appliedEffectIndex = -1;
		if( ApplyDamageEffect( potentialDamageEffects[randomPotentialEffectIndex] ) )
		{
			appliedEffectIndex = randomPotentialEffectIndex;
		}
		else
		{
			for( int i = (randomPotentialEffectIndex + 1) % potentialEffectCount;
				 i != randomPotentialEffectIndex;
				 i = (i + 1) % potentialEffectCount )
			{
				if( ApplyDamageEffect( potentialDamageEffects[i] ) )
				{
					appliedEffectIndex = i;
					break;
				}
			}
		}

		// TODO: Play associated damage sounds
	}
}

template< typename BaseAnimatingType >
bool HitBoxDamagedEntity<BaseAnimatingType>::CanApplyDamageEffect( int damageEffectIndex ) const
{
	// Never allow more than the max number of wounds
	if( m_AppliedDamageEffects.Count() >= max_hitbox_damage_effects_per_entity.GetInt() )
	{
		return false;
	}

	// Don't overrun the array
	const DamageInfoVector& damageInfo = g_DamageDatabase.GetDamageInfoVector( GetDamagedEntityType() );
	if( damageEffectIndex < 0 || damageEffectIndex >= damageInfo.Count() )
	{
		return false;
	}

	// Make sure the new damage effect is compatible with the applied ones
	bool isValidWound = true;
	for( int appliedDamageIndex = 0; appliedDamageIndex < m_AppliedDamageEffects.Count() && isValidWound; ++appliedDamageIndex )
	{
		const DamageInfo& damageEffect = damageInfo[ m_AppliedDamageEffects[appliedDamageIndex] ];

		// Don't duplicate damage effects
		if( m_AppliedDamageEffects[appliedDamageIndex] == damageEffectIndex )
		{
			isValidWound = false;
			break;
		}

		// Don't allow this effect if it's excluded by an existing one
		for( int exclusionIndex = 0; exclusionIndex < damageEffect.exclusionCount; ++exclusionIndex )
		{
			if( damageEffect.exclusionListIndices[exclusionIndex] == damageEffectIndex )
			{
				isValidWound = false;
				break;
			}
		}
	}

	return isValidWound;
}

#include "hitbox_damaged_entity_shared.h"

#endif // ifndef SERVER_HITBOX_DAMAGED_ENTITY_H
