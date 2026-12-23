//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Client side implementation of CBaseCombatWeapon.
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "c_combatweaponworldclone.h"
#include "clientalphaproperty.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


C_CombatWeaponClone::C_CombatWeaponClone( CBaseCombatWeapon *pWeaponParent ) 
: m_pWeaponParent( pWeaponParent ) 
{
	InitializeAsClientEntity( m_pWeaponParent->GetWorldModel(), false );
}

C_CombatWeaponClone::~C_CombatWeaponClone( void )
{
	m_pWeaponParent->NotifyWorldModelCloneReleased();
}

IClientModelRenderable*	C_CombatWeaponClone::GetClientModelRenderable()
{
	if ( !m_bReadyToDraw )
		return 0;

	if ( m_pWeaponParent->IsFirstPersonSpectated() || !m_pWeaponParent->GetClientModelRenderable() ) //weapons have some first-person spectating logic that this hooks into
		return NULL;

	UpdateClone();
	return BaseClass::GetClientModelRenderable();
}

int C_CombatWeaponClone::DrawModel( int flags, const RenderableInstance_t &instance )
{
	UpdateClone();
	VPROF_INCREMENT_COUNTER("PORTAL GUN", 1);

	return BaseClass::DrawModel( flags, instance );
}

bool C_CombatWeaponClone::ShouldSuppressForSplitScreenPlayer( int nSlot )
{
	if ( BaseClass::ShouldSuppressForSplitScreenPlayer( nSlot ) )
		return true;

	// this keeps us from drawing in the main viewmodel view
	C_BasePlayer *pOwner = ToBasePlayer( m_pWeaponParent->GetOwner() );
	if ( pOwner && C_BasePlayer::IsLocalPlayer( pOwner ) )
	{
		if  ( pOwner->ShouldSuppressForSplitScreenPlayer( nSlot ) )
			return true;
	}

	return false;
}

bool C_CombatWeaponClone::ShouldDraw( void )
{						  
	// this keeps us from drawing in the main viewmodel view
	C_BasePlayer *pOwner = ToBasePlayer( m_pWeaponParent->GetOwner() );
	if ( pOwner && C_BasePlayer::IsLocalPlayer( pOwner ) )
	{
		if  ( !pOwner->ShouldDraw() )
			return false;
	}

	return m_pWeaponParent->ShouldDrawThisOrWorldModelClone() && m_pWeaponParent->GetOwner() && !m_pWeaponParent->IsDormant() && BaseClass::ShouldDraw();
}

bool C_CombatWeaponClone::SetupBones( matrix3x4a_t *pBoneToWorldOut, int nMaxBones, int boneMask, float currentTime )
{
	UpdateClone();
	int iBoneIndex = m_nWeaponBoneIndex;
	m_nWeaponBoneIndex = -1; //need to make sure we don't override GetRenderOrigin() and GetRenderAngles() if we need to compute bone transforms
	bool bRet = BaseClass::SetupBones( pBoneToWorldOut, nMaxBones, boneMask, currentTime );
	m_nWeaponBoneIndex = iBoneIndex;
	return bRet;
}

//----------------------------------------------------------------------------
// Sets stencil for both fast- and slow- path rendering
//----------------------------------------------------------------------------
bool C_CombatWeaponClone::ComputeStencilState( ShaderStencilState_t *pStencilState )
{
	return m_pWeaponParent->ComputeStencilState( pStencilState );
}

void C_CombatWeaponClone::UpdateClone( void )
{
	if( m_nLastUpdatedWorldModelClone != gpGlobals->tickcount )
	{
		m_nLastUpdatedWorldModelClone = gpGlobals->tickcount;

		//SetParent( m_pWeaponParent );
		SetParent( m_pWeaponParent->GetMoveParent(), m_pWeaponParent->GetParentAttachment() );
		SetLocalOrigin( m_pWeaponParent->GetLocalOrigin() );
		SetLocalAngles( m_pWeaponParent->GetLocalAngles() );
		SetCycle( m_pWeaponParent->GetCycle() );
		SetEffects( m_pWeaponParent->GetEffects() );
		m_flAnimTime = m_pWeaponParent->m_flAnimTime;
		SetBody( m_pWeaponParent->GetBody() );
		SetSkin( m_pWeaponParent->GetSkin() );
		SetPlaybackRate( m_pWeaponParent->GetPlaybackRate() );

		if( GetModelIndex() != m_pWeaponParent->GetWorldModelIndex() )
		{
			SetModelIndex( m_pWeaponParent->GetWorldModelIndex() );
			m_nWeaponBoneIndex = LookupBone( "weapon_bone" );
		}

		CStudioHdr *pStudioHdr = GetModelPtr();
		if ( pStudioHdr && m_pWeaponParent->GetSequence() >= pStudioHdr->GetNumSeq() )
		{
			SetSequence( 0 );
		}
		else
		{
			SetSequence( m_pWeaponParent->GetSequence() );
		}

		CClientAlphaProperty *pAlphaProp = AlphaProp();
		CClientAlphaProperty *pParentAlphaProp = m_pWeaponParent->AlphaProp();

		pAlphaProp->SetAlphaModulation( pParentAlphaProp->GetAlphaModulation() );
		pAlphaProp->SetFade( pParentAlphaProp->GetGlobalFadeScale(), pParentAlphaProp->GetMinFadeDist(), pParentAlphaProp->GetMaxFadeDist() );

		if( m_nWeaponBoneIndex >= 0 )
		{
			GetBonePosition( m_nWeaponBoneIndex, m_vWeaponBonePosition, m_qWeaponBoneAngle );
		}
	}
}

const Vector& C_CombatWeaponClone::GetRenderOrigin( void )
{
	if( m_nWeaponBoneIndex >= 0 )
	{
		return m_vWeaponBonePosition;
	}
	return BaseClass::GetRenderOrigin();
}

const QAngle& C_CombatWeaponClone::GetRenderAngles( void )
{
	if( m_nWeaponBoneIndex >= 0 )
	{
		return m_qWeaponBoneAngle;
	}
	return BaseClass::GetRenderAngles();
}

CBaseCombatWeapon *C_CombatWeaponClone::MyCombatWeaponPointer( void ) 
{ 
	return m_pWeaponParent; 
}