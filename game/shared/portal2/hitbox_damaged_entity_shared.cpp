//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Shared code for entities that take hitbox damage.
//
//=============================================================================//

#include "cbase.h"
#include "particle_parse.h"
#include "damage_database.h"
#include "animation.h"
#include "bone_setup.h"
#include "props_shared.h"

#ifdef GAME_DLL
#include "gib.h"
#else
#include "c_gib.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern CBaseEntity *BreakModelCreateSingle( CBaseEntity *pOwner, breakmodel_t *pModel, const Vector &position, 
										    const QAngle &angles, const Vector &velocity, const AngularImpulse &angVelocity, int nSkin, const breakablepropparams_t &params );

void EmitParticles( CBaseAnimating *pOwnerEntity, DamagedEntityType entityType, int damageEffectIndex, int particleEffectIndex )
{
	const DamageInfoVector& damageInfoVector = g_DamageDatabase.GetDamageInfoVector( entityType );
	if( damageEffectIndex < 0 || damageEffectIndex >= damageInfoVector.Count() )
		return;

	const DamageInfo& damageInfo = damageInfoVector[damageEffectIndex];

	if( particleEffectIndex >= 0 && particleEffectIndex < damageInfo.particleEffectCount )
	{
		if( damageInfo.particleAttachment[0] ) // check for non-empty string (empty string has null terminator at first char)
		{
			int attachmentIndex = pOwnerEntity->LookupAttachment( damageInfo.particleAttachment );
			if( attachmentIndex > 0 )
			{
				DispatchParticleEffect( damageInfo.particleEffects[particleEffectIndex], PATTACH_POINT_FOLLOW, pOwnerEntity, attachmentIndex );
			}
		}
		else if( damageInfo.particleAttachmentHitbox != -1 )
		{
			DispatchParticleEffect( damageInfo.particleEffects[particleEffectIndex], vec3_origin, Vector( damageInfo.particleAttachmentHitbox, 0.0f, 0.0f ), vec3_angle, pOwnerEntity );
		}
		else
		{
			DispatchParticleEffect( damageInfo.particleEffects[particleEffectIndex], PATTACH_ABSORIGIN_FOLLOW, pOwnerEntity );
		}
	}
}

void EmitGibs( CBaseAnimating* pParentEntity, DamagedEntityType entityType, int damageEffectIndex )
{
	// If the owner entity is NULL, early exit
	if( pParentEntity == NULL )
		return;

	// If this is an invalid damage effect, early exit
	const DamageInfoVector& damageInfoVector = g_DamageDatabase.GetDamageInfoVector( entityType );
	if( damageEffectIndex < 0 || damageEffectIndex >= damageInfoVector.Count() )
		return;

	// If there are no gibs to emit, early exit
	const DamageInfo& damageInfo = damageInfoVector[damageEffectIndex];
	if( damageInfo.gibCount <= 0 )
		return;

	// Get the parent local-to-world transform and origin
	matrix3x4_t localToWorld;
	Vector parentOrigin = vec3_origin;
	int parentAttachment = pParentEntity->LookupAttachment( "placementOrigin" );
	if( parentAttachment > 0 )
	{
		pParentEntity->GetAttachmentLocal( parentAttachment, localToWorld );
		MatrixGetColumn( localToWorld, 3, parentOrigin );
	}
	else
	{
		SetIdentityMatrix( localToWorld );
	}

	// Search for a burst center on the parent
	const matrix3x4_t& parentTransform = pParentEntity->EntityToWorldTransform();
	Vector burstCenter = pParentEntity->GetAbsOrigin();
	const int parentBurstCenterAttachment = pParentEntity->LookupAttachment( "burstCenter" );
	if( parentBurstCenterAttachment > 0 )
	{
		if( pParentEntity )
		{
			matrix3x4_t burstCenterTransform;
			pParentEntity->GetAttachment( parentBurstCenterAttachment, burstCenterTransform );
			MatrixGetColumn( burstCenterTransform, 3, burstCenter );
		}
	}

	// Spawn each gib
	for( int gibIndex = 0; gibIndex < damageInfo.gibCount; ++gibIndex )
	{
		const char* gibModelName = damageInfo.gibModels[gibIndex];
		const int gibModelIndex = modelinfo->GetModelIndex( gibModelName );
		if( gibModelIndex <= 0 )
		{
			Warning( "Unable to create non-precached gib model %s\n", gibModelName );
			continue;
		}

		CStudioHdr gibStudioHdr;
		const model_t* gibModel = modelinfo->GetModel( gibModelIndex );
		if( gibModel )
		{
			gibStudioHdr.Init( modelinfo->GetStudiomodel( gibModel ) );
		}

		Vector position = vec3_origin;
		Vector placementOrigin = parentOrigin;
		QAngle angles = pParentEntity->GetAbsAngles();
		const int placementIndex = Studio_FindAttachment( &gibStudioHdr, "placementOrigin" ) + 1;
		if( placementIndex > 0 )
		{
			GetAttachmentLocalSpace( &gibStudioHdr, placementIndex - 1, localToWorld );
			MatrixGetColumn( localToWorld, 3, placementOrigin );
			placementOrigin -= parentOrigin;
		}

		VectorTransform( -placementOrigin, parentTransform, position );

		// Compute gib velocity
		Vector velocity = pParentEntity->GetAbsVelocity();
		IPhysicsObject* pPhysics = pParentEntity->VPhysicsGetObject();
		if( pPhysics != NULL )
			pPhysics->GetVelocityAtPoint( position, &velocity );

		// Create gib
		// ****
#	ifdef GAME_DLL
		CGib* pGib = CREATE_ENTITY( CGib, "gib" );
		pGib->Spawn( gibModelName );
		pGib->m_nBody = gibIndex;
		pGib->InitGib( pParentEntity, 0, 0 );
		pGib->m_lifeTime = damageInfo.gibLifeTime;
		pGib->SetOwnerEntity( pParentEntity );
#	else
		C_Gib* pGib = C_Gib::CreateClientsideGib( gibModelName, position, vec3_origin, vec3_origin, damageInfo.gibLifeTime );
#	endif
		// ****

		/*
		breakablepropparams_t breakParams( pParentEntity->GetAbsOrigin(), pParentEntity->GetAbsAngles(), vec3_origin, vec3_origin );
		breakmodel_t breakModel;
		breakModel.offset = vec3_origin;
		V_snprintf( breakModel.modelName, MAX_DAMAGE_STRING_LENGTH, damageInfo.gibModels[gibIndex] );
		breakModel.placementName[0] = 0;
		breakModel.fadeTime = damageInfo.gibLifeTime;
		breakModel.fadeMinDist = 0;
		breakModel.fadeMaxDist = 0;
		breakModel.health = 1;
		breakModel.burstScale = 1;
		breakModel.collisionGroup = pParentEntity->GetCollisionGroup();
		breakModel.isRagdoll = false;
		breakModel.placementIsBone = false;
		breakModel.isMotionDisabled = false;
		breakModel.mpBreakMode = MULTIPLAYER_BREAK_DEFAULT;
		CBaseEntity* pGib = BreakModelCreateSingle( pParentEntity, &breakModel, position, angles, velocity, vec3_origin, pParentEntity->GetSkin(), breakParams );
		*/

		if( pGib != NULL )
		{
			// Apply position, angles, and velocity
			//pGib->SetAbsOrigin( position );
			//pGib->SetAbsAngles( angles );
			//pGib->SetAbsVelocity( velocity );
			//pGib->SetCollisionGroup( pParentEntity->GetCollisionGroup() );

			//NDebugOverlay::Sphere( position, 5, 255, 0, 0, true, 20 );

			// Keep the gib's shadow type consistent with the parent's
			if( pParentEntity->IsEffectActive( EF_NOSHADOW ) )
			{
				pGib->AddEffects( EF_NOSHADOW );
			}

			// Apply break impulse
			if( damageInfo.gibSeparationSpeed != 0.0 )
			{
				Vector separationDirection = position - burstCenter;

				// If $autocenter wasn't used, try the center of the piece
				if( separationDirection == vec3_origin )
					separationDirection = pGib->WorldSpaceCenter() - burstCenter;

				separationDirection.NormalizeInPlace();
				pGib->ApplyAbsVelocityImpulse( damageInfo.gibSeparationSpeed * separationDirection );
			}

			// DEBUG HACK
			//IPhysicsObject* pPhysicsObject = pGib->VPhysicsGetObject();
			//if( pPhysicsObject != NULL )
			//{
			//	pPhysicsObject->EnableMotion( false );
			//}
		}
	}
}
