//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side entity to manage per-entity hitbox damage.
//
//=============================================================================//

#ifndef CLIENT_HITBOX_DAMAGED_ENTITY_H
#define CLIENT_HITBOX_DAMAGED_ENTITY_H

#include "damage_database.h"

abstract_class IClientHitboxDamagedEntity
{
public:
	virtual ~IClientHitboxDamagedEntity();

	virtual void ApplyDamageEffect( int damageEffectIndex, int particleEffectIndex ) = 0;
};

template< typename BaseAnimatingType >
class C_HitBoxDamagedEntity : public BaseAnimatingType, public IClientHitboxDamagedEntity
{
public:
	DECLARE_CLASS( C_HitBoxDamagedEntity, BaseAnimatingType );

	explicit C_HitBoxDamagedEntity( DamagedEntityType damagedEntityType );
	virtual ~C_HitBoxDamagedEntity();

	virtual void Spawn();
	virtual bool Simulate();

	DamagedEntityType GetDamagedEntityType() const;
	virtual void ApplyDamageEffect( int damageEffectIndex, int particleEffectIndex );

protected:
	void ApplyDamageEffectShared( int damageEffectIndex, int particleEffectIndex );

private:
	//typedef CUtlVector<int> DamageEffectIndexVector;
	//DamageEffectIndexVector m_PendingGibList;
	//int m_nNextPendingGibIndex;
	DamagedEntityType m_DamagedEntityType;

	//void EmitGibs( C_BaseAnimating *pEntity, bool shouldSpawnParticles = true );
};

template< typename BaseAnimatingType >
C_HitBoxDamagedEntity<BaseAnimatingType>::C_HitBoxDamagedEntity( DamagedEntityType damagedEntityType )
	: m_DamagedEntityType( damagedEntityType )
{
}

template< typename BaseAnimatingType >
C_HitBoxDamagedEntity<BaseAnimatingType>::~C_HitBoxDamagedEntity()
{
}

template< typename BaseAnimatingType >
void C_HitBoxDamagedEntity<BaseAnimatingType>::Spawn()
{
}

template< typename BaseAnimatingType >
bool C_HitBoxDamagedEntity<BaseAnimatingType>::Simulate()
{
	return BaseClass::Simulate();
}

template< typename BaseAnimatingType >
DamagedEntityType C_HitBoxDamagedEntity<BaseAnimatingType>::GetDamagedEntityType() const
{
	return m_DamagedEntityType;
}

template< typename BaseAnimatingType >
void C_HitBoxDamagedEntity<BaseAnimatingType>::ApplyDamageEffect( int damageEffectIndex, int particleEffectIndex )
{
	ApplyDamageEffectShared( damageEffectIndex, particleEffectIndex );
}

//template< typename BaseAnimatingType >
//void C_HitBoxDamagedEntity::EmitGibs( C_BaseAnimating *pEntity, bool shouldSpawnParticles )
//{
//	VPROF_BUDGET( "C_Infected::EmitGibs", "Client GIBSimulation" );
//#if defined(_X360) && !defined(_CERT)
//	//PIXBeginNamedEvent(0xFF8888FF,"EmitGibs");
//#endif
//	while( ( m_PendingGibList.Count() > 0 ) /*&& ( s_gibsToCreate > 0 )*/ )
//	{
//		int nPendingWound = m_PendingGibList[0];
//
//		const DamageInfoVector& damageInfoArray = g_DamageDatabase.GetDamageInfoVector( GetDamagedEntityType() );
//		//Vector forceDir = m_gibbedLimbForce;
//		//forceDir.NormalizeInPlace();
//
//		if ( shouldSpawnParticles && m_nNextPendingGibIndex == 0 )
//		{
//			//GIB_PROFILE( "EG:EmitParticles" );
//			EmitParticles( pEntity, GetDamagedEntityType(), nPendingWound/*, m_gibbedLimbForce*/ );
//		}
//
//		int nPendingWoundGibCount = damageInfoArray[ nPendingWound ].m_nGibs;
//
//		while( true )
//		{
//			// this is the index of sub-gib in the wound that we are about to create
//			int nGibIndex = m_nNextPendingGibIndex;
//
//			if( nGibIndex >= nPendingWoundGibCount )
//			{
//				m_nNextPendingGibIndex = 0; // go to the next pending wound next time
//				m_PendingGibList.Remove( 0 );
//				break;    // we'll handle next wound in the outer loop
//			}
//			//GIB_PROFILE( "EG" );
//
//			//if( s_gibsToCreate <= 0 )
//			//{
//			//	break; // stagger the gib creation till the next frame; we've 
//			//}
//
//			C_BaseAnimating *subRagdoll;
//			{
//				//GIB_PROFILE("EG:CreateRagdollCopy");
//				//subRagdoll = pEntity->CreateRagdollCopy( RAGDOLL_GIB, false );
//				subRagdoll = pEntity->CreateRagdollCopy();
//			}
//			if ( !subRagdoll )
//				return;
//
//			subRagdoll->AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );
//
//			const float boneDt = 0.1f;
//
//			matrix3x4_t prevBones[MAXSTUDIOBONES];
//			matrix3x4_t currentBones[MAXSTUDIOBONES];
//			{
//				//GIB_PROFILE("EG:GetRagdollInitBoneArrays");
//				GetRagdollInitBoneArrays( prevBones, currentBones, boneDt );
//			}
//
//			subRagdoll->SetModelByIndex( modelinfo->GetModelIndex( damageInfoArray[ nPendingWound ].m_GibModels[nGibIndex] ) );
//
//			// Re-organize bone arrays...
//			CStudioHdr *subHdr = subRagdoll->GetModelPtr();
//			CStudioHdr *mainHdr = GetModelPtr();
//			if ( subHdr && mainHdr )
//			{
//				int numSubBones = subHdr->numbones();
//				matrix3x4_t subPrevBones[MAXSTUDIOBONES];
//				matrix3x4_t subCurrentBones[MAXSTUDIOBONES];
//				Plat_FastMemset( subPrevBones, 0, sizeof( subPrevBones ) );
//				Plat_FastMemset( subCurrentBones, 0, sizeof( subCurrentBones ) );
//				for ( int subBoneIndex=0; subBoneIndex < numSubBones; ++subBoneIndex )
//				{
//					//GIB_PROFILE("EG:FindBone");
//					mstudiobone_t *subBone = subHdr->pBone( subBoneIndex );
//					int mainBoneIndex = FindBone( mainHdr, subBone->pszName() );
//					if ( mainBoneIndex >= 0 )
//					{
//						subPrevBones[subBoneIndex] = prevBones[mainBoneIndex];
//						subCurrentBones[subBoneIndex] = currentBones[mainBoneIndex];
//					}
//					else
//					{
//						Warning( "Attempting to align ragdoll bone '%s' in model '%s' with nonexistent bone in parent model!\n", subBone->pszName(), damageInfoArray[ nPendingWound ].m_GibModels[nGibIndex] );
//					}
//				}
//
//				{
//					//GIB_PROFILE("EG:Init");
//					subRagdoll->InitAsClientRagdoll( subPrevBones, subCurrentBones, boneDt );
//					subRagdoll->SetModelScale( GetModelScale() );
//
//					subRagdoll->SetMoveType( MOVETYPE_VPHYSICS );
//
//					// have gib inherit shadow type
//					ShadowType_t forcedShadowType;
//					if ( GetForcedShadowCastType( &forcedShadowType ) )
//					{
//						static_cast<C_ClientRagdoll*>( subRagdoll )->ForceShadowCastType( true, forcedShadowType );
//					}
//				}
//
//				IPhysicsObject *ppPhysObjs[ VPHYSICS_MAX_OBJECT_LIST_COUNT ];
//
//				Vector vecInitialSpawnForce = m_gibbedLimbForce, vecSpawnForce = vecInitialSpawnForce ;
//
//				int nNumPhysObjs = subRagdoll->VPhysicsGetObjectList( ppPhysObjs, VPHYSICS_MAX_OBJECT_LIST_COUNT );
//
//				// special case for headshots with a lot (5+) of non-jointed gibs: try to spread the force out
//				if( nPendingWoundGibCount >= 5 && numSubBones > 0 && nNumPhysObjs >= 1 )
//				{
//					Vector vecComLocal = ppPhysObjs[ 0 ]->GetMassCenterLocalSpace(), vecComWorld;
//					VectorRotate( vecComLocal, subCurrentBones[numSubBones-1], vecComWorld );
//
//					Vector vecHeadCenter;
//					MatrixPosition( subCurrentBones[numSubBones-1], vecHeadCenter );
//					//debugoverlay->AddLineOverlay( vecHeadCenter, vecHeadCenter + vecComWorld, 255,255,0, true, 1.0f );
//
//					VectorNormalizeFast( vecComWorld );
//					vecSpawnForce = vecInitialSpawnForce + (vecComWorld + RandomVector( -z_gib_spread_randomize.GetFloat(), z_gib_spread_randomize.GetFloat() ) ) * z_gib_spread_force.GetFloat();
//					for ( int i = 0; i < nNumPhysObjs; i++ )
//					{
//						//GIB_PROFILE("EG:ApplyForceCenter");
//
//						ppPhysObjs[ i ]->ApplyTorqueCenter( RandomVector( -1, 1 ) * z_gib_spread_torque.GetFloat() );
//					}
//				}
//
//				for ( int i = 0; i < nNumPhysObjs; i++ )
//				{
//					//GIB_PROFILE("EG:ApplyForceCenter");
//
//					ppPhysObjs[ i ]->ApplyForceCenter( vecSpawnForce );
//				}
//				// @TODO: generalize this so it isn't so hacky
//				if ( damageInfoArray[ nPendingWound ].m_Type & WOUND_DECAPITATE )
//				{
//					//GIB_PROFILE("EG:Particle");
//					subRagdoll->ParticleProp()->CreatePrecached( s_nHeadGibEffect, PATTACH_ABSORIGIN_FOLLOW );
//
//				}
//
//				// Reset render color because CreateRagdollCopy() copies the color from the base ragdoll,
//				// but we hijacked the color for infected and their ragdolls to drive shader params for infected variations.
//				subRagdoll->SetRenderColor( 255, 255, 255 );
//			}
//
//			m_nNextPendingGibIndex = nGibIndex + 1; // go to the next pending gib next time
//			//s_gibsToCreate; // we've made one more gib, account for it
//		}
//	}
//#if defined(_X360) && !defined(_CERT)
//	//PIXEndNamedEvent(); 
//#endif
//}

#define HitBoxDamagedEntity C_HitBoxDamagedEntity
#include "hitbox_damaged_entity_shared.h"

#endif // ifndef CLIENT_HITBOX_DAMAGED_ENTITY_H
